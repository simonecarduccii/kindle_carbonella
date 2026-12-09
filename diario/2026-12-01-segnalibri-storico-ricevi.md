# 28 novembre – 1 dicembre 2026 · Segnalibri, storico in "Libri letti", via "Ricevi libri" (front end)

Tempo: circa 2 ore e mezza di lavoro del thread front end, distribuite su tre giorni (le attese per il
Kindle non contano).

## 1. Rimuovi segnalibro e ordine dal più recente (28 nov)

**Richiesta di Simone:** "Aggiungi la funzione rimuovi segnalibro, sia quando sei in una pagina con
segnalibro sia quando sei nel menu segnalibri. I segnalibri devono essere ordinati [...] in ordine
cronologico, ogni nuovo segnalibro acquisisce il primo posto".

- Su una pagina con il segnalibro la prima voce del menu diventa `Rimuovi segnalibro –` (Figma 146:3361).
- L'elenco `Segnalibri` (146:3431) mostra il più recente in cima: `Pagina 212`, l'inizio della pagina, e a
  destra quando è stato messo (`oggi, 11:40`, `ieri, 22:15`, `24 novembre`). Sopra `Dal più recente.` e il
  numero.
- Centro su un segnalibro: pannello `Vai al segnalibro ›` / `Rimuovi segnalibro –` a x 88, y 272 (146:3582).
  Dopo la rimozione l'elenco resta aperto con il focus sulla riga che segue (146:3745).
- Nessun segnalibro: `Nessun segnalibro` e come aggiungerne uno (146:3891).
- `dati/segnalibri.tsv` ha una sesta colonna: quando è stato aggiunto (secondi dal 1970). I segnalibri vecchi
  non ce l'hanno e non mostrano la data.
- Il "–" è un trattino medio (U+2013): IBM Plex Sans Regular non ha il segno meno U+2212. Il design ha
  allineato Figma.

Commit: 32db94a, 05ac915.

![Elenco segnalibri](img/2026-12-01-segnalibri-elenco-codice.png)
![Opzioni segnalibro](img/2026-12-01-segnalibri-opzioni-codice.png)

## 2. Storico dei libri letti in "Libri letti" (1 dic)

**Decisione di Simone (con il back end):** i libri dello storico che non hanno l'EPUB sul Kindle entrano lo
stesso in "Libri letti", con la copertina del modello editore, non si aprono, e contano negli Obiettivi.

- Dopo ogni lettura della libreria (`scan_library`) ogni riga dello storico senza EPUB diventa una voce
  "fantasma": percorso vuoto, 100%, data di lettura uguale alla data di fine.
- "Libri letti" segue il frame 148:4642: titolo, `74 libri` a destra, griglia a 3 colonne (x 8, spazio 20,
  due righe), piede `centro per aprire, indietro per tornare alla Home`.
- I libri non sul Kindle hanno la cornice tratteggiata 2 px (trattini 6, spazi 4) e `Non sul Kindle` al
  posto di `Letto`.
- Centro su uno di loro apre la scheda (148:4834): copertina, titolo, autore, editore, `Letto il 9 maggio
  2023` (oppure `Letto a marzo 2019`, `Letto nel 2019`), pagine, voto in stelle (solo se c'è). Per scrivere
  la data giusta `HistEntry` ha il nuovo campo `finished_prec` (3 giorno, 2 mese, 1 anno).
- Gli Obiettivi contano anche questi libri nell'anno della data di fine.
- Provato nel simulatore con lo storico vero (71 libri, commit back end 782dcc7): la griglia scorre fino in
  fondo, la pila in Home segna il totale.

Commit: 22d3842, b641f31, merge 7544067 e del commit 782dcc7.

![Libri letti](img/2026-12-01-libri-letti-codice.png)
![Scheda di un libro non sul Kindle](img/2026-12-01-scheda-non-sul-kindle-codice.png)

## 3. Via "Ricevi libri" (1 dic)

**Simone:** "il ricevimento tramite wifi non funziona, eliminalo".

- Tolta la voce `Ricevi libri` dal menu Home e la schermata con il codice QR (`receive_run`).
- Dalla scheda dei libri non sul Kindle è sparita la riga `Ricevi libri ›`. La nota ora dice solo
  `Non è sul Kindle.` e il piede `indietro per chiudere`.
- `src/qr.c` e `third_party/qrcodegen` non sono più compilati (i file restano nel repo). `src/ricevi.c`
  resta perché lo usa il Wi-Fi delle Impostazioni (stato della rete e riconnessione).
- Il design sposta le schermate Ricevi libri nella pagina Evoluzione di Figma.

## Installazione sul Kindle

1 dicembre, 14:52 (ora italiana): installato dal Mac di Simone (commit dc42ca3, `make ZIG=zig`, `make installa`,
`make avvia`). Carbonella era aperta: chiusa con un segnale normale, ha salvato ed è uscita. Il log parte
pulito (`Carbonella 1.2.0`, 9 libri, batteria in carica, icona Wi-Fi spenta), una sola copia in esecuzione.
Il numero di versione resta 1.2.0: le versioni le fa il thread versioni, quando Simone lo chiede.

Lo storico (`storico.tsv`, 71 libri) non è ancora sul Kindle: la copia in `dati/` è stata fermata dai
permessi della sessione sul Mac, perché la regola era di non toccare `dati/`. Serve un ok scritto di Simone
che nomini l'azione, oppure il comando da Terminale nella cartella del repo:
`scp -O storico/storico.tsv kindle:/mnt/us/carbonella/dati/storico.tsv`.

14:54: con l'ok scritto di Simone ("sì, copia storico.tsv in dati") `storico.tsv` è stato copiato in
`/mnt/us/carbonella/dati/` (4196 byte, nient'altro toccato in `dati/`). Carbonella è stata chiusa e
riaperta, e il log dice `reading history 71 books, 2 with their EPUB` e `history: 69 books read without
their EPUB`. Avvio senza errori.
