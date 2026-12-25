/*
 * Fbench - fbrexx.c: the STREX port, FBENCH.1
 * Copyright (c) 2026 Francis C Bullen. MIT licence (see LICENSE).
 *
 * Scripts (STREX, the Atari's ARexx) can run Fbench's tests and, above
 * all, time their own work: a workflow across programs ("open a document
 * in EdWord, draw a picture in FPaint, put it in the document") is run
 * N times between FLOWSTART and FLOWSTOP, with FLOWSTEP marking each
 * step, and Fbench keeps the times on its 200 Hz clock and writes a
 * report (text, or PDF when the name ends in .PDF).  FLOWVALUE keeps
 * other measurements, such as CPU use read from TaskMan.  LABEL gives a
 * step, a measurement or one of Fbench's own tests the name the reports
 * show, and FLOWTITLE the report's heading.
 *
 * The port is optional at run time: without MiNT, MagiC or Geneva
 * there is none (rexxst.h).  Not in the PC GEM version.
 */
#include "fbench.h"
#include "pdf.h"
#include "rexxst.h"

RxsPort *fb_port;

#define MAXSTEPS 16
#define MAXVALS  16
#define MAXNOTES 16
#define MAXITER  500

typedef struct {
    char name[48];
    long n, sum, min, max;      /* steps: 200 Hz ticks; values: x 100   */
    char unit[12];
} STAT;

static char  flow_name[100];
static char  flow_title[64] = "Workflow automation report";

/* labels for steps and measurements, by their names: kept across FLOWs */
#define MAXLABELS 32
static struct { char key[48], text[64]; } labels[MAXLABELS];

static const char *lab(const char *key)
{
    short i;
    for (i = 0; i < MAXLABELS; i++)
        if (labels[i].key[0] && !strncmp(labels[i].key, key, sizeof labels[i].key - 1))
            return labels[i].text;
    return key;
}

/* label key (text "" takes the label off); 0 when the table is full */
static short set_label(const char *key, const char *text)
{
    short i, f = -1;
    for (i = 0; i < MAXLABELS; i++) {
        if (labels[i].key[0] && !strncmp(labels[i].key, key, sizeof labels[i].key - 1)) {
            if (!*text) labels[i].key[0] = 0;
            else strncpy(labels[i].text, text, sizeof labels[i].text - 1);
            return 1;
        }
        if (!labels[i].key[0] && f < 0) f = i;
    }
    if (!*text) return 1;
    if (f < 0) return 0;
    strncpy(labels[f].key, key, sizeof labels[f].key - 1);
    labels[f].key[sizeof labels[f].key - 1] = 0;
    strncpy(labels[f].text, text, sizeof labels[f].text - 1);
    labels[f].text[sizeof labels[f].text - 1] = 0;
    return 1;
}
static STAT  steps[MAXSTEPS], vals[MAXVALS];
static short nsteps, nvals, nnotes, niter, in_iter;
static long  nall;                          /* iterations, past MAXITER too */
static char  notes[MAXNOTES][100];
static long  iter_t[MAXITER], iter_min, iter_max, iter_sum;
static long  t_start, t_mark, flow_t0, flow_t1;

/* every step of every run, for the report's breakdown: the step (-1: the
   end of the run), its time, the run's time so far and the time since
   FLOW, all in ticks */
#define MAXMARKS 1500
typedef struct { short run, step; long d, inrun, total; } MARK;
static MARK  marks[MAXMARKS];
static short nmarks;

static void mark(short step, long d, long now)
{
    MARK *m;
    if (nmarks >= MAXMARKS) return;
    m = &marks[nmarks++];
    m->run = (short)(nall + 1);
    m->step = step;
    m->d = d;
    m->inrun = now - t_start;
    m->total = now - flow_t0;
}

/* ---- small helpers -------------------------------------------------- */

static char *word(char **p)
{
    char *s = *p, *w;
    while (*s == ' ' || *s == '\t') s++;
    if (!*s) { *p = s; return NULL; }
    if (*s == '"' || *s == '\'') {
        char q = *s++;
        w = s;
        while (*s && *s != q) s++;
    } else {
        w = s;
        while (*s && *s != ' ' && *s != '\t') s++;
    }
    if (*s) *s++ = 0;
    *p = s;
    return w;
}

static char *rest(char *p)
{
    char *e;
    while (*p == ' ' || *p == '\t') p++;
    if (*p == '"' || *p == '\'') {
        char q = *p++;
        e = strchr(p, q);
        if (e) *e = 0;
        return p;
    }
    return p;
}

static void upper(char *s) { for (; *s; s++) if (*s >= 'a' && *s <= 'z') *s -= 32; }

/* "12.5" or "-3" as hundredths; 0 if it isn't a number */
static int x100(const char *s, long *v)
{
    long i = 0, f = 0, d = 0;
    int neg = 0, any = 0;
    if (!s) return 0;
    if (*s == '-') { neg = 1; s++; } else if (*s == '+') s++;
    while (*s >= '0' && *s <= '9') { i = i * 10 + (*s++ - '0'); any = 1; if (i > 20000000L) return 0; }
    if (*s == '.' || *s == ',') {
        s++;
        while (*s >= '0' && *s <= '9') { if (d < 2) { f = f * 10 + (*s - '0'); d++; } s++; any = 1; }
    }
    if (*s || !any) return 0;
    while (d < 2) { f *= 10; d++; }
    *v = (i * 100 + f) * (neg ? -1 : 1);
    return 1;
}

static char *fmt100(long v, char *o)
{
    long a = v < 0 ? -v : v;
    sprintf(o, "%s%ld.%02ld", v < 0 ? "-" : "", a / 100, a % 100);
    return o;
}

static STAT *stat_of(STAT *t, short *n, short max, const char *name)
{
    short i;
    /* names are kept to sizeof name - 1 characters: compared that far */
    for (i = 0; i < *n; i++) if (!strncmp(t[i].name, name, sizeof t->name - 1)) return &t[i];
    if (*n >= max) return NULL;
    t = &t[(*n)++];
    memset(t, 0, sizeof(STAT));
    strncpy(t->name, name, sizeof t->name - 1);
    return t;
}

static void stat_add(STAT *s, long v)
{
    if (!s->n || v < s->min) s->min = v;
    if (!s->n || v > s->max) s->max = v;
    s->sum += v;
    s->n++;
}

static void flow_reset(const char *name)
{
    strncpy(flow_name, name, sizeof flow_name - 1);
    flow_name[sizeof flow_name - 1] = 0;
    nsteps = nvals = nnotes = niter = nmarks = 0;
    nall = 0;
    in_iter = 0;
    iter_min = iter_max = iter_sum = 0;
    flow_t0 = flow_t1 = hz200();
}

static long median(void)
{
    static long t[MAXITER];
    short i, j;
    long x;
    if (!niter) return 0;
    memcpy(t, iter_t, niter * sizeof(long));
    for (i = 1; i < niter; i++) {           /* insertion sort: 500 at most */
        x = t[i];
        for (j = i; j > 0 && t[j - 1] > x; j--) t[j] = t[j - 1];
        t[j] = x;
    }
    return niter & 1 ? t[niter / 2] : (t[niter / 2 - 1] + t[niter / 2]) / 2;
}

static void date_now(char *buf)
{
    unsigned short d = Tgetdate(), t = Tgettime();
    sprintf(buf, "%04d-%02d-%02d %02d:%02d", 1980 + (d >> 9), (d >> 5) & 15, d & 31, t >> 11, (t >> 5) & 63);
}

/* ticks to "1234" ms */
#define MS(t) ((t) * 5L)

/* ---- reports -------------------------------------------------------- */

/* the name column of the text report: as wide as the longest label
   (20 to 60 characters) */
static int name_width(void)
{
    short i;
    int w = 20, n;
    for (i = 0; i < nsteps; i++) if ((n = (int)strlen(lab(steps[i].name))) > w) w = n;
    for (i = 0; i < nvals; i++) if ((n = (int)strlen(lab(vals[i].name))) > w) w = n;
    return w > 60 ? 60 : w;
}

static void rule(FILE *f, int n)
{
    while (n-- > 0) fputc('-', f);
    fputc('\n', f);
}

static short report_txt(const char *path)
{
    FILE *f = fopen(path, "w");
    char date[24], a[20], b[20], c[20];
    short i;
    long avg, wall = MS(flow_t1 - flow_t0);
    int nw = name_width();
    if (!f) return 0;
    date_now(date);
    sysinfo_collect();
    fprintf(f, "Fbench %s - %s\n", FB_VERSION, flow_title);
    fprintf(f, "==========================================================\n");
    fprintf(f, "Workflow  : %s\n", flow_name[0] ? flow_name : "(unnamed)");
    fprintf(f, "Date      : %s\n", date);
    fprintf(f, "Driven by : STREX script through port %s\n", rxs_name(fb_port));
    fprintf(f, "Clock     : 200 Hz system timer (5 ms steps)\n\n");
    fprintf(f, "System\n------\n");
    for (i = 0; i < nsys && i < 14; i++) fprintf(f, "  %s\n", sysline[i]);
    fprintf(f, "\nIterations\n----------\n");
    if (!nall) fprintf(f, "  none timed (FLOWSTART ... FLOWSTOP)\n");
    else {
        avg = iter_sum / nall;
        fprintf(f, "  runs %ld, total %ld.%03ld s (wall clock %ld.%03ld s)\n", nall,
                MS(iter_sum) / 1000, MS(iter_sum) % 1000, wall / 1000, wall % 1000);
        fprintf(f, "  per run: min %ld ms, average %ld ms, median %ld ms, max %ld ms\n",
                MS(iter_min), MS(avg), MS(median()), MS(iter_max));
        fprintf(f, "  runs per minute: %ld\n", iter_sum ? 60L * 200L * nall / iter_sum : 0L);
    }
    if (nsteps) {
        fprintf(f, "\n  %-*s %5s %8s %8s %8s  share\n", nw, "Steps (ms)", "runs", "min", "avg", "max");
        rule(f, nw + 43);
        for (i = 0; i < nsteps; i++) {
            STAT *s = &steps[i];
            long sh = iter_sum ? s->sum * 100L / iter_sum : 0;
            fprintf(f, "  %-*.*s %5ld %8ld %8ld %8ld  %3ld%%\n", nw, nw, lab(s->name), s->n,
                    MS(s->min), MS(s->sum / s->n), MS(s->max), sh);
        }
    }
    if (nvals) {
        fprintf(f, "\n  %-*s %7s %10s %10s %10s\n", nw, "Measurements", "samples", "min", "avg", "max");
        rule(f, nw + 43);
        for (i = 0; i < nvals; i++) {
            STAT *s = &vals[i];
            fprintf(f, "  %-*.*s %7ld %10s %10s %10s %s\n", nw, nw, lab(s->name), s->n, fmt100(s->min, a),
                    fmt100(s->sum / s->n, b), fmt100(s->max, c), s->unit);
        }
    }
    if (nmarks) {
        /* every step of every run: its time, the run's time so far, and
           the time since the test began (FLOW) */
        fprintf(f, "\nEvery step (ms)\n---------------\n");
        fprintf(f, "  %4s  %-*s %8s %9s %11s\n", "Run", nw, "Step", "step", "run total", "since start");
        for (i = 0; i < nmarks; i++) {
            MARK *m = &marks[i];
            if (m->step < 0) {
                fprintf(f, "  %4d  %-*.*s %8ld %9ld %11ld\n\n", m->run, nw, nw, "(end of the run)",
                        MS(m->d), MS(m->inrun), MS(m->total));
            } else
                fprintf(f, "  %4d  %-*.*s %8ld %9ld %11ld\n", m->run, nw, nw, lab(steps[m->step].name),
                        MS(m->d), MS(m->inrun), MS(m->total));
        }
        if (nmarks == MAXMARKS) fprintf(f, "  (the first %d steps only)\n", MAXMARKS);
        if (nall) {
            long run_sum = 0;
            for (i = 0; i < nmarks; i++) if (marks[i].step < 0) run_sum += marks[i].inrun;
            fprintf(f, "  The test took %ld.%03ld s from FLOW to the last FLOWSTOP; the runs\n"
                       "  themselves %ld.%03ld s (the rest is the script between runs).\n",
                    MS(flow_t1 - flow_t0) / 1000, MS(flow_t1 - flow_t0) % 1000,
                    MS(run_sum) / 1000, MS(run_sum) % 1000);
        }
    }
    if (nnotes) {
        fprintf(f, "\nNotes\n-----\n");
        for (i = 0; i < nnotes; i++) fprintf(f, "  %s\n", notes[i]);
    }
    if (niter) {
        long top = iter_max > 0 ? iter_max : 1;
        fprintf(f, "\nEach run (ms)\n-------------\n");
        for (i = 0; i < niter; i++) {
            char bar[52];
            short k, n = (short)(iter_t[i] * 50 / top);
            for (k = 0; k < n && k < 50; k++) bar[k] = '#';
            bar[k] = 0;
            fprintf(f, "  %4d %7ld  %s\n", i + 1, MS(iter_t[i]), bar);
        }
    }
    fprintf(f, "\n(Fbench %s, https://github.com/FrankBRetro/fbench)\n", FB_VERSION);
    return fclose(f) == 0;
}

static short report_pdf(const char *path)
{
    /* text big enough to read on a screen as well as on paper: 11 pt
     * body, 13 pt headings */
    PDF *p = pdf_create(path);
    char date[24], s[160], a[20], b[20], c[20];
    short i, y;
    long avg;
    if (!p) return 0;
    date_now(date);
    sysinfo_collect();
    pdf_page(p);
    pdf_rect(p, 0, 0, PDF_W, 76, 40, 70, 120);
    pdf_fit(PF_HELVB, 20, flow_title, PDF_W - 80, s, sizeof s);
    pdf_text(p, 40, 36, PF_HELVB, 20, s, 255, 255, 255);
    sprintf(s, "Fbench %s  -  %s", FB_VERSION, date);
    pdf_text(p, 40, 60, PF_HELV, 11, s, 220, 230, 255);
    y = 104;
    pdf_fit(PF_HELVB, 15, flow_name[0] ? flow_name : "(unnamed)", PDF_W - 80, s, sizeof s);
    pdf_text(p, 40, y, PF_HELVB, 15, s, 0, 0, 0);
    y += 18;
    sprintf(s, "Driven by a STREX script through port %s; times on the 200 Hz system clock (5 ms steps).",
            rxs_name(fb_port));
    pdf_fit(PF_HELV, 10, s, PDF_W - 80, s, sizeof s);
    pdf_text(p, 40, y, PF_HELV, 10, s, 80, 80, 80);
    y += 26;

    pdf_text(p, 40, y, PF_HELVB, 13, "Summary", 40, 70, 120);
    y += 18;
    if (!nall) { pdf_text(p, 50, y, PF_HELV, 11, "No runs timed.", 0, 0, 0); y += 16; }
    else {
        avg = iter_sum / nall;
        sprintf(s, "%ld runs, %ld.%03ld s in total; %ld runs a minute", nall, MS(iter_sum) / 1000,
                MS(iter_sum) % 1000, iter_sum ? 60L * 200L * nall / iter_sum : 0L);
        pdf_text(p, 50, y, PF_HELV, 11, s, 0, 0, 0);
        y += 16;
        sprintf(s, "Per run: min %ld ms, average %ld ms, median %ld ms, max %ld ms",
                MS(iter_min), MS(avg), MS(median()), MS(iter_max));
        pdf_text(p, 50, y, PF_HELV, 11, s, 0, 0, 0);
        y += 16;
    }
    y += 10;
    if (nsteps) {
        long top = 1;
        for (i = 0; i < nsteps; i++) if (steps[i].sum / steps[i].n > top) top = steps[i].sum / steps[i].n;
        if (y > PDF_H - 50 - 16 * nsteps) { pdf_page(p); y = 50; }
        pdf_text(p, 40, y, PF_HELVB, 13, "Steps (average per run)", 40, 70, 120);
        y += 18;
        for (i = 0; i < nsteps; i++) {
            STAT *t = &steps[i];
            long av = t->sum / t->n;
            pdf_fit(PF_HELV, 11, lab(t->name), 205, s, sizeof s);
            pdf_text(p, 50, y, PF_HELV, 11, s, 0, 0, 0);
            pdf_rect(p, 262, y - 9, (short)(1 + av * 150 / top), 10, 70, 130, 200);
            sprintf(s, "%ld ms (%ld-%ld)", MS(av), MS(t->min), MS(t->max));
            pdf_text_r(p, PDF_W - 40, y, PF_HELV, 11, s, 0, 0, 0);
            y += 16;
        }
        y += 10;
    }
    if (nvals) {
        if (y > PDF_H - 50 - 16 * nvals) { pdf_page(p); y = 50; }
        pdf_text(p, 40, y, PF_HELVB, 13, "Measurements", 40, 70, 120);
        y += 18;
        for (i = 0; i < nvals; i++) {
            STAT *t = &vals[i];
            pdf_fit(PF_HELV, 11, lab(t->name), 205, s, sizeof s);
            pdf_text(p, 50, y, PF_HELV, 11, s, 0, 0, 0);
            if (t->n == 1) sprintf(s, "%s %s", fmt100(t->sum, a), t->unit);
            else sprintf(s, "%ld samples: min %s, average %s, max %s %s", t->n, fmt100(t->min, a),
                         fmt100(t->sum / t->n, b), fmt100(t->max, c), t->unit);
            pdf_fit(PF_HELV, 11, s, PDF_W - 40 - 262, s, sizeof s);
            pdf_text(p, 262, y, PF_HELV, 11, s, 0, 0, 0);
            y += 16;
        }
        y += 10;
    }
    if (niter) {
        short h = 120, x0 = 50, w = PDF_W - 100, bw;
        long top = iter_max > 0 ? iter_max : 1;
        if (y > PDF_H - 60 - h) { pdf_page(p); y = 50; }
        pdf_text(p, 40, y, PF_HELVB, 13, "Each run", 40, 70, 120);
        sprintf(s, "(the longest: %ld ms)", MS(top));
        pdf_text(p, 115, y, PF_HELV, 10, s, 80, 80, 80);
        y += 10;
        bw = (short)(w / niter);
        if (bw < 1) bw = 1;
        pdf_line(p, x0, y + h, x0 + w, y + h, 1, 120, 120, 120);
        for (i = 0; i < niter; i++) {
            short bh = (short)(iter_t[i] * (h - 4) / top);
            pdf_rect(p, x0 + i * bw, y + h - bh, bw > 2 ? bw - 1 : bw, bh, 70, 130, 200);
            if (bw >= 16) {                     /* room for the run's number */
                sprintf(s, "%d", i + 1);
                pdf_text_c(p, x0 + i * bw + bw / 2, y + h + 12, PF_HELV, 9, s, 80, 80, 80);
            }
        }
        y += h + 30;
    }
    if (nnotes) {
        if (y > PDF_H - 50 - nnotes * 15) { pdf_page(p); y = 50; }
        pdf_text(p, 40, y, PF_HELVB, 13, "Notes", 40, 70, 120);
        y += 18;
        for (i = 0; i < nnotes; i++) {
            pdf_fit(PF_HELV, 11, notes[i], PDF_W - 90, s, sizeof s);
            pdf_text(p, 50, y, PF_HELV, 11, s, 0, 0, 0);
            y += 15;
        }
        y += 10;
    }
    if (y > PDF_H - 60 - 12 * (nsys < 12 ? nsys : 12)) { pdf_page(p); y = 50; }
    pdf_text(p, 40, y, PF_HELVB, 13, "System", 40, 70, 120);
    y += 16;
    for (i = 0; i < nsys && i < 12; i++) {
        pdf_text(p, 50, y, PF_COUR, 9, sysline[i], 60, 60, 60);
        y += 12;
    }
    if (nmarks) {
        /* every step of every run, on pages of their own */
        long top = 1;
        for (i = 0; i < nmarks; i++) if (marks[i].d > top) top = marks[i].d;
        y = PDF_H;                              /* a new page first */
        for (i = 0; i < nmarks; i++) {
            MARK *m = &marks[i];
            if (y > PDF_H - 50) {
                pdf_page(p);
                y = 50;
                pdf_text(p, 40, y, PF_HELVB, 13, "Every step", 40, 70, 120);
                y += 15;
                pdf_text(p, 40, y, PF_HELV, 10, "each step's time, the run's time so far and the time since the test began",
                         80, 80, 80);
                y += 18;
                pdf_text(p, 50, y, PF_HELVB, 10, "Run", 0, 0, 0);
                pdf_text(p, 80, y, PF_HELVB, 10, "Step", 0, 0, 0);
                pdf_text_r(p, 405, y, PF_HELVB, 10, "step ms", 0, 0, 0);
                pdf_text_r(p, 480, y, PF_HELVB, 10, "run total", 0, 0, 0);
                pdf_text_r(p, PDF_W - 40, y, PF_HELVB, 10, "since start", 0, 0, 0);
                y += 5;
                pdf_line(p, 50, y, PDF_W - 40, y, 1, 150, 150, 150);
                y += 13;
            }
            if (m->step < 0) {
                pdf_rect(p, 50, y - 10, PDF_W - 90, 14, 230, 236, 246);
                sprintf(s, "%d", m->run);
                pdf_text(p, 50, y, PF_HELVB, 10, s, 0, 0, 0);
                pdf_text(p, 80, y, PF_HELVB, 10, "end of the run", 0, 0, 0);
            } else {
                sprintf(s, "%d", m->run);
                pdf_text(p, 50, y, PF_HELV, 10, s, 80, 80, 80);
                pdf_fit(PF_HELV, 10, lab(steps[m->step].name), 215, s, sizeof s);
                pdf_text(p, 80, y, PF_HELV, 10, s, 0, 0, 0);
                pdf_rect(p, 300, y - 8, (short)(1 + m->d * 50 / top), 8, 70, 130, 200);
            }
            sprintf(s, "%ld", MS(m->d));
            pdf_text_r(p, 405, y, m->step < 0 ? PF_HELVB : PF_HELV, 10, s, 0, 0, 0);
            sprintf(s, "%ld", MS(m->inrun));
            pdf_text_r(p, 480, y, m->step < 0 ? PF_HELVB : PF_HELV, 10, s, 0, 0, 0);
            sprintf(s, "%ld", MS(m->total));
            pdf_text_r(p, PDF_W - 40, y, m->step < 0 ? PF_HELVB : PF_HELV, 10, s, 0, 0, 0);
            y += m->step < 0 ? 19 : 14;
        }
    }
    return pdf_close(p);
}

/* ---- the commands ----------------------------------------------------- */

static long fb_command(void *user, char *line, RxsResult *out)
{
    char *p = line, *cmd = word(&p), *arg, buf[200];
    long now = hz200(), v;
    short i;
    (void)user;
    if (!cmd) return RXS_RC_WARN;
    upper(cmd);

    if (!strcmp(cmd, "VERSION")) { sprintf(buf, "Fbench %s", FB_VERSION); rxs_set_result(out, buf, -1); return 0; }
    if (!strcmp(cmd, "QUIT")) { quit_app = 1; return 0; }

    /* Fbench's own tests */
    if (!strcmp(cmd, "TESTS")) {
        char *t = (char *)malloc(ntests * 14L + 1);
        if (!t) return RXS_RC_ERROR;
        t[0] = 0;
        for (i = 0; i < ntests; i++) { if (i) strcat(t, " "); strcat(t, tests[i].key); }
        rxs_set_result(out, t, -1);
        free(t);
        return 0;
    }
    if (!strcmp(cmd, "RUN")) {                  /* RUN [ALL | key...]: none = selected */
        short keep[MAX_TESTS], n = 0;
        if (busy) return RXS_RC_WARN;
        arg = word(&p);
        if (arg) upper(arg);
        if (arg && strcmp(arg, "ALL")) {
            for (i = 0; i < ntests; i++) { keep[i] = res[i].sel; res[i].sel = 0; }
            for (; arg; arg = word(&p)) {
                short k = find_test(arg);
                if (k < 0) {                    /* unknown: nothing run */
                    for (i = 0; i < ntests; i++) res[i].sel = keep[i];
                    return RXS_RC_ERROR;
                }
                res[k].sel = 1;
            }
            fb_run(0);
            for (i = 0; i < ntests; i++) res[i].sel = keep[i];
        } else fb_run(arg != NULL);
        for (i = 0; i < ntests; i++) if (res[i].state == RS_OK) n++;
        sprintf(buf, "%d", n);
        rxs_set_result(out, buf, -1);
        return abort_run ? RXS_RC_WARN : 0;
    }
    if (!strcmp(cmd, "SCORE")) {                /* operations a second */
        arg = word(&p);
        i = arg ? find_test(arg) : -1;
        if (i < 0 || res[i].state != RS_OK) return RXS_RC_ERROR;
        fmt_score(buf, res[i].score);
        rxs_set_result(out, buf, -1);
        return 0;
    }
    if (!strcmp(cmd, "REPORT")) {               /* Fbench's own test report */
        arg = word(&p);
        if (!arg) return RXS_RC_ERROR;
        return fb_export(arg) ? 0 : RXS_RC_ERROR;
    }

    /* timing a workflow */
    if (!strcmp(cmd, "FLOW")) { flow_reset(rest(p)); return 0; }
    if (!strcmp(cmd, "FLOWSTART")) {
        if (in_iter) return RXS_RC_WARN;
        if (!nall && !nsteps && !nvals && !flow_name[0]) flow_reset("");
        t_start = t_mark = now;
        in_iter = 1;
        return 0;
    }
    if (!strcmp(cmd, "FLOWSTEP")) {
        STAT *s;
        if (!in_iter) return RXS_RC_WARN;
        arg = rest(p);
        s = stat_of(steps, &nsteps, MAXSTEPS, *arg ? arg : "step");
        if (!s) return RXS_RC_ERROR;
        stat_add(s, now - t_mark);
        mark((short)(s - steps), now - t_mark, now);
        sprintf(buf, "%ld", MS(now - t_mark));
        t_mark = now;
        rxs_set_result(out, buf, -1);
        return 0;
    }
    if (!strcmp(cmd, "FLOWSTOP")) {
        long d = now - t_start;
        if (!in_iter) return RXS_RC_WARN;
        in_iter = 0;
        mark(-1, now - t_mark, now);            /* the end of the run */
        if (niter < MAXITER) iter_t[niter++] = d;
        if (!nall || d < iter_min) iter_min = d;
        if (!nall || d > iter_max) iter_max = d;
        iter_sum += d;
        nall++;
        flow_t1 = now;
        sprintf(buf, "%ld", MS(d));
        rxs_set_result(out, buf, -1);
        return 0;
    }
    if (!strcmp(cmd, "FLOWVALUE")) {            /* name value [unit] */
        STAT *s;
        char *name = word(&p), *num = word(&p), *unit = word(&p);
        if (!name || !x100(num, &v)) return RXS_RC_ERROR;
        s = stat_of(vals, &nvals, MAXVALS, name);
        if (!s) return RXS_RC_ERROR;
        if (unit) { strncpy(s->unit, unit, sizeof s->unit - 1); s->unit[sizeof s->unit - 1] = 0; }
        stat_add(s, v);
        return 0;
    }
    if (!strcmp(cmd, "FLOWNOTE")) {
        if (nnotes >= MAXNOTES) return RXS_RC_WARN;
        strncpy(notes[nnotes], rest(p), sizeof notes[0] - 1);
        notes[nnotes][sizeof notes[0] - 1] = 0;
        nnotes++;
        return 0;
    }
    if (!strcmp(cmd, "LABEL")) {                /* LABEL name [text]: no text, no label */
        char *key = word(&p), *text = rest(p);
        if (!key) return RXS_RC_ERROR;
        i = find_test(key);
        if (i >= 0) {                           /* one of Fbench's own tests */
            test_set_label(i, text);
            results_changed();
            rxs_set_result(out, "TEST", -1);
            return 0;
        }
        if (strlen(text) > 63 || !set_label(key, text)) return RXS_RC_ERROR;
        rxs_set_result(out, "FLOW", -1);        /* a step or a measurement */
        return 0;
    }
    if (!strcmp(cmd, "FLOWTITLE")) {            /* the report's heading */
        char *t = rest(p);
        strncpy(flow_title, *t ? t : "Workflow automation report", sizeof flow_title - 1);
        flow_title[sizeof flow_title - 1] = 0;
        return 0;
    }
    if (!strcmp(cmd, "FLOWINFO")) {             /* "runs min avg max" in ms */
        sprintf(buf, "%ld %ld %ld %ld", nall, MS(iter_min), nall ? MS(iter_sum / nall) : 0L, MS(iter_max));
        rxs_set_result(out, buf, -1);
        return 0;
    }
    if (!strcmp(cmd, "FLOWREPORT")) {           /* file: .PDF, or text */
        short ok;
        arg = word(&p);
        if (!arg) return RXS_RC_ERROR;
        graf_mouse(BUSY_BEE, NULL);
        {   /* extension = after the last dot of the name (not the path), any case */
            const char *nm = strrchr(arg, '\\'), *dot;
            if (!nm) nm = strrchr(arg, '/');
            dot = strrchr(nm ? nm + 1 : arg, '.');
            ok = dot && (dot[1] | 32) == 'p' && (dot[2] | 32) == 'd' && (dot[3] | 32) == 'f' && !dot[4]
                 ? report_pdf(arg) : report_txt(arg);
        }
        graf_mouse(ARROW, NULL);
        if (!ok) return RXS_RC_ERROR;
        desk_refresh(arg);
        rxs_set_result(out, arg, -1);
        return 0;
    }
    return RXS_RC_FATAL;
}

void fb_rexx_open(void)
{
    fb_port = rxs_open("FBENCH", app_id, fb_command, NULL);
}

void fb_rexx_close(void)
{
    rxs_close(fb_port);
    fb_port = NULL;
}
