#!/bin/sh
# Test host: il nome visibile è "Brace" e nel codice non ci sono bianchi o neri puri (#FFF, #000).
# I simboli interni, le cartelle e il nome del repo restano "carbonella".
cd "$(dirname "$0")/../.." || exit 1
ERR=0
fail() { echo "FALLITO: $*"; ERR=1; }

# 1. Nessun testo visibile "Carbonella" nelle stringhe del programma (C) e nel pacchetto per il Kindle.
if grep -n '"[^"]*Carbonella' src/*.c src/*.h; then fail "stringhe con Carbonella in src/"; fi
# Identificatori e percorsi (X-Carbonella-Token, ~/Library/Caches/Carbonella, ...) restano: si salta
# "Carbonella" attaccato a - / _ . o a un backtick.
if grep -n 'Carbonella' pacchetto/extensions/carbonella/menu.json pacchetto/extensions/carbonella/config.xml \
    pacchetto/carbonella/carbonella.conf README.md docs/*.md | grep -v -E '[-/_.`]Carbonella|Carbonella[-_/.`]'; then
    fail "Carbonella nel menu KUAL, nelle impostazioni o nei docs"
fi
grep -q '"name": "Brace"' pacchetto/extensions/carbonella/menu.json || fail "il menu KUAL non si chiama Brace"
grep -q '<name>Brace</name>' pacchetto/extensions/carbonella/config.xml || fail "config.xml non si chiama Brace"
grep -q '^nome = Brace' pacchetto/carbonella/carbonella.conf || fail "nome predefinito non Brace"
grep -q '"nome", "Brace"' src/app.c || fail "nome predefinito nel codice non Brace"
grep -q '"Brace %s", CARBONELLA_VERSION' src/app.c || fail "versione nel menu senza Brace"

# 2. Colori: nessun #FFF/#FFFFFF/#000/#000000 nel codice e nel pacchetto.
if grep -n -i -E '#(fff|000)([^0-9a-f]|$)|#(ffffff|000000)' src/*.c src/*.h pacchetto/carbonella/*.conf; then
    fail "bianco o nero puro nel codice"
fi

[ $ERR = 0 ] && echo "test-nome: tutto ok (Brace, nessun #FFF o #000)"
exit $ERR
