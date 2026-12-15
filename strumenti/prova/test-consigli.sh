#!/bin/sh
# Consigli sta solo nel menu della Libreria ("Consigliami dei libri"): non nel menu del libro, non nella Scrivania ne' nel layout della Libreria.
# Il codice e la sua copia sono in archivio/consigli/; dati/consigli.tsv e strumenti/consigli.py non si toccano.
fail=0
for fn in home_menu layout_home layout_shelf; do
    body=$(awk -v f="$fn" '$0 ~ "^static [a-zA-Z *]*" f "\\(" {n=1} n&&/^}/{exit} n' src/app.c)
    [ -n "$body" ] || { echo "FALLITO: $fn non trovata"; fail=1; }
    echo "$body" | grep -qi 'consigli\|advice' && { echo "FALLITO: $fn parla di Consigli"; fail=1; }
done
awk '/^int home_menu_ids/{n=1} n&&/^}/{exit} n' src/library.c | grep -qi 'consigli\|SM_ADVICE' && { echo "FALLITO: il menu del libro ha Consigli"; fail=1; }
grep -n 'advice_screen' src/app.c | grep -q . || { echo "FALLITO: manca la schermata Consigli"; fail=1; }
[ -s archivio/consigli/consigli.c.txt ] && grep -q 'commit' archivio/consigli/consigli.c.txt || { echo "FALLITO: manca archivio/consigli/consigli.c.txt con il commit di ripristino"; fail=1; }
[ -f strumenti/consigli.py ] || { echo "FALLITO: strumenti/consigli.py non va toccato"; fail=1; }
[ $fail = 0 ] && echo "test-consigli.sh: ok"
exit $fail
