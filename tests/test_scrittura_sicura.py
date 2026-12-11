import csv
import tempfile
import unittest
from pathlib import Path

from strumenti.scrittura_sicura import backup_dati, scrivi_tsv_atomico


class ScritturaSicuraTest(unittest.TestCase):
    def test_backup_copia_tsv_in_cartella_datata_senza_cancellare(self):
        with tempfile.TemporaryDirectory() as tmp:
            base = Path(tmp)
            dati = base / "dati"
            backup = base / "backup"
            dati.mkdir()
            (dati / "libri.tsv").write_text("titolo\tautore\n", encoding="utf-8")
            (dati / "ignorato.txt").write_text("x", encoding="utf-8")
            esistente = backup / "precedente"
            esistente.mkdir(parents=True)
            (esistente / "keep").touch()
            destinazione = backup_dati(dati, backup)
            self.assertEqual((destinazione / "libri.tsv").read_text(encoding="utf-8"), "titolo\tautore\n")
            self.assertFalse((destinazione / "ignorato.txt").exists())
            self.assertTrue((esistente / "keep").exists())

    def test_scrittura_atomica_scrive_righe_tsv(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "out.tsv"
            scrivi_tsv_atomico(path, [["titolo", "autore"], ["Uno", "A"]])
            with path.open(encoding="utf-8", newline="") as f:
                self.assertEqual(list(csv.reader(f, delimiter="\t")), [["titolo", "autore"], ["Uno", "A"]])
            self.assertTrue(path.exists())
            self.assertFalse(any(Path(tmp).glob("*.tmp")))


if __name__ == "__main__":
    unittest.main()
