# 1 dicembre 2026 · Libri letti che non sono sul Kindle (Figma)

Tempo: circa 30 minuti (thread design).

## Richiesta

Simone ha deciso con il back end che in "Libri letti" entrano anche i libri dello storico senza EPUB sul
Kindle: copertina del modello editore, non apribili, ordinati per data di fine insieme agli altri.
Back end e front end chiedono come distinguerli e cosa fa il tasto centrale.

## Figma

- `Libro griglia` (12:230) ha una nuova proprietà **Kindle = Sì / No**. Le varianti esistenti sono `Kindle=Sì`.
  Nuove: `Stato=Normale, Kindle=No` (148:3280) e `Stato=Focus, Kindle=No` (148:3291).
  - Normale: cornice **tratteggiata** 2 px Inchiostro (trattini 6, spazi 4) attorno alla copertina.
  - Focus: come gli altri, cornice piena 3 px.
  - In basso a sinistra `Non sul Kindle` al posto di `Letto`; a destra le pagine di carta (solo il numero).
- Nuovo componente `Stella` (148:3318), `Voto=Piena` / `Voto=Vuota`, 20×20, tratto 1,5 px.
- Schermate nella colonna Home:
  - **01 · Libri letti · con libri non sul Kindle** (148:4642): titolo `Libri letti`, a destra `34 libri`
    (Cenere 16 px), griglia a 3 colonne (larga 584, x 8, spazio 20). Piede
    `centro per aprire, indietro per tornare alla Home`.
  - **01 · Libri letti · scheda di un libro non sul Kindle** (148:4834): il centro su un libro non sul Kindle
    apre una scheda 504 px (x 48, y 150, bordo 2 px, padding 24, spazio 16):
    - copertina 96×128 con bordo 2 px, a fianco `Il deserto dei Tartari` (24 SemiBold), `Dino Buzzati`
      (18 Medium), `Sellerio` (16, Cenere);
    - `Letto il 7 marzo 2019` (18) · `272 pagine` (18) · 5 stelle (voto 4: 4 piene e 1 vuota);
    - `Non è sul Kindle: caricalo con Ricevi libri.` (16);
    - riga col focus `Ricevi libri ›`: il centro apre Ricevi libri.
    - Piede `centro per Ricevi libri, indietro per chiudere`.
  - Date incomplete: `Letto a marzo 2019` (solo mese) e `Letto nel 2019` (solo anno).
    Voto 0: niente stelle. Pagine sconosciute: niente riga.

![Libri letti](img/2026-12-01-libri-letti-non-sul-kindle.png)
![Scheda](img/2026-12-01-scheda-libro.png)
