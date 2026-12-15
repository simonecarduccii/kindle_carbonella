/* Test host della griglia unica (Libreria e Letti): 4 colonne, una sola cella, posizioni dalla stessa funzione. */
#include "carbonella.h"

#include <stdio.h>
#include <time.h>
#include <string.h>

static int fails;
#define CHECK(cond, ...)                                                                                     \
    do {                                                                                                     \
        if (!(cond)) {                                                                                       \
            printf("FALLITO: " __VA_ARGS__);                                                                 \
            printf("\n");                                                                                    \
            fails++;                                                                                         \
        }                                                                                                    \
    } while (0)

int main(void)
{
    CHECK(GRID_COLS == 4, "colonne: %d", GRID_COLS);
    CHECK(GRID_W == 122 && GRID_H == 163, "cella %d x %d", GRID_W, GRID_H); /* 3:4, come i modelli */
    for (int i = 0; i < 16; i++) {
        Rect r = grid_cell_rect(i, 200);
        int col = i % 4, row = i / 4;
        CHECK(r.x == 32 + col * (GRID_W + GRID_GAP) && r.y == 200 + row * GRID_PITCH && r.w == GRID_W && r.h == GRID_H,
              "cella %d: %d,%d %dx%d", i, r.x, r.y, r.w, r.h);
        CHECK(r.x >= 32 && r.x + r.w <= 568, "cella %d fuori dalla colonna di testo (%d..%d)", i, r.x, r.x + r.w);
    }
    /* la griglia sta dentro lo schermo (600 px) con lo stesso margine a sinistra e a destra, per ogni riga */
    for (int row = 0; row < 3; row++) {
        Rect prima = grid_cell_rect(row * GRID_COLS, 200), ultima = grid_cell_rect(row * GRID_COLS + GRID_COLS - 1, 200);
        int sx = prima.x, dx = 600 - (ultima.x + ultima.w);
        CHECK(sx >= 0 && dx >= 0 && sx == dx, "margini riga %d: sinistra %d, destra %d", row, sx, dx);
    }
    /* la Scrivania: la stessa cella con 3 colonne (168 x 224), Libreria e Letti restano a 4 */
    CHECK(DESK_COLS == 3 && GRID_COLS == 4, "colonne: scrivania %d, griglia %d", DESK_COLS, GRID_COLS);
    CHECK(GRID_CELL_W(DESK_COLS) == 168 && GRID_CELL_H(DESK_COLS) == 224, "cella scrivania %d x %d", GRID_CELL_W(DESK_COLS), GRID_CELL_H(DESK_COLS));
    CHECK(GRID_CELL_W(GRID_COLS) == GRID_W && GRID_CELL_H(GRID_COLS) == GRID_H, "stessa formula per la griglia a 4");
    for (int i = 0; i < 6; i++) {
        Rect r = grid_cell_rect_n(DESK_COLS, i, 200);
        CHECK(r.x == 32 + (i % 3) * (168 + GRID_GAP) && r.y == 200 + (i / 3) * (224 + GRID_CAP + GRID_ROW_GAP) && r.w == 168 && r.h == 224,
              "cella scrivania %d: %d,%d %dx%d", i, r.x, r.y, r.w, r.h);
    }
    Rect p0 = grid_cell_rect_n(DESK_COLS, 0, 0), p2 = grid_cell_rect_n(DESK_COLS, 2, 0);
    CHECK(p0.x == 600 - (p2.x + p2.w), "margini scrivania: %d, %d", p0.x, 600 - (p2.x + p2.w));
    Rect cd = cover_cell_rect_n(168, 224, 10, 20);
    CHECK(cd.x == 10 && cd.y == 20 && cd.w == 168 && cd.h == 224, "copertina scrivania intera: %d,%d %dx%d", cd.x, cd.y, cd.w, cd.h);
    /* la copertina riempie la cella: 3:4 in 122 x 163, nessun margine */
    Rect c = cover_cell_rect(10, 20);
    CHECK(c.x == 10 && c.y == 20 && c.w == GRID_W && c.h == GRID_H, "copertina %d,%d %dx%d", c.x, c.y, c.w, c.h);
    /* sotto la copertina: solo l'autore e, se si conoscono, le pagine; mai il titolo, mai dati inventati */
    char l1[64], l2[64], l3[16];
    grid_caption("Italo Calvino", 0, 0, l1, l2, l3, sizeof l1);
    CHECK(!strcmp(l1, "Italo Calvino") && !l2[0], "solo autore: '%s' | '%s'", l1, l2);
    grid_caption("Italo Calvino", 312, 0, l1, l2, l3, sizeof l1);
    CHECK(!strcmp(l1, "Italo Calvino") && !strcmp(l2, "312 pagine"), "autore e pagine: '%s' | '%s'", l1, l2);
    grid_caption("Italo Calvino", 1, 0, l1, l2, l3, sizeof l1);
    CHECK(!strcmp(l2, "1 pagina"), "una pagina: '%s'", l2);
    grid_caption("Italo Calvino", -5, 0, l1, l2, l3, sizeof l1);
    CHECK(!l2[0], "pagine negative: '%s'", l2);
    grid_caption("", 200, 0, l1, l2, l3, sizeof l1);
    CHECK(!strcmp(l1, "200 pagine") && !l2[0], "senza autore: '%s' | '%s'", l1, l2);
    grid_caption(NULL, 0, 0, l1, l2, l3, sizeof l1);
    CHECK(!l1[0] && !l2[0], "niente: '%s' | '%s'", l1, l2);
    /* Libri letti: 4 colonne x 3 righe = 12 libri per pagina, tutte le righe dentro lo schermo, sopra la riga dei tasti (776) */
    CHECK(GRID_READ_PER_PAGE == 12, "libri per pagina: %d", GRID_READ_PER_PAGE);
    Rect ultima = grid_cell_rect(GRID_READ_PER_PAGE - 1, 122);
    CHECK(ultima.y + ultima.h + GRID_CAP <= 776, "la terza riga arriva a %d", ultima.y + ultima.h + GRID_CAP);
    CHECK(page_count(0, 12) == 0 && page_count(1, 12) == 1 && page_count(12, 12) == 1 && page_count(13, 12) == 2 &&
              page_count(25, 12) == 3, "pagine: %d %d %d %d %d", page_count(0, 12), page_count(1, 12), page_count(12, 12),
          page_count(13, 12), page_count(25, 12));
    /* tasti di pagina: avanti +1, indietro -1, mai oltre la prima e l'ultima; gli altri tasti non cambiano pagina */
    CHECK(page_step(K_NEXT) == 1 && page_step(K_PREV) == -1 && page_step(K_UP) == 0 && page_step(K_SELECT) == 0, "tasti");
    /* Libri letti per annata: su e giù cambiano SEMPRE anno (mai la pagina dello stesso anno), i tasti di pagina cambiano pagina */
    CHECK(read_year_step(K_UP) == -1 && read_year_step(K_DOWN) == 1 && read_year_step(K_NEXT) == 0 && read_year_step(K_PREV) == 0 &&
              read_year_step(K_LEFT) == 0, "read_year_step");
    {
        const int y[] = { 2024, 2024, 2023, 2022, 2022, -1 }; /* pagine: 2024 in due, 2023, 2022 in due, senza data */
        CHECK(year_page(y, 6, 0, 1) == 2 && year_page(y, 6, 1, 1) == 2, "giù da 2024: %d %d", year_page(y, 6, 0, 1), year_page(y, 6, 1, 1));
        CHECK(year_page(y, 6, 2, -1) == 0 && year_page(y, 6, 4, -1) == 2, "su: %d %d", year_page(y, 6, 2, -1), year_page(y, 6, 4, -1));
        CHECK(year_page(y, 6, 3, 1) == 5 && year_page(y, 6, 4, 1) == 5, "giù da 2022: %d %d", year_page(y, 6, 3, 1), year_page(y, 6, 4, 1));
        CHECK(year_page(y, 6, 0, -1) == -1 && year_page(y, 6, 1, -1) == -1, "su dal primo anno: nessun anno (la scrivania)");
        CHECK(year_page(y, 6, 5, 1) == -1, "giù dall'ultimo anno: nessun anno");
    }
    /* Libri letti: sotto la copertina l'autore e la data di fine gg/mm/aaaa (solo se si conosce il giorno), mai pagine né percentuale */
    {
        struct tm tm = { .tm_year = 2024 - 1900, .tm_mon = 2, .tm_mday = 12, .tm_hour = 12, .tm_isdst = -1 };
        long long t = (long long)mktime(&tm);
        char d[32];
        read_date_str(t, 3, d, sizeof d);
        CHECK(!strcmp(d, "12/03/2024"), "data: '%s'", d);
        read_date_str(t, 2, d, sizeof d);
        CHECK(!d[0], "solo il mese: niente data inventata ('%s')", d);
        read_date_str(t, 1, d, sizeof d);
        CHECK(!d[0], "solo l'anno: niente data ('%s')", d);
        read_date_str(0, 3, d, sizeof d);
        CHECK(!d[0], "data assente: riga vuota ('%s')", d);
        read_date_str(1, 3, d, sizeof d);
        CHECK(!d[0], "letto, data ignota (1): riga vuota ('%s')", d);
        char a1[64], a2[64];
        grid_caption_read("Italo Calvino", t, 3, a1, a2, sizeof a1);
        CHECK(!strcmp(a1, "Italo Calvino") && !strcmp(a2, "12/03/2024"), "letti: '%s' | '%s'", a1, a2);
        grid_caption_read("Italo Calvino", 0, 0, a1, a2, sizeof a1);
        CHECK(!strcmp(a1, "Italo Calvino") && !a2[0], "letti senza data: '%s' | '%s'", a1, a2);
        CHECK(GRID_SUB_PAGES != GRID_SUB_PERCENT && GRID_SUB_PERCENT != GRID_SUB_DATE && GRID_SUB_PAGES != GRID_SUB_DATE, "tre tipi di seconda riga");
    }
    /* tile con conteggio ("Libreria" a sinistra, il numero a destra): il numero tocca il bordo interno destro, il nome il sinistro,
     * il nome non entra mai nello spazio del numero */
    {
        int cx, nm;
        tile_caption_pos(168, 60, 20, &cx, &nm);
        CHECK(cx == 168 - 20 && nm == cx - TILE_CAP_GAP, "tile: numero a %d, nome fino a %d", cx, nm);
        tile_caption_pos(168, 140, 30, &cx, &nm);
        CHECK(cx == 138 && nm == 138 - TILE_CAP_GAP && nm < 140, "nome lungo: tagliato a %d", nm);
        tile_caption_pos(122, 50, 0, &cx, &nm);
        CHECK(cx == 122 && nm == 122, "senza numero: il nome ha tutta la larghezza (%d)", nm);
    }
    /* Scrivania: ogni tile (Libreria e libri, anche pochi) ha la stessa cella (stessa altezza, stessa area), 3 colonne, la copertina
     * la riempie centrata e intera */
    for (int n = 1; n <= DESK_MAX + 1; n++)
        for (int k = 0; k < n; k++) {
            Rect r = desk_cell_rect(k, 72), r0 = desk_cell_rect(0, 72), cv = cover_cell_rect_n(r.w, r.h, r.x, r.y);
            CHECK(r.w == r0.w && r.h == r0.h && r.w * r.h == 168 * 224, "scrivania: tile %d di %d: %dx%d", k, n, r.w, r.h);
            CHECK(r.x == 32 + (k % DESK_COLS) * (168 + GRID_GAP) && r.y == 72 + (k / DESK_COLS) * (224 + GRID_CAP + GRID_ROW_GAP), "scrivania: posizione %d", k);
            CHECK(cv.x == r.x && cv.y == r.y && cv.w == r.w && cv.h == r.h, "scrivania: la copertina %d riempie la cella", k);
        }
    /* il resto della Scrivania: se la copertina ha un'altra proporzione resta intera e centrata nella stessa cella */
    {
        const int src[3][2] = { { 600, 800 }, { 500, 800 }, { 800, 600 } };
        for (int i = 0; i < 3; i++) {
            int w, h;
            cover_fit(168, 224, src[i][0], src[i][1], &w, &h);
            CHECK(w <= 168 && h <= 224 && (w == 168 || h == 224), "proporzione %d: %dx%d mai tagliata", i, w, h);
            CHECK(w * src[i][1] / 100 >= h * src[i][0] / 100 - src[i][1] / 50 && w * src[i][1] / 100 <= h * src[i][0] / 100 + src[i][1] / 50, "proporzione %d mantenuta", i);
        }
    }
    /* sotto l'autore: pagine a sinistra (x 0), percentuale al bordo destro della cella; se manca una, l'altra resta al suo lato */
    {
        int px, nm;
        tile_caption_pos(168, 70, 28, &px, &nm);
        CHECK(px == 168 - 28 && nm == px - TILE_CAP_GAP, "pagine e %%: %% a %d, pagine fino a %d", px, nm);
        tile_caption_pos(168, 0, 28, &px, &nm);
        CHECK(px == 140, "solo percentuale: resta a destra (%d)", px);
        tile_caption_pos(168, 70, 0, &px, &nm);
        CHECK(px == 168 && nm == 168, "solo pagine: restano a sinistra, tutta la larghezza (%d)", nm);
    }
    /* su e giù muovono la selezione tra le righe (stessa colonna); fuori dalla prima/ultima riga: -1 = cambia anno */
    CHECK(grid_row_move(12, 4, 5, -1) == 1 && grid_row_move(12, 4, 5, 1) == 9, "righe: %d %d", grid_row_move(12, 4, 5, -1), grid_row_move(12, 4, 5, 1));
    CHECK(grid_row_move(12, 4, 2, -1) == -1 && grid_row_move(12, 4, 11, 1) == -1, "bordi: su dalla prima riga e giù dall'ultima cambiano anno");
    CHECK(grid_row_move(12, 4, 7, 1) == 11 && grid_row_move(12, 4, 6, -1) == 2, "colonna mantenuta: %d %d", grid_row_move(12, 4, 7, 1), grid_row_move(12, 4, 6, -1));
    CHECK(grid_row_move(10, 4, 3, 1) == 7 && grid_row_move(10, 4, 7, 1) == 9, "riga incompleta (10 libri): colonna 3 -> %d, colonna 3 dalla seconda -> ultimo libro %d", grid_row_move(10, 4, 3, 1), grid_row_move(10, 4, 7, 1));
    CHECK(grid_row_move(6, 4, 1, 1) == 5 && grid_row_move(6, 4, 2, 1) == 5 && grid_row_move(6, 4, 5, 1) == -1, "6 libri: giù dalla colonna 2 -> ultimo (%d), dall'ultima riga -> anno", grid_row_move(6, 4, 2, 1));
    CHECK(grid_row_move(3, 4, 1, 1) == -1 && grid_row_move(3, 4, 1, -1) == -1 && grid_row_move(1, 4, 0, 1) == -1, "meno di una riga intera: giù passa all'anno");
    /* intestazione "2024 · 14 libri · 1/2": niente "(02)", l'indicatore solo se l'anno ha più pagine */
    char h[64];
    read_header(2024, 14, 1, 2, h, sizeof h);
    CHECK(!strcmp(h, "2024 · 14 libri · 1/2"), "intestazione: '%s'", h);
    read_header(2024, 9, 1, 1, h, sizeof h);
    CHECK(!strcmp(h, "2024 · 9 libri"), "una pagina: '%s'", h);
    read_header(2023, 1, 1, 1, h, sizeof h);
    CHECK(!strcmp(h, "2023 · 1 libro"), "un libro: '%s'", h);
    read_header(-1, 3, 2, 3, h, sizeof h);
    CHECK(!strcmp(h, "Senza data · 3 libri · 2/3"), "senza data: '%s'", h);
    /* in fondo: "seguente ›" a destra se c'è una pagina dopo, "‹ precedente" a sinistra se ce n'è una prima, niente se la pagina è una */
    char pv[24], nx[24];
    page_arrows(1, 2, pv, nx, sizeof pv);
    CHECK(!pv[0] && !strcmp(nx, "seguente ›"), "prima pagina: '%s' '%s'", pv, nx);
    page_arrows(2, 3, pv, nx, sizeof pv);
    CHECK(!strcmp(pv, "‹ precedente") && !strcmp(nx, "seguente ›"), "pagina di mezzo: '%s' '%s'", pv, nx);
    page_arrows(3, 3, pv, nx, sizeof pv);
    CHECK(!strcmp(pv, "‹ precedente") && !nx[0], "ultima: '%s' '%s'", pv, nx);
    page_arrows(1, 1, pv, nx, sizeof pv);
    CHECK(!pv[0] && !nx[0], "una pagina sola: nessun segnale");
    CHECK(page_move(0, 3, 1) == 1 && page_move(2, 3, 1) == 2 && page_move(0, 3, -1) == 0 && page_move(2, 3, -1) == 1 &&
              page_move(0, 1, 1) == 0, "cambio pagina");
    char ind[16];
    page_indicator(1, 3, ind, sizeof ind);
    CHECK(!strcmp(ind, "1/3"), "indicatore '%s'", ind);
    page_indicator(3, 3, ind, sizeof ind);
    CHECK(!strcmp(ind, "3/3"), "indicatore '%s'", ind);
    page_indicator(1, 1, ind, sizeof ind);
    CHECK(!ind[0], "una sola pagina: nessun indicatore ('%s')", ind);
    page_indicator(1, 0, ind, sizeof ind);
    CHECK(!ind[0], "nessuna pagina: nessun indicatore ('%s')", ind);
    /* Scrivania: sotto l'autore a sinistra le pagine e a destra la percentuale letta (colonna 4 di posizioni.tsv);
     * se il dato manca (-1) o è 0 non si mostra niente, mai "0%" */
    grid_caption("Italo Calvino", 312, 42, l1, l2, l3, sizeof l1);
    CHECK(!strcmp(l1, "Italo Calvino") && !strcmp(l2, "312 pagine") && !strcmp(l3, "42%"), "scrivania: '%s' | '%s' | '%s'", l1, l2, l3);
    grid_caption("Italo Calvino", 312, -1, l1, l2, l3, sizeof l1);
    CHECK(!l3[0], "percentuale mancante: '%s'", l3);
    grid_caption("Italo Calvino", 312, 0, l1, l2, l3, sizeof l1);
    CHECK(!l3[0], "percentuale 0: '%s'", l3);
    grid_caption("Italo Calvino", 0, 100, l1, l2, l3, sizeof l1);
    CHECK(!l2[0] && !strcmp(l3, "100%"), "solo percentuale: '%s' | '%s'", l2, l3);
    grid_caption("Italo Calvino", 0, 101, l1, l2, l3, sizeof l1);
    CHECK(!l3[0], "percentuale oltre 100: '%s'", l3);
    /* due toni sotto la copertina: autore nero puro (0 sullo schermo), pagine il grigio scuro già usato (G_GRAFITE) */
    CHECK(GRID_INK_AUTHOR == G_NERO_PURO && tema_rgb(GRID_INK_AUTHOR) == 0, "autore: inchiostro %d, schermo %d", GRID_INK_AUTHOR,
          tema_rgb(GRID_INK_AUTHOR));
    CHECK(GRID_INK_PAGES == G_GRAFITE && GRID_INK_PAGES % 17 == 0 && tema_rgb(GRID_INK_PAGES) > 0 && tema_rgb(GRID_INK_PAGES) < 0x80,
          "pagine: inchiostro %d, schermo %d", GRID_INK_PAGES, tema_rgb(GRID_INK_PAGES));
    CHECK(GRID_INK_AUTHOR != GRID_INK_PAGES, "i due toni devono essere diversi");
    /* un po' di spazio tra il testo sotto la copertina e la riga dopo: almeno 12 px, meno di una riga (30), copertine sempre alte 163 */
    for (int i = 0; i < 8; i++) {
        Rect r = grid_cell_rect(i, 122), sotto = grid_cell_rect(i + GRID_COLS, 122);
        int spazio = sotto.y - (r.y + r.h + GRID_TEXT_END);
        CHECK(spazio >= 12 && spazio < 30, "spazio tra il testo e la riga dopo: %d px", spazio);
        CHECK(r.h == 163, "copertina alta %d", r.h);
    }
    {
        Rect ult = grid_cell_rect(GRID_READ_PER_PAGE - 1, 122);
        CHECK(ult.y + ult.h + GRID_TEXT_END <= 770, "l'ultima riga di Libri letti finisce a %d", ult.y + ult.h + GRID_TEXT_END);
    }
    if (fails)
        return 1;
    printf("test-griglia: ok\n");
    return 0;
}
