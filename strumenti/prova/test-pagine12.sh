#!/bin/sh
# Libreria, Libri letti e risultati di ricerca usano le stesse pagine fisse da 12 (src/app.c); nessuna lista a righe, nessun scorrimento della Libreria Kindle.
f=src/app.c
fail=0
body() { awk -v f="$1" '$0 ~ "^static [a-zA-Z *]*" f "\\(.*[^;]$" {n=1} n&&/^}/{exit} n' $f; }
ls=$(body layout_shelf)
echo "$ls" | grep -q 'page_slice(' || { echo "FALLITO: layout_shelf non usa page_slice"; fail=1; }
echo "$ls" | grep -q 'GRID_PAGE_Y' || { echo "FALLITO: layout_shelf non parte da GRID_PAGE_Y"; fail=1; }
sr=$(body shelf_run)
for w in 'page_move(' 'page_step(' ; do
    echo "$sr" | grep -q "$w" || { echo "FALLITO: shelf_run non usa $w"; fail=1; }
done
grep -q 'RPAGE_Y 122' $f && { echo "FALLITO: Libri letti ha ancora la sua riga d'inizio, serve GRID_PAGE_Y"; fail=1; }
[ $fail = 0 ] && echo "test-pagine12.sh: ok"
exit $fail
