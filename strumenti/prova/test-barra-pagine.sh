#!/bin/sh
# La barra in basso (‹ precedente · n/m · seguente ›, Mono 12, y 776) e' una sola: page_bar_text/page_bar_draw in src/app.c,
# usata da Libreria, Libri letti, risultati, Impostazioni e dalle liste a pagine. Nessun "Pagina x di y" grigio al centro.
f=src/app.c
fail=0
body() { awk -v f="$1" '$0 ~ "^static [a-zA-Z *]*" f "\\(.*[^;]$" {n=1} n&&/^}/{exit} n' $f; }
grep -q 'Pagina %d di' $f && { echo "FALLITO: resta \"Pagina %d di\" in $f"; fail=1; }
grep -q 'page_footer' $f && { echo "FALLITO: resta page_footer"; fail=1; }
bt=$(body page_bar_text)
echo "$bt" | grep -q 'FACE_MONO, 12' || { echo "FALLITO: page_bar_text non e' Mono 12"; fail=1; }
echo "$bt" | grep -q 'G_GRAFITE' || { echo "FALLITO: page_bar_text non e' grafite"; fail=1; }
echo "$(body page_bar_draw)" | grep -q 'page_arrows(' || { echo "FALLITO: page_bar_draw non usa page_arrows"; fail=1; }
echo "$(body page_bar_draw)" | grep -q 'page_indicator(' || { echo "FALLITO: page_bar_draw non usa page_indicator"; fail=1; }
for fn in list_run settings_draw search_page_draw rpage_draw; do
    body $fn | grep -q 'page_bar_draw(c\?[a-z>&-]*, *776\|page_bar_draw(.*776' || { echo "FALLITO: $fn non usa page_bar_draw a y 776"; fail=1; }
done
grep -q 'page_bar_text(c, y' $f || { echo "FALLITO: la Libreria (Deco) non usa page_bar_text"; fail=1; }
# nessun disegno di precedente/seguente fuori da page_bar_text
n=$(grep -c 'page_arrows(' $f); [ "$n" = 2 ] || { echo "FALLITO: page_arrows usato $n volte in $f (solo page_bar_draw e la Libreria)"; fail=1; }
[ $fail = 0 ] && echo "test-barra-pagine.sh: ok"
exit $fail
