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

## Decisione di Simone (17:56): "Impagino… 40%" alla prima apertura
Il back end (58cbeb8) sa fare il conto esatto delle pagine, ma la prima volta ci vogliono alcuni secondi.
Simone ha scelto di aspettare: alla prima apertura con una certa impaginazione compare la schermata
02 · Lettura · Impagino (169:3726), poi il totale è esatto e non cambia mai; dalle volte dopo è salvato.
- "Impagino… 40%" Plex Sans SemiBold 28 centrato (y340), percentuale aggiornata a passi di 10%
  (ogni aggiornamento è un ridisegno parziale, solo testo e barra).
- Sotto, Regular 18/26 centrato: "Conto le pagine di <Titolo>." / "Succede solo la prima volta."
- Barra 504×3 a x48 (Velo), parte fatta in Grafite, come la barra di lettura.
- In fondo Mono 12 Grafite: "indietro per annullare" (torna alla schermata precedente).

![Impagino](img/2026-12-02-impagino.png)

## Correzione di Simone (18:00): righine grigie sopra la linea
> no i puntini devono essere minuscole righine grigine in sovrapposizione alla linea non sotto

- Ogni fine capitolo ora è una righina 2×7 Cenere (G6), sovrapposta alla barra e centrata in verticale
  (y34–41 nel piede; barra y36–39). x = 48 + 504 × (pagina fine capitolo / totale) – 1.
  Al massimo una ogni 6 px. Gruppo "Capitoli" 167:3642 nel Piede 13:1081.
- Evoluzione › Superati: il piede con i puntini sotto, 170:3744.

![Barra con righine](img/2026-12-02-barra-righine.png)
