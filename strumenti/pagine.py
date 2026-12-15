#!/usr/bin/env python3
"""Pagine dell'edizione cartacea per Brace: dati/pagine.tsv (percorso, pagine, fonte), cercate su Open Library.

Sul Mac, sola lettura di dati/libreria.tsv; scrive dati/pagine.tsv (o --uscita). Per ogni libro una ricerca
gratuita su Open Library (nessuna chiave, nessuna spesa) con SOLO titolo e autore: mai il percorso del file, mai
voti, date di lettura o altro. Prende number_of_pages_median (o number_of_pages) dal primo risultato che
corrisponde a titolo e autore; se non trova non scrive la riga (Brace mostra solo l'autore).
Una richiesta al secondo; la cache (--cache, default ~/carbonella-prove/cache-pagine.json) ricorda anche i "non
trovato", quindi una ricerca già fatta non si ripete. Un errore di rete non si ricorda: alla prossima esecuzione
si riprova. Il file si copia a mano sul Kindle, in carbonella/dati/pagine.tsv.
"""
import argparse
import json
import re
import sys
import time
import unicodedata
import urllib.parse
import urllib.request
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from strumenti.scrittura_sicura import scrivi_tsv_atomico  # noqa: E402

SEARCH = "https://openlibrary.org/search.json"


def norm(s):
    s = unicodedata.normalize("NFD", s or "").lower()
    s = "".join(c for c in s if unicodedata.category(c) != "Mn")
    return " ".join(re.findall(r"[a-z0-9]+", s))


def url_ricerca(titolo, autore):
    """Solo titolo e autore (più i campi che vogliamo indietro)."""
    q = {"title": titolo, "author": autore, "fields": "title,author_name,number_of_pages_median,number_of_pages", "limit": "10"}
    return SEARCH + "?" + urllib.parse.urlencode(q)


def _titolo_uguale(a, b):
    return a == b or a.startswith(b + " ") or b.startswith(a + " ")


def pagine_da_risposta(testo, titolo, autore):
    """Pagine del primo risultato che corrisponde a titolo e autore (e ha le pagine), None se non c'è."""
    try:
        docs = json.loads(testo).get("docs", [])
    except (ValueError, AttributeError):
        return None
    nt = norm(titolo)
    parole = [w for w in norm(autore).split() if len(w) > 1]
    if not nt or not parole:
        return None
    for d in docs:
        if not isinstance(d, dict) or not _titolo_uguale(norm(d.get("title", "")), nt):
            continue
        autori = {w for a in d.get("author_name") or [] for w in norm(a).split()}
        if not all(w in autori for w in parole):
            continue
        n = d.get("number_of_pages_median") or d.get("number_of_pages")
        if isinstance(n, int) and n > 0:
            return n
    return None


def _fetch(url):
    req = urllib.request.Request(url, headers={"User-Agent": "brace-pagine/1.0"})
    with urllib.request.urlopen(req, timeout=20) as r:
        return r.read().decode("utf-8")


def esegui(libreria, uscita, cache_path, fetch=_fetch, attendi=time.sleep):
    cache_path = Path(cache_path)
    try:
        cache = json.loads(cache_path.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        cache = {}
    libri = []
    for riga in Path(libreria).read_text(encoding="utf-8").splitlines():
        f = riga.split("\t")
        if len(f) >= 5 and f[0] and not f[0].startswith("#"):
            libri.append((f[0], f[3], f[4]))
    prima = True
    for _, titolo, autore in libri:
        chiave = norm(titolo) + "|" + norm(autore)
        if chiave in cache or not norm(titolo) or not norm(autore):
            continue
        if not prima:
            attendi(1.0)
        prima = False
        try:
            cache[chiave] = pagine_da_risposta(fetch(url_ricerca(titolo, autore)), titolo, autore)
        except (OSError, ValueError) as e:
            print(f"rete: {titolo!r}: {e}", file=sys.stderr)
            continue
        cache_path.parent.mkdir(parents=True, exist_ok=True)
        cache_path.write_text(json.dumps(cache, ensure_ascii=False), encoding="utf-8")
    righe = [["# percorso", "pagine", "fonte"]]
    for percorso, titolo, autore in libri:
        n = cache.get(norm(titolo) + "|" + norm(autore))
        if n:
            righe.append([percorso, str(n), "openlibrary"])
    scrivi_tsv_atomico(uscita, righe)
    return len(righe) - 1, len(libri)


def main():
    base = Path(__file__).resolve().parent.parent
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--libreria", default=str(base / "dati" / "libreria.tsv"))
    ap.add_argument("--uscita", default=str(base / "dati" / "pagine.tsv"))
    ap.add_argument("--cache", default=str(Path.home() / "carbonella-prove" / "cache-pagine.json"))
    a = ap.parse_args()
    trovati, tot = esegui(a.libreria, a.uscita, a.cache)
    print(f"pagine: {trovati} libri su {tot} con il numero di pagine, in {a.uscita}")


if __name__ == "__main__":
    main()
