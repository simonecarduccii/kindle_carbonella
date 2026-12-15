"""strumenti/pagine.py: pagine dell'edizione cartacea da Open Library. Nessuna rete: fetch finto, nessun dato personale."""
import json
import sys
import tempfile
import unittest
from pathlib import Path
from urllib.parse import parse_qs, urlparse

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from strumenti import pagine  # noqa: E402


def risposta(*docs):
    return json.dumps({"docs": list(docs)})


class T(unittest.TestCase):
    def test_primo_risultato_che_corrisponde(self):
        r = risposta(
            {"title": "Un altro libro", "author_name": ["Italo Calvino"], "number_of_pages_median": 111},
            {"title": "Il barone rampante", "author_name": ["Italo Calvino"], "number_of_pages_median": 291},
            {"title": "Il barone rampante", "author_name": ["Italo Calvino"], "number_of_pages_median": 999},
        )
        self.assertEqual(pagine.pagine_da_risposta(r, "Il barone rampante", "Italo Calvino"), 291)

    def test_autore_in_ordine_diverso_e_titolo_con_maiuscole(self):
        r = risposta({"title": "IL BARONE RAMPANTE", "author_name": ["Calvino, Italo"], "number_of_pages": 250})
        self.assertEqual(pagine.pagine_da_risposta(r, "Il barone rampante", "Italo Calvino"), 250)

    def test_niente_se_non_corrisponde_o_senza_pagine(self):
        r = risposta({"title": "Il barone rampante", "author_name": ["Qualcun Altro"], "number_of_pages_median": 300})
        self.assertIsNone(pagine.pagine_da_risposta(r, "Il barone rampante", "Italo Calvino"))
        r = risposta({"title": "Il barone rampante", "author_name": ["Italo Calvino"]})
        self.assertIsNone(pagine.pagine_da_risposta(r, "Il barone rampante", "Italo Calvino"))
        self.assertIsNone(pagine.pagine_da_risposta("non json", "x", "y"))
        self.assertIsNone(pagine.pagine_da_risposta(risposta(), "x", "y"))

    def test_url_solo_titolo_e_autore(self):
        url = pagine.url_ricerca("Il barone rampante", "Italo Calvino")
        q = parse_qs(urlparse(url).query)
        self.assertEqual(urlparse(url).netloc, "openlibrary.org")
        self.assertEqual(set(q) - {"fields", "limit"}, {"title", "author"})
        self.assertEqual(q["title"], ["Il barone rampante"])

    def test_esecuzione_cache_limite_e_uscita(self):
        with tempfile.TemporaryDirectory() as t:
            t = Path(t)
            lib = t / "libreria.tsv"
            lib.write_text(
                "/mnt/us/documents/privato/a.epub\t1\t2\tIl barone rampante\tItalo Calvino\t0\tX\t0\n"
                "/mnt/us/documents/privato/b.epub\t1\t2\tLibro Ignoto\tNessuno\t0\tX\t0\n"
                "/mnt/us/documents/privato/c.epub\t1\t2\tIl barone rampante\tItalo Calvino\t0\tX\t0\n",
                encoding="utf-8")
            chiamate, attese = [], []

            def fetch(url):
                chiamate.append(url)
                if "Ignoto" in url:
                    return risposta()
                return risposta({"title": "Il barone rampante", "author_name": ["Italo Calvino"], "number_of_pages_median": 291})

            out, cache = t / "pagine.tsv", t / "cache.json"
            pagine.esegui(lib, out, cache, fetch=fetch, attendi=attese.append)
            self.assertEqual(len(chiamate), 2)  # il terzo libro è lo stesso titolo e autore: dalla cache
            self.assertTrue(all("privato" not in u and "mnt" not in u for u in chiamate))  # mai il percorso
            self.assertEqual(attese, [1.0])  # una richiesta al secondo
            righe = [r.split("\t") for r in out.read_text(encoding="utf-8").splitlines() if not r.startswith("#")]
            self.assertEqual(righe, [["/mnt/us/documents/privato/a.epub", "291", "openlibrary"],
                                     ["/mnt/us/documents/privato/c.epub", "291", "openlibrary"]])  # il libro ignoto non c'è
            chiamate.clear()
            pagine.esegui(lib, out, cache, fetch=fetch, attendi=attese.append)
            self.assertEqual(chiamate, [])  # seconda esecuzione: tutto dalla cache, anche il "non trovato"

    def test_errore_di_rete_non_si_ricorda(self):
        with tempfile.TemporaryDirectory() as t:
            t = Path(t)
            lib = t / "libreria.tsv"
            lib.write_text("/x/a.epub\t1\t2\tTitolo\tAutore\t0\tX\t0\n", encoding="utf-8")

            def fetch(url):
                raise OSError("rete assente")

            out, cache = t / "pagine.tsv", t / "cache.json"
            pagine.esegui(lib, out, cache, fetch=fetch, attendi=lambda s: None)
            self.assertFalse(cache.exists() and "titolo" in cache.read_text())  # non si cachea un errore


if __name__ == "__main__":
    unittest.main()
