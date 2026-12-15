/* Test host della Libreria con i font veri: la riga delle pagine sotto la copertina sta nella cella (la barra in basso è stata tolta).
 * Titoli finti, nessun dato personale. Si lancia dalla radice del progetto. */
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

static int wd(const char *t) { return (int)strlen(t) * 7; } /* 7 px a carattere: 536 px = 76 caratteri */

static const char *LUNGHI[] = {
    "Il nome della rosa", "Cent'anni di solitudine", "Se una notte d'inverno un viaggiatore",
    "Le avventure di Tom Sawyer e altre storie di fiume e di vita",
    "Storia della filosofia occidentale e dei suoi rapporti con le circostanze politiche e sociali dall'antichità ad oggi",
    "Dune", "L'insostenibile leggerezza dell'essere", "Il diritto di contare: la storia mai raccontata delle donne afroamericane",
    "Manuale di sopravvivenza per principianti e altri scritti", "Una breve storia di quasi tutto",
};

int main(void)
{
    /* confronto colonne con i font veri: quanti titoli restano su 2 righe (il resto è tagliato con "...") */
    font_load("pacchetto/carbonella/fonts");
    if (font_text_width(FACE_SANS, 14, "Dune") > 0) { /* font caricati */
        int nt = (int)(sizeof LUNGHI / sizeof *LUNGHI);
        { /* sotto la copertina solo autore e pagine, una riga ciascuna: nessuna "N pagine" più larga della cella */
            char l1[64], l2[64], l3[16];
            grid_caption("Italo Calvino", 99999, 100, l1, l2, l3, sizeof l1);
            CHECK(font_text_width(FACE_SANS, 12, l2) <= GRID_W, "'%s' è più larga della cella (%d)", l2, font_text_width(FACE_SANS, 12, l2));
            int larghi = 0;
            for (int i = 0; i < nt; i++)
                larghi += font_text_width(FACE_SANS, 12, LUNGHI[i]) > GRID_W;
            printf("  %d colonne, cella %d x %d: titoli di prova più larghi della riga (qui sarebbero autori): %d di %d\n", GRID_COLS, GRID_W, GRID_H, larghi, nt);
        }
    } else
        printf("  (font non trovati: confronto colonne saltato)\n");
    if (fails)
        return 1;
    printf("test-barra: ok\n");
    return 0;
}
