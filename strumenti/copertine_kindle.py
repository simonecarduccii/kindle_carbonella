#!/usr/bin/env python3
"""Copertine originali per Brace sul Kindle 4: <id>.g4 (altezza 320) e <id>.m4 (altezza 216), 16 grigi, 4 bit per pixel.

Sul Mac, sola lettura: legge i percorsi di dati/libreria.tsv, cerca gli EPUB nella cartella dei libri
(CARBONELLA_LIBRI o --libri), estrae la copertina ORIGINALE dall'EPUB (strumenti/copertine.py), la ridimensiona
UNA sola volta con sips alla dimensione finale sul Kindle, e scrive i file nella cartella di uscita (default
~/carbonella-prove/copertine-kindle). Non scrive in dati/ e non tocca il Kindle: la cartella si copia a mano in
/mnt/us/carbonella/copertine/ (dopo un backup della cartella che c'è).

Formato (nessuna compatibilità col vecchio 240x320 / 68x94 fisso):
  intestazione 8 byte: larghezza e altezza reali, 4 byte ciascuna, little-endian;
  poi i pixel, righe da sinistra a destra, (larghezza + 1) / 2 byte per riga, due pixel per byte
  (il primo nei 4 bit alti), 0 nero, 15 bianco; con larghezza dispari l'ultimo nibble di ogni riga è bianco.
Altezza fissa per tutte (.g4 320, .m4 216 = la copertina nella cella della Libreria di Brace), larghezza in
proporzione alla copertina; se la larghezza supera LARGHEZZA_MAX la larghezza si ferma lì e l'altezza scende
in proporzione (mai ritagliata, mai deformata).
<id> = nome del file senza estensione se usa solo lettere, cifre, spazio . _ - ( ) (max 100, non inizia
con '.'); altrimenti "h" + FNV-1a a 64 bit del percorso intero della libreria, 16 cifre esadecimali.
Brace (src/copertina.c, cover_id) calcola lo stesso id. Due libri con lo stesso nome in cartelle diverse
si contendono il file: nei dati di Brace il nome è già unico per libro.

Immagine: scala di grigi (Rec. 601), contrasto con percentili 2-98 (il nero della copertina arriva a 0, il bianco
a 15, tutta la scala), gamma 0.8 (v**0.8, più chiaro nei mezzitoni; il nero resta 0). Un pixel a livello 0 resta
nero (0) in uscita. Dithering Floyd-Steinberg su tutte e due (le copertine sono disegnate 1:1).
"""
import argparse
import os
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from strumenti import copertine  # noqa: E402

ALTEZZA_G4 = 320
ALTEZZA_M4 = 216
LARGHEZZA_MAX = 432
BAYER4 = ((0, 8, 2, 10), (12, 4, 14, 6), (3, 11, 1, 9), (15, 7, 13, 5))
SICURI = set("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ._-()")


def id_copertina(percorso):
    base = percorso.rsplit("/", 1)[-1]
    nome = base.rsplit(".", 1)[0] if "." in base[1:] else base
    if nome and len(nome) <= 100 and not nome.startswith(".") and set(nome) <= SICURI:
        return nome
    h = 14695981039346656037
    for b in percorso.encode("utf-8"):
        h = ((h ^ b) * 1099511628211) & 0xFFFFFFFFFFFFFFFF
    return "h%016x" % h


def leggi_bmp(dati):
    """(larghezza, altezza, grigi 0..255 riga per riga dall'alto) di un BMP a 8, 24 o 32 bit non compresso."""
    if dati[:2] != b"BM":
        raise ValueError("non è un BMP")
    off, dib = struct.unpack_from("<II", dati, 10)
    w, h, _, bpp, comp = struct.unpack_from("<iiHHI", dati, 18)
    if comp not in (0, 3) or bpp not in (8, 24, 32) or w <= 0 or h == 0:
        raise ValueError("BMP non gestito")
    dall_alto, h = h < 0, abs(h)
    riga = (w * bpp + 31) // 32 * 4
    if off + riga * h > len(dati):
        raise ValueError("BMP troncato")
    pal = None
    if bpp == 8:
        pal = [(dati[14 + dib + 4 * i + 2] * 299 + dati[14 + dib + 4 * i + 1] * 587 + dati[14 + dib + 4 * i] * 114) // 1000
               for i in range(256)]
    righe = []
    for r in range(h):
        base = off + riga * (r if dall_alto else h - 1 - r)
        if pal:
            righe.append([pal[dati[base + x]] for x in range(w)])
        else:
            n = bpp // 8
            righe.append([(dati[base + n * x + 2] * 299 + dati[base + n * x + 1] * 587 + dati[base + n * x] * 114) // 1000
                          for x in range(w)])
    return w, h, righe


def dimensioni(w, h, H, maxw):
    """Misure (w2, h2) della copertina w x h ad altezza fissa H; se la larghezza supera maxw si scala per stare in maxw."""
    w2 = max(1, round(w * H / h))
    if w2 <= maxw:
        return w2, H
    return maxw, max(1, round(h * maxw / w))


def contrasto(righe):
    """Percentili 2-98 portati a 0..1, poi gamma 0.8."""
    tutti = sorted(v for r in righe for v in r)
    lo, hi = tutti[len(tutti) * 2 // 100], tutti[min(len(tutti) - 1, len(tutti) * 98 // 100)]
    span = max(hi - lo, 1)
    return [[min(1.0, max(0.0, (v - lo) / span)) ** 0.8 for v in r] for r in righe]


def dither(grigi, metodo):
    """16 livelli (0 nero .. 15 bianco): 'bayer' (4x4) o 'fs' (Floyd-Steinberg)."""
    h, w = len(grigi), len(grigi[0])
    if metodo == "bayer":
        return [[min(15, max(0, int(grigi[y][x] * 15 + (BAYER4[y % 4][x % 4] + 0.5) / 16))) for x in range(w)]
                for y in range(h)]
    cur = [[v * 15 for v in r] for r in grigi]
    out = [[0] * w for _ in range(h)]
    for y in range(h):
        for x in range(w):
            q = 0 if grigi[y][x] <= 0 else min(15, max(0, round(cur[y][x])))  # il nero della sorgente resta 0
            out[y][x] = q
            e = cur[y][x] - q
            for dx, dy, k in ((1, 0, 7), (-1, 1, 3), (0, 1, 5), (1, 1, 1)):
                if 0 <= x + dx < w and y + dy < h:
                    cur[y + dy][x + dx] += e * k / 16
    return out


def impacchetta(livelli):
    return b"".join(bytes((r[x] << 4) | (r[x + 1] if x + 1 < len(r) else 15) for x in range(0, len(r), 2)) for r in livelli)


def da_bmp(dati_bmp, metodo):
    """File .g4/.m4 (intestazione + pixel) da un BMP già alla dimensione finale."""
    w, h, righe = leggi_bmp(dati_bmp)
    return struct.pack("<II", w, h) + impacchetta(dither(contrasto(righe), metodo))


def sips_bmp(immagine, altezza, tmp):
    """Ridimensiona l'originale una sola volta, ad altezza fissa e larghezza in proporzione: BMP alla misura finale."""
    info = subprocess.run(["sips", "-g", "pixelWidth", "-g", "pixelHeight", str(immagine)],
                          check=True, capture_output=True, text=True).stdout.split()
    w, h = int(info[info.index("pixelWidth:") + 1]), int(info[info.index("pixelHeight:") + 1])
    tw, th = dimensioni(w, h, altezza, LARGHEZZA_MAX)
    out = tmp / ("o%d.bmp" % altezza)
    subprocess.run(["sips", "-s", "format", "bmp", "--resampleHeightWidth", str(th), str(tw), str(immagine), "--out", str(out)],
                   check=True, capture_output=True)
    return out.read_bytes()


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--uscita", default=str(Path.home() / "carbonella-prove" / "copertine-kindle"))
    ap.add_argument("--libreria", default=str(Path(__file__).resolve().parent.parent / "dati" / "libreria.tsv"))
    ap.add_argument("--libri", default=os.environ.get("CARBONELLA_LIBRI", str(Path.home() / "Libri")))
    a = ap.parse_args()
    uscita = Path(a.uscita)
    uscita.mkdir(parents=True, exist_ok=True)
    fatti = mancanti = 0
    with open(a.libreria, encoding="utf-8") as f, tempfile.TemporaryDirectory() as t:
        tmp = Path(t)
        for riga in f:
            percorso = riga.split("\t", 1)[0].strip()
            epub = copertine.trova_libro(percorso, a.libri) if percorso else None
            trovata = copertine.estrai_copertina(epub) if epub else None
            if not trovata:
                mancanti += 1
                continue
            img = tmp / "copertina"
            img.write_bytes(trovata[0])
            try:
                id_ = id_copertina(percorso)
                for altezza, ext in ((ALTEZZA_G4, "g4"), (ALTEZZA_M4, "m4")):
                    (uscita / f"{id_}.{ext}").write_bytes(da_bmp(sips_bmp(img, altezza, tmp), "fs"))
                fatti += 1
            except (OSError, ValueError, subprocess.CalledProcessError):
                mancanti += 1
    print(f"copertine: {fatti} fatte, {mancanti} senza copertina o non convertibili, in {uscita}")


if __name__ == "__main__":
    main()
