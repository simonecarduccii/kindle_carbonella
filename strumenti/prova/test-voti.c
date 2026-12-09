/* Test host dei pezzi puri del voto (testo, passo di mezza stella, voti.tsv):
 * cc -D_GNU_SOURCE -DMINIZ_NO_DEFLATE_APIS -DMINIZ_NO_ZLIB_APIS -DMINIZ_NO_TIME -std=gnu11 -Isrc \
 *    strumenti/prova/test-voti.c src/library.c src/util.c src/epub.c third_party/miniz/miniz.c -lm -o build/test-voti */
#include <assert.h>
#include <string.h>
#include <stdlib.h>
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
    /* rating_set: one line per book, rewritten, 0 kept as an explicit "no vote" */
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
    return 0;
}
