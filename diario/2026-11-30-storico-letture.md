# Storico dei libri letti (30 nov 2026, back end)

**Richiesta di Simone (11:50 UTC):** "Dobbiamo aggiungere tutto lo storico dei miei libri letti ti devo
passare l'archivio e li carico in epub".

## Dove va

`/mnt/us/carbonella/dati/storico.tsv`, un file di testo come gli altri dati. Una riga per libro letto:

```
titolo <TAB> autore <TAB> editore <TAB> finito il <TAB> pagine <TAB> voto <TAB> ISBN
```

- *finito il*: `AAAA-MM-GG`, oppure solo `AAAA-MM` o `AAAA` se il giorno non si sa.
- *pagine*: dell'edizione di carta, se l'archivio le ha. *voto*: da 0 a 5. Tutto tranne titolo può mancare.
- Il titolo viene pulito come gli altri (via le note tra parentesi in fondo) e l'autore diventa sempre
  "Nome Cognome" ("Nietzsche, Friedrich" → "Friedrich Nietzsche").

Il file lo prepara il back end dall'archivio di Simone (formato ancora da vedere).

## Come si collega agli EPUB

All'avvio Carbonella legge lo storico e cerca ogni libro tra gli EPUB sul Kindle per titolo e autore
(maiuscole, accenti e punteggiatura non contano), come per le pagine di carta.

- **EPUB caricato e mai aperto in Carbonella**: diventa letto (100%) con la data dello storico, quindi va
  in "Libri letti" e conta negli Obiettivi del suo anno. La copertina viene dal modello del suo editore.
- **EPUB già aperto in Carbonella**: resta com'è (non si cancella una lettura in corso).
- **Pagine**: se il libro non ha già le pagine di carta, prende quelle dello storico.
- **Libri dello storico senza EPUB**: Simone ha scelto (30 nov) di vederli in "Libri letti" con la
  copertina del modello editore, non apribili, ma contati negli Obiettivi. Il front end li mostra come
  voci senza file (commit 22d3842), il design ha disegnato cornice tratteggiata e scheda
  (`diario/2026-12-01-libri-letti-non-sul-kindle.md`).

## Prove

Storico di prova con date intere e parziali, autore "Cognome, Nome", titolo con "(Adelphi)", una riga
vuota e una rotta: tre libri letti, due collegati agli EPUB e passati a 100% con la data giusta, uno
senza EPUB, righe rotte saltate. AddressSanitizer pulito.

## 1 dicembre: l'archivio di Simone

Simone ha incollato in chat il suo elenco dei libri letti dal 2021 al 2026. È diventato
`storico/storico.tsv` (65 libri), da copiare sul Kindle in `/mnt/us/carbonella/dati/storico.tsv`.

- **Date**: 20 libri hanno il giorno; gli altri 45 hanno solo l'anno ("data non specificata"), quindi
  contano nel loro anno e nella pila stanno sotto quelli con il giorno.
- **Autori e titoli invertiti**: "Il ragazzo dagli occhi neri — Mancinelli" è diventato titolo
  "Il ragazzo dagli occhi neri", autore "Mancinelli".
- **Correzione**: "Massimo Massarenti" è diventato "Armando Massarenti", autore di *Istruzioni per
  rendersi felici* (Guanda).
- **Solo cognome**: Ottaviano (*Coco Chanel*), Mancinelli, Porcedda (*Il cavaliere nero*): restano così
  finché Simone non dà il nome.
- **Editore, pagine, voto**: l'archivio non li ha, restano vuoti. Senza editore la copertina usa un
  modello fisso scelto da titolo e autore (sempre lo stesso per lo stesso libro).
- **EPUB**: nessuno dei libri ora sul Kindle è nello storico. Quando Simone carica un EPUB, si collega
  da solo per titolo e autore.

Prova: il file letto dal codice vero di `library.c` dà 65 libri, date giuste (anno = 1 gennaio di
quell'anno), nessuna riga persa, AddressSanitizer pulito.

### Aggiornamento: date esatte da Apple Books

Poco dopo Simone ha mandato 16 screenshot della sezione "Finished" di Apple Books. Lo storico ora ha
**71 libri, tutti con il giorno esatto** di fine lettura.

- **Voti**: 8 libri hanno le stelle (Le intermittenze della morte 4, Diario di un seduttore 5, La scatola
  dei ricordi 5, In vino veritas 5, Fattoria degli animali 4, Istruzioni per rendersi felici 4, Origine
  della disuguaglianza 4, Cosa faresti se 5).
- **Nomi completi**: Giulia Ottaviano, Laura Mancinelli, Carlo Porcedda, Mariachiara Marsella (non
  Francesco). Massarenti è confermato Armando.
- **Libri nuovi del 2026**: La morte della Pizia, 1984, La vita davanti a sé, Se i gatti scomparissero
  dal mondo, Il nostro bisogno di consolazione, La nausea.
- **Titoli**: presi da Apple Books e ripuliti (senza editore, parentesi, sottotitoli, anno), perché gli
  EPUB che Simone caricherà avranno quei titoli: "Ricordi dal sottosuolo" (non "Memorie"), "Fattoria
  degli animali", "Il linguaggio dell'arte romana", "Il cavaliere nero", "Maledetti architetti".
- **Editore**: compilato solo dove si legge sulla copertina (Adelphi, Einaudi, Feltrinelli, Mondadori,
  Bompiani), così la copertina usa il modello giusto. Gli altri restano vuoti.
- **Escluso**: Storia moderna di Carlo Capra, che in Apple Books non è segnato come finito.
