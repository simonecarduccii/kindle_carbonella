#!/bin/bash
# Carbonella - porta sul Kindle i libri di Apple Books (da usare sul Mac).
#
#   strumenti/libreria-apple-books.sh [CARTELLA]            prepara gli EPUB in CARTELLA
#   strumenti/libreria-apple-books.sh [CARTELLA] --kindle   ...e li copia sul Kindle (ssh "kindle")
#
# CARTELLA di default: ~/Desktop/Carbonella-libri.
#
# Apple Books tiene gli EPUB come cartelle ("Libro.epub/" con dentro mimetype, META-INF, OEBPS...),
# che il Kindle non sa aprire: qui ognuna diventa di nuovo un file .epub vero (zip con "mimetype"
# per primo e non compresso, come vuole lo standard). Il file si chiama "Nome Cognome - Titolo.epub",
# così Carbonella mette l'autore nell'ordine giusto.
#
# Non si possono portare:
#   - i libri comprati su Apple Books (protetti da DRM FairPlay: META-INF/sinf.xml), che vengono solo
#     elencati alla fine;
#   - i PDF (Carbonella legge solo EPUB e TXT).
# Un libro già presente in CARTELLA non viene rifatto. Sul Kindle si copia solo quello che manca.

set -u
DEST="${1:-$HOME/Desktop/Carbonella-libri}"
[ "${1:-}" = "--kindle" ] && DEST="$HOME/Desktop/Carbonella-libri"
KINDLE=0
for a in "$@"; do [ "$a" = "--kindle" ] && KINDLE=1; done

SOURCES=(
    "$HOME/Library/Mobile Documents/iCloud~com~apple~iBooks/Documents"
    "$HOME/Library/Containers/com.apple.BKAgentService/Data/Documents/iBooks/Books"
)

mkdir -p "$DEST" || exit 1
ok=0; skipped=0; drm=(); bad=()

# Text of the first <tag>...</tag> in an OPF, entities and newlines cleaned.
opf_field() {
    sed -n "s|.*<$2[^>]*>\([^<]*\)</$2>.*|\1|p" "$1" | head -1 |
        sed -e 's/&amp;/\&/g' -e "s/&apos;/'/g" -e 's/&quot;/"/g' -e 's/[\/:]/-/g' -e 's/^ *//' -e 's/ *$//'
}

# The Kindle's disk is FAT: no ? : * " < > | \ / in file names, nor a final dot or space.
fat_name() {
    printf '%s' "$1" | sed -e 's/[:\/]/-/g' -e 's/[?*"<>|]//g' -e 's/[. ]*$//' -e 's/  */ /g'
}

# "Cognome, Nome" -> "Nome Cognome"
fix_author() {
    case "$1" in
        *,*) echo "$(echo "${1#*,}" | sed 's/^ *//') ${1%%,*}" ;;
        *) echo "$1" ;;
    esac
}

export_dir() {
    local src="$1"
    if [ -f "$src/META-INF/sinf.xml" ] || [ -f "$src/META-INF/rights.xml" ]; then
        drm+=("$(basename "$src")"); return
    fi
    local opf
    opf=$(sed -n 's:.*full-path="\([^"]*\)".*:\1:p' "$src/META-INF/container.xml" 2>/dev/null | head -1)
    if [ -z "$opf" ] || [ ! -f "$src/$opf" ]; then bad+=("$(basename "$src")"); return; fi
    local title author name out
    title=$(opf_field "$src/$opf" dc:title)
    author=$(fix_author "$(opf_field "$src/$opf" dc:creator)")
    [ -z "$title" ] && title=$(basename "$src" .epub)
    name="$title"; [ -n "$author" ] && name="$author - $title"
    name=$(fat_name "$name")
    out="$DEST/$name.epub"
    if [ -e "$out" ]; then skipped=$((skipped + 1)); return; fi
    local tmp="$DEST/.carbonella-$$.epub"
    rm -f "$tmp"
    if [ -f "$src/mimetype" ]; then
        (cd "$src" && zip -q -X -0 "$tmp" mimetype && zip -q -X -r -9 "$tmp" . -x mimetype -x '.*' -x 'iTunesMetadata*.plist')
    else
        printf 'application/epub+zip' > "$DEST/mimetype"
        (cd "$DEST" && zip -q -X -0 "$tmp" mimetype) && rm -f "$DEST/mimetype"
        (cd "$src" && zip -q -X -r -9 "$tmp" . -x '.*' -x 'iTunesMetadata*.plist')
    fi
    if [ $? -eq 0 ]; then mv "$tmp" "$out"; ok=$((ok + 1)); echo "  + $name"; else rm -f "$tmp"; bad+=("$name"); fi
}

for dir in "${SOURCES[@]}"; do
    [ -d "$dir" ] || continue
    echo "Da: $dir"
    while IFS= read -r -d '' book; do
        if [ -d "$book" ]; then
            export_dir "$book"
        elif [ -f "$book" ]; then
            if unzip -l "$book" 2>/dev/null | grep -q 'META-INF/sinf.xml'; then drm+=("$(basename "$book")"); continue; fi
            b="$(fat_name "$(basename "$book" .epub)").epub"
            if [ -e "$DEST/$b" ]; then skipped=$((skipped + 1)); else cp "$book" "$DEST/$b" && ok=$((ok + 1)) && echo "  + $b"; fi
        fi
    done < <(find "$dir" -maxdepth 2 -iname '*.epub' -print0)
done

echo
echo "Pronti in $DEST: $ok nuovi, $skipped già fatti ($(du -sh "$DEST" | cut -f1) in tutto)."
if [ ${#drm[@]} -gt 0 ]; then
    echo "Protetti da DRM, non si possono portare (${#drm[@]}):"
    printf '  - %s\n' "${drm[@]}"
fi
if [ ${#bad[@]} -gt 0 ]; then
    echo "Non riusciti (${#bad[@]}):"
    printf '  - %s\n' "${bad[@]}"
fi

if [ $KINDLE -eq 1 ]; then
    echo
    echo "Copio sul Kindle in /mnt/us/documents (solo quelli che mancano)..."
    have=$(ssh kindle 'ls /mnt/us/documents' 2>/dev/null) || { echo "Kindle non raggiungibile (ssh kindle)."; exit 1; }
    sent=0
    for f in "$DEST"/*.epub; do
        [ -e "$f" ] || continue
        b=$(basename "$f")
        if ! printf '%s\n' "$have" | grep -qxF "$b"; then
            scp -q "$f" "kindle:/mnt/us/documents/" && sent=$((sent + 1)) && echo "  > $b"
        fi
    done
    echo "Copiati $sent libri. Spazio libero sul Kindle: $(ssh kindle 'df -h /mnt/us | tail -1' | awk '{print $4}')"
fi
