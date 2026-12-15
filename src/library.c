/*
 * Carbonella - the library: which books are on the Kindle and where we stopped reading.
 *
 * Books: every .epub and .txt under the books folder (default /mnt/us/documents, the folder you see
 * when the Kindle is plugged into a computer), up to 3 sub-folders deep.
 * Data (in /mnt/us/carbonella/dati, plain text so they can be read and backed up):
 *   libreria.tsv   title/author/text size cache, so we do not reopen every EPUB at each start
 *   posizioni.tsv  last position, percentage and estimated pages of every book
 *   letture.tsv    reading sessions (start, end, pages): the base for the "Obiettivi" screen
 *   pagine_carta.tsv  (optional) pages of the paper edition, wins over the copy shipped with Carbonella
 *   cartacei.tsv   (optional) Simone's paper books at home: titolo, autore, editore, pagine, ISBN, dove
 *   pagine.tsv     (optional) paper pages per book: percorso, pagine, fonte (strumenti/pagine.py)
 *   metadati.tsv   (optional) title/author/pages corrected on the Kindle: percorso, titolo, autore, pagine (win over the EPUB)
 *   scrivania.tsv  (optional) the books in evidence on the Home, in order: titolo, autore
 *   storico.tsv    (optional) books read before Carbonella: titolo, autore, editore, finito il
 *                  (AAAA-MM-GG, or AAAA-MM, or AAAA), pagine, voto (0-5), ISBN
 */
#include "carbonella.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

static void add_entry(Library *lib, const char *path, const struct stat *st)
{
    if (lib->n == lib->cap) {
        lib->cap = lib->cap ? lib->cap * 2 : 32;
        lib->e = xrealloc(lib->e, lib->cap * sizeof(LibEntry));
    }
    LibEntry *e = &lib->e[lib->n++];
    memset(e, 0, sizeof *e);
    e->path = xstrdup(path);
    e->size = st->st_size;
    e->mtime = st->st_mtime;
    e->percent = -1;
}

static int is_book(const char *name)
{
    size_t n = strlen(name);
    return (n > 5 && strcasecmp(name + n - 5, ".epub") == 0) || (n > 4 && strcasecmp(name + n - 4, ".txt") == 0);
}

static void scan_dir(Library *lib, const char *dir, int depth)
{
    DIR *d = opendir(dir);
    if (!d)
        return;
    struct dirent *de;
    while ((de = readdir(d))) {
        if (de->d_name[0] == '.')
            continue;
        char path[1024];
        snprintf(path, sizeof path, "%s/%s", dir, de->d_name);
        struct stat st;
        if (stat(path, &st) != 0)
            continue;
        if (S_ISDIR(st.st_mode)) {
            size_t n = strlen(de->d_name);
            if (depth < 3 && !(n > 4 && strcmp(de->d_name + n - 4, ".sdr") == 0))
                scan_dir(lib, path, depth + 1);
        } else if (S_ISREG(st.st_mode) && is_book(de->d_name)) {
            add_entry(lib, path, &st);
        }
    }
    closedir(d);
}

LibEntry *library_find(Library *lib, const char *path)
{
    for (int i = 0; i < lib->n; i++)
        if (strcmp(lib->e[i].path, path) == 0)
            return &lib->e[i];
    return NULL;
}

/* Splits a TSV line in place. Returns the number of fields. */
static int split_tsv(char *line, char **f, int max)
{
    int n = 0;
    f[n++] = line;
    for (char *p = line; *p && n < max; p++)
        if (*p == '\t') {
            *p = 0;
            f[n++] = p + 1;
        }
    return n;
}

static void sanitize(char *s)
{
    for (; *s; s++)
        if (*s == '\t' || *s == '\n' || *s == '\r')
            *s = ' ';
}

static int cmp_entries(const void *a, const void *b)
{
    const LibEntry *x = a, *y = b;
    if (x->last_read != y->last_read)
        return x->last_read > y->last_read ? -1 : 1;
    return strcasecmp(x->title ? x->title : "", y->title ? y->title : "");
}


/* v1.0.4: authors always "Nome Cognome" (Simone). EPUBs write them in many ways: "Calvino, Italo",
 * "Camus Albert" (and an opf:file-as just as wrong). In order:
 *  1. "Cognome, Nome" -> "Nome Cognome";
 *  2. the file is named "Nome Cognome - Titolo.epub" with the same words: the file's order wins;
 *  3. the first word is not a known first name and the last one is: the last goes first. */
static const char *const GIVEN[] = {
    "adriano", "agata", "alba", "alberto", "albert", "alda", "alessandro", "alessandra", "alice", "amos",
    "andrea", "anna", "antonio", "antonia", "arthur", "beppe", "bruno", "carlo", "carla", "cesare",
    "charles", "chiara", "clarice", "cormac", "cristina", "dacia", "daniele", "daniel", "dante", "david",
    "dino", "domenico", "donna", "edgar", "elena", "elio", "elsa", "emilio", "emily", "enrico", "ernest",
    "erri", "eugenio", "fabio", "federico", "fernando", "fëdor", "fedor", "fiodor", "francesco", "franz",
    "friedrich", "gabriel", "gabriele", "george", "giacomo", "gianni", "gianrico", "giorgio", "giovanni",
    "giuseppe", "giulio", "goliarda", "grazia", "gustave", "haruki", "henry", "herman", "hermann", "honoré",
    "ian", "ignazio", "isabel", "italo", "jack", "jane", "james", "jean", "jhumpa", "joan", "johann",
    "john", "jorge", "josé", "joseph", "julio", "karl", "kazuo", "lev", "leo", "leonardo", "lewis", "luigi",
    "luis", "luca", "marcel", "marco", "margaret", "margherita", "maria", "mario", "mark", "michael",
    "michele", "milan", "natalia", "niccolò", "nicola", "oscar", "pablo", "paolo", "patrick", "paul",
    "philip", "pier", "piero", "primo", "raymond", "roberto", "roberta", "salvatore", "sandro", "simone",
    "stefano", "stephen", "susanna", "sylvia", "thomas", "tiziano", "toni", "truman", "umberto", "valeria",
    "vasilij", "vasco", "vincenzo", "virginia", "vitaliano", "walter", "william", "wisława", "yasunari",
    "zadie", NULL,
};

static int is_given(const char *w, size_t n)
{
    char low[64];
    if (n == 0 || n >= sizeof low)
        return 0;
    for (size_t i = 0; i < n; i++)
        low[i] = (char)((unsigned char)w[i] < 128 ? tolower((unsigned char)w[i]) : w[i]);
    low[n] = 0;
    for (int i = 0; GIVEN[i]; i++)
        if (!strcmp(GIVEN[i], low))
            return 1;
    return 0;
}

/* same words, any order, ignoring case (ASCII) */
static int same_words(const char *a, const char *b)
{
    char wa[16][64], wb[16][64];
    int na = 0, nb = 0;
    for (int pass = 0; pass < 2; pass++) {
        const char *s = pass ? b : a;
        char (*w)[64] = pass ? wb : wa;
        int *n = pass ? &nb : &na;
        while (*s) {
            while (*s == ' ')
                s++;
            size_t l = 0;
            while (s[l] && s[l] != ' ')
                l++;
            if (l == 0)
                break;
            if (*n == 16 || l >= 64)
                return 0;
            for (size_t i = 0; i < l; i++)
                w[*n][i] = (char)tolower((unsigned char)s[i]);
            w[*n][l] = 0;
            (*n)++;
            s += l;
        }
    }
    if (na != nb || na < 2)
        return 0;
    int used[16] = { 0 };
    for (int i = 0; i < na; i++) {
        int found = 0;
        for (int j = 0; j < nb && !found; j++)
            if (!used[j] && !strcmp(wa[i], wb[j]))
                used[j] = found = 1;
        if (!found)
            return 0;
    }
    return 1;
}

static char *normalize_author(char *au, const char *path)
{
    if (!au || !*au || strchr(au, ';') || strchr(au, '&'))
        return au;
    char *comma = strchr(au, ',');
    if (comma && !strchr(comma + 1, ',')) { /* "Cognome, Nome" */
        char *given = comma + 1;
        while (*given == ' ')
            given++;
        if (*given) {
            size_t n = strlen(given) + (size_t)(comma - au) + 2;
            char *r = xmalloc(n);
            snprintf(r, n, "%s %.*s", given, (int)(comma - au), au);
            free(au);
            return r;
        }
    }
    /* the file name "Nome Cognome - Titolo.epub" */
    const char *base = strrchr(path, '/');
    base = base ? base + 1 : path;
    const char *dash = strstr(base, " - ");
    if (dash && dash - base < 200) {
        char fa[200];
        snprintf(fa, sizeof fa, "%.*s", (int)(dash - base), base);
        if (strcmp(fa, au) && same_words(fa, au)) {
            free(au);
            return xstrdup(fa);
        }
        if (!strcmp(fa, au))
            return au;
    }
    /* "Camus Albert": two or more words, a first name at the end and not at the start */
    char *sp1 = strchr(au, ' '), *spl = strrchr(au, ' ');
    if (sp1 && !is_given(au, (size_t)(sp1 - au)) && is_given(spl + 1, strlen(spl + 1))) {
        size_t n = strlen(au) + 2;
        char *r = xmalloc(n);
        snprintf(r, n, "%s %.*s", spl + 1, (int)(spl - au), au);
        free(au);
        return r;
    }
    return au;
}

/* ------------------------------------------------- pages of the paper edition */

/* Comparison key: lowercase letters and digits only, accents dropped ("Così parlò" = "cosi parlo"). */
static void match_key(const char *s, char *out, size_t n)
{
    static const char LAT1[] = "aaaaaaaceeeeiiiidnooooo/ouuuuyty"; /* U+00E0..U+00FF */
    size_t j = 0;
    const unsigned char *p = (const unsigned char *)s;
    while (*p && j + 1 < n) {
        uint32_t cp;
        int k = utf8_decode(p, strlen((const char *)p), &cp);
        p += k;
        if (cp >= 0xC0 && cp <= 0xDE && cp != 0xD7)
            cp += 0x20; /* upper to lower case */
        if (cp >= 0xE0 && cp <= 0xFF)
            cp = (unsigned char)LAT1[cp - 0xE0];
        if (cp < 128 && isalnum((int)cp))
            out[j++] = (char)tolower((int)cp);
    }
    out[j] = 0;
}

/* pagine_carta.tsv: titolo <TAB> autore <TAB> pagine <TAB> edizione (editore anno, ISBN), '#' comments.
 * Books are matched by title and author, not by file, so the pages stay when a book changes folder.
 * An empty author matches any author. Files read later win. */
static void print_pages_load(Library *lib, const char *path)
{
    char *data = read_file(path, NULL);
    if (!data)
        return;
    int found = 0;
    char *save = NULL;
    for (char *line = strtok_r(data, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
        line[strcspn(line, "\r")] = 0;
        if (line[0] == '#' || !line[0])
            continue;
        char *f[4];
        int nf = split_tsv(line, f, 4);
        if (nf < 3 || atoi(f[2]) <= 0)
            continue;
        char kt[256], ka[256];
        match_key(f[0], kt, sizeof kt);
        match_key(f[1], ka, sizeof ka);
        if (!kt[0])
            continue;
        for (int i = 0; i < lib->n; i++) {
            LibEntry *e = &lib->e[i];
            char et[256], ea[256];
            match_key(e->title, et, sizeof et);
            match_key(e->author, ea, sizeof ea);
            if (strcmp(kt, et) != 0 || (ka[0] && strcmp(ka, ea) != 0))
                continue;
            e->print_pages = atoi(f[2]);
            free(e->print_edition);
            e->print_edition = xstrdup(nf >= 4 ? f[3] : "");
            found++;
        }
    }
    free(data);
    log_msg("library: %s gives paper pages for %d books", path, found);
}

/* Exact title key for the history: lowercase letters and digits, no accents, and no subtitle
 * (what follows ':', ' - ' or '('). "Il nome della rosa: romanzo" = "il nome della rosa". */
void title_key(const char *s, char *out, size_t n)
{
    char t[512];
    snprintf(t, sizeof t, "%s", s ? s : "");
    char *cut = t + strcspn(t, ":(");
    char *dash = strstr(t, " - ");
    if (dash && dash < cut)
        cut = dash;
    char full = *cut;
    *cut = 0;
    match_key(t, out, n);
    if (!out[0] && full) { /* the whole title is a "subtitle": keep it rather than match everything */
        *cut = full;
        match_key(t, out, n);
    }
}

/* A history line without its EPUB as an entry of the lists: finished by definition (the tick comes from the history). */
void library_ghost(LibEntry *g, const HistEntry *h)
{
    g->path = (char *)"";
    g->title = h->title;
    g->author = h->author;
    g->publisher = h->publisher ? h->publisher : (char *)"";
    g->print_edition = (char *)"";
    g->percent = 100;
    g->finished_hist = 1;
    g->last_read = h->finished_at;
    g->print_pages = h->pages;
    g->rating2 = h->rating2;
}

/* "Segna come finito?" only from this far on, and never for a book the history already has as finished. */
int finish_prompt_due(int percent, int finished_hist)
{
    return percent >= FINISH_PROMPT_PERCENT && !finished_hist;
}

/* Selection once the menu is closed and the screen is made again: the book with the frame, else the same place. */
int menu_sel_after(int sel, int n, int found)
{
    if (found >= 0)
        return found;
    return sel < n ? sel : n > 0 ? n - 1 : 0;
}

/* A submenu (Impostazioni) closed with Menu or Back returns 0: the menu under it stays open. */
int submenu_closed(int result)
{
    return result == 0;
}

/* What a screen does with home_menu's result: 0 closed, 1 something changed (same screen, same place), 2 exit, 6 rescan. */
int menu_leaves(int m)
{
    return m == 2 || m == HM_RESCAN;
}

int home_menu_ids(int mode, int finished, int *ids)
{
    static const int ORDER[4][8] = {
        { R_RATING, R_FINISHED, R_ADDCOLL, R_ARCHIVE, R_SORT, R_SETTINGS, -1 },
        { R_RATING, R_UNDESK, R_FINISHED, R_ADDCOLL, R_ARCHIVE, R_SETTINGS, -1 },
        { R_RATING, R_PUT, R_FINISHED, R_ADDCOLL, R_ARCHIVE, R_SETTINGS, -1 },
        { R_RATING, R_FINISHED, R_ADDCOLL, R_ARCHIVE, R_SETTINGS, -1 }, /* Libri letti: no desk */
    };
    int n = 0;
    for (int i = 0; ORDER[mode][i] >= 0; i++)
        ids[n++] = ORDER[mode][i] == R_FINISHED && finished ? R_UNFINISH : ORDER[mode][i];
    return n;
}

int shelf_menu_ids(int paper, int *ids)
{
    ids[0] = SM_SEARCH;
    ids[1] = SM_SWITCH;
    if (paper)
        return 2;
    ids[2] = SM_ADVICE;
    ids[3] = SM_SHOWREAD;
    return 4;
}

const char *shelf_menu_label(int id, int paper)
{
    switch (id) {
    case SM_SEARCH: return "Cerca un libro";
    case SM_SWITCH: return paper ? "Passa alla libreria digitale" : "Passa alla libreria cartacea";
    case SM_ADVICE: return "Consigliami dei libri";
    default: return "Mostra libri già letti";
    }
}

int shelf_visible(int finished, int show_read) { return show_read || !finished; }

/* Puts the book in dati/storico.tsv as finished on day `when`: a new line, or the date of a line that has none.
 * A later date replaces an older one of the same line, never a second line. Every other line stays byte for byte; written atomically.
 * Returns 1 written, 0 nothing to do, -1 error. */
int storico_mark_finished(const char *data_dir, const char *title, const char *author, const char *publisher,
                          int pages, long long when)
{
    char path[1024], key[256], k[256], kk[256];
    snprintf(path, sizeof path, "%s/storico.tsv", data_dir);
    title_key(title, key, sizeof key);
    if (!key[0])
        return -1;
    time_t tt = (time_t)when;
    struct tm tm;
    localtime_r(&tt, &tm);
    char day[16];
    snprintf(day, sizeof day, "%04d-%02d-%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
    size_t len = 0;
    char *old = read_file(path, &len);
    if (!old) {
        old = xstrdup("");
        len = 0;
    }
    size_t cap = len + strlen(title) + strlen(author) + strlen(publisher) + 128;
    char *out = xcalloc(1, cap), *w = out;
    int found = 0;
    for (const char *p = old; *p;) {
        const char *nl = strchr(p, '\n');
        size_t ll = nl ? (size_t)(nl - p) : strlen(p);
        const char *end = p + ll;
        const char *tab = memchr(p, '\t', ll);
        size_t tl = tab ? (size_t)(tab - p) : ll;
        int match = 0;
        if (p[0] != '#' && tab && tl < sizeof k) {
            memcpy(k, p, tl);
            k[tl] = 0;
            title_key(k, kk, sizeof kk);
            match = !strcmp(kk, key);
        }
        if (match && !found) {
            const char *f[4] = { p, 0, 0, 0 }; /* start of fields 0..3 */
            int nf = 1;
            for (const char *q = p; q < end && nf < 4; q++)
                if (*q == '\t')
                    f[nf++] = q + 1;
            const char *f4 = 0; /* start of the rest, from field 4 on */
            if (nf == 4) {
                const char *q = f[3];
                while (q < end && *q != '\t')
                    q++;
                /* a full date that is today or later stays; an older or partial one becomes `day` (one finished line per book) */
                if (q - f[3] == 10 && strncmp(f[3], day, 10) >= 0) {
                    free(old);
                    free(out);
                    return 0;
                }
                f4 = q;
            }
            found = 1;
            size_t head = (nf == 4 ? (size_t)(f[3] - p) : ll);
            memcpy(w, p, head);
            w += head;
            for (int i = nf; i < 4; i++) /* pad the missing fields up to the date */
                *w++ = '\t';
            w += sprintf(w, "%s", day);
            if (f4) {
                memcpy(w, f4, (size_t)(end - f4));
                w += end - f4;
            }
        } else {
            memcpy(w, p, ll);
            w += ll;
        }
        if (nl)
            *w++ = '\n';
        p = nl ? nl + 1 : end;
    }
    if (!found) {
        if (w > out && w[-1] != '\n')
            *w++ = '\n';
        w += sprintf(w, "%s\t%s\t%s\t%s\t%d\t0\n", title, author, publisher, day, pages > 0 ? pages : 0);
    }
    int rc = write_file_atomic(path, out, (size_t)(w - out)) == 0 ? 1 : -1;
    free(old);
    free(out);
    return rc;
}

int library_finish(Library *lib, const char *data_dir, LibEntry *e, long long now)
{
    if (storico_mark_finished(data_dir, e->title, e->author ? e->author : "", e->publisher ? e->publisher : "",
                              e->book_pages, now) < 0)
        return -1;
    e->finished_hist = 1;
    e->percent = 100;
    e->last_read = now;
    library_save_positions(lib, data_dir);
    return 0;
}

static long long parse_day(const char *s, int *prec);
static void day_str(long long when, char *out, size_t n)
{
    time_t tt = (time_t)when;
    struct tm tm;
    localtime_r(&tt, &tm);
    snprintf(out, n, "%04d-%02d-%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
}

/* "Rimuovi dai libri finiti": the lines of the book leave dati/storico.tsv and go, whole, to dati/storico_archivio.tsv:
 * title, author, finish day, archive day, publisher, pages, rating (tab separated). Nothing is deleted: the archive
 * only grows, so the date can come back. A book with no line in the history (finished by reading) is archived with
 * `finished_when` (0 = no date). Archive first, then the history: a crash in between leaves a copy, never a loss.
 * Returns 1 done, -1 error. */
int storico_unfinish(const char *data_dir, const char *title, const char *author, long long finished_when, long long now)
{
    char path[1024], apath[1024], key[256], k[256], kk[256], today[16];
    snprintf(path, sizeof path, "%s/storico.tsv", data_dir);
    snprintf(apath, sizeof apath, "%s/storico_archivio.tsv", data_dir);
    title_key(title, key, sizeof key);
    if (!key[0])
        return -1;
    day_str(now, today, sizeof today);
    size_t len = 0, alen = 0;
    char *old = read_file(path, &len), *aold = read_file(apath, &alen);
    if (!old)
        old = xstrdup("");
    if (!aold)
        aold = xstrdup("");
    size_t cap = len + alen + strlen(title) + strlen(author) + 128;
    char *out = xcalloc(1, len + 1), *add = xcalloc(1, cap), *w = out, *aw = add;
    for (const char *p = old; *p;) {
        const char *nl = strchr(p, '\n');
        size_t ll = nl ? (size_t)(nl - p) : strlen(p);
        const char *tab = memchr(p, '\t', ll);
        size_t tl = tab ? (size_t)(tab - p) : ll;
        int match = 0;
        if (p[0] != '#' && tab && tl < sizeof k) {
            memcpy(k, p, tl);
            k[tl] = 0;
            title_key(k, kk, sizeof kk);
            match = !strcmp(kk, key);
        }
        if (match) { /* storico: title, author, publisher, day, pages, rating */
            char line[1024], *f[7];
            snprintf(line, sizeof line, "%.*s", (int)(ll < sizeof line - 1 ? ll : sizeof line - 1), p);
            line[strcspn(line, "\r")] = 0;
            int nf = split_tsv(line, f, 7);
            aw += sprintf(aw, "%s\t%s\t%s\t%s\t%s\t%s\t%s\n", f[0], nf > 1 ? f[1] : "", nf > 3 ? f[3] : "", today,
                          nf > 2 ? f[2] : "", nf > 4 ? f[4] : "", nf > 5 ? f[5] : "");
        } else {
            memcpy(w, p, ll);
            w += ll;
            if (nl)
                *w++ = '\n';
        }
        p = nl ? nl + 1 : p + ll;
    }
    int rc = 1;
    if (aw == add) { /* no line in the history */
        char day[16] = "";
        if (finished_when > 0)
            day_str(finished_when, day, sizeof day);
        aw += sprintf(aw, "%s\t%s\t%s\t%s\t\t\t\n", title, author, day, today);
    }
    char *abuf = xcalloc(1, alen + (size_t)(aw - add) + 2);
    memcpy(abuf, aold, alen);
    size_t an = alen;
    if (an && abuf[an - 1] != '\n')
        abuf[an++] = '\n';
    memcpy(abuf + an, add, (size_t)(aw - add));
    an += (size_t)(aw - add);
    if (write_file_atomic(apath, abuf, an) != 0)
        rc = -1;
    else if (w - out != (long)len && write_file_atomic(path, out, (size_t)(w - out)) != 0)
        rc = -1;
    free(abuf);
    free(old);
    free(aold);
    free(out);
    free(add);
    return rc;
}

/* The finish day the archive keeps for the book (noon of that day), 0 = none: a book finished again gets this one. */
long long storico_archived_date(const char *data_dir, const char *title)
{
    char apath[1024], key[256], k[256];
    snprintf(apath, sizeof apath, "%s/storico_archivio.tsv", data_dir);
    title_key(title, key, sizeof key);
    char *data = key[0] ? read_file(apath, NULL) : NULL;
    if (!data)
        return 0;
    long long res = 0;
    char *save = NULL;
    for (char *line = strtok_r(data, "\n", &save); line && !res; line = strtok_r(NULL, "\n", &save)) {
        char *f[4];
        if (line[0] == '#' || split_tsv(line, f, 4) < 3)
            continue;
        title_key(f[0], k, sizeof k);
        int prec;
        if (!strcmp(k, key) && f[2][0])
            res = parse_day(f[2], &prec);
    }
    free(data);
    return res;
}

/* Marks the books of the library the history says are finished (same title key, nothing approximate).
 * Returns how many history lines have no book in the library. */
int library_mark_finished(Library *lib)
{
    char (*hk)[256] = xcalloc(lib->nhist + 1, sizeof *hk);
    char *seen = xcalloc(lib->nhist + 1, 1);
    for (int j = 0; j < lib->nhist; j++)
        title_key(lib->hist[j].title, hk[j], sizeof hk[j]);
    for (int i = 0; i < lib->n; i++) {
        char k[256];
        title_key(lib->e[i].title, k, sizeof k);
        lib->e[i].finished_hist = 0;
        for (int j = 0; k[0] && j < lib->nhist; j++)
            if (!strcmp(k, hk[j])) {
                lib->e[i].finished_hist = seen[j] = 1;
            }
    }
    int missing = 0;
    for (int j = 0; j < lib->nhist; j++)
        missing += !seen[j];
    free(hk);
    free(seen);
    return missing;
}

/* The book of the library with this title and author (matched as pagine_carta.tsv does), or NULL. */
LibEntry *library_find_title(Library *lib, const char *title, const char *author)
{
    char kt[256], ka[256];
    match_key(title, kt, sizeof kt);
    match_key(author, ka, sizeof ka);
    if (!kt[0])
        return NULL;
    for (int i = 0; i < lib->n; i++) {
        char et[256], ea[256];
        match_key(lib->e[i].title ? lib->e[i].title : "", et, sizeof et);
        match_key(lib->e[i].author ? lib->e[i].author : "", ea, sizeof ea);
        if (!strcmp(kt, et) && (!ka[0] || !ea[0] || !strcmp(ka, ea)))
            return &lib->e[i];
    }
    return NULL;
}

/* Old-style line (title, author): matches the book's current title/author or the EPUB's own, so a line saved
 * before a correction in metadati.tsv still finds it. kt/ka are match_key()s; an empty author matches any. */
static int same_book(const LibEntry *e, const char *kt, const char *ka)
{
    const char *t[2] = { e->title, e->epub_title }, *a[2] = { e->author, e->epub_author };
    for (int k = 0; k < 2; k++) {
        if (!t[k])
            continue;
        char et[256], ea[256];
        match_key(t[k], et, sizeof et);
        match_key(a[k] ? a[k] : "", ea, sizeof ea);
        if (!strcmp(kt, et) && (!ka[0] || !ea[0] || !strcmp(ka, ea)))
            return 1;
    }
    return 0;
}

/* voti.tsv: titolo <TAB> autore <TAB> voto in mezzi punti 0..10 [<TAB> percorso]. Wins over the history's stars (x2).
 * The path (same key as posizioni.tsv and metadati.tsv) is the stable key and wins over the title/author of
 * older lines, which are matched as pagine_carta.tsv does (and also by the EPUB's own title). */
void ratings_apply(Library *lib, const char *data_dir)
{
    for (int i = 0; i < lib->nhist; i++) {
        HistEntry *h = &lib->hist[i];
        h->rating2 = h->rating * 2;
        if (h->book)
            h->book->rating2 = h->rating2;
    }
    char path[1024];
    snprintf(path, sizeof path, "%s/voti.tsv", data_dir);
    char *data = read_file(path, NULL);
    if (!data)
        return;
    for (int pass = 0; pass < 2; pass++) { /* old lines first, then the lines with a path: those win */
        char *copy = xstrdup(data), *save = NULL;
        for (char *line = strtok_r(copy, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
            line[strcspn(line, "\r")] = 0;
            char *f[4] = { 0 };
            if (line[0] == '#' || split_tsv(line, f, 4) < 3)
                continue;
            int v = atoi(f[2]);
            int haspath = f[3] && f[3][0];
            if (v < 0 || v > 10 || haspath != pass)
                continue;
            if (haspath) {
                LibEntry *e = library_find(lib, f[3]);
                if (!e)
                    continue;
                e->rating2 = v;
                for (int i = 0; i < lib->nhist; i++)
                    if (lib->hist[i].book == e)
                        lib->hist[i].rating2 = v;
                continue;
            }
            char kt[256], ka[256];
            match_key(f[0], kt, sizeof kt);
            match_key(f[1], ka, sizeof ka);
            if (!kt[0])
                continue;
            for (int i = 0; i < lib->n; i++)
                if (same_book(&lib->e[i], kt, ka))
                    lib->e[i].rating2 = v;
            for (int i = 0; i < lib->nhist; i++) {
                char et[256], ea[256];
                match_key(lib->hist[i].title, et, sizeof et);
                match_key(lib->hist[i].author, ea, sizeof ea);
                if (!strcmp(kt, et) && (!ka[0] || !ea[0] || !strcmp(ka, ea)))
                    lib->hist[i].rating2 = v;
            }
        }
        free(copy);
    }
    free(data);
}

/* Rating typed on the Kindle: rewrites the book's line in dati/voti.tsv. "No vote" (0) is never written as a 0:
 * the field is left empty, which still beats the history's stars. storico.tsv is never touched. */
int rating_set(const char *data_dir, LibEntry *e, int rating2)
{
    if (rating2 < 0 || rating2 > 10)
        return -1;
    char path[1024];
    snprintf(path, sizeof path, "%s/voti.tsv", data_dir);
    char kt[256], ka[256];
    match_key(e->title, kt, sizeof kt);
    match_key(e->author, ka, sizeof ka);
    char *old = read_file(path, NULL);
    size_t cap = (old ? strlen(old) : 0) + strlen(e->title) + strlen(e->author) + (e->path ? strlen(e->path) : 0) + 256, n = 0;
    char *buf = xmalloc(cap);
    if (!old)
        n += snprintf(buf + n, cap - n, "# Voti dati sul Kindle, in mezzi punti (7 = 3,5 stelle); battono lo storico.\n"
                                        "# titolo<TAB>autore<TAB>voto 1..10 (vuoto = nessun voto)<TAB>percorso (la chiave; titolo e autore valgono solo per le righe vecchie)\n");
    char *save = NULL;
    for (char *line = old ? strtok_r(old, "\n", &save) : NULL; line; line = strtok_r(NULL, "\n", &save)) {
        if (line[0] != '#') {
            char copy[1024], *f[4] = { 0 };
            snprintf(copy, sizeof copy, "%s", line);
            if (split_tsv(copy, f, 4) >= 2) {
                char lt[256], la[256];
                match_key(f[0], lt, sizeof lt);
                match_key(f[1], la, sizeof la);
                /* the book's own line: same path, or an old line (no path) under the current title; an old line under
                 * a title the book had before a correction stays, nothing is lost */
                if (e->path && f[3] && f[3][0] ? !strcmp(f[3], e->path) : !(f[3] && f[3][0]) && !strcmp(lt, kt) && !strcmp(la, ka))
                    continue;
            }
        }
        n += snprintf(buf + n, cap - n, "%s\n", line);
    }
    char num[8] = "";
    if (rating2)
        snprintf(num, sizeof num, "%d", rating2);
    n += snprintf(buf + n, cap - n, e->path ? "%s\t%s\t%s\t%s\n" : "%s\t%s\t%s\n", e->title, e->author, num, e->path);
    free(old);
    int rc = write_file_atomic(path, buf, n);
    free(buf);
    if (rc == 0)
        e->rating2 = rating2;
    return rc == 0 ? 0 : -1;
}

/* pagine.tsv (from strumenti/pagine.py): percorso <TAB> pagine <TAB> fonte. A missing or empty value is no pages. */
static void book_pages_load(Library *lib, const char *data_dir)
{
    char path[1024];
    snprintf(path, sizeof path, "%s/pagine.tsv", data_dir);
    char *data = read_file(path, NULL);
    if (!data)
        return;
    char *save = NULL;
    for (char *line = strtok_r(data, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
        line[strcspn(line, "\r")] = 0;
        char *f[3];
        if (line[0] == '#' || split_tsv(line, f, 3) < 2)
            continue;
        LibEntry *e = library_find(lib, f[0]);
        int n = atoi(f[1]);
        if (e && n > 0 && n < 100000)
            e->book_pages = n;
    }
    free(data);
}

/* metadati.tsv: percorso <TAB> titolo <TAB> autore [<TAB> pagine]. The last line of a book wins; all fields empty
 * = restored (the pages too: pagine.tsv or none). */
void metadata_apply(Library *lib, const char *data_dir)
{
    char path[1024];
    for (int i = 0; i < lib->n; i++)
        lib->e[i].book_pages = 0;
    book_pages_load(lib, data_dir);
    for (int i = 0; i < lib->n; i++) {
        LibEntry *e = &lib->e[i];
        if (e->epub_title) { /* second run on the same list: start again from the EPUB's own values */
            free(e->title);
            free(e->author);
            e->title = e->epub_title;
            e->author = e->epub_author;
        }
        e->epub_title = xstrdup(e->title);
        e->epub_author = xstrdup(e->author);
    }
    snprintf(path, sizeof path, "%s/metadati.tsv", data_dir);
    char *data = read_file(path, NULL);
    if (!data)
        return;
    char **lt = xcalloc(lib->n + 1, sizeof(char *)), **la = xcalloc(lib->n + 1, sizeof(char *));
    int *lp = xcalloc(lib->n + 1, sizeof(int));
    char *save = NULL;
    for (char *line = strtok_r(data, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
        line[strcspn(line, "\r")] = 0;
        char *f[4];
        int nf = line[0] == '#' ? 0 : split_tsv(line, f, 4);
        if (nf < 3)
            continue;
        LibEntry *e = library_find(lib, f[0]);
        if (e) { /* the last line of a book wins as a whole (also over an earlier title it no longer has) */
            lt[e - lib->e] = f[1];
            la[e - lib->e] = f[2];
            lp[e - lib->e] = nf >= 4 && atoi(f[3]) > 0 && atoi(f[3]) < 100000 ? atoi(f[3]) : 0;
        }
    }
    for (int i = 0; i < lib->n; i++) {
        LibEntry *e = &lib->e[i];
        e->edited = lt[i] && (lt[i][0] || la[i][0] || lp[i]); /* all empty = restored: the scan has the EPUB's values */
        if (e->edited && lp[i])
            e->book_pages = lp[i];
        if (e->edited && lt[i][0]) {
            free(e->title);
            e->title = xstrdup(lt[i]);
        }
        if (e->edited && la[i][0]) {
            free(e->author);
            e->author = xstrdup(la[i]);
        }
    }
    free(lt);
    free(la);
    free(lp);
    free(data);
}

/* Appends the book's line (title/author/pages, or all empty to restore; pages <= 0 = none). 0 = done, -1 = could not write. */
int metadata_set(const char *data_dir, const char *bpath, const char *title, const char *author, int pages)
{
    char path[1024], t[512], au[512];
    snprintf(path, sizeof path, "%s/metadati.tsv", data_dir);
    snprintf(t, sizeof t, "%s", title ? title : "");
    snprintf(au, sizeof au, "%s", author ? author : "");
    sanitize(t);
    sanitize(au);
    char *old = read_file(path, NULL);
    if (old) { /* dated copy, once a day: the file only grows, so the first of the day is enough */
        char bak[1100], day[16];
        time_t now = time(NULL);
        strftime(day, sizeof day, "%Y%m%d", localtime(&now));
        snprintf(bak, sizeof bak, "%s.%s.bak", path, day);
        if (access(bak, F_OK) != 0 && write_file_atomic(bak, old, strlen(old)) != 0) {
            free(old);
            return -1;
        }
    }
    size_t ol = old ? strlen(old) : 0;
    size_t cap = ol + strlen(bpath) + strlen(t) + strlen(au) + 256, n = 0;
    char *buf = xmalloc(cap);
    if (!old)
        n += snprintf(buf + n, cap - n, "# Titoli, autori e pagine corretti sul Kindle: percorso<TAB>titolo<TAB>autore<TAB>pagine. Vince l'ultima riga del libro;\n"
                                        "# campi vuoti = ripristinato (si torna ai dati dell'EPUB e di pagine.tsv). Non cancellare righe.\n");
    else {
        memcpy(buf, old, ol);
        n = ol;
        if (n && buf[n - 1] != '\n')
            buf[n++] = '\n';
    }
    if (pages > 0)
        n += snprintf(buf + n, cap - n, "%s\t%s\t%s\t%d\n", bpath, t, au, pages);
    else
        n += snprintf(buf + n, cap - n, "%s\t%s\t%s\t\n", bpath, t, au);
    free(old);
    int rc = write_file_atomic(path, buf, n);
    free(buf);
    return rc == 0 ? 0 : -1;
}

/* metadata_set + on success the list in memory takes the new title/author at once (no rescan). On failure the
 * file and the list stay as they were. */
int library_metadata_set(Library *lib, const char *data_dir, const char *bpath, const char *title, const char *author, int pages)
{
    int rc = metadata_set(data_dir, bpath, title, author, pages);
    if (rc == 0)
        metadata_apply(lib, data_dir);
    return rc;
}

/* "Pagine del cartaceo" typed by hand: rewrites the book's line in dati/pagine_carta.tsv (or adds
 * it). pages <= 0 removes the line, so the shipped table or the EPUB page list count again (the caller
 * rescans the library to see them). Returns 0 on success. */
int print_pages_set(const char *data_dir, LibEntry *e, int pages)
{
    char path[1024];
    snprintf(path, sizeof path, "%s/pagine_carta.tsv", data_dir);
    char kt[256], ka[256];
    match_key(e->title, kt, sizeof kt);
    match_key(e->author, ka, sizeof ka);
    char *old = read_file(path, NULL);
    size_t cap = (old ? strlen(old) : 0) + strlen(e->title) + strlen(e->author) + 256, n = 0;
    char *buf = xmalloc(cap);
    if (!old)
        n += snprintf(buf + n, cap - n, "# Pagine del cartaceo scritte a mano sul Kindle: valgono più di tutto.\n"
                                        "# titolo<TAB>autore<TAB>pagine<TAB>nota\n");
    char *save = NULL;
    for (char *line = old ? strtok_r(old, "\n", &save) : NULL; line; line = strtok_r(NULL, "\n", &save)) {
        if (line[0] != '#') {
            char copy[1024], *f[4];
            snprintf(copy, sizeof copy, "%s", line);
            if (split_tsv(copy, f, 4) >= 2) {
                char lt[256], la[256];
                match_key(f[0], lt, sizeof lt);
                match_key(f[1], la, sizeof la);
                if (!strcmp(lt, kt) && !strcmp(la, ka))
                    continue; /* the old line of this book */
            }
        }
        n += snprintf(buf + n, cap - n, "%s\n", line);
    }
    if (pages > 0)
        n += snprintf(buf + n, cap - n, "%s\t%s\t%d\tscritto a mano sul Kindle\n", e->title, e->author, pages);
    free(old);
    int rc = write_file_atomic(path, buf, n);
    free(buf);
    if (rc == 0 && pages > 0) {
        e->print_pages = pages;
        free(e->print_edition);
        e->print_edition = xstrdup("scritto a mano sul Kindle");
    }
    log_msg("paper pages of %s set to %d (rc %d)", e->path, pages, rc);
    return rc;
}

/* ------------------------------------------------------ sort by surname */

/* Words that belong to the surname when they come right before it: "Andrea De Carlo",
 * "Ludwig van Beethoven", "Simone de Beauvoir". */
static int surname_particle(const char *w)
{
    static const char *const P[] = { "de", "di", "da", "del", "della", "dalla", "dei", "degli", "van",
                                     "von", "der", "den", "du", "des", "le", "la", "lo", "mac", "st" };
    char k[32];
    match_key(w, k, sizeof k);
    for (size_t i = 0; i < sizeof P / sizeof *P; i++)
        if (!strcmp(k, P[i]))
            return 1;
    return 0;
}

char *author_sort_key(const char *author, const char *title, char *out, size_t n)
{
    char buf[512], *w[32];
    int nw = 0;
    snprintf(buf, sizeof buf, "%s", author ? author : "");
    for (char *p = buf; *p && nw < 32;) {
        while (*p == ' ' || *p == '.' || *p == ',')
            *p++ = 0;
        if (!*p)
            break;
        w[nw++] = p;
        while (*p && *p != ' ' && *p != '.' && *p != ',')
            p++;
    }
    out[0] = 0;
    size_t j = 0;
    char k[256];
    if (nw > 0) {
        int s = nw - 1; /* the surname starts here; at least one word stays the first name */
        while (s > 1 && surname_particle(w[s - 1]))
            s--;
        for (int i = s; i < nw; i++) {
            match_key(w[i], k, sizeof k);
            j += snprintf(out + j, j < n ? n - j : 0, "%s", k);
        }
        for (int i = 0; i < s; i++) {
            match_key(w[i], k, sizeof k);
            j += snprintf(out + j, j < n ? n - j : 0, " %s", k);
        }
    }
    match_key(title ? title : "", k, sizeof k);
    snprintf(out + (j < n ? j : n - 1), j < n ? n - j : 1, "%s%s", nw ? " " : "", k);
    return out;
}

/* ------------------------------------------------------------ scrivania */

void desk_load(Library *lib, const char *data_dir)
{
    char path[1024];
    snprintf(path, sizeof path, "%s/scrivania.tsv", data_dir);
    char *data = read_file(path, NULL);
    if (!data)
        return;
    int place = 0;
    char *save = NULL;
    for (char *line = strtok_r(data, "\n", &save); line && place < DESK_MAX; line = strtok_r(NULL, "\n", &save)) {
        line[strcspn(line, "\r")] = 0;
        if (line[0] == '#' || !line[0])
            continue;
        char *f[3] = { 0 };
        if (split_tsv(line, f, 3) < 1)
            continue;
        LibEntry *byp = f[2] && f[2][0] ? library_find(lib, f[2]) : NULL; /* the path is the key, title/author the fallback */
        if (byp && !byp->desk) {
            byp->desk = ++place;
            continue;
        }
        char kt[256], ka[256];
        match_key(f[0], kt, sizeof kt);
        match_key(f[1] ? f[1] : "", ka, sizeof ka);
        for (int i = 0; i < lib->n && !byp; i++) {
            LibEntry *e = &lib->e[i];
            if (!e->desk && same_book(e, kt, ka)) {
                e->desk = ++place;
                break;
            }
        }
    }
    free(data);
    log_msg("library: %d books on the desk", place);
}

int desk_count(const Library *lib)
{
    int c = 0;
    for (int i = 0; i < lib->n; i++)
        c += lib->e[i].desk > 0;
    return c;
}

/* Places 1..count with no gaps, then the file. A book no longer on the Kindle leaves the desk. */
static int desk_save(Library *lib, const char *data_dir)
{
    LibEntry *by[DESK_MAX + 1] = { 0 };
    for (int i = 0; i < lib->n; i++)
        if (lib->e[i].desk > 0 && lib->e[i].desk <= DESK_MAX && !by[lib->e[i].desk])
            by[lib->e[i].desk] = &lib->e[i];
        else
            lib->e[i].desk = 0;
    size_t cap = 256, n = 0;
    for (int p = 1; p <= DESK_MAX; p++)
        if (by[p])
            cap += strlen(by[p]->title) + strlen(by[p]->author) + strlen(by[p]->path) + 4;
    char *buf = xmalloc(cap);
    n += snprintf(buf, cap, "# Scrivania: i libri in evidenza sulla Home, in ordine. titolo<TAB>autore<TAB>percorso (la chiave)\n");
    int place = 0;
    for (int p = 1; p <= DESK_MAX; p++)
        if (by[p]) {
            by[p]->desk = ++place;
            n += snprintf(buf + n, cap - n, "%s\t%s\t%s\n", by[p]->title, by[p]->author, by[p]->path);
        }
    char path[1024];
    snprintf(path, sizeof path, "%s/scrivania.tsv", data_dir);
    int rc = write_file_atomic(path, buf, n);
    free(buf);
    log_msg("desk: %d books saved (rc %d)", place, rc);
    return rc == 0 ? 0 : -2;
}

int desk_set(Library *lib, const char *data_dir, LibEntry *e, int on)
{
    if (on && !e->desk) {
        int c = desk_count(lib);
        if (c >= DESK_MAX)
            return -1;
        e->desk = c + 1;
    } else if (!on) {
        e->desk = 0;
    }
    return desk_save(lib, data_dir);
}

int desk_move(Library *lib, const char *data_dir, LibEntry *e, int place)
{
    int c = desk_count(lib);
    if (!e->desk || place < 1 || place > c)
        return -1;
    int from = e->desk;
    for (int i = 0; i < lib->n; i++) {
        LibEntry *o = &lib->e[i];
        if (o == e || !o->desk)
            continue;
        if (from < place && o->desk > from && o->desk <= place)
            o->desk--;
        else if (from > place && o->desk >= place && o->desk < from)
            o->desk++;
    }
    e->desk = place;
    return desk_save(lib, data_dir);
}

/* ------------------------------------------------------- libri cartacei */

/* dati/cartacei.tsv: the paper books Simone has at home, to fill in by hand (Simone, 2 Dec 2026: "una
 * sezione con tutti i libri veri che ho in cartaceo, la teniamo da compilare"). One book per line:
 * titolo <TAB> autore <TAB> editore <TAB> pagine <TAB> ISBN <TAB> dove (scaffale), '#' comments; only the
 * title is required. A book whose EPUB is on the Kindle is linked to it by title and author, and its
 * pages become the paper pages of the EPUB when it has none. Called after the library is sorted. */
static int cmp_paper(const void *a, const void *b)
{
    const PaperEntry *x = a, *y = b;
    char kx[512], ky[512];
    author_sort_key(x->author, x->title, kx, sizeof kx);
    author_sort_key(y->author, y->title, ky, sizeof ky);
    return strcmp(kx, ky);
}

static void paper_load(Library *lib, const char *data_dir)
{
    char path[1024];
    snprintf(path, sizeof path, "%s/cartacei.tsv", data_dir);
    char *data = read_file(path, NULL);
    if (!data)
        return;
    int cap = 0, linked = 0;
    char *save = NULL;
    for (char *line = strtok_r(data, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
        line[strcspn(line, "\r")] = 0;
        if (line[0] == '#' || !line[0])
            continue;
        char *f[6] = { 0 };
        int nf = split_tsv(line, f, 6);
        if (nf < 1 || !f[0][0])
            continue;
        if (lib->npaper == cap) {
            cap = cap ? cap * 2 : 64;
            lib->paper = xrealloc(lib->paper, cap * sizeof(PaperEntry));
        }
        PaperEntry *b = &lib->paper[lib->npaper++];
        memset(b, 0, sizeof *b);
        b->title = xstrdup(f[0]);
        book_clean_title(b->title);
        b->author = normalize_author(xstrdup(nf > 1 ? f[1] : ""), "");
        b->publisher = xstrdup(nf > 2 ? f[2] : "");
        b->pages = nf > 3 ? atoi(f[3]) : 0;
        if (b->pages < 0)
            b->pages = 0;
        b->isbn = xstrdup(nf > 4 ? f[4] : "");
        b->place = xstrdup(nf > 5 ? f[5] : "");
        char kt[256], ka[256];
        match_key(b->title, kt, sizeof kt);
        match_key(b->author, ka, sizeof ka);
        for (int i = 0; i < lib->n && !b->book; i++) {
            LibEntry *e = &lib->e[i];
            char et[256], ea[256];
            match_key(e->title, et, sizeof et);
            match_key(e->author, ea, sizeof ea);
            if (strcmp(kt, et) || (ka[0] && ea[0] && strcmp(ka, ea)))
                continue;
            b->book = e;
            linked++;
            if (!e->print_pages && b->pages > 0)
                e->print_pages = b->pages;
        }
    }
    free(data);
    qsort(lib->paper, lib->npaper, sizeof(PaperEntry), cmp_paper);
    log_msg("library: %d paper books, %d with their EPUB", lib->npaper, linked);
}

static int paper_save(const Library *lib, const char *data_dir)
{
    size_t cap = 512, n = 0;
    for (int i = 0; i < lib->npaper; i++) {
        const PaperEntry *b = &lib->paper[i];
        cap += strlen(b->title) + strlen(b->author) + strlen(b->publisher) + strlen(b->isbn) + strlen(b->place) + 24;
    }
    char *buf = xmalloc(cap);
    n += snprintf(buf, cap, "# Libri cartacei di Simone (a casa). Una riga per libro, serve solo il titolo.\n"
                            "# titolo<TAB>autore<TAB>editore<TAB>pagine<TAB>ISBN<TAB>dove\n");
    for (int i = 0; i < lib->npaper; i++) {
        const PaperEntry *b = &lib->paper[i];
        n += snprintf(buf + n, cap - n, "%s\t%s\t%s\t", b->title, b->author, b->publisher);
        n += b->pages > 0 ? snprintf(buf + n, cap - n, "%d", b->pages) : 0;
        n += snprintf(buf + n, cap - n, "\t%s\t%s\n", b->isbn, b->place);
    }
    char path[1024];
    snprintf(path, sizeof path, "%s/cartacei.tsv", data_dir);
    int rc = write_file_atomic(path, buf, n);
    free(buf);
    log_msg("paper books: %d saved (rc %d)", lib->npaper, rc);
    return rc == 0 ? 0 : -2;
}

/* Tabs and newlines would break the file: they become spaces. */
static char *paper_field(const char *s)
{
    char *d = xstrdup(s ? s : "");
    for (char *p = d; *p; p++)
        if (*p == '\t' || *p == '\n' || *p == '\r')
            *p = ' ';
    return d;
}

int paper_add(Library *lib, const char *data_dir, const char *title, const char *author, const char *publisher, int pages)
{
    if (!title || !*title)
        return -1;
    lib->paper = xrealloc(lib->paper, (lib->npaper + 1) * sizeof(PaperEntry));
    PaperEntry *b = &lib->paper[lib->npaper++];
    memset(b, 0, sizeof *b);
    b->title = paper_field(title);
    b->author = normalize_author(paper_field(author), "");
    b->publisher = paper_field(publisher);
    b->pages = pages > 0 ? pages : 0;
    b->isbn = xstrdup("");
    b->place = xstrdup("");
    char kt[256], ka[256];
    match_key(b->title, kt, sizeof kt);
    match_key(b->author, ka, sizeof ka);
    for (int i = 0; i < lib->n && !b->book; i++) {
        char et[256], ea[256];
        match_key(lib->e[i].title, et, sizeof et);
        match_key(lib->e[i].author, ea, sizeof ea);
        if (!strcmp(kt, et) && (!ka[0] || !ea[0] || !strcmp(ka, ea)))
            b->book = &lib->e[i];
    }
    qsort(lib->paper, lib->npaper, sizeof(PaperEntry), cmp_paper);
    return paper_save(lib, data_dir);
}

int paper_remove(Library *lib, const char *data_dir, int index)
{
    if (index < 0 || index >= lib->npaper)
        return -1;
    PaperEntry *b = &lib->paper[index];
    free(b->title);
    free(b->author);
    free(b->publisher);
    free(b->isbn);
    free(b->place);
    memmove(b, b + 1, (lib->npaper - index - 1) * sizeof(PaperEntry));
    lib->npaper--;
    return paper_save(lib, data_dir);
}

/* "2019-03-07", "2019-03" or "2019" -> local noon of that day (the 1st of the month, 1 January). */
static long long parse_day(const char *s, int *prec)
{
    int y = 0, m = 1, d = 1;
    int k = sscanf(s, "%d-%d-%d", &y, &m, &d);
    *prec = 0;
    if (k < 1 || y < 1900 || y > 2200 || m < 1 || m > 12 || d < 1 || d > 31)
        return 0;
    *prec = k;
    struct tm tm = { .tm_year = y - 1900, .tm_mon = m - 1, .tm_mday = d, .tm_hour = 12, .tm_isdst = -1 };
    return (long long)mktime(&tm);
}

static int cmp_hist(const void *a, const void *b)
{
    const HistEntry *x = a, *y = b;
    if (x->finished_at != y->finished_at)
        return x->finished_at > y->finished_at ? -1 : 1;
    return strcasecmp(x->title, y->title);
}

/* Reading history: every line is a book Simone finished. A line whose EPUB is on the Kindle and was
 * never opened in Carbonella becomes "read" (100%, last read = that day), so it goes among the "Libri
 * letti" and counts in the goals of its year; books already opened keep their own state. */
static void history_load(Library *lib, const char *data_dir)
{
    char path[1024];
    snprintf(path, sizeof path, "%s/storico.tsv", data_dir);
    char *data = read_file(path, NULL);
    if (!data)
        return;
    int cap = 0, linked = 0;
    char *save = NULL;
    for (char *line = strtok_r(data, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
        line[strcspn(line, "\r")] = 0;
        if (line[0] == '#' || !line[0])
            continue;
        char *f[7] = { 0 };
        int nf = split_tsv(line, f, 7);
        if (nf < 2 || !f[0][0])
            continue;
        if (lib->nhist == cap) {
            cap = cap ? cap * 2 : 64;
            lib->hist = xrealloc(lib->hist, cap * sizeof(HistEntry));
        }
        HistEntry *h = &lib->hist[lib->nhist++];
        memset(h, 0, sizeof *h);
        h->title = xstrdup(f[0]);
        book_clean_title(h->title);
        h->author = normalize_author(xstrdup(f[1]), "");
        h->publisher = xstrdup(nf > 2 ? f[2] : "");
        h->finished_prec = 0;
        h->finished_at = nf > 3 ? parse_day(f[3], &h->finished_prec) : 0;
        h->pages = nf > 4 ? atoi(f[4]) : 0;
        h->rating = nf > 5 ? atoi(f[5]) : 0;
        if (h->rating < 0 || h->rating > 5)
            h->rating = 0;
        char kt[256], ka[256];
        match_key(h->title, kt, sizeof kt);
        match_key(h->author, ka, sizeof ka);
        for (int i = 0; i < lib->n && !h->book; i++) {
            LibEntry *e = &lib->e[i];
            char et[256], ea[256];
            match_key(e->title, et, sizeof et);
            match_key(e->author, ea, sizeof ea);
            if (strcmp(kt, et) || (ka[0] && ea[0] && strcmp(ka, ea)))
                continue;
            h->book = e;
            linked++;
            if (e->percent < 0) {
                e->percent = 100;
                e->last_read = h->finished_at > 0 ? h->finished_at : 1; /* 1: read, date unknown */
            }
            if (!e->print_pages && h->pages > 0)
                e->print_pages = h->pages;
        }
    }
    free(data);
    qsort(lib->hist, lib->nhist, sizeof(HistEntry), cmp_hist);
    int missing = library_mark_finished(lib);
    log_msg("library: reading history %d books, %d with their EPUB, %d finished not matched", lib->nhist, linked,
            missing);
}

void library_scan(Library *lib, const char *books_dir, const char *data_dir, const char *base_dir)
{
    double t0 = now_ms();
    library_free(lib);
    scan_dir(lib, books_dir, 0);

    /* titles from the cache, or from the files */
    char path[1024];
    snprintf(path, sizeof path, "%s/libreria.tsv", data_dir);
    char *cache = read_file(path, NULL);
    int from_cache = 0, opened = 0;
    if (cache) {
        char *save = NULL;
        for (char *line = strtok_r(cache, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
            char *f[8];
            if (split_tsv(line, f, 8) < 8) /* lines before v1.1 had no page list: read the book again */
                continue;
            LibEntry *e = library_find(lib, f[0]);
            if (e && !e->title && atoll(f[1]) == e->size && atoll(f[2]) == e->mtime) {
                e->title = xstrdup(f[3]);
                e->author = xstrdup(f[4]);
                e->text_bytes = atoll(f[5]);
                e->publisher = xstrdup(f[6]);
                e->print_pages_epub = atoi(f[7]);
                from_cache++;
            }
        }
        free(cache);
    }
    for (int i = 0; i < lib->n; i++) {
        LibEntry *e = &lib->e[i];
        if (e->title)
            continue;
        free(e->publisher);
        e->publisher = NULL;
        if (book_peek_meta(e->path, &e->title, &e->author, &e->publisher, &e->text_bytes,
                           &e->print_pages_epub) != 0) {
            const char *s = strrchr(e->path, '/');
            e->title = xstrdup(s ? s + 1 : e->path);
            e->author = xstrdup("(file non leggibile)");
        }
        if (!e->publisher)
            e->publisher = xstrdup("");
        sanitize(e->title);
        sanitize(e->author);
        sanitize(e->publisher);
        opened++;
    }
    /* titles and authors always clean, also the ones from an older cache */
    int changed = 0;
    for (int i = 0; i < lib->n; i++) {
        LibEntry *e = &lib->e[i];
        size_t tl = strlen(e->title);
        char *old = e->author;
        book_clean_title(e->title);
        e->author = normalize_author(e->author, e->path);
        changed |= strlen(e->title) != tl || e->author != old;
    }
    if (opened || changed) { /* the cache also gets the clean names */
        size_t cap = 4096, n = 0;
        char *buf = xmalloc(cap);
        for (int i = 0; i < lib->n; i++) {
            LibEntry *e = &lib->e[i];
            size_t need = strlen(e->path) + strlen(e->title) + strlen(e->author) + strlen(e->publisher) + 64;
            if (n + need > cap) {
                cap = (n + need) * 2;
                buf = xrealloc(buf, cap);
            }
            n += snprintf(buf + n, cap - n, "%s\t%lld\t%lld\t%s\t%s\t%lld\t%s\t%d\n", e->path, e->size,
                          e->mtime, e->title, e->author, e->text_bytes, e->publisher, e->print_pages_epub);
        }
        write_file_atomic(path, buf, n);
        free(buf);
    }

    /* saved positions */
    snprintf(path, sizeof path, "%s/posizioni.tsv", data_dir);
    char *pos = read_file(path, NULL);
    if (pos) {
        char *save = NULL;
        for (char *line = strtok_r(pos, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
            char *f[6];
            int nf = split_tsv(line, f, 6);
            if (nf < 5)
                continue;
            LibEntry *e = library_find(lib, f[0]);
            if (!e)
                continue;
            if (nf >= 6)
                e->pages = atoi(f[5]);
            e->spine = atoi(f[1]);
            e->pos = (uint32_t)strtoul(f[2], NULL, 10);
            e->percent = atoi(f[3]);
            e->last_read = atoll(f[4]);
        }
        free(pos);
    }
    /* pages of the paper edition: the EPUB page list, then the hand-checked tables */
    for (int i = 0; i < lib->n; i++) {
        lib->e[i].print_pages = lib->e[i].print_pages_epub;
        lib->e[i].print_edition = xstrdup("");
    }
    snprintf(path, sizeof path, "%s/pagine_carta.tsv", base_dir);
    print_pages_load(lib, path);
    snprintf(path, sizeof path, "%s/pagine_carta.tsv", data_dir);
    print_pages_load(lib, path);
    metadata_apply(lib, data_dir); /* corrected titles win; the cache above keeps the EPUB's */
    history_load(lib, data_dir);

    /* sorting moves the entries: remember which book each history line points to, by its path */
    const char **hp = lib->nhist ? xcalloc(lib->nhist, sizeof(char *)) : NULL;
    for (int i = 0; i < lib->nhist; i++)
        hp[i] = lib->hist[i].book ? lib->hist[i].book->path : NULL;
    qsort(lib->e, lib->n, sizeof(LibEntry), cmp_entries);
    desk_load(lib, data_dir);
    paper_load(lib, data_dir);
    for (int i = 0; i < lib->nhist; i++)
        lib->hist[i].book = hp[i] ? library_find(lib, hp[i]) : NULL;
    free(hp);
    ratings_apply(lib, data_dir);
    log_msg("library: %d books (%d from cache, %d opened) in %.0f ms", lib->n, from_cache, opened, now_ms() - t0);
}

void library_save_positions(const Library *lib, const char *data_dir)
{
    size_t cap = 4096, n = 0;
    char *buf = xmalloc(cap);
    for (int i = 0; i < lib->n; i++) {
        const LibEntry *e = &lib->e[i];
        if (e->percent < 0)
            continue;
        size_t need = strlen(e->path) + 96;
        if (n + need > cap) {
            cap = (n + need) * 2;
            buf = xrealloc(buf, cap);
        }
        n += snprintf(buf + n, cap - n, "%s\t%d\t%u\t%d\t%lld\t%d\n", e->path, e->spine, e->pos, e->percent,
                      e->last_read, e->pages);
    }
    char path[1024];
    snprintf(path, sizeof path, "%s/posizioni.tsv", data_dir);
    write_file_atomic(path, buf, n);
    free(buf);
}

void reading_log(const char *data_dir, const char *path, long long start, long long end, int pages)
{
    if (end - start < 10 && pages == 0)
        return;
    char file[1024];
    snprintf(file, sizeof file, "%s/letture.tsv", data_dir);
    FILE *f = fopen(file, "a");
    if (!f)
        return;
    fprintf(f, "%lld\t%lld\t%d\t%s\n", start, end, pages, path);
    fclose(f);
}

void library_free(Library *lib)
{
    for (int i = 0; i < lib->n; i++) {
        free(lib->e[i].path);
        free(lib->e[i].title);
        free(lib->e[i].author);
        free(lib->e[i].publisher);
        free(lib->e[i].print_edition);
        free(lib->e[i].epub_title);
        free(lib->e[i].epub_author);
    }
    for (int i = 0; i < lib->npaper; i++) {
        free(lib->paper[i].title);
        free(lib->paper[i].author);
        free(lib->paper[i].publisher);
        free(lib->paper[i].isbn);
        free(lib->paper[i].place);
    }
    free(lib->paper);
    for (int i = 0; i < lib->nhist; i++) {
        free(lib->hist[i].title);
        free(lib->hist[i].author);
        free(lib->hist[i].publisher);
    }
    free(lib->hist);
    free(lib->e);
    memset(lib, 0, sizeof *lib);
}
