#!/usr/bin/env python3
"""PNG di prova della Libreria (simulatore, libri finti, nessun dato personale).

Uso: python3 strumenti/schermate-libreria.py CARTELLA_PNG
Serve build/carbonella-sim e build/libri/prova.epub (make sim, make build/libri/prova.epub). Sul Mac il simulatore
si compila con CC_HOST="cc -I/cartella/con/linux/fb.h-e-input.h-finti".
"""
import os, shutil, subprocess, sys, tempfile, zipfile, re, time

AUTORI = ["Italo Calvino", "Umberto Eco", "Natalia Ginzburg", "Primo Levi", "Cesare Pavese"]


def crea(base, books, data, n, finiti):
    os.makedirs(books); os.makedirs(data)
    src = zipfile.ZipFile(base)
    now = int(time.time()); pos = []
    for i in range(n):
        path = os.path.join(books, "libro%02d.epub" % i)
        with zipfile.ZipFile(path, "w") as z:
            for info in src.infolist():
                b = src.read(info.filename)
                if info.filename.endswith(".opf"):
                    t = b.decode("utf-8")
                    t = re.sub(r"<dc:title>.*?</dc:title>", "<dc:title>%s %d</dc:title>" % ("Quaderno" if i % 2 else "Libro", i), t)
                    t = re.sub(r"<dc:creator>.*?</dc:creator>", "<dc:creator>%s</dc:creator>" % AUTORI[i % 5], t)
                    b = t.encode("utf-8")
                new = zipfile.ZipInfo(info.filename, info.date_time); new.compress_type = info.compress_type
                z.writestr(new, b)
        if i in finiti:
            pos.append("%s\t1\t0\t100\t%d\t450\n" % (path, now - i * 60))
    open(os.path.join(data, "posizioni.tsv"), "w").writelines(pos)
    with open(os.path.join(data, "cartacei.tsv"), "w") as f:  # titolo, autore, editore, pagine, ISBN, dove
        for i, a in enumerate(AUTORI[:3]):
            f.write("Cartaceo %d\t%s\tEinaudi\t200\t\t\n" % (i, a))
    with open(os.path.join(data, "consigli.tsv"), "w") as f:  # titolo, autore, motivo
        for i in (3, 7, 11, 15):
            f.write("Libro %d\t%s\tPiace a chi ha letto Libro 0\n" % (i, AUTORI[i % 5]))


def scatta(nome, n, tasti, prefs="", finiti=(), out=None, da_fine=2):
    with tempfile.TemporaryDirectory() as t:
        books, base = os.path.join(t, "libri"), os.path.join(t, "base")
        data = os.path.join(base, "dati")
        crea("build/libri/prova.epub", books, data, n, finiti)
        for f in ("fonts", "carbonella.conf", "pagine_carta.tsv"):
            p = os.path.join("pacchetto/carbonella", f)
            (shutil.copytree if os.path.isdir(p) else shutil.copy)(p, os.path.join(base, f))
        open(os.path.join(data, "preferenze.conf"), "w").write("nome = Kindle di prova\n" + prefs)
        sch = os.path.join(t, "sch")
        subprocess.run(["./build/carbonella-sim", "--base", base, "--libri", books, "--sim", sch, "--keys", tasti],
                       check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        pgm = sorted(os.listdir(sch))[-da_fine]  # l'ultima è "Torno al Kindle"; dopo i risultati l'attesa scaduta ridisegna la Libreria
        subprocess.run([sys.executable, "strumenti/pgm2png.py", sch], check=True, stdout=subprocess.DEVNULL)
        shutil.copy(os.path.join(sch, pgm.replace(".pgm", ".png")), os.path.join(out, nome + ".png"))


if __name__ == "__main__":
    out = sys.argv[1]; os.makedirs(out, exist_ok=True)
    # dalla Scrivania: giù verso il tile Libreria (il primo), centro = Libreria
    for nome, n, tasti, prefs, finiti in [
        ("libreria-pagina-piena", 30, "S,W", "", ()),
        ("libreria-celle-vuote", 30, "S,N,N,W", "", ()),
        ("ricerca-risultati", 30, "S,K,S,D,D,D,D,R,S,W", "", ()),
        ("libreria-menu", 30, "S,U,M,W", "", ()),
        ("libreria-consigli", 30, "S,U,M,D,D,S,W", "", ()),
        ("libreria-cartacea", 30, "S,U,M,D,S,W", "", ()),
        ("impostazioni-pagina-1", 5, "M,U,S,W", "", ()),
        ("impostazioni-pagina-2", 5, "M,U,S,N,W", "", ()),
        ("libreria-senza-letti", 30, "S,U,M,D,D,D,S,B,W", "", tuple(range(0, 30, 3))),
    ]:
        scatta(nome, n, tasti, prefs, finiti, out, 3 if nome == "ricerca-risultati" else 2)
