# Prova sul Kindle vero (per Simone)

Cosa non è stato visto su uno schermo vero: il codice compila (`make`, ARM, senza warning), ma il
simulatore non gira su Mac. Spunta ogni riga; se qualcosa non va, `make log` mostra il registro.

Prima: `make installa` (o `sh strumenti/installa-usb.sh`), poi apri Carbonella da KUAL.

## Voto a stelle
- [ ] Apri un libro, menu di lettura: c'è la riga **Voto** con "‹ Nessun voto ›" (o il voto che c'era).
- [ ] Destra: "0,5 stelle", poi "1 stella", "1,5 stelle"… fino a "5 stelle"; sinistra scende di mezzo punto, a 0 torna "Nessun voto".
- [ ] Centro sulla riga: avanti di mezza stella; dopo "5 stelle" torna a "Nessun voto".
- [ ] Metti **3,5 stelle**, esci dal libro, riapri il menu: dice ancora "3,5 stelle".
- [ ] **Riavvia il Kindle** (o esci e rientra da KUAL): il voto c'è ancora. Sul Mac, `dati/voti.tsv` ha la riga con `7`.
- [ ] Home: riquadro su un libro, tasto menu, riga **Voto**: stessa cosa per il libro scelto.
- [ ] Home senza libro scelto (su una raccolta): la riga Voto dice "Scegli un libro" e toccandola "Scegli prima un libro".
- [ ] Un libro letto che non è sul Kindle (cornice tratteggiata, Libri letti): centro apre la scheda con le stelle, la mezza stella è metà piena; dal menu si può cambiare il voto.
- [ ] `storico.tsv` non cambia (guarda la data del file).

## Scrivania e libri letti
- [ ] Sulla Home ci sono "Libreria" e fino a 5 libri della scrivania, sotto "Libri letti" con l'ultimo anno.
- [ ] Giù dall'ultima riga dei libri: si entra nei libri letti per anno; su dalla prima riga si torna alla Home.
- [ ] Metti 5 libri sulla scrivania: al sesto dice "La scrivania è piena: togli prima un libro."

## Consigli
- [ ] Sul Mac: `make dati-scarica`, `make consigli`, `make consigli-invia` (o USB: `sh strumenti/installa-usb.sh`).
- [ ] Menu della Home → **Consigli**: 5 libri con titolo, autore e motivo sotto; il motivo sta in due righe.
- [ ] Su/giù cambia riga; centro su un libro che è sul Kindle lo apre; su uno che non c'è dice "Non è sul Kindle".
- [ ] Senza il file (`dati/consigli.tsv` tolto dal Kindle): "Nessun consiglio" e l'invito a lanciare `strumenti/consigli.py`.
- [ ] Il Kindle non accende il Wi-Fi e non scalda per i Consigli.
