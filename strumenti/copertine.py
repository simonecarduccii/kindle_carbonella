"""Copertine dei libri ricavate dai file EPUB sul Mac (solo EPUB, sola lettura).

Per un libro di libreria.tsv (percorso sul Kindle, es. /mnt/us/documents/Filosofia/x.epub)
si cerca il file sotto la cartella dei libri del Mac (CARBONELLA_LIBRI): prima con lo stesso
percorso relativo a /mnt/us/documents/ (Filosofia/x.epub), poi con il solo nome (x.epub).

Dall'EPUB si leggono META-INF/container.xml, il file OPF e la voce della copertina:
- EPUB 3: <item properties="cover-image"> nel manifest;
- EPUB 2: <meta name="cover" content="ID"> → <item id="ID"> nel manifest.

L'immagine originale (JPEG o PNG) finisce in una cache fuori dal repo,
~/Library/Caches/Carbonella/copertine/ (CARBONELLA_CACHE_COPERTINE per cambiarla):
- <sha256 del percorso>        l'immagine, byte per byte;
- <sha256 del percorso>.json   dimensione e mtime dell'EPUB, tipo dell'immagine.
Se l'EPUB cambia (dimensione o data), la voce si riscrive (sostituzione atomica, nessuna cancellazione).
I file dei libri si aprono solo in lettura; MOBI, AZW3 e PDF non sono gestiti.
"""
import hashlib
import json
import os
import posixpath
import tempfile
import xml.etree.ElementTree as ET
import zipfile
from pathlib import Path
from urllib.parse import unquote

DOCS_PREFIX = "/mnt/us/documents/"
MAX_IMMAGINE = 20 * 1024 * 1024  # oltre, si rinuncia (protezione da file anomali)
TIPI = {"image/jpeg": "image/jpeg", "image/jpg": "image/jpeg", "image/png": "image/png"}
NS_CONTAINER = "{urn:oasis:names:tc:opendocument:xmlns:container}"
NS_OPF = "{http://www.idpf.org/2007/opf}"


def cartella_cache_predefinita():
    env = os.environ.get("CARBONELLA_CACHE_COPERTINE")
    return Path(env) if env else Path.home() / "Library" / "Caches" / "Carbonella" / "copertine"


def chiave_cache(percorso):
    return hashlib.sha256(percorso.encode("utf-8")).hexdigest()


def trova_libro(percorso, libri):
    """File EPUB sul Mac per un percorso del Kindle, dentro la cartella libri, o None."""
    if not percorso.lower().endswith(".epub"):
        return None
    rel = percorso[len(DOCS_PREFIX):] if percorso.startswith(DOCS_PREFIX) else posixpath.basename(percorso)
    candidati = [rel, posixpath.basename(rel)]
    try:
        radice = Path(libri).resolve(strict=True)
    except (OSError, RuntimeError):
        return None
    for c in candidati:
        if not c or "\0" in c or any(p in ("..", "") for p in c.split("/")):
            continue
        try:
            p = (radice / c).resolve(strict=True)
            p.relative_to(radice)
        except (OSError, ValueError, RuntimeError):
            continue
        if p.is_file():
            return p
    return None


def _leggi(zf, nome, limite=MAX_IMMAGINE):
    info = zf.getinfo(nome)
    if info.file_size > limite:
        raise ValueError("voce troppo grande")
    with zf.open(info) as f:
        dati = f.read(limite + 1)
    if len(dati) > limite:
        raise ValueError("voce troppo grande")
    return dati


def estrai_copertina(epub):
    """(byte, content_type) della copertina dell'EPUB, o None se non c'è o il file non è valido."""
    try:
        with zipfile.ZipFile(epub) as zf:
            container = ET.fromstring(_leggi(zf, "META-INF/container.xml", 1024 * 1024))
            rootfile = container.find(f".//{NS_CONTAINER}rootfile")
            if rootfile is None or not rootfile.get("full-path"):
                return None
            opf_nome = rootfile.get("full-path")
            opf = ET.fromstring(_leggi(zf, opf_nome, 5 * 1024 * 1024))
            items = opf.findall(f".//{NS_OPF}manifest/{NS_OPF}item")
            voce = next((i for i in items if "cover-image" in (i.get("properties") or "").split()), None)
            if voce is None:
                meta = next((m for m in opf.iter(f"{NS_OPF}meta") if m.get("name") == "cover"), None)
                if meta is not None and meta.get("content"):
                    voce = next((i for i in items if i.get("id") == meta.get("content")), None)
            if voce is None or not voce.get("href"):
                return None
            nome = posixpath.normpath(posixpath.join(posixpath.dirname(opf_nome), unquote(voce.get("href"))))
            if nome.startswith("../") or nome == "..":
                return None
            dati = _leggi(zf, nome)
    except (OSError, KeyError, ValueError, zipfile.BadZipFile, ET.ParseError, RuntimeError, EOFError):
        return None
    if dati.startswith(b"\xff\xd8\xff"):
        return dati, "image/jpeg"
    if dati.startswith(b"\x89PNG\r\n\x1a\n"):
        return dati, "image/png"
    tipo = TIPI.get((voce.get("media-type") or "").lower())
    return (dati, tipo) if tipo else None


def _scrivi_atomico(percorso, dati):
    fd, tmp = tempfile.mkstemp(dir=percorso.parent, prefix=".tmp-")
    with os.fdopen(fd, "wb") as f:
        f.write(dati)
    os.replace(tmp, percorso)


def copertina(percorso, libri, cache=None):
    """(byte, content_type) della copertina del libro, dalla cache o estratta dall'EPUB; None se manca."""
    epub = trova_libro(percorso, libri)
    if epub is None:
        return None
    try:
        st = epub.stat()
    except OSError:
        return None
    firma = {"dimensione": st.st_size, "mtime_ns": st.st_mtime_ns}
    cache = Path(cache) if cache else cartella_cache_predefinita()
    base = cache / chiave_cache(percorso)
    meta_p = base.with_name(base.name + ".json")
    try:
        meta = json.loads(meta_p.read_text(encoding="utf-8"))
        if {k: meta.get(k) for k in firma} == firma and meta.get("tipo") in ("image/jpeg", "image/png"):
            return base.read_bytes(), meta["tipo"]
    except (OSError, ValueError):
        pass
    trovata = estrai_copertina(epub)
    if trovata is None:
        return None
    dati, tipo = trovata
    try:
        cache.mkdir(parents=True, exist_ok=True)
        _scrivi_atomico(base, dati)
        _scrivi_atomico(meta_p, json.dumps(dict(firma, tipo=tipo)).encode("utf-8"))
    except OSError:
        pass  # la cache è un aiuto: se non si scrive, la copertina si serve lo stesso
    return dati, tipo
