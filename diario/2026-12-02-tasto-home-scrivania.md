# 2026-12-02 · Tasto Home: sempre alla scrivania

Tempo: circa 10 minuti (design).

## Richiesta di Simone
> poi se premo home invece di chiedermi se tornare a kindle, portami sulla scrivania

## Cosa cambia
- Il tasto Home, da qualsiasi schermata di Carbonella, porta subito alla scrivania (00 · Home), senza domande.
  Se sei già sulla scrivania, torna in cima (prima riga).
- La domanda "Tornare al Kindle?" (No, resta in Carbonella / Sì, torna al Kindle) esisteva solo nel
  codice (src/app.c), mai in Figma: in Evoluzione › Superati c'è una nota che la descrive (163:3701).
- Per uscire da Carbonella resta Impostazioni › "Torna al kindle".
- In Figma, sopra la colonna 00 Home, la nota "Tasto Home" (163:3702) descrive il flusso.

## Aggiunta (17:40): riga "Torna al Kindle" nelle Impostazioni
Il front end ha notato che "Torna al kindle" non c'era più né nel codice né in Figma. Aggiunta in
04 · Impostazioni pagina 2 (13:411), ultima riga del gruppo Sistema sotto "Informazioni":
Voce menu con freccia, 164:3706, y658, alta 56, testo "Torna al Kindle". Uguale al codice (719eddb).
