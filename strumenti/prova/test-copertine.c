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

/* scrive <dir>/<id>.<ext>: intestazione (larghezza, altezza: 4 byte ciascuna, little-endian) e poi il pixel (x, y)
 * = (x + 3 * y) % 16, due pixel per byte (riga di (w+1)/2 byte); extra = byte in più (o in meno se negativo) */
static void scrivi(const char *id, const char *ext, int w, int h, int extra)
{
    char p[512];
    snprintf(p, sizeof p, "%s/%s.%s", dir, id, ext);
    FILE *f = fopen(p, "wb");
    for (int i = 0; i < 4; i++)
        fputc((w >> (8 * i)) & 255, f);
    for (int i = 0; i < 4; i++)
        fputc((h >> (8 * i)) & 255, f);
    long n = (long)((w + 1) / 2) * h + extra;
    for (long i = 0; i < n; i++) {
        int y = (int)(i / ((w + 1) / 2)), x = (int)(i % ((w + 1) / 2)) * 2;
        fputc(((x + 3 * y) % 16) << 4 | ((x + 1 + 3 * y) % 16), f);
    }
    fclose(f);
}

/* copertina di larghezza w e altezza 216 (la cella della Libreria è 160 x 216) in un riquadro 160 x 216 a (8, 30):
 * ritorna il rettangolo disegnato; controlla che fuori dal rettangolo il canvas non sia stato toccato */
static Rect in_cella(Canvas *c, const char *id, const char *nome)
{
    Rect r = { 0 };
    canvas_clear(c, 77);
    CHECK(cover_file_draw(c, dir, id, 8, 30, 160, 216, &r) == 1, "%s non letta", nome);
    int fuori = 0;
    for (int y = 0; y < 320; y++)
        for (int x = 0; x < 240; x++)
            if (!(x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h))
                fuori += c->px[y * 240 + x] != 77;
    CHECK(fuori == 0, "%s: %d pixel fuori dal rettangolo", nome, fuori);
    return r;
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

    scrivi("Finto", "g4", 240, 320, 0);
    scrivi("Finto", "m4", 68, 94, 0);
    scrivi("Corto", "g4", 240, 320, -1);
    scrivi("Lungo", "m4", 68, 94, 1);
    scrivi("Alta", "m4", 100, 216, 0);   /* 0,46: più stretta della cella */
    scrivi("Larga", "m4", 200, 216, 0);  /* più larga della cella: scalata per intero, mai ritagliata */
    scrivi("Dispari", "m4", 65, 216, 0); /* larghezza dispari: l'ultimo nibble di ogni riga è riempimento */
    scrivi("Zero", "m4", 0, 216, 0);
    Canvas c;
    canvas_init(&c, 240, 320);

    /* grande 1:1: nibble 15 = bianco = inchiostro 0, nibble 0 = nero = inchiostro 255 */
    canvas_clear(&c, 77);
    CHECK(cover_file_draw(&c, dir, "/x/Finto.epub", 0, 0, 240, 320, NULL) == 1, "g4 non letto");
    int bad = 0;
    for (int y = 0; y < 320; y++)
        for (int x = 0; x < 240; x++)
            bad += c.px[y * 240 + x] != (15 - (x + 3 * y) % 16) * 17;
    CHECK(bad == 0, "g4: %d pixel con il grigio sbagliato", bad);
    CHECK(c.px[0] == 255 && c.px[15] == 0, "estremi: nero %d, bianco %d", c.px[0], c.px[15]);

    /* miniatura 1:1 (larghezza <= 100) */
    canvas_clear(&c, 77);
    CHECK(cover_file_draw(&c, dir, "/x/Finto.epub", 10, 20, 68, 94, NULL) == 1, "m4 non letto");
    bad = 0;
    for (int y = 0; y < 94; y++)
        for (int x = 0; x < 68; x++)
            bad += c.px[(20 + y) * 240 + 10 + x] != (15 - (x + 3 * y) % 16) * 17;
    CHECK(bad == 0, "m4: %d pixel con il grigio sbagliato", bad);
    CHECK(c.px[19 * 240 + 10] == 77 && c.px[20 * 240 + 78] == 77, "ha disegnato fuori dal riquadro");

    /* scalata (3:4 in un riquadro 180 x 240): riempie tutto il riquadro */
    Rect sr = { 0 };
    CHECK(cover_file_draw(&c, dir, "/x/Finto.epub", 0, 0, 180, 240, &sr) == 1, "g4 scalato non letto");
    CHECK(sr.x == 0 && sr.y == 0 && sr.w == 180 && sr.h == 240, "scalata: rettangolo %d,%d %dx%d", sr.x, sr.y, sr.w, sr.h);

    /* Libreria: stessa altezza per tutte, larghezza dalla proporzione, centrata nella cella, mai ritagliata */
    Rect r = in_cella(&c, "/x/Alta.epub", "alta");
    CHECK(r.h == 216 && r.w == 100, "alta: %dx%d invece di 100x216", r.w, r.h);
    CHECK(r.x == 8 + (160 - 100) / 2 && r.y == 30, "alta non centrata: x=%d y=%d", r.x, r.y);
    bad = 0; /* 1:1: ogni colonna e ogni riga della sorgente c'è */
    for (int y = 0; y < 216; y++)
        for (int x = 0; x < 100; x++)
            bad += c.px[(r.y + y) * 240 + r.x + x] != (15 - (x + 3 * y) % 16) * 17;
    CHECK(bad == 0, "alta: %d pixel diversi dalla sorgente (ritaglio?)", bad);
    r = in_cella(&c, "/x/Dispari.epub", "dispari");
    CHECK(r.h == 216 && r.w == 65 && r.x == 8 + (160 - 65) / 2, "dispari: %dx%d x=%d", r.w, r.h, r.x);
    bad = 0;
    for (int y = 0; y < 216; y++)
        for (int x = 0; x < 65; x++)
            bad += c.px[(r.y + y) * 240 + r.x + x] != (15 - (x + 3 * y) % 16) * 17;
    CHECK(bad == 0, "dispari: %d pixel diversi dalla sorgente", bad);
    r = in_cella(&c, "/x/Larga.epub", "larga");
    CHECK(r.w == 160 && r.h == 173 && r.x == 8 && r.y == 30 + (216 - 173) / 2, "larga: %dx%d a %d,%d", r.w, r.h, r.x, r.y);
    CHECK(cover_file_draw(&c, dir, "/x/Zero.epub", 8, 30, 160, 216, NULL) == 0, "larghezza 0 accettata");

    /* fallback: il canvas resta com'era */
    const char *no[][2] = { { "/x/Manca.epub", "mancante" }, { "/x/Corto.epub", "troncato" } };
    for (int i = 0; i < 2; i++) {
        canvas_clear(&c, 77);
        CHECK(cover_file_draw(&c, dir, no[i][0], 0, 0, 240, 320, NULL) == 0, "file %s accettato", no[i][1]);
        CHECK(c.px[0] == 77 && c.px[240 * 320 - 1] == 77, "file %s ha toccato il canvas", no[i][1]);
    }
    CHECK(cover_file_draw(&c, dir, "/x/Lungo.epub", 0, 0, 68, 94, NULL) == 0, "file troppo lungo accettato");
    CHECK(cover_file_draw(&c, "/non/esiste", "/x/Finto.epub", 0, 0, 240, 320, NULL) == 0, "cartella mancante");

    char cmd[300];
    snprintf(cmd, sizeof cmd, "rm -rf '%s'", dir);
    if (system(cmd)) {}
    if (fails)
        return 1;
    printf("test-copertine: ok\n");
    return 0;
}
