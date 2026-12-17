#!/usr/bin/env python3
"""Pannello Carbonella: backend locale in SOLA LETTURA (contratto: docs/pannello-backend-contratto.md).

Solo libreria standard. Ascolta solo su 127.0.0.1. Accetta solo GET.
Serve anche GET / e /static/* dalla cartella static/ (stessa origine, niente CORS).
Non apre i libri, tranne GET /api/copertina che legge (solo lettura) gli EPUB sul Mac
per estrarne la copertina in una cache fuori dal repo: vedi strumenti/copertine.py.
Le rotte di sempre non contattano il Kindle; solo GET /api/kindle
(ping e df via SSH) e POST /api/backup-ora (tar via SSH) lo leggono, mai in scrittura:
vedi strumenti/kindle.py.
Le rotte /api/kindle/* (motore: libreria, scrivania, raccolte, sync) sono in
strumenti/motore_kindle.py; contratto in docs/motore-kindle.md.
"""
import hashlib
import hmac
import json
import mimetypes
import os
import re
import sys
from dataclasses import dataclass
from datetime import datetime
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, unquote, urlsplit

from strumenti import copertine, kindle
from strumenti.motore_kindle import ErroreMotore, KindleSSH, Motore

VERSIONE = "0.1"
HOST = "127.0.0.1"
PORT = int(os.environ.get("CARBONELLA_PORT", "8770"))
DOCS_PREFIX = "/mnt/us/documents/"
MOTIVO_KINDLE = "Il Kindle non risponde al ping: il pannello mostra gli ultimi dati salvati sul Mac."
# v1.0: sync, scrivania e raccolte del motore restano spenti (405) anche con CARBONELLA_SCRITTURE e token.
# Da mettere a True solo in v1.1.
SCRITTURE_V1 = False


@dataclass
class Config:
    dati: Path
    backup: Path
    libri: Path
    static: Path = None
    copertine: Path = None  # cache delle copertine, fuori dal repo

    def __post_init__(self):
        if self.static is None:
            self.static = Path(__file__).resolve().parent / "static"
        if self.copertine is None:
            self.copertine = copertine.cartella_cache_predefinita()

    @classmethod
    def da_ambiente(cls):
        env = os.environ
        return cls(
            dati=Path(env.get("CARBONELLA_DATI") or Path(__file__).resolve().parent / "dati"),
            backup=Path(env.get("CARBONELLA_BACKUP") or Path.home() / "backup-kindle"),
            libri=Path(env.get("CARBONELLA_LIBRI") or Path.home() / "Libri-Kindle"),
            static=Path(env["CARBONELLA_STATIC"]) if env.get("CARBONELLA_STATIC") else None,
        )


# ---------------------------------------------------------------- utilità

def iso(ts):
    return datetime.fromtimestamp(ts).astimezone().isoformat(timespec="seconds")


def intero(testo, default=None):
    try:
        return int(testo)
    except (TypeError, ValueError):
        return default


def ultimo_backup(cfg):
    """Cartella dati dell'ultimo backup carbonella-* (o None) e la sua data."""
    try:
        cand = sorted(p for p in cfg.backup.glob("carbonella-*") if p.is_dir())
    except OSError:
        return None, None
    for cartella in reversed(cand):
        dati = cartella / "carbonella" / "dati"
        if dati.is_dir():
            return dati, cartella.stat().st_mtime
    return None, None


class Fonti:
    """Legge i TSV: da dati/, altrimenti dall'ultimo backup. Raccoglie fonte, date e avvisi."""

    def __init__(self, cfg):
        self.cfg = cfg
        self.avvisi = []
        self.usati = {}  # nome -> ("dati"|"backup", mtime)
        self._backup_dati, self.backup_mtime = ultimo_backup(cfg)

    def righe(self, nome, opzionale=False):
        for origine, cartella in (("dati", self.cfg.dati), ("backup", self._backup_dati)):
            if cartella is None:
                continue
            p = cartella / nome
            try:
                testo = p.read_text(encoding="utf-8", errors="replace")
                mtime = p.stat().st_mtime
            except OSError:
                continue
            self.usati[nome] = (origine, mtime)
            out = []
            for riga in testo.splitlines():
                if not riga.strip() or riga.startswith("#"):
                    continue
                out.append(riga.split("\t"))
            return out
        if not opzionale:
            self.avvisi.append(f"File mancante: {nome}")
        return []

    @property
    def fonte(self):
        if not self.usati:
            return "assente"
        return "backup" if any(o == "backup" for o, _ in self.usati.values()) else "dati"

    @property
    def aggiornati_il(self):
        return iso(max(m for _, m in self.usati.values())) if self.usati else None


def campo(riga, i):
    return riga[i].strip() if i < len(riga) else ""


def avviso_malformate(avvisi, nome, n):
    if n:
        avvisi.append(f"{nome}: {n} righe malformate saltate")


# ---------------------------------------------------------------- dati

def raccolta_di(percorso):
    if not percorso.startswith(DOCS_PREFIX):
        return None
    parti = percorso[len(DOCS_PREFIX):].split("/")
    return parti[0] if len(parti) > 1 and parti[0] else None


def calcola_libreria(f):
    pos = {}
    scartate = 0
    for r in f.righe("posizioni.tsv"):
        if len(r) < 6 or intero(r[3]) is None:
            scartate += 1
            continue
        pos[r[0]] = r
    libri, scart_lib = [], 0
    for r in f.righe("libreria.tsv"):
        if len(r) < 5 or not r[0]:
            scart_lib += 1
            continue
        p = pos.get(r[0])
        perc = max(0, min(100, intero(p[3], 0))) if p else 0
        ultima = intero(p[4]) if p else None
        pagine = intero(p[5]) if p else None
        if not pagine:
            pagine = intero(campo(r, 7)) or None
        libri.append({
            "id": id_libro(r[0]),
            "titolo": campo(r, 3),
            "autore": campo(r, 4),
            "editore": campo(r, 6),
            "raccolta": raccolta_di(r[0]),
            "percorso": r[0],
            "pagine": pagine,
            "percentuale": perc,
            "ultima_lettura": iso(ultima) if ultima else None,
            "stato": "finito" if perc >= 100 else "in_lettura" if perc > 0 else "non_iniziato",
            "_ts": ultima or 0,
        })
    avviso_malformate(f.avvisi, "posizioni.tsv", scartate)
    avviso_malformate(f.avvisi, "libreria.tsv", scart_lib)
    libri.sort(key=lambda b: (-b["_ts"], b["titolo"].lower()))
    for b in libri:
        del b["_ts"]
    conta = {}
    for b in libri:
        if b["raccolta"]:
            conta[b["raccolta"]] = conta.get(b["raccolta"], 0) + 1
    for r in f.righe("elenco_raccolte.tsv", opzionale=True):  # raccolte note al motore, anche vuote
        if r[0].strip():
            conta.setdefault(r[0].strip(), 0)
    raccolte = [{"nome": n, "libri": c} for n, c in sorted(conta.items())]
    return libri, raccolte


def chiave(titolo, autore):
    return (titolo.strip().casefold(), autore.strip().casefold())


def calcola_letti(f, anno=None):
    voti = {}
    scart_v = 0
    for r in f.righe("voti.tsv"):
        v = intero(campo(r, 2))
        if len(r) < 3 or v is None:
            scart_v += 1
            continue
        voti[chiave(r[0], r[1])] = v / 2
    avviso_malformate(f.avvisi, "voti.tsv", scart_v)
    letti, scart = [], 0
    for r in f.righe("storico.tsv"):
        if len(r) < 2 or not r[0].strip():
            scart += 1
            continue
        data = campo(r, 3) or None
        prec = None
        if data:
            if re.fullmatch(r"\d{4}-\d{2}-\d{2}", data):
                prec = "giorno"
            elif re.fullmatch(r"\d{4}-\d{2}", data):
                prec = "mese"
            elif re.fullmatch(r"\d{4}", data):
                prec = "anno"
            else:
                data = None
        voto = voti.get(chiave(r[0], campo(r, 1)))
        if voto is None:
            s = campo(r, 5)
            try:
                voto = float(s) if s else None
            except ValueError:
                voto = None
        letti.append({
            "titolo": r[0].strip(),
            "autore": campo(r, 1),
            "editore": campo(r, 2),
            "finito_il": data,
            "precisione": prec,
            "pagine": intero(campo(r, 4)) or None,
            "voto": voto if voto else None,
            "isbn": campo(r, 6) or None,
        })
    avviso_malformate(f.avvisi, "storico.tsv", scart)
    if anno is not None:
        letti = [b for b in letti if b["finito_il"] and b["finito_il"][:4] == anno]
    letti.sort(key=lambda b: b["finito_il"] or "", reverse=True)
    per_anno = {}
    for b in letti:
        if b["finito_il"]:
            per_anno[b["finito_il"][:4]] = per_anno.get(b["finito_il"][:4], 0) + 1
    return letti, per_anno


def elenca_nuovi(cfg):
    """Solo i nomi (e stat) delle voci: i file non vengono mai aperti."""
    avvisi = []
    if not cfg.libri.is_dir():
        return False, [], ["Cartella dei libri nuovi assente."]
    file = []
    try:
        with os.scandir(cfg.libri) as it:
            for e in it:
                if e.name.startswith(".") or not e.is_file(follow_symlinks=False):
                    continue
                st = e.stat(follow_symlinks=False)
                file.append({
                    "nome": e.name,
                    "estensione": e.name.rsplit(".", 1)[-1].lower() if "." in e.name else "",
                    "byte": st.st_size,
                    "modificato": iso(st.st_mtime),
                })
    except OSError as exc:
        avvisi.append(f"Cartella dei libri nuovi non leggibile: {exc.strerror}")
    file.sort(key=lambda x: x["nome"].lower())
    return True, file, avvisi


# ---------------------------------------------------------------- risposte

def risposta_stato(cfg):
    f = Fonti(cfg)
    libri, _ = calcola_libreria(f)
    letti, _ = calcola_letti(f)
    _, nuovi, av_nuovi = elenca_nuovi(cfg)
    raggiungibile = kindle.kindle_collegato()  # solo ping
    return {
        "servizio": {"nome": "carbonella-pannello", "versione": VERSIONE, "sola_lettura": True,
                     "ora": iso(datetime.now().timestamp())},
        "kindle": {"raggiungibile": raggiungibile, "motivo": None if raggiungibile else MOTIVO_KINDLE,
                   "ultimo_backup": iso(f.backup_mtime) if f.backup_mtime else None},
        "dati": {"fonte": f.fonte, "aggiornati_il": f.aggiornati_il,
                 "libri_in_libreria": len(libri), "libri_letti": len(letti),
                 "libri_nuovi_da_caricare": len(nuovi)},
        "avvisi": f.avvisi + av_nuovi,
    }


def risposta_libreria(cfg):
    f = Fonti(cfg)
    libri, raccolte = calcola_libreria(f)
    return {"fonte": f.fonte, "totale": len(libri), "libri": libri, "raccolte": raccolte, "avvisi": f.avvisi}


def risposta_letti(cfg, anno):
    f = Fonti(cfg)
    letti, per_anno = calcola_letti(f, anno)
    return {"totale": len(letti), "libri": letti, "per_anno": per_anno, "avvisi": f.avvisi}


def risposta_nuovi(cfg):
    presente, file, avvisi = elenca_nuovi(cfg)
    return {"cartella_presente": presente, "totale": len(file), "file": file, "avvisi": avvisi}


def id_libro(percorso):
    return hashlib.sha1(percorso.encode("utf-8")).hexdigest()[:12]


def copertina_libro(cfg, asin):
    """(byte, tipo) della copertina del libro con questo id (campo `id` di /api/libreria), o None."""
    for r in Fonti(cfg).righe("libreria.tsv"):
        if r and r[0] and id_libro(r[0]) == asin:
            return copertine.copertina(r[0], cfg.libri, cfg.copertine)
    return None


def scritture_attive():
    return os.environ.get("CARBONELLA_SCRITTURE") == "1" and bool(os.environ.get("CARBONELLA_TOKEN"))


def risposta_kindle(cfg, backup_ora):
    """Stato attuale del Kindle: ping, spazio libero (df via SSH) e ultimo backup sul Mac."""
    collegato = kindle.kindle_collegato()
    libero = kindle.spazio_libero() if collegato else None
    ultimo = kindle.ultimo_backup_kindle(cfg.backup)
    return {
        "collegato": collegato,
        "spazio_libero_byte": libero,
        "ultimo_backup": ultimo.astimezone().isoformat(timespec="seconds") if ultimo else None,
        "scritture_attive": scritture_attive(),
        "backup": backup_ora.stato(),
    }


def file_statico(cfg, percorso_url):
    """Percorso di un file sotto static/ o None. Blocca traversal e symlink che escono da static/."""
    if percorso_url == "/":
        rel = "index.html"
    elif percorso_url.startswith("/static/"):
        rel = unquote(percorso_url[len("/static/"):])
    else:
        return None
    if not rel or "\0" in rel or "\\" in rel or any(p == ".." for p in rel.split("/")):
        return None
    try:
        radice = cfg.static.resolve(strict=True)
        p = (radice / rel).resolve(strict=True)
        p.relative_to(radice)
    except (OSError, ValueError, RuntimeError):
        return None
    return p if p.is_file() else None


ROTTE_MOTORE_POST = ("/api/kindle/sync", "/api/kindle/scrivania", "/api/kindle/raccolte")
ID_SYNC = re.compile(r"/api/kindle/sync/([0-9a-f]{12})")


class Handler(BaseHTTPRequestHandler):
    cfg = None
    backup_ora = None
    motore = None
    server_version = "CarbonellaPannello/" + VERSIONE

    def _json(self, stato, corpo):
        dati = json.dumps(corpo, ensure_ascii=False).encode("utf-8")
        self.send_response(stato)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Length", str(len(dati)))
        self.end_headers()
        if self.command != "HEAD":
            self.wfile.write(dati)

    def _statico(self, p):
        try:
            dati = p.read_bytes()
        except OSError:
            return self._errore(404, "non_trovato", "Percorso sconosciuto.")
        tipo = mimetypes.guess_type(p.name)[0] or "application/octet-stream"
        if tipo.startswith("text/") or tipo in ("application/javascript", "application/json"):
            tipo += "; charset=utf-8"
        self.send_response(200)
        self.send_header("Content-Type", tipo)
        self.send_header("Cache-Control", "no-store")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header("Content-Length", str(len(dati)))
        self.end_headers()
        self.wfile.write(dati)

    def _immagine(self, dati, tipo):
        self.send_response(200)
        self.send_header("Content-Type", tipo)
        self.send_header("Cache-Control", "private, max-age=300")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header("Content-Length", str(len(dati)))
        self.end_headers()
        self.wfile.write(dati)

    def _errore(self, stato, codice, messaggio):
        self._json(stato, {"errore": codice, "messaggio": messaggio})

    def do_GET(self):
        porta = self.server.server_address[1]
        if self.headers.get("Host", "") not in (f"127.0.0.1:{porta}", f"localhost:{porta}"):
            return self._errore(403, "host_non_ammesso", "Indirizzo non ammesso.")
        url = urlsplit(self.path)
        query = parse_qs(url.query)
        try:
            if url.path in ("/api/stelle", "/api/in-evidenza"):
                return self._non_ammesso()
            if url.path in ("/api/raccolte", "/api/backup-ora"):
                return self._non_ammesso()
            if url.path == "/api/kindle":
                return self._json(200, risposta_kindle(self.cfg, self.backup_ora))
            if url.path in ROTTE_MOTORE_POST:
                return self._non_ammesso()
            if url.path == "/api/kindle/stato":
                return self._json(200, self.motore.stato())
            if url.path == "/api/kindle/libri":
                return self._json(200, self.motore.libri())
            if url.path.startswith("/api/kindle/sync/"):
                m = ID_SYNC.fullmatch(url.path)
                s = self.motore.stato_sync(m.group(1)) if m else None
                if s is None:
                    return self._errore(404, "sync_sconosciuto", "Sync sconosciuto.")
                return self._json(200, s)
            if url.path == "/api/stato":
                return self._json(200, risposta_stato(self.cfg))
            if url.path == "/api/libreria":
                return self._json(200, risposta_libreria(self.cfg))
            if url.path == "/api/letti":
                anno = query.get("anno", [None])[0]
                if anno is not None and not re.fullmatch(r"\d{4}", anno):
                    return self._errore(400, "parametro_non_valido", "Il parametro anno deve avere 4 cifre.")
                return self._json(200, risposta_letti(self.cfg, anno))
            if url.path == "/api/nuovi":
                return self._json(200, risposta_nuovi(self.cfg))
            if url.path == "/api/copertina":
                asin = query.get("asin", [""])[0]
                if not re.fullmatch(r"[0-9a-f]{12}", asin):
                    return self._errore(400, "parametro_non_valido", "Il parametro asin deve essere l'id del libro.")
                trovata = copertina_libro(self.cfg, asin)
                if trovata is None:
                    return self._errore(404, "copertina_assente", "Copertina non disponibile.")
                return self._immagine(*trovata)
        except Exception as exc:  # mai far cadere il servizio per un file strano
            sys.stderr.write(f"errore interno: {exc!r}\n")
            return self._errore(500, "errore_interno", "Errore nella lettura dei dati.")
        p = file_statico(self.cfg, url.path)
        if p is not None:
            return self._statico(p)
        self._errore(404, "non_trovato", "Percorso sconosciuto.")

    def _non_ammesso(self):
        self._errore(405, "metodo_non_ammesso", "Il servizio è in sola lettura: solo GET.")

    def do_POST(self):
        porta = self.server.server_address[1]
        if self.headers.get("Host", "") not in (f"127.0.0.1:{porta}", f"localhost:{porta}"):
            return self._errore(403, "host_non_ammesso", "Indirizzo non ammesso.")
        percorso_api = urlsplit(self.path).path
        if percorso_api not in ("/api/stelle", "/api/raccolte", "/api/in-evidenza", "/api/backup-ora",
                                *ROTTE_MOTORE_POST):
            return self._non_ammesso()
        if os.environ.get("CARBONELLA_SCRITTURE") != "1":
            return self._non_ammesso()
        if percorso_api in ROTTE_MOTORE_POST and not SCRITTURE_V1:
            return self._non_ammesso()
        token = os.environ.get("CARBONELLA_TOKEN", "")
        if not token or not hmac.compare_digest(self.headers.get("X-Carbonella-Token", ""), token):
            return self._errore(403, "token_non_valido", "Token non valido.")
        if percorso_api == "/api/backup-ora":
            return self._backup_ora()
        if percorso_api in ROTTE_MOTORE_POST:
            return self._motore_post(percorso_api)
        try:
            lunghezza = int(self.headers.get("Content-Length", "0"))
            payload = json.loads(self.rfile.read(lunghezza))
            asin = payload.get("asin")
            if not isinstance(asin, str) or not asin.strip():
                raise ValueError
            if percorso_api == "/api/stelle":
                stelle = payload.get("stelle")
                if type(stelle) is not int or not 0 <= stelle <= 10:
                    raise ValueError
            else:
                if percorso_api == "/api/in-evidenza":
                    in_evidenza = payload.get("in_evidenza")
                    if type(in_evidenza) is not bool:
                        raise ValueError
                else:
                    raccolta = payload.get("raccolta")
                    if not isinstance(raccolta, str) or not raccolta.strip():
                        raise ValueError
        except (ValueError, TypeError, json.JSONDecodeError):
            return self._errore(400, "corpo_non_valido", "Corpo JSON non valido.")
        from strumenti.scrittura_sicura import backup_dati, scrivi_tsv_atomico
        nome_file = {"/api/stelle": "voti.tsv", "/api/raccolte": "raccolte.tsv",
                     "/api/in-evidenza": "in_evidenza.tsv"}[percorso_api]
        percorso = self.cfg.dati / nome_file
        backup_dati(os.environ.get("CARBONELLA_DATI", self.cfg.dati), os.environ.get("CARBONELLA_BACKUP", self.cfg.backup))
        import csv
        try:
            with percorso.open(encoding="utf-8", newline="") as stream:
                righe = list(csv.reader(stream, delimiter="\t"))
        except FileNotFoundError:
            intestazione = ["asin", "stelle"] if percorso_api == "/api/stelle" else ["asin", "in_evidenza"] if percorso_api == "/api/in-evidenza" else ["asin", "raccolta"]
            righe = [intestazione]
        if not righe:
            righe = [intestazione]
        for riga in righe[1:]:
            if riga and riga[0] == asin:
                riga[1] = str(stelle) if percorso_api == "/api/stelle" else str(in_evidenza).lower() if percorso_api == "/api/in-evidenza" else raccolta
                break
        else:
            valore = str(stelle) if percorso_api == "/api/stelle" else str(in_evidenza).lower() if percorso_api == "/api/in-evidenza" else raccolta
            righe.append([asin, valore])
        scrivi_tsv_atomico(percorso, righe)
        self._json(200, {"ok": True})

    def _motore_post(self, percorso_api):
        try:
            if percorso_api == "/api/kindle/sync":
                return self._json(202, {"id": self.motore.avvia_sync()})
            try:
                lunghezza = int(self.headers.get("Content-Length", "0"))
                if not 0 < lunghezza <= 64 * 1024:
                    raise ValueError
                corpo = json.loads(self.rfile.read(lunghezza))
                if not isinstance(corpo, dict):
                    raise ValueError
            except (ValueError, TypeError, json.JSONDecodeError):
                return self._errore(400, "corpo_non_valido", "Corpo JSON non valido.")
            if percorso_api == "/api/kindle/scrivania":
                return self._json(200, self.motore.imposta_scrivania(corpo.get("ids")))
            return self._json(200, self.motore.raccolte(corpo))
        except ErroreMotore as exc:
            return self._errore(exc.stato, exc.codice, exc.messaggio)
        except Exception as exc:
            sys.stderr.write(f"motore: {exc.__class__.__name__}\n")
            return self._errore(500, "errore_interno", "Errore interno.")

    def _backup_ora(self):
        """Copia /mnt/us/carbonella del Kindle sul Mac. Risponde 202 e lavora in un thread."""
        if not kindle.kindle_collegato():
            return self._errore(409, "kindle_non_collegato", "Kindle non collegato: collegalo e riprova.")
        try:
            avviato, valore = self.backup_ora.avvia(self.cfg.backup)
        except OSError as exc:
            sys.stderr.write(f"backup: {exc!r}\n")
            return self._errore(500, "errore_interno", "Impossibile creare la cartella del backup.")
        if not avviato:
            messaggi = {"backup_in_corso": "C'è già un backup in corso.",
                        "cartella_esistente": "Esiste già un backup di questo minuto: riprova tra poco."}
            return self._errore(409, valore, messaggi[valore])
        self._json(202, {"ok": True, "stato": "in_corso", "cartella": valore})

    do_PUT = do_DELETE = do_PATCH = do_HEAD = do_OPTIONS = _non_ammesso

    def log_message(self, fmt, *args):
        sys.stderr.write("%s %s\n" % (self.log_date_time_string(), fmt % args))


def crea_server(cfg, porta=PORT, device=None):
    motore = Motore(cfg, device if device is not None else KindleSSH())
    h = type("H", (Handler,), {"cfg": cfg, "backup_ora": kindle.BackupOra(), "motore": motore})
    return ThreadingHTTPServer((HOST, porta), h)


if __name__ == "__main__":
    srv = crea_server(Config.da_ambiente())
    print(f"Pannello Carbonella (sola lettura) su http://{HOST}:{srv.server_address[1]}")
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        pass
