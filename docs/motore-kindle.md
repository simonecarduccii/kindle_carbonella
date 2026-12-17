# Motore Kindle: API per la sezione Libreria della Dashboard

Stato: **implementato e coperto da test con un Kindle finto**.
L'implementazione reale verso il dispositivo (`KindleSSH`) è **non provata sul dispositivo**.

Codice: `strumenti/motore_kindle.py` (motore e adattatore), rotte in `server.py`,
test in `tests/test_motore_kindle.py`.

## Rete e sicurezza

- Stesso server del pannello: `127.0.0.1`, porta `CARBONELLA_PORT` (default 8770), controllo `Host`.
- Le `GET` sono di sola lettura. `GET /api/kindle/stato` fa solo un ping al Kindle.
- **v1.0:** `POST` su `sync`, `scrivania` e `raccolte` rispondono sempre `405`, anche con flag e token
  (`SCRITTURE_V1 = False` in `server.py`; si riaccende in v1.1). Quanto segue vale solo con `SCRITTURE_V1 = True`.
- Ogni `POST` richiede `CARBONELLA_SCRITTURE=1` (altrimenti `405`) e l'header
  `X-Carbonella-Token` uguale a `CARBONELLA_TOKEN` (altrimenti `403`).
- Errori: JSON `{"errore": "<codice>", "messaggio": "<testo>"}`.
- Nei log finiscono solo l'id del sync e il passo fallito, mai titoli o nomi di file.

## Rotte

| Metodo | Percorso | Risposta |
|---|---|---|
| GET | `/api/kindle/stato` | `{connesso, ultimo_sync, backup_ultimo}` (date ISO o `null`) |
| POST | `/api/kindle/sync` | `202 {id}`; `409 sync_in_corso` se ce n'è già uno |
| GET | `/api/kindle/sync/{id}` | `{stato: in_corso\|riuscito\|fallito, riepilogo}`; `404` se sconosciuto |
| GET | `/api/kindle/libri` | `[{id, titolo, autore, file, raccolta, sul_kindle, progresso, voto_kindle}]` |
| POST | `/api/kindle/scrivania` | body `{ids: [...]}`: esattamente 5 id unici e noti, altrimenti `400` |
| POST | `/api/kindle/raccolte` | body `{azione: crea\|rinomina\|sposta, ...}` |

`raccolte`:

- `{"azione": "crea", "nome": "Filosofia"}` → `409` se esiste già;
- `{"azione": "rinomina", "da": "Filosofia", "a": "Saggi"}` → `404` se `da` non esiste, `409` se `a` esiste;
- `{"azione": "sposta", "id": "<id>", "raccolta": "Saggi"}` (`null` toglie il libro dalla raccolta) →
  `400` se l'id non è noto, `404` se la raccolta non esiste.

Nomi di raccolta: 1-80 caratteri, senza `/`, `\`, tab, a capo.
Durante un sync `scrivania` e `raccolte` rispondono `409 sync_in_corso`.

`riepilogo` del sync: `passo` (`verifica`, `backup`, `scrivania`, `libri`, `voti`, `finito`),
`backup` (cartella creata), `caricati`, `tolti` (nomi dei file), `voti_importati`,
`voti_ignorati_mac`, ed `errore` se fallito. Gli esiti dei sync stanno in memoria: si perdono al riavvio
del server (l'ultimo sync riuscito resta in `sync.tsv`).

## Libri e id

- I libri sono i file in `CARBONELLA_LIBRI` (`~/Libri-Kindle`) con estensione
  `epub, azw3, azw, mobi, kfx, pdf, txt`, più quelli visti sul Kindle all'ultimo sync.
- `id`: l'ASIN (`B0` + 8 caratteri) se compare nel nome del file, altrimenti `f` + 15 cifre esadecimali
  dello SHA-1 del nome del file. Lo stesso calcolo vale per i file sul Kindle.
- `titolo`/`autore` da `libreria.tsv` (cercando il nome del file), altrimenti il nome del file.
- `voto_kindle`: mezzi punti `0..10`; `progresso`: `0..100`.

## Sync (in background, uno alla volta)

0. Verifiche senza toccare nulla: Kindle collegato e scrivania con 5 libri validi. Altrimenti fallisce.
1. **Backup del Kindle** (`KindleDevice.backup`). Se fallisce il sync si ferma: nessuna scrittura.
2. **Raccolte e scrivania** applicate al Kindle (`applica_scrivania`).
3. **Libri**: ogni libro sul Kindle che non è in scrivania viene prima copiato in `CARBONELLA_LIBRI`
   (se il Mac non ne ha già uno con lo stesso nome; mai sovrascritto), si verifica che la copia esista
   e non sia vuota, e solo allora viene tolto dal Kindle. Se la copia non riesce il sync si ferma e il
   libro resta sul Kindle. I libri della scrivania che mancano vengono caricati dal Mac.
   Sul Mac non si elimina mai nulla.
4. **Voti e progressi** letti dal Kindle entrano in `voti_kindle.tsv` solo per i libri senza voto Mac
   (`voti.tsv`, per titolo+autore o per id). Il Mac vince: `voti.tsv` non viene mai toccato dal sync.

## File sul Mac (in `CARBONELLA_DATI`)

Tutti scritti con `strumenti/scrittura_sicura.py`: backup datato dei TSV in `CARBONELLA_BACKUP`, poi
scrittura atomica sotto lock.

| File | Colonne |
|---|---|
| `scrivania.tsv` | `id` |
| `raccolte.tsv` | `asin` (= id), `raccolta` (lo stesso file di `POST /api/raccolte`) |
| `elenco_raccolte.tsv` | `nome` (anche raccolte vuote) |
| `voti_kindle.tsv` | `id, voto, progresso` |
| `sul_kindle.tsv` | nome del file presente sul Kindle all'ultimo sync |
| `sync.tsv` | `ultimo_sync, <data ISO>` |

## Adattatore `KindleDevice`

Metodi: `connesso`, `backup`, `elenca_libri`, `applica_scrivania`, `carica`, `scarica`, `togli`,
`leggi_voti_progressi`. Nei test si usa `FintoKindle` (in memoria).

`KindleSSH` — **NON PROVATA SUL DISPOSITIVO**:

- `backup`: `tar` di `/mnt/us/carbonella` via SSH in `~/backup-kindle/carbonella-AAAAMMGG-HHMM`
  (come Backup ora). I libri in `/mnt/us/documents` non sono nel backup: chi lascia il Kindle viene
  comunque copiato sul Mac prima di essere tolto.
- `elenca_libri`: `find /mnt/us/documents -type f`, per nome del file.
- `applica_scrivania`: sposta con `mv -n` i libri della scrivania nella cartella della loro raccolta
  e scrive `/mnt/us/carbonella/dati/scrivania.tsv` (`id, file`) via file temporaneo.
- `carica` / `scarica`: `scp -O` (protocollo classico, per dropbear senza SFTP).
- `togli`: `rm` del file sul Kindle (solo dopo che il Mac ne ha la copia).
- `leggi_voti_progressi`: legge `libreria.tsv`, `voti.tsv`, `posizioni.tsv` da `/mnt/us/carbonella/dati`.

Da verificare sul dispositivo: `scp -O` con il dropbear del Kindle, `find` di busybox, che il lettore C
usi `scrivania.tsv` (oggi non lo legge), nomi di file con caratteri speciali, tempi di copia.
