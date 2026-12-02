# 2026-12-02 · Libri letti: numero per anno e tre righe intere

Tempo: circa 25 minuti (design).

## Richiesta di Simone
> accanto all'anno mi metti anche il numero di libri letti, tutto a destra, poi fai in modo che nella
> schermata ci siano tutti e tre i libri perche quando vedo tre righe e passo dalla prima riga alla terza
> mi fa un micro aggiornamento dello schermo che mi disturba

## Cosa cambia
- **Numero accanto all'anno**: "14 libri" a destra (x568), Plex Sans Regular 16, Cenere G6, sulla riga
  dell'anno ("Riga anno", allineata alla linea di base). Uguale a quanto fatto dal front end (e7f0fe6).
  Anche nella sezione Libri letti del componente Home 13:7779.
- **Tre righe intere** nella schermata 152:3785 (prima la terza era tagliata, e scendere la faceva
  scorrere di poco, con un aggiornamento parziale dello schermo):
  - Intestazione "Libri letti" più bassa: padding 16/4 (56 invece di 100).
  - Anno: padding sopra 12 (51). Mese: padding 8/6 (37).
  - Libro piccolo in Libri letti: cornice 98×131, copertina 90×123 (inset 4), colonne con spazio 48.
  - Didascalia solo giorno e mese ("28 novembre"): l'anno è già nell'intestazione.
  - L'ultima riga finisce a y776: 24px di margine, nessuna riga tagliata.
- **Scorrimento a pagine**: quando il cursore scende oltre l'ultima riga intera, la schermata cambia
  tutta (le tre righe successive), con un solo aggiornamento pieno; mai uno scorrimento di poche righe.
- Evoluzione › Superati: la versione precedente, 162:3690.

![Libri letti con tre righe](img/2026-12-02-libri-letti-tre-righe.png)
