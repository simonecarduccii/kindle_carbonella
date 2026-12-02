# 2026-12-02 (sera) · Barra di lettura: puntini di fine capitolo, totale pagine fisso

Tempo: circa 15 minuti (design).

## Richiesta di Simone
> poi stai attento perche quando entro nei libri inizialmente mi dice un numero di pagine poi scorrendo il
> numero si aggiorna, capisci perchè con mr gwyn ho avuto questo problema, mi sono ritrovato alla fine del
> libro senza capirlo. Nella linea in basso, se il libro è diviso in capitoli aggiungi dei piccoli puntini
> per capire dove finisce il capitolo

## Cosa cambia
- **Puntini di fine capitolo** nel piede di lettura (Footer › Piede 13:1081, gruppo "Capitoli" 167:3642):
  un puntino 4×4 Inchiostro per ogni fine capitolo, 2px sotto la barra (y41 nel piede alto 48).
  Posizione: x = 48 + 504 × (pagina di fine capitolo / totale pagine) – 2.
  Senza capitoli (EPUB con un solo file o senza indice), niente puntini.
  Nell'esempio 11 puntini (Mr Gwyn-like, capitoli brevi).
- **Totale pagine fisso**: il "di 684" si calcola una volta, sull'intero libro, all'apertura
  (o in un'impaginazione completa la prima volta, poi salvata). Non cambia mentre si legge.
  Se cambiano carattere, dimensione, interlinea o margini si ricalcola tutto e il totale nuovo vale
  subito per tutto il libro. Mai stime che crescono scorrendo.
- Nulla rimosso, quindi niente in Evoluzione.

![Piede con capitoli](img/2026-12-02-barra-capitoli.png)
![Lettura](img/2026-12-02-lettura-capitoli.png)

## Allineamento con il codice (17:55)
- Puntini: il front end li ha fatti come in Figma (4×4 neri, 2px sotto la barra), con in più la regola
  "al massimo uno ogni 6 px" (se due fini capitolo sono troppo vicine si disegna solo il primo).
  Aggiunta alla descrizione del componente Piede 13:1081.
- Totale pagine: FISSO per libro e impaginazione, calcolato una volta e salvato, ricalcolato solo se
  cambiano carattere/dimensione/margini. La numerazione è proporzionale ai byte del testo, con l'ultima
  pagina = N; non è un'impaginazione completa all'apertura (sul K4 costerebbe secondi per libro).
  Se Simone vuole il numero esatto, si fa come seconda fase.
