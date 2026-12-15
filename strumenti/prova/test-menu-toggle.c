/* Il tasto Menu e' un toggle: aperto + Menu = chiude, chiuso + Menu = apre; mai un'altra schermata, mai un'altra selezione.
 * Macchina a stati: per ogni schermata e ogni selezione (libro o no: copertina, tile, tab, cartella), Menu due volte = stato iniziale.
 * La parte reale e' menu_sel_after (library.c), usata da app.c quando il menu si chiude e la schermata viene rifatta. */
#include <assert.h>
#include <stdio.h>
#include "carbonella.h"

enum { S_DESK, S_LIBRARY, S_READ, S_GRID, S_N };
typedef struct { int screen, sel, menu_open; } State;

/* found = posto che il libro col riquadro ha dopo il rifacimento della schermata, -1 se il riquadro non era su un libro */
static State press_menu(State s, int n_after, int found)
{
    if (!s.menu_open) {
        s.menu_open = 1;
        return s;
    }
    s.menu_open = 0;
    s.sel = menu_sel_after(s.sel, n_after, found);
    return s;
}

int main(void)
{
    int n = 7;
    for (int screen = 0; screen < S_N; screen++)
        for (int sel = 0; sel < n; sel++)
            for (int on_book = 0; on_book < 2; on_book++) {
                State s0 = { screen, sel, 0 };
                State s = press_menu(press_menu(s0, n, on_book ? sel : -1), n, on_book ? sel : -1);
                assert(s.screen == s0.screen && s.sel == s0.sel && s.menu_open == 0);
            }
    assert(menu_sel_after(3, 2, -1) == 1); /* l'elenco e' piu' corto (ordine o filtro cambiati): l'ultimo posto */
    assert(menu_sel_after(3, 0, -1) == 0);
    assert(menu_sel_after(3, 9, 5) == 5); /* il libro si e' spostato (Ordina per): il riquadro lo segue */
    puts("test-menu-toggle ok");
    return 0;
}
