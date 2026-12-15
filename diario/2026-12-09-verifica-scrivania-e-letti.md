# 9 dicembre 2026: verifica scrivania a 5 e discesa ai libri letti

Richiesta: libreria con 4-5 libri in evidenza e frecce per scendere ai letti. Controllato prima di scrivere codice.

## Risultato: c'era già tutto
- **In evidenza**: la scrivania (`dati/scrivania.tsv`, `DESK_LIMIT 5`) occupa le celle dopo il faldone "Libreria"; i libri sono quelli scelti da Simone con "Metti sulla scrivania". Senza scelte, i libri in lettura per data.
- **Frecce**: nella Home, giù dall'ultima riga della scrivania (`K_DOWN` senza cella sotto) apre `read_run`, i libri letti per anno e mese; su dalla prima riga di `read_run` si torna alla Home. Sotto la scrivania si vedono già il titolo "Libri letti" e l'intestazione dell'ultimo anno con il numero di libri.
- Non c'è una freccia disegnata: l'invito è l'intestazione "Libri letti". Non l'ho aggiunta perché non richiesta dal design in Figma.

Nessun codice cambiato. Da provare sul Kindle vero (vedi `docs/prova-kindle.md`).
