"""Motore Kindle: libreria sul Mac, scrivania di 5 libri, raccolte e sync verso il Kindle.

Contratto HTTP: docs/motore-kindle.md. Il dispositivo sta dietro l'interfaccia
KindleDevice; nei test si usa un'implementazione finta. KindleSSH (implementazione
reale) NON è provata sul dispositivo.

Regole:
- prima di ogni sync che scrive si fa il backup del Kindle; se fallisce il sync si ferma;
- nessun file viene eliminato sul Mac; un libro tolto dal Kindle resta in CARBONELLA_LIBRI
  (il motore lo copia sul Mac e verifica che ci sia prima di toglierlo dal Kindle);
- sul Kindle restano solo i 5 libri della scrivania;
- voti e progressi del Kindle entrano nel Mac solo se il libro non ha già un voto Mac;
- id stabile: ASIN nel nome del file se presente, altrimenti hash del nome del file;
- i TSV del Mac si scrivono solo con scrittura_sicura (backup datato + scrittura atomica).
"""
import csv
import hashlib
import re
import shlex
import subprocess
import sys
import threading
import uuid
from datetime import datetime
from pathlib import Path

from strumenti import kindle
from strumenti.scrittura_sicura import backup_dati, scrivi_tsv_atomico

ESTENSIONI = {"epub", "azw3", "azw", "mobi", "kfx", "pdf", "txt"}
ASIN = re.compile(r"(?<![A-Z0-9])(B0[A-Z0-9]{8})(?![A-Z0-9])")
NOME_RACCOLTA = re.compile(r"[^/\\\t\r\n\x00]{1,80}")
POSTI_SCRIVANIA = 5

F_SCRIVANIA = "scrivania.tsv"            # id
F_RACCOLTE = "raccolte.tsv"              # asin(=id), raccolta  (stesso file di POST /api/raccolte)
F_ELENCO_RACCOLTE = "elenco_raccolte.tsv"  # nome (anche raccolte vuote)
F_VOTI_KINDLE = "voti_kindle.tsv"        # id, voto(0..10 mezzi punti), progresso(0..100)
F_SUL_KINDLE = "sul_kindle.tsv"          # file presenti sul Kindle all'ultimo sync
F_SYNC = "sync.tsv"                      # chiave, valore (ultimo_sync)
F_VOTI_MAC = "voti.tsv"                  # titolo, autore, voto  (oppure asin, stelle da /api/stelle)


class ErroreMotore(Exception):
    """Errore con codice HTTP, mostrato come {"errore": codice, "messaggio": ...}."""

    def __init__(self, stato, codice, messaggio):
        super().__init__(messaggio)
        self.stato, self.codice, self.messaggio = stato, codice, messaggio


def adesso_iso():
    return datetime.now().astimezone().isoformat(timespec="seconds")


def id_da_nome(nome):
    """ASIN se il nome del file ne contiene uno, altrimenti hash del nome del file."""
    m = ASIN.search(nome.upper())
    if m:
        return m.group(1)
    return "f" + hashlib.sha1(nome.encode("utf-8")).hexdigest()[:15]


def nome_file_valido(nome):
    return (bool(nome) and "/" not in nome and "\\" not in nome and "\0" not in nome
            and not nome.startswith(".") and nome not in ("..",))


def leggi_tsv(percorso):
    try:
        with Path(percorso).open(encoding="utf-8", errors="replace", newline="") as f:
            return [r for r in csv.reader(f, delimiter="\t") if r and r[0].strip() and not r[0].startswith("#")]
    except OSError:
        return []


# ---------------------------------------------------------------- dispositivo

class KindleDevice:
    """Interfaccia verso il Kindle. Ogni metodo solleva un'eccezione se non riesce."""

    def connesso(self):
        raise NotImplementedError

    def backup(self, cartella_backup):
        """Copia del Kindle sul Mac. Ritorna il nome della cartella creata."""
        raise NotImplementedError

    def elenca_libri(self):
        """Nomi dei file dei libri presenti sul Kindle."""
        raise NotImplementedError

    def applica_scrivania(self, voci):
        """voci: [{id, file, titolo, autore, raccolta}] dei 5 libri della scrivania."""
        raise NotImplementedError

    def carica(self, sorgente, raccolta):
        """Copia il file sorgente (sul Mac) sul Kindle, nella raccolta indicata."""
        raise NotImplementedError

    def scarica(self, nome, destinazione):
        """Copia il libro `nome` dal Kindle al file `destinazione` (che non esiste) sul Mac."""
        raise NotImplementedError

    def togli(self, nome):
        """Toglie il libro dal Kindle. Il motore lo chiama solo se il Mac ne ha già una copia."""
        raise NotImplementedError

    def leggi_voti_progressi(self):
        """{nome_file: {"voto": 0..10|None, "progresso": 0..100|None}}."""
        raise NotImplementedError


class KindleSSH(KindleDevice):
    """Implementazione reale via ping/SSH/scp. NON PROVATA SUL DISPOSITIVO."""

    DOCUMENTI = "/mnt/us/documents"
    DATI = "/mnt/us/carbonella/dati"

    def _ssh(self, comando, timeout=60):
        esito = subprocess.run(["ssh", *kindle.SSH_OPZIONI, kindle.SSH_DESTINAZIONE, comando],
                               capture_output=True, text=True, timeout=timeout)
        if esito.returncode != 0:
            raise RuntimeError("Comando sul Kindle non riuscito.")
        return esito.stdout

    def _scp(self, da, a):
        esito = subprocess.run(["scp", "-O", "-q", *kindle.SSH_OPZIONI, da, a],
                               capture_output=True, text=True, timeout=30 * 60)
        if esito.returncode != 0:
            raise RuntimeError("Copia scp non riuscita.")

    def _percorsi(self):
        out = self._ssh(f"find {self.DOCUMENTI} -type f")
        percorsi = {}
        for riga in out.splitlines():
            nome = riga.rsplit("/", 1)[-1]
            if nome_file_valido(nome) and nome.rsplit(".", 1)[-1].lower() in ESTENSIONI:
                percorsi.setdefault(nome, riga)
        return percorsi

    def connesso(self):
        return kindle.kindle_collegato()

    def backup(self, cartella_backup):
        nome = "carbonella-" + datetime.now().strftime("%Y%m%d-%H%M")
        finale = Path(cartella_backup) / nome
        provvisoria = Path(cartella_backup) / (".in-corso-" + nome)
        if finale.exists() or provvisoria.exists():
            raise RuntimeError("Esiste già un backup di questo minuto: riprova tra poco.")
        provvisoria.mkdir(parents=True)
        kindle.copia_carbonella(provvisoria)
        if not (provvisoria / "carbonella").is_dir():
            raise RuntimeError("Il Kindle non ha restituito la cartella carbonella.")
        provvisoria.rename(finale)
        return nome

    def elenca_libri(self):
        return sorted(self._percorsi())

    def applica_scrivania(self, voci):
        percorsi = self._percorsi()
        comandi = []
        for v in voci:
            attuale = percorsi.get(v["file"])
            if not attuale:
                continue
            cartella = self.DOCUMENTI + ("/" + v["raccolta"] if v["raccolta"] else "")
            voluto = cartella + "/" + v["file"]
            if attuale != voluto:
                comandi.append(f"mkdir -p {shlex.quote(cartella)} && mv -n {shlex.quote(attuale)} {shlex.quote(voluto)}")
        righe = "".join(f"{v['id']}\t{v['file']}\n" for v in voci)
        tmp = self.DATI + "/.scrivania.tsv.tmp"
        comandi.append(f"printf %s {shlex.quote(righe)} > {tmp} && mv {tmp} {self.DATI}/scrivania.tsv")
        self._ssh(" && ".join(comandi))

    def carica(self, sorgente, raccolta):
        cartella = self.DOCUMENTI + ("/" + raccolta if raccolta else "")
        self._ssh(f"mkdir -p {shlex.quote(cartella)}")
        self._scp(str(sorgente), f"{kindle.SSH_DESTINAZIONE}:{shlex.quote(cartella + '/' + Path(sorgente).name)}")

    def scarica(self, nome, destinazione):
        percorso = self._percorsi().get(nome)
        if not percorso:
            raise RuntimeError("Libro non trovato sul Kindle.")
        self._scp(f"{kindle.SSH_DESTINAZIONE}:{shlex.quote(percorso)}", str(destinazione))

    def togli(self, nome):
        percorso = self._percorsi().get(nome)
        if percorso:
            self._ssh(f"rm -- {shlex.quote(percorso)}")

    def leggi_voti_progressi(self):
        def tsv(nome):
            testo = self._ssh(f"cat {self.DATI}/{nome} 2>/dev/null || true")
            return [r.split("\t") for r in testo.splitlines() if r.strip() and not r.startswith("#")]
        libri = {r[0]: (r[3].strip(), r[4].strip()) for r in tsv("libreria.tsv") if len(r) >= 5}
        voti = {}
        for r in tsv("voti.tsv"):
            if len(r) >= 3 and r[2].strip().isdigit():
                voti[(r[0].strip().casefold(), r[1].strip().casefold())] = int(r[2])
        progressi = {}
        for r in tsv("posizioni.tsv"):
            if len(r) >= 4 and r[3].strip().isdigit():
                progressi[r[0]] = max(0, min(100, int(r[3])))
        out = {}
        for percorso in set(libri) | set(progressi):
            nome = percorso.rsplit("/", 1)[-1]
            t, a = libri.get(percorso, ("", ""))
            out[nome] = {"voto": voti.get((t.casefold(), a.casefold())), "progresso": progressi.get(percorso)}
        return out


# ---------------------------------------------------------------- motore

class Motore:
    def __init__(self, cfg, device):
        self.cfg = cfg
        self.device = device
        self._dati_lock = threading.RLock()   # serializza lettura-modifica-scrittura dei TSV
        self._sync_lock = threading.Lock()
        self._sync_in_corso = None
        self._sync = {}  # id -> {"stato", "riepilogo"}

    # ------------------------------------------------ file del Mac

    def _p(self, nome):
        return Path(self.cfg.dati) / nome

    def _scrivi(self, nome, righe):
        """Backup datato dei TSV e poi scrittura atomica (scrittura_sicura)."""
        backup_dati(self.cfg.dati, self.cfg.backup)
        scrivi_tsv_atomico(self._p(nome), righe)

    def _libri_mac(self):
        try:
            voci = sorted(p.name for p in Path(self.cfg.libri).iterdir()
                          if p.is_file() and not p.name.startswith(".")
                          and p.suffix[1:].lower() in ESTENSIONI)
        except OSError:
            return []
        return voci

    def _metadati(self):
        meta = {}
        for r in leggi_tsv(self._p("libreria.tsv")):
            if len(r) >= 5:
                meta.setdefault(r[0].rsplit("/", 1)[-1], (r[3].strip(), r[4].strip()))
        return meta

    def _raccolte_libri(self):
        return {r[0]: r[1] for r in leggi_tsv(self._p(F_RACCOLTE)) if len(r) >= 2 and r[1].strip()}

    def _elenco_raccolte(self):
        nomi = {r[0] for r in leggi_tsv(self._p(F_ELENCO_RACCOLTE))}
        return nomi | set(self._raccolte_libri().values())

    def scrivania(self):
        return [r[0] for r in leggi_tsv(self._p(F_SCRIVANIA))]

    def _sul_kindle(self):
        return {r[0] for r in leggi_tsv(self._p(F_SUL_KINDLE))}

    def _voti_kindle(self):
        out = {}
        for r in leggi_tsv(self._p(F_VOTI_KINDLE)):
            if len(r) >= 3:
                out[r[0]] = {"voto": int(r[1]) if r[1].isdigit() else None,
                             "progresso": int(r[2]) if r[2].isdigit() else None}
        return out

    def _ha_voto_mac(self, id_, titolo, autore):
        chiave = (titolo.casefold(), autore.casefold())
        for r in leggi_tsv(self._p(F_VOTI_MAC)):
            if len(r) >= 2 and r[0] == id_ and r[1].strip().isdigit():
                return True
            if len(r) >= 3 and titolo and (r[0].strip().casefold(), r[1].strip().casefold()) == chiave \
                    and r[2].strip().isdigit():
                return True
        return False

    def ultimo_sync(self):
        for r in leggi_tsv(self._p(F_SYNC)):
            if len(r) >= 2 and r[0] == "ultimo_sync":
                return r[1]
        return None

    # ------------------------------------------------ letture

    def libri(self):
        mac = self._libri_mac()
        sul_kindle = self._sul_kindle()
        meta = self._metadati()
        raccolte = self._raccolte_libri()
        vk = self._voti_kindle()
        out = []
        for nome in sorted(set(mac) | sul_kindle, key=str.lower):
            id_ = id_da_nome(nome)
            titolo, autore = meta.get(nome, (Path(nome).stem, ""))
            k = vk.get(id_, {})
            out.append({
                "id": id_, "titolo": titolo, "autore": autore, "file": nome,
                "raccolta": raccolte.get(id_), "sul_kindle": nome in sul_kindle,
                "progresso": k.get("progresso"), "voto_kindle": k.get("voto"),
            })
        return out

    def stato(self):
        ultimo = kindle.ultimo_backup_kindle(Path(self.cfg.backup))
        try:
            connesso = bool(self.device.connesso())
        except Exception:
            connesso = False
        return {
            "connesso": connesso,
            "ultimo_sync": self.ultimo_sync(),
            "backup_ultimo": ultimo.astimezone().isoformat(timespec="seconds") if ultimo else None,
        }

    # ------------------------------------------------ scritture

    def _niente_sync(self):
        if self._sync_in_corso:
            raise ErroreMotore(409, "sync_in_corso", "C'è un sync in corso: riprova quando finisce.")

    def imposta_scrivania(self, ids):
        if not isinstance(ids, list) or not all(isinstance(i, str) and i for i in ids):
            raise ErroreMotore(400, "corpo_non_valido", "ids deve essere una lista di id.")
        if len(ids) != POSTI_SCRIVANIA or len(set(ids)) != POSTI_SCRIVANIA:
            raise ErroreMotore(400, "scrivania_non_valida", "La scrivania deve avere esattamente 5 libri diversi.")
        self._niente_sync()
        with self._dati_lock:
            noti = {b["id"] for b in self.libri()}
            if any(i not in noti for i in ids):
                raise ErroreMotore(400, "libro_sconosciuto", "Uno degli id non è nella libreria.")
            self._scrivi(F_SCRIVANIA, [[i] for i in ids])
        return {"ok": True, "ids": ids}

    def raccolte(self, corpo):
        azione = corpo.get("azione") if isinstance(corpo, dict) else None
        self._niente_sync()
        with self._dati_lock:
            if azione == "crea":
                nome = self._nome_raccolta(corpo.get("nome"))
                elenco = self._elenco_raccolte()
                if nome in elenco:
                    raise ErroreMotore(409, "raccolta_esistente", "Esiste già una raccolta con questo nome.")
                righe = [[n] for n in sorted({r[0] for r in leggi_tsv(self._p(F_ELENCO_RACCOLTE))} | {nome})]
                self._scrivi(F_ELENCO_RACCOLTE, righe)
                return {"ok": True, "raccolta": nome}
            if azione == "rinomina":
                da, a = self._nome_raccolta(corpo.get("da")), self._nome_raccolta(corpo.get("a"))
                elenco = self._elenco_raccolte()
                if da not in elenco:
                    raise ErroreMotore(404, "raccolta_assente", "La raccolta da rinominare non esiste.")
                if a in elenco:
                    raise ErroreMotore(409, "raccolta_esistente", "Esiste già una raccolta con questo nome.")
                righe = [[n if n != da else a] for n in sorted({r[0] for r in leggi_tsv(self._p(F_ELENCO_RACCOLTE))} | {da})]
                self._scrivi(F_ELENCO_RACCOLTE, righe)
                self._aggiorna_raccolte_libri(lambda _id, r: a if r == da else r)
                return {"ok": True, "raccolta": a}
            if azione == "sposta":
                id_ = corpo.get("id")
                raccolta = corpo.get("raccolta")
                if not isinstance(id_, str) or id_ not in {b["id"] for b in self.libri()}:
                    raise ErroreMotore(400, "libro_sconosciuto", "L'id non è nella libreria.")
                if raccolta is not None:
                    raccolta = self._nome_raccolta(raccolta)
                    if raccolta not in self._elenco_raccolte():
                        raise ErroreMotore(404, "raccolta_assente", "La raccolta non esiste: creala prima.")
                self._aggiorna_raccolte_libri(lambda i, r: raccolta if i == id_ else r, aggiungi=(id_, raccolta))
                return {"ok": True, "id": id_, "raccolta": raccolta}
        raise ErroreMotore(400, "azione_non_valida", "azione deve essere crea, rinomina o sposta.")

    @staticmethod
    def _nome_raccolta(nome):
        if not isinstance(nome, str) or not NOME_RACCOLTA.fullmatch(nome.strip()) or nome.strip() in (".", ".."):
            raise ErroreMotore(400, "nome_non_valido", "Nome di raccolta non valido.")
        return nome.strip()

    def _aggiorna_raccolte_libri(self, nuova, aggiungi=None):
        righe = leggi_tsv(self._p(F_RACCOLTE))
        intestazione = []
        if righe and righe[0][:2] == ["asin", "raccolta"]:
            intestazione, righe = [righe[0]], righe[1:]
        out, visto = [], False
        for r in righe:
            if len(r) < 2:
                continue
            if aggiungi and r[0] == aggiungi[0]:
                visto = True
            v = nuova(r[0], r[1])
            if v:
                out.append([r[0], v])
        if aggiungi and not visto and aggiungi[1]:
            out.append(list(aggiungi))
        self._scrivi(F_RACCOLTE, (intestazione or [["asin", "raccolta"]]) + out)

    # ------------------------------------------------ sync

    def avvia_sync(self):
        with self._sync_lock:
            if self._sync_in_corso:
                raise ErroreMotore(409, "sync_in_corso", "C'è già un sync in corso.")
            id_ = uuid.uuid4().hex[:12]
            self._sync_in_corso = id_
            self._sync[id_] = {"stato": "in_corso", "riepilogo": {"passo": "in_attesa"}}
        threading.Thread(target=self._esegui_sync, args=(id_,), daemon=True).start()
        return id_

    def stato_sync(self, id_):
        with self._sync_lock:
            s = self._sync.get(id_)
            return None if s is None else {"stato": s["stato"], "riepilogo": dict(s["riepilogo"])}

    def _esegui_sync(self, id_):
        riep = {"passo": "verifica", "backup": None, "caricati": [], "tolti": [],
                "voti_importati": 0, "voti_ignorati_mac": 0}

        def passo(nome):
            riep["passo"] = nome
            with self._sync_lock:
                self._sync[id_]["riepilogo"] = dict(riep)

        try:
            with self._dati_lock:
                self._sync_passi(riep, passo)
            stato = "riuscito"
            riep["passo"] = "finito"
        except Exception as exc:  # il thread non deve mai cadere in silenzio
            stato = "fallito"
            riep["errore"] = exc.messaggio if isinstance(exc, ErroreMotore) else (str(exc) or exc.__class__.__name__)
            sys.stderr.write(f"sync {id_}: fallito al passo {riep['passo']}\n")  # niente titoli nei log
        with self._sync_lock:
            self._sync[id_] = {"stato": stato, "riepilogo": riep}
            self._sync_in_corso = None

    def _sync_passi(self, riep, passo):
        # 0) verifiche, prima di toccare qualsiasi cosa
        if not self.device.connesso():
            raise ErroreMotore(409, "kindle_non_collegato", "Kindle non collegato.")
        libri = {b["id"]: b for b in self.libri()}
        ids = self.scrivania()
        if len(ids) != POSTI_SCRIVANIA or len(set(ids)) != POSTI_SCRIVANIA or any(i not in libri for i in ids):
            raise ErroreMotore(409, "scrivania_non_impostata", "La scrivania non ha 5 libri validi: sync annullato.")

        # 1) backup del Kindle: se fallisce ci si ferma
        passo("backup")
        try:
            nome = self.device.backup(Path(self.cfg.backup))
        except Exception as exc:
            raise ErroreMotore(500, "backup_fallito", "Backup del Kindle non riuscito: sync fermato.") from exc
        if not nome:
            raise ErroreMotore(500, "backup_fallito", "Backup del Kindle non riuscito: sync fermato.")
        riep["backup"] = str(nome)

        # 2) raccolte e scrivania
        passo("scrivania")
        voci = [{k: libri[i][k] for k in ("id", "file", "titolo", "autore", "raccolta")} for i in ids]
        self.device.applica_scrivania(voci)

        # 3) sposta libri: fuori chi non è in scrivania (con copia sul Mac), dentro chi manca
        passo("libri")
        cartella_mac = Path(self.cfg.libri)
        presenti = set(self.device.elenca_libri())
        in_scrivania = {libri[i]["file"] for i in ids}
        for nome in sorted(presenti - in_scrivania):
            if not nome_file_valido(nome):
                raise RuntimeError("Nome di file non valido sul Kindle.")
            copia = cartella_mac / nome
            if not copia.is_file():
                cartella_mac.mkdir(parents=True, exist_ok=True)
                self.device.scarica(nome, copia)
            if not copia.is_file() or copia.stat().st_size == 0:
                raise RuntimeError("Copia sul Mac non riuscita: il libro resta sul Kindle.")
            self.device.togli(nome)
            riep["tolti"].append(nome)
        for v in voci:
            if v["file"] in presenti:
                continue
            sorgente = cartella_mac / v["file"]
            if not sorgente.is_file():
                raise RuntimeError("Un libro della scrivania non è né sul Mac né sul Kindle.")
            self.device.carica(sorgente, v["raccolta"])
            riep["caricati"].append(v["file"])
        dopo = sorted(self.device.elenca_libri())
        self._scrivi(F_SUL_KINDLE, [[n] for n in dopo])

        # 4) voti e progressi: il Mac vince
        passo("voti")
        dal_kindle = self.device.leggi_voti_progressi() or {}
        attuali = self._voti_kindle()
        cambiati = False
        for nome, dati in dal_kindle.items():
            id_ = id_da_nome(nome)
            b = libri.get(id_)
            titolo, autore = (b["titolo"], b["autore"]) if b else ("", "")
            if self._ha_voto_mac(id_, titolo, autore):
                riep["voti_ignorati_mac"] += 1
                continue
            voto, prog = dati.get("voto"), dati.get("progresso")
            voto = voto if isinstance(voto, int) and 0 <= voto <= 10 else None
            prog = prog if isinstance(prog, int) and 0 <= prog <= 100 else None
            if voto is None and prog is None:
                continue
            nuovo = {"voto": voto, "progresso": prog}
            if attuali.get(id_) != nuovo:
                attuali[id_] = nuovo
                cambiati = True
            if voto is not None:
                riep["voti_importati"] += 1
        if cambiati:
            self._scrivi(F_VOTI_KINDLE, [[i, "" if v["voto"] is None else str(v["voto"]),
                                          "" if v["progresso"] is None else str(v["progresso"])]
                                         for i, v in sorted(attuali.items())])
        self._scrivi(F_SYNC, [["ultimo_sync", adesso_iso()]])
