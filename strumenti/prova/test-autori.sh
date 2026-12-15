#!/bin/sh
# Ogni punto di src/app.c che disegna un autore usa INK_AUTHOR (nero massimo), in ogni schermata.
f=src/app.c; fail=0
chk() { grep -n "$1" $f | grep -q "$2" || { echo "FALLITO: $3 non usa INK_AUTHOR"; fail=1; }; }
chk 'l1, GRID_INK_AUTHOR' 'GRID_INK_AUTHOR' "sotto la copertina"
grep -q 'define GRID_INK_AUTHOR INK_AUTHOR' src/carbonella.h || { echo "FALLITO: GRID_INK_AUTHOR non è INK_AUTHOR"; fail=1; }
# i risultati della ricerca usano la stessa cella della griglia (autore in GRID_INK_AUTHOR), non più righe proprie
grep -A3 '^static void search_item' $f | grep -q 'grid_book_draw(' || { echo "FALLITO: risultati della ricerca non usano la cella della griglia (INK_AUTHOR)"; fail=1; }
awk '/e->author, INK_AUTHOR/{n=1} END{exit !n}' $f || { echo "FALLITO: menu del libro non usa INK_AUTHOR"; fail=1; }
awk '/^ *snprintf\(t, sizeof t, "%s · %s"/{a=1} a&&/font_draw_text/{ if (/INK_AUTHOR/) ok=1; exit } END{exit !ok}' $f || { echo "FALLITO: pop up Segna come finito non usa INK_AUTHOR"; fail=1; }
[ $fail = 0 ] && echo "test-autori.sh: ok"
exit $fail
