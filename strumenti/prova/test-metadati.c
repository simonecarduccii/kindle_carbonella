/* Test host di dati/metadati.tsv (titolo e autore corretti sul Kindle): precedenza sull'EPUB, ripristino,
 * scrittura atomica con copia datata, abbinamento dei finiti. Solo dati finti in una cartella temporanea. */
#include <assert.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "carbonella.h"

static void fresh(Library *lib, LibEntry *e)
{ /* what library_scan has after reading the EPUBs */
    memset(e, 0, 2 * sizeof *e);
    e[0].path = xstrdup("/libri/a.epub"); e[0].title = xstrdup("Titolo Epub"); e[0].author = xstrdup("Autore Epub");
    e[1].path = xstrdup("/libri/b.epub"); e[1].title = xstrdup("Libro B"); e[1].author = xstrdup("Bruno B");
    memset(lib, 0, sizeof *lib);
    lib->e = e; lib->n = 2;
}

static int lines(const char *path)
{
    char *d = read_file(path, NULL);
    int n = 0;
    for (char *p = d; p && *p; p++)
        n += *p == '\n';
    free(d);
    return n;
}

int main(void)
{
    char dir[] = "/tmp/test-metadatiXXXXXX", f[600], bak[700];
    assert(mkdtemp(dir));
    snprintf(f, sizeof f, "%s/metadati.tsv", dir);
    LibEntry e[2];
    Library lib;

    fresh(&lib, e); /* no file: nothing changes */
    metadata_apply(&lib, dir);
    assert(!strcmp(e[0].title, "Titolo Epub") && !e[0].edited);

    assert(metadata_set(dir, "/libri/a.epub", "Titolo Corretto", "Nome Giusto", 0) == 0); /* the file wins over the EPUB */
    fresh(&lib, e);
    metadata_apply(&lib, dir);
    assert(!strcmp(e[0].title, "Titolo Corretto") && !strcmp(e[0].author, "Nome Giusto") && e[0].edited);
    assert(!strcmp(e[1].title, "Libro B") && !e[1].edited);

    assert(metadata_set(dir, "/libri/a.epub", "Terzo\tTitolo", "", 0) == 0); /* last line wins; empty author = the EPUB's; tab cleaned */
    fresh(&lib, e);
    metadata_apply(&lib, dir);
    assert(!strcmp(e[0].title, "Terzo Titolo") && !strcmp(e[0].author, "Autore Epub") && e[0].edited);

    int before = lines(f); /* history: the corrected title matches, the EPUB's no longer does */
    HistEntry h = { 0 };
    h.title = "terzo titolo";
    lib.hist = &h; lib.nhist = 1;
    assert(library_mark_finished(&lib) == 0 && e[0].finished_hist && !e[1].finished_hist);
    lib.hist = NULL; lib.nhist = 0;

    assert(metadata_set(dir, "/libri/a.epub", "", "", 0) == 0); /* restore: the line stays, a new one is added */
    assert(lines(f) == before + 1);
    fresh(&lib, e);
    metadata_apply(&lib, dir);
    assert(!strcmp(e[0].title, "Titolo Epub") && !strcmp(e[0].author, "Autore Epub") && !e[0].edited);

    char *d = read_file(f, NULL); /* nothing lost: all the previous lines are still there */
    assert(strstr(d, "Titolo Corretto") && strstr(d, "Terzo Titolo"));
    free(d);

    int baks = 0, tmps = 0; /* one dated copy of the day, no .tmp left */
    DIR *dp = opendir(dir);
    for (struct dirent *de; (de = readdir(dp));) {
        baks += strstr(de->d_name, ".bak") != NULL;
        tmps += strstr(de->d_name, ".tmp") != NULL;
        if (strstr(de->d_name, ".bak"))
            snprintf(bak, sizeof bak, "%s/%s", dir, de->d_name);
    }
    closedir(dp);
    assert(baks == 1 && tmps == 0);
    assert(lines(bak) == 3); /* the copy is the file as it was at the first write that found it: 2 comments + 1 line */

    /* same list, no rescan: correction shows at once, restore brings the EPUB's back, failure changes nothing */
    fresh(&lib, e);
    metadata_apply(&lib, dir);
    assert(library_metadata_set(&lib, dir, "/libri/a.epub", "Subito", "Altro Autore", 0) == 0);
    assert(!strcmp(e[0].title, "Subito") && !strcmp(e[0].author, "Altro Autore") && e[0].edited);
    assert(!strcmp(e[0].epub_title, "Titolo Epub") && !strcmp(e[1].title, "Libro B"));
    assert(library_metadata_set(&lib, dir, "/libri/a.epub", "", "", 0) == 0);
    assert(!strcmp(e[0].title, "Titolo Epub") && !strcmp(e[0].author, "Autore Epub") && !e[0].edited);
    assert(library_metadata_set(&lib, dir, "/libri/a.epub", "Prima", "Autore Due", 0) == 0);
    assert(library_metadata_set(&lib, "/nonexistent/dir", "/libri/a.epub", "Mai", "Mai", 0) == -1);
    assert(!strcmp(e[0].title, "Prima") && !strcmp(e[0].author, "Autore Due") && e[0].edited);
    assert(metadata_set("/nonexistent/dir", "/libri/a.epub", "x", "y", 0) == -1);

    /* pagine dell'edizione cartacea: dati/pagine.tsv (path, pagine, fonte) e quarta colonna di metadati.tsv */
    char pf[600], mf[600];
    snprintf(pf, sizeof pf, "%s/pagine.tsv", dir);
    snprintf(mf, sizeof mf, "%s/metadati.tsv", dir);
    FILE *fp = fopen(pf, "w");
    fputs("# path\tpagine\tfonte\n/libri/a.epub\t312\topenlibrary\n/libri/b.epub\t\topenlibrary\n/libri/zzz.epub\t99\topenlibrary\n", fp);
    fclose(fp);
    remove(mf); /* only pagine.tsv */
    fresh(&lib, e);
    metadata_apply(&lib, dir);
    assert(e[0].book_pages == 312 && e[1].book_pages == 0 && !e[0].edited); /* empty or unknown: none, never invented */
    assert(library_metadata_set(&lib, dir, "/libri/a.epub", "", "", 400) == 0); /* metadati wins; only the pages: still edited */
    assert(e[0].book_pages == 400 && e[0].edited && !strcmp(e[0].title, "Titolo Epub"));
    assert(library_metadata_set(&lib, dir, "/libri/b.epub", "Libro B2", "Bruno", 250) == 0);
    assert(e[1].book_pages == 250 && !strcmp(e[1].title, "Libro B2"));
    d = read_file(mf, NULL);
    assert(strstr(d, "/libri/a.epub\t\t\t400\n"));
    free(d);
    assert(library_metadata_set(&lib, dir, "/libri/a.epub", "", "", 0) == 0); /* Ripristina: pages empty too, pagine.tsv again */
    assert(e[0].book_pages == 312 && !e[0].edited);
    assert(library_metadata_set(&lib, dir, "/libri/b.epub", "", "", 0) == 0);
    assert(e[1].book_pages == 0); /* no pagine.tsv value: none */
    fp = fopen(mf, "a"); /* an old three-column line is still read, with no pages */
    fputs("/libri/b.epub\tVecchia\tRiga\n", fp);
    fclose(fp);
    fresh(&lib, e);
    metadata_apply(&lib, dir);
    assert(!strcmp(e[1].title, "Vecchia") && e[1].book_pages == 0);
    fresh(&lib, e); /* no pagine.tsv at all */
    remove(pf);
    metadata_apply(&lib, dir);
    assert(e[0].book_pages == 0);

    snprintf(f, sizeof f, "rm -rf %s", dir);
    system(f);
    puts("test-metadati ok");
    return 0;
}
