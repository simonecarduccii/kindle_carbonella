# Brace - build
#
#   make            compila build/carbonella per il Kindle 4 (ARM, statico)
#   make sim        compila build/carbonella-sim per il computer (simulatore, salva le schermate)
#   make prova      simulatore con il libro di prova: schermate in build/schermate/
#   make dist       crea dist/carbonella-vX.Y.Z.zip, il pacchetto da copiare sul Kindle
#   make installa   copia il pacchetto sul Kindle via SSH (Host "kindle" in ~/.ssh/config)
#   make consigli   calcola dati/consigli.tsv sul Mac (strumenti/consigli.py, nessuna rete)
#   make dati-scarica  porta sul Mac i dati del Kindle (voti.tsv, letture, evidenziazioni, libreria) in dati/
#   make consigli-invia copia dati/consigli.tsv sul Kindle (carbonella/dati)
#   make avvia      avvia Brace sul Kindle via SSH (come dal menu KUAL)
#   make log        mostra il registro dell'ultima esecuzione sul Kindle
#   make diagnosi   raccoglie in build/diagnosi.txt tutto quello che serve se non parte
#   make test       test host: voto, abbinamento storico (spunta), tema E-ink, nome Brace, copertine originali (C e generatore), titoli e colonne della Libreria, metadati.tsv
#   make iniettore  compila build/iniettore (uinput, per il Kindle 4; vedi strumenti/iniettore.c)
#   make clean
#
# Serve Zig come cross-compilatore (su Mac: brew install zig).

VERSION := $(shell sed -n 's/^\#define CARBONELLA_VERSION "\(.*\)"/\1/p' src/carbonella.h)
KINDLE ?= kindle
ZIG ?= zig
TARGET ?= arm-linux-musleabi
CC_HOST ?= cc

SRC := src/app.c src/canvas.c src/copertina.c src/display.c src/epub.c src/font.c src/input.c src/layout.c src/library.c src/ui.c src/util.c src/ricevi.c src/wifi.c
HDR := src/carbonella.h
MINIZ := third_party/miniz/miniz.c
DEFS := -D_GNU_SOURCE -DMINIZ_NO_DEFLATE_APIS -DMINIZ_NO_ZLIB_APIS -DMINIZ_NO_TIME
WARN := -Wall -Wextra -Wno-unused-function
# -O2: the Cortex-A8 likes it; -mcpu tells the compiler exactly which CPU the K4 has (i.MX508)
ARM_FLAGS := -target $(TARGET) -mcpu=cortex_a8 -static -O2 -s -std=gnu11 $(DEFS)

SSH_OPTS = -o ControlMaster=auto -o ControlPath=/tmp/k4-%r@%h -o ControlPersist=600

all: build/carbonella

build/carbonella: $(SRC) $(HDR) $(MINIZ)
	@mkdir -p build
	$(ZIG) cc $(ARM_FLAGS) $(WARN) -o $@ $(SRC) $(MINIZ) -lm
	@ls -l $@

build/carbonella-sim: $(SRC) $(HDR) $(MINIZ)
	@mkdir -p build
	$(CC_HOST) -O2 -g -std=gnu11 $(DEFS) $(WARN) -o $@ $(SRC) $(MINIZ) -lm

sim: build/carbonella-sim

# Test host del voto: testo, mezza stella, riscrittura di dati/voti.tsv (titolo, autore, voto 0..10).
build/test-voti: strumenti/prova/test-voti.c src/library.c src/util.c src/epub.c $(HDR) $(MINIZ)
	@mkdir -p build
	$(CC_HOST) -std=gnu11 $(DEFS) $(WARN) -Isrc -o $@ strumenti/prova/test-voti.c src/library.c src/util.c src/epub.c $(MINIZ) -lm

# Test host del tema E-ink (carta #FAFAFA, inchiostro #1A1A1A, 16 grigi, niente bianco o nero puri).
build/test-tema: strumenti/prova/test-tema.c $(HDR)
	@mkdir -p build
	$(CC_HOST) -std=gnu11 $(WARN) -Isrc -o $@ strumenti/prova/test-tema.c

# Test host delle copertine originali (.g4/.m4 finti: grigi, file mancante o troncato).
build/test-copertine: strumenti/prova/test-copertine.c src/copertina.c src/canvas.c src/util.c $(HDR)
	@mkdir -p build
	$(CC_HOST) -std=gnu11 $(DEFS) $(WARN) -Isrc -o $@ strumenti/prova/test-copertine.c src/copertina.c src/canvas.c src/util.c -lm

# Test host delle copertine disegnate (nero puro nei testi e nei toni scuri, nessuno spostamento di grigio).
build/test-copertine-disegnate: strumenti/prova/test-copertine-disegnate.c src/ui.c src/copertina.c src/font.c src/canvas.c src/util.c $(HDR)
	@mkdir -p build
	$(CC_HOST) -std=gnu11 $(DEFS) $(WARN) -Isrc -o $@ strumenti/prova/test-copertine-disegnate.c src/ui.c src/copertina.c src/font.c src/canvas.c src/util.c -lm

# Test host della griglia unica (4 colonne, una sola cella per Libreria e Letti) e controllo che app.c abbia un solo componente.
build/test-griglia: strumenti/prova/test-griglia.c src/copertina.c src/canvas.c src/util.c $(HDR)
	@mkdir -p build
	$(CC_HOST) -std=gnu11 $(DEFS) $(WARN) -Isrc -o $@ strumenti/prova/test-griglia.c src/copertina.c src/canvas.c src/util.c -lm

# Test host delle pagine fisse da 12 (Libreria, Libri letti, ricerca) e della ricerca per titolo o autore.
build/test-pagine12: strumenti/prova/test-pagine12.c src/copertina.c src/canvas.c src/util.c $(HDR)
	@mkdir -p build
	$(CC_HOST) -std=gnu11 $(DEFS) $(WARN) -Isrc -o $@ strumenti/prova/test-pagine12.c src/copertina.c src/canvas.c src/util.c -lm

# Test host del menu della Libreria, del filtro dei libri già letti e della preferenza.
build/test-libreria: strumenti/prova/test-libreria.c src/library.c src/copertina.c src/canvas.c src/util.c src/epub.c $(HDR) $(MINIZ)
	@mkdir -p build
	$(CC_HOST) -std=gnu11 $(DEFS) $(WARN) -Isrc -o $@ strumenti/prova/test-libreria.c src/library.c src/copertina.c src/canvas.c src/util.c src/epub.c $(MINIZ) -lm

# Test host dei titoli della Libreria (2 righe) e del confronto 3 / 4 colonne con i font veri.
build/test-barra: strumenti/prova/test-barra.c src/copertina.c src/font.c src/canvas.c src/util.c $(HDR)
	@mkdir -p build
	$(CC_HOST) -std=gnu11 $(DEFS) $(WARN) -Isrc -o $@ strumenti/prova/test-barra.c src/copertina.c src/font.c src/canvas.c src/util.c -lm

# Test host dell'abbinamento titoli dello storico (spunta "finito"), con titoli finti.
build/test-storico: strumenti/prova/test-storico.c src/library.c src/util.c src/epub.c $(HDR) $(MINIZ)
	@mkdir -p build
	$(CC_HOST) -std=gnu11 $(DEFS) $(WARN) -Isrc -o $@ strumenti/prova/test-storico.c src/library.c src/util.c src/epub.c $(MINIZ) -lm

# Test host di dati/metadati.tsv (titolo e autore corretti): precedenza, ripristino, scrittura atomica, finiti.
build/test-metadati: strumenti/prova/test-metadati.c src/library.c src/util.c src/epub.c $(HDR) $(MINIZ)
	@mkdir -p build
	$(CC_HOST) -std=gnu11 $(DEFS) $(WARN) -Isrc -o $@ strumenti/prova/test-metadati.c src/library.c src/util.c src/epub.c $(MINIZ) -lm

# Iniettore di tasti (uinput) per le catture del Kindle: solo compilazione, nessun accesso al Kindle.
build/iniettore: strumenti/iniettore.c strumenti/iniettore-core.h
	@mkdir -p build
	$(ZIG) cc -target $(TARGET) -mcpu=cortex_a8 -static -O2 -s -std=gnu11 $(WARN) -o $@ strumenti/iniettore.c

build/test-iniettore: strumenti/prova/test-iniettore.c strumenti/iniettore-core.h
	@mkdir -p build
	$(CC_HOST) -std=gnu11 $(WARN) -o $@ strumenti/prova/test-iniettore.c

iniettore: build/iniettore

build/test-menu-toggle: strumenti/prova/test-menu-toggle.c src/library.c src/util.c src/epub.c $(HDR) $(MINIZ)
	@mkdir -p build
	$(CC_HOST) -std=gnu11 $(DEFS) $(WARN) -Isrc -o $@ strumenti/prova/test-menu-toggle.c src/library.c src/util.c src/epub.c $(MINIZ) -lm

build/test-menu-voto: strumenti/prova/test-menu-voto.c src/library.c src/util.c src/epub.c $(HDR) $(MINIZ)
	@mkdir -p build
	$(CC_HOST) -std=gnu11 $(DEFS) $(WARN) -Isrc -o $@ strumenti/prova/test-menu-voto.c src/library.c src/util.c src/epub.c $(MINIZ) -lm

build/test-menu-stato: strumenti/prova/test-menu-stato.c src/library.c src/util.c src/epub.c $(HDR) $(MINIZ)
	@mkdir -p build
	$(CC_HOST) -std=gnu11 $(DEFS) $(WARN) -Isrc -o $@ strumenti/prova/test-menu-stato.c src/library.c src/util.c src/epub.c $(MINIZ) -lm

# Test host del colore degli autori (nero massimo 0x00, pixel più scuro letto con i font veri).
build/test-autori: strumenti/prova/test-autori.c src/font.c src/canvas.c src/util.c $(HDR)
	@mkdir -p build
	$(CC_HOST) -std=gnu11 $(DEFS) $(WARN) -Isrc -o $@ strumenti/prova/test-autori.c src/font.c src/canvas.c src/util.c -lm

test: build/test-iniettore build/test-menu-voto build/test-menu-toggle build/test-menu-stato build/test-voti build/test-tema build/test-copertine build/test-copertine-disegnate build/test-griglia build/test-pagine12 build/test-storico build/test-barra build/test-metadati build/test-autori build/test-libreria
	./build/test-libreria
	sh strumenti/prova/test-libreria.sh
	./build/test-iniettore
	./build/test-metadati
	./build/test-menu-toggle
	./build/test-menu-voto
	./build/test-menu-stato
	! grep -rn "Salva come finito\|Salvato come finito" src
	./build/test-storico
	./build/test-voti
	./build/test-tema
	./build/test-copertine
	./build/test-copertine-disegnate
	./build/test-griglia
	./build/test-pagine12
	sh strumenti/prova/test-pagine12.sh
	sh strumenti/prova/test-barra-pagine.sh
	sh strumenti/prova/test-griglia.sh
	sh strumenti/prova/test-consigli.sh
	./build/test-autori
	sh strumenti/prova/test-autori.sh
	./build/test-barra
	python3 -m unittest tests.test_copertine_kindle tests.test_pagine
	sh strumenti/prova/test-nome.sh

# A quick tour with the books of the Figma Home: grid, Home menu (new collection with the on-screen
# keyboard, add a book to a collection, save as finished, settings), a book: bookmark, go to page,
# bookmarks, search, font size; standby and wake up.
PROVA_TASTI ?= R,M,D,D,D,D,R,D,R,B,M,S,D,D,R,S,D,D,R,R,S,W,R,M,D,S,S,R,M,D,D,S,W,R,M,D,D,D,S,W,M,D,D,D,D,D,D,S,S,L,L,L,L,D,R,B,D,D,R,N,B,S,M,S,M,D,D,D,S,U,R,S,M,D,D,D,D,S,S,M,D,S,D,R,R,R,R,R,S,U,L,L,L,S,D,D,D,D,R,R,S,S,M,D,D,R,B,Z,A,B
prova: build/carbonella-sim build/libri/prova.epub
	rm -rf build/schermate build/base build/libreria && mkdir -p build/base/dati
	cp -r pacchetto/carbonella/fonts pacchetto/carbonella/carbonella.conf pacchetto/carbonella/pagine_carta.tsv build/base/
	echo "nome = Kindle di Simone" > build/base/dati/preferenze.conf
	python3 strumenti/crea-libreria-prova.py build/libri/prova.epub "$(CURDIR)/build/libreria" build/base/dati
	./build/carbonella-sim --base build/base --libri "$(CURDIR)/build/libreria" --sim build/schermate --keys "$(PROVA_TASTI)"
	./build/carbonella-sim --base build/base --sim build/schermate/copertine --copertine
	python3 strumenti/pgm2png.py build/schermate
	python3 strumenti/pgm2png.py build/schermate/copertine

build/libri/prova.epub: strumenti/crea-epub-prova.py
	@mkdir -p build/libri
	python3 strumenti/crea-epub-prova.py $@

dist: build/carbonella
	rm -rf build/pacchetto && mkdir -p build/pacchetto dist
	cp -r pacchetto/carbonella pacchetto/extensions build/pacchetto/
	mkdir -p build/pacchetto/carbonella/bin
	cp build/carbonella build/pacchetto/carbonella/bin/carbonella
	cp CHANGELOG.md build/pacchetto/carbonella/
	sed -i.bak 's/@VERSION@/$(VERSION)/' build/pacchetto/extensions/carbonella/config.xml && rm build/pacchetto/extensions/carbonella/config.xml.bak
	chmod +x build/pacchetto/carbonella/bin/carbonella build/pacchetto/carbonella/*.sh build/pacchetto/extensions/carbonella/bin/*.sh
	cd build/pacchetto && rm -f ../../dist/carbonella-v$(VERSION).zip && zip -qr ../../dist/carbonella-v$(VERSION).zip carbonella extensions
	@ls -l dist/carbonella-v$(VERSION).zip

# Copies the package to /mnt/us (the Kindle's USB drive). Preferences and reading data are kept.
installa: dist
	ssh $(SSH_OPTS) $(KINDLE) "mkdir -p /mnt/us/carbonella /mnt/us/extensions"
	scp -O $(SSH_OPTS) dist/carbonella-v$(VERSION).zip $(KINDLE):/tmp/carbonella.zip
	ssh $(SSH_OPTS) $(KINDLE) "cd /mnt/us && unzip -o -q /tmp/carbonella.zip && rm /tmp/carbonella.zip && chmod +x carbonella/bin/carbonella carbonella/*.sh extensions/carbonella/bin/*.sh && echo 'Brace $(VERSION) installata'"

# Consigli sul prossimo libro: tutto sul Mac. Prima dati-scarica (porta i voti e le letture), poi consigli,
# poi consigli-invia. La cartella libri/ (gli EPUB della libreria) è facoltativa: ripiega su dati/libreria.tsv.
dati-scarica:
	mkdir -p dati
	for f in voti.tsv letture.tsv evidenziazioni.tsv libreria.tsv posizioni.tsv; do \
	  if scp -O $(SSH_OPTS) $(KINDLE):/mnt/us/carbonella/dati/$$f dati/$$f.nuovo 2>/dev/null; then \
	    [ -f dati/$$f ] && ! cmp -s dati/$$f dati/$$f.nuovo && cp dati/$$f dati/$$f.prima; \
	    mv dati/$$f.nuovo dati/$$f; echo "scaricato $$f"; \
	  else rm -f dati/$$f.nuovo; fi; done
	[ -f dati/storico.tsv ] || cp storico/storico.tsv dati/storico.tsv

consigli:
	python3 strumenti/consigli.py --dati dati --libri libri

consigli-invia:
	scp -O $(SSH_OPTS) dati/consigli.tsv $(KINDLE):/mnt/us/carbonella/dati/consigli.tsv

avvia:
	ssh $(SSH_OPTS) $(KINDLE) "/mnt/us/extensions/carbonella/bin/avvia.sh"

log:
	ssh $(SSH_OPTS) $(KINDLE) "cat /mnt/us/carbonella/avvio.log; cat /mnt/us/carbonella/carbonella.log"

diagnosi:
	KINDLE=$(KINDLE) sh strumenti/diagnosi-kindle.sh

clean:
	rm -rf build dist

.PHONY: all sim iniettore test prova dist installa dati-scarica consigli consigli-invia avvia log diagnosi clean
