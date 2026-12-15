/* Test host delle copertine disegnate da Brace (cover_draw, sei modelli): i toni scuri e i testi neri arrivano al
 * nero puro (255 = 0 sullo schermo) e nessun grigio si sposta da un libro all'altro. Titoli finti. Si lancia dalla
 * radice del progetto (cerca i font in pacchetto/carbonella/fonts). */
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

int rx_wifi_state(void) { return 0; } /* ui.c lo chiede per l'intestazione, qui non serve */

static const char *EDITORE[6] = { "Sellerio", "Adelphi", "Einaudi", "Feltrinelli", "Bompiani", "Mondadori" };

int main(void)
{
    font_load("pacchetto/carbonella/fonts");
    if (font_text_width(FACE_SANS, 14, "Dune") <= 0) {
        printf("test-copertine-disegnate: font non trovati, saltato\n");
        return 0;
    }
    /* la copertina riempie tutta la cella della Libreria (122 x 163 = 3:4): nessun margine, né ai lati né sopra */
    Rect cella = cover_cell_rect(100, 300);
    CHECK(GRID_W == 122 && GRID_H == 163, "cella %d x %d", GRID_W, GRID_H);
    CHECK(cella.x == 100 && cella.y == 300 && cella.w == GRID_W && cella.h == GRID_H, "cella: copertina %d,%d %dx%d", cella.x,
          cella.y, cella.w, cella.h);
    {
        Canvas k;
        canvas_init(&k, GRID_W, GRID_H);
        canvas_clear(&k, 77); /* 77 non è un grigio della scala: se resta, la copertina non lo ha coperto */
        cover_draw(&k, 0, 0, GRID_W, GRID_H, "Titolo", "Autore", "Einaudi", 0);
        int vuoti = 0;
        for (int y = 0; y < GRID_H; y++)
            for (int x = 0; x < GRID_W; x++)
                vuoti += k.px[y * GRID_W + x] == 77;
        CHECK(vuoti == 0, "%d pixel della cella non coperti", vuoti);
    }
    /* titolo più grande (+10..15%) sulle sei copertine, ancora tutto dentro e a capo come prima */
    static const float VECCHIO[6] = { 56, 60, 46, 48, 52, 48 }; /* corpo del titolo prima, nel modello 600 x 800 */
    static const char *TITOLI[] = { "Dune", "Il nome della rosa", "Cent'anni di solitudine", "La nuova Atlantide",
                                    "Benevolenza cosmica", "Tutti i racconti", "Pensieri" };
    for (int m = 0; m < 6; m++) {
        float px = cover_title_px(m);
        CHECK(px >= VECCHIO[m] * 1.10f && px <= VECCHIO[m] * 1.15f, "%s: titolo %.0f px invece di +10..15%% su %.0f", EDITORE[m], px, VECCHIO[m]);
        for (unsigned t = 0; t < sizeof TITOLI / sizeof *TITOLI; t++) {
            int cut_old, cut_new;
            int l_old = cover_title_lines(m, VECCHIO[m], TITOLI[t], &cut_old), l_new = cover_title_lines(m, 0, TITOLI[t], &cut_new);
            CHECK(!cut_new || cut_old, "%s: '%s' ora è tagliato con '…'", EDITORE[m], TITOLI[t]);
            CHECK(l_new >= l_old && l_new <= l_old + 1, "%s: '%s' va a capo su %d righe invece di %d", EDITORE[m], TITOLI[t], l_new, l_old);
        }
    }
    Canvas c;
    canvas_init(&c, 162, 216);
    for (int m = 0; m < 6; m++) {
        int primo[3] = { 0 };
        int neri = 0;
        for (int t = 0; t < 40; t++) {
            char titolo[64], autore[64];
            snprintf(titolo, sizeof titolo, "Libro finto numero %d", t * 7 + m);
            snprintf(autore, sizeof autore, "Autore %d", t);
            canvas_clear(&c, G_CARTA);
            cover_draw(&c, 0, 0, 162, 216, titolo, autore, EDITORE[m], 0);
            /* tre pixel di sfondo/fasce, fuori dai testi: gli stessi per ogni libro (nessun cover_shift) */
            int p[3] = { c.px[8 * 162 + 3], c.px[2 * 162 + 81], c.px[213 * 162 + 81] };
            if (t == 0)
                memcpy(primo, p, sizeof p);
            CHECK(!memcmp(primo, p, sizeof p), "%s: i grigi si spostano da un libro all'altro (%d/%d/%d contro %d/%d/%d)",
                  EDITORE[m], p[0], p[1], p[2], primo[0], primo[1], primo[2]);
            for (int i = 0; i < 162 * 216; i++)
                neri += c.px[i] == G_NERO_PURO;
        }
        /* ogni modello ha toni scuri o testi neri: devono essere nero puro, non il #1A1A1A del tema */
        CHECK(neri > 0, "%s: nessun pixel di nero puro", EDITORE[m]);
    }
    /* i toni scuri dei fondi: Sellerio tutto nero; Adelphi e Feltrinelli le fasce scure in alto */
    canvas_clear(&c, G_CARTA);
    cover_draw(&c, 0, 0, 162, 216, "Titolo", "Autore", "Sellerio", 0);
    CHECK(c.px[8 * 162 + 3] == 255, "Sellerio: il fondo è %d", c.px[8 * 162 + 3]);
    canvas_clear(&c, G_CARTA);
    cover_draw(&c, 0, 0, 162, 216, "Titolo", "Autore", "Adelphi", 0);
    CHECK(c.px[10 * 162 + 81] == 255, "Adelphi: la fascia è %d", c.px[10 * 162 + 81]);
    canvas_clear(&c, G_CARTA);
    cover_draw(&c, 0, 0, 162, 216, "Titolo", "Autore", "Feltrinelli", 0);
    CHECK(c.px[2 * 162 + 3] == 255, "Feltrinelli: la fascia è %d", c.px[2 * 162 + 3]);
    /* il resto dell'interfaccia non cambia: il nero del tema resta #1A1A1A */
    CHECK(tema_rgb(G_NERO) == 0x1A && tema_rgb(G_NERO_PURO) == 0, "tema");
    if (fails)
        return 1;
    printf("test-copertine-disegnate: ok\n");
    return 0;
}
