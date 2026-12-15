#!/usr/bin/env python3
"""Test automatico di strumenti/consigli.py con una libreria finta in una cartella temporanea
(non tocca i dati veri). Uso: python3 strumenti/prova/test_consigli.py"""
import os
import sys
import tempfile
import unittest
import zipfile

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
import consigli  # noqa: E402

OPF = """<?xml version="1.0"?><package xmlns="http://www.idpf.org/2007/opf" version="3.0"><metadata xmlns:dc="http://purl.org/dc/elements/1.1/">
<dc:title>{t}</dc:title><dc:creator>{a}</dc:creator><dc:publisher>{p}</dc:publisher><dc:description>&lt;p&gt;{d}&lt;/p&gt;</dc:description></metadata></package>"""
CONT = """<?xml version="1.0"?><container xmlns="urn:oasis:names:tc:opendocument:xmlns:container"><rootfiles><rootfile full-path="c.opf" media-type="application/oebps-package+xml"/></rootfiles></container>"""

# titolo, autore, editore, descrizione
LIBRERIA = [
    ("Il cavaliere delle stelle", "Marta Ferri", "Adelphi", "Un romanzo di fantascienza: astronavi, imperi galattici e pianeti lontani."),
    ("Imperi di polvere", "Luca Moro", "Zeta", "Fantascienza epica con astronavi, guerre tra imperi e pianeti da colonizzare."),
    ("La ricetta della nonna", "Anna Verdi", "Cucina", "Ricette di cucina tradizionale, pasta, sugo e dolci di casa."),
    ("Pasta e sugo", "Paolo Rossi", "Cucina", "Manuale di cucina italiana con ricette di pasta."),
    ("Nebulose", "Marta Ferri", "Adelphi", "Altre storie di astronavi e viaggi tra le stelle."),
    ("Delitto in biblioteca", "Gina Neri", "Giallo", "Giallo classico: un detective indaga su un omicidio in biblioteca."),
    ("Il vecchio faro", "Sara Blu", "Mare", "Romanzo di mare, pescatori e tempeste."),
    ("Rotta a nord", "Sara Blu", "Mare", "Pescatori, barche e tempeste in mare aperto."),
]
LETTI = [  # titolo, autore, editore, voto 0-5
    ("Stelle lontane", "Marta Ferri", "Adelphi", 5),
    ("Astronavi ribelli", "Giorgio Alto", "Zeta", 4),
    ("Ricette pigre", "Anna Verdi", "Cucina", 1),
    ("Il porto", "Sara Blu", "Mare", 2),
]


def crea(base):
    dati, libri = os.path.join(base, "dati"), os.path.join(base, "libri")
    os.makedirs(dati)
    os.makedirs(libri)
    for t, a, p, d in LIBRERIA:
        with zipfile.ZipFile(os.path.join(libri, t.replace(" ", "_") + ".epub"), "w") as z:
            z.writestr("META-INF/container.xml", CONT)
            z.writestr("c.opf", OPF.format(t=t, a=a, p=p, d=d))
    # un libro letto che è anche in libreria
    with zipfile.ZipFile(os.path.join(libri, "letto.epub"), "w") as z:
        z.writestr("META-INF/container.xml", CONT)
        z.writestr("c.opf", OPF.format(t="Stelle lontane", a="Marta Ferri", p="Adelphi", d="Astronavi e pianeti."))
    with open(os.path.join(dati, "storico.tsv"), "w", encoding="utf-8") as f:
        f.write("# prova\n")
        for t, a, p, v in LETTI:
            f.write("%s\t%s\t%s\t2026-01-01\t\t%d\t\n" % (t, a, p, v))
    return dati, libri


class TestConsigli(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.dati, self.libri = crea(self.tmp.name)

    def tearDown(self):
        self.tmp.cleanup()

    def test_solo_libreria_non_letti_e_gusti(self):
        self.assertEqual(len(consigli.recommend(self.dati, self.libri)), 5)
        recs = consigli.recommend(self.dati, self.libri, n=10)  # tutta la classifica
        titoli = [r["title"] for r in recs]
        lib = {t for t, *_ in LIBRERIA} | {"Stelle lontane"}
        self.assertTrue(set(titoli) <= lib)            # mai libri fuori libreria
        self.assertNotIn("Stelle lontane", titoli)     # mai libri già letti
        self.assertIn(titoli[0], ("Nebulose", "Il cavaliere delle stelle", "Imperi di polvere"))
        # i libri di cucina (voto 1) e di Sara Blu (voto 2) stanno dopo la fantascienza
        for scarto in ("La ricetta della nonna", "Il vecchio faro"):
            self.assertGreater(titoli.index(scarto), titoli.index("Nebulose"))
        self.assertIn("Stesso autore di «Stelle lontane»", recs[titoli.index("Nebulose")]["reason"])

    def test_voti_tsv_batte_lo_storico(self):
        with open(os.path.join(self.dati, "voti.tsv"), "w", encoding="utf-8") as f:
            f.write("Il porto\tSara Blu\t10\nStelle lontane\tMarta Ferri\t0\n")
        titoli = [r["title"] for r in consigli.recommend(self.dati, self.libri)]
        self.assertEqual(titoli[0] in ("Il vecchio faro", "Rotta a nord"), True)

    def test_evidenziazioni_spostano_il_vettore(self):
        with open(os.path.join(self.dati, "evidenziazioni.tsv"), "w", encoding="utf-8") as f:
            f.write("/mnt/us/documents/x.epub\t0\t1\t2\t3\tgiallo detective omicidio indagine\n" * 5)
        titoli = [r["title"] for r in consigli.recommend(self.dati, self.libri)]
        self.assertLess(titoli.index("Delitto in biblioteca"), 4)

    def test_file_di_uscita(self):
        out = os.path.join(self.tmp.name, "consigli.tsv")
        self.assertEqual(consigli.main(["--dati", self.dati, "--libri", self.libri, "--uscita", out,
                                        "--senza-llm", "--senza-ollama"]), 0)
        with open(out, encoding="utf-8") as f:
            righe = [l for l in f.read().splitlines() if not l.startswith("#")]
        self.assertEqual(len(righe), 5)
        for r in righe:
            self.assertEqual(len(r.split("\t")), 3)

    def test_libreria_vuota(self):
        os.remove(os.path.join(self.libri, "letto.epub"))
        for fn in os.listdir(self.libri):
            os.remove(os.path.join(self.libri, fn))
        self.assertEqual(consigli.recommend(self.dati, self.libri), [])


if __name__ == "__main__":
    unittest.main()
