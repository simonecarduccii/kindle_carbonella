# Lacune rispetto al contratto Mac app v1.0

Analisi del pannello esistente rispetto ai requisiti forniti. Le prove sono riferimenti a codice o documenti versionati; le schermate sono solo riscontro visivo e non dimostrano il comportamento.

| Requisito | Esito | Prova | Lacuna e stima |
|---|---|---|---|
| Libreria: libri, posizione e stato finito | c'è | `server.py:146-188` calcola libri, raccolte e stato `finito`; `static/index.html:14-18` espone Libreria e Letti | — |
| Voti | parziale | `server.py:195-246` espone voto da TSV per Letti; `strumenti/motore_kindle.py:41` distingue voti Mac/Kindle | Voto non integrato nella risposta della libreria Kindle di sola lettura (contratto: `docs/motore-kindle.md:25,51`); medio |
| Recensione | manca | `server.py:195-246` legge storico e voto senza campo recensione; `docs/pannello-backend-contratto.md:40-46` elenca colonne TSV senza recensione | Definire origine/formato e visualizzazione; medio |
| Carta/Kindle | parziale | `server.py:325-337` interroga stato Kindle; `server.py:421-424` espone stato e libri motore | `/api/stato` dichiara sempre non raggiungibile (`server.py:275-289`); serve integrazione dello stato con la libreria e indicatore coerente; medio |
| Finiti | c'è | `server.py:175` classifica al 100%; `server.py:195-246` legge storico dei finiti | — |
| Raccolte Kindle, incluse vuote | parziale | `server.py:183-188` deriva raccolte dai libri; `docs/pannello-backend-contratto.md:48-50` esclude raccolte vuote | Elenco non copre raccolte vuote; medio |
| Messaggio “connessione stabilita” quando il Kindle risponde | manca | `static/pannello.js:372-387` mostra “Kindle collegato” e spazio libero | Testo richiesto assente; piccolo |
| Stato chiaro quando il Kindle non risponde | c'è | `static/pannello.js:372-387` mostra “Kindle non collegato” e messaggio; schermate `docs/pannello-schermate/stato-chiaro.png` e `nuovi-cartella-assente-chiaro.png` | — |
| Scritture Kindle (sync, scrivania, raccolte) spente di default e fuori v1.0 | parziale | `server.py:321-322` le abilita solo se `CARBONELLA_SCRITTURE=1` e `CARBONELLA_TOKEN` è impostato; `docs/motore-kindle.md:12-14,22-27` documenta `405` senza configurazione e le route di scrittura | Sono spente di default ma ancora attivabili: escluderle dalla build v1.0; piccolo |
| Nessun dato personale in git | parziale | `docs/pannello-backend-contratto.md:12` afferma esclusione di `dati/`; `server.py:55-58` legge percorsi personali da ambiente/home | Documentazione e configurazione non provano che il repository corrente sia privo di dati personali; verificare stato tracciato e ignorati senza esporre contenuti; piccolo |
| Solo 127.0.0.1 | c'è | `server.py:30-31` fissa `HOST`; `docs/pannello-backend-contratto.md:14-17` descrive loopback e controlla Host | — |

## Passi minimi per arrivare a v1.0

1. Confermare il perimetro dati di recensione e voto e aggiungere i campi alla vista di sola lettura (dipende dal design dei dati e della schermata).
2. Allineare API e interfaccia a un unico stato live Kindle: risposta positiva con “connessione stabilita”, stato esplicito in caso contrario (dipende dal testo/posizionamento UI).
3. Escludere sync, scrivania e modifiche raccolte dalla build v1.0, benché oggi siano spente di default ma attivabili (piccolo; dipende dalla scelta di packaging/versionamento).
4. Stabilire come elencare raccolte vuote, poiché non risultano dalla sola libreria dei libri (dipende dalla sorgente dati sul Kindle).
5. Verificare che nessun dato personale sia tracciato in git senza riportare o copiare tali dati.
