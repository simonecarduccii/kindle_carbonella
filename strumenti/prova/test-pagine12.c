/* Test host delle pagine fisse da 12 (3 righe x 4 colonne) di Libreria, Libri letti e risultati di ricerca, e della ricerca per
 * titolo o autore. Le celle vuote occupano il loro posto: la griglia non cambia mai misura né posizione, anche nell'ultima pagina. */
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
    CHECK(GRID_COLS == 4 && GRID_READ_ROWS == 3 && GRID_PER_PAGE == 12, "12 celle: %d x %d = %d", GRID_COLS, GRID_READ_ROWS, GRID_PER_PAGE);
    const int N[] = { 0, 1, 11, 12, 13, 24, 25 }, PAGES[] = { 0, 1, 1, 1, 2, 2, 3 };
    for (int t = 0; t < 7; t++) {
        int n = N[t], pages = page_count(n, GRID_PER_PAGE), total = 0;
        CHECK(pages == PAGES[t], "n=%d: %d pagine (attese %d)", n, pages, PAGES[t]);
        for (int p = 0; p < pages; p++) {
            int start, cnt = page_slice(n, GRID_PER_PAGE, p, &start);
            int want = p < pages - 1 ? 12 : n - 12 * (pages - 1);
            CHECK(start == p * 12 && cnt == want, "n=%d pagina %d: da %d, %d libri (attesi %d)", n, p, start, cnt, want);
            total += cnt;
            /* le 12 celle (piene e vuote) sono sempre nello stesso posto della prima pagina, dentro lo schermo sopra i tasti (776) */
            for (int i = 0; i < GRID_PER_PAGE; i++) {
                Rect r = grid_cell_rect(i, GRID_PAGE_Y), r0 = grid_cell_rect(i, GRID_PAGE_Y);
                CHECK(r.x == r0.x && r.y == r0.y && r.w == GRID_W && r.h == GRID_H, "n=%d pagina %d cella %d cambia posto", n, p, i);
                CHECK(r.y + r.h + GRID_CAP <= 776 && r.x + r.w <= 568, "n=%d cella %d fuori dallo schermo", n, i);
            }
        }
        CHECK(total == n, "n=%d: le pagine contengono %d libri", n, total);
        /* fuori dalle pagine: niente libri */
        int st;
        CHECK(page_slice(n, GRID_PER_PAGE, pages, &st) == 0 && page_slice(n, GRID_PER_PAGE, -1, &st) == 0, "n=%d: pagina fuori limite non vuota", n);
        /* la selezione resta sulle celle piene: su, giù, sinistra e destra (come Libri letti) non escono mai da cnt */
        for (int p = 0; p < pages; p++) {
            int s0, cnt = page_slice(n, GRID_PER_PAGE, p, &s0);
            for (int sel = 0; sel < cnt; sel++)
                for (int d = -1; d <= 1; d += 2) {
                    int q = grid_row_move(cnt, GRID_COLS, sel, d);
                    CHECK(q == -1 || (q >= 0 && q < cnt), "n=%d pagina %d: da %d verso %d cade su %d (fuori dalle %d piene)", n, p, sel, d, q, cnt);
                }
        }
    }
    /* i tasti di pagina cambiano pagina, mai oltre la prima e l'ultima */
    CHECK(page_move(0, 3, page_step(K_NEXT)) == 1 && page_move(2, 3, page_step(K_NEXT)) == 2 && page_move(0, 3, page_step(K_PREV)) == 0 &&
              page_move(2, 3, page_step(K_PREV)) == 1 && page_move(0, 0, page_step(K_NEXT)) == 0, "tasti di pagina");
    /* indicatore in basso al centro, sempre "pagina/totale" (anche con una pagina sola o nessun libro); le frecce solo se la pagina esiste */
    char ind[16], l[24], r[24];
    page_indicator(2, 3, ind, sizeof ind);
    CHECK(!strcmp(ind, "2/3"), "indicatore '%s'", ind);
    page_indicator(4, 10, ind, sizeof ind);
    CHECK(!strcmp(ind, "4/10"), "indicatore '%s'", ind);
    {
        const int NB[] = { 0, 1, 12, 13, 25 };
        const char *FIRST[] = { "1/1", "1/1", "1/1", "1/2", "1/3" }, *LAST[] = { "1/1", "1/1", "1/1", "2/2", "3/3" };
        for (int t = 0; t < 5; t++) {
            int pages = page_count(NB[t], GRID_PER_PAGE);
            page_indicator(1, pages, ind, sizeof ind);
            CHECK(!strcmp(ind, FIRST[t]), "%d libri, prima pagina: '%s' (atteso %s)", NB[t], ind, FIRST[t]);
            page_indicator(pages ? pages : 1, pages, ind, sizeof ind);
            CHECK(!strcmp(ind, LAST[t]), "%d libri, ultima pagina: '%s' (atteso %s)", NB[t], ind, LAST[t]);
        }
    }
    page_arrows(1, 3, l, r, sizeof l);
    CHECK(!l[0] && r[0], "prima pagina: solo seguente");
    page_arrows(3, 3, l, r, sizeof l);
    CHECK(l[0] && !r[0], "ultima pagina: solo precedente");

    /* ricerca per titolo o autore, senza badare alle maiuscole */
    CHECK(book_matches("Il barone rampante", "Italo Calvino", "barone"), "titolo");
    CHECK(book_matches("Il barone rampante", "Italo Calvino", "BARONE"), "titolo, maiuscole");
    CHECK(book_matches("Il barone rampante", "Italo Calvino", "calvino"), "autore, minuscole");
    CHECK(book_matches("Il barone rampante", "Italo Calvino", "ITALO CAL"), "autore, maiuscole, due parole");
    CHECK(!book_matches("Il barone rampante", "Italo Calvino", "dostoevskij"), "senza risultati");
    CHECK(!book_matches("Il barone rampante", "Italo Calvino", "baroni"), "senza risultati (parola quasi uguale)");
    CHECK(!book_matches("Il barone rampante", "Italo Calvino", ""), "ricerca vuota: nessun risultato");
    CHECK(book_matches("Il barone rampante", NULL, "barone") && !book_matches("Il barone rampante", NULL, "calvino"), "autore assente");
    CHECK(book_matches(NULL, "Italo Calvino", "calvino"), "titolo assente");
    struct { const char *t, *a; } B[] = { { "Il barone rampante", "Italo Calvino" }, { "Le città invisibili", "Italo Calvino" },
                                         { "Delitto e castigo", "Fëdor Dostoevskij" }, { "Calvino a Torino", "Anonimo" } };
    int hit[4] = { 0 };
    for (int i = 0; i < 4; i++)
        for (int q = 0; q < 3; q++) {
            static const char *Q[] = { "calvino", "CASTIGO", "zzz" };
            hit[q] += book_matches(B[i].t, B[i].a, Q[q]);
        }
    CHECK(hit[0] == 3 && hit[1] == 1 && hit[2] == 0, "risultati: %d %d %d (attesi 3 1 0)", hit[0], hit[1], hit[2]);
    printf(fails ? "test-pagine12: %d falliti\n" : "test-pagine12: ok\n", fails);
    return fails != 0;
}
