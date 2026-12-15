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

    def test_formato_e_grigi(self):
        # sinistra nera, destra bianca: dopo il contrasto 0 e 15
        for size, metodo, byte in ((ck.GRANDE, "fs", 38400), (ck.MINI, "bayer", 3196)):
            W, H = size
            dati = ck.da_bmp(bmp24(W, H, lambda x, y: 0 if x < W // 2 else 255), size, metodo)
            self.assertEqual(len(dati), byte)
            self.assertEqual(dati[0] >> 4, 0)
            self.assertEqual(dati[W // 2 - 1] & 15, 15)  # ultimo pixel: bianco

    def test_altezza_diversa_riempita_di_bianco(self):
        W, H = ck.MINI
        dati = ck.da_bmp(bmp24(W, 40, lambda x, y: 0 if x < W // 2 else 255), ck.MINI, "bayer")
        self.assertEqual(len(dati), W // 2 * H)
        self.assertEqual(dati[0], 0xFF)  # riga di riempimento in alto: bianca
        self.assertEqual(dati[-W // 2] >> 4, 0)  # ultima riga: l'immagine, a sinistra

    def test_molto_alta_e_molto_larga_niente_taglio(self):
        W, H = ck.GRANDE
        for w, h in ((100, 1000), (1000, 100), (600, 800), (50, 5000), (5000, 50)):
            w2, h2 = ck.dimensioni(w, h, W, H)
            self.assertTrue(w2 <= W and h2 <= H and (w2 == W or h2 == H), (w, h, w2, h2))
            self.assertLessEqual(abs(w2 * h - h2 * w), (w + h) / 2)  # proporzioni, a meno di mezzo pixel
        # alta (già scalata 30 x 320): tutte le colonne dell'immagine, a sinistra, destra bianca
        w2, h2 = ck.dimensioni(100, 1000, W, H)
        self.assertEqual((w2, h2), (32, 320))
        dati = ck.da_bmp(bmp24(w2, h2, lambda x, y: 0), ck.GRANDE, "bayer")
        riga = [b for p in dati[:W // 2] for b in (p >> 4, p & 15)]
        self.assertEqual(riga[:w2], [0] * w2)   # nessuna colonna persa
        self.assertEqual(riga[w2:], [15] * (W - w2))
        # larga (240 x 24): in basso, bianco sopra, tutte le righe dell'immagine
        w2, h2 = ck.dimensioni(1000, 100, W, H)
        self.assertEqual((w2, h2), (240, 24))
        dati = ck.da_bmp(bmp24(w2, h2, lambda x, y: 0), ck.GRANDE, "bayer")
        r = W // 2
        self.assertTrue(all(b == 0xFF for b in dati[: r * (H - h2)]))
        self.assertTrue(all(b == 0 for b in dati[r * (H - h2):]))

    def test_bmp_non_valido(self):
        with self.assertRaises(ValueError):
            ck.leggi_bmp(b"xx")
        with self.assertRaises(ValueError):
            ck.leggi_bmp(bmp24(4, 4, lambda x, y: 0)[:60])


if __name__ == "__main__":
    unittest.main()
