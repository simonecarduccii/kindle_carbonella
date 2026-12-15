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
import os
import re
import sys
import time
import unicodedata
import zipfile
import urllib.parse
import urllib.request
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from strumenti.copertine import trova_libro  # noqa: E402
from strumenti.scrittura_sicura import scrivi_tsv_atomico  # noqa: E402

SEARCH = "https://openlibrary.org/search.json"
CAMPI = "title,author_name,number_of_pages_median,number_of_pages"


def norm(s):
    s = unicodedata.normalize("NFD", s or "").lower()
    s = "".join(c for c in s if unicodedata.category(c) != "Mn")
    return " ".join(re.findall(r"[a-z0-9]+", s))


def url_ricerca(titolo, autore):
    """Solo titolo e autore (più i campi che vogliamo indietro)."""
    q = {"title": titolo, "author": autore, "fields": CAMPI, "limit": "10"}
    return SEARCH + "?" + urllib.parse.urlencode(q)


def url_isbn(isbn):
    """Solo l'ISBN."""
    return SEARCH + "?" + urllib.parse.urlencode({"isbn": isbn, "fields": CAMPI, "limit": "10"})


ARTICOLI = {"il", "lo", "la", "i", "gli", "le", "l", "un", "uno", "una", "the", "a", "an"}


def titolo_corto(titolo):
    """Titolo normalizzato per il terzo tentativo: senza sottotitolo, articolo iniziale e punteggiatura (mai vuoto)."""
    t = re.split(r"\s[-–—]\s|:|\(|\[|;", titolo or "", maxsplit=1)[0]
    parole = norm(t).split()
    if len(parole) > 1 and parole[0] in ARTICOLI:
        parole = parole[1:]
    return " ".join(parole)


def _titolo_uguale(a, b):
    return a == b or a.startswith(b + " ") or b.startswith(a + " ")


VICINANZA = ["nessun_risultato", "dati_mancanti", "titolo_diverso", "autore_diverso", "edizione_senza_pagine"]


def valuta(testo, titolo, autore, corto=False):
    """(pagine, motivo): le pagine del primo risultato che corrisponde a titolo e autore; se non ci sono, il perché:
    nessun_risultato, titolo_diverso, autore_diverso, edizione_senza_pagine (dati_mancanti: manca titolo o autore)."""
    tf = titolo_corto if corto else norm
    nt = tf(titolo)
    parole = [w for w in norm(autore).split() if len(w) > 1]
    if not nt or not parole:
        return None, "dati_mancanti"
    try:
        docs = [d for d in json.loads(testo).get("docs", []) if isinstance(d, dict)]
    except (ValueError, AttributeError):
        return None, "nessun_risultato"
    if not docs:
        return None, "nessun_risultato"
    con_titolo = [d for d in docs if _titolo_uguale(tf(d.get("title", "")), nt)]
    if not con_titolo:
        return None, "titolo_diverso"
    con_autore = [d for d in con_titolo
                  if all(w in {x for a in d.get("author_name") or [] for x in norm(a).split()} for w in parole)]
    if not con_autore:
        return None, "autore_diverso"
    for d in con_autore:
        n = d.get("number_of_pages_median") or d.get("number_of_pages")
        if isinstance(n, int) and n > 0:
            return n, None
    return None, "edizione_senza_pagine"


def pagine_da_risposta(testo, titolo, autore):
    """Pagine del primo risultato che corrisponde a titolo e autore (e ha le pagine), None se non c'è."""
    return valuta(testo, titolo, autore)[0]


def pagine_da_risposta_isbn(testo):
    """Pagine del primo risultato con le pagine (l'ISBN indica già l'edizione), None se non ce ne sono."""
    try:
        docs = json.loads(testo).get("docs", [])
    except (ValueError, AttributeError):
        return None
    for d in docs:
        if isinstance(d, dict):
            n = d.get("number_of_pages_median") or d.get("number_of_pages")
            if isinstance(n, int) and n > 0:
                return n
    return None


def _isbn_valido(c):
    if len(c) == 10:
        return (sum((10 - i) * (10 if ch in "xX" else int(ch)) for i, ch in enumerate(c))) % 11 == 0
    return len(c) == 13 and sum(int(ch) * (1 if i % 2 == 0 else 3) for i, ch in enumerate(c)) % 10 == 0


def isbn_da_identificatori(identificatori):
    """Il primo dc:identifier che è un ISBN di 10 o 13 cifre con la cifra di controllo giusta (solo cifre, X finale nel 10)."""
    for i in identificatori:
        c = re.sub(r"(?i)^(urn:)?isbn:?\s*", "", (i or "").strip()).replace("-", "").replace(" ", "")
        if re.fullmatch(r"\d{9}[\dxX]|\d{13}", c) and _isbn_valido(c):
            return c.upper()
    return None


def isbn_da_epub(epub):
    """ISBN dell'EPUB (dc:identifier), o None se manca, non è un ISBN o il file non è leggibile."""
    try:
        with zipfile.ZipFile(epub) as z:
            cont = z.read("META-INF/container.xml").decode("utf-8", "replace")
            m = re.search(r'full-path="([^"]+)"', cont)
            if not m:
                return None
            opf = z.read(m.group(1)).decode("utf-8", "replace")
    except (OSError, KeyError, zipfile.BadZipFile):
        return None
    return isbn_da_identificatori(re.findall(r"<dc:identifier[^>]*>([^<]*)</dc:identifier>", opf))


def _fetch(url):
    req = urllib.request.Request(url, headers={"User-Agent": "brace-pagine/1.0"})
    with urllib.request.urlopen(req, timeout=20) as r:
        return r.read().decode("utf-8")


def _leggi_tsv(uscita):
    """Righe già in pagine.tsv: (intestazione, {percorso: riga})."""
    try:
        testo = Path(uscita).read_text(encoding="utf-8")
    except OSError:
        return ["# percorso", "pagine", "fonte"], {}
    righe = {}
    for r in testo.splitlines():
        f = r.split("\t")
        if len(f) >= 2 and f[0] and not f[0].startswith("#") and f[1].strip().isdigit():
            righe[f[0]] = f
    return ["# percorso", "pagine", "fonte"], righe


def esegui(libreria, uscita, cache_path, fetch=_fetch, attendi=time.sleep, libri=None):
    """Cerca le pagine; a pagine.tsv aggiunge solo i libri nuovi trovati (le righe che ci sono restano com'erano).
    Tre tentativi per libro: titolo e autore; ISBN dell'EPUB (se c'è in `libri`); titolo normalizzato e autore.
    Ritorna {"totale", "con_pagine", "nuovi", "motivi": {motivo: libri}} (conta i libri, cioè i percorsi)."""
    cache_path = Path(cache_path)
    try:
        cache = json.loads(cache_path.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        cache = {}
    libro = []
    for riga in Path(libreria).read_text(encoding="utf-8").splitlines():
        f = riga.split("\t")
        if len(f) >= 5 and f[0] and not f[0].startswith("#"):
            libro.append((f[0], f[3], f[4]))
    stato = {"prima": True}

    def cerca(chiave_cache, url, valuta_risposta):
        """Una ricerca (una richiesta al secondo, con cache): int pagine, o {"motivo": ...}; None se la rete fallisce."""
        v = cache.get(chiave_cache)
        if isinstance(v, (int, dict)):
            return v
        if not stato["prima"]:
            attendi(1.0)
        stato["prima"] = False
        try:
            n, motivo = valuta_risposta(fetch(url))
        except (OSError, ValueError) as e:
            print(f"rete: {url.split('?')[0]}: {e}", file=sys.stderr)
            return None  # un errore di rete non si ricorda
        cache[chiave_cache] = n if n else {"motivo": motivo}
        cache_path.parent.mkdir(parents=True, exist_ok=True)
        cache_path.write_text(json.dumps(cache, ensure_ascii=False), encoding="utf-8")
        return cache[chiave_cache]

    esiti = {}  # chiave -> (pagine, motivo, fonte)
    for percorso, titolo, autore in libro:
        chiave = norm(titolo) + "|" + norm(autore)
        if chiave in esiti:
            continue
        if not norm(titolo) or not norm(autore):
            esiti[chiave] = (None, "dati_mancanti", None)
            continue
        motivi, trovato = [], None
        r = cerca(chiave, url_ricerca(titolo, autore), lambda t, ti=titolo, au=autore: valuta(t, ti, au))
        if isinstance(r, int):
            trovato = (r, "openlibrary")
        elif r:
            motivi.append(r["motivo"])
        if not trovato and libri:  # secondo tentativo: l'ISBN dell'EPUB, solo l'ISBN a Open Library
            epub = next((trova_libro(p, libri) for p, t2, a2 in libro if norm(t2) + "|" + norm(a2) == chiave and trova_libro(p, libri)), None)
            isbn = isbn_da_epub(epub) if epub else None
            if isbn:
                r = cerca("isbn:" + isbn, url_isbn(isbn), lambda t: (pagine_da_risposta_isbn(t), "edizione_senza_pagine"))
                if isinstance(r, int):
                    trovato = (r, "openlibrary-isbn")
                elif r:
                    motivi.append(r["motivo"])
        if not trovato and titolo_corto(titolo) != norm(titolo):  # terzo: il titolo normalizzato
            r = cerca("c|" + chiave, url_ricerca(titolo_corto(titolo), autore),
                      lambda t, ti=titolo, au=autore: valuta(t, ti, au, corto=True))
            if isinstance(r, int):
                trovato = (r, "openlibrary-titolo")
            elif r:
                motivi.append(r["motivo"])
        migliore = max(motivi, key=VICINANZA.index) if motivi else "nessun_risultato"
        esiti[chiave] = (trovato[0] if trovato else None, migliore, trovato[1] if trovato else None)
    intest, esistenti = _leggi_tsv(uscita)
    righe, nuovi, motivi = [intest] + list(esistenti.values()), 0, {}
    con_pagine = 0
    for percorso, titolo, autore in libro:
        n, motivo, fonte = esiti[norm(titolo) + "|" + norm(autore)]
        if percorso in esistenti:
            con_pagine += 1
        elif n:
            righe.append([percorso, str(n), fonte])
            nuovi += 1
            con_pagine += 1
        else:
            motivi[motivo] = motivi.get(motivo, 0) + 1
    scrivi_tsv_atomico(uscita, righe)
    return {"totale": len(libro), "con_pagine": con_pagine, "nuovi": nuovi, "motivi": motivi}


def main():
    base = Path(__file__).resolve().parent.parent
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--libreria", default=str(base / "dati" / "libreria.tsv"))
    ap.add_argument("--uscita", default=str(base / "dati" / "pagine.tsv"))
    ap.add_argument("--cache", default=str(Path.home() / "carbonella-prove" / "cache-pagine.json"))
    ap.add_argument("--libri", default=os.environ.get("CARBONELLA_LIBRI", str(Path.home() / "Libri")),
                    help="cartella degli EPUB sul Mac, per l'ISBN (secondo tentativo)")
    a = ap.parse_args()
    r = esegui(a.libreria, a.uscita, a.cache, libri=a.libri if Path(a.libri).is_dir() else None)
    print(f"pagine: {r['con_pagine']} libri su {r['totale']} con il numero di pagine ({r['nuovi']} nuovi), in {a.uscita}")
    for motivo, n in sorted(r["motivi"].items(), key=lambda x: -x[1]):
        print(f"  senza pagine, {motivo}: {n}")


if __name__ == "__main__":
    main()
