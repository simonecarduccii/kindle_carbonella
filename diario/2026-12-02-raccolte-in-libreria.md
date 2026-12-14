# 2026-12-02 · Raccolte nella Libreria, via "Ordina per"

Tempo: circa 20 minuti (design).

## Perché
Il front end ha chiesto due cose dopo la nuova Home "scrivania":
- dove vivono le raccolte, che dalla Home non si raggiungono più;
- che senso ha "Ordina per" nel menù Home, ora che la Libreria è sempre per cognome.

## Decisioni
- **Raccolte nella Libreria.** Le raccolte stanno all'inizio della griglia piccola, prima dei libri,
  come faldoni piccoli (stessa cella 122×163 dei libri, faldoni scalati a 114 di larghezza).
  Didascalia in Plex Mono 12: nome raccolta · numero libri (es. "Da leggere · 7").
  Le raccolte sono in ordine alfabetico; poi i libri per cognome. Centro apre la raccolta.
- **"Ordina per" tolto** dal menù Home (13:4811): la scrivania la scegli tu, la Libreria è per cognome.
  La versione precedente del menù con "Ordina per" è già in Evoluzione › Superati (riga 151:3130).

## Nodi Figma
- Libreria 152:3853: raccolte 153:3260 "Da leggere · 7", 153:3232 "Preferiti · 12".
- Libreria · menù 152:3926: 153:3316, 153:3288. Scrivania piena 152:4019: 153:3372, 153:3344.
- Menù Home 13:4811: ora 7 voci (Crea nuova raccolta, Aggiungi alla raccolta, Togli dalla scrivania,
  Salva come finito, Archivia libro, Obbiettivo giornaliero, Tutte le impostazioni).

![Libreria con raccolte](img/2026-12-02-libreria-raccolte.png)
![Menù Home senza Ordina per](img/2026-12-02-menu-home-senza-ordina.png)
