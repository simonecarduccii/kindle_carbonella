"""Copertine dagli EPUB: EPUB finti generati qui, cache e libri in cartelle temporanee."""
import hashlib
import http.client
import json
import os
import sys
import tempfile
import threading
import unittest
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import server  # noqa: E402
from strumenti import copertine  # noqa: E402

DOC = "/mnt/us/documents/"
JPEG = b"\xff\xd8\xff\xe0" + b"copertina-finta" * 10 + b"\xff\xd9"
PNG = b"\x89PNG\r\n\x1a\n" + b"png-finto" * 10
CONTAINER = """<?xml version="1.0"?>
<container version="1.0" xmlns="urn:oasis:names:tc:opendocument:xmlns:container">
  <rootfiles><rootfile full-path="OEBPS/content.opf" media-type="application/oebps-package+xml"/></rootfiles>
</container>"""


def opf(manifest, metadata=""):
    return f"""<?xml version="1.0"?>
<package xmlns="http://www.idpf.org/2007/opf" version="3.0">
  <metadata xmlns:dc="http://purl.org/dc/elements/1.1/"><dc:title>Finto</dc:title>{metadata}</metadata>
  <manifest>{manifest}<item id="t" href="testo.xhtml" media-type="application/xhtml+xml"/></manifest>
</package>"""


def crea_epub(percorso, opf_testo, immagini=None):
    percorso.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(percorso, "w") as z:
        z.writestr("mimetype", "application/epub+zip")
        z.writestr("META-INF/container.xml", CONTAINER)
        z.writestr("OEBPS/content.opf", opf_testo)
        z.writestr("OEBPS/testo.xhtml", "<html/>")
        for nome, dati in (immagini or {}).items():
            z.writestr(nome, dati)


EPUB3 = opf('<item id="c" href="img/cover%20uno.jpg" media-type="image/jpeg" properties="cover-image"/>')
EPUB2 = opf('<item id="cov" href="../Images/c.png" media-type="image/png"/>', '<meta name="cover" content="cov"/>')
SENZA = opf("")


class TestModulo(unittest.TestCase):
    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        self.t = Path(self._tmp.name)
        self.libri = self.t / "libri"
        self.cache = self.t / "cache"

    def tearDown(self):
        self._tmp.cleanup()

    def test_epub3_cover_image(self):
        crea_epub(self.libri / "Filosofia" / "a.epub", EPUB3, {"OEBPS/img/cover uno.jpg": JPEG})
        self.assertEqual(copertine.copertina(DOC + "Filosofia/a.epub", self.libri, self.cache), (JPEG, "image/jpeg"))
        chiave = hashlib.sha256((DOC + "Filosofia/a.epub").encode()).hexdigest()
        self.assertEqual((self.cache / chiave).read_bytes(), JPEG)
        self.assertEqual(json.loads((self.cache / (chiave + ".json")).read_text())["tipo"], "image/jpeg")

    def test_epub2_meta_cover_e_percorso_relativo(self):
        # OPF in OEBPS/, immagine in Images/ (href con ../ ma dentro lo zip)
        crea_epub(self.libri / "b.epub", EPUB2, {"Images/c.png": PNG})
        # nel Mac il libro è nella radice: si trova anche per nome
        self.assertEqual(copertine.copertina(DOC + "Romanzi/b.epub", self.libri, self.cache), (PNG, "image/png"))

    def test_senza_copertina_o_non_epub(self):
        crea_epub(self.libri / "c.epub", SENZA)
        self.assertIsNone(copertine.copertina(DOC + "c.epub", self.libri, self.cache))
        self.assertIsNone(copertine.copertina(DOC + "manca.epub", self.libri, self.cache))
        (self.libri / "rotto.epub").write_bytes(b"non uno zip")
        self.assertIsNone(copertine.copertina(DOC + "rotto.epub", self.libri, self.cache))
        (self.libri / "x.mobi").write_bytes(b"mobi")
        self.assertIsNone(copertine.copertina(DOC + "x.mobi", self.libri, self.cache))
        self.assertIsNone(copertine.copertina(DOC + "../fuori.epub", self.libri, self.cache))

    def test_cache_si_rigenera_se_il_file_cambia(self):
        libro = self.libri / "d.epub"
        crea_epub(libro, EPUB3, {"OEBPS/img/cover uno.jpg": JPEG})
        prima = libro.read_bytes()
        self.assertEqual(copertine.copertina(DOC + "d.epub", self.libri, self.cache)[0], JPEG)
        # La cache vince finché il file non cambia
        chiave = self.cache / hashlib.sha256((DOC + "d.epub").encode()).hexdigest()
        chiave.write_bytes(JPEG + b"cache")
        self.assertEqual(copertine.copertina(DOC + "d.epub", self.libri, self.cache)[0], JPEG + b"cache")
        nuova = JPEG + b"nuova-edizione"
        crea_epub(libro, EPUB3, {"OEBPS/img/cover uno.jpg": nuova})
        st = libro.stat()
        os.utime(libro, ns=(st.st_atime_ns, st.st_mtime_ns + 10**9))
        self.assertNotEqual(libro.read_bytes(), prima)
        self.assertEqual(copertine.copertina(DOC + "d.epub", self.libri, self.cache)[0], nuova)

    def test_il_libro_non_viene_modificato(self):
        libro = self.libri / "e.epub"
        crea_epub(libro, EPUB3, {"OEBPS/img/cover uno.jpg": JPEG})
        prima = (libro.read_bytes(), libro.stat().st_mtime_ns)
        copertine.copertina(DOC + "e.epub", self.libri, self.cache)
        self.assertEqual((libro.read_bytes(), libro.stat().st_mtime_ns), prima)
        self.assertEqual(sorted(p.name for p in self.libri.iterdir()), ["e.epub"])


class TestRotta(unittest.TestCase):
    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        t = Path(self._tmp.name)
        self.cfg = server.Config(dati=t / "dati", backup=t / "backup", libri=t / "libri",
                                 static=t / "static", copertine=t / "cache")
        (t / "dati").mkdir()
        (t / "dati" / "libreria.tsv").write_text(
            f"{DOC}Filosofia/con.epub\t1\t1\tCon Copertina\tAnna Finta\t1\t\t0\n"
            f"{DOC}senza.epub\t1\t1\tSenza Copertina\tBruno Finto\t1\t\t0\n", encoding="utf-8")
        crea_epub(t / "libri" / "Filosofia" / "con.epub", EPUB3, {"OEBPS/img/cover uno.jpg": JPEG})
        crea_epub(t / "libri" / "senza.epub", SENZA)
        self.srv = server.crea_server(self.cfg, 0)
        self.porta = self.srv.server_address[1]
        threading.Thread(target=self.srv.serve_forever, daemon=True).start()

    def tearDown(self):
        self.srv.shutdown()
        self.srv.server_close()
        self._tmp.cleanup()

    def get(self, path, metodo="GET"):
        c = http.client.HTTPConnection("127.0.0.1", self.porta)
        c.request(metodo, path, headers={"Host": f"127.0.0.1:{self.porta}"})
        r = c.getresponse()
        corpo = r.read()
        c.close()
        return r, corpo

    def ids(self):
        _, corpo = self.get("/api/libreria")
        return {b["titolo"]: b["id"] for b in json.loads(corpo)["libri"]}

    def test_serve_la_copertina(self):
        r, corpo = self.get("/api/copertina?asin=" + self.ids()["Con Copertina"])
        self.assertEqual(r.status, 200)
        self.assertEqual(r.getheader("Content-Type"), "image/jpeg")
        self.assertEqual(corpo, JPEG)

    def test_senza_copertina_404(self):
        r, corpo = self.get("/api/copertina?asin=" + self.ids()["Senza Copertina"])
        self.assertEqual(r.status, 404)
        self.assertEqual(json.loads(corpo)["errore"], "copertina_assente")
        r, _ = self.get("/api/copertina?asin=000000000000")
        self.assertEqual(r.status, 404)

    def test_parametro_non_valido_e_solo_get(self):
        r, _ = self.get("/api/copertina?asin=../../etc")
        self.assertEqual(r.status, 400)
        r, _ = self.get("/api/copertina")
        self.assertEqual(r.status, 400)
        r, _ = self.get("/api/copertina?asin=" + self.ids()["Con Copertina"], metodo="POST")
        self.assertEqual(r.status, 405)


if __name__ == "__main__":
    unittest.main()
