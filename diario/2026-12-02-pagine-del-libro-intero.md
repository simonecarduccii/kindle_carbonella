# 2 dicembre 2026 · Totale pagine che non cambia e fine dei capitoli (back end)

Simone ha visto il totale "di N" cambiare mentre leggeva: con *Mr Gwyn* è arrivato alla fine senza
accorgersene. Il design ha fissato la regola (diario `2026-12-02-barra-capitoli.md`): il totale si conta
una volta sul libro intero e non cambia leggendo; si ricalcola solo se cambiano carattere, dimensione,
interlinea o margini. La barra di lettura mostra un puntino alla fine di ogni capitolo.

## Perché cambiava

Carbonella impaginava davvero solo il capitolo aperto; gli altri erano stimati dai byte
(byte per pagina). A ogni capitolo nuovo la stima si correggeva e il totale si spostava. Il front end
aveva già fermato la stima all'apertura, ma restava una stima: a fine libro i numeri potevano saltare.

## Cosa fa adesso: `src/pagemap.c`

- **Conta tutto il libro** con lo stesso impaginatore del lettore, capitolo per capitolo.
- **A piccoli passi**: `pagemap_step(…, budget_ms)` impagina capitoli finché non passa il tempo
  dato, così il Kindle resta pronto ai tasti. Finché non ha finito, il lettore tiene la sua stima
  fissa; quando ha finito, il totale è quello vero e non si muove più.
- **Lo salva** in `dati/impaginazione.tsv`: una riga per libro e impaginazione (percorso, firma
  dell'impaginazione, dimensione e data del file, pagine di ogni capitolo). All'apertura successiva è
  immediato. Si rifà da solo se cambia il file del libro o uno fra dimensione, interlinea, margini,
  giustificazione, sillabazione, schermo. Tornando a una dimensione già usata, il conto c'è già.
  Il file tiene le ultime 300 righe.
- **Fine dei capitoli**: `pagemap_chapter_ends()` dà l'ultima pagina di ogni capitolo dell'indice (o,
  senza indice, di ogni parte del libro), l'ultima è la fine del libro. Quello che viene prima del primo
  capitolo (copertina, frontespizio) non conta come capitolo.

## Prove nel cloud

Con il libro di prova (7 parti, indice di 6 capitoli), AddressSanitizer e UBSan puliti:

- totale 13 pagine, uguale alla somma delle pagine di ogni capitolo impaginato a mano;
- fine capitoli 3, 5, 7, 9, 11, 13 (senza indice: 1, 3, 5, … 13);
- riaperto: letto dal file, nessuna impaginazione; a 22 pt: rifatto, 16 pagine; tornato a 18 pt: di
  nuovo dal file;
- compila per il Kindle (ARM).

Da misurare sul Kindle: quanto tempo serve per un libro lungo (a ogni capitolo il registro scrive
"chapter N: … ms").

## Ritirato (stesso giorno)

Il front end aveva già fatto la stessa cosa in `app.c` (commit 2a7e774, `paginate_book`), come aveva
chiesto Simone: impaginazione completa alla prima apertura con "Impagino il libro…", conto salvato in
`dati/impaginazione.tsv`, puntini dei capitoli. Per non avere due versioni e due formati dello stesso
file sul Kindle, `src/pagemap.c` è stato tolto (revert). Si potrà riprendere dopo il feedback di Simone,
se servirà impaginare a passi; in quel caso con un altro nome di file o migrando il formato.
