# Novità di Brace (prima Carbonella)

Le versioni seguono lo schema `MAGGIORE.MINORE.CORREZIONE`. Dalla 1.0.0 le versioni MINORE aggiungono cose, le CORREZIONE sistemano.

## Non rilasciato

**Libreria: copertine centrate, barra tolta, testi neri (15 dicembre, non ancora installato)**
- Brace: Libri letti per annata: su e giù cambiano sempre anno, i tasti di pagina cambiano pagina nello stesso anno; intestazione "2024 · 14 libri · 1/2", "‹ precedente" e "seguente ›" in fondo solo se la pagina esiste. Scrivania a tre colonne con la stessa cella (colonne come parametro).
- Ogni copertina ha la stessa altezza, la larghezza della sua proporzione, è centrata nella cella e mai tagliata. La barra in basso della Libreria è tolta. I testi della Libreria e i neri delle copertine sono nero puro (eccezione voluta al tema, solo lì).
- **Aggiornamento:** le copertine originali dell'EPUB non si usano più (sul Kindle sono archiviate): la Libreria e la Home mostrano solo le copertine disegnate da Brace, a risoluzione piena, 3:4, che riempiono tutta la cella (168 x 224) e mai tagliate. I testi e i toni scuri di quelle copertine sono nero puro e non c'è più lo spostamento di grigio per libro. Il lettore dei `.g4`/`.m4` resta nel codice ma non è usato.
- **Libreria e Libri letti hanno la stessa griglia a 4 colonne** (cella 122 x 163, 3:4): un solo componente, `grid_book_draw` in `src/app.c`, con copertina centrata e mai tagliata, bordino grigio, spunta dei finiti, titolo su 2 righe e riga piccola (l'autore in Libreria, il giorno di fine in Libri letti), testi nero puro. Una pagina di Libri letti ora ha 8 libri (4 x 2): un anno con più libri occupa più pagine ("Libri letti · 2026 (2)").
- **Sotto la copertina solo autore e pagine** ("N pagine", se l'edizione cartacea è nota; mai il titolo, niente se manca). Le pagine vengono da `dati/pagine.tsv` (percorso, pagine, fonte), prodotto sul Mac da `strumenti/pagine.py` con una ricerca gratuita su Open Library (solo titolo e autore, una richiesta al secondo, con cache), e si copia sul Kindle in `carbonella/dati/`. `metadati.tsv` ha una quarta colonna per le pagine corrette a mano ("Modifica titolo, autore e pagine"; "Ripristina" le svuota). Titolo sulla copertina disegnata circa 12% più grande. Sotto la copertina l'autore è nero puro e le pagine grigio scuro, con 15 px d'aria prima della riga dopo. Libri letti: 4 colonne x 3 righe, 12 libri per pagina, pagine con i tasti avanti/indietro e indicatore "1/3" solo se servono più pagine.
- **La Scrivania usa la stessa cella**: 4 colonne con il ripiano "Libreria" e i libri scelti; sotto la copertina l'autore in nero puro, poi a sinistra le pagine e a destra la percentuale letta (colonna 4 di `posizioni.tsv`; se manca o è 0 non si mostra nulla).
- (Storico di questa PR) **Cambia il formato** di `.g4` e `.m4`: 8 byte di intestazione (larghezza e altezza reali) e poi i pixel. Le copertine vecchie non si leggono più (si vede la copertina disegnata): vanno rigenerate sul Mac con `strumenti/copertine_kindle.py`, dagli originali dell'EPUB, e ricopiate (con backup di `copertine/`).

**Modifica e Ripristina del titolo si vedono subito (15 dicembre, non ancora installato)**
- Dopo "Modifica autore e titolo" o "Ripristina" la Libreria mostra subito il titolo nuovo, senza riavviare Brace. Se la scrittura di `metadati.tsv` fallisce, la lista resta com'era e compare il messaggio. Nessun cambio di formato dei file.

**Voto e scrivania non si perdono più dopo una correzione (15 dicembre, non ancora installato)**
- Voto (`voti.tsv`, 4ª colonna) e scrivania (`scrivania.tsv`, 3ª colonna) ora si salvano anche col percorso del file EPUB, la chiave già usata da posizioni e metadati. In lettura vale il percorso; le righe vecchie (solo titolo e autore) si trovano ancora, anche con il titolo originale dell'EPUB dopo una correzione. Nessun file viene riscritto in massa e il vecchio voto resta nel file.

**Modifica di autore e titolo dal Kindle (15 dicembre, non ancora installato)**
- Dal menu del libro selezionato: "Modifica autore e titolo" (tastiera a schermo, titolo poi autore) e, se già corretto, "Ripristina autore e titolo". La correzione va in `dati/metadati.tsv` (percorso, titolo, autore; vince l'ultima riga e il file batte l'EPUB, che non viene mai toccato). Ripristinare aggiunge una riga vuota: nessuna riga si cancella. Copia datata `metadati.tsv.AAAAMMGG.bak` prima della prima scrittura del giorno, scrittura atomica. Storico e spunta dei finiti usano il titolo corretto.

**Libreria: barra del libro selezionato, 3 colonne (15 dicembre, non ancora installato)**
- In basso nella Libreria Kindle una barra fissa mostra il libro selezionato: titolo intero (fino a 3 righe, mai tagliato), autore, voto a stelle e stato (Finito / In lettura / Da leggere). La griglia scorre sopra la barra, mai sotto. Le colonne passano da 4 a 3 (copertine più grandi, meno titoli tagliati).

**Libreria: titolo, autore e copertina intera (15 dicembre, non ancora installato)**
- Nella griglia della Libreria sotto ogni copertina c'è il titolo (max 2 righe, tagliato con "...") e l'autore in piccolo; la copertina entra per intero nel riquadro fisso (mai ritagliata, in proporzione, in basso a sinistra) con un bordino grigio sottile. Colonne invariate; le righe sono più alte. Il generatore `strumenti/copertine_kindle.py` non ritaglia più: scala in proporzione e riempie di bianco sopra e a destra (rigenerare i file `.g4`/`.m4`).

**Consigli nella Libreria, spunta sui libri finiti (15 dicembre, non ancora installato)**
- "Consigli" non è più nel menu: è la prima sezione della Libreria Kindle (fino a 4 copertine da `dati/consigli.tsv`, solo libri già sul Kindle e non letti). I libri dello storico hanno una spunta nell'angolo della copertina (titolo uguale dopo aver tolto maiuscole, punteggiatura, accenti e sottotitolo).

**Consigli nella Libreria, spunta sui libri finiti (15 dicembre, non ancora installato)**
- "Consigli" non è più nel menu: è la prima sezione della Libreria Kindle (fino a 4 copertine da `dati/consigli.tsv`, solo libri già sul Kindle e non letti). I libri dello storico hanno una spunta nell'angolo della copertina (titolo uguale dopo aver tolto maiuscole, punteggiatura, accenti e sottotitolo).

**Copertine originali (15 dicembre, non ancora installato)**
- Brace legge le copertine originali pre-generate da `/mnt/us/carbonella/copertine/`: `<id>.g4` (240x320, grande) e
  `<id>.m4` (68x94, miniatura), 16 grigi, 4 bit per pixel. Vale per standby, Libro, Home, Letti e Libreria; se il
  file manca o è troncato resta la copertina disegnata. Un file alla volta, letto e liberato a ogni disegno.
- Generatore sul Mac: `strumenti/copertine_kindle.py` (EPUB di `dati/libreria.tsv` in sola lettura, `sips`,
  contrasto 2-98, gamma 0.8, Floyd-Steinberg sul grande e Bayer 4x4 sulla miniatura). Formato e `<id>` nel
  commento in testa al file. `make test` controlla anche questo (`build/test-copertine`, `tests/test_copertine_kindle.py`).

**Brace, passo 1 (10 dicembre, non ancora installato)**
- Il nome visibile è **Brace**: Home, menu (versione in fondo), standby senza libro, menu KUAL ("Apri Brace"),
  impostazioni, README e docs. Repo, cartelle sul Kindle e simboli nel codice restano `carbonella`.
- **Tema E-ink**: carta #FAFAFA, inchiostro #1A1A1A e 16 grigi in mezzo, come token in `carbonella.h`
  (`TEMA_*`, `G_*`). Ogni pixel passa dal tema prima dello schermo: niente bianco o nero puri.
- **Menu della Home** in tre sezioni con meno righe: Consigli · Voto, scrivania, finito, raccolta, archivio ·
  (Ordina per) Impostazioni. "Crea nuova raccolta" resta dentro "Aggiungi alla raccolta", "Obiettivo
  giornaliero" dentro Impostazioni > Lettura.
- **Voto mentre leggi** (item 144): le cinque stelle compaiono **in sovrimpressione sopra il testo**, in una
  scheda piccola al centro della pagina, invece di restare nella riga del menu che copre la pagina. Destra e
  sinistra: mezza stella, salvata subito; centro, Indietro o Menu: si torna a leggere. Nessun cursore.
- `make test` controlla anche il tema (`build/test-tema`) e il nome (`strumenti/prova/test-nome.sh`).

**1.2.1 · correzioni dopo la prova sul Kindle (10 dicembre)**
- La riga **Voto** mostra solo **cinque stelle disegnate** (mezze stelle comprese), cambiate con sinistra/destra:
  niente più "‹ 3,5 stelle ›" accanto.
- Il voto scrive nel registro (`rating: … in …/dati/voti.tsv`) e, se `dati/voti.tsv` non si può scrivere,
  lo dice a schermo ("Voto non salvato") invece di tenerlo solo in memoria.
- **Consigli** è la prima riga del menu della Home.
- Numero di versione 1.2.1, in fondo al menu della Home: si vede subito se sul Kindle c'è il build nuovo.
- `make test`: test host del voto (`build/test-voti`).

**Voto a stelle**
- **Voto da 0 a 5 stelle a mezzi punti** (3,5 stelle = 7 mezzi punti): riga **Voto** nel menu di lettura e
  nel menu della Home (per il libro col riquadro; senza libro: "Scegli prima un libro"). Sinistra/destra
  cambia di mezza stella, 0 = nessun voto. Si salva a ogni cambio in `dati/voti.tsv`
  (`titolo<TAB>autore<TAB>voto 0..10`). Vale anche per i libri solo-storico (senza EPUB).
- Il voto effettivo è quello di `voti.tsv`, altrimenti le stelle di `storico.tsv` × 2. `storico.tsv` non viene mai riscritto.
- Le stelle a metà (contorno + metà sinistra piena) si vedono nella scheda dei libri letti non sul Kindle.

**Consigli sul prossimo libro**
- Voce **Consigli** nel menu della Home: mostra `dati/consigli.tsv` (5 libri: titolo, autore, motivo sotto;
  centro apre il libro se è sul Kindle). Sul Kindle non si calcola nulla e non c'è rete. Senza il file:
  "Nessun consiglio" con l'invito a lanciare `strumenti/consigli.py` sul Mac.
- **`strumenti/consigli.py`** (solo Python 3 standard, sul Mac): vettore del lettore dai libri letti pesati
  dal voto (voto − 3 stelle: 4-5 attirano, 1-2 respingono) più le evidenziazioni; somiglianza coseno solo
  tra i libri della libreria non letti. Embedding con Ollama (`nomic-embed-text`) solo se già presente,
  altrimenti TF-IDF locale su titolo, autore, editore e descrizione dell'EPUB più un bonus per lo stesso
  autore/editore. Il motivo è a regole (cita due libri letti simili e il voto, "stesso autore", "stesso editore")
  o scritto da qwen2.5 se già installato. Non scarica e non installa nulla.
- `make dati-scarica` / `make consigli` / `make consigli-invia` e `strumenti/installa-usb.sh`: portano
  `voti.tsv`, le letture e le evidenziazioni sul Mac (cartella `dati/`, ignorata da git) e `consigli.tsv` sul Kindle.
- Test: `python3 strumenti/prova/test_consigli.py` (libreria finta in una cartella temporanea).

**Verifica (nessuna modifica al codice)**
- La Home ha già la scrivania con fino a 5 libri scelti (`DESK_LIMIT`, più il faldone "Libreria"), sotto
  "Libri letti" con l'ultimo anno. Giù dall'ultima riga della scrivania si entra nei libri letti (`read_run`),
  anno per anno; su dalla prima riga si torna alla Home. Letto nel codice (`layout_home`, `home_run`), non provato sul Kindle.

## v1.2.0 · 2026-11-18 · "Ricevi libri"

Il lavoro di front end, back end e design del 17 pomeriggio e del 18 novembre.

**Libri e pagine**
- **Pagine del cartaceo**: sulla Home sotto ogni libro c'è il numero di pagine dell'edizione stampata
  (dentro il libro restano le pagine a schermo). Vengono dalla lista delle pagine nell'EPUB, dalla tabella
  `pagine_carta.tsv` (cercate a mano nei cataloghi, per esempio *1984* = 321) o dalle correzioni di Simone.
  Nel menu di lettura la voce **Pagine del cartaceo** apre "‹ 158 ›" per scriverle a mano; si salvano in
  `dati/pagine_carta.tsv`.
- **Cerca un libro** dalla Home con il tasto Tastiera: titolo o autore, risultati come in Figma.
- **Ricevi libri** (menu della Home): Carbonella accende il Wi-Fi e mostra un QR code. Il telefono lo
  inquadra e manda gli EPUB/TXT al Kindle. Funziona anche sul cavo USB (USBNetwork). Il server esiste solo
  mentre la schermata è aperta, con un codice casuale nell'indirizzo; accetta solo `.epub` e `.txt`.

**Lettura**
- **Evidenziare**: nel menu *Inizia a evidenziare* mostra un cursore che si sposta con il pad; si sceglie
  l'inizio e la fine. Le evidenziazioni restano sottolineate e la voce *Evidenziazioni* le elenca
  (`dati/evidenziazioni.tsv`).
- **Nuovo menu di lettura** come in Figma: Aggiungi segnalibro, Inizia a evidenziare, Cerca nel libro,
  Dimensione carattere, Segnalibri, Evidenziazioni, Pagine del cartaceo. *Vai a pagina…* e *Indice* escono
  dal menu.
- **Capitoli con il pad**: destra e sinistra durante la lettura vanno al capitolo dopo e prima.
- **Niente standby durante la lettura**: con un libro aperto lo standby automatico non parte (resta una
  sicurezza dopo 30 minuti senza tasti).
- **Tempo di lettura più onesto**: conta fino all'ultimo giro di pagina più al massimo 5 minuti.

**Wi-Fi e tastiera**
- **Wi-Fi** nelle Impostazioni (pagina 2, gruppo SISTEMA): elenco delle reti con segnale e lucchetto,
  password, ricollegamento alle reti salvate, *Spegni wifi*. Icona del Wi-Fi nell'intestazione quando è acceso.
- **Nuova tastiera** comune a tutte le schermate, sempre in basso: maiuscole, blocco maiuscole e simboli.

**Schermate e copertine**
- **Impostazioni, pagina 2**: ARCHIVIO (Mostra archivio, Elimina archivio definitivamente) e SISTEMA (Nome
  dispositivo, Wi-Fi, **Mostra percentuale batteria**). *Mostra sottolineature* esce.
- **Obiettivi** allineati al nuovo frame di Figma; l'obiettivo annuale si cambia di un libro alla volta.
- **Batteria**: fulmine quando è in carica (non a batteria piena).
- **Avviso obiettivo** di 5 secondi.
- **Copertine Feltrinelli e Mondadori** ridisegnate come i nuovi modelli di Simone.

## v1.1.0 · 2026-11-17 · "Faldoni e Obiettivi"

Due schermate ridisegnate come i nuovi frame di Simone in Figma.

- **Raccolte come due faldoni**: nella Home le raccolte e "Libri letti" sono due faldoni affiancati,
  come il componente Figma "Raccolta 600×800 / Due faldoni". Le etichette dei faldoni sono vuote; nome
  e numero dei libri restano nella riga sotto. Le copertine dei libri non compaiono più sulle raccolte.
- **Nuova schermata Obiettivi** (frame di Simone 102:2118):
  - in alto *Obiettivi* e, sotto, OGGI con i minuti letti, *questa settimana* e una barra sottile;
  - il calendario del mese a celle numerate (i giorni letti sono scuri);
  - *giorni di fila* e *record giorni di fila*;
  - QUEST'ANNO: "3 libri letti di 12" con una casella numerata per ogni libro e lo stato ("in linea" o
    "in ritardo");
  - il gruppo IMPOSTA con *Obiettivo giornaliero* e *Libri da leggere nell'anno*;
  - niente piè di pagina.

## v1.0.6 · 2026-11-17

- **Menu della Home nel nuovo ordine** di Simone (Figma, Pannello menu > Home): Crea nuova raccolta,
  Aggiungi alla raccolta, Salva come finito, Archivia libro, Obbiettivo giornaliero, Ordina per, Tutte
  le impostazioni.

## v1.0.5 · 2026-11-17

- **Mostra sottolineature** (Impostazioni, pagina 2, prima voce di ARCHIVIO): apre "I miei ritagli",
  il file delle sottolineature del Kindle (`My Clippings.txt`). Il file non compare più tra i libri
  della Home: non è cancellato, si apre solo da qui. Posizioni come nel frame di Simone (SISTEMA a 354).

## v1.0.4 · 2026-11-17

Le nuove schermate di Simone in Figma.

- **Conferma prima di archiviare**: "Sei sicuro di voler archiviare?" con *Si* (nero) e *no*, come nel
  frame "00 Home Menù Archivio". Destra/sinistra cambiano scelta, Indietro vale no.
- **Archivio nelle Impostazioni** (pagina 2, gruppo ARCHIVIO sopra SISTEMA): *Mostra archivio* apre la
  griglia dei libri archiviati; *Elimina archivio definitivamente* chiede conferma e cancella i file
  dell'archivio. L'archivio non compare più tra le raccolte della Home.
- Nell'archivio la voce *Archivia libro* diventa **Togli dall'archivio**: il libro torna nella Home.
- **Copertine**: titolo più grande e autore più piccolo in tutti e sei i modelli (anche in Figma).

## v1.0.3 · 2026-11-17

- **Standby leggero, risvegliabile con Home.** Prova sul Kindle: nello standby vero di powerd la
  tastiera del K4 è spenta (nessun interrupt), quindi Home non può arrivare. Ora lo *Standby automatico*
  prima mostra la copertina restando sveglio: qualsiasi tasto, Home compreso, riporta la pagina. Dopo
  3 minuti senza tasti parte lo standby vero (sonno profondo, si sveglia solo con il tasto di
  accensione). Il tasto di accensione manda sempre subito nello standby vero.
- Modello **Feltrinelli** aggiornato alla reference di Simone: illustrazione quadrata 496×496 più
  chiara (#AAA), autore 38 px, marchio "Universale Economica Feltrinelli" a 15 px.
- **Titoli e autori normalizzati** per tutti i libri, anche quelli già in libreria: niente note tra
  parentesi nel titolo, autore sempre "Nome Cognome". "Calvino, Italo" diventa "Italo Calvino"; se il
  file si chiama "Nome Cognome - Titolo.epub" vale l'ordine del file; altrimenti, se l'ultima parola è
  un nome proprio noto e la prima no ("Camus Albert"), si inverte.
- Tolto il tentativo della v1.0.1 (Home nello standby vero), che non poteva funzionare.

## v1.0.2 · 2026-11-17

- Titoli più puliti: le note tra parentesi alla fine del titolo dell'EPUB vengono tolte, per esempio
  "Così parlò Zarathustra (Piccola biblioteca Adelphi) (Italian Edition)" diventa "Così parlò Zarathustra".

## v1.0.1 · 2026-11-17

- **Il tasto Home risveglia il Kindle** dallo standby, come il tasto di accensione (Simone). Funziona
  finché il Kindle è nello stato "screen saver"; nel sonno profondo il processore è spento e lo
  risveglia solo il tasto di accensione.

## v1.0.0 · 2026-11-17 · "Carbonella"

La prima versione completa: le copertine sono tutte nel formato dello schermo e ogni libro ha la sua.

- **Copertine 600×800 (3:4)**: i sei modelli di Simone (Sellerio, Adelphi, Einaudi, Feltrinelli, Bompiani,
  Mondadori) sono disegnati alla misura dello schermo del Kindle, come i componenti "Copertine 600×800"
  in Figma. In standby la copertina riempie lo schermo 1:1, senza bande ai lati.
  - Il blocco "Illustrazione" segue l'auto layout di Figma: se il titolo va su più righe, l'illustrazione
    si sposta o si accorcia.
- **Home e raccolte nel nuovo formato**: copertine 172×229 (prima 172×249), celle 181×262, la pila delle
  raccolte con copertine 168×224. Come nel frame Home di Figma.
- **Grigi a contrasto costante**: ogni libro sposta tutti i grigi della sua copertina (sfondo, pannelli,
  illustrazione e testo insieme) di 0, 1 o 2 gradini dell'e-ink (17 su 255). Il contrasto tra sfondo e
  testo resta lo stesso. Sellerio scurisce, gli altri schiariscono, Bompiani resta bianco.
- **Illustrazioni generate**: nel rettangolo "Illustrazione" di ogni modello c'è un disegno scelto dal
  titolo e dall'autore, sempre uguale per lo stesso libro. Otto motivi: cerchi, strisce, punti, sole,
  montagne, onde, blocchi, scacchi. Il disegno usa il grigio del rettangolo spostato di 4 gradini,
  l'accento di 8.
- **Disegno più veloce**: dischi e poligoni ora si riempiono riga per riga (stessa qualità, 4×4
  campioni). Una copertina a tutto schermo passa da 2–4 s a 0,2–0,6 s sotto qemu.
- `--tavola FILE`: salva una tavola di prova con 30 copertine generate (modello, motivo e gradino sotto
  ciascuna).

## v0.6.3 · 2026-11-17

- **Nuovo modello di copertina: Mondadori**, disegnato da Simone direttamente a 600×800. Testa con il
  logo tondo e "Oscar / Libri", autore e titolo in Libre Baskerville, illustrazione #666, "MONDADORI" in
  fondo. Ora i modelli sono sei: anche i libri senza editore noto possono ricevere Mondadori, quindi
  alcune copertine cambiano modello.

## v0.6.2 · 2026-11-17

- Pannello delle raccolte (*Aggiungi alla raccolta*): bordo di 1 px #222 intorno, come nel frame di Simone.
- Nuova icona della batteria nell'intestazione: corpo 24×13 con bordo di 2 px e angoli arrotondati, carica 18×7, polo 2×6.

## v0.6.1 · 2026-11-17

- *Standby automatico dopo*: sul Kindle 4 powerd non ha la proprietà `powerButton` che usava la v0.6.0.
  Ora la pressione del tasto di accensione viene simulata con `powerd_test -p`, lo strumento di prova
  di powerd che c'è già sul Kindle.

## v0.6.0 · 2026-11-17

Le modifiche di Simone in Figma e le copertine dai suoi modelli di editori.

- **Copertine**: ogni libro è disegnato con uno dei cinque modelli di Simone (Frame 6 in Figma): Sellerio,
  Adelphi, Einaudi, Feltrinelli, Bompiani, con il suo titolo e il suo autore.
  - Se l'editore scritto nell'EPUB (`dc:publisher`) è uno dei cinque, si usa il suo modello, con il logo
    come in Figma.
  - Altrimenti il modello è scelto da titolo e autore, sempre lo stesso per lo stesso libro, e al posto
    del logo c'è il nome del vero editore (vuoto se l'EPUB non lo dice).
  - Le copertine generate (23 stili) non ci sono più.
  - Nuovi caratteri (SIL OFL, ridotti all'alfabeto latino): Libre Bodoni, Libre Baskerville (normale e
    corsivo), IBM Plex Mono Bold.
  - Il file `dati/libreria.tsv` ha una colonna in più (l'editore): al primo avvio i libri vengono riletti.
- **Crea nuova raccolta**: bordo tratteggiato (6 px pieni, 6 vuoti) nel menu della Home e nel pannello
  delle raccolte.
- **Segnalibro**: nuova linguetta, un angolo piegato in due grigi (#AAA sopra, #CCC sotto).
- **Avviso obiettivo**: il quadratino accanto a "30 min oggi" è nero.
- **Impostazioni, pagina 2**: nuova voce *Standby automatico dopo* (‹ 5 m ›, si sceglie fra 1, 2, 3, 5 e
  10 minuti). Dopo quel tempo senza tasti Carbonella chiede lo standby al Kindle, e compare la copertina.
- **Home**:
  - La selezione è una cornice nera quadrata intorno al libro, e la copertina non si sposta più.
  - Etichetta **NUOVO** nera per i libri mai aperti.
  - Sotto la copertina c'è solo il numero delle pagine, senza "pagine".
- **Lettura**: il numero "12 di 684" è grafite (#222), e la traccia della barra è #999.

## v0.5.3 · 2026-11-17

Piccole modifiche di Simone in Figma ("ho fatto dei minimi cambiamenti aggiorna tutto"). Le ho trovate
confrontando i frame con la copia congelata delle 09:36 nella pagina Evoluzione.

- La barra di avanzamento in lettura (e nel menu di lettura) ora è nera, prima era grafite.
- La schermata Obiettivi non ha più "Pagina 1 di …" in fondo.
- Le copertine della Home hanno cambiato di 1 px in Figma: sono arrotondamenti, non portati.

## v0.5.2 · 2026-11-17

- **Standby di nuovo funzionante**: premendo il tasto di accensione compare la copertina del libro.
  - Il problema: `carbonella.sh` metteva `preventScreenSaver` a 1, e con quello il Kindle ignora il tasto
    di accensione ("Prevent screen saver set. Ignoring power button" in /var/log/messages).
  - Ora resta a 0. Mentre leggi, il lettore rinvia lo standby automatico al massimo una volta al minuto
    (`touchScreenSaverTimeout`).
- Il "watcher" degli eventi di standby legge un evento alla volta, così non resta bloccato nel buffer
  della pipe.
- All'avvio vengono chiusi i watcher rimasti dagli avvii precedenti (ne erano rimasti 8).

## v0.5.1 · 2026-11-17

Simone ha aggiunto una voce al menu della Home mentre installavo la v0.5.0.

- **Menu della Home**: nuova voce *Archivia libro* (›), prima di *Tutte le impostazioni*. Sposta il libro
  con il riquadro nella raccolta "Archivio", creata se non c'è. Il libro lascia la Home ma resta sul
  Kindle e si riprende con *Aggiungi alla raccolta*.
- *Salva come finito* ora ha la freccia (›) invece del +, come nel frame.

## v0.5.0 · 2026-11-17 · "Obiettivi"

Simone ha migliorato i frame in Figma ("ho migliorato tutto, aggiorna ora"). Riportati parola per parola.

- **Nuova schermata Obiettivi** (frame "06 · Obiettivi"), da Impostazioni → *Guarda gli obiettivi*:
  - minuti letti oggi, barra verso l'obiettivo, "mancano N min";
  - giorni di fila con l'obiettivo raggiunto, record, minuti della settimana;
  - calendario del mese: nero = raggiunto, grigio = letto meno, riquadro = oggi (si riempie dal basso);
  - libri finiti quest'anno su quelli da leggere, "in linea" o "in ritardo", barra;
  - *Imposta*: Obiettivo giornaliero e Libri da leggere nell'anno, con sinistra/destra.
- **Lettura**: quando l'obiettivo del giorno è raggiunto, in alto al centro compare "■ 30 min oggi"
  (frame "02 · Lettura · obiettivo raggiunto").
- **Menu della Home**: nuovo ordine, *Crea nuova raccolta* in cima.
- **Aggiungi alla raccolta**: ora è un piccolo pannello al centro, sopra la Home sbiadita (frame
  "00 Home Menù Raccolta"), con *Crea nuova raccolta* e l'elenco delle raccolte.
  "Nessuna raccolta" non c'è più, perché non è nel design.
- **Impostazioni**:
  - pagina 1: *Guarda gli obiettivi*, *Obiettivo giornaliero*, *Libri da leggere nell'anno*, poi Aspetto;
  - i valori sono tutti "‹ valore ›";
  - interlinea scritta come "1,5 pt";
  - tolta la riga *Refresh completo*, che non è più nel frame (la chiave `lampeggio_ogni` resta nel file
    di configurazione);
  - nell'intestazione non ci sono più i minuti di oggi, come nel frame.

## v0.4.1 · 2026-11-17

Simone ha cambiato il menu della Home in Figma mentre preparavo la v0.4.0: ora è come il nuovo frame.

- **Menu della Home**: Ordina per ‹ Più recente ›, Obbiettivo giornaliero ‹ 30 m › (si cambiano con
  sinistra/destra), Crea nuova raccolta, Aggiungi alla raccolta, Salva come finito, Tutte le impostazioni.
  - *Aggiungi alla raccolta* e *Salva come finito* valgono per il libro con il riquadro nella Home.
  - Tolte "Sposta libri" e "Aggiungi libro da leggere" (non sono più nel design).
- Dimensione carattere nel menu di lettura sempre come "‹ 20 pt ›", come nel frame.
- Nel simulatore la batteria è al 100%, come nei frame aggiornati.

## v0.4.0 · 2026-11-17 · "I menu di Figma"

Simone: *"perché se in Figma il menù ha delle scritte tu le devi cambiare"*. Da ora i testi e l'ordine
delle voci sono esattamente quelli dei frame Figma, parola per parola.

- **Menu della Home** (come "00 Home Menù"): Ordina per, Obbiettivo giornaliero, Crea nuova raccolta,
  Sposta libri, Aggiungi libro da leggere, Impostazioni.
  - *Crea nuova raccolta*: il nome si scrive con la tastiera sullo schermo; la raccolta compare nella
    Home anche vuota.
  - *Sposta libri*: scegli il libro, poi la raccolta (o "Nessuna raccolta", o una nuova). La posizione
    di lettura segue il libro.
  - *Aggiungi libro da leggere*: tra i libri non ancora iniziati, segna quelli da leggere; nella Home
    sotto la copertina compare "Da leggere".
- **Menu di lettura** (come "02 · Lettura Menù"): Aggiungi segnalibro, Cerca nel libro, Dimensione
  carattere, Vai a pagina… (con "pag. 12 di 684"), Segnalibri (con il numero), Indice.
  - *Segnalibro*: l'angolo piegato in alto a destra, come in "02 · Lettura Segnalibro". Sulla stessa
    pagina, "Aggiungi segnalibro" lo toglie.
  - *Cerca nel libro*: tastiera sullo schermo, poi l'elenco dei punti trovati con la pagina.
  - *Vai a pagina…*: il numero si cambia con le frecce (1 o 10 pagine) e con i tasti laterali (100).
- **Tastiera sullo schermo** per il 5-way: lettere, accentate, punteggiatura, Spazio, Cancella, Fatto.
- **Impostazioni**: testi come nei frame (anche "Obbiettivo giornaliero", "Torna al kindle"); tolte le
  voci che avevo aggiunto io (Prova dei tasti, Aggiorna l'elenco dei libri).
- Tolte dai menu le voci che non sono in Figma: Pulisci lo schermo, Torna alla Home e Torna al Kindle
  (restano il tasto Home e "Torna al kindle" nelle Impostazioni).

## v0.3.1 · 2026-11-17

- **La Home compare subito**: con alcune copertine (lo stile "Zigzag") il primo disegno della Home
  richiedeva circa 7 secondi sul Kindle. Le linee a zigzag ora si disegnano un tratto alla volta:
  stesso risultato, circa 12 volte più veloce.
- Pagina 2 delle Impostazioni come il frame Figma (gruppo Sistema) e "1 pagina" al singolare.

## v0.3.0 · 2026-11-17 · "Appunti di Simone"

- **Sfondo bianco puro** ovunque (prima era il grigio "Carta" #EEE): sull'e-ink il bianco appare
  comunque un po' grigio, ma il contrasto è il massimo possibile.
- **Il menu di lettura si apre sopra la pagina**: il testo resta visibile sopra al pannello, con il
  titolo del libro in alto. Cambiando la dimensione del carattere si vede subito la pagina nuova.
- **Pagina Impostazioni** come nel frame Figma "04 · Impostazioni", dalla Home e dal menu di lettura:
  - *Lettura*: obiettivo giornaliero, libri da leggere quest'anno;
  - *Aspetto*: carattere (Literata), dimensione, interlinea (1,3–1,8), margini (stretti, medi, larghi),
    refresh completo (ogni 1–20 pagine), visualizzazione (copertine);
  - pagina 2 (*Sistema*): nome dispositivo, Wi-Fi acceso/spento, data e ora, informazioni, torna al Kindle;
    *Strumenti*: prova dei tasti, aggiorna l'elenco dei libri.
  Su/giù per scegliere, centro o destra per il valore successivo, sinistra per il precedente,
  Indietro per uscire. Tutto viene salvato in `dati/preferenze.conf`.
- Il menu della Home ha la voce "Impostazioni"; le altre voci restano.

## v0.2.0 · 2026-11-17 · "Come in Figma"

Tutte le schermate rifatte dal design Figma, con le stesse misure, gli stessi font e gli stessi grigi.

- **Home a copertine**: 3 colonne con la terza riga tagliata a metà, si scorre per righe. Ogni libro ha
  una copertina generata (23 stili del design, sempre la stessa per lo stesso libro), con percentuale e pagine.
- **Raccolte**: i libri finiti stanno nella pila "Libri letti"; ogni sottocartella di `documents`
  diventa una pila con il suo nome.
- **Intestazione**: nome del Kindle (`nome` nelle impostazioni), minuti letti oggi rispetto
  all'obiettivo, ora e batteria.
- **Menu a pannello** dal basso, nella Home (ordine, obiettivo giornaliero, aggiorna, torna al Kindle)
  e nella lettura (indice, dimensione carattere con ‹ ›, pulizia schermo, Home, Kindle).
- **Pagina di lettura** come nel design: margini 48, interlinea 1,5, in basso "12 di 684" e la barra
  di avanzamento del libro.
- **Standby**: quando il Kindle va in standby, la copertina del libro a schermo intero; al risveglio
  si torna alla stessa pagina.
- Font nuovi: IBM Plex Mono, IBM Plex Sans Medium, Literata SemiBold (SIL OFL).
- `make prova` usa una libreria finta con i libri del design, per confrontare le schermate con Figma;
  `carbonella --copertine` mostra i 23 stili.

## v0.1.1 · 2026-11-16

Correzioni per il primo avvio sul Kindle vero (da KUAL Carbonella non si apriva).

- **Causa trovata**: il BusyBox del K4 (1.7.2) non ha `nohup`, quindi lo script di KUAL falliva subito
  senza lasciare traccia. Ora l'avvio usa `setsid` se c'è, altrimenti un metodo che funziona con la sola shell.
- L'avvio si stacca da KUAL e lo script ignora i segnali mandati
  quando si ferma l'interfaccia Amazon: prima poteva venire chiuso insieme a KUAL.
- Prima di fermare l'interfaccia Amazon controlla che il lettore parta davvero su questo Kindle
  (`carbonella --versione`): se no, non tocca niente e scrive l'errore nel registro.
- Ogni pressione di "Apri Carbonella" lascia una riga in `carbonella/avvio.log`; il registro
  `carbonella.log` ora ha l'ora di ogni passo.
- Nuovo `make diagnosi` (`strumenti/diagnosi-kindle.sh`): raccoglie in un file tutto quello che serve per capire un problema.
- La riga in basso mostra il capitolo giusto anche quando più capitoli stanno nello stesso file.

## v0.1.0 · 2026-11-16 · "Prima brace"

Prima versione da installare e provare sul Kindle 4.

**Cosa fa**

- **Libreria**: elenco dei libri `.epub` e `.txt` nella cartella `documents` (anche nelle sottocartelle),
  con titolo, autore e percentuale letta; in cima quelli letti di recente.
- **Lettura EPUB e TXT** con un motore scritto da noi: capitoli, titoli, corsivo e grassetto,
  interruzioni di scena, indice del libro.
- **Impaginazione da libro**: testo giustificato, rientro della prima riga, **sillabazione italiana**
  (va a capo dividendo le parole in sillabe), un titolo non resta mai da solo in fondo alla pagina.
- **Font Literata** (pensato per leggere sugli schermi), 7 dimensioni da 14 a 28 px, 18 px predefinita.
- **Riprende dove avevi lasciato**: posizione salvata ogni 5 pagine e all'uscita.
- **Menu di lettura**: indice, testo più grande/più piccolo, pulizia dello schermo, libreria, ritorno al Kindle.
- **Schermo e-ink**: aggiornamento veloce a ogni pagina e "lampeggio" di pulizia ogni 6 pagine.
- **Convive con il Kindle originale**: si apre da KUAL, ferma l'interfaccia Amazon mentre leggi e la fa
  ripartire quando esci (anche se Carbonella si blocca). Dopo 20 minuti senza toccare tasti torna al
  Kindle da sola, così il Kindle può andare in standby.
- **Registro delle letture** (`dati/letture.tsv`): inizio, fine e pagine di ogni sessione, base per la
  futura schermata *Obiettivi*.
- **Prova dei tasti** dal menu KUAL, per controllare che ogni tasto faccia la cosa giusta.

**Limiti noti**

- Le immagini dentro gli EPUB non vengono mostrate (le pagine di sola immagine si saltano).
- Niente copertine né griglia a 3 colonne: la libreria è un elenco. Il design di Figma arriva nelle
  prossime versioni.
- I libri con DRM di Amazon (`.azw`, `.kfx`) non si possono aprire: servono EPUB senza DRM.
- I numeri di pagina sono quelli di Carbonella (per capitolo), non ancora quelli dell'edizione cartacea.
- Da verificare sul Kindle vero: codici dei tasti, lampeggio di pulizia, comportamento del tasto di
  accensione mentre Carbonella è aperta.
