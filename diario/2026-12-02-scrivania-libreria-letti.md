# 2 dicembre 2026: scrivania, Libreria e Libri letti sulla Home

Richiesta di Simone: la libreria intera sul Kindle, cinque o sei libri scelti sulla Home, Libreria con libri piccoli per cognome, Libri letti sotto la Home divisi per anno e mese con la data di fine.

## Cosa è stato fatto
- **Scrivania**: fino a 5 libri (`DESK_LIMIT`, il limite del disegno in Figma). Dal menu di un libro: "Metti sulla scrivania" / "Togli dalla scrivania". Se è piena: "La scrivania è piena: togli prima un libro." I dati stanno in `dati/scrivania.tsv`.
- **Home**: faldone "Libreria", i libri della scrivania, poi "Libri letti" scorrevole per anno e mese, con la data di fine sotto ogni copertina. I libri senza EPUB hanno la cornice tratteggiata.
- **Libreria**: copertine piccole (cornice 122×163) in ordine di cognome dell'autore.
- **Raccolte** (risposta del design, 153:3260): stanno in testa alla Libreria, in ordine alfabetico, come cella piccola con i due faldoni e didascalia "Nome · N". Il centro le apre.
- **Menu Home**: tolto "Ordina per" (ora 7 voci).

![Libreria con le raccolte](img/2026-12-02-libreria-raccolte.png)

## Da fare
Installare sul Kindle (serve l'ok scritto di Simone) e copiare la libreria di Apple Books con `strumenti/libreria-apple-books.sh --kindle` (controllare prima lo spazio sul Mac).
