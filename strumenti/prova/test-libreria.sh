#!/bin/sh
# Menu della Libreria: le voci stanno nel menu della Libreria e non nel menu del libro ne' nella Scrivania; Consigli resta tolto dal menu
# principale; la spunta si salva in preferenze.conf; la cartacea non e' piu' una linguetta.
fail=0
body() { awk -v f="$1" '$0 ~ "^static [a-zA-Z *]*" f "\\(.*[^;]$" {n=1} n&&/^}/{exit} n' src/app.c; }
for fn in home_menu layout_home layout_shelf; do
    body $fn | grep -qi 'consigli\|advice' && { echo "FALLITO: $fn parla di Consigli"; fail=1; }
done
awk '/^int home_menu_ids/{n=1} n&&/^}/{exit} n' src/library.c | grep -qi 'consigli\|SM_ADVICE' && { echo "FALLITO: home_menu_ids ha Consigli"; fail=1; }
grep -q 'Consigliami dei libri' src/library.c || { echo "FALLITO: manca la voce \"Consigliami dei libri\""; fail=1; }
body save_prefs | grep -q 'PREF_SHOW_READ' || { echo "FALLITO: save_prefs non scrive la spunta dei libri gia' letti"; fail=1; }
grep -q 'a->show_read = settings_int(&a->cfg, PREF_SHOW_READ, 1)' src/app.c || { echo "FALLITO: la spunta non e' riletta all'avvio (default: mostra)"; fail=1; }
body layout_shelf | grep -q 'shelf_visible(' || { echo "FALLITO: layout_shelf non filtra i libri gia' letti"; fail=1; }
grep -q 'shelf_tabs\|"Libri cartacei"\|"Libreria Kindle"' src/app.c && { echo "FALLITO: resta la linguetta della cartacea"; fail=1; }
body shelf_run | grep -q 'shelf_menu(' || { echo "FALLITO: shelf_run non apre il menu della Libreria"; fail=1; }
# la voce "Cerca un libro" e il tasto tastiera chiamano la stessa funzione
body shelf_menu | grep -q 'book_search(' || { echo "FALLITO: il menu non chiama book_search"; fail=1; }
[ "$(awk '/case K_KEYBOARD/{n=1} n&&/book_search\(/{c++;n=0} END{print c+0}' src/app.c)" -ge 1 ] || { echo "FALLITO: il tasto tastiera non chiama book_search"; fail=1; }
[ $fail = 0 ] && echo "test-libreria.sh: ok"
exit $fail
