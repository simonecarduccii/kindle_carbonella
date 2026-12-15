/* Test host dei testi della barra della Libreria (item 179, passo 3): titolo intero a capo, stato, e il confronto
 * 3 / 4 colonne con i font veri di Brace. Titoli finti, nessun dato personale. Si lancia dalla radice del progetto. */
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
static int w_bar(const char *t) { return font_text_width(FACE_SANS_MEDIUM, 18, t); }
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
    char L[3][160];
    /* titolo corto: una riga; lungo: più righe, mai "..."; vuoto: nessuna */
    CHECK(text_wrap(536, wd, "Dune", L, 3) == 1 && !strcmp(L[0], "Dune"), "corto");
    CHECK(text_wrap(536, wd, "", L, 3) == 0, "vuoto");
    const char *lungo = "Storia della filosofia occidentale e dei suoi rapporti con le circostanze politiche e sociali";
    int n = text_wrap(536, wd, lungo, L, 3);
    CHECK(n == 2 && wd(L[0]) <= 536 && wd(L[1]) <= 536 && !strstr(L[1], "..."), "lungo su %d righe", n);
    char join[400] = "";
    for (int i = 0; i < n; i++)
        snprintf(join + strlen(join), sizeof join - strlen(join), "%s%s", i ? " " : "", L[i]);
    CHECK(!strcmp(join, lungo), "titolo intero: '%s'", join);
    n = text_wrap(536, wd, "Supercalifragilistichespiralidosoeancoramoltopiulungadiquantopossaentrareinunariga e fine", L, 3);
    CHECK(n >= 2 && wd(L[0]) <= 536, "parola lunga spezzata");
    /* stati */
    CHECK(!strcmp(book_status(100, 0), "Finito") && !strcmp(book_status(40, 1), "Finito"), "finito");
    CHECK(!strcmp(book_status(40, 0), "In lettura") && !strcmp(book_status(1, 0), "In lettura"), "in lettura");
    CHECK(!strcmp(book_status(-1, 0), "Da leggere") && !strcmp(book_status(0, 0), "Da leggere"), "da leggere");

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
        for (int i = 0; i < nt; i++) {
            n = text_wrap(536, w_bar, LUNGHI[i], L, 3);
            CHECK(n >= 1 && n <= 3, "barra: '%s' su %d righe", LUNGHI[i], n);
            for (int k = 0; k < n; k++)
                CHECK(w_bar(L[k]) <= 536, "riga %d troppo larga", k);
            if (i == 4)
                CHECK(n == 3 || n == 2, "titolo molto lungo: %d righe", n);
        }
    } else
        printf("  (font non trovati: confronto colonne saltato)\n");
    if (fails)
        return 1;
    printf("test-barra: ok\n");
    return 0;
}
