# 9 dicembre 2026: voto a stelle con mezzi punti

Richiesta di Simone: il voto 0-5 a mezzi punti, anche dal menu principale.

## Cosa è stato fatto
- Nuovo file `dati/voti.tsv` (titolo, autore, voto in mezzi punti 0..10), come `pagine_carta.tsv`. Non si tocca `storico.tsv`. Voto effettivo = `voti.tsv` se c'è, altrimenti storico × 2.
- `LibEntry.rating2` e `rating_set()` in `src/library.c`; `star()` disegna anche la mezza stella (poligono tagliato al centro) e `stars_draw()` le cinque stelle.
- Riga **Voto** (stepper "‹ 3,5 stelle ›") nel menu di lettura e nel menu della Home; i libri solo-storico si possono votare.
- Test host: `strumenti/prova/test-voti.c` (testo, passo di mezza stella, riscrittura di `voti.tsv`).

## Non provato
Il disegno della mezza stella e le righe dei menu non sono stati visti su schermo (il simulatore non compila su Mac): compila con `make` senza warning. Vedi la lista di prova in `docs/`.
