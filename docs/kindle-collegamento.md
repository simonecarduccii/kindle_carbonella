# Ricollegare il Kindle

## Quando serve

Quando il Kindle non risponde al ping di `192.168.15.244`.

## Passi senza tastiera

1. Con il cavo scollegato, accendi il Kindle e aspetta che finisca di avviarsi.
2. Collega il cavo.
3. Sul Mac, l'interfaccia deve avere l'indirizzo `192.168.15.201` e la maschera `255.255.255.0`.
4. Esegui `ping 192.168.15.244`.

## Passi con la tastiera della Home

Solo con la Home Amazon attiva, inserisci queste righe, confermando ciascuna col pad centrale:

```text
;debugOn
~usbNetwork
;debugOff
```

## Tornare indietro

Opzionalmente, rinomina `usbnet/auto`. Poi, via SSH, esegui `ripristina-amazon.sh`; conserva prima un backup in `~/backup-kindle`.
