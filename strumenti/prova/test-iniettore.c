/* Test host dell'iniettore: riga -> eventi (press, sync, release, sync), lista dei codici ammessi. */
#include <assert.h>
#include <stdio.h>
#include "../iniettore-core.h"

int main(void) {
    static const int ok[] = {103, 108, 105, 106, 28, 102, 139, 1, 190, 191, 193};
    struct evento e[4];
    for (unsigned i = 0; i < sizeof ok / sizeof *ok; i++) {
        char riga[16];
        snprintf(riga, sizeof riga, "%d\n", ok[i]);
        assert(traduci_riga(riga, e) == 4);
        assert(e[0].tipo == EV_TASTO && e[0].codice == ok[i] && e[0].valore == 1);
        assert(e[1].tipo == EV_SINC && e[1].codice == 0 && e[1].valore == 0);
        assert(e[2].tipo == EV_TASTO && e[2].codice == ok[i] && e[2].valore == 0);
        assert(e[3].tipo == EV_SINC);
    }
    assert(traduci_riga("103", e) == 4);          /* senza a capo */
    assert(traduci_riga(" 108 \r\n", e) == 4);    /* spazi e CRLF */
    const char *no[] = {"0", "2", "30", "116", "104", "107", "-103", "abc", "", "\n",
                        "103x", "10 3", "1.0", "99999999999999999999", NULL};
    for (int i = 0; no[i]; i++) assert(traduci_riga(no[i], e) == 0);
    for (int c = 0; c < 600; c++) assert(codice_ammesso(c) == (c==103||c==108||c==105||c==106||c==28||c==102||c==139||c==1||c==190||c==191||c==193));
    puts("test-iniettore: ok");
    return 0;
}
