"""strumenti/pagine.py: pagine dell'edizione cartacea da Open Library. Nessuna rete: fetch finto, nessun dato personale."""
import json
import sys
import zipfile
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


def epub_con_id(percorso, *identificatori):
    opf = ('<?xml version="1.0"?><package xmlns="http://www.idpf.org/2007/opf"><metadata xmlns:dc="http://purl.org/dc/elements/1.1/">'
           + "".join(f"<dc:identifier>{i}</dc:identifier>" for i in identificatori) + "<dc:title>T</dc:title></metadata></package>")
    cont = ('<?xml version="1.0"?><container xmlns="urn:oasis:names:tc:opendocument:xmlns:container"><rootfiles>'
            '<rootfile full-path="OEBPS/content.opf" media-type="application/oebps-package+xml"/></rootfiles></container>')
    with zipfile.ZipFile(percorso, "w") as z:
        z.writestr("META-INF/container.xml", cont)
        z.writestr("OEBPS/content.opf", opf)


class SecondoTentativo(unittest.TestCase):
    def test_isbn_valido_e_assente(self):
        self.assertEqual(pagine.isbn_da_identificatori(["urn:uuid:1234", "urn:isbn:978-0-306-40615-7"]), "9780306406157")
        self.assertEqual(pagine.isbn_da_identificatori(["ISBN 0-306-40615-2"]), "0306406152")
        self.assertIsNone(pagine.isbn_da_identificatori(["urn:uuid:1234", "calibre:55"]))  # nessun ISBN
        self.assertIsNone(pagine.isbn_da_identificatori(["9780306406158"]))  # cifra di controllo sbagliata
        self.assertIsNone(pagine.isbn_da_identificatori(["978030640615"]))  # 12 cifre
        self.assertIsNone(pagine.isbn_da_identificatori([]))

    def test_isbn_dall_epub(self):
        with tempfile.TemporaryDirectory() as t:
            e = Path(t) / "a.epub"
            epub_con_id(e, "urn:uuid:abc", "urn:isbn:9780306406157")
            self.assertEqual(pagine.isbn_da_epub(e), "9780306406157")
            epub_con_id(e, "urn:uuid:abc")
            self.assertIsNone(pagine.isbn_da_epub(e))
            (Path(t) / "rotto.epub").write_bytes(b"non uno zip")
            self.assertIsNone(pagine.isbn_da_epub(Path(t) / "rotto.epub"))
            self.assertIsNone(pagine.isbn_da_epub(Path(t) / "manca.epub"))

    def test_titolo_normalizzato(self):
        n = pagine.titolo_corto
        self.assertEqual(n("Il nome della rosa: romanzo"), "nome della rosa")
        self.assertEqual(n("L'amica geniale (Vol. 1)"), "amica geniale")
        self.assertEqual(n("The Great Gatsby"), "great gatsby")
        self.assertEqual(n("Cent'anni di solitudine - Edizione speciale"), "cent anni di solitudine")
        self.assertEqual(n("Un"), "un")  # mai vuoto
        self.assertEqual(n("¡Tutto, subito!"), "tutto subito")

    def test_url_isbn_solo_isbn(self):
        q = parse_qs(urlparse(pagine.url_isbn("9780306406157")).query)
        self.assertEqual(set(q) - {"fields", "limit"}, {"isbn"})

    def test_flusso_isbn_titolo_normalizzato_non_sovrascrive_e_motivi(self):
        with tempfile.TemporaryDirectory() as t:
            t = Path(t)
            libri = t / "libri"
            libri.mkdir()
            epub_con_id(libri / "isbn.epub", "urn:isbn:9780306406157")
            epub_con_id(libri / "noisbn.epub", "urn:uuid:x")
            lib = t / "libreria.tsv"
            righe = [("/mnt/us/documents/gia.epub", "Gia Trovato", "Primo Autore"),
                     ("/mnt/us/documents/isbn.epub", "Titolo Strano Edizione", "Secondo Autore"),
                     ("/mnt/us/documents/noisbn.epub", "Il nome della rosa: romanzo", "Umberto Eco"),
                     ("/mnt/us/documents/niente.epub", "Zzz Inesistente", "Nessuno Qui"),
                     ("/mnt/us/documents/tit.epub", "Libro Uno", "Autore Tre"),
                     ("/mnt/us/documents/aut.epub", "Libro Due", "Autore Quattro"),
                     ("/mnt/us/documents/nop.epub", "Libro Tre", "Autore Cinque")]
            lib.write_text("".join(f"{p}\t1\t2\t{ti}\t{a}\t0\tX\t0\n" for p, ti, a in righe), encoding="utf-8")
            out = t / "pagine.tsv"
            out.write_text("# percorso\tpagine\tfonte\n/mnt/us/documents/gia.epub\t100\topenlibrary\n", encoding="utf-8")
            cache = t / "cache.json"
            cache.write_text(json.dumps({pagine.norm("Gia Trovato") + "|" + pagine.norm("Primo Autore"): 555}), encoding="utf-8")
            chiamate = []

            def fetch(url):
                chiamate.append(url)
                q = parse_qs(urlparse(url).query)
                if q.get("isbn") == ["9780306406157"]:
                    return risposta({"title": "Altro titolo", "number_of_pages_median": 321})
                if q.get("title") == ["nome della rosa"]:
                    return risposta({"title": "Il nome della rosa", "author_name": ["Umberto Eco"], "number_of_pages_median": 503})
                if q.get("title") == ["Libro Uno"]:
                    return risposta({"title": "Tutt'altro", "author_name": ["Autore Tre"], "number_of_pages_median": 10})
                if q.get("title") == ["Libro Due"]:
                    return risposta({"title": "Libro Due", "author_name": ["Un Altro"], "number_of_pages_median": 10})
                if q.get("title") == ["Libro Tre"]:
                    return risposta({"title": "Libro Tre", "author_name": ["Autore Cinque"]})
                return risposta()

            esito = pagine.esegui(lib, out, cache, fetch=fetch, attendi=lambda s: None, libri=libri)
            self.assertTrue(all("mnt" not in u and "epub" not in u for u in chiamate))  # mai percorsi
            for u in chiamate:  # solo titolo, autore, isbn
                self.assertEqual(set(parse_qs(urlparse(u).query)) - {"fields", "limit"} - {"title", "author", "isbn"}, set())
            tsv = {r.split("\t")[0]: r.split("\t")[1] for r in out.read_text(encoding="utf-8").splitlines() if not r.startswith("#")}
            self.assertEqual(tsv["/mnt/us/documents/gia.epub"], "100")  # già trovato: non si sovrascrive
            self.assertEqual(tsv["/mnt/us/documents/isbn.epub"], "321")  # secondo tentativo: ISBN
            self.assertEqual(tsv["/mnt/us/documents/noisbn.epub"], "503")  # terzo: titolo normalizzato
            self.assertNotIn("/mnt/us/documents/niente.epub", tsv)
            self.assertEqual(esito["nuovi"], 2)
            m = esito["motivi"]
            self.assertEqual((m.get("nessun_risultato"), m.get("titolo_diverso"), m.get("autore_diverso"), m.get("edizione_senza_pagine")),
                             (1, 1, 1, 1))
            n = len(chiamate)
            pagine.esegui(lib, out, cache, fetch=fetch, attendi=lambda s: None, libri=libri)
            self.assertEqual(len(chiamate), n)  # cache: niente richieste ripetute


if __name__ == "__main__":
    unittest.main()
