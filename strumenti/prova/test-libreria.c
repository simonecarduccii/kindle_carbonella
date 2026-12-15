/* Test host del menu della Libreria (4 voci: Cerca un libro, libreria cartacea, Consigliami dei libri, spunta "Mostra libri già letti"),
 * del filtro dei libri già letti (cambia il totale e le pagine) e della preferenza (salvata in preferenze.conf e riletta). */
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

int main(void)
{
    /* menu della Libreria digitale: tre voci, in quest'ordine */
    int ids[8], n = shelf_menu_ids(0, ids);
    CHECK(n == 4 && ids[0] == SM_SEARCH && ids[1] == SM_SWITCH && ids[2] == SM_ADVICE && ids[3] == SM_SHOWREAD, "libreria digitale: %d voci", n);
    CHECK(!strcmp(shelf_menu_label(SM_SEARCH, 0), "Cerca un libro"), "voce 0: '%s'", shelf_menu_label(SM_SEARCH, 0));
    CHECK(!strcmp(shelf_menu_label(SM_SWITCH, 0), "Passa alla libreria cartacea"), "voce 1: '%s'", shelf_menu_label(SM_SWITCH, 0));
    CHECK(!strcmp(shelf_menu_label(SM_ADVICE, 0), "Consigliami dei libri"), "voce 2: '%s'", shelf_menu_label(SM_ADVICE, 0));
    CHECK(!strcmp(shelf_menu_label(SM_SHOWREAD, 0), "Mostra libri già letti"), "voce 3: '%s'", shelf_menu_label(SM_SHOWREAD, 0));
    /* dentro la cartacea: si torna alla digitale */
    n = shelf_menu_ids(1, ids);
    CHECK(n == 2 && ids[0] == SM_SEARCH && ids[1] == SM_SWITCH && !strcmp(shelf_menu_label(SM_SWITCH, 1), "Passa alla libreria digitale"), "cartacea: %d voci, '%s'", n, shelf_menu_label(SM_SWITCH, 1));

    /* il filtro: 25 libri, 10 già letti (finiti: storico o 100%) */
    enum { N = 25, READ = 10 };
    LibEntry e[N];
    memset(e, 0, sizeof e);
    for (int i = 0; i < N; i++) {
        e[i].percent = i < 5 ? 100 : -1;   /* letto fino in fondo */
        e[i].finished_hist = i >= 5 && i < READ; /* finito per lo storico */
    }
    int shown_on = 0, shown_off = 0;
    for (int i = 0; i < N; i++) {
        shown_on += shelf_visible(book_finished(&e[i]), 1);
        shown_off += shelf_visible(book_finished(&e[i]), 0);
    }
    CHECK(shown_on == 25 && shown_off == 15, "libri mostrati: acceso %d (25), spento %d (15)", shown_on, shown_off);
    CHECK(page_count(shown_on, GRID_PER_PAGE) == 3 && page_count(shown_off, GRID_PER_PAGE) == 2, "pagine: %d e %d (3 e 2)",
          page_count(shown_on, GRID_PER_PAGE), page_count(shown_off, GRID_PER_PAGE));
    LibEntry mid = { .percent = 99 }, none = { .percent = -1 };
    CHECK(shelf_visible(book_finished(&mid), 0) && shelf_visible(book_finished(&none), 0), "99%% e mai aperto restano");

    /* la preferenza: default "mostra"; scritta e riletta; le altre chiavi restano */
    char path[] = "/tmp/test-libreria-XXXXXX";
    int fd = mkstemp(path);
    close(fd);
    Settings p = { 0 };
    CHECK(settings_int(&p, PREF_SHOW_READ, 1) == 1, "default: mostra");
    settings_set_int(&p, "ordina", 2);
    settings_set_int(&p, PREF_SHOW_READ, 0);
    CHECK(settings_save(&p, path, "# prova") == 0, "salvataggio");
    Settings q = { 0 };
    settings_load(&q, path);
    CHECK(settings_int(&q, PREF_SHOW_READ, 1) == 0 && settings_int(&q, "ordina", 0) == 2, "riletta: %d", settings_int(&q, PREF_SHOW_READ, 1));
    unlink(path);
    printf(fails ? "test-libreria: %d falliti\n" : "test-libreria: ok\n", fails);
    return fails != 0;
}
