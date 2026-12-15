/* Menu dopo un'azione del menu del libro: la schermata, il libro scelto, la pagina e l'anno restano com'erano.
 * Caso di Simone: Libri letti -> Menu -> Voto -> Menu finiva nella Scrivania (home_menu torna 1 = "qualcosa e' cambiato",
 * read_run lo leggeva come "rileggi la libreria").  Macchina a stati: schermata x azione x Menu.
 * La parte reale e' menu_leaves (library.c), usata da app.c su ogni risultato di home_menu; il voto qui e' solo un intero finto. */
#include <assert.h>
#include <stdio.h>
#include "carbonella.h"

enum { S_DESK, S_LIBRARY, S_ADVICE, S_READ, S_GRID, S_N };
enum { A_NONE, A_RATING, A_DESK, A_FINISH, A_UNFINISH, A_EDIT, A_N };
typedef struct { int screen, sel, page, year, menu_open, changed, rating2; } State;

/* home_menu: l'azione cambia i dati e torna subito (1), il Voto resta nel menu e torna 1 solo quando il menu si chiude */
static State press_menu(State s, int action)
{
    if (!s.menu_open) {
        s.menu_open = 1;
        return s;
    }
    s.menu_open = 0;
    int m = s.changed ? 1 : 0;
    s.changed = 0;
    if (menu_leaves(m))
        s.screen = S_DESK, s.sel = 0, s.page = 0, s.year = 0; /* GO_LIBRARY: rescan, la Scrivania */
    else
        s.sel = menu_sel_after(s.sel, 7, s.sel);
    (void)action;
    return s;
}

static State do_action(State s, int action)
{
    assert(s.menu_open);
    s.changed = 1;
    if (action == A_RATING) /* il Voto non chiude il menu: si resta li' finche' Menu */
        s.rating2 = (s.rating2 + 1) % 11;
    else { /* le altre voci chiudono il menu e home_menu torna 1 subito al chiamante */
        s.menu_open = s.changed = 0;
        if (menu_leaves(1))
            s.screen = S_DESK, s.sel = 0, s.page = 0, s.year = 0;
    }
    return s;
}

int main(void)
{
    for (int screen = 0; screen < S_N; screen++)
        for (int action = A_RATING; action < A_N; action++)
            for (int sel = 0; sel < 7; sel++) {
                State s0 = { screen, sel, 2, 2024, 0, 0, 0 };
                State s = press_menu(s0, action);          /* Menu: apre */
                s = do_action(s, action);                   /* Voto, Metti/Togli, Segna/Rimuovi finito, Modifica */
                if (s.menu_open)
                    s = press_menu(s, action);              /* Menu: chiude (dopo il Voto) */
                assert(s.screen == s0.screen && s.sel == s0.sel && s.page == s0.page && s.year == s0.year);
                assert(!s.menu_open && !s.changed);
                s = press_menu(press_menu(s, action), action); /* e Menu, Menu di nuovo: ancora li' */
                assert(s.screen == s0.screen && s.sel == s0.sel && s.page == s0.page && s.year == s0.year);
            }
    assert(!menu_leaves(0) && !menu_leaves(1)); /* chiuso, o cambiato: stessa schermata */
    assert(menu_leaves(2) && menu_leaves(HM_RESCAN)); /* esci, Aggiorna dalle Impostazioni: lasciano la schermata */
    puts("test-menu-voto ok");
    return 0;
}
