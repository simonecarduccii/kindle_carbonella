# 28 novembre 2026 · "Rimuovi segnalibro" e Segnalibri dal più recente (Figma)

Tempo: circa 30 minuti (thread design).

## Richiesta

Simone: "Aggiungi la funzione rimuovi segnalibro, sia quando sei in una pagina con segnalibro sia quando sei
nel menu segnalibri. I segnalibri devono essere ordinati [...] in ordine cronologico, ogni nuovo segnalibro
acquisisce il primo posto".

## Figma

Nuove varianti di `Pannello menu` (nessuna tolta, quindi niente in Evoluzione):
- `Libro con segnalibro` (146:3089): uguale a `Libro`, la prima riga è `Rimuovi segnalibro` con `–` (trattino medio U+2013: Plex Sans non ha il segno meno U+2212) a destra
  al posto di `Aggiungi segnalibro +`.
- `Segnalibro` (146:3143): pannello piccolo 424 px (come la raccolta in Home) con `Vai al segnalibro ›`
  (focus) e `Rimuovi segnalibro –`.

Nuove schermate nella colonna Lettura, dopo "02 · Lettura Segnalibro":
- **02 · Lettura Menù · pagina con segnalibro** (146:3361): il menù Libro con `Rimuovi segnalibro`.
- **02 · Segnalibri · 1 · elenco** (146:3431): header col titolo del libro, titolo `Segnalibri`, a destra il
  numero (Cenere 16 px), sotto `Dal più recente.` (Cenere 16 px). Righe 568 a x 16, padding 12/20:
  a sinistra `Pagina 212` (20 Medium) e sotto l'inizio della pagina su una riga sola con `…` (16 Regular);
  a destra quando è stato messo (16, Cenere; bianco nella riga col focus): `oggi, 11:40`, `ieri, 22:15`,
  `24 novembre`. Ordine: l'ultimo aggiunto in cima, qualunque sia la pagina.
  Piede `centro per le opzioni, indietro per tornare al libro`.
- **02 · Segnalibri · 2 · opzioni** (146:3582): pannello `Segnalibro` a x 88, y 272.
  Piede `centro per scegliere, indietro per chiudere`.
- **02 · Segnalibri · 3 · dopo «Rimuovi segnalibro»** (146:3745): l'elenco resta aperto, il numero scende,
  il focus va alla riga che segue (se era l'ultima, a quella sopra).
- **02 · Segnalibri · 4 · nessuno** (146:3891): `Nessun segnalibro` (24 Medium) ·
  `Per aggiungerne uno, su una pagina premi Menu e scegli «Aggiungi segnalibro».` · piede
  `indietro per tornare al libro`.

![Menù con Rimuovi segnalibro](img/2026-11-28-menu-rimuovi-segnalibro.png)
![Segnalibri, opzioni](img/2026-11-28-segnalibri-opzioni.png)
![Nessun segnalibro](img/2026-11-28-segnalibri-nessuno.png)
