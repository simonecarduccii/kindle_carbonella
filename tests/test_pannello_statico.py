"""Controlli sui file statici del pannello (nessun server, nessun dato)."""
import json
import re
import shutil
import subprocess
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
        self.assertEqual(chiamate, {"/api/stato", "/api/libreria", "/api/letti", "/api/nuovi", "/api/kindle"})
        # L'unico POST è quello del pulsante Backup ora, con il token.
        self.assertEqual(js.count('method: "POST"'), 1)
        self.assertEqual(re.findall(r'fetch\("(/api/[^"]+)", \{\s*method: "POST"', js), ["/api/backup-ora"])
        self.assertIn("X-Carbonella-Token", js)

    def test_home_ha_stato_kindle_e_backup_ora(self):
        html = (STATIC / "index.html").read_text(encoding="utf-8")
        for id_ in ("kindle-home", "kindle-home-pillola", "kindle-home-dettagli", "kindle-home-backup"):
            self.assertIn('id="%s"' % id_, html)
        self.assertIn(">Backup ora</button>", html)
        js = (STATIC / "pannello.js").read_text(encoding="utf-8")
        for testo in ("Connessione stabilita", "Kindle non collegato", "Collega il Kindle per fare il backup.", "ultimo backup il"):
            self.assertIn(testo, js)

    def test_cartella_assente_distinta_dal_vuoto(self):
        js = (STATIC / "pannello.js").read_text(encoding="utf-8")
        self.assertIn("La cartella dei libri non esiste", js)
        self.assertIn("Nessun libro nuovo", js)
        self.assertNotIn("monospace", (STATIC / "pannello.css").read_text(encoding="utf-8"))

    def test_home_ha_la_zona_drop(self):
        html = (STATIC / "index.html").read_text(encoding="utf-8")
        self.assertIn('id="zona-drop"', html)
        self.assertIn('id="zona-drop-area"', html)
        self.assertIn('id="zona-drop-elenco"', html)
        self.assertIn("Trascina qui i libri nuovi", html)
        js = (STATIC / "pannello.js").read_text(encoding="utf-8")
        for evento in ("dragenter", "dragover", "dragleave", "drop"):
            self.assertIn('"%s"' % evento, js)
        # Solo interfaccia: nessun invio, nessuna lettura del contenuto dei file.
        for vietato in ("FormData", "FileReader", "XMLHttpRequest", "PUT", "DELETE"):
            self.assertNotIn(vietato, js)
        self.assertEqual(js.count("fetch("), 2)  # carica() in GET e il POST di Backup ora

    def test_js_riconosce_le_estensioni_ammesse(self):
        js = (STATIC / "pannello.js").read_text(encoding="utf-8")
        m = re.search(r"var ESTENSIONI_AMMESSE = (\[[^\]]*\]);", js)
        self.assertIsNotNone(m)
        self.assertEqual(json.loads(m.group(1)), ["epub", "mobi", "azw3", "pdf"])
        node = shutil.which("node")
        if not node:
            self.skipTest("node non disponibile: controllata solo la lista")
        blocco = re.search(r"// inizio-estensioni-ammesse(.*?)// fine-estensioni-ammesse", js, re.S).group(1)
        nomi = ["romanzo.epub", "Saggio.PDF", "vecchio.mobi", "nuovo.Azw3", "note.txt",
                "copertina.jpg", "senza-estensione", "finto.epub.zip", "cartella.pdf/file", ""]
        prog = blocco + "\nprocess.stdout.write(JSON.stringify(%s.map(estensioneAmmessa)));" % json.dumps(nomi)
        esito = subprocess.run([node, "-e", prog], capture_output=True, text=True, timeout=20, check=True)
        self.assertEqual(json.loads(esito.stdout),
                         [True, True, True, True, False, False, False, False, False, False])


if __name__ == "__main__":
    unittest.main()
