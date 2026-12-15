"""Generatore delle copertine per Kindle: BMP finto, nessun dato personale, nessun sips."""
import struct
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from strumenti import copertine_kindle as ck  # noqa: E402


def bmp24(w, h, f):
    """BMP a 24 bit, dal basso; f(x, y) = grigio 0..255 del pixel (x, y) contando dall'alto."""
    riga = (w * 3 + 3) // 4 * 4
    px = b"".join(b"".join(bytes([f(x, y)] * 3) for x in range(w)).ljust(riga, b"\0") for y in range(h - 1, -1, -1))
    return b"BM" + struct.pack("<IHHI", 54 + len(px), 0, 0, 54) + struct.pack(
        "<IiiHHIIiiII", 40, w, h, 1, 24, 0, len(px), 0, 0, 0, 0) + px


class T(unittest.TestCase):
    def test_id(self):
        self.assertEqual(ck.id_copertina("/mnt/us/documents/A/Libro Finto (1).epub"), "Libro Finto (1)")
        self.assertEqual(ck.id_copertina("/mnt/us/documents/Caffè.epub"), "ha2e560eb2ff5b593")  # come test-copertine.c

    def nibble(self, dati, riga, x):
        """Livello (0 nero..15 bianco) del pixel (x, riga) di un file con intestazione 8 byte."""
        w = int.from_bytes(dati[:4], "little")
        b = dati[8 + riga * ((w + 1) // 2) + x // 2]
        return b & 15 if x & 1 else b >> 4

    def test_formato_intestazione_e_grigi(self):
        # sinistra nera, destra bianca: dopo il contrasto 0 e 15; intestazione = larghezza e altezza reali
        for H, byte_w in ((ck.ALTEZZA_G4, 180), (ck.ALTEZZA_M4, 162)):
            dati = ck.da_bmp(bmp24(byte_w, H, lambda x, y: 0 if x < byte_w // 2 else 255), "fs")
            self.assertEqual(struct.unpack("<II", dati[:8]), (byte_w, H))
            self.assertEqual(len(dati), 8 + (byte_w + 1) // 2 * H)
            self.assertEqual(self.nibble(dati, 0, 0), 0)
            self.assertEqual(self.nibble(dati, 0, byte_w - 1), 15)

    def test_larghezza_dispari_riempita(self):
        dati = ck.da_bmp(bmp24(65, 40, lambda x, y: 0 if x < 30 else 255), "fs")
        self.assertEqual(len(dati), 8 + 33 * 40)
        self.assertEqual(dati[8 + 32] & 15, 15)  # nibble di riempimento: bianco

    def test_nero_resta_nero(self):
        # un pixel nero della sorgente resta 0 in uscita, anche tra grigi e con la diffusione dell'errore
        def f(x, y):
            return 0 if (x, y) in ((5, 5), (6, 5), (20, 30)) else 90 + (x * 7 + y * 3) % 150
        for metodo in ("fs", "bayer"):
            dati = ck.da_bmp(bmp24(40, 40, f), metodo)
            for x, y in ((5, 5), (6, 5), (20, 30)):
                self.assertEqual(self.nibble(dati, y, x), 0, (metodo, x, y))
        # copertina quasi tutta chiara con un solo pixel nero: il contrasto non lo schiarisce
        dati = ck.da_bmp(bmp24(40, 40, lambda x, y: 0 if (x, y) == (3, 3) else 250), "fs")
        self.assertEqual(self.nibble(dati, 3, 3), 0)

    def test_altezza_fissa_larghezza_proporzionale(self):
        for H in (ck.ALTEZZA_G4, ck.ALTEZZA_M4):
            for w, h in ((600, 800), (100, 1000), (1000, 100), (500, 500), (333, 777)):
                w2, h2 = ck.dimensioni(w, h, H, ck.LARGHEZZA_MAX)
                if w * H // h <= ck.LARGHEZZA_MAX:  # nessun taglio: altezza fissa
                    self.assertEqual(h2, H, (w, h))
                    self.assertLessEqual(abs(w2 * h - h2 * w), (w + h) / 2)  # proporzione, a meno di mezzo pixel
                else:  # larghissima: limite di larghezza, la proporzione resta
                    self.assertEqual(w2, ck.LARGHEZZA_MAX)
                    self.assertLessEqual(abs(w2 * h - h2 * w), (w + h) / 2)
        self.assertEqual(ck.dimensioni(600, 800, 216, 432), (162, 216))
        self.assertEqual(ck.dimensioni(600, 800, 320, 640), (240, 320))
        self.assertEqual(ck.dimensioni(1000, 100, 216, 432), (432, 43))  # molto larga: mai ritagliata

    def test_bmp_non_valido(self):
        with self.assertRaises(ValueError):
            ck.leggi_bmp(b"xx")
        with self.assertRaises(ValueError):
            ck.leggi_bmp(bmp24(4, 4, lambda x, y: 0)[:60])


if __name__ == "__main__":
    unittest.main()
