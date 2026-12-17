# Pannello Brace: contratto dati del backend (tappa 1)

Stato: **approvato e implementato** in `server.py` (porta, raccolte, letti, fallback backup e cartella libri assente confermati).
Tutti i dati negli esempi sono **finti**.

## Principi

- Python 3, **solo libreria standard**, come il Running Coach (`ThreadingHTTPServer`, `Cache-Control: no-store`, controllo dell'header `Host`).
- **Sola lettura.** Il servizio accetta solo `GET` (altri metodi: `405`). Non scrive su `dati/`, su `~/backup-kindle` né altrove.
- **Mai verso il Kindle (rotte della tappa 1):** nessun SSH, nessuna connessione a `192.168.15.244` o simili. Uniche eccezioni, in sola lettura: `GET /api/kindle` e `POST /api/backup-ora` (sotto).
- **Libri nuovi:** solo l'elenco dei nomi in `~/Libri-Kindle` (`os.scandir`): i file non vengono aperti, letti né toccati.
- **Dati personali mai nel git:** `dati/` è già in `.gitignore`; i test usano solo dati finti in cartelle temporanee.

## Indirizzo

- `http://127.0.0.1:8770` (solo loopback, mai `0.0.0.0`). Porta configurabile con `CARBONELLA_PORT`.
- Header `Host` ammessi: `127.0.0.1:8770`, `localhost:8770`; altrimenti `403`.
- Risposte: `application/json; charset=utf-8`, UTF-8, `Cache-Control: no-store`.

## File statici (stessa origine, niente CORS)

- `GET /` serve `static/index.html`; `GET /static/<percorso>` serve `static/<percorso>` (cartella `static/` del repo, override `CARBONELLA_STATIC`).
- Nessun header CORS: il pannello e le API stanno sulla stessa origine `127.0.0.1:8770`.
- Risposte con `Cache-Control: no-store`, `X-Content-Type-Options: nosniff`, `Content-Type` dall'estensione.
- **Protezioni:** il percorso richiesto viene decodificato e rifiutato se contiene `..`, `\\` o NUL; poi si risolve (symlink compresi) e deve restare dentro `static/`. Un symlink che punta fuori da `static/` risponde `404`. Cartelle, file mancanti e percorsi respinti: `404` JSON `non_trovato`.
- Solo `GET` anche qui (altri metodi `405`); controllo `Host` come per le API.

## Fonti (lette in sola lettura)

| Variabile | Default | Contenuto |
|---|---|---|
| `CARBONELLA_DATI` | `<repo>/dati` | `libreria.tsv`, `letture.tsv`, `posizioni.tsv`, `storico.tsv`, `voti.tsv`, `consigli.tsv` |
| `CARBONELLA_BACKUP` | `~/backup-kindle` | cartelle `carbonella-AAAAMMGG-HHMM/carbonella/dati/` (stesso formato) e `sistema-…` |
| `CARBONELLA_LIBRI` | `~/Libri-Kindle` | cartella dei libri nuovi, solo elenco; per `GET /api/copertina` anche gli EPUB, aperti in sola lettura |
| `CARBONELLA_CACHE_COPERTINE` | `~/Library/Caches/Carbonella/copertine` | cache delle copertine estratte (fuori dal repo) |

Se un file in `dati/` manca, si usa lo stesso file dell'ultimo backup `carbonella-*` (il campo `fonte` lo dice).
Se non c'è in nessuno dei due posti, la lista è vuota e compare un avviso in `avvisi`.

Formati TSV (da `src/library.c`; righe che iniziano con `#` ignorate, righe malformate saltate e contate in `avvisi`):

- `libreria.tsv`: `percorso, dimensione, mtime, titolo, autore, byte_testo, editore, pagine_stampa`
- `posizioni.tsv`: `percorso, spine, pos, percentuale, ultima_lettura(epoch), pagine`
- `letture.tsv`: `inizio(epoch), fine(epoch), pagine, percorso`
- `storico.tsv`: `titolo, autore, editore, finito_il(AAAA-MM-GG|AAAA-MM|AAAA), pagine, voto(0-5), isbn`
- `voti.tsv`: `titolo, autore, voto(mezzi punti 0..10)`; vince sul voto dello storico (×2).

**Raccolte:** sono le sotto-cartelle di `/mnt/us/documents/` nel percorso del libro
(`/mnt/us/documents/Filosofia/x.epub` → raccolta `Filosofia`); libro nella radice → `raccolta: null`.
Le raccolte vuote note al motore (`elenco_raccolte.tsv`, un nome per riga, file facoltativo) compaiono in `raccolte` con `libri: 0`.

## Endpoint

### `GET /api/stato`

Stato del servizio e dei dati. Contatta il Kindle solo con un ping (sola lettura, mai SSH): `kindle.raggiungibile` è `true` se risponde; altrimenti è `false` e `kindle.motivo` lo spiega (`null` se raggiungibile), e l'età dei dati si legge dagli ultimi file/backup.

```json
{
  "servizio": {"nome": "carbonella-pannello", "versione": "0.1", "sola_lettura": true, "ora": "2026-12-09T14:30:00+01:00"},
  "kindle": {
    "raggiungibile": false,
    "motivo": "Il Kindle non risponde al ping: il pannello mostra gli ultimi dati salvati sul Mac.",
    "ultimo_backup": "2026-12-09T12:41:00+01:00"
  },
  "dati": {
    "fonte": "dati",
    "aggiornati_il": "2026-12-09T12:41:00+01:00",
    "libri_in_libreria": 3,
    "libri_letti": 2,
    "libri_nuovi_da_caricare": 2
  },
  "avvisi": []
}
```

`dati.fonte`: `"dati"` | `"backup"` | `"assente"`. `aggiornati_il` = mtime più recente dei file usati (`null` se assenti).

### `GET /api/libreria`

Libri presenti sul Kindle secondo l'ultima copia dei dati, con posizione di lettura. Ordine: ultima lettura decrescente, poi titolo.

```json
{
  "fonte": "dati",
  "totale": 2,
  "libri": [
    {
      "id": "a1b2c3d4e5f6",
      "titolo": "Il Libro di Prova",
      "autore": "Anna Finta",
      "editore": "Edizioni Esempio",
      "raccolta": "Filosofia",
      "percorso": "/mnt/us/documents/Filosofia/prova.epub",
      "pagine": 210,
      "percentuale": 35,
      "ultima_lettura": "2026-12-08T21:10:00+01:00",
      "stato": "in_lettura"
    },
    {
      "id": "0f9e8d7c6b5a",
      "titolo": "Appunti Finti",
      "autore": "",
      "editore": "",
      "raccolta": null,
      "percorso": "/mnt/us/documents/appunti.txt",
      "pagine": null,
      "percentuale": 0,
      "ultima_lettura": null,
      "stato": "non_iniziato"
    }
  ],
  "raccolte": [{"nome": "Filosofia", "libri": 1}],
  "avvisi": []
}
```

- `id`: primi 12 caratteri esadecimali di `sha1(percorso)`; stabile e senza dati personali.
- `stato`: `non_iniziato` (0%), `in_lettura` (1–99%), `finito` (100%).
- `autore`/`editore` vuoti: stringa vuota. `pagine`, `ultima_lettura` assenti: `null`.

### `GET /api/letti`

Libri letti: lo `storico.tsv`, con voto da `voti.tsv` se c'è. Ordine: data di fine decrescente.
Parametri opzionali: `?anno=2026`.

```json
{
  "totale": 2,
  "libri": [
    {"titolo": "Il Libro di Prova", "autore": "Anna Finta", "editore": "Edizioni Esempio",
     "finito_il": "2026-11-16", "precisione": "giorno", "pagine": 210, "voto": 4.5, "isbn": null},
    {"titolo": "Romanzo Inventato", "autore": "Bruno Immaginario", "editore": "",
     "finito_il": "2026-08", "precisione": "mese", "pagine": null, "voto": null, "isbn": null}
  ],
  "per_anno": {"2026": 2},
  "avvisi": []
}
```

- `precisione`: `giorno` | `mese` | `anno` (dal formato di `finito_il`; data assente: `null`).
- `voto`: da 0 a 5 a mezzi punti (`voti.tsv` ÷ 2, oppure stelle dello storico); `null` se manca.
- Associazione voto ↔ libro: titolo + autore, confronto senza maiuscole.

### `GET /api/nuovi`

Solo l'**elenco dei nomi** dei file in `CARBONELLA_LIBRI` (non ricorsivo, niente file nascosti). Nessuna apertura, lettura del contenuto o metadato del libro.

```json
{
  "cartella_presente": true,
  "totale": 2,
  "file": [
    {"nome": "libro-nuovo-uno.epub", "estensione": "epub", "byte": 482113, "modificato": "2026-12-07T18:02:00+01:00"},
    {"nome": "libro-nuovo-due.txt", "estensione": "txt", "byte": 9120, "modificato": "2026-12-01T09:15:00+01:00"}
  ],
  "avvisi": []
}
```

Dimensione e data vengono da `stat()` sulla voce (non apre il file). Cartella assente: `cartella_presente: false`, `file: []`, avviso.

### `GET /api/copertina?asin=<id>`

Copertina di un libro della libreria, in `image/jpeg` o `image/png` (byte originali). `asin` è il campo `id`
di `/api/libreria` (12 cifre esadecimali; altro: `400 parametro_non_valido`). Solo EPUB (MOBI, AZW3, PDF: passi successivi).

- Il file si cerca sotto `CARBONELLA_LIBRI`: prima `percorso` senza `/mnt/us/documents/` (`Filosofia/x.epub`), poi il solo nome (`x.epub`); niente `..`, niente symlink fuori dalla cartella.
- Dall'EPUB (aperto in sola lettura): `META-INF/container.xml` → file OPF → `<item properties="cover-image">` (EPUB 3) o `<meta name="cover" content="ID">` (EPUB 2).
- Cache: `<sha256 del percorso>` (l'immagine) e `<sha256>.json` (dimensione, mtime dell'EPUB, tipo). Se l'EPUB cambia, si riscrive; non si cancella nulla.
- Libro sconosciuto, file assente, EPUB senza copertina o rotto: `404 copertina_assente` (il pannello mostra il segnaposto con titolo e autore).

### `GET /api/kindle`

Stato attuale del Kindle, per la home. `ping -c 1 -t 3 192.168.15.244` (come `strumenti/apri-pannello.sh`);
solo se risponde, `ssh root@192.168.15.244 'df -k /mnt/us'` per lo spazio libero. Nessun comando modifica il Kindle.

```json
{"collegato": true, "spazio_libero_byte": 1856356352, "ultimo_backup": "2026-12-05T18:30:00+01:00",
 "scritture_attive": true, "backup": {"in_corso": false, "ultimo": null}}
```

`ultimo_backup` viene dal nome della cartella più recente `~/backup-kindle/carbonella-AAAAMMGG-HHMM/` che contiene `carbonella/`.
`backup.ultimo`, dopo un Backup ora, vale `{"esito": "riuscito"|"fallito", "cartella", "messaggio", "finito_il"}`.

### `POST /api/stelle`, `/api/raccolte`, `/api/in-evidenza`

Scritture legacy **locali**: toccano solo `voti.tsv`, `raccolte.tsv`, `in_evidenza.tsv` in `CARBONELLA_DATI` sul Mac (prima un backup datato dei dati, poi scrittura atomica) e **mai il Kindle**: il percorso è `self.cfg.dati / nome_file` (`server.py:509-513`), `server.py` non contiene chiamate `ssh`/`scp` e `strumenti/scrittura_sicura.py` non lancia processi. Stesse regole di `backup-ora`: `CARBONELLA_SCRITTURE=1` e token.

### `POST /api/backup-ora`

Solo con `CARBONELLA_SCRITTURE=1` (altrimenti `405`) e header `X-Carbonella-Token` uguale a `CARBONELLA_TOKEN` (altrimenti `403`).
Kindle non raggiungibile col ping: `409 kindle_non_collegato`. Backup già in corso o cartella dello stesso minuto già presente: `409`.
Altrimenti risponde subito `202 {"ok": true, "stato": "in_corso", "cartella": "carbonella-AAAAMMGG-HHMM"}` e in un thread esegue
`ssh root@192.168.15.244 'tar -C /mnt/us -cf - carbonella' | tar -x -C ~/backup-kindle/.in-corso-carbonella-AAAAMMGG-HHMM`;
se riesce rinomina la cartella in `carbonella-AAAAMMGG-HHMM` (così i dati letti non sono mai un backup a metà).
Legge il Kindle senza mai scriverci: gli unici comandi SSH sono `df -k /mnt/us` e `tar -C /mnt/us -cf - carbonella` (`strumenti/kindle.py:20-21`, `38`, `133`), entrambi di sola lettura; la scrittura avviene solo nella cartella di backup sul Mac. Non cancella nulla: se fallisce, la cartella `.in-corso-…` resta com'è e l'errore compare in `GET /api/kindle`. `GET` su questa rotta: `405`.

## Errori

Corpo sempre JSON: `{"errore": "codice", "messaggio": "testo breve in italiano"}`.

| Caso | Stato | `errore` |
|---|---|---|
| percorso sconosciuto | 404 | `non_trovato` |
| metodo diverso da GET | 405 | `metodo_non_ammesso` |
| `Host` non ammesso | 403 | `host_non_ammesso` |
| parametro non valido (es. `anno=abc`) | 400 | `parametro_non_valido` |
| copertina non disponibile | 404 | `copertina_assente` |

Dati assenti o file TSV illeggibili **non** sono errori: risposta `200` con liste vuote e il motivo in `avvisi` (elenco di stringhe).

## Fuori dalla tappa 1

Evidenziazioni, segnalibri, consigli, ricette di lettura, qualsiasi scrittura, qualsiasi comunicazione col Kindle.

## Implementazione

`server.py`, `tests/test_server.py` con `unittest` e dati finti in cartelle temporanee, avvio con `python3 server.py`, PR in bozza.
