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
bs="$(body book_search)$(body search_item)$(body search_page_draw)"
for w in 'grid_book_draw(' 'page_slice(' 'page_move(' 'page_step(' 'page_arrows(' 'grid_row_move(' 'book_matches('; do
    echo "$bs" | grep -q "$w" || { echo "FALLITO: book_search non usa $w"; fail=1; }
done
grep -q 'book_result_row\|BS_ROWS' $f && { echo "FALLITO: resta la lista a righe dei risultati"; fail=1; }
echo "$bs" | grep -q 'Nessun libro trovato' || { echo "FALLITO: manca \"Nessun libro trovato\""; fail=1; }
grep -q 'RPAGE_Y 122' $f && { echo "FALLITO: Libri letti ha ancora la sua riga d'inizio, serve GRID_PAGE_Y"; fail=1; }
# titolo solo "Libreria" (nessun conteggio), indicatore "n/m" in basso al centro in Libreria, risultati e Libri letti
echo "$ls" | grep -q 'sl_deco(L, 0, SHELF_TITLE_Y, "Libreria", "")' || { echo "FALLITO: il titolo della Libreria non e' solo \"Libreria\""; fail=1; }
echo "$ls" | grep -q 'page_indicator(' || { echo "FALLITO: layout_shelf non ha l'indicatore in basso"; fail=1; }
echo "$bs" | grep -q 'page_indicator_draw(' || { echo "FALLITO: i risultati non hanno l'indicatore in basso"; fail=1; }
body rpage_draw | grep -q 'page_indicator_draw(' || { echo "FALLITO: Libri letti non ha l'indicatore in basso"; fail=1; }
echo "$bs" | grep -q '"«%s» ·' && { echo "FALLITO: il titolo dei risultati ha ancora conteggio o pagina"; fail=1; }
[ $fail = 0 ] && echo "test-pagine12.sh: ok"
exit $fail
