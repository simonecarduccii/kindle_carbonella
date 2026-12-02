# 2 dicembre 2026 · Libreria completa, scrivania, ordine per cognome (back end)

Simone: "ora vorrei che la mia libreria sia tutta sul kindle, e che ci sia un modo per selezionare
cinque o sei libri disponibili sulla home [...]. La libreria deve avere libri più piccoli ordinati per
cognome autore. La sezione libri letti si sposta sulla home (scrivania) [...]".

La parte di schermo (Home come scrivania, libreria con copertine piccole, Libri letti divisi per mese e
anno con la data di fine) è del design e del front end. Il back end prepara i dati e lo strumento per
copiare i libri.

## Tutta la libreria sul Kindle: `strumenti/libreria-apple-books.sh`

I libri di Simone stanno in Apple Books sul Mac. Apple Books li tiene come **cartelle** che finiscono
in `.epub`, non come file: il Kindle non le sa aprire. Lo script, da lanciare sul Mac:

- cerca i libri in iCloud (`~/Library/Mobile Documents/iCloud~com~apple~iBooks/Documents`) e in locale
  (`~/Library/Containers/com.apple.BKAgentService/Data/Documents/iBooks/Books`);
- rifà ogni cartella un EPUB vero (zip con `mimetype` primo e non compresso), chiamato
  "Nome Cognome - Titolo.epub" dai metadati;
- salta i libri comprati su Apple Books, protetti da DRM (`META-INF/sinf.xml`), e li elenca;
- con `--kindle` copia via `ssh kindle` in `/mnt/us/documents` solo quelli che mancano, e dice lo spazio
  libero.

Lo lancia il front end sul Mac di Simone (solo il front end installa sul Kindle). Quando i libri
arrivano, quelli dello storico si collegano da soli per titolo e autore.

Prova nel cloud con una finta libreria Apple Books: una cartella diventa
"Carlo Collodi - Le avventure di Pinocchio.epub" valido (zip integro, `mimetype` primo e non compresso),
un file .epub viene copiato così com'è, un libro con `sinf.xml` viene saltato ed elencato, la seconda
volta non rifà niente.

## Ordine per cognome: `author_sort_key()`

Oggi "Ordina per autore" ordinava per nome ("Alessandro…", "Andrea…"). La nuova funzione dà una chiave
cognome, nome, titolo, senza accenti e in minuscolo:

| Autore | Chiave |
| --- | --- |
| Andrea De Carlo | `decarlo andrea …` |
| Alessandro D'Avenia | `davenia alessandro …` |
| J.D. Salinger | `salinger j d …` |
| Simone de Beauvoir | `debeauvoir simone …` |
| Fëdor Dostoevskij | `dostoevskij fedor …` |

Le particelle (de, di, da, del, della, van, von, le, la…) prima del cognome restano col cognome.

## Scrivania: `dati/scrivania.tsv`

I 5–6 libri in evidenza sulla Home. Una riga per libro, titolo e autore, nell'ordine scelto (al
massimo `DESK_MAX` = 5, come nel design). Il libro si riconosce da titolo e autore, quindi resta sulla scrivania anche
se cambia raccolta. All'avvio `library_scan()` riempie `LibEntry.desk` (1..6, 0 = no).

- `desk_set(lib, dati, libro, 1/0)`: mette il libro all'ultimo posto o lo toglie; -1 se è già piena.
- `desk_move(lib, dati, libro, posto)`: lo sposta, gli altri scorrono.
- `desk_count(lib)`.

Un libro tolto dal Kindle esce dalla scrivania al salvataggio successivo.

Prova (AddressSanitizer e UBSan puliti): scrivania con due libri presenti e uno che non esiste, poi
aggiungi, sposta al primo posto, togli, aggiungi: file e posti giusti.

## Libri cartacei: `dati/cartacei.tsv`

Simone: "mi piacerebbe tenere una sezione con tutti i libri veri che ho in cartaceo, la teniamo da
compilare [...] poi una sezione con la libreria del kindle in cui metto i libri epub". La Libreria
Kindle sono gli EPUB in `/mnt/us/documents` (ci arrivano anche quelli di Ricevi libri). I cartacei
sono un elenco senza file, da compilare piano piano.

- File: `dati/cartacei.tsv`, una riga per libro: titolo, autore, editore, pagine, ISBN, dove (scaffale).
  Serve solo il titolo. Se il file non c'è, la sezione è vuota.
- `Library.paper` / `npaper`, ordinati per cognome (`author_sort_key`). Se l'EPUB dello stesso libro è
  sul Kindle, `book` punta a lui e le pagine del cartaceo diventano le sue pagine di carta.
- `paper_add(lib, dati, titolo, autore, editore, pagine)` e `paper_remove(lib, dati, indice)`.

Prova (AddressSanitizer e UBSan puliti): righe complete, incomplete, vuote e con "Cognome, Nome";
due libri collegati agli EPUB; aggiunta con un tab nel titolo (diventa spazio), aggiunta senza titolo
rifiutata, rimozione e indice sbagliato.

## Primo giro sul Kindle e nomi per FAT

Il front end ha copiato 192 EPUB da Apple Books (198 in tutto sul Kindle, circa 784 MB liberi, nessun
DRM). Uno non è passato: "Ettore Sottsass - Di chi sono le case vuote?.epub", perché il disco del
Kindle è FAT e non accetta `? : * " < > | \` nei nomi. Ora lo script li toglie dal nome del file (i
due punti diventano un trattino). Il titolo mostrato da Carbonella viene dall'EPUB, quindi il "?" resta.
