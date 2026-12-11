"""Operazioni conservative per backup e scrittura di file TSV."""

import csv
import os
import tempfile
from datetime import datetime
from pathlib import Path


def backup_dati(cartella_dati, cartella_backup):
    """Copia i TSV in una nuova directory datata e restituisce il suo percorso."""
    sorgente = Path(cartella_dati)
    base_backup = Path(cartella_backup)
    base_backup.mkdir(parents=True, exist_ok=True)
    data = datetime.now().strftime("%Y%m%d")
    destinazione = base_backup / data
    suffisso = 1
    while destinazione.exists():
        destinazione = base_backup / f"{data}_{suffisso}"
        suffisso += 1
    destinazione.mkdir()
    for file in sorgente.glob("*.tsv"):
        if file.is_file():
            (destinazione / file.name).write_bytes(file.read_bytes())
    return destinazione


def scrivi_tsv_atomico(percorso, righe):
    """Scrive righe TSV via file temporaneo e sostituzione atomica sotto lock."""
    path = Path(percorso)
    path.parent.mkdir(parents=True, exist_ok=True)
    lock_path = path.with_name(path.name + ".lock")
    with lock_path.open("a+b") as lock:
        try:
            import fcntl
            fcntl.flock(lock.fileno(), fcntl.LOCK_EX)
        except ImportError:
            pass
        fd, nome_tmp = tempfile.mkstemp(prefix=f".{path.name}.", suffix=".tmp", dir=path.parent)
        try:
            with os.fdopen(fd, "w", encoding="utf-8", newline="") as stream:
                writer = csv.writer(stream, delimiter="\t", lineterminator="\n")
                writer.writerows(righe)
                stream.flush()
                os.fsync(stream.fileno())
            os.replace(nome_tmp, path)
        finally:
            if os.path.exists(nome_tmp):
                os.unlink(nome_tmp)
