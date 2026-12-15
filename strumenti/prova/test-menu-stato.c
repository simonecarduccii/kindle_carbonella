/* Coerenza menu/stato: per ogni libro, in ogni sezione, la voce di stato e' una sola.
 * finito -> solo "Rimuovi dai libri finiti"; non finito -> solo "Segna come finito".
 * Senza argomenti: 195 libri finti (make test). Con `test-menu-stato LIBRI DATI BASE`: la libreria vera, stampa solo
 * il numero di errori (strumenti/controlla-menu.sh, da far girare su una copia dei dati, fuori dal repo). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "carbonella.h"

static int errors(const LibEntry *e, int n)
{
    int bad = 0;
    for (int i = 0; i < n; i++)
        for (int mode = HM_LEGACY; mode <= HM_READ; mode++) {
            int ids[12], k = home_menu_ids(mode, book_finished(&e[i]), ids), unf = 0, mark = 0;
            for (int j = 0; j < k; j++) {
                unf += ids[j] == R_UNFINISH;
                mark += ids[j] == R_FINISHED;
            }
            bad += !(book_finished(&e[i]) ? unf == 1 && mark == 0 : unf == 0 && mark == 1);
        }
    return bad;
}

int main(int argc, char **argv)
{
    if (argc == 4) {
        Library lib;
        memset(&lib, 0, sizeof lib);
        library_scan(&lib, argv[1], argv[2], argv[3]);
        printf("errori: %d (libri: %d)\n", errors(lib.e, lib.n), lib.n);
        return 0;
    }
    enum { N = 195 };
    static LibEntry e[N];
    for (int i = 0; i < N; i++) { /* ogni combinazione: mai aperto, in corso, 99%, 100% senza storico, storico, storico a meta' */
        e[i].percent = (int[]){ -1, 0, 40, 99, 100, 100 }[i % 6];
        e[i].finished_hist = i % 6 >= 4 || i % 7 == 0;
    }
    assert(errors(e, N) == 0);
    /* un libro al 100% (finito leggendo, o con "Segna come finito") e' finito anche senza riga nello storico */
    LibEntry r = { .percent = 100 }, s = { .percent = 99 };
    assert(book_finished(&r) && !book_finished(&s));
    assert(strcmp(LABEL_MARK_FINISHED, "Segna come finito") == 0);
    puts("test-menu-stato ok");
    return 0;
}
