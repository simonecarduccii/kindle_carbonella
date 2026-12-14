# 2026-12-02 (sera) · Libri letti: un anno per pagina, griglia 5×5

Tempo: circa 35 minuti (design).

## Richieste di Simone
> sennò togli la divisione in mesi, lascia la data sotto, metti 5 colonne e 5 righe, ogni cambio pagina
> cambia anno, premendo verso il basso cambio ano

> fai che sulla scrivania compaia solo la scritta libri letti e 2026, in modo che non si veda molto e io
> sia spinto a scendere verso il basso

## Scrivania (componente Home 13:7779)
- Sotto i libri restano solo "Libri letti" e la riga "2026" con "14 libri" a destra. Niente copertine,
  niente totale. Non è selezionabile: giù dall'ultima riga della scrivania apre la pagina dell'anno.

## Pagina anno (152:3785 = 2026, 166:4059 = 2025 piena)
- Intestazione: "Libri letti · 2026" Plex Sans SemiBold 28 a sinistra, "14 libri" Regular 16 Cenere
  a destra (baseline), padding 16/8; sotto linea 536×2 Inchiostro, poi 12px.
- Griglia 5×5 a x32, y122: cornice 76×102, copertina 68×94 (inset 4), focus bordo 3px Inchiostro.
  Colonne: 5×76 + 4×39 = 536. Didascalia Plex Mono 12 a 4px sotto: data corta "28 nov".
  Passo righe 130 (cella 122 + 8). Fine griglia piena a y764.
- Piede a y776: "↑ scrivania" (o "↑ 2026") a sinistra, "↓ 2025" a destra, Plex Mono 12 Grafite.
  Dice se c'è un anno prima o dopo; se non c'è, la parola manca.
- Navigazione: giù dall'ultima riga = anno precedente; su dalla prima riga = anno successivo
  (dal più recente: torna alla scrivania). Ogni cambio pagina = un solo ridisegno parziale; flash di
  pulizia ogni 8 cambi pagina.
- Più di 25 libri in un anno: pagine successive dello stesso anno, titolo "Libri letti · 2025 (2)".
- Date abbreviate perché "10 novembre" in 76px usciva dallo schermo nell'ultima colonna.
- Evoluzione › Superati: Libri letti per mese 166:3706; scrivania con Libri letti per mese 166:4733.

![Pagina anno](img/2026-12-02-libri-letti-anno-5x5.png)
![Scrivania](img/2026-12-02-scrivania-libri-letti.png)
