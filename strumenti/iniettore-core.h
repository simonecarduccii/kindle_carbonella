/* Parte pura dell'iniettore (senza header di Linux, così si prova sul computer). */
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

enum { EV_SINC = 0, EV_TASTO = 1 };   /* valori di EV_SYN / EV_KEY del kernel */
struct evento { int tipo, codice, valore; };

/* su, giù, sinistra, destra, invio, Home, Menu, indietro */
static const int TASTI_AMMESSI[] = {103, 108, 105, 106, 28, 102, 139, 1, 190, 191, 193};
#define N_AMMESSI ((int)(sizeof TASTI_AMMESSI / sizeof *TASTI_AMMESSI))

static int codice_ammesso(int c) {
    for (int i = 0; i < N_AMMESSI; i++) if (TASTI_AMMESSI[i] == c) return 1;
    return 0;
}

/* Una riga con un solo intero (spazi e a capo ai bordi ok). Ritorna 4 eventi, o 0 se non ammesso. */
static int traduci_riga(const char *riga, struct evento out[4]) {
    char *fine;
    while (isspace((unsigned char)*riga)) riga++;
    if (!isdigit((unsigned char)*riga)) return 0;
    long v = strtol(riga, &fine, 10);
    while (isspace((unsigned char)*fine)) fine++;
    if (*fine || !codice_ammesso((int)v) || v > 1000) return 0;
    struct evento e[4] = {{EV_TASTO, (int)v, 1}, {EV_SINC, 0, 0}, {EV_TASTO, (int)v, 0}, {EV_SINC, 0, 0}};
    memcpy(out, e, sizeof e);
    return 4;
}
