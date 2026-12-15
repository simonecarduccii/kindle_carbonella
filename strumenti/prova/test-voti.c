/* Test host dei pezzi puri del voto (testo, passo di mezza stella, voti.tsv):
 * make test (target build/test-voti nel Makefile). */
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include "carbonella.h"

int main(void)
{
    char b[48];
    rating_text(0, b, sizeof b); assert(!strcmp(b, "Nessun voto"));
    rating_text(2, b, sizeof b); assert(!strcmp(b, "1 stella"));
    rating_text(7, b, sizeof b); assert(!strcmp(b, "3,5 stelle"));
    rating_text(10, b, sizeof b); assert(!strcmp(b, "5 stelle"));
    rating_text(1, b, sizeof b); assert(!strcmp(b, "0,5 stelle"));
    assert(rating_step(0, -1) == 0 && rating_step(10, 1) == 10);
    assert(rating_step(6, 1) == 7 && rating_step(7, -1) == 6);
    /* rating_set: one line per book, rewritten; "no vote" leaves the field empty, a 0 is never written */
    char dir[] = "/tmp/voti-test-XXXXXX";
    assert(mkdtemp(dir));
    LibEntry e;
    memset(&e, 0, sizeof e);
    e.title = "Il nome della rosa";
    e.author = "Umberto Eco";
    assert(rating_set(dir, &e, 7) == 0 && e.rating2 == 7);
    assert(rating_set(dir, &e, 9) == 0 && e.rating2 == 9);
    char path[300];
    snprintf(path, sizeof path, "%s/voti.tsv", dir);
    FILE *f = fopen(path, "r");
    char line[300]; int rows = 0, ok = 0;
    while (fgets(line, sizeof line, f))
        if (line[0] != '#') { rows++; ok = !strcmp(line, "Il nome della rosa\tUmberto Eco\t9\n"); }
    fclose(f);
    assert(rows == 1 && ok);
    assert(rating_set(dir, &e, 11) == -1);
    /* a second book, the extremes 0 and 10, the first book kept: one line each, title<TAB>author<TAB>0..10 */
    LibEntry e2;
    memset(&e2, 0, sizeof e2);
    e2.title = "Le città invisibili";
    e2.author = "Italo Calvino";
    assert(rating_set(dir, &e2, 10) == 0 && e2.rating2 == 10);
    assert(rating_set(dir, &e2, 0) == 0 && e2.rating2 == 0);
    f = fopen(path, "r");
    rows = 0;
    int first = 0, second = 0;
    while (fgets(line, sizeof line, f)) {
        if (line[0] == '#')
            continue;
        rows++;
        first |= !strcmp(line, "Il nome della rosa\tUmberto Eco\t9\n");
        second |= !strcmp(line, "Le città invisibili\tItalo Calvino\t\n");
        assert(!strstr(line, "\t0"));
    }
    fclose(f);
    assert(rows == 2 && first && second);
    /* the folder missing: -1 (the app then says "Voto non salvato"), no file left behind */
    char missing[400];
    snprintf(missing, sizeof missing, "%s/manca", dir);
    assert(rating_set(missing, &e, 5) == -1 && e.rating2 == 9);
    /* chiave stabile (percorso): voto e scrivania sopravvivono a una correzione in metadati.tsv */
    {
        char d2[] = "/tmp/voti-chiave-XXXXXX", fp[300], cmd[400];
        assert(mkdtemp(d2));
        LibEntry b[2];
        Library lib;
        memset(&lib, 0, sizeof lib);
        lib.e = b; lib.n = 2;
        #define FRESH() do { memset(b, 0, sizeof b); \
            b[0].path = "/libri/a.epub"; b[0].title = xstrdup("Titolo Epub"); b[0].author = xstrdup("Autore Epub"); \
            b[1].path = "/libri/b.epub"; b[1].title = xstrdup("Libro B"); b[1].author = xstrdup("Bruno B"); } while (0)
        snprintf(fp, sizeof fp, "%s/voti.tsv", d2);
        FILE *g = fopen(fp, "w"); /* old line, saved before any correction: no path */
        fputs("Titolo Epub\tAutore Epub\t7\n", g);
        fclose(g);
        snprintf(cmd, sizeof cmd, "%s/metadati.tsv", d2);
        g = fopen(cmd, "w");
        fputs("/libri/a.epub\tTitolo Nuovo\tNome Giusto\n", g);
        fclose(g);
        snprintf(cmd, sizeof cmd, "%s/scrivania.tsv", d2);
        g = fopen(cmd, "w"); /* old desk line too */
        fputs("Titolo Epub\tAutore Epub\n", g);
        fclose(g);
        FRESH(); /* the correction: the vote and the desk are found by the EPUB's own title */
        metadata_apply(&lib, d2);
        assert(!strcmp(b[0].title, "Titolo Nuovo"));
        ratings_apply(&lib, d2);
        desk_load(&lib, d2);
        assert(b[0].rating2 == 7 && b[0].desk == 1 && !b[1].rating2 && !b[1].desk);
        assert(rating_set(d2, &b[0], 9) == 0); /* saves with the path; the old line stays */
        char *d = read_file(fp, NULL);
        assert(strstr(d, "Titolo Epub\tAutore Epub\t7\n") && strstr(d, "Titolo Nuovo\tNome Giusto\t9\t/libri/a.epub\n"));
        free(d);
        FRESH();
        metadata_apply(&lib, d2);
        ratings_apply(&lib, d2); /* the path line wins over the old one, whatever the order */
        assert(b[0].rating2 == 9);
        assert(desk_set(&lib, d2, &b[1], 1) == 0 && desk_set(&lib, d2, &b[0], 1) == 0); /* desk saved with the path */
        FRESH();
        snprintf(cmd, sizeof cmd, "%s/metadati.tsv", d2);
        g = fopen(cmd, "w"); /* title corrected again: the path still finds both */
        fputs("/libri/a.epub\tAltro Ancora\tX\n", g);
        fclose(g);
        metadata_apply(&lib, d2);
        ratings_apply(&lib, d2);
        desk_load(&lib, d2);
        assert(b[0].rating2 == 9 && b[0].desk && b[1].desk);
        FRESH(); /* no metadati: the old line and the path line agree on the EPUB's title, 9 wins */
        unlink(cmd);
        metadata_apply(&lib, d2);
        ratings_apply(&lib, d2);
        assert(b[0].rating2 == 9);
        snprintf(cmd, sizeof cmd, "rm -rf %s", d2);
        system(cmd);
    }
    /* voto 0 / campo vuoto = nessuna stella e batte lo storico; 1..10 = mezzi punti, in Libreria e in Libri letti */
    {
        char d3[] = "/tmp/voti-zero-XXXXXX", fp[300];
        assert(mkdtemp(d3));
        snprintf(fp, sizeof fp, "%s/voti.tsv", d3);
        LibEntry b[4];
        HistEntry hs[4];
        Library lib;
        for (int pass = 0; pass < 4; pass++) {
            memset(b, 0, sizeof b); memset(hs, 0, sizeof hs); memset(&lib, 0, sizeof lib);
            const char *v[4] = { "0", "", "1", "10" }; /* the book 3 has no row: the history's 4 stars (8) stay */
            FILE *g = fopen(fp, "w");
            for (int i = 0; i < 3; i++)
                fprintf(g, "T%d\tA%d\t%s\t/libri/%d.epub\n", i, i, v[i], i);
            fprintf(g, "T3\tA3\t%s%s\n", v[3], pass & 1 ? "\t/libri/3.epub" : "");
            fclose(g);
            for (int i = 0; i < 4; i++) {
                char pp[32];
                snprintf(pp, sizeof pp, "/libri/%d.epub", i);
                b[i].path = xstrdup(pp);
                asprintf((char **)&b[i].title, "T%d", i); asprintf((char **)&b[i].author, "A%d", i);
                hs[i].rating = 4; hs[i].book = &b[i];
                hs[i].title = (char *)b[i].title; hs[i].author = (char *)b[i].author;
            }
            lib.e = b; lib.n = 4; lib.hist = hs; lib.nhist = 4;
            ratings_apply(&lib, d3);
            int want[4] = { 0, 0, 1, 10 };
            for (int i = 0; i < 4; i++)
                assert(b[i].rating2 == want[i] && hs[i].rating2 == want[i]);
        }
        /* senza riga: lo storico (stelle x2) */
        unlink(fp);
        ratings_apply(&lib, d3);
        assert(b[0].rating2 == 8 && hs[0].rating2 == 8);
        /* "nessun voto" dato sul Kindle: nessuno 0 nel file, e dopo la rilettura batte lo storico */
        assert(rating_set(d3, &b[0], 6) == 0 && rating_set(d3, &b[0], 0) == 0 && b[0].rating2 == 0);
        char *t = read_file(fp, NULL);
        assert(t && strstr(t, "T0\tA0\t\t/libri/0.epub\n") && !strstr(t, "\t0\t") && !strstr(t, "\t0\n"));
        free(t);
        ratings_apply(&lib, d3);
        assert(b[0].rating2 == 0 && hs[0].rating2 == 0 && b[1].rating2 == 8);
        unlink(fp);
        rmdir(d3);
    }
    unlink(path);
    rmdir(dir);
    puts("test-voti: ok");
    return 0;
}
