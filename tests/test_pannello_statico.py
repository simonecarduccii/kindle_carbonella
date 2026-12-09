"""Controlli sui file statici del pannello (nessun server, nessun dato)."""
import re
import unittest
from pathlib import Path

STATIC = Path(__file__).resolve().parent.parent / "static"


class PannelloStatico(unittest.TestCase):
    def test_index_collega_css_e_js(self):
        html = (STATIC / "index.html").read_text(encoding="utf-8")
        self.assertIn("/static/pannello.css", html)
        self.assertIn("/static/pannello.js", html)

    def test_niente_bianco_o_nero_puro(self):
        for nome in ("index.html", "pannello.css", "pannello.js"):
            testo = (STATIC / nome).read_text(encoding="utf-8")
            self.assertIsNone(re.search(r"#(?:fff|ffffff|000|000000)\b", testo, re.I), nome)
            self.assertIsNone(re.search(r"\b(?:white|black)\b(?!-)", testo), nome)

    def test_solo_get_verso_api(self):
        js = (STATIC / "pannello.js").read_text(encoding="utf-8")
        chiamate = set(re.findall(r'carica\("(/[^"]+)"\)', js))
        self.assertEqual(chiamate, {"/api/stato", "/api/libreria", "/api/letti", "/api/nuovi"})
        self.assertNotIn("POST", js)

    def test_cartella_assente_distinta_dal_vuoto(self):
        js = (STATIC / "pannello.js").read_text(encoding="utf-8")
        self.assertIn("La cartella dei libri non esiste", js)
        self.assertIn("Nessun libro nuovo", js)
        self.assertNotIn("monospace", (STATIC / "pannello.css").read_text(encoding="utf-8"))


if __name__ == "__main__":
    unittest.main()
