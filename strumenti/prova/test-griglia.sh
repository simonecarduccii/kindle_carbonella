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
# i tasti di pagina del Kindle 4 (src/input.c): 104 e 191 avanti, 109 e 193 indietro
awk '/case 104:/{a=1} /case 191:/{b=1} /return K_NEXT/{if(a&&b)n=1} /case 109:/{c=1} /case 193:/{d=1} /return K_PREV/{if(c&&d)p=1} END{exit !(n&&p)}' src/input.c \
    || { echo "FALLITO: i codici 104/191 (avanti) e 109/193 (indietro) non sono mappati su K_NEXT/K_PREV"; fail=1; }
grep -q 'page_step(k)' $f || { echo "FALLITO: Libri letti non usa page_step per i tasti di pagina"; fail=1; }
# nel componente: la riga dell'autore usa GRID_INK_AUTHOR, quella delle pagine GRID_INK_PAGES, nessun altro colore di testo
body=$(awk '/^static void grid_book_draw\(.*\)$/{n++} n==1&&/^}/{exit} n==1' $f)
echo "$body" | grep 'l1, ' | grep -q 'GRID_INK_AUTHOR' || { echo "FALLITO: l'autore non usa GRID_INK_AUTHOR"; fail=1; }
echo "$body" | grep 'l2, ' | grep -q 'GRID_INK_PAGES' || { echo "FALLITO: le pagine non usano GRID_INK_PAGES"; fail=1; }
echo "$body" | grep 'font_draw_text' | grep -q 'G_NERO_PURO\|G_CENERE\|G_NERO\b' && { echo "FALLITO: testo con un colore fuori dai due toni"; fail=1; }
# la Scrivania usa la stessa cella: layout_home con sl_small, nessuna cella grande (G_CW) e la percentuale solo da lì
home=$(awk '/^static void layout_home\(/{n=1} n&&/^}/{exit} n' $f)
echo "$home" | grep -q 'sl_small_n(' || { echo "FALLITO: layout_home non usa la cella della griglia (sl_small)"; fail=1; }
echo "$home" | grep -q 'G_CW\|G_CH\|G_FRAME_H' && { echo "FALLITO: layout_home usa ancora la cella grande"; fail=1; }
grep -q 'grid_book_draw(a, it->e, x, yy, g_desk ? DESK_COLS : GRID_COLS, focus, g_desk ? GRID_SUB_PERCENT : GRID_SUB_PAGES)' $f || { echo "FALLITO: la percentuale non passa dal componente con g_desk"; fail=1; }
# un solo componente con le colonne come parametro: la Scrivania ne passa DESK_COLS, Libreria e Letti GRID_COLS
grep -q '^static void grid_book_draw(App \*a, const LibEntry \*e, int x, int y, int cols, int focus, int sub)$' $f || { echo "FALLITO: grid_book_draw senza il parametro cols"; fail=1; }
echo "$home" | grep -q 'DESK_COLS' || { echo "FALLITO: layout_home non usa DESK_COLS"; fail=1; }
echo "$home" | grep -q 'GRID_COLS' && { echo "FALLITO: layout_home usa ancora GRID_COLS"; fail=1; }
# Libri letti: su e giù cambiano anno (year_page), mai riga o pagina dello stesso anno; i tasti di pagina restano nell'anno
run=$(awk '/^static int read_run\(/{n=1} n&&/^}/{exit} n' $f)
echo "$run" | grep -q 'year_page(' || { echo "FALLITO: read_run non cambia anno con su e giù (year_page)"; fail=1; }
echo "$run" | grep -q 'grid_row_move(' || { echo "FALLITO: su e giù non muovono la selezione tra le righe (grid_row_move)"; fail=1; }
echo "$run" | grep -q 'page_move(pg->part - 1, pg->parts' || { echo "FALLITO: i tasti di pagina non restano nell'anno"; fail=1; }
grep -q 'rpage_title' $f && { echo "FALLITO: resta il vecchio titolo con (N)"; fail=1; }
# Letti: la seconda riga è la data; il tile Libreria riempie la cella intera, ha il riquadro di selezione e il conteggio a destra
grep -q 'GRID_COLS, focus, GRID_SUB_DATE)' $f || { echo "FALLITO: Libri letti non usa GRID_SUB_DATE"; fail=1; }
sd=$(awk '/^static void sl_draw_item\(/{n=1} n&&/^}/{exit} n' $f)
echo "$sd" | grep -q 'folder_binders_sized(a, x, yy, gw, gh)' || { echo "FALLITO: il tile Libreria non riempie la cella (come le copertine)"; fail=1; }
echo "$sd" | grep -q 'tile_caption_pos(' || { echo "FALLITO: il tile con conteggio non usa tile_caption_pos"; fail=1; }
echo "$sd" | awk '/it->coll == 2/{a=1} /it->coll == 3/{a=0} /else if \(it->coll\)/{b=1} b' | grep -q 'focus' || { echo "FALLITO: il tile Libreria selezionato non ha il riquadro"; fail=1; }
echo "$home" | grep -q 'desk_cell_rect(' || { echo "FALLITO: layout_home non usa desk_cell_rect"; fail=1; }
gb=$(awk '/^static void grid_book_draw\(.*\)$/{n++} n==1&&/^}/{exit} n==1' $f)
echo "$gb" | grep -q 'tile_caption_pos(' || { echo "FALLITO: pagine a sinistra e % a destra senza tile_caption_pos"; fail=1; }
# copertine piccole: shelf_run (aperta dalla Scrivania) non deve azzerare g_desk/g_shelf all'uscita, ma ripristinarli
# a quelli della schermata che l'ha aperta, o la Scrivania al ritorno si ridisegna con la cella a 4 colonne
sr=$(awk '/^static int shelf_run\(.*\)$/{n++} n==1&&/^}/{exit} n==1' $f)
echo "$sr" | grep -q 'g_desk = 0;' && { echo "FALLITO: shelf_run azzera g_desk all'uscita (la Scrivania torna con copertine piccole)"; fail=1; }
echo "$sr" | grep -q 'g_desk = prev_desk;' || { echo "FALLITO: shelf_run non ripristina g_desk all'uscita"; fail=1; }
echo "$sr" | grep -q 'g_shelf = prev_shelf;' || { echo "FALLITO: shelf_run non ripristina g_shelf all'uscita"; fail=1; }
# spunta dallo storico (anche senza EPUB) e pop up "Segna come finito?" dopo Home sopra la home
grep -q 'library_ghost(&a->ghosts' $f || { echo "FALLITO: scan_library non crea i fantasmi con library_ghost (spunta dallo storico)"; fail=1; }
fa=$(awk '/^static void finish_ask\(/{n=1} n&&/^}/{exit} n' $f)
echo "$fa" | grep -q 'finish_prompt_due(' || { echo "FALLITO: finish_ask non usa finish_prompt_due"; fail=1; }
echo "$fa" | grep -q 'confirm_popup(a, "Segna come finito?")' || { echo "FALLITO: manca il pop up Segna come finito?"; fail=1; }
echo "$fa" | grep -q 'storico_mark_finished(' || { echo "FALLITO: Si non scrive lo storico"; fail=1; }
echo "$sr" | grep -q 'finish_ask(a' || { echo "FALLITO: la home non chiama finish_ask dopo averla disegnata"; fail=1; }
rr=$(awk '/^static Next run_reader\(/{n=1} n&&/^}/{exit} n' $f)
echo "$rr" | grep -q 'g_finish_path' || { echo "FALLITO: Home dal lettore non prepara il pop up"; fail=1; }
[ $fail = 0 ] && echo "test-griglia.sh: ok"
exit $fail
