"""Motore Kindle con un KindleDevice FINTO: nessun comando raggiunge il Kindle.

Le classi Http* aprono una porta locale su 127.0.0.1 (porta 0, scelta dal sistema).
"""
import http.client
import json
import os
import sys
import tempfile
import threading
import time
import unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import server  # noqa: E402
from strumenti import motore_kindle  # noqa: E402
from strumenti.motore_kindle import ErroreMotore, KindleDevice, Motore, id_da_nome  # noqa: E402

LIBRI = [f"Libro {i} B0000000{i:02d}.epub" for i in range(1, 8)]  # 7 libri con ASIN
SENZA_ASIN = "Racconti senza codice.epub"


class FintoKindle(KindleDevice):
    """Kindle in memoria. Registra le chiamate in ordine; non cancella mai sul Mac."""

    def __init__(self, libri=(), voti=None, backup_ok=True, connesso=True, attesa=None):
        self.libri = {n: b"kindle:" + n.encode() for n in libri}
        self.voti = voti or {}
        self.backup_ok = backup_ok
        self._connesso = connesso
        self.attesa = attesa  # threading.Event: il backup aspetta finché non è impostato
        self.chiamate = []
        self.scrivania = None

    def connesso(self):
        return self._connesso

    def backup(self, cartella_backup):
        self.chiamate.append("backup")
        if self.attesa:
            self.attesa.wait(5)
        if not self.backup_ok:
            raise RuntimeError("disco pieno")
        d = Path(cartella_backup) / "carbonella-20261210-1200" / "carbonella"
        d.mkdir(parents=True, exist_ok=True)
        return d.parent.name

    def elenca_libri(self):
        return sorted(self.libri)

    def applica_scrivania(self, voci):
        self.chiamate.append("scrivania")
        self.scrivania = voci

    def carica(self, sorgente, raccolta):
        self.chiamate.append(("carica", sorgente.name))
        self.libri[sorgente.name] = Path(sorgente).read_bytes()

    def scarica(self, nome, destinazione):
        self.chiamate.append(("scarica", nome))
        assert not Path(destinazione).exists()
        Path(destinazione).write_bytes(self.libri[nome])

    def togli(self, nome):
        self.chiamate.append(("togli", nome))
        del self.libri[nome]

    def leggi_voti_progressi(self):
        self.chiamate.append("voti")
        return self.voti


class Base(unittest.TestCase):
    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self._tmp.cleanup)
        t = Path(self._tmp.name)
        self.cfg = server.Config(dati=t / "dati", backup=t / "backup", libri=t / "libri", static=t / "static")
        self.cfg.dati.mkdir()
        self.cfg.libri.mkdir()
        for n in LIBRI[:6] + [SENZA_ASIN]:
            (self.cfg.libri / n).write_bytes(b"mac:" + n.encode())
        (self.cfg.dati / "libreria.tsv").write_text(
            f"/mnt/us/documents/{LIBRI[0]}\t1\t1\tPrimo\tAutrice Uno\t1\t\t\n", encoding="utf-8")

    def ids(self, n=5):
        return [id_da_nome(x) for x in LIBRI[:n]]

    def file_mac(self):
        return {p.name: p.read_bytes() for p in self.cfg.libri.iterdir()}


# ------------------------------------------------------------------ motore, senza rete

class Identita(unittest.TestCase):
    def test_asin_dal_nome(self):
        self.assertEqual(id_da_nome("Libro B000000001.epub"), "B000000001")
        self.assertEqual(id_da_nome("libro_b0abcdefgh.azw3"), "B0ABCDEFGH")

    def test_hash_stabile_senza_asin(self):
        a = id_da_nome(SENZA_ASIN)
        self.assertEqual(a, id_da_nome(SENZA_ASIN))
        self.assertNotEqual(a, id_da_nome("Altro.epub"))
        self.assertTrue(a.startswith("f"))


class Scrivania(Base):
    def setUp(self):
        super().setUp()
        self.m = Motore(self.cfg, FintoKindle())

    def test_cinque_id_unici(self):
        self.m.imposta_scrivania(self.ids())
        self.assertEqual(self.m.scrivania(), self.ids())

    def test_non_cinque_400(self):
        for ids in ([], self.ids(4), self.ids(6), self.ids(4) + [self.ids(1)[0]], "abc", [1, 2, 3, 4, 5]):
            with self.subTest(ids=ids), self.assertRaises(ErroreMotore) as e:
                self.m.imposta_scrivania(ids)
            self.assertEqual(e.exception.stato, 400)
        self.assertEqual(self.m.scrivania(), [])

    def test_id_sconosciuto_400(self):
        with self.assertRaises(ErroreMotore) as e:
            self.m.imposta_scrivania(self.ids(4) + ["B0ZZZZZZZZ"])
        self.assertEqual(e.exception.stato, 400)

    def test_scrittura_con_backup(self):
        self.m.imposta_scrivania(self.ids())
        backup = [p for p in self.cfg.backup.iterdir() if p.is_dir()]
        self.assertTrue(backup)


class Raccolte(Base):
    def setUp(self):
        super().setUp()
        self.m = Motore(self.cfg, FintoKindle())

    def test_crea_sposta_rinomina(self):
        self.m.raccolte({"azione": "crea", "nome": "Filosofia"})
        id1 = self.ids(1)[0]
        self.m.raccolte({"azione": "sposta", "id": id1, "raccolta": "Filosofia"})
        self.assertEqual({b["id"]: b["raccolta"] for b in self.m.libri()}[id1], "Filosofia")
        self.m.raccolte({"azione": "rinomina", "da": "Filosofia", "a": "Saggi"})
        self.assertEqual({b["id"]: b["raccolta"] for b in self.m.libri()}[id1], "Saggi")
        self.m.raccolte({"azione": "sposta", "id": id1, "raccolta": None})
        self.assertIsNone({b["id"]: b["raccolta"] for b in self.m.libri()}[id1])

    def test_errori(self):
        casi = [
            ({"azione": "boh"}, 400),
            ({"azione": "crea", "nome": ""}, 400),
            ({"azione": "crea", "nome": "a/b"}, 400),
            ({"azione": "rinomina", "da": "Manca", "a": "X"}, 404),
            ({"azione": "sposta", "id": "B0ZZZZZZZZ", "raccolta": None}, 400),
            ({"azione": "sposta", "id": self.ids(1)[0], "raccolta": "Manca"}, 404),
        ]
        for corpo, stato in casi:
            with self.subTest(corpo=corpo), self.assertRaises(ErroreMotore) as e:
                self.m.raccolte(corpo)
            self.assertEqual(e.exception.stato, stato)

    def test_doppione_409(self):
        self.m.raccolte({"azione": "crea", "nome": "Poesia"})
        with self.assertRaises(ErroreMotore) as e:
            self.m.raccolte({"azione": "crea", "nome": "Poesia"})
        self.assertEqual(e.exception.stato, 409)


class Sync(Base):
    def attendi(self, m, id_):
        for _ in range(200):
            s = m.stato_sync(id_)
            if s["stato"] != "in_corso":
                return s
            time.sleep(0.02)
        self.fail("sync non terminato")

    def motore(self, **kw):
        kw.setdefault("libri", [LIBRI[0], LIBRI[5], LIBRI[6]])  # 6 è solo sul Kindle
        self.dev = FintoKindle(**kw)
        m = Motore(self.cfg, self.dev)
        m.imposta_scrivania(self.ids())
        return m

    def test_backup_prima_di_scrivere(self):
        m = self.motore()
        s = self.attendi(m, m.avvia_sync())
        self.assertEqual(s["stato"], "riuscito", s)
        self.assertEqual(self.dev.chiamate[0], "backup")
        self.assertEqual(self.dev.chiamate[1], "scrivania")
        self.assertEqual(self.dev.chiamate[-1], "voti")

    def test_backup_fallito_ferma_tutto(self):
        m = self.motore(backup_ok=False)
        prima = dict(self.dev.libri)
        s = self.attendi(m, m.avvia_sync())
        self.assertEqual(s["stato"], "fallito")
        self.assertIn("Backup", s["riepilogo"]["errore"])
        self.assertEqual(self.dev.chiamate, ["backup"])
        self.assertEqual(self.dev.libri, prima)
        self.assertIsNone(m.ultimo_sync())

    def test_solo_scrivania_sul_kindle_e_niente_cancellato(self):
        mac_prima = self.file_mac()
        m = self.motore()
        s = self.attendi(m, m.avvia_sync())
        self.assertEqual(s["stato"], "riuscito", s)
        self.assertEqual(set(self.dev.libri), set(LIBRI[:5]))
        mac_dopo = self.file_mac()
        for nome, dati in mac_prima.items():  # nessun file del Mac sparisce o cambia
            self.assertEqual(mac_dopo[nome], dati)
        self.assertIn(LIBRI[6], mac_dopo)  # tolto dal Kindle -> copiato sul Mac prima
        i_scarica = self.dev.chiamate.index(("scarica", LIBRI[6]))
        i_togli = self.dev.chiamate.index(("togli", LIBRI[6]))
        self.assertLess(i_scarica, i_togli)
        self.assertNotIn(("scarica", LIBRI[5]), self.dev.chiamate)  # il Mac ha già la copia
        libri = {b["file"]: b for b in m.libri()}
        self.assertTrue(libri[LIBRI[0]]["sul_kindle"])
        self.assertFalse(libri[LIBRI[5]]["sul_kindle"])
        self.assertIsNotNone(m.ultimo_sync())

    def test_rimesso_in_scrivania_torna_sul_kindle(self):
        m = self.motore()
        self.attendi(m, m.avvia_sync())
        self.assertNotIn(LIBRI[5], self.dev.libri)
        m.imposta_scrivania(self.ids(4) + [id_da_nome(LIBRI[5])])
        s = self.attendi(m, m.avvia_sync())
        self.assertEqual(s["stato"], "riuscito", s)
        self.assertIn(LIBRI[5], self.dev.libri)
        self.assertNotIn(LIBRI[4], self.dev.libri)
        self.assertTrue((self.cfg.libri / LIBRI[4]).is_file())

    def test_scarica_fallita_non_toglie(self):
        m = self.motore()
        self.dev.scarica = lambda nome, dest: None  # non scrive niente sul Mac
        s = self.attendi(m, m.avvia_sync())
        self.assertEqual(s["stato"], "fallito")
        self.assertIn(LIBRI[6], self.dev.libri)
        self.assertNotIn(("togli", LIBRI[6]), self.dev.chiamate)
        self.assertFalse((self.cfg.libri / LIBRI[6]).exists())

    def test_mac_vince_sui_voti(self):
        (self.cfg.dati / "voti.tsv").write_text("Primo\tAutrice Uno\t8\n", encoding="utf-8")
        voti = {LIBRI[0]: {"voto": 2, "progresso": 40}, LIBRI[1]: {"voto": 6, "progresso": 75}}
        m = self.motore(voti=voti)
        s = self.attendi(m, m.avvia_sync())
        self.assertEqual(s["stato"], "riuscito", s)
        self.assertEqual(s["riepilogo"]["voti_ignorati_mac"], 1)
        self.assertEqual(s["riepilogo"]["voti_importati"], 1)
        libri = {b["file"]: b for b in m.libri()}
        self.assertIsNone(libri[LIBRI[0]]["voto_kindle"])
        self.assertEqual(libri[LIBRI[1]]["voto_kindle"], 6)
        self.assertEqual(libri[LIBRI[1]]["progresso"], 75)
        self.assertEqual((self.cfg.dati / "voti.tsv").read_text(encoding="utf-8"), "Primo\tAutrice Uno\t8\n")

    def test_mac_vince_anche_con_voto_per_asin(self):
        id2 = self.ids(2)[1]
        (self.cfg.dati / "voti.tsv").write_text(f"asin\tstelle\n{id2}\t3\n", encoding="utf-8")
        m = self.motore(voti={LIBRI[1]: {"voto": 9, "progresso": 10}})
        s = self.attendi(m, m.avvia_sync())
        self.assertEqual(s["riepilogo"]["voti_ignorati_mac"], 1)
        self.assertIsNone({b["id"]: b for b in m.libri()}[id2]["voto_kindle"])

    def test_doppio_sync_409(self):
        attesa = threading.Event()
        m = self.motore(attesa=attesa)
        id_ = m.avvia_sync()
        with self.assertRaises(ErroreMotore) as e:
            m.avvia_sync()
        self.assertEqual(e.exception.stato, 409)
        with self.assertRaises(ErroreMotore) as e:
            m.imposta_scrivania(self.ids())
        self.assertEqual(e.exception.stato, 409)
        attesa.set()
        self.assertEqual(self.attendi(m, id_)["stato"], "riuscito")
        self.attendi(m, m.avvia_sync())  # finito il primo, il secondo parte

    def test_senza_scrivania_non_tocca_il_kindle(self):
        self.dev = FintoKindle(libri=[LIBRI[0]])
        m = Motore(self.cfg, self.dev)
        s = self.attendi(m, m.avvia_sync())
        self.assertEqual(s["stato"], "fallito")
        self.assertEqual(self.dev.chiamate, [])

    def test_kindle_non_collegato(self):
        m = self.motore(connesso=False)
        s = self.attendi(m, m.avvia_sync())
        self.assertEqual(s["stato"], "fallito")
        self.assertEqual(self.dev.chiamate, [])


# ------------------------------------------------------------------ HTTP (porta locale)

class Http(Base):
    def setUp(self):
        super().setUp()
        self.attesa = threading.Event()
        self.attesa.set()
        self.dev = FintoKindle(libri=[LIBRI[0]], attesa=self.attesa)
        self.srv = server.crea_server(self.cfg, 0, device=self.dev)
        self.porta = self.srv.server_address[1]
        threading.Thread(target=self.srv.serve_forever, daemon=True).start()
        self.addCleanup(self.srv.server_close)
        self.addCleanup(self.srv.shutdown)
        e = mock.patch.dict(os.environ, {"CARBONELLA_SCRITTURE": "1", "CARBONELLA_TOKEN": "token-finto"})
        e.start()
        self.addCleanup(e.stop)

    def req(self, path, metodo="GET", corpo=None, token="token-finto"):
        c = http.client.HTTPConnection("127.0.0.1", self.porta, timeout=5)
        h = {"Host": f"127.0.0.1:{self.porta}", "Content-Type": "application/json"}
        if token:
            h["X-Carbonella-Token"] = token
        dati = json.dumps(corpo).encode() if corpo is not None else (b"{}" if metodo == "POST" else None)
        c.request(metodo, path, body=dati, headers=h)
        r = c.getresponse()
        out = json.loads(r.read() or b"null")
        c.close()
        return r.status, out

    def test_stato(self):
        st, corpo = self.req("/api/kindle/stato")
        self.assertEqual(st, 200)
        self.assertEqual(set(corpo), {"connesso", "ultimo_sync", "backup_ultimo"})
        self.assertTrue(corpo["connesso"])

    def test_libri(self):
        st, corpo = self.req("/api/kindle/libri")
        self.assertEqual(st, 200)
        self.assertEqual(len(corpo), 7)
        self.assertEqual(set(corpo[0]), {"id", "titolo", "autore", "file", "raccolta",
                                         "sul_kindle", "progresso", "voto_kindle"})

    @unittest.skipUnless(server.SCRITTURE_V1, "scritture escluse dalla v1.0 (SCRITTURE_V1=False)")
    def test_scrivania_400_e_200(self):
        st, corpo = self.req("/api/kindle/scrivania", "POST", {"ids": self.ids(4)})
        self.assertEqual(st, 400)
        self.assertIn("errore", corpo)
        st, _ = self.req("/api/kindle/scrivania", "POST", {"ids": self.ids()})
        self.assertEqual(st, 200)

    @unittest.skipUnless(server.SCRITTURE_V1, "scritture escluse dalla v1.0 (SCRITTURE_V1=False)")
    def test_raccolte(self):
        st, _ = self.req("/api/kindle/raccolte", "POST", {"azione": "crea", "nome": "Filosofia"})
        self.assertEqual(st, 200)
        st, corpo = self.req("/api/kindle/raccolte", "POST", {"azione": "vola"})
        self.assertEqual(st, 400)
        self.assertEqual(corpo["errore"], "azione_non_valida")

    @unittest.skipUnless(server.SCRITTURE_V1, "scritture escluse dalla v1.0 (SCRITTURE_V1=False)")
    def test_sync_202_poi_409_poi_stato(self):
        self.req("/api/kindle/scrivania", "POST", {"ids": self.ids()})
        self.attesa.clear()
        st, corpo = self.req("/api/kindle/sync", "POST")
        self.assertEqual(st, 202)
        id_ = corpo["id"]
        st, corpo = self.req("/api/kindle/sync", "POST")
        self.assertEqual(st, 409)
        self.assertEqual(corpo["errore"], "sync_in_corso")
        self.attesa.set()
        for _ in range(200):
            st, corpo = self.req(f"/api/kindle/sync/{id_}")
            if corpo["stato"] != "in_corso":
                break
            time.sleep(0.02)
        self.assertEqual(st, 200)
        self.assertEqual(corpo["stato"], "riuscito", corpo)
        self.assertIn("riepilogo", corpo)
        self.assertEqual(self.req("/api/kindle/sync/000000000000")[0], 404)

    @unittest.skipUnless(server.SCRITTURE_V1, "scritture escluse dalla v1.0 (SCRITTURE_V1=False)")
    def test_post_senza_token_403(self):
        for rotta in ("/api/kindle/sync", "/api/kindle/scrivania", "/api/kindle/raccolte"):
            with self.subTest(rotta=rotta):
                self.assertEqual(self.req(rotta, "POST", token=None)[0], 403)
        self.assertEqual(self.dev.chiamate, [])

    def test_scritture_v1_sempre_405(self):
        # flag e token validi, ma in v1.0 le scritture del motore restano spente
        for rotta in ("/api/kindle/sync", "/api/kindle/scrivania", "/api/kindle/raccolte"):
            with self.subTest(rotta=rotta):
                self.assertEqual(self.req(rotta, "POST", {"ids": []})[0], 405)
        self.assertEqual(self.dev.chiamate, [])

    def test_post_senza_flag_405(self):
        with mock.patch.dict(os.environ, {"CARBONELLA_SCRITTURE": "0"}):
            self.assertEqual(self.req("/api/kindle/sync", "POST")[0], 405)
        self.assertEqual(self.dev.chiamate, [])

    def test_get_su_rotte_post_405(self):
        for rotta in ("/api/kindle/sync", "/api/kindle/scrivania", "/api/kindle/raccolte"):
            with self.subTest(rotta=rotta):
                self.assertEqual(self.req(rotta)[0], 405)


class KindleSSHNonUsatoNeiTest(unittest.TestCase):
    def test_crea_server_di_default_usa_ssh(self):
        # Verifica solo la scelta della classe: nessun metodo del dispositivo viene chiamato.
        with tempfile.TemporaryDirectory() as t:
            cfg = server.Config(dati=Path(t), backup=Path(t), libri=Path(t), static=Path(t))
            srv = server.crea_server(cfg, 0)
            try:
                self.assertIsInstance(srv.RequestHandlerClass.motore.device, motore_kindle.KindleSSH)
            finally:
                srv.server_close()


if __name__ == "__main__":
    unittest.main()
