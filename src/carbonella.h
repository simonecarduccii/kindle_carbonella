/*
 * Brace (internal name: carbonella) - shared declarations.
 *
 * The program is split in small modules:
 *   util.c     config files, UTF-8, logging, clock
 *   canvas.c   an in-memory 600x800 image and drawing primitives
 *   display.c  sends the canvas to the e-ink screen (or to PGM files in the simulator)
 *   input.c    reads the Kindle keys from /dev/input (or from a script in the simulator)
 *   font.c     TrueType fonts (stb_truetype) with a glyph cache
 *   epub.c     opens EPUB and TXT files, turns XHTML into simple styled blocks
 *   layout.c   line breaking, justification, pagination
 *   library.c  finds the books, remembers positions and reading sessions
 *   app.c      screens (library, reader, menus) and main()
 */
#ifndef CARBONELLA_H
#define CARBONELLA_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define CARBONELLA_VERSION "1.2.1"

/* ------------------------------------------------------------------ util */

extern volatile int g_quit;  /* set by SIGTERM/SIGINT */
extern volatile int g_power; /* 1 = the Kindle is going to sleep (SIGUSR1), 2 = it woke up (SIGUSR2) */

void log_msg(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
double now_ms(void);
void *xmalloc(size_t n);
void *xcalloc(size_t n, size_t m);
void *xrealloc(void *p, size_t n);
char *xstrdup(const char *s);
char *read_file(const char *path, size_t *len); /* NUL-terminated, NULL on error */
int write_file_atomic(const char *path, const char *data, size_t len);
int mkdir_p(const char *path);

/* Decodes one UTF-8 code point from s (at most n bytes). Returns bytes used (>=1). */
int utf8_decode(const unsigned char *s, size_t n, uint32_t *cp);
int utf8_encode(uint32_t cp, char *out); /* returns bytes written (1..4) */
int utf8_valid(const char *s, size_t n);
char *latin1_to_utf8(const char *s, size_t n, size_t *out_len);

/* Settings: "key = value" lines, '#' comments. */
#define MAX_SETTINGS 64
typedef struct {
    int n;
    char *key[MAX_SETTINGS];
    char *val[MAX_SETTINGS];
} Settings;

void settings_load(Settings *s, const char *path); /* adds/overrides */
const char *settings_get(const Settings *s, const char *key, const char *def);
int settings_int(const Settings *s, const char *key, int def);
void settings_set_int(Settings *s, const char *key, int v);
int settings_save(const Settings *s, const char *path, const char *header);

/* ---------------------------------------------------------------- canvas */

/* Values are "ink": 0 = paper, 255 = full ink. The canvas works in this logical scale; the
 * E-ink theme of Brace maps it to the screen only at the end (tema_rgb), so nothing ever reaches the
 * display as pure white or pure black.
 *
 * E-ink theme (Brace, Dec 2026): paper #FAFAFA, ink #1A1A1A, and a scale of 16 greys between them.
 * Grey i (0..15) is TEMA_TONO(i) = #FAFAFA - i * (#FAFAFA - #1A1A1A) / 15; logical ink i * 17 is
 * exactly grey i. Every colour of the interface is one of the tokens below. */
#define TEMA_CARTA_RGB 0xFAFAFAu      /* paper */
#define TEMA_INCHIOSTRO_RGB 0x1A1A1Au /* ink */
#define TEMA_CARTA 0xFA               /* grey level of the paper */
#define TEMA_INCHIOSTRO 0x1A          /* grey level of the ink */
#define TEMA_GRIGI 16                 /* greys in the scale, paper and ink included */
#define TEMA_TONO(i) ((uint8_t)(TEMA_CARTA - ((i) * (TEMA_CARTA - TEMA_INCHIOSTRO) + 7) / 15))
#define TEMA_INK(i) ((uint8_t)((i) == 15 ? 254 : (i) * 17)) /* logical ink of grey i (the last, ink, is 254) */
#define G_NERO_PURO 255 /* pure black on screen (0): only the texts of the Libreria and the cover files */

/* Grey level (0x1A..0xFA) shown on screen for a logical ink value. */
static inline uint8_t tema_rgb(uint8_t ink)
{
    if (ink == G_NERO_PURO)
        return 0x00;
    if (ink == 254)
        return TEMA_INCHIOSTRO;
    return (uint8_t)(TEMA_CARTA - ((int)ink * (TEMA_CARTA - TEMA_INCHIOSTRO) + 127) / 255);
}

/* Logical tokens, as greys of the scale (Figma "E-ink" styles: the names stay). */
#define G_CARTA TEMA_INK(0)     /* paper, #FAFAFA */
#define G_LEGGERO TEMA_INK(3)   /* grey 3 */
#define G_VELO TEMA_INK(4)      /* grey 4 */
#define G_FUMO TEMA_INK(5)      /* grey 5 */
#define G_SMOG TEMA_INK(6)      /* grey 6 */
#define G_CENERE TEMA_INK(9)    /* grey 9 */
#define G_GRAFITE TEMA_INK(13)  /* grey 13 */
#define G_NERO TEMA_INK(15)     /* ink, #1A1A1A */

#define INK_PAPER G_CARTA
#define INK_BLACK G_NERO
#define INK_AUTHOR G_NERO_PURO /* names and surnames of the authors, everywhere: full black of the display (0) */
#define INK_DARK G_GRAFITE /* secondary text */
#define INK_MID G_CENERE   /* separators */

typedef struct {
    int w, h;
    uint8_t *px;
    int cx0, cy0, cx1, cy1; /* clip rectangle: drawing only happens inside it */
} Canvas;

typedef struct {
    int x, y, w, h;
} Rect;

void canvas_init(Canvas *c, int w, int h);
void canvas_clear(Canvas *c, uint8_t ink);
void canvas_fill(Canvas *c, int x, int y, int w, int h, uint8_t ink);
void canvas_frame(Canvas *c, int x, int y, int w, int h, int thick, uint8_t ink);
void canvas_hline(Canvas *c, int x, int y, int w, int thick, uint8_t ink);
/* Blends an 8-bit coverage mask with the given ink. */
void canvas_blit_mask(Canvas *c, int x, int y, const uint8_t *mask, int mw, int mh, uint8_t ink);
void canvas_clip(Canvas *c, int x, int y, int w, int h); /* drawing outside is ignored */
void canvas_noclip(Canvas *c);
/* Anti-aliased shapes (4x4 samples per pixel), coordinates in float pixels. */
void canvas_disc(Canvas *c, float cx, float cy, float r, uint8_t ink);
void canvas_ring(Canvas *c, float cx, float cy, float r, float thick, uint8_t ink); /* r = outer radius */
void canvas_crescent(Canvas *c, float cx, float cy, float r, float cx2, float cy2, float r2, uint8_t ink);
void canvas_polygon(Canvas *c, const float *xy, int n, uint8_t ink); /* n points, even-odd */
void canvas_polyline(Canvas *c, const float *xy, int n, float thick, uint8_t ink);
void canvas_rectf(Canvas *c, float x, float y, float w, float h, uint8_t ink);
int canvas_save_pgm(const Canvas *c, const char *path);

/* --------------------------------------------------------------- display */

typedef enum { REFRESH_PARTIAL, REFRESH_FULL } RefreshKind;

int display_open(const char *sim_dir); /* sim_dir NULL = real Kindle framebuffer */
void display_close(void);
/* Copies the given area of the canvas to the screen and refreshes it. */
void display_update(const Canvas *c, Rect area, RefreshKind kind);
int display_width(void);
int display_height(void);
void display_set_flash_mode(const char *mode);

/* ----------------------------------------------------------------- input */

typedef enum {
    K_NONE = 0,
    K_UP, K_DOWN, K_LEFT, K_RIGHT, K_SELECT,
    K_NEXT, K_PREV, /* page keys on the sides */
    K_HOME, K_MENU, K_BACK, K_KEYBOARD,
    K_TIMEOUT,      /* no key within the given time */
    K_SLEEP, K_WAKE, /* power button / standby (from carbonella.sh via SIGUSR1/SIGUSR2) */
    K_QUIT,         /* end of simulator script */
} Key;

int input_open(const char *sim_script); /* sim_script NULL = /dev/input */
void input_close(void);
/* Waits for a key, at most timeout_ms (-1 = forever). raw_code gets the Linux key code. */
Key input_wait(int timeout_ms, int *raw_code);
const char *key_name(Key k);

/* ------------------------------------------------------------------ font */

typedef enum {
    FACE_REGULAR = 0, FACE_ITALIC = 1, FACE_BOLD = 2, FACE_BOLD_ITALIC = 3, /* Literata: reading, titles */
    FACE_MONO = 4, FACE_MONO_MEDIUM = 5,                                   /* IBM Plex Mono: interface */
    FACE_SANS = 6, FACE_SANS_MEDIUM = 7,                                   /* IBM Plex Sans: menus */
    FACE_SEMIBOLD = 8,                                                     /* Literata: cover titles */
    FACE_MONO_BOLD = 9,                                                    /* covers (Einaudi, Feltrinelli) */
    FACE_BODONI = 10,                                                      /* Libre Bodoni: Sellerio cover */
    FACE_BASK = 11, FACE_BASK_ITALIC = 12,                                 /* Libre Baskerville: covers */
    FACE_COUNT
} Face;

int font_load(const char *dir); /* loads Literata-*.ttf from dir */
/* Advance of a code point in 1/64 px, including kerning with the previous code point (0 = none). */
int font_advance(Face f, int size, uint32_t prev, uint32_t cp);
/* Draws one code point with its origin on the baseline at (x/64, y). */
void font_draw(Canvas *c, Face f, int size, int x64, int baseline, uint32_t cp, uint8_t ink);
int font_ascent(Face f, int size);
int font_descent(Face f, int size); /* positive */
/* Width of a UTF-8 string in pixels. */
int font_text_width(Face f, int size, const char *s);
/* Draws a UTF-8 string; returns the x after it. Truncates with "…" past max_w (if > 0). */
int font_draw_text(Canvas *c, Face f, int size, int x, int baseline, const char *s, uint8_t ink, int max_w);

/* -------------------------------------------------------------------- ui */

extern int g_battery_pct; /* "Mostra percentuale batteria": the % next to the battery icon */
extern int g_sim; /* simulator: fixed clock (21:40) and battery (100%), as in the Figma frames */

typedef enum { ICON_NONE, ICON_ARROW, ICON_PLUS, ICON_MINUS, ICON_CHECK_OFF, ICON_CHECK_ON } MenuIcon; /* CHECK: a small box, with a tick when on */

int ui_baseline(Face f, int size, float top, float lh);
void ui_wifi_refresh(void);
int ui_battery_poll(Canvas *c, Rect *r); /* the charger came or went: battery redrawn, 1 */
void ui_wifi_glyph(Canvas *c, int x, int y, int strong, int slash, uint8_t ink, uint8_t dim);
void ui_clock(char *out, size_t n);
/* Top bar (48 px). center: small text in the middle or NULL; bar: 0..1 progress on the bottom edge, <0 none. */
void ui_header(Canvas *c, const char *left, const char *center, double bar);
/* Reading footer anchored at y_bottom: texts (any can be NULL) and a 3 px progress bar. */
void ui_progress(Canvas *c, int x, int w, int y_bottom, const char *left, const char *center, const char *right,
                 double frac, uint8_t track);
void ui_menu_row(Canvas *c, int x, int y, int w, const char *label, const char *value, MenuIcon icon, int focus);
void ui_title(Canvas *c, int y, const char *title);
void ui_group_label(Canvas *c, int x, float top, const char *label);
/* Wrapped text, at most max_lines (the last one ends with "…"). Returns the number of lines. */
int ui_text_block(Canvas *c, Face f, int size, float lh, int x, float top, int w, int max_lines, const char *s,
                  uint8_t ink, int count_only);
int cover_model_for(const char *title, const char *author, const char *publisher); /* 0..5 */
float cover_title_px(int model); /* body of the title on the 600 x 800 model */
/* lines the title takes in the model (px 0 = the current body); *cut = 1 if it needs more than the model allows ("…") */
int cover_title_lines(int model, float px, const char *title, int *cut);
void cover_describe(const char *title, const char *author, const char *publisher, char *out, size_t n);
void cover_draw(Canvas *c, float x, float y, float w, float h, const char *title, const char *author,
                const char *publisher, float border);
/* Copertine originali pre-generate (src/copertina.c): 1 se disegnate, 0 se manca il file (poi cover_draw).
 * <id>.g4 e <id>.m4: intestazione (larghezza, altezza reali, 4 byte little-endian ciascuna) e pixel a 4 bit.
 * Altezza fissa per tutte (.m4 = la copertina nella cella della Libreria, .g4 = a schermo grande). */
#define COVER_G4_H 320
#define COVER_M4_H 216
#define COVER_MAX_DIM 1024
void cover_id(const char *path, char *out, size_t n);
void cover_fit(int bw, int bh, int sw, int sh, int *w, int *h); /* scala per intero nel riquadro, mai ritagliata */
int text_two_lines(int maxw, int (*wd)(const char *), const char *s, char *l1, char *l2, size_t n); /* titolo su 2 righe, "..." */
/* La griglia unica di Brace (Libreria e Letti): 4 colonne nella colonna di testo (x 32..568), cella 3:4 come i modelli
 * delle copertine disegnate (600 x 800), sotto la copertina il titolo (2 righe) e una riga piccola. */
#define GRID_COLS 4
#define GRID_GAP 16
#define GRID_CELL_W(cols) ((536 - ((cols) - 1) * GRID_GAP) / (cols)) /* la cella con `cols` colonne: un solo componente */
#define GRID_CELL_H(cols) ((GRID_CELL_W(cols) * 4 + 2) / 3)
#define GRID_W GRID_CELL_W(GRID_COLS)
#define GRID_H GRID_CELL_H(GRID_COLS)
#define DESK_COLS 3 /* la Scrivania: la stessa cella a 3 colonne (168 x 224) */
#define GRID_CAP 38 /* sotto la copertina: due righe piccole, autore e pagine */
#define GRID_TEXT_END 37 /* dove finiscono le due righe di testo, sotto il bordo della copertina */
#define GRID_ROW_GAP 14  /* un po' di aria tra il testo e i libri della riga dopo (con GRID_CAP: 15 px in tutto) */
#define GRID_PITCH (GRID_H + GRID_CAP + GRID_ROW_GAP)
#define GRID_INK_AUTHOR INK_AUTHOR /* sotto la copertina: l'autore in nero massimo (0 sullo schermo) */
#define GRID_INK_PAGES G_GRAFITE    /* e "N pagine" nel grigio scuro già usato per i testi secondari */
#define GRID_READ_ROWS 3 /* Libri letti: 4 colonne x 3 righe per pagina */
#define GRID_READ_PER_PAGE (GRID_COLS * GRID_READ_ROWS)
#define GRID_PER_PAGE GRID_READ_PER_PAGE /* ogni pagina (Libreria, Libri letti, ricerca) ha sempre queste 12 celle, anche l'ultima */
#define GRID_PAGE_Y 122 /* la prima riga della griglia di una pagina */
#define GRID_STEP (GRID_W + GRID_GAP)
/* Sotto la copertina: l1 = autore, l2 = "N pagine" se le pagine si conoscono, l3 = "N%" letto (1..100, da posizioni.tsv;
 * -1 = manca, 0 = niente: vuoto, mai "0%"). Mai il titolo, mai dati inventati. */
void grid_caption(const char *author, int pages, int percent, char *l1, char *l2, char *l3, size_t n);
/* La seconda riga sotto la copertina: pagine (Libreria), pagine e % letta (Scrivania), data di fine (Libri letti). */
enum { GRID_SUB_PAGES, GRID_SUB_PERCENT, GRID_SUB_DATE };
/* "gg/mm/aaaa" se si conosce il giorno (prec 3) e la data è vera (> 1: 1 = letto, data ignota); altrimenti vuoto. */
void read_date_str(long long t, int prec, char *out, size_t n);
/* Libri letti: l1 = autore, l2 = data di fine (vuota se manca); mai pagine né percentuale. */
void grid_caption_read(const char *author, long long t, int prec, char *l1, char *l2, size_t n);
/* Tile con un conteggio: il numero allineato al bordo interno destro (a *count_x), il nome a sinistra con al massimo
 * *name_max px (almeno TILE_CAP_GAP px di spazio tra i due; senza numero, tutta la larghezza). */
#define TILE_CAP_GAP 8
Rect desk_cell_rect(int k, int y0); /* la cella k della Scrivania (3 colonne): la stessa per il tile Libreria e per ogni libro */
void tile_caption_pos(int w, int namew, int countw, int *count_x, int *name_max);
/* Pagine di una lista (Libri letti): quante, il passo del tasto di pagina (+1 avanti, -1 indietro, 0 altri tasti),
 * la pagina dopo il passo (senza uscire dai limiti), e l'indicatore "1/3" (vuoto se la pagina è una sola). */
int page_count(int n, int per_page);
int page_slice(int n, int per_page, int page, int *start); /* quanti libri ha la pagina (0..per_page, 0 se fuori limite), il primo in *start */
int book_matches(const char *title, const char *author, const char *query); /* ricerca: la parola sta nel titolo o nell'autore, maiuscole indifferenti */
const char *find_ci(const char *hay, size_t hn, const char *needle, size_t nn, size_t from);
int page_step(Key k);
int page_move(int page, int pages, int step);
void page_indicator(int page1, int pages, char *out, size_t n);
/* Libri letti per annata: su (-1) e giù (+1) cambiano sempre anno, gli altri tasti 0; year_page = la prima pagina dell'anno
 * vicino (dir -1 più recente, +1 più vecchio) tra le pagine con gli anni year[0..np), o -1 se non c'è. */
int read_year_step(Key k);
/* Su (dir -1) e giù (+1) nella pagina di n libri a `cols` colonne: la nuova selezione nella stessa colonna (se la colonna
 * non esiste nell'ultima riga, l'ultimo libro); -1 se si esce dalla prima o dall'ultima riga = cambia anno. */
int grid_row_move(int n, int cols, int sel, int dir);
int year_page(const int *year, int np, int p, int dir);
void read_header(int year, int nbooks, int part, int parts, char *out, size_t n); /* "2024 · 14 libri · 1/2" */
void page_arrows(int page1, int pages, char *prev, char *next, size_t n);          /* "‹ precedente" / "seguente ›" */
Rect grid_cell_rect_n(int cols, int i, int y0); /* la cella i (da 0, per righe di `cols`) con la prima riga a y0 */
#define grid_cell_rect(i, y0) grid_cell_rect_n(GRID_COLS, i, y0)
Rect cover_cell_rect_n(int w, int h, int x, int y); /* dove si disegna la copertina nella cella (x, y) w x h: la cella intera */
#define cover_cell_rect(x, y) cover_cell_rect_n(GRID_W, GRID_H, x, y)
/* Disegna la copertina nel riquadro (x, y, w, h): intera, in proporzione, centrata; in *out il rettangolo usato. */
int cover_file_draw(Canvas *c, const char *dir, const char *book_path, float x, float y, float w, float h, Rect *out);

/* ------------------------------------------------------------------ book */

/* Per-byte style flags of chapter text. */
#define ST_ITALIC 1
#define ST_BOLD 2

typedef enum {
    BLK_PARA,     /* normal paragraph, justified, first-line indent */
    BLK_PARA_NOINDENT,
    BLK_CENTER,   /* centred text */
    BLK_HEADING1, /* chapter title */
    BLK_HEADING2,
    BLK_SEPARATOR /* scene break / hr */
} BlockKind;

typedef struct {
    uint32_t start, end; /* byte range in Chapter.text */
    uint8_t kind;
} Block;

typedef struct {
    char *text;     /* UTF-8, no newlines */
    uint8_t *style; /* one flag byte per text byte */
    uint32_t len, cap;
    Block *blocks;
    int nblocks, capblocks;
} Chapter;

typedef struct {
    char *title;
    int spine; /* spine index it points to */
} TocEntry;

typedef struct Book {
    char *path;
    char *title, *author, *language;
    int is_txt;
    int nspine;
    char **spine_href;     /* zip entry names */
    uint32_t *spine_size;  /* uncompressed sizes, for the progress percentage */
    uint64_t total_size;
    TocEntry *toc;
    int ntoc;
    void *zip; /* mz_zip_archive* */
} Book;

Book *book_open(const char *path);
void book_close(Book *b);
/* Reads only title/author (fast path for the library). Returns 0 on success. */
/* Reads title, author and publisher (dc:publisher, "" if missing) without opening the chapters. */
void book_clean_title(char *t); /* drops trailing "(…)" notes: edition, publisher, language */
/* print_pages: pages of the paper edition from the EPUB page list, 0 if the book has none. */
int book_peek_meta(const char *path, char **title, char **author, char **publisher, long long *text_bytes,
                   int *print_pages);
/* Loads and parses one spine item. Returns NULL on error. */
Chapter *book_chapter(Book *b, int spine);
void chapter_free(Chapter *c);

/* ---------------------------------------------------------------- layout */

typedef struct {
    int width, height;     /* screen */
    int margin_x, margin_top, margin_bottom;
    int size;              /* body text px */
    int line_pct;          /* line height in % of size */
    int justify;
    int indent;            /* first-line indent in px */
    int hyphenate;         /* Italian hyphenation (sillabazione) */
} LayoutParams;

typedef struct {
    int block;
    uint32_t pos; /* byte offset in chapter text */
} TextPos;

typedef struct {
    TextPos *starts;
    int n, cap;
} Pagination;

/* Lays out one page from 'from'. If c is non-NULL draws it. Returns the start of the next page;
 * next.block == ch->nblocks means end of chapter. */
TextPos layout_page(const LayoutParams *lp, const Chapter *ch, TextPos from, Canvas *c);
void paginate(const LayoutParams *lp, const Chapter *ch, Pagination *out);
int pagination_find(const Pagination *p, uint32_t pos); /* page that contains byte pos */
/* Highlighting (Simone, 18 nov). While a page is drawn, layout_words (if set) receives every word with
 * its box, and the byte ranges in layout_marks are drawn as a selection (white on #222) or as a saved
 * highlight (2 px underline). */
typedef struct {
    uint32_t start, end; /* bytes of the word in Chapter.text */
    int x0, x1, top, lh; /* box on the page: line top and line height */
} WordBox;
typedef struct {
    WordBox *w;
    int n, cap;
} WordList;
enum { MARK_SELECTION = 1, MARK_SAVED = 2 };
typedef struct {
    uint32_t start, end;
    int kind;
} TextMark;
extern WordList *layout_words;
extern const TextMark *layout_marks;
extern int layout_nmarks;
/* Italian syllables: marks pts[i] = 1 where a word of n code points may be split before letter i. */
void hyphen_points_it(const uint32_t *cps, int n, uint8_t *pts);

/* --------------------------------------------------------------- library */

typedef struct {
    char *path;
    char *title, *author;
    char *publisher; /* dc:publisher, "" if unknown: picks the cover model */
    long long size, mtime;
    /* saved position */
    int spine;
    uint32_t pos;
    int percent;      /* -1 = never opened */
    long long last_read;
    long long text_bytes; /* size of the text (uncompressed XHTML), to estimate pages */
    int pages;            /* estimated pages, 0 = unknown */
    /* Pages of the printed (paper) edition, for the Home. 0 = unknown. From pagine_carta.tsv (checked
     * by hand on catalogues) or else from the EPUB's own page list. Never the on-screen pages. */
    int print_pages;
    int print_pages_epub;  /* the EPUB page list alone (cached in libreria.tsv) */
    char *print_edition;   /* "Einaudi 2011, ISBN …" from pagine_carta.tsv, "" if unknown */
    int desk;              /* "Scrivania" (books in evidence on the Home): 1..DESK_MAX = its place, 0 = no */
    int rating2;           /* rating in half stars 0..10 (7 = 3.5 stars), 0 = none: dati/voti.tsv, else storico*2 */
    int finished_hist;     /* 1 = the history lists it (exact title key): the tick on the cover */
    int edited;            /* 1 = title, author and/or pages come from dati/metadati.tsv, not from the EPUB */
    int book_pages;        /* pages of the paper edition for the line under the cover: metadati.tsv, else pagine.tsv, 0 = unknown */
    char *epub_title, *epub_author; /* the EPUB's own, set by metadata_apply(): voti/scrivania lines saved under them still match */
} LibEntry;

/* A book of Simone's reading history (dati/storico.tsv), with or without its EPUB on the Kindle. */
typedef struct {
    char *title, *author, *publisher;
    long long finished_at; /* when it was finished (local noon of that day), 0 = unknown */
    int finished_prec;     /* what the date says: 3 = day, 2 = month, 1 = year only, 0 = unknown */
    int pages;             /* paper pages, 0 = unknown */
    int rating;            /* 0..5, 0 = none */
    int rating2;           /* in half stars 0..10: voti.tsv wins over storico*2 */
    LibEntry *book;        /* its EPUB in the library, NULL if not on the Kindle */
} HistEntry;

/* A paper book Simone owns at home (dati/cartacei.tsv, "Libri cartacei"), with or without its EPUB. */
typedef struct {
    char *title, *author, *publisher;
    int pages;      /* pages of his copy, 0 = unknown */
    char *isbn;     /* "" if unknown */
    char *place;    /* where it is at home (shelf, room), "" if unknown */
    LibEntry *book; /* its EPUB in the library, NULL if not on the Kindle */
} PaperEntry;

typedef struct {
    LibEntry *e;
    int n, cap;
    HistEntry *hist; /* reading history, newest first */
    int nhist;
    PaperEntry *paper; /* paper books at home, by author's surname (author_sort_key) */
    int npaper;
} Library;

/* base_dir: where carbonella.conf and the shipped pagine_carta.tsv are (dati/pagine_carta.tsv wins). */
void library_scan(Library *lib, const char *books_dir, const char *data_dir, const char *base_dir);
void library_free(Library *lib);
/* Rating in half stars (0..10, 0 = none), saved at once in dati/voti.tsv (title, author, rating2, path: the path is the
 * stable key, the title only a fallback for old lines). The
 * caller keeps e->rating2 in step: rating_set() sets it. 0 = done, -1 = could not write the file. */
int rating_set(const char *data_dir, LibEntry *e, int rating2);
void ratings_apply(Library *lib, const char *data_dir); /* library_scan() runs these two; public for the host tests */
void desk_load(Library *lib, const char *data_dir);
/* "3,5 stelle" (Italian decimal comma), "1 stella", "Nessun voto" for 0. */
static inline void rating_text(int r2, char *out, size_t n)
{
    if (r2 <= 0)
        snprintf(out, n, "Nessun voto");
    else if (r2 == 2)
        snprintf(out, n, "1 stella");
    else if (r2 % 2)
        snprintf(out, n, "%d,5 stelle", r2 / 2);
    else
        snprintf(out, n, "%d stelle", r2 / 2);
}
/* One step of half a star, clamped to 0..10. */
static inline int rating_step(int r2, int dir)
{
    r2 += dir > 0 ? 1 : -1;
    return r2 < 0 ? 0 : r2 > 10 ? 10 : r2;
}
/* dati/pagine.tsv (percorso, pagine, fonte; from strumenti/pagine.py) gives book_pages; dati/metadati.tsv (percorso, titolo,
 * autore, pagine; the 4th column is optional, empty = pagine.tsv or none): title, author and pages corrected on the Kindle, they win over the
 * EPUB's (an empty field keeps the EPUB's). Never edits the EPUB. The file only grows: the last line of a book
 * wins and a line with all fields empty is "Ripristina" (the pages too). A dated copy (metadati.tsv.AAAAMMGG.bak) is made
 * before the first write of the day. metadata_apply() runs inside library_scan(). */
void metadata_apply(Library *lib, const char *data_dir); /* also reads pagine.tsv */
int metadata_set(const char *data_dir, const char *path, const char *title, const char *author, int pages);
/* metadata_set, then the list takes the new title/author at once; on failure nothing changes. */
int library_metadata_set(Library *lib, const char *data_dir, const char *path, const char *title, const char *author, int pages);
/* "Pagine del cartaceo": saves the paper pages typed by hand in dati/pagine_carta.tsv (0 = remove). */
int print_pages_set(const char *data_dir, LibEntry *e, int pages);
void library_save_positions(const Library *lib, const char *data_dir);
LibEntry *library_find(Library *lib, const char *path);
void title_key(const char *s, char *out, size_t n);
int library_mark_finished(Library *lib);
void library_ghost(LibEntry *g, const HistEntry *h); /* a history line without its EPUB, as a finished entry */
#define FINISH_PROMPT_PERCENT 85 /* "Segna come finito?" from here on */
int finish_prompt_due(int percent, int finished_hist);
/* Rows of the book menu ("Home menu"): ids of the enum below, in order, for a section (HM_*) and the state of the book.
 * The finish row is one: "Rimuovi dai libri finiti" if finished, "Segna come finito" if not. Returns the row count. */
#define LABEL_MARK_FINISHED "Segna come finito"
/* Finished = in the history, or read to 100% (end of the book, or marked by hand): the same book is in Libri letti. */
static inline int book_finished(const LibEntry *e) { return e->finished_hist || e->percent >= 100; }
enum { HM_LEGACY, HM_DESK, HM_LIBRARY, HM_READ }; /* HM_READ: Libri letti */
enum { R_PUT, R_NEWCOLL, R_ADDCOLL, R_UNDESK, R_FINISHED, R_ARCHIVE, R_RATING, R_GOAL, R_SORT, R_SETTINGS, R_EDIT, R_RESTORE, R_UNFINISH };
int home_menu_ids(int mode, int finished, int *ids);
/* Menu della Libreria (il Menu col riquadro sul titolo, non il menu del libro): "Passa alla libreria cartacea" (dentro la cartacea:
 * "Passa alla libreria digitale"), "Consigliami dei libri", la spunta "Mostra libri già letti". Dentro la cartacea solo la prima. */
enum { SM_SEARCH, SM_SWITCH, SM_ADVICE, SM_SHOWREAD };
int shelf_menu_ids(int paper, int *ids);
const char *shelf_menu_label(int id, int paper);
int shelf_visible(int finished, int show_read); /* un libro finito (book_finished) compare nella Libreria digitale solo se la spunta è accesa */
#define PREF_SHOW_READ "mostra_letti" /* preferenze.conf: 1 = mostra (default), 0 = nascondi i libri già letti */
int submenu_closed(int result);
#define HM_RESCAN 6 /* home_menu: Impostazioni asked to scan the books again (1 = something changed, same screen) */
int menu_leaves(int m);
int menu_sel_after(int sel, int n, int found);
int storico_mark_finished(const char *data_dir, const char *title, const char *author, const char *publisher,
                          int pages, long long when); /* 1 written, 0 same or later date already there, -1 error */
int storico_unfinish(const char *data_dir, const char *title, const char *author, long long finished_when,
                     long long now); /* 1 done (line archived in storico_archivio.tsv), -1 error */
/* Marks the book finished everywhere: its line in storico.tsv (dated `now`; an older date of its line is replaced, one line per book), the tick, 100% and the date read, positions saved. 0 done, -1 storico.tsv not written (book unchanged). */
int library_finish(Library *lib, const char *data_dir, LibEntry *e, long long now);
long long storico_archived_date(const char *data_dir, const char *title); /* day kept by the archive, 0 = none */
LibEntry *library_find_title(Library *lib, const char *title, const char *author);
void reading_log(const char *data_dir, const char *path, long long start, long long end, int pages);

/* Key to sort books by the author's surname, then first name, then title (Simone, 2 Dec 2026: the
 * library "ordinata per cognome autore"). "Andrea De Carlo" -> "de carlo andrea", "Alessandro D'Avenia"
 * -> "d avenia alessandro", "J.D. Salinger" -> "salinger j d"; no author: the title. Accents folded,
 * lowercase, so strcmp() on two keys gives the order. Returns out. */
char *author_sort_key(const char *author, const char *title, char *out, size_t n);

/* "Scrivania": the books (at most DESK_MAX) Simone keeps in evidence on the Home (dati/scrivania.tsv, one book per
 * line, title <TAB> author, in the order chosen; matched by title and author, so a book stays on the
 * desk when it changes collection). library_scan() fills LibEntry.desk. */
#define DESK_MAX 5 /* design 2026-12-02: max 5 (Simone said "cinque o sei") */
/* Puts the book on the desk (last place) or takes it off. 0 = done, -1 = the desk is full (DESK_MAX),
 * -2 = could not write the file. */
int desk_set(Library *lib, const char *data_dir, LibEntry *e, int on);
/* Moves a book on the desk to place 1..count (the others slide). 0 = done. */
int desk_move(Library *lib, const char *data_dir, LibEntry *e, int place);
int desk_count(const Library *lib);

/* "Libri cartacei": dati/cartacei.tsv, Library.paper (ordered by surname). library_scan() reads it.
 * paper_add: only the title is required (NULL or "" for the rest, pages 0 = unknown); the list stays in
 * surname order, so the new book's index can change. paper_remove: by index in Library.paper.
 * 0 = done, -1 = bad argument, -2 = could not write the file. */
int paper_add(Library *lib, const char *data_dir, const char *title, const char *author, const char *publisher, int pages);
int paper_remove(Library *lib, const char *data_dir, int index);

/* -------------------------------------------------------- ricevi libri */

/* Draws a QR code of text, centred in the size x size square at (x, y), quiet zone included.
 * Returns the side actually drawn (whole pixels per module), 0 if it does not fit. */
int qr_draw(Canvas *c, int x, int y, int size, const char *text);

/* "Ricevi libri": a small web server on the Kindle. The phone scans the QR code with the address,
 * opens a page and sends the books, which land in the books folder. On only while the screen is open.
 * Use: rx_start() when the screen opens; in its loop alternate input_wait(150) and rx_step(), which never
 * blocks and hands back one event at a time; rx_stop() on every way out (Back, Home, timeout, standby). */
typedef enum {
    RX_NONE = 0,
    RX_ADDRESS,  /* the address is ready or changed: redraw rx_url() / rx_url_usb() and the QR code */
    RX_STARTED,  /* a book is arriving: name, total bytes */
    RX_PROGRESS, /* percent, at most one event every 5% */
    RX_DONE,     /* name is now in the books folder: rescan the library */
    RX_FAILED,   /* name = Italian text of what went wrong (book refused, transfer broken) */
    RX_IDLE,     /* nothing happened for RX_IDLE_MIN minutes: the screen may close itself */
} RxEventKind;

#define RX_IDLE_MIN 15

typedef struct {
    int kind;        /* RxEventKind */
    int percent;
    long long total; /* bytes of the book arriving */
    char name[256];  /* file name as saved, or the error text for RX_FAILED */
} RxEvent;

/* Starts the server: turns Wi-Fi on if it was off, opens the port in the Kindle firewall, picks a
 * random token for the address. Returns 0, or <0 and rx_error() says why, in Italian. */
/* device_name ("Kindle di Simone", from Impostazioni) goes in the title of the phone page. */
int rx_start(const char *books_dir, const char *device_name);
const char *rx_error(void);
/* Serves the phones without blocking. Returns 1 and fills ev when there is an event, 0 otherwise. */
int rx_step(RxEvent *ev);
const char *rx_url(void);     /* "http://192.168.1.23:8080/k7f2", "" while Wi-Fi has no address yet */
const char *rx_url_usb(void); /* same server over the USB cable (USBNetwork), "" if not available */
/* Wi-Fi now, for the header icon and the screen: 0 = off, 1 = on but not connected (no address yet),
 * 2 = connected. Cheap (no lipc call when connected): fine every few seconds, also without the server. */
int rx_wifi_state(void);
/* Choosing the Wi-Fi network inside "Ricevi libri" (wifi.c). */
typedef struct {
    char essid[64];
    int secured; /* lock icon */
    int known;   /* saved on the Kindle: no password needed */
    int signal;  /* 0..100 */
    int bars;    /* 3 Forte, 2 Medio, 1 Debole */
} WifiNet;
int wifi_radio_on(void); /* switches the radio on, also with the framework stopped */
void wifi_radio_off(void); /* "Spegni wifi" (takes up to 2 s) */
void wifi_scan(void);    /* asks for a new scan: read wifi_list() 4-6 s later */
int wifi_list(WifiNet *out, int max); /* saved networks first, then by signal; same name only once */
int wifi_parse_scan(const char *s, WifiNet *out, int max);
/* Starts connecting. password: NULL for a saved network, "" for an open one, else the typed password
 * (saved on the Kindle, never in Carbonella's files or log). 0 = started, <0 = could not start.
 * WPA passwords are 8 to 63 characters: shorter ones fail as "wrong password". Accented letters and €
 * go as UTF-8, as phones and routers do. */
int wifi_connect(const char *essid, const char *password);
/* Call every ~500 ms while "Mi collego a «…»…": 0 still trying, 1 connected (back to the QR),
 * -1 wrong password ("Password sbagliata, riprova."), -2 no connection (network gone, too far). */
int wifi_connect_poll(void);
void wifi_connect_cancel(void);
/* Name of the network the Kindle is connected to, "" if none (to mark it in the list). */
const char *wifi_connected_essid(void);
/* Reconnects to the best saved network ~6 s after wifi_radio_on(), once. Called by rx_step() and
 * rx_wifi_state(): nothing else to do. Passwords stay saved in wifid's profiles (removed only when
 * a password just typed turns out wrong). */
void wifi_autoconnect_tick(void);

/* Stops the server, puts Wi-Fi and firewall back as they were. Safe twice and after a failed start. */
void rx_stop(void);

#endif
