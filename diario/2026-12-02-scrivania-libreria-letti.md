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

## Libreria in due sezioni (Figma 152:3853, 154:4034, 154:4137)
- Sotto il titolo "Libreria" la riga "Sezioni": "Libreria Kindle" e "Libri cartacei". Si sale con su e si cambia sezione con sinistra/destra.
- **Libreria Kindle**: raccolte e poi gli EPUB per cognome (come prima). Ogni EPUB caricato finisce qui.
- **Libri cartacei**: cella "Aggiungi" tratteggiata e poi i libri (cornice tratteggiata, copertina da modello editore, cognome sotto). Vuota: "Da compilare." con la spiegazione. Dati in `dati/cartacei.tsv` (back end: `paper_add`, `paper_remove`).
- **Aggiungi un cartaceo**: tastiera in due passi, titolo ("Avanti") e autore ("Fatto").
- Non nel disegno: sul cartaceo il centro chiede "Togliere dai cartacei?", per poter correggere un errore.

![Libri cartacei](img/2026-12-02-libri-cartacei.png)

## Sera del 2 dicembre
- **Anno con il numero** in Libri letti ("5 libri", a destra).
- **Tre righe intere** (Figma 152:3785): libro piccolo 98×131, colonne con spazio 48, didascalia "28 novembre", nuovi spazi di titolo, anno e mese. Si scorre a pagine di tre righe con un solo refresh pieno.
- **Tasto Home**: niente più "Tornare al Kindle?". Porta alla scrivania; se ci sei già, torna in cima. Per uscire: Impostazioni > "Torna al Kindle" (aggiunta in pagina 2: nel codice mancava).
- **Installazione** sul Kindle di 1.2.0 (e16d8be) e copia di 192 EPUB da Apple Books: 198 EPUB in documents, ~784 MB liberi. Un libro non copiato per il "?" nel nome (FAT): corretto dal back end nello script (7a7905b).
