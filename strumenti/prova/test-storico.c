/* Test host dell'abbinamento titoli dello storico e della spunta "finito" (titoli finti):
 * make test (target build/test-storico nel Makefile). */
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include "carbonella.h"

static int same(const char *a, const char *b)
{
    char x[256], y[256];
    title_key(a, x, sizeof x);
    title_key(b, y, sizeof y);
    return x[0] && !strcmp(x, y);
}

int main(void)
{
    assert(same("Il Nome della Rosa", "il nome, della rosa!"));
    assert(same("Città invisibili", "CITTA INVISIBILI"));
    assert(same("Il Gattopardo: romanzo", "Il Gattopardo"));
    assert(same("Il Gattopardo - edizione nuova", "Il Gattopardo"));
    assert(same("Il Gattopardo (Oscar)", "Il Gattopardo"));
    assert(!same("Il Gattopardo", "Il Gattopardo 2")); /* nothing approximate */
    assert(!same("Il Gattopardo", "Gattopardo"));
    assert(!same("Rosa-Rossa", "Rosa Rossa e altro")); /* '-' without spaces is not a subtitle */
    assert(same("Rosa-Rossa", "rosa rossa"));
    assert(same("(Senza titolo)", "Senza titolo")); /* the whole title in brackets is kept */

    LibEntry e[4];
    HistEntry h[3];
    memset(e, 0, sizeof e);
    memset(h, 0, sizeof h);
    e[0].title = "Libro Uno: sottotitolo";
    e[1].title = "Libro Due";
    e[2].title = "Libro Tre";
    e[3].title = "Libro Uno Bis";
    h[0].title = "libro uno";
    h[1].title = "Libro Due (Einaudi)";
    h[2].title = "Libro Perso";
    Library lib;
    memset(&lib, 0, sizeof lib);
    lib.e = e; lib.n = 4; lib.hist = h; lib.nhist = 3;
    assert(library_mark_finished(&lib) == 1); /* "Libro Perso" has no book */
    assert(e[0].finished_hist && e[1].finished_hist && !e[2].finished_hist && !e[3].finished_hist);
    /* punto 2: la spunta viene dallo storico, anche per i libri senza EPUB (i "fantasmi" nascono dallo storico) */
    LibEntry g;
    memset(&g, 0, sizeof g);
    library_ghost(&g, &h[2]);
    assert(g.finished_hist && g.percent == 100 && !strcmp(g.title, "Libro Perso"));

    /* punto 4: il pop up solo da 85% in su e solo se non è già Finito */
    assert(!finish_prompt_due(0, 0) && !finish_prompt_due(84, 0));
    assert(finish_prompt_due(85, 0) && finish_prompt_due(99, 0) && finish_prompt_due(100, 0));
    assert(!finish_prompt_due(85, 1) && !finish_prompt_due(100, 1)); /* già Finito: mai */

    /* punti 3 e 4: storico.tsv, scrittura atomica che non cancella righe, data mai sovrascritta */
    char dir[] = "/tmp/storico-test-XXXXXX";
    assert(mkdtemp(dir));
    char path[300];
    snprintf(path, sizeof path, "%s/storico.tsv", dir);
    const char *orig = "# commento\nVecchio Libro\tAutore A\tEd\t2020-05-03\t200\t4\nSenza Data\tAutore B\t\t\t100\t3\n";
    assert(write_file_atomic(path, orig, strlen(orig)) == 0);
    long long oggi = (long long)time(NULL);
    /* No: nessuna chiamata, nessun cambio (il file resta com'è) */
    char *d = read_file(path, NULL);
    assert(!strcmp(d, orig));
    free(d);
    /* un libro nuovo: riga aggiunta con la data di oggi, le righe di prima intatte */
    assert(storico_mark_finished(dir, "Libro Nuovo", "Autore C", "Ed C", 321, oggi) == 1);
    d = read_file(path, NULL);
    assert(!strncmp(d, orig, strlen(orig)));
    struct tm tm;
    time_t tt = (time_t)oggi;
    localtime_r(&tt, &tm);
    char riga[200];
    snprintf(riga, sizeof riga, "Libro Nuovo\tAutore C\tEd C\t%04d-%02d-%02d\t321\t0\n", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
    assert(!strcmp(d + strlen(orig), riga));
    free(d);
    /* data già presente: una sola riga finita per libro, con la data di fine più recente */
    d = read_file(path, NULL);
    char *before = strdup(d);
    free(d);
    assert(storico_mark_finished(dir, "Libro Nuovo", "Autore C", "Ed C", 321, oggi) == 0); /* stessa data: file intatto */
    assert(storico_mark_finished(dir, "Libro Nuovo", "Autore C", "Ed C", 321, oggi - 86400 * 3) == 0); /* più vecchia: non arretra */
    d = read_file(path, NULL);
    assert(!strcmp(d, before));
    free(d);
    assert(storico_mark_finished(dir, "vecchio libro", "Autore A", "Ed", 200, oggi) == 1); /* 2020-05-03 -> oggi */
    d = read_file(path, NULL);
    char att0[600];
    snprintf(att0, sizeof att0, "# commento\nVecchio Libro\tAutore A\tEd\t%04d-%02d-%02d\t200\t4\nSenza Data\tAutore B\t\t\t100\t3\n%s",
             tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, riga);
    assert(!strcmp(d, att0)); /* una sola riga, le altre intatte */
    free(d);
    assert(write_file_atomic(path, before, strlen(before)) == 0);
    /* riga senza data: la prima volta registra oggi, il resto del file è identico */
    assert(storico_mark_finished(dir, "Senza Data", "Autore B", "", 100, oggi) == 1);
    d = read_file(path, NULL);
    char atteso[600];
    snprintf(atteso, sizeof atteso, "# commento\nVecchio Libro\tAutore A\tEd\t2020-05-03\t200\t4\nSenza Data\tAutore B\t\t%04d-%02d-%02d\t100\t3\n%s",
             tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, riga);
    assert(!strcmp(d, atteso));
    free(d);
    free(before);
    char tmp[320];
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    assert(access(tmp, F_OK) != 0); /* nessun file temporaneo rimasto */
    /* file mancante: lo crea con la sola riga */
    unlink(path);
    assert(storico_mark_finished(dir, "Solo", "Io", "", 0, oggi) == 1);
    unlink(path);

    /* Rimuovi dai libri finiti: la riga esce da storico.tsv ma finisce intera in storico_archivio.tsv */
    char arch[300];
    snprintf(arch, sizeof arch, "%s/storico_archivio.tsv", dir);
    const char *orig2 = "# commento\nLibro Finto\tAutrice X\tEd X\t2021-03-04\t250\t4\nAltro Finto\tAutore Y\t\t2022-01-02\t90\t0\n";
    assert(write_file_atomic(path, orig2, strlen(orig2)) == 0);
    assert(storico_archived_date(dir, "Libro Finto") == 0); /* nessun archivio: nessuna data */
    long long ora = 1800000000LL; /* 2027-01-15 circa */
    assert(storico_unfinish(dir, "libro finto", "Autrice X", 0, ora) == 1);
    d = read_file(path, NULL);
    assert(!strcmp(d, "# commento\nAltro Finto\tAutore Y\t\t2022-01-02\t90\t0\n")); /* le altre righe identiche */
    free(d);
    d = read_file(arch, NULL);
    char att[300];
    time_t ta = (time_t)ora;
    localtime_r(&ta, &tm);
    snprintf(att, sizeof att, "Libro Finto\tAutrice X\t2021-03-04\t%04d-%02d-%02d\tEd X\t250\t4\n", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
    assert(d && !strcmp(d, att));
    free(d);
    assert(storico_archived_date(dir, "Libro Finto") > 0);
    /* la data dell'archivio resta li' */
    long long a1 = storico_archived_date(dir, "LIBRO FINTO");
    time_t t1 = (time_t)a1;
    localtime_r(&t1, &tm);
    assert(tm.tm_year == 121 && tm.tm_mon == 2 && tm.tm_mday == 4);
    /* una seconda rimozione non sovrascrive la data archiviata e non perde la riga */
    assert(storico_mark_finished(dir, "Libro Finto", "Autrice X", "Ed X", 250, a1) == 1);
    assert(storico_unfinish(dir, "Libro Finto", "Autrice X", oggi, ora + 86400) == 1);
    t1 = (time_t)storico_archived_date(dir, "Libro Finto");
    localtime_r(&t1, &tm);
    assert(tm.tm_year == 121 && tm.tm_mon == 2 && tm.tm_mday == 4); /* ancora la prima data */
    /* libro senza riga nello storico (finito leggendo): archiviato con la data di fine passata, storico intatto */
    d = read_file(path, NULL);
    before = strdup(d);
    free(d);
    assert(storico_unfinish(dir, "Letto Qui", "Autore Z", a1, ora) == 1);
    d = read_file(path, NULL);
    assert(!strcmp(d, before));
    free(d);
    free(before);
    assert(storico_archived_date(dir, "Letto Qui") == a1);
    snprintf(tmp, sizeof tmp, "%s.tmp", arch);
    assert(access(tmp, F_OK) != 0);
    /* Segna come finito dal menu: riga nello storico con la data di oggi, altre righe intatte, poi finito ovunque */
    LibEntry m[1];
    memset(m, 0, sizeof m);
    m[0].title = "Da Segnare";
    m[0].author = "Autore M";
    m[0].path = "/tmp/finto-da-segnare.epub";
    m[0].percent = 40;
    Library ml;
    memset(&ml, 0, sizeof ml);
    ml.e = m; ml.n = 1;
    d = read_file(path, NULL);
    before = strdup(d);
    free(d);
    assert(!book_finished(&m[0]));
    assert(library_finish(&ml, dir, &m[0], oggi) == 0);
    d = read_file(path, NULL);
    assert(!strncmp(d, before, strlen(before)) && strstr(d, "Da Segnare\tAutore M"));
    free(d);
    free(before);
    char today[16];
    struct tm tn2;
    time_t tn = (time_t)oggi;
    localtime_r(&tn, &tn2);
    snprintf(today, sizeof today, "%04d-%02d-%02d", tn2.tm_year + 1900, tn2.tm_mon + 1, tn2.tm_mday);
    d = read_file(path, NULL);
    assert(strstr(d, "Da Segnare\tAutore M\t\t") && strstr(strstr(d, "Da Segnare"), today));
    free(d);
    assert(m[0].finished_hist && m[0].percent == 100 && book_finished(&m[0]));
    for (int mode = HM_LEGACY; mode <= HM_READ; mode++) {
        int ids[12], n2 = home_menu_ids(mode, book_finished(&m[0]), ids), unf = 0, mark = 0;
        for (int i = 0; i < n2; i++) {
            unf += ids[i] == R_UNFINISH;
            mark += ids[i] == R_FINISHED;
        }
        assert(unf == 1 && mark == 0);
    }
    /* una sola riga per libro: un secondo segna non la duplica */
    assert(library_finish(&ml, dir, &m[0], oggi + 86400) == 0);
    d = read_file(path, NULL);
    assert(strstr(d, "Da Segnare") && !strstr(strstr(d, "Da Segnare") + 1, "Da Segnare"));
    free(d);
    /* segnare di nuovo un libro con riga finita vecchia: stessa riga, data di oggi */
    {
        const char *vecchio = "Gia Letto\tAutore G\t\t2019-01-02\t100\t5\n";
        assert(write_file_atomic(path, vecchio, strlen(vecchio)) == 0);
        LibEntry g1 = { .title = "Gia Letto", .author = "Autore G", .path = "/tmp/finto-gia-letto.epub", .percent = 100, .finished_hist = 1 };
        Library gl;
        memset(&gl, 0, sizeof gl);
        gl.e = &g1; gl.n = 1;
        assert(library_finish(&gl, dir, &g1, oggi) == 0);
        d = read_file(path, NULL);
        char att1[200];
        snprintf(att1, sizeof att1, "Gia Letto\tAutore G\t\t%s\t100\t5\n", today);
        assert(!strcmp(d, att1));
        free(d);
    }
    {
        char dd[300];
        snprintf(dd, sizeof dd, "%s/posizioni.tsv", dir);
        unlink(dd);
    }
    unlink(arch);
    unlink(path);
    rmdir(dir);
    puts("test-storico ok");
    /* una sola voce dipende dallo stato: finito -> solo "Rimuovi dai libri finiti", non finito -> solo "Segna come finito" */
    for (int mode = HM_LEGACY; mode <= HM_READ; mode++)
        for (int fin = 0; fin <= 1; fin++) {
            int ids[12], n = home_menu_ids(mode, fin, ids), unf = 0, mark = 0, put = 0;
            for (int i = 0; i < n; i++) {
                unf += ids[i] == R_UNFINISH;
                mark += ids[i] == R_FINISHED;
                put += ids[i] == R_PUT;
            }
            assert(unf == fin && mark == !fin);
            assert(put == (mode == HM_LIBRARY)); /* niente "Metti sulla scrivania" in Libri letti */
        }
    return 0;
}
