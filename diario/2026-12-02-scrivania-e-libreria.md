# 2 dicembre 2026 · Scrivania, Libri letti in Home e Libreria (Figma)

Tempo: circa 50 minuti (thread design).

## Richiesta

Simone: "ora vorrei che la mia libreria sia tutta sul kindle, e che ci sia un modo per selezionare cinque o sei
libri disponibili sulla home [...]. La libreria deve avere libri più piccoli ordinati per cognome autore. La sezione
libri letti si sposta sulla home (scrivania) scorrendo in basso appaiono in ordine tutti i libri letti, divisi mese
per mese e anno per anno, con scritto anche la data di fine libro".

## Prima

In Evoluzione › Superati ("2 dic · prima della scrivania"): la Home di prima (faldoni Libri letti e raccolta,
tutti i libri in griglia), il menù Home di prima e le schermate separate "Libri letti" del 1 dicembre.

## Figma

**Home = scrivania** (componente 13:7779, quindi cambiano anche tutte le schermate "00 Home Menù"):
- griglia grande a 3 colonne come prima: primo posto il faldone **Libreria** (`Libreria` · `312`), poi i 5 libri
  scelti (stesse celle `Libro griglia` di prima, con percentuale / pagine).
- sotto, scorrendo, la sezione **Libri letti**.

**00 · Scrivania · scorrendo: Libri letti** (152:3785):
- `Libri letti` (28 SemiBold), a destra `34 libri` (16, Cenere); padding 24/32/8/32.
- Anno: `2026` (24 SemiBold) con linea sotto 536×2 Inchiostro; padding sopra 16, spazio 6.
- Mese: `Novembre` (18 Medium); padding 16 sopra, 12 sotto.
- `Griglia piccola`: 4 colonne, larga 536 (x 32), celle 122 px, spazio 16 in orizzontale e 20 in verticale.
  Cella `Libro piccolo`: cornice 122×163 (copertina dentro con 4 px di margine; col focus bordo 3 px Inchiostro),
  sotto a 6 px la didascalia 12 px Plex Mono: la data di fine, `28 novembre 2026`.
- Ordine: dal più recente; anni e mesi vuoti non compaiono.

**03 · Libreria** (152:3853): header, `Libreria` (28 SemiBold) e `312 libri` (16 Cenere), sotto
`Per cognome dell'autore.` (16 Cenere), poi la stessa `Griglia piccola` con didascalia il cognome (`Calvino`).
Ordine per cognome, poi per titolo. Si apre dal faldone Libreria sulla scrivania.

**Scegliere i libri della scrivania** (al massimo 5, più il faldone Libreria = 6 posti):
- Libreria → Menu: nuova variante `Pannello menu` "Libreria" (152:3524), prima riga col focus
  `Metti sulla scrivania` con valore `3 di 5` e `+`; poi Crea nuova raccolta, Aggiungi alla raccolta,
  Salva come finito, Archivia libro, Tutte le impostazioni. Schermata 152:3926.
- Se il libro è già sulla scrivania la riga diventa `Togli dalla scrivania` con `–`.
- Scrivania piena (152:4019): il valore è `5 di 5`; premendo centro il piede dice
  `La scrivania è piena: togli prima un libro.` e non succede altro.
- Scrivania → Menu (menù Home): nuova riga `Togli dalla scrivania` con `–` dopo `Aggiungi alla raccolta`.

![Scrivania](img/2026-12-02-scrivania.png)
![Scorrendo: Libri letti](img/2026-12-02-scrivania-libri-letti.png)
![Libreria](img/2026-12-02-libreria.png)
![Menù della Libreria](img/2026-12-02-libreria-menu.png)
