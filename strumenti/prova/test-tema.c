/* Test host del tema E-ink di Brace: carta #FAFAFA, inchiostro #1A1A1A, 16 grigi in mezzo,
 * nessun pixel mandato allo schermo come bianco o nero puro. */
#include "carbonella.h"

#include <stdio.h>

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
    CHECK(TEMA_CARTA_RGB == 0xFAFAFAu, "carta %06X invece di FAFAFA", TEMA_CARTA_RGB);
    CHECK(TEMA_INCHIOSTRO_RGB == 0x1A1A1Au, "inchiostro %06X invece di 1A1A1A", TEMA_INCHIOSTRO_RGB);
    CHECK(tema_rgb(G_CARTA) == 0xFA, "G_CARTA mostra %02X", tema_rgb(G_CARTA));
    CHECK(tema_rgb(G_NERO) == 0x1A, "G_NERO mostra %02X", tema_rgb(G_NERO));

    /* la scala: 16 grigi, dal primo (carta) all'ultimo (inchiostro), sempre più scuri */
    CHECK(TEMA_GRIGI == 16, "la scala ha %d grigi", TEMA_GRIGI);
    CHECK(TEMA_TONO(0) == 0xFA && TEMA_TONO(15) == 0x1A, "estremi %02X %02X", TEMA_TONO(0), TEMA_TONO(15));
    for (int i = 1; i < TEMA_GRIGI; i++)
        CHECK(TEMA_TONO(i) < TEMA_TONO(i - 1), "grigio %d non più scuro del %d", i, i - 1);
    for (int i = 0; i < TEMA_GRIGI; i++)
        CHECK(tema_rgb(TEMA_INK(i)) == TEMA_TONO(i), "inchiostro logico del grigio %d mostra %02X invece di %02X", i,
              tema_rgb(TEMA_INK(i)), TEMA_TONO(i));

    /* i token dell'interfaccia sono grigi della scala (G_NERO è l'ultimo: 254, mostrato #1A1A1A) */
    const uint8_t tok[] = { G_CARTA, G_LEGGERO, G_VELO, G_FUMO, G_SMOG, G_CENERE, G_GRAFITE };
    for (unsigned i = 0; i < sizeof tok; i++)
        CHECK(tok[i] % 17 == 0, "token %u (%d) fuori dalla scala", i, tok[i]);

    /* eccezione voluta: solo l'inchiostro 255 (testi della Libreria, copertine) arriva allo schermo come nero puro 0;
     * ogni altro valore, antialiasing compreso, resta nel tema e mai bianco puro */
    CHECK(G_NERO_PURO == 255 && tema_rgb(G_NERO_PURO) == 0x00, "nero puro mostra %02X", tema_rgb(G_NERO_PURO));
    for (int v = 0; v < 255; v++) {
        uint8_t g = tema_rgb((uint8_t)v);
        CHECK(g != 0xFF && g != 0x00, "l'inchiostro %d mostra il grigio puro %02X", v, g);
        CHECK(g <= 0xFA && g >= 0x1A, "l'inchiostro %d esce dal tema (%02X)", v, g);
        CHECK(v == 0 || g <= tema_rgb((uint8_t)(v - 1)), "inchiostro %d più chiaro del precedente", v);
    }

    if (fails)
        printf("test-tema: %d controlli falliti\n", fails);
    else
        printf("test-tema: tutto ok (carta #FAFAFA, inchiostro #1A1A1A, 16 grigi)\n");
    return fails != 0;
}
