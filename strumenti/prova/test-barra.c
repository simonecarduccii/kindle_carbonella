/* Test host della Libreria: titolo su 2 righe sotto la copertina e confronto 3 / 4 colonne con i font veri di Brace
 * (la barra in basso è stata tolta). Titoli finti, nessun dato personale. Si lancia dalla radice del progetto. */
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
static int w_grid(const char *t) { return font_text_width(FACE_SANS, 14, t); }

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
        for (int cols = 3; cols <= 4; cols++) {
            int w = (536 - (cols - 1) * 16) / cols, tagliati = 0;
            char a[160], b[160];
            for (int i = 0; i < nt; i++) {
                text_two_lines(w + 4, w_grid, LUNGHI[i], a, b, sizeof a);
                tagliati += strlen(b) >= 3 && !strcmp(b + strlen(b) - 3, "...");
            }
            printf("  %d colonne: copertina %d x %d, titoli tagliati sotto la copertina: %d di %d\n", cols, w, (w * 4 + 2) / 3, tagliati, nt);
        }
    } else
        printf("  (font non trovati: confronto colonne saltato)\n");
    if (fails)
        return 1;
    printf("test-barra: ok\n");
    return 0;
}
