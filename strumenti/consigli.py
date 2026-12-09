#!/usr/bin/env python3
"""Consigli sul prossimo libro, calcolati sul Mac (RAG a costo zero, nessuna rete).

Legge i dati di Carbonella (cartella dati/ copiata dal Kindle) e gli EPUB della libreria, costruisce il
"vettore del lettore" dai libri letti pesati dal voto e dalle evidenziazioni, e cerca per somiglianza
coseno SOLO tra i libri della libreria non ancora letti. Scrive dati/consigli.tsv (5 righe:
titolo, autore, motivo); sul Kindle la voce Home "Consigli" lo mostra, senza calcolare nulla.

Uso:
  python3 strumenti/consigli.py [--dati dati] [--libri libri] [--uscita dati/consigli.tsv] [--senza-llm]

Embedding: Ollama (nomic-embed-text) SOLO se `ollama` è già installato e il modello già scaricato;
altrimenti TF-IDF locale sui testi (titolo, autore, editore, descrizione) più un bonus per lo stesso
autore o editore. Il motivo è scritto da qwen2.5 (Ollama locale) se c'è già, altrimenti a regole.
Non installa e non scarica nulla; parla solo con 127.0.0.1.
"""
import argparse
import json
import math
import os
import re
import shutil
import subprocess
import sys
import unicodedata
import urllib.request
import xml.etree.ElementTree as ET
import zipfile
from collections import Counter

N_CONSIGLI = 5
STOP = set("""il lo la i gli le un uno una di a da in con su per tra fra e ed o ma che non si se come
del dello della dei degli delle al allo alla ai agli alle dal dallo dalla dai dagli dalle nel nello nella nei
negli nelle sul sullo sulla sui sugli sulle the of and to in a is on for with by an as at from this that
it its his her their un' l' dell' nell' sull' all' dall' romanzo libro storia""".split())


def norm(s):
    s = unicodedata.normalize("NFKD", s or "")
    s = "".join(c for c in s if not unicodedata.combining(c))
    return re.sub(r"[^a-z0-9]", "", s.lower())


def tokens(text):
    text = unicodedata.normalize("NFKD", text or "")
    text = "".join(c for c in text if not unicodedata.combining(c)).lower()
    return [t for t in re.findall(r"[a-z0-9]{3,}", text) if t not in STOP]


def key(title, author):
    return norm(title), norm(author)


def stars_text(r2):
    if r2 <= 0:
        return ""
    return ("%d stelle" % (r2 // 2)) if r2 % 2 == 0 and r2 != 2 else ("1 stella" if r2 == 2 else "%d,5 stelle" % (r2 // 2))


# ------------------------------------------------------------------ lettura dei dati

def read_tsv(path, nmin):
    out = []
    try:
        with open(path, encoding="utf-8") as f:
            for line in f:
                line = line.rstrip("\r\n")
                if not line or line.startswith("#"):
                    continue
                parts = line.split("\t")
                if len(parts) >= nmin:
                    out.append(parts)
    except OSError:
        pass
    return out


def clean_html(s):
    s = re.sub(r"<[^>]+>", " ", s or "")
    return re.sub(r"\s+", " ", s).strip()


def epub_meta(path):
    """Titolo, autore, editore, descrizione (dc:*) dentro un EPUB; None se illeggibile."""
    try:
        with zipfile.ZipFile(path) as z:
            cont = ET.fromstring(z.read("META-INF/container.xml"))
            rf = next(e for e in cont.iter() if e.tag.endswith("rootfile"))
            opf = ET.fromstring(z.read(rf.attrib["full-path"]))
    except Exception:
        return None
    m = {}
    for e in opf.iter():
        t = e.tag.split("}")[-1]
        if t in ("title", "creator", "publisher", "description") and t not in m and (e.text or "").strip():
            m[t] = clean_html(e.text)
    return {"title": m.get("title", ""), "author": m.get("creator", ""),
            "publisher": m.get("publisher", ""), "description": m.get("description", "")}


def load_library(dati, libri):
    """Libri della libreria: dagli EPUB in libri/, più libreria.tsv per quelli di cui non ho il file."""
    books = {}
    byname = {}
    for root, _, files in os.walk(libri):
        for fn in files:
            if fn.lower().endswith(".epub"):
                p = os.path.join(root, fn)
                m = epub_meta(p)
                if m and m["title"]:
                    books[key(m["title"], m["author"])] = dict(m, path=p)
                    byname[fn] = key(m["title"], m["author"])
    for f in read_tsv(os.path.join(dati, "libreria.tsv"), 8):
        k = key(f[3], f[4])
        byname.setdefault(os.path.basename(f[0]), k)
        if k not in books:
            books[k] = {"title": f[3], "author": f[4], "publisher": f[6], "description": "", "path": f[0]}
        books[k]["kindle_path"] = f[0]
    return books, byname


def load_reader(dati, byname):
    """read: chiave -> dict(title, author, publisher, r2). highlights: lista di testi (con chiave libro)."""
    read = {}
    for f in read_tsv(os.path.join(dati, "storico.tsv"), 2):
        f = f + [""] * 7
        try:
            r = max(0, min(5, int(f[5] or 0)))
        except ValueError:
            r = 0
        read[key(f[0], f[1])] = {"title": f[0], "author": f[1], "publisher": f[2], "r2": r * 2}
    for f in read_tsv(os.path.join(dati, "voti.tsv"), 3):  # i voti dati sul Kindle battono lo storico
        k = key(f[0], f[1])
        try:
            v = max(0, min(10, int(f[2])))
        except ValueError:
            continue
        if k in read:
            read[k]["r2"] = v
        elif v > 0:
            read[k] = {"title": f[0], "author": f[1], "publisher": "", "r2": v, "da_voti": True}
    for f in read_tsv(os.path.join(dati, "posizioni.tsv"), 5):  # libri finiti sul Kindle
        try:
            done = int(f[3]) >= 100
        except ValueError:
            continue
        k = byname.get(os.path.basename(f[0]))
        if done and k and k not in read:
            read[k] = {"title": None, "author": None, "publisher": "", "r2": 0, "da_epub": True}
    highlights = []
    for f in read_tsv(os.path.join(dati, "evidenziazioni.tsv"), 6):
        k = byname.get(os.path.basename(f[0]))
        highlights.append((k, "\t".join(f[5:])))
    return read, highlights


# ------------------------------------------------------------------ vettori

def text_of(b):
    # titolo e autore contano doppio: spesso la descrizione manca
    return " ".join([b.get("title") or "", b.get("title") or "", b.get("author") or "", b.get("author") or "",
                     b.get("publisher") or "", b.get("description") or ""])


def tfidf_vectors(docs):
    """docs: lista di testi -> lista di dict termine->peso (tf-idf, norma 1)."""
    toks = [Counter(tokens(d)) for d in docs]
    df = Counter(t for c in toks for t in c)
    n = len(docs)
    vecs = []
    for c in toks:
        v = {t: (1 + math.log(tf)) * (math.log((1 + n) / (1 + df[t])) + 1) for t, tf in c.items()}
        nrm = math.sqrt(sum(x * x for x in v.values())) or 1.0
        vecs.append({t: x / nrm for t, x in v.items()})
    return vecs


def ollama_embedder():
    """Funzione testi -> vettori con nomic-embed-text, o None se Ollama o il modello non ci sono già."""
    exe = shutil.which("ollama")
    if not exe:
        return None
    try:
        out = subprocess.run([exe, "list"], capture_output=True, text=True, timeout=10).stdout
    except Exception:
        return None
    if "nomic-embed-text" not in out:
        return None

    def embed(texts):
        res = []
        for t in texts:
            req = urllib.request.Request("http://127.0.0.1:11434/api/embeddings", method="POST",
                                         data=json.dumps({"model": "nomic-embed-text", "prompt": t}).encode(),
                                         headers={"Content-Type": "application/json"})
            with urllib.request.urlopen(req, timeout=60) as r:
                e = json.load(r)["embedding"]
            nrm = math.sqrt(sum(x * x for x in e)) or 1.0
            res.append({i: x / nrm for i, x in enumerate(e)})
        return res
    return embed


def dot(a, b):
    if len(a) > len(b):
        a, b = b, a
    return sum(x * b.get(t, 0.0) for t, x in a.items())


def cosine(a, b):
    na = math.sqrt(sum(x * x for x in a.values()))
    nb = math.sqrt(sum(x * x for x in b.values()))
    return dot(a, b) / (na * nb) if na and nb else 0.0


def weight_of(r2):
    """Peso di un libro letto: (voto - 3) in stelle, cioè -3..+2. Senza voto: leggermente positivo."""
    return (r2 / 2.0 - 3.0) if r2 > 0 else 0.5


# ------------------------------------------------------------------ consigli

def recommend(dati, libri, embed=None, n=N_CONSIGLI):
    books, byname = load_library(dati, libri)
    read, highlights = load_reader(dati, byname)
    # i libri della libreria già letti non si consigliano; i letti sono quelli dello storico/voti/finiti
    candidates = [k for k in books if k not in read]
    if not candidates:
        return []
    # i testi: libri letti con EPUB usano la descrizione; gli altri solo i dati dello storico
    rdocs = {}
    for k, r in read.items():
        b = books.get(k)
        rdocs[k] = dict(r, **({"description": b["description"], "title": b["title"], "author": b["author"],
                               "publisher": b["publisher"] or r["publisher"]} if b else {}))
    rkeys = list(rdocs)
    hl_text = " ".join(t for _, t in highlights)
    docs = [text_of(books[k]) for k in candidates] + [text_of(rdocs[k]) for k in rkeys] + [hl_text]
    vecs = embed(docs) if embed else tfidf_vectors(docs)
    cv = dict(zip(candidates, vecs[:len(candidates)]))
    rv = dict(zip(rkeys, vecs[len(candidates):len(candidates) + len(rkeys)]))
    hv = vecs[-1]

    profile = {}
    for k in rkeys:
        w = weight_of(rdocs[k]["r2"])
        for t, x in rv[k].items():
            profile[t] = profile.get(t, 0.0) + w * x
    if hl_text.strip():
        for t, x in hv.items():
            profile[t] = profile.get(t, 0.0) + 1.0 * x  # le evidenziazioni: un libro in più molto apprezzato
    # un libro evidenziato conta di più
    for kk, _ in highlights:
        if kk in rv:
            for t, x in rv[kk].items():
                profile[t] = profile.get(t, 0.0) + 0.2 * x

    by_author, by_pub = {}, {}
    for k in rkeys:
        w = weight_of(rdocs[k]["r2"])
        a = norm(rdocs[k].get("author")); p = norm(rdocs[k].get("publisher"))
        if a:
            by_author[a] = by_author.get(a, 0.0) + w
        if p:
            by_pub[p] = by_pub.get(p, 0.0) + w

    scored = []
    for k in candidates:
        b = books[k]
        s = cosine(profile, cv[k])
        a, p = norm(b["author"]), norm(b["publisher"])
        s += 0.25 * max(-1.0, min(1.0, by_author.get(a, 0.0) / 2.0)) if a else 0.0
        s += 0.08 * max(-1.0, min(1.0, by_pub.get(p, 0.0) / 2.0)) if p else 0.0
        scored.append((s, k))
    scored.sort(key=lambda x: (-x[0], books[x[1]]["title"]))
    out = []
    for s, k in scored[:n]:
        out.append({"title": books[k]["title"], "author": books[k]["author"], "score": s,
                    "reason": reason_rules(books[k], cv[k], rkeys, rv, rdocs)})
    return out


def reason_rules(b, v, rkeys, rv, rdocs):
    """Motivo breve a regole: stesso autore, stesso editore, i due libri letti più simili e il voto."""
    parts, citato = [], None
    a, p = norm(b["author"]), norm(b["publisher"])
    for k in rkeys:
        r = rdocs[k]
        if a and norm(r.get("author")) == a and r["r2"] >= 7:
            parts.append("Stesso autore di «%s» (%s)" % (r["title"], stars_text(r["r2"])))
            citato = k
            break
    sims = sorted(((cosine(v, rv[k]), k) for k in rkeys if rdocs[k]["r2"] >= 7 or rdocs[k]["r2"] == 0),
                  key=lambda x: -x[0])
    sims = [(s, k) for s, k in sims if s > 0.05 and rdocs[k].get("title") and k != citato][:2]
    if sims:
        names = " e ".join("«%s»%s" % (rdocs[k]["title"], " (%s)" % stars_text(rdocs[k]["r2"]) if rdocs[k]["r2"] else "")
                           for _, k in sims)
        parts.append("Simile a " + names)
    if not parts and p:
        if any(norm(rdocs[k].get("publisher")) == p and rdocs[k]["r2"] >= 7 for k in rkeys):
            parts.append("Stesso editore (%s) di libri che ti sono piaciuti" % b["publisher"])
    return (". ".join(parts) if parts else "Nella tua libreria, non ancora letto")[:200]


def reason_llm(rec, read_summary):
    """Frase di motivo scritta da qwen2.5 (Ollama locale, 127.0.0.1) o None."""
    exe = shutil.which("ollama")
    if not exe:
        return None
    try:
        out = subprocess.run([exe, "list"], capture_output=True, text=True, timeout=10).stdout
        model = next((ln.split()[0] for ln in out.splitlines() if ln.startswith("qwen2.5")), None)
        if not model:
            return None
        prompt = ("Scrivi in italiano una sola frase breve (massimo 15 parole) che spiega perché consigliare "
                  "il libro «%s» di %s a un lettore. Dati: %s. Rispondi solo con la frase." %
                  (rec["title"], rec["author"], rec["reason"]))
        req = urllib.request.Request("http://127.0.0.1:11434/api/generate", method="POST",
                                     data=json.dumps({"model": model, "prompt": prompt, "stream": False}).encode(),
                                     headers={"Content-Type": "application/json"})
        with urllib.request.urlopen(req, timeout=60) as r:
            t = json.load(r)["response"].strip().replace("\n", " ").replace("\t", " ")
        return t[:200] if t else None
    except Exception:
        return None


def write_out(path, recs):
    lines = ["# Consigli sul prossimo libro, calcolati sul Mac da strumenti/consigli.py (non modificare a mano)",
             "# titolo\tautore\tmotivo"]
    for r in recs:
        lines.append("\t".join(x.replace("\t", " ").replace("\n", " ") for x in (r["title"], r["author"], r["reason"])))
    tmp = path + ".tmp"
    with open(tmp, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
    os.replace(tmp, path)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--dati", default="dati")
    ap.add_argument("--libri", default="libri")
    ap.add_argument("--uscita", default=None)
    ap.add_argument("--senza-llm", action="store_true", help="motivi sempre a regole, senza qwen2.5")
    ap.add_argument("--senza-ollama", action="store_true", help="solo TF-IDF, senza embedding di Ollama")
    args = ap.parse_args(argv)
    uscita = args.uscita or os.path.join(args.dati, "consigli.tsv")
    embed = None if args.senza_ollama else ollama_embedder()
    try:
        recs = recommend(args.dati, args.libri, embed)
    except Exception as e:  # Ollama spento a metà: ripiega sull'indice locale
        if not embed:
            raise
        print("Ollama non risponde (%s): uso TF-IDF" % e, file=sys.stderr)
        recs = recommend(args.dati, args.libri, None)
    if not args.senza_llm:
        for r in recs:
            t = reason_llm(r, None)
            if t:
                r["reason"] = t
    write_out(uscita, recs)
    print("%s: %d consigli (%s)" % (uscita, len(recs), "Ollama nomic-embed-text" if embed else "TF-IDF locale"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
