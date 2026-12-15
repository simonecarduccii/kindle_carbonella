/* Test host delle copertine originali: file .g4/.m4 finti in una cartella temporanea, mappa dei grigi,
 * fallback con file mancante, troncato o troppo lungo. Nessun dato personale. */
#include "carbonella.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int fails;
#define CHECK(cond, ...)                                                                                     \
    do {                                                                                                     \
        if (!(cond)) {                                                                                       \
            printf("FALLITO: " __VA_ARGS__);                                                                 \
            printf("\n");                                                                                    \
            fails++;                                                                                         \
        }                                                                                                    \
    } while (0)

static char dir[256];

/* scrive <dir>/<id>.<ext>: il pixel (x, y) vale (x + 3 * y) % 16; bytes = quanti byte scrivere */
static void scrivi(const char *id, const char *ext, int w, size_t bytes)
{
    char p[512];
    snprintf(p, sizeof p, "%s/%s.%s", dir, id, ext);
    FILE *f = fopen(p, "wb");
    for (size_t i = 0; i < bytes; i++) {
        int y = (int)(i / (w / 2)), x = (int)(i % (w / 2)) * 2;
        fputc(((x + 3 * y) % 16) << 4 | ((x + 1 + 3 * y) % 16), f);
    }
    fclose(f);
}

static int wd(const char *t) { return (int)strlen(t) * 7; } /* larghezza finta: 7 px a carattere */

static void prova_griglia(void)
{
    int w, h;
    cover_fit(114, 155, 240, 320, &w, &h); /* 3:4: limitata dalla larghezza */
    CHECK(w == 114 && h == 152, "fit 3:4 = %dx%d", w, h);
    cover_fit(114, 155, 160, 232, &w, &h); /* più stretta: limitata dall'altezza */
    CHECK(h == 155 && w == 107, "fit stretta = %dx%d", w, h);
    cover_fit(114, 155, 400, 100, &w, &h); /* molto larga: mai oltre il riquadro */
    CHECK(w == 114 && h == 29, "fit larga = %dx%d", w, h);

    char a[160], b[160];
    CHECK(text_two_lines(126, wd, "Dune", a, b, sizeof a) == 1 && !strcmp(a, "Dune") && !b[0], "titolo corto");
    CHECK(text_two_lines(126, wd, "Il nome della rosa", a, b, sizeof a) == 1 && !strcmp(a, "Il nome della rosa"), "18 car. = 126 px");
    CHECK(text_two_lines(126, wd, "Cent'anni di solitudine amore", a, b, sizeof a) == 2 && !strcmp(a, "Cent'anni di") && !strcmp(b, "solitudine amore"), "due righe: '%s' | '%s'", a, b);
    CHECK(text_two_lines(126, wd, "Una storia lunghissima che non finisce mai di essere raccontata", a, b, sizeof a) == 2
              && strlen(b) <= 18 && !strcmp(b + strlen(b) - 3, "..."), "taglio con ...: '%s'", b);
    CHECK(text_two_lines(126, wd, "Supercalifragilistichespiralidoso e altro", a, b, sizeof a) == 2 && wd(a) <= 126, "parola lunga");
    CHECK(text_two_lines(126, wd, "   ", a, b, sizeof a) == 0, "vuoto");
}

int main(void)
{
    prova_griglia();
    snprintf(dir, sizeof dir, "/tmp/test-copertine-XXXXXX");
    if (!mkdtemp(dir)) {
        perror("mkdtemp");
        return 1;
    }
    char id[160];
    cover_id("/mnt/us/documents/Cartella/Libro Finto (1).epub", id, sizeof id);
    CHECK(strcmp(id, "Libro Finto (1)") == 0, "id sicuro: %s", id);
    cover_id("/mnt/us/documents/Caff\xc3\xa8.epub", id, sizeof id);
    CHECK(strcmp(id, "ha2e560eb2ff5b593") == 0, "id con hash: %s", id); /* stesso valore nel test del generatore */

    scrivi("Finto", "g4", 240, 38400);
    scrivi("Finto", "m4", 68, 3196);
    scrivi("Corto", "g4", 240, 38399);
    scrivi("Lungo", "m4", 68, 3197);
    Canvas c;
    canvas_init(&c, 240, 320);

    /* grande 1:1: nibble 15 = bianco = inchiostro 0, nibble 0 = nero = inchiostro 255 */
    canvas_clear(&c, 77);
    CHECK(cover_file_draw(&c, dir, "/x/Finto.epub", 0, 0, 240, 320) == 1, "g4 non letto");
    int bad = 0;
    for (int y = 0; y < 320; y++)
        for (int x = 0; x < 240; x++)
            bad += c.px[y * 240 + x] != (15 - (x + 3 * y) % 16) * 17;
    CHECK(bad == 0, "g4: %d pixel con il grigio sbagliato", bad);
    CHECK(c.px[0] == 255 && c.px[15] == 0, "estremi: nero %d, bianco %d", c.px[0], c.px[15]);

    /* miniatura 1:1 (larghezza <= 100) */
    canvas_clear(&c, 77);
    CHECK(cover_file_draw(&c, dir, "/x/Finto.epub", 10, 20, 68, 94) == 1, "m4 non letto");
    bad = 0;
    for (int y = 0; y < 94; y++)
        for (int x = 0; x < 68; x++)
            bad += c.px[(20 + y) * 240 + 10 + x] != (15 - (x + 3 * y) % 16) * 17;
    CHECK(bad == 0, "m4: %d pixel con il grigio sbagliato", bad);
    CHECK(c.px[19 * 240 + 10] == 77 && c.px[20 * 240 + 78] == 77, "ha disegnato fuori dal riquadro");

    /* scalata: riempie il riquadro, grigi sempre nella scala */
    canvas_clear(&c, 77);
    CHECK(cover_file_draw(&c, dir, "/x/Finto.epub", 0, 0, 120, 160) == 1, "g4 scalato non letto");
    bad = 0;
    for (int i = 0; i < 120 * 160; i++)
        bad += c.px[(i / 120) * 240 + i % 120] % 17 != 0;
    CHECK(bad == 0, "scalata: %d pixel fuori scala", bad);

    /* fallback: il canvas resta com'era */
    const char *no[][2] = { { "/x/Manca.epub", "mancante" }, { "/x/Corto.epub", "troncato" } };
    for (int i = 0; i < 2; i++) {
        canvas_clear(&c, 77);
        CHECK(cover_file_draw(&c, dir, no[i][0], 0, 0, 240, 320) == 0, "file %s accettato", no[i][1]);
        CHECK(c.px[0] == 77 && c.px[240 * 320 - 1] == 77, "file %s ha toccato il canvas", no[i][1]);
    }
    CHECK(cover_file_draw(&c, dir, "/x/Lungo.epub", 0, 0, 68, 94) == 0, "file troppo lungo accettato");
    CHECK(cover_file_draw(&c, "/non/esiste", "/x/Finto.epub", 0, 0, 240, 320) == 0, "cartella mancante");

    char cmd[300];
    snprintf(cmd, sizeof cmd, "rm -rf '%s'", dir);
    if (system(cmd)) {}
    if (fails)
        return 1;
    printf("test-copertine: ok\n");
    return 0;
}
