/*
 * Carbonella - the pages of the whole book, counted for real (Simone, 2 Dec 2026: "il totale pagine
 * cambiava leggendo", he reached the end of "Mr Gwyn" without knowing).
 *
 * The book is paginated once, chapter by chapter, with the same layout the reader uses: the "di N" is
 * then exact and never moves while reading. The count is saved in dati/impaginazione.tsv, one line per
 * book and layout, so the next opening is instant; it is counted again only when the book file or the
 * layout (text size, line spacing, margins, justification, hyphenation, screen) changes.
 *
 *   path <TAB> layout signature <TAB> file size <TAB> file mtime <TAB> pages of spine 0,1,2,...
 *
 * Paginating a long book on the K4 takes seconds, so it happens in small steps (pagemap_step) between
 * key presses; until it is complete the reader keeps its estimate.
 */
#include "carbonella.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/* Bump when layout.c changes how text is laid out: every saved count is then redone. */
#define PAGEMAP_LAYOUT_VERSION 1
#define PAGEMAP_FILE "impaginazione.tsv"
#define PAGEMAP_KEEP 300 /* lines kept in the file (one per book and layout) */

static void signature(const LayoutParams *lp, char *out, size_t n)
{
    snprintf(out, n, "v%d:%dx%d:m%d,%d,%d:s%d:l%d:j%d:i%d:h%d", PAGEMAP_LAYOUT_VERSION, lp->width, lp->height,
             lp->margin_x, lp->margin_top, lp->margin_bottom, lp->size, lp->line_pct, lp->justify, lp->indent,
             lp->hyphenate);
}

static void file_id(const char *path, long long *size, long long *mtime)
{
    struct stat st;
    *size = *mtime = 0;
    if (stat(path, &st) == 0) {
        *size = st.st_size;
        *mtime = st.st_mtime;
    }
}

void pagemap_free(PageMap *pm)
{
    free(pm->pages);
    free(pm->path);
    memset(pm, 0, sizeof *pm);
}

static void recount(PageMap *pm)
{
    pm->total = 0;
    pm->done = 0;
    for (int i = 0; i < pm->nspine; i++)
        if (pm->pages[i] > 0) {
            pm->total += pm->pages[i];
            pm->done++;
        }
    pm->complete = pm->done == pm->nspine;
}

int pagemap_open(PageMap *pm, const Book *b, const LayoutParams *lp, const char *data_dir)
{
    pagemap_free(pm);
    pm->nspine = b->nspine;
    pm->pages = xcalloc(b->nspine > 0 ? b->nspine : 1, sizeof(int));
    pm->path = xstrdup(b->path);
    snprintf(pm->data_dir, sizeof pm->data_dir, "%s", data_dir);
    signature(lp, pm->sig, sizeof pm->sig);
    file_id(b->path, &pm->size, &pm->mtime);

    char path[1024];
    snprintf(path, sizeof path, "%s/" PAGEMAP_FILE, data_dir);
    char *data = read_file(path, NULL);
    if (data) {
        char *save = NULL;
        for (char *line = strtok_r(data, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
            char *f[5];
            int nf = 0;
            f[nf++] = line;
            for (char *p = line; *p && nf < 5; p++)
                if (*p == '\t') {
                    *p = 0;
                    f[nf++] = p + 1;
                }
            if (nf < 5 || strcmp(f[0], pm->path) || strcmp(f[1], pm->sig) || atoll(f[2]) != pm->size ||
                atoll(f[3]) != pm->mtime)
                continue;
            int i = 0;
            for (char *p = f[4]; *p && i < pm->nspine; i++) {
                pm->pages[i] = atoi(p);
                p = strchr(p, ',');
                if (!p)
                    break;
                p++;
            }
            if (i < pm->nspine - 1) /* a different number of chapters: count again */
                memset(pm->pages, 0, pm->nspine * sizeof(int));
            break;
        }
        free(data);
    }
    recount(pm);
    log_msg("pagemap: %s %s, %d/%d chapters known, %d pages", pm->path, pm->complete ? "from file" : "to count",
            pm->done, pm->nspine, pm->total);
    return pm->complete;
}

static void pagemap_save(const PageMap *pm)
{
    char path[1024];
    snprintf(path, sizeof path, "%s/" PAGEMAP_FILE, pm->data_dir);
    char *old = read_file(path, NULL);
    size_t cap = (old ? strlen(old) : 0) + strlen(pm->path) + 256 + (size_t)pm->nspine * 8, n = 0;
    char *buf = xmalloc(cap);
    n += snprintf(buf + n, cap - n, "%s\t%s\t%lld\t%lld\t", pm->path, pm->sig, pm->size, pm->mtime);
    for (int i = 0; i < pm->nspine; i++)
        n += snprintf(buf + n, cap - n, "%s%d", i ? "," : "", pm->pages[i]);
    n += snprintf(buf + n, cap - n, "\n");
    /* the newest line first; the same book with the same layout only once; at most PAGEMAP_KEEP lines */
    int kept = 1;
    size_t plen = strlen(pm->path), slen = strlen(pm->sig);
    char *save = NULL;
    for (char *line = old ? strtok_r(old, "\n", &save) : NULL; line && kept < PAGEMAP_KEEP;
         line = strtok_r(NULL, "\n", &save)) {
        if (!strncmp(line, pm->path, plen) && line[plen] == '\t' && !strncmp(line + plen + 1, pm->sig, slen) &&
            line[plen + 1 + slen] == '\t')
            continue;
        n += snprintf(buf + n, cap - n, "%s\n", line);
        kept++;
    }
    free(old);
    write_file_atomic(path, buf, n);
    free(buf);
}

int pagemap_step(PageMap *pm, Book *b, const LayoutParams *lp, double budget_ms)
{
    if (pm->complete || !pm->pages)
        return 1;
    double t0 = now_ms();
    Pagination pg = { 0 };
    for (int s = 0; s < pm->nspine; s++) {
        if (pm->pages[s] > 0)
            continue;
        Chapter *c = book_chapter(b, s);
        if (c) {
            paginate(lp, c, &pg);
            pm->pages[s] = pg.n > 0 ? pg.n : 1;
            chapter_free(c);
        } else {
            pm->pages[s] = 1; /* unreadable: the reader shows one empty page */
        }
        if (now_ms() - t0 >= budget_ms)
            break;
    }
    free(pg.starts);
    recount(pm);
    if (pm->complete) {
        pagemap_save(pm);
        log_msg("pagemap: %s counted, %d pages", pm->path, pm->total);
    }
    return pm->complete;
}

void pagemap_set_chapter(PageMap *pm, int spine, int pages)
{
    if (!pm->pages || spine < 0 || spine >= pm->nspine || pages < 1 || pm->pages[spine] > 0)
        return;
    pm->pages[spine] = pages;
    recount(pm);
    if (pm->complete) {
        pagemap_save(pm);
        log_msg("pagemap: %s counted, %d pages", pm->path, pm->total);
    }
}

int pagemap_first_page(const PageMap *pm, int spine)
{
    int p = 1;
    for (int i = 0; i < spine && i < pm->nspine; i++)
        p += pm->pages[i];
    return p;
}

int pagemap_chapter_ends(const PageMap *pm, const Book *b, int *out, int max)
{
    if (!pm->complete || max <= 0)
        return 0;
    /* chapters = the table of contents, by the spine item each entry starts in (in order, no repeats);
     * without a usable one, every spine item with text */
    int *starts = xcalloc(pm->nspine + 1, sizeof(int));
    int ns = 0;
    for (int i = 0; i < b->ntoc; i++) {
        int s = b->toc[i].spine;
        if (s > 0 && s < pm->nspine && (ns == 0 || s > starts[ns - 1]))
            starts[ns++] = s;
    }
    if (ns < 2)
        for (int s = ns = 0; s < pm->nspine; s++)
            starts[ns++] = s;
    int n = 0;
    /* from the second chapter: what comes before the first one (cover, title page) is not a chapter */
    for (int i = 1; i < ns && n < max; i++) {
        int end = pagemap_first_page(pm, starts[i]) - 1; /* the page before the next chapter starts */
        if (end >= 1 && (n == 0 || end > out[n - 1]))
            out[n++] = end;
    }
    if (n < max && (n == 0 || out[n - 1] < pm->total))
        out[n++] = pm->total; /* the end of the last chapter is the end of the book */
    free(starts);
    return n;
}
