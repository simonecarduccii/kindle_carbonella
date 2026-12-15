/* Test host della griglia unica (Libreria e Letti): 4 colonne, una sola cella, posizioni dalla stessa funzione. */
#include "carbonella.h"

#include <stdio.h>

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
    /* la copertina riempie la cella: 3:4 in 122 x 163, nessun margine */
    Rect c = cover_cell_rect(10, 20);
    CHECK(c.x == 10 && c.y == 20 && c.w == GRID_W && c.h == GRID_H, "copertina %d,%d %dx%d", c.x, c.y, c.w, c.h);
    if (fails)
        return 1;
    printf("test-griglia: ok\n");
    return 0;
}
