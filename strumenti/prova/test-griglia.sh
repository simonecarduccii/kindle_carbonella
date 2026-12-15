#!/bin/sh
# Un solo componente di griglia in src/app.c, usato da Libreria e Letti: niente seconda copia (cella di Letti 5 x 5).
f=src/app.c
fail=0
n=$(grep -c '^static void grid_book_draw(.*)$' $f)
[ "$n" = 1 ] || { echo "FALLITO: grid_book_draw definita $n volte"; fail=1; }
n=$(grep -c 'grid_book_draw(a' $f)
[ "$n" -ge 2 ] || { echo "FALLITO: grid_book_draw usata $n volte (servono Libreria e Letti)"; fail=1; }
for w in RG_W RG_H RG_PITCH RG_GX 'SHELF_COLS' 'i % 5' 'sel % 5'; do
    grep -q "$w" $f && { echo "FALLITO: resto della vecchia griglia in app.c: $w"; fail=1; }
done
[ $fail = 0 ] && echo "test-griglia.sh: ok"
exit $fail
