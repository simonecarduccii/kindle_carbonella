/* Copertine originali pre-generate sul Mac (strumenti/copertine_kindle.py), una cartella sul Kindle:
 *   <id>.g4  altezza 320, <id>.m4 altezza 216 (la cella della Libreria): 8 byte di intestazione (larghezza e altezza
 *            reali, 4 byte ciascuna, little-endian), poi 4 bit per pixel (0 nero, 15 bianco), due pixel per byte
 *            (il primo nei 4 bit alti), (larghezza + 1) / 2 byte per riga
 * Il file si legge a ogni disegno e si libera subito: nessuna cache, un solo buffer alla volta.
 * File mancante, troncato o più lungo del previsto: si torna 0 e chi chiama disegna la copertina disegnata. */
#include "carbonella.h"
#include <time.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* <id>: nome del file senza estensione se sono solo caratteri sicuri (lettere, cifre, spazio . _ - ( )),
 * altrimenti "h" + FNV-1a a 64 bit del percorso intero, in 16 cifre esadecimali. Come il generatore. */
void cover_id(const char *path, char *out, size_t n)
{
    const char *base = strrchr(path, '/');
    base = base ? base + 1 : path;
    size_t len = strlen(base);
    const char *dot = strrchr(base, '.');
    if (dot && dot != base)
        len = (size_t)(dot - base);
    int safe = len > 0 && len <= 100 && base[0] != '.';
    for (size_t i = 0; safe && i < len; i++) {
        unsigned char ch = (unsigned char)base[i];
        safe = (ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || ch == ' ' ||
               ch == '.' || ch == '_' || ch == '-' || ch == '(' || ch == ')';
    }
    if (safe && len < n) {
        memcpy(out, base, len);
        out[len] = 0;
        return;
    }
    uint64_t h = 14695981039346656037ull;
    for (const unsigned char *p = (const unsigned char *)path; *p; p++)
        h = (h ^ *p) * 1099511628211ull;
    snprintf(out, n, "h%016llx", (unsigned long long)h);
}

/* Disegna la copertina originale del libro nel riquadro (x, y, w, h): intera (mai ritagliata), in proporzione
 * (la larghezza reale è nell'intestazione del file), centrata nel riquadro, scalata con la media dei pixel
 * sorgente sotto ogni pixel di arrivo (1:1 quando il riquadro è alto quanto il file). File .m4 se il riquadro
 * non è più alto di COVER_M4_H, .g4 altrimenti. Il rettangolo disegnato va in *out (se non NULL).
 * Ritorna 1 se ha disegnato, 0 se il file non c'è o non è valido (il canvas non è toccato). */
int cover_file_draw(Canvas *c, const char *dir, const char *book_path, float x, float y, float w, float h, Rect *out)
{
    int big = h > COVER_M4_H;
    char id[160], path[1024];
    cover_id(book_path, id, sizeof id);
    snprintf(path, sizeof path, "%s/%s.%s", dir, id, big ? "g4" : "m4");
    FILE *f = fopen(path, "rb");
    if (!f)
        return 0;
    uint8_t head[8];
    uint32_t sw = 0, sh = 0;
    if (fread(head, 1, 8, f) == 8) {
        sw = head[0] | head[1] << 8 | head[2] << 16 | (uint32_t)head[3] << 24;
        sh = head[4] | head[5] << 8 | head[6] << 16 | (uint32_t)head[7] << 24;
    }
    if (sw < 1 || sh < 1 || sw > COVER_MAX_DIM || sh > COVER_MAX_DIM) {
        fclose(f);
        return 0;
    }
    int stride = ((int)sw + 1) / 2;
    size_t size = (size_t)stride * sh;
    uint8_t *buf = malloc(size + 1);
    size_t got = buf ? fread(buf, 1, size + 1, f) : 0;
    fclose(f);
    if (got != size) {
        free(buf);
        return 0;
    }
    int bx = (int)lrintf(x), by = (int)lrintf(y), bw = (int)lrintf(x + w) - bx, bh = (int)lrintf(y + h) - by;
    int iw, ih;
    cover_fit(bw, bh, (int)sw, (int)sh, &iw, &ih);
    int ix = bx + (bw - iw) / 2, iy = by + (bh - ih) / 2;
    if (out)
        *out = (Rect){ ix, iy, iw, ih };
    for (int dy = iy < c->cy0 ? c->cy0 : iy; dy < iy + ih && dy < c->cy1; dy++) {
        int y0 = (dy - iy) * (int)sh / ih, y1 = (dy - iy + 1) * (int)sh / ih;
        if (y1 <= y0)
            y1 = y0 + 1;
        for (int dx = ix < c->cx0 ? c->cx0 : ix; dx < ix + iw && dx < c->cx1; dx++) {
            int x0 = (dx - ix) * (int)sw / iw, x1 = (dx - ix + 1) * (int)sw / iw;
            if (x1 <= x0)
                x1 = x0 + 1;
            int sum = 0, n = 0;
            for (int sy = y0; sy < y1; sy++)
                for (int sx = x0; sx < x1; sx++, n++) {
                    uint8_t b = buf[sy * stride + sx / 2];
                    sum += sx & 1 ? b & 15 : b >> 4;
                }
            /* 15 (bianco) = carta = inchiostro logico 0; 0 (nero) = inchiostro 255 = nero puro sullo schermo */
            c->px[(size_t)dy * c->w + dx] = (uint8_t)(((15 * n - sum) * 17 + n / 2) / n);
        }
    }
    free(buf);
    return 1;
}

/* Scala (sw x sh) per intero dentro (bw x bh), in proporzione, mai ritagliata: esce (*w, *h). */
void cover_fit(int bw, int bh, int sw, int sh, int *w, int *h)
{
    if ((long)bw * sh <= (long)bh * sw) {
        *w = bw;
        *h = (int)(((long)bw * sh + sw / 2) / sw);
    } else {
        *h = bh;
        *w = (int)(((long)bh * sw + sh / 2) / sh);
    }
}

void grid_caption(const char *author, int pages, int percent, char *l1, char *l2, char *l3, size_t n)
{
    l1[0] = l2[0] = l3[0] = 0;
    if (percent > 0 && percent <= 100)
        snprintf(l3, n, "%d%%", percent);
    if (author && *author)
        snprintf(l1, n, "%s", author);
    if (pages > 0)
        snprintf(l1[0] ? l2 : l1, n, pages == 1 ? "1 pagina" : "%d pagine", pages);
}

int page_count(int n, int per_page) { return n <= 0 ? 0 : (n + per_page - 1) / per_page; }

int page_slice(int n, int per_page, int page, int *start)
{
    *start = page * per_page;
    if (page < 0 || n <= 0 || *start >= n)
        return 0;
    return n - *start < per_page ? n - *start : per_page;
}

int book_matches(const char *title, const char *author, const char *query)
{
    size_t qn = query ? strlen(query) : 0;
    return qn && ((title && find_ci(title, strlen(title), query, qn, 0)) || (author && find_ci(author, strlen(author), query, qn, 0)));
}

int page_step(Key k) { return k == K_NEXT ? 1 : k == K_PREV ? -1 : 0; }

int page_move(int page, int pages, int step)
{
    int p = page + step;
    return p < 0 || p >= pages ? page : p;
}

void page_indicator(int page1, int pages, char *out, size_t n)
{
    snprintf(out, n, "%d/%d", pages < 1 ? 1 : page1, pages < 1 ? 1 : pages); /* sempre, anche con una pagina o nessun libro */
}

int read_year_step(Key k)
{
    return k == K_UP ? -1 : k == K_DOWN ? 1 : 0;
}

void read_date_str(long long t, int prec, char *out, size_t n)
{
    out[0] = 0;
    if (prec < 3 || t <= 1)
        return;
    time_t tt = (time_t)t;
    struct tm tm;
    localtime_r(&tt, &tm);
    snprintf(out, n, "%02d/%02d/%04d", tm.tm_mday, tm.tm_mon + 1, tm.tm_year + 1900);
}

void grid_caption_read(const char *author, long long t, int prec, char *l1, char *l2, size_t n)
{
    l1[0] = 0;
    if (author && *author)
        snprintf(l1, n, "%s", author);
    read_date_str(t, prec, l2, n);
}

Rect desk_cell_rect(int k, int y0)
{
    return grid_cell_rect_n(DESK_COLS, k, y0);
}

void tile_caption_pos(int w, int namew, int countw, int *count_x, int *name_max)
{
    (void)namew; /* the name is cut to the room left, never pushed under the number */
    *count_x = w - countw;
    *name_max = countw > 0 ? *count_x - TILE_CAP_GAP : w;
}

int grid_row_move(int n, int cols, int sel, int dir)
{
    int row = sel / cols, last = (n - 1) / cols;
    if (n <= 0 || (dir < 0 && row == 0) || (dir > 0 && row >= last))
        return -1;
    int q = sel + dir * cols;
    return q < n ? q : n - 1; /* incomplete last row: its last book */
}

int year_page(const int *year, int np, int p, int dir)
{
    if (p < 0 || p >= np || !dir)
        return -1;
    int q = p;
    while (q >= 0 && q < np && year[q] == year[p])
        q += dir;
    if (q < 0 || q >= np)
        return -1;
    while (q > 0 && year[q - 1] == year[q]) /* going up lands on the first page of that year */
        q--;
    return q;
}

void read_header(int year, int nbooks, int part, int parts, char *out, size_t n)
{
    char y[16];
    if (year < 0)
        snprintf(y, sizeof y, "Senza data");
    else
        snprintf(y, sizeof y, "%d", year);
    (void)part, (void)parts; /* l'indicatore delle pagine sta in basso, non nel titolo */
    if (nbooks != 1)
        snprintf(out, n, "%s · %d libri", y, nbooks);
    else
        snprintf(out, n, "%s · 1 libro", y);
}

void page_arrows(int page1, int pages, char *prev, char *next, size_t n)
{
    snprintf(prev, n, "%s", pages > 1 && page1 > 1 ? "‹ precedente" : "");
    snprintf(next, n, "%s", pages > 1 && page1 < pages ? "seguente ›" : "");
}

/* La copertina disegnata (600 x 800) scalata per intero nella cella della griglia, centrata: è la cella intera. */
Rect cover_cell_rect_n(int cw, int ch, int x, int y)
{
    int w, h;
    cover_fit(cw, ch, 600, 800, &w, &h);
    return (Rect){ x + (cw - w) / 2, y + (ch - h) / 2, w, h };
}

Rect grid_cell_rect_n(int cols, int i, int y0)
{
    int w = GRID_CELL_W(cols), h = GRID_CELL_H(cols);
    return (Rect){ 32 + (i % cols) * (w + GRID_GAP), y0 + (i / cols) * (h + GRID_CAP + GRID_ROW_GAP), w, h };
}

/* Titolo su al massimo 2 righe larghe maxw (wd = larghezza in px di una stringa): a capo tra le parole,
 * la seconda tagliata con "..." se non basta. Ritorna le righe usate (0 se vuoto). */
int text_two_lines(int maxw, int (*wd)(const char *), const char *s, char *l1, char *l2, size_t n)
{
    l1[0] = l2[0] = 0;
    while (*s == ' ')
        s++;
    if (!*s)
        return 0;
    size_t len = strlen(s), cut = 0;
    char t[256];
    if (len >= sizeof t)
        len = sizeof t - 1;
    memcpy(t, s, len);
    t[len] = 0;
    for (size_t i = 0; i <= len; i++) { /* l'ultimo spazio (o la fine) che sta ancora nella riga */
        if (t[i] != ' ' && t[i]) continue;
        char sv = t[i];
        t[i] = 0;
        int fits = wd(t) <= maxw;
        t[i] = sv;
        if (!fits)
            break;
        cut = i;
    }
    if (cut == 0) { /* una sola parola più larga della riga: spezza a caratteri */
        cut = 1;
        for (size_t i = 1; i <= len; i++) {
            if ((t[i] & 0xC0) == 0x80) continue;
            char sv = t[i];
            t[i] = 0;
            int fits = wd(t) <= maxw;
            t[i] = sv;
            if (!fits) break;
            cut = i;
        }
    }
    snprintf(l1, n, "%.*s", (int)cut, t);
    const char *r = t + cut;
    while (*r == ' ')
        r++;
    if (!*r)
        return 1;
    snprintf(l2, n, "%s", r);
    if (wd(l2) > maxw) { /* taglia (a confini UTF-8) finché con "..." sta nella riga */
        size_t e = strlen(l2);
        while (e > 0) {
            e--;
            while (e > 0 && (l2[e] & 0xC0) == 0x80) e--;
            snprintf(l2 + e, n - e, "...");
            if (wd(l2) <= maxw) break;
        }
    }
    return 2;
}
