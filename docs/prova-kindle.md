# Prova sul Kindle vero (per Simone)

Cosa non è stato visto su uno schermo vero: il codice compila (`make`, ARM, senza warning); i menu di voto e
Consigli sono stati visti nel simulatore compilato sul Mac. Spunta ogni riga; se qualcosa non va, `make log` mostra il registro.

Prima: `make installa` (o `sh strumenti/installa-usb.sh`), poi apri Brace da KUAL.

## Prima di tutto: è il build giusto?
- [ ] Apri il menu della Home: in fondo deve esserci **Brace 1.2.1**. Se dice 1.2.0 sul Kindle c'è ancora il
  build vecchio: rifai `make installa` (o `make dist` + `sh strumenti/installa-usb.sh`) e riavvia Brace da KUAL.

## Voto a stelle (1.2.1: solo cinque stelle)
- [ ] Apri un libro, menu di lettura: la riga **Voto** mostra **cinque stelle disegnate** a destra, senza "‹ ›" e senza testo.
- [ ] Destra o sinistra sulla riga Voto: il menu si chiude e le stelle compaiono **in sovrimpressione sopra il testo**, in una scheda piccola al centro della pagina; il testo del libro resta visibile attorno. Il primo tasto ha già cambiato mezza stella.
- [ ] Nella scheda: destra riempie mezza stella alla volta (½, 1, 1½ … 5), sinistra toglie mezza stella; a zero restano cinque stelle vuote, a 5 resta 5. Nessun cursore.
- [ ] Centro sulla riga Voto: apre la stessa scheda senza cambiare il voto. Centro, Indietro o Menu nella scheda: si torna a leggere la stessa pagina.
- [ ] Colori della scheda: carta e grigi, niente bianco o nero pieni (bordo sottile grafite, stelle inchiostro #1A1A1A).
- [ ] Metti **3 stelle e mezza**, esci dal libro, riapri il menu: le stelle sono ancora 3 e mezza.
- [ ] **Esci e rientra da KUAL**: il voto c'è ancora. Poi `make log`: ci sono righe `rating: <titolo> / <autore> = 7 half stars in /mnt/us/carbonella/dati/voti.tsv`.
- [ ] Sul Mac: `make dati-scarica`, poi `dati/voti.tsv` ha la riga `titolo<TAB>autore<TAB>7`.
- [ ] Se compare **"Voto non salvato"**: il Kindle non riesce a scrivere su `dati/` (disco in sola lettura, collegato via USB?). Manda `make log`.
- [ ] Home: riquadro su un libro, tasto menu, riga **Voto**: le stesse cinque stelle per il libro scelto.
- [ ] Home senza libro scelto (su una raccolta): la riga Voto dice "Scegli un libro" e toccandola "Scegli prima un libro".
- [ ] Un libro letto che non è sul Kindle (cornice tratteggiata, Libri letti): centro apre la scheda con le stelle, la mezza stella è metà piena; dal menu si può cambiare il voto.
- [ ] `storico.tsv` non cambia (guarda la data del file).

## Scrivania e libri letti
- [ ] Sulla Home ci sono "Libreria" e fino a 5 libri della scrivania, sotto "Libri letti" con l'ultimo anno.
- [ ] Giù dall'ultima riga dei libri: si entra nei libri letti per anno; su dalla prima riga si torna alla Home.
- [ ] Metti 5 libri sulla scrivania: al sesto dice "La scrivania è piena: togli prima un libro."

## Consigli
- [ ] Sul Mac: `make dati-scarica`, `make consigli`, `make consigli-invia` (o USB: `sh strumenti/installa-usb.sh`).
- [ ] Menu della Home: **Consigli** è la **prima riga**, in una sezione sua (una riga sottile la separa da Voto, scrivania, finito, raccolta, archivio; Impostazioni in fondo), su ogni Home (scrivania, Libreria, Libri letti). Centro: 5 libri con titolo, autore e motivo sotto; il motivo sta in due righe.
- [ ] Su/giù cambia riga; centro su un libro che è sul Kindle lo apre; su uno che non c'è dice "Non è sul Kindle".
- [ ] Senza il file (`dati/consigli.tsv` tolto dal Kindle): "Nessun consiglio" e l'invito a lanciare `strumenti/consigli.py`.
- [ ] Il Kindle non accende il Wi-Fi e non scalda per i Consigli.

## Copertine originali
- [ ] Sul Mac: `python3 strumenti/copertine_kindle.py`, poi copia la cartella `~/carbonella-prove/copertine-kindle` in `/mnt/us/carbonella/copertine/` (file `.g4` altezza 320 e `.m4` altezza 216; 8 byte di intestazione con larghezza e altezza reali, poi 4 bit per pixel). Prima fai un backup di `/mnt/us/carbonella/copertine/`: il vecchio formato non si legge più, le copertine vanno rigenerate tutte.
- [ ] Home e Letti: i libri con il file mostrano la copertina originale in grigi; gli altri restano con la copertina disegnata. Standby e scheda del libro: copertina originale a tutto schermo/grande.
- [ ] Togli un `.g4` o accorcialo di un byte: quel libro torna alla copertina disegnata, senza errori né riavvii.

## Consigli e spunta (Brace, passo 1)
- [ ] Menu del libro: non c'è più "Consigli". Libreria > Libreria Kindle: in alto la sezione "Consigli" con le copertine di `dati/consigli.tsv` (solo libri già sul Kindle e non letti); centro apre il libro. Senza il file la sezione non compare.
- [ ] I libri dello storico hanno una piccola spunta nell'angolo in alto a destra della copertina; gli altri no.

## Consigli e spunta (Brace, passo 1)
- [ ] Menu del libro: non c'è più "Consigli". Libreria > Libreria Kindle: in alto la sezione "Consigli" con le copertine di `dati/consigli.tsv` (solo libri già sul Kindle e non letti); centro apre il libro. Senza il file la sezione non compare.
- [ ] I libri dello storico hanno una piccola spunta nell'angolo in alto a destra della copertina; gli altri no.

## Libreria: titolo, autore, copertina intera (Brace, passo 2)
- [ ] Libreria > Libreria Kindle: sotto ogni copertina il titolo (max 2 righe, "..." se lungo) e sotto l'autore in piccolo grigio; le colonne sono quelle di prima.
- [ ] Ogni copertina è intera (nessun taglio), in proporzione, in basso a sinistra del riquadro, con un bordino grigio sottile visibile anche sulle copertine chiare.

## Libreria: barra in basso e 3 colonne (Brace, passo 3)
- [ ] Libreria > Libreria Kindle: 4 colonne di copertine. Nessuna barra in basso. Ogni copertina (disegnata da Brace, le originali non si usano più) è alta uguale, larga 3:4, centrata nella cella, mai tagliata, con il bordino grigio; titoli, autori, intestazione e sezioni sono nero puro; testi e fasce scure delle copertine sono nero vero, uguali per ogni libro dello stesso editore.

## Modifica autore e titolo (Brace, passo 4)
- [ ] Libreria > Menu su un libro > "Modifica autore e titolo": scrivi il titolo, "Avanti", scrivi l'autore, "Fatto": barra e griglia mostrano i nuovi dati, `dati/metadati.tsv` ha la riga e c'è la copia `.bak` del giorno; "Ripristina autore e titolo" riporta i dati dell'EPUB e lascia la riga vuota nel file.
- [ ] Dopo la correzione di un libro che aveva un voto (e magari era sulla scrivania): il voto e la scrivania sono ancora quelli di prima; cambia il voto e `dati/voti.tsv` ha una riga nuova col percorso in fondo, mentre la riga vecchia col titolo originale resta.

- [ ] Libri letti: stessa griglia della Libreria (4 colonne, stessa cella, stesso bordino, stessa spunta, titolo sotto e il giorno di fine come riga piccola); 8 libri per pagina, giù dall'ultima riga si passa alla pagina dopo.
