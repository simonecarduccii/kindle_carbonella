# 2026-12-02 · Libreria: Libreria Kindle e Libri cartacei

Tempo: circa 35 minuti (design).

## Richiesta di Simone
> mi piacerebbe tenere una sezione con tutti i libri veri che ho in cartaceo, la teniamo da compilare,
> perche li devo ancora contare e settare, poi una sezione con la libreria del kindle in cui metto i libri
> epub quando li carico li metti direttamente li e poi dal kindle li seleziono e li sposto sulla scrivania

## Come funziona
- Si entra dal faldone "Libreria" sulla scrivania, come prima.
- Sotto il titolo ci sono due **sezioni** affiancate: "Libreria Kindle" e "Libri cartacei".
  Quella attiva è in SemiBold 18 con una linea di 3px sotto; l'altra in Regular 18, Grafite.
  Si cambia sezione salendo sulla riga delle sezioni e usando sinistra/destra.
- **Libreria Kindle**: tutti gli EPUB sul Kindle. Ogni EPUB caricato finisce qui da solo.
  Prima le raccolte (faldoni), poi i libri per cognome dell'autore. Dal menù del libro:
  "Metti sulla scrivania" (fino a 5). "312 libri" conta solo questa sezione.
- **Libri cartacei**: i libri di carta di casa, da compilare. Cornice tratteggiata 2px (come
  "non sul Kindle" in Libri letti), copertina dai modelli editore. La prima cella è sempre
  "Aggiungi" (+). Vuota: titolo "Da compilare." e una riga di spiegazione.
- **Aggiungi un cartaceo**: due passi con la tastiera. Passo 1 titolo (tasto "Avanti"),
  passo 2 autore "Nome Cognome" (tasto "Fatto"). Il libro entra nella griglia per cognome.

## Nodi Figma
- Libreria Kindle 152:3853 (anche 152:3926 menù, 152:4019 scrivania piena): riga "Sezioni".
- Libri cartacei · da compilare 154:4034; Libri cartacei · con libri 154:4137.
- Aggiungi un cartaceo: passo 1 154:4352, passo 2 154:4379 (pagina Kindle · tastiera).
- Evoluzione › Superati: la Libreria unica di prima, 154:3310 (nota 154:3309).

![Libreria Kindle](img/2026-12-02-libreria-kindle.png)
![Libri cartacei da compilare](img/2026-12-02-cartacei-da-compilare.png)
![Libri cartacei con libri](img/2026-12-02-cartacei-con-libri.png)
![Aggiungi un cartaceo, autore](img/2026-12-02-cartaceo-aggiungi-autore.png)

## Aggiunta: togliere un cartaceo (12:10)
Il front end ha aggiunto, per correggere un errore, la conferma con il centro su un cartaceo.
Disegnata in Figma come il popup "Archiviare" (Pannello menu 89:14146): schermata 156:3619,
popup 156:3663, testo "Togliere dai cartacei?", tasti "Si" / "no". Tempo: 5 minuti.

![Togliere dai cartacei](img/2026-12-02-cartacei-togliere.png)
