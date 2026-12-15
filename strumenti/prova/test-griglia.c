/* Test host della griglia unica (Libreria e Letti): 4 colonne, una sola cella, posizioni dalla stessa funzione. */
#include "carbonella.h"

#include <stdio.h>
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
    /* la copertina riempie la cella: 3:4 in 122 x 163, nessun margine */
    Rect c = cover_cell_rect(10, 20);
    CHECK(c.x == 10 && c.y == 20 && c.w == GRID_W && c.h == GRID_H, "copertina %d,%d %dx%d", c.x, c.y, c.w, c.h);
    /* sotto la copertina: solo l'autore e, se si conoscono, le pagine; mai il titolo, mai dati inventati */
    char l1[64], l2[64];
    grid_caption("Italo Calvino", 0, l1, l2, sizeof l1);
    CHECK(!strcmp(l1, "Italo Calvino") && !l2[0], "solo autore: '%s' | '%s'", l1, l2);
    grid_caption("Italo Calvino", 312, l1, l2, sizeof l1);
    CHECK(!strcmp(l1, "Italo Calvino") && !strcmp(l2, "312 pagine"), "autore e pagine: '%s' | '%s'", l1, l2);
    grid_caption("Italo Calvino", 1, l1, l2, sizeof l1);
    CHECK(!strcmp(l2, "1 pagina"), "una pagina: '%s'", l2);
    grid_caption("Italo Calvino", -5, l1, l2, sizeof l1);
    CHECK(!l2[0], "pagine negative: '%s'", l2);
    grid_caption("", 200, l1, l2, sizeof l1);
    CHECK(!strcmp(l1, "200 pagine") && !l2[0], "senza autore: '%s' | '%s'", l1, l2);
    grid_caption(NULL, 0, l1, l2, sizeof l1);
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
    if (fails)
        return 1;
    printf("test-griglia: ok\n");
    return 0;
}
