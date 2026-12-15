# 10 dicembre 2026: stelle e Consigli dopo la prova sul Kindle

Prova di Simone (binario uguale al build di 7d7c830): il voto non si salva, accanto alle stelle c'è ancora
"lo slider", Consigli non compare.

## Cosa è stato trovato
- **Salvataggio**: `rating_set()` (`src/library.c`) riscrive subito `dati/voti.tsv` con `write_file_atomic()`
  (`.tmp` + fflush + fsync + rename); la cartella `dati` la crea `mkdir_p()` all'avvio; il percorso è
  `/mnt/us/carbonella/dati`. Nel simulatore (compilato sul Mac con due header Linux finti, solo per prova)
  il voto finisce nel file e c'è ancora dopo il riavvio. Unico difetto vero: il valore di ritorno di
  `rating_set()` era ignorato, quindi un errore di scrittura sul Kindle restava muto (stelle cambiate a
  schermo, file no) e nel registro non c'era traccia. Ora c'è il log di ogni voto e il messaggio "Voto non salvato".
- **Consigli** era già nel menu della Home (settima riga) nel build di 7d7c830; ora è la prima.
  Il build mostrava "1.2.0" come il precedente: non si poteva vedere quale fosse installato. Ora 1.2.1.
- **"Slider"**: la riga Voto era uno stepper "‹ 3,5 stelle ›" (testo tra frecce). Ora disegna cinque stelle
  (`stars_draw()`, `#222`, `#CCC` sulla riga col fuoco), senza frecce né testo.

## Da provare
`docs/prova-kindle.md`, sezioni "Prima di tutto", "Voto a stelle" e "Consigli".
