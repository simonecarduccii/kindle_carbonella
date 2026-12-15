#!/bin/sh
# Controlla su una COPIA dei dati (fuori dal repo) che il menu di ogni libro abbia la voce di stato giusta.
# Uso: strumenti/controlla-menu.sh CARTELLA_LIBRI CARTELLA_DATI [CARTELLA_BASE]   -> stampa solo "errori: N (libri: M)"
set -e
cd "$(dirname "$0")/.."
make -s build/test-menu-stato >/dev/null
./build/test-menu-stato "$1" "$2" "${3:-.}"
