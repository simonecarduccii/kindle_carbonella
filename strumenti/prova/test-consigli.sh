#!/bin/sh
# Via la sezione Consigli: nessun riferimento nel menu, nel layout della Libreria e nel codice compilato; il codice è in archivio/consigli/.
fail=0
grep -n -i 'consigli\|advice' src/*.c src/carbonella.h | grep -v '^src/[a-z]*\.c:[0-9]*: *\(/\*\|\*\)' && { echo "FALLITO: resta un riferimento a Consigli nel codice compilato"; fail=1; }
for fn in home_menu layout_shelf; do
    body=$(awk -v f="$fn" '$0 ~ "^static [a-zA-Z *]*" f "\\(" {n=1} n&&/^}/{exit} n' src/app.c)
    [ -n "$body" ] || { echo "FALLITO: $fn non trovata"; fail=1; }
    echo "$body" | grep -qi 'consigli\|advice' && { echo "FALLITO: $fn parla ancora di Consigli"; fail=1; }
done
[ -s archivio/consigli/consigli.c.txt ] && grep -q 'commit' archivio/consigli/consigli.c.txt || { echo "FALLITO: manca archivio/consigli/consigli.c.txt con il commit di ripristino"; fail=1; }
[ -f strumenti/consigli.py ] || { echo "FALLITO: strumenti/consigli.py non va toccato"; fail=1; }
[ $fail = 0 ] && echo "test-consigli.sh: ok"
exit $fail
