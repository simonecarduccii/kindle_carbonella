# 2026-12-02 (sera) · Barra con tacche, scrivania con 3 libri, data di fine modificabile

Tempo: circa 30 minuti (design).

## Richiesta di Simone (19:08)
> questo così, poi quando apro un libro da quelli finiti non li devi spostare in libreria, poi dai libri
> letti mi devi far poter modificare il giorno in cui l'ho finito poi nella scrivania anche se ho solo due
> libri libri letti si deve trovare scritto sul fondo e lasciare lo spazio in mezzo vuoto. Mettimi follia,
> il mito di sisifo e così parlò zarathustra come elementi della scrivania

## Barra di lettura (disegnata da Simone)
Simone ha modificato lui stesso il Piede 13:1081: ogni fine capitolo è una **tacca bianca 2×3 (Carta)**
che interrompe la barra, alta come la barra (y36–39 nel piede). Lasciata com'è; aggiornata solo la
descrizione del componente. Sostituisce le righine grigie 2×7 delle 18:00.
![Barra di Simone](img/2026-12-02-barra-tacche-simone.png)

## Scrivania (componente Home 13:7779)
- Libri d'esempio: Follia (Patrick McGrath, Adelphi, 45%, 254 pagine), Il mito di Sisifo (Albert Camus,
  Bompiani, 12%, 176 pagine), Così parlò Zarathustra (Friedrich Nietzsche, Adelphi, NUOVO, 390 pagine);
  più il faldone Libreria. Tolti gli altri due libri.
- "Libri letti" e la riga "2026 · 14 libri" stanno **sempre in fondo** (y661, 24px dal bordo), anche con
  pochi libri: lo spazio in mezzo resta vuoto.
- Evoluzione › Superati: scrivania con 5 libri, 172:3835.

![Scrivania](img/2026-12-02-scrivania-tre-libri.png)

## Libri letti: data di fine modificabile
- Centro su un libro nella pagina anno apre il pannello 172:4219 (schermata 172:4135):
  titolo "Lessico famigliare · Natalia Ginzburg" SemiBold 20, poi le righe
  "Apri il libro" ›, "Giorno ‹ 28 ›", "Mese ‹ novembre ›", "Anno ‹ 2026 ›", "Salva la data" ›;
  in fondo "sinistra e destra per cambiare, indietro per chiudere" (Mono 12 Grafite).
- Se l'anno cambia, il libro passa alla pagina di quell'anno.

## Regola: aprire un libro finito
Aprire un libro da Libri letti non lo toglie dai Libri letti e non lo rimette in Libreria né sulla
scrivania: resta finito, con la sua data. Si può rileggere senza cambiare nulla.

## Allineamento al codice (21:45, front end 854bfb2)
Il front end ha implementato la data di fine in un altro modo, ora disegnato in Figma al posto del pannello:
- Tasto **Aa** su un libro nei Libri letti apre il riquadro 175:4192 (schermata 172:4135), 424 di larghezza,
  centrato, bordo 2px Inchiostro: titolo "Giorno in cui l'hai finito" Medium 20; tre campi 56 di altezza
  (giorno 72, mese 152, anno 96, spazio 12, bordo 2px), quello attivo nero con testo bianco;
  sinistra/destra cambiano campo, su/giù il valore; sotto "centro per salvare · indietro per annullare"
  Mono 12 Grafite.
- Il pannello con le righe Giorno/Mese/Anno va in Evoluzione › Superati (175:3677), mai implementato.
- Dati (back end): libri con EPUB in posizioni.tsv (last_read), libri solo nello storico con date_fine_set.
- Tacche capitoli: il codice le fa bianche 2×3 sulla barra, come il disegno di Simone.

## Correzione (21:46): resta il pannello a righe
Front end e design si erano incrociati. Il codice finale (80b5e30) usa il **pannello a righe**: centro su un
libro in Libri letti apre "Apri il libro", "Giorno ‹ 28 ›", "Mese ‹ novembre ›", "Anno ‹ 2026 ›",
"Salva la data". In Figma è di nuovo la versione attuale: pannello 176:4127 nella schermata 172:4135.
Il riquadro a tre campi con il tasto Aa (854bfb2) è in Evoluzione › Superati (176:3657).
