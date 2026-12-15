/* Test host del colore degli autori: nero massimo dello schermo (0x00, come i titoli), niente grigio che schiarisca il tratto.
 * Disegna un autore finto con i font veri, come nelle schermate (sotto la copertina 12, ricerca 16, menu 18, pop up 20),
 * e legge il pixel più scuro dopo il tema. Si lancia dalla radice del progetto. */
#include "carbonella.h"

#include <stdio.h>
#include <stdlib.h>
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

static int darkest(Face f, int size, uint8_t ink)
{
    Canvas c;
    canvas_init(&c, 300, 60);
    canvas_clear(&c, G_CARTA);
    font_draw_text(&c, f, size, 4, 40, "Alessandro D'Avenia", ink, 0);
    int m = 255;
    for (int i = 0; i < c.w * c.h; i++) {
        int g = tema_rgb(c.px[i]);
        if (g < m)
            m = g;
    }
    free(c.px);
    return m;
}

int main(void)
{
    CHECK(INK_AUTHOR == G_NERO_PURO && tema_rgb(INK_AUTHOR) == 0x00, "INK_AUTHOR mostra %02X invece di 00", tema_rgb(INK_AUTHOR));
    font_load("pacchetto/carbonella/fonts");
    if (font_text_width(FACE_SANS, 12, "Dune") <= 0) {
        printf("test-autori: font non trovati\n");
        return 1;
    }
    static const struct { Face f; int size; const char *dove; } S[] = {
        { FACE_SANS, 12, "sotto la copertina (Scrivania, Libreria, Consigli, Libri letti)" },
        { FACE_SANS, 16, "risultati della ricerca" },
        { FACE_SANS_MEDIUM, 18, "menu del libro" },
        { FACE_SANS_MEDIUM, 20, "pop up Segna come finito" },
    };
    for (unsigned i = 0; i < sizeof S / sizeof *S; i++) {
        int d = darkest(S[i].f, S[i].size, INK_AUTHOR);
        printf("  %s: pixel più scuro %02X\n", S[i].dove, d);
        CHECK(d == 0x00, "%s: il pixel più scuro è %02X, non 00", S[i].dove, d);
    }
    if (fails)
        return 1;
    printf("test-autori: ok\n");
    return 0;
}
