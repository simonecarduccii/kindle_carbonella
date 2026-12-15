/* Test host dell'abbinamento titoli dello storico e della spunta "finito" (titoli finti):
 * make test (target build/test-storico nel Makefile). */
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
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
    puts("test-storico ok");
    return 0;
}
