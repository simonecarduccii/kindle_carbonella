"""Test del backend del pannello con dati FINTI in cartelle temporanee."""
import http.client
import json
import os
import sys
import tempfile
import threading
import unittest
from unittest import mock
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import server  # noqa: E402

DOC = "/mnt/us/documents/"
LIBRERIA = (
    f"{DOC}Filosofia/prova.epub\t100\t1\tIl Libro di Prova\tAnna Finta\t5000\tEdizioni Esempio\t210\n"
    f"{DOC}appunti.txt\t10\t1\tAppunti Finti\t\t100\t\t0\n"
    "riga rotta\n"
)
POSIZIONI = f"{DOC}Filosofia/prova.epub\t3\t100\t35\t1796760600\t210\n"
STORICO = (
    "# commento\n"
    "Il Libro di Prova\tAnna Finta\tEdizioni Esempio\t2026-11-16\t210\t4\t\n"
    "Romanzo Inventato\tBruno Immaginario\t\t2026-08\t\t\t\n"
    "Vecchio Finto\tCarla Inesistente\t\t2025\t\t3\t978000\n"
)
VOTI = "il libro di prova\tanna finta\t9\n"


def scrivi(cartella, nome, testo):
    Path(cartella).mkdir(parents=True, exist_ok=True)
    (Path(cartella) / nome).write_text(testo, encoding="utf-8")


class Base(unittest.TestCase):
    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        t = Path(self._tmp.name)
        self.t = t
        self.cfg = server.Config(dati=t / "dati", backup=t / "backup", libri=t / "libri", static=t / "static")
        self.ping = mock.patch.object(server.kindle, "kindle_collegato", return_value=False)
        self.ping.start()  # mai il ping vero nei test
        self.srv = server.crea_server(self.cfg, 0)
        self.porta = self.srv.server_address[1]
        threading.Thread(target=self.srv.serve_forever, daemon=True).start()

    def tearDown(self):
        self.ping.stop()
        self.srv.shutdown()
        self.srv.server_close()
        self._tmp.cleanup()

    def req(self, path, metodo="GET", host=None):
        c = http.client.HTTPConnection("127.0.0.1", self.porta)
        c.putrequest(metodo, path, skip_host=True)
        c.putheader("Host", host or f"127.0.0.1:{self.porta}")
        c.endheaders()
        r = c.getresponse()
        corpo = r.read()
        c.close()
        return r, corpo

    def get(self, path, **kw):
        r, corpo = self.req(path, **kw)
        return r.status, json.loads(corpo)

    def dati_finti(self):
        d = self.t / "dati"
        scrivi(d, "libreria.tsv", LIBRERIA)
        scrivi(d, "posizioni.tsv", POSIZIONI)
        scrivi(d, "storico.tsv", STORICO)
        scrivi(d, "voti.tsv", VOTI)
        scrivi(d, "letture.tsv", "")


class TestApi(Base):
    def test_libreria(self):
        self.dati_finti()
        st, j = self.get("/api/libreria")
        self.assertEqual(st, 200)
        self.assertEqual(j["fonte"], "dati")
        self.assertEqual([b["titolo"] for b in j["libri"]], ["Il Libro di Prova", "Appunti Finti"])
        b = j["libri"][0]
        self.assertEqual((b["raccolta"], b["percentuale"], b["stato"], b["pagine"]), ("Filosofia", 35, "in_lettura", 210))
        self.assertEqual(len(b["id"]), 12)
        self.assertIsNone(j["libri"][1]["raccolta"])
        self.assertEqual(j["libri"][1]["stato"], "non_iniziato")
        self.assertIsNone(j["libri"][1]["ultima_lettura"])
        self.assertEqual(j["raccolte"], [{"nome": "Filosofia", "libri": 1}])
        self.assertTrue(any("malformate" in a for a in j["avvisi"]))

    def test_letti_voti_e_anno(self):
        self.dati_finti()
        st, j = self.get("/api/letti")
        self.assertEqual([b["titolo"] for b in j["libri"]], ["Il Libro di Prova", "Romanzo Inventato", "Vecchio Finto"])
        self.assertEqual(j["libri"][0]["voto"], 4.5)  # voti.tsv vince sullo storico
        self.assertEqual(j["libri"][0]["precisione"], "giorno")
        self.assertEqual(j["libri"][1]["precisione"], "mese")
        self.assertIsNone(j["libri"][1]["voto"])
        self.assertEqual(j["libri"][2]["voto"], 3.0)
        self.assertEqual(j["per_anno"], {"2026": 2, "2025": 1})
        _, j = self.get("/api/letti?anno=2026")
        self.assertEqual(j["totale"], 2)
        st, j = self.get("/api/letti?anno=abc")
        self.assertEqual((st, j["errore"]), (400, "parametro_non_valido"))

    def test_nuovi_cartella_assente_non_creata(self):
        st, j = self.get("/api/nuovi")
        self.assertEqual(st, 200)
        self.assertFalse(j["cartella_presente"])
        self.assertEqual(j["file"], [])
        self.assertFalse((self.t / "libri").exists())

    def test_nuovi_solo_elenco(self):
        L = self.t / "libri"
        L.mkdir()
        (L / "b.txt").write_bytes(b"x" * 5)
        (L / "a.EPUB").write_bytes(b"yy")
        (L / ".nascosto").write_bytes(b"")
        (L / "sotto").mkdir()
        _, j = self.get("/api/nuovi")
        self.assertTrue(j["cartella_presente"])
        self.assertEqual([(f["nome"], f["estensione"], f["byte"]) for f in j["file"]], [("a.EPUB", "epub", 2), ("b.txt", "txt", 5)])

    def test_nuovi_non_apre_i_file(self):
        L = self.t / "libri"
        L.mkdir()
        (L / "a.epub").write_bytes(b"zz")
        aperti = []
        orig_open = open

        def spia(*a, **k):
            aperti.append(a[0])
            return orig_open(*a, **k)

        import builtins
        builtins.open = spia
        try:
            self.get("/api/nuovi")
        finally:
            builtins.open = orig_open
        self.assertFalse([a for a in aperti if "a.epub" in str(a)])

    def test_fallback_backup(self):
        b = self.t / "backup"
        scrivi(b / "carbonella-20261201-1000" / "carbonella" / "dati", "libreria.tsv", "/mnt/us/documents/vecchio.txt\t1\t1\tVecchio\tX\t1\t\t0\n")
        scrivi(b / "carbonella-20261209-1241" / "carbonella" / "dati", "libreria.tsv", LIBRERIA)
        scrivi(self.t / "dati", "storico.tsv", STORICO)
        _, j = self.get("/api/libreria")
        self.assertEqual(j["fonte"], "backup")
        self.assertEqual(j["totale"], 2)  # ultimo backup
        _, s = self.get("/api/stato")
        self.assertEqual(s["dati"]["fonte"], "backup")
        self.assertIsNotNone(s["kindle"]["ultimo_backup"])

    def test_stato_senza_dati(self):
        st, j = self.get("/api/stato")
        self.assertEqual(st, 200)
        self.assertFalse(j["kindle"]["raggiungibile"])
        self.assertIn("non risponde", j["kindle"]["motivo"])
        self.assertEqual(j["dati"]["fonte"], "assente")
        self.assertIsNone(j["dati"]["aggiornati_il"])
        self.assertTrue(j["avvisi"])

    def test_stato_kindle_raggiungibile(self):
        self.ping.stop()
        with mock.patch.object(server.kindle, "kindle_collegato", return_value=True):
            _, j = self.get("/api/stato")
        self.ping.start()
        self.assertTrue(j["kindle"]["raggiungibile"])
        self.assertIsNone(j["kindle"]["motivo"])

    def test_raccolte_vuote_elencate(self):
        self.dati_finti()
        scrivi(self.t / "dati", "elenco_raccolte.tsv", "Filosofia\nVuota\n")
        _, j = self.get("/api/libreria")
        self.assertEqual(j["raccolte"], [{"nome": "Filosofia", "libri": 1}, {"nome": "Vuota", "libri": 0}])
        self.assertNotIn("File mancante: elenco_raccolte.tsv", j["avvisi"])

    def test_stato_con_dati(self):
        self.dati_finti()
        _, j = self.get("/api/stato")
        self.assertEqual(j["dati"]["fonte"], "dati")
        self.assertEqual((j["dati"]["libri_in_libreria"], j["dati"]["libri_letti"]), (2, 3))
        self.assertIsNotNone(j["dati"]["aggiornati_il"])
        self.assertFalse(j["kindle"]["raggiungibile"])

    def test_header_e_metodi(self):
        r, _ = self.req("/api/stato")
        self.assertEqual(r.getheader("Cache-Control"), "no-store")
        self.assertIsNone(r.getheader("Access-Control-Allow-Origin"))
        self.assertIn("application/json", r.getheader("Content-Type"))
        for m in ("POST", "PUT", "DELETE", "PATCH", "HEAD"):
            r, _ = self.req("/api/libreria", metodo=m)
            self.assertEqual(r.status, 405, m)
        st, j = self.get("/api/inesistente")
        self.assertEqual((st, j["errore"]), (404, "non_trovato"))
        st, j = self.get("/api/stato", host="evil.example:80")
        self.assertEqual((st, j["errore"]), (403, "host_non_ammesso"))

    def test_nessuna_scrittura(self):
        self.dati_finti()
        prima = sorted((str(p), p.stat().st_mtime_ns) for p in self.t.rglob("*"))
        for p in ("/api/stato", "/api/libreria", "/api/letti", "/api/nuovi", "/"):
            self.req(p)
        self.assertEqual(prima, sorted((str(p), p.stat().st_mtime_ns) for p in self.t.rglob("*")))

    def test_solo_loopback(self):
        self.assertEqual(self.srv.server_address[0], "127.0.0.1")


class TestStatici(Base):
    def setUp(self):
        super().setUp()
        s = self.t / "static"
        s.mkdir()
        (s / "index.html").write_text("<h1>ciao</h1>", encoding="utf-8")
        (s / "app.js").write_text("1", encoding="utf-8")
        (s / "sub").mkdir()
        (s / "sub" / "x.css").write_text("a{}", encoding="utf-8")
        (self.t / "segreto.txt").write_text("SEGRETO", encoding="utf-8")
        (self.t / "fuori").mkdir()
        (self.t / "fuori" / "f.txt").write_text("FUORI", encoding="utf-8")
        os.symlink(self.t / "segreto.txt", s / "link.txt")
        os.symlink(self.t / "fuori", s / "cartella_link")
        os.symlink(s / "app.js", s / "interno.js")

    def test_radice_e_file(self):
        r, c = self.req("/")
        self.assertEqual((r.status, c), (200, b"<h1>ciao</h1>"))
        self.assertIn("text/html", r.getheader("Content-Type"))
        self.assertIsNone(r.getheader("Access-Control-Allow-Origin"))
        r, c = self.req("/static/app.js")
        self.assertEqual((r.status, c), (200, b"1"))
        self.assertIn("javascript", r.getheader("Content-Type"))
        r, _ = self.req("/static/sub/x.css")
        self.assertEqual(r.status, 200)
        r, _ = self.req("/static/interno.js")  # symlink dentro static/: ok
        self.assertEqual(r.status, 200)

    def test_non_trovati(self):
        for p in ("/static/nonc'e.js", "/static/", "/static", "/static/sub", "/static/sub/"):
            r, _ = self.req(p)
            self.assertEqual(r.status, 404, p)

    def test_path_traversal(self):
        tentativi = [
            "/static/../segreto.txt", "/static/%2e%2e/segreto.txt", "/static/%2E%2E/segreto.txt",
            "/static/..%2fsegreto.txt", "/static/sub/../../segreto.txt", "/static/sub/%2e%2e/%2e%2e/segreto.txt",
            "/static/....//segreto.txt", "/static/%2e%2e%5csegreto.txt", "/static/..%5csegreto.txt",
            "/static//" + str(self.t / "segreto.txt"), "/static/%00", "/static/app.js%00.png",
            "/static/%252e%252e/segreto.txt", "/../segreto.txt",
        ]
        for p in tentativi:
            r, c = self.req(p)
            self.assertNotEqual(r.status, 200, p)
            self.assertNotIn(b"SEGRETO", c, p)

    def test_symlink_fuori(self):
        for p in ("/static/link.txt", "/static/cartella_link/f.txt"):
            r, c = self.req(p)
            self.assertEqual(r.status, 404, p)
            self.assertNotIn(b"SEGRETO", c)
            self.assertNotIn(b"FUORI", c)

    def test_index_symlink_fuori(self):
        (self.t / "static" / "index.html").unlink()
        os.symlink(self.t / "segreto.txt", self.t / "static" / "index.html")
        r, c = self.req("/")
        self.assertEqual(r.status, 404)
        self.assertNotIn(b"SEGRETO", c)

    def test_statici_solo_get(self):
        for m in ("POST", "PUT", "DELETE"):
            r, _ = self.req("/static/app.js", metodo=m)
            self.assertEqual(r.status, 405)

    def test_host_non_ammesso(self):
        r, _ = self.req("/", host="evil.example")
        self.assertEqual(r.status, 403)


if __name__ == "__main__":
    unittest.main()
