/* FBench's window. Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see ../LICENSE) */
#include "FORMS.H"
#include "ENGINE.H"
#include <draw.h>
#include <easy.h>
#include <table.h>
#include <theme.h>
#include <toolbar.h>
#include <formlow.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

const char fb_version[] = APP_VERSION;

static int shown[MAX_TESTS], many, group;       /* the tests of the list, in its order at first; the row's tag is the test's number */
static char now[100];                           /* what is being measured */

/* ---- the lists ---- */

static void number(char *b, long v)             /* v is ten times as much */
{
    fmt_score(b, v);
}

static long per_cent(int i)                     /* of the baseline; -1: nothing to compare with */
{
    long b = base[active_base].used ? base[active_base].val[i] : -1;
    return res[i].state == RS_OK && b > 0 ? res[i].score * 100L / b : -1;
}

static void row_text(int i, char *b)            /* one row of the list; b: 160 letters */
{
    char name[40], score[24], pct[16], swing[40];
    const RESULT *r = &res[i];
    long p = per_cent(i);
    sprintf(name, "%s%.30s", r->sel ? "\010 " : "  ", test_name(i));
    *score = *pct = *swing = 0;
    if (i == cur_run)
    {
        strcpy(score, "...");
    }
    else if (r->state == RS_OK)
    {
        number(score, r->score);
    }
    else if (r->state != RS_NONE)
    {
        strcpy(score, r->state == RS_NA ? "n/a" : "failed");
    }
    if (p >= 0)
    {
        sprintf(pct, p >= 10000 ? "%ldx" : "%ld", p >= 10000 ? p / 100 : p);
    }
    if (r->runs > 1)
    {
        swing_str(swing, r);
    }
    sprintf(b, "%s\t%s\t%s\t%s\t%.27s", name, score, pct, swing, r->note);
}

static int row_color(int i)
{
    long p = per_cent(i);
    return i == cur_run ? BLUE : res[i].state == RS_FAIL ? RED : p >= 100 ? DARK_GREEN : BLACK;
}

static void fill_groups(void)
{
    char b[80];
    int g, i, row = table_picked(&main_groups, -1);
    table_clear(&main_groups);
    for (g = 0; g < NGROUPS; g++)
    {
        int all = 0, chosen = 0;
        for (i = 0; i < ntests; i++)
        {
            if (tests[i].group == g)
            {
                all++;
                chosen += res[i].sel != 0;
            }
        }
        sprintf(b, "%.24s\t%d/%d", group_name[g], chosen, all);
        table_add(&main_groups, b, BLACK, g);
    }
    table_pick(&main_groups, row < 0 ? group : row, 1);
    ctl_redraw(&main_groups);
}

static void fill_tests(void)
{
    char b[200];
    int i;
    table_clear(&main_list);
    many = 0;
    for (i = 0; i < ntests; i++)
    {
        if (tests[i].group == group)
        {
            row_text(i, b);
            table_add(&main_list, b, row_color(i), i);
            shown[many++] = i;
        }
    }
    ctl_redraw(&main_list);
    ctl_redraw(&main_chart);
}

/* the rows stay where they are, however the user has sorted them */
static void refresh_tests(void)
{
    int row, c, n = table_rows(&main_list);
    for (row = 0; row < n; row++)
    {
        char b[200], *p = b, *q;
        int i = (int)table_tag(&main_list, row);
        row_text(i, b);
        for (c = 0; c < 5; c++)
        {
            q = strchr(p, '\t');
            if (q)
            {
                *q = 0;
            }
            table_set_cell(&main_list, row, c, p);
            p = q ? q + 1 : p + strlen(p);
        }
        table_color(&main_list, row, row_color(i));
    }
    ctl_redraw(&main_list);
    ctl_redraw(&main_chart);
}

static void fill_info(void)
{
    char b[200], *q;
    int i;
    table_clear(&main_info);
    for (i = 0; i < nsys; i++)
    {
        if (sysline[i][0] == '#')
        {
            table_add(&main_info, sysline[i] + 1, BLUE, 0);
            continue;
        }
        q = strstr(sysline[i], ": ");
        if (q && q - sysline[i] < 20)
        {
            int n = q - sysline[i];
            while (n && sysline[i][n - 1] == ' ')
            {
                n--;
            }
            sprintf(b, "  %.*s\t%s", n, sysline[i], q + 2);
            q = strstr(b, " (probed)");         /* here it is the system that says so */
            if (q)
            {
                *q = 0;
            }
        }
        else
        {
            sprintf(b, "\t%s", sysline[i]);
        }
        table_add(&main_info, b, BLACK, 0);
    }
    ctl_redraw(&main_info);
}

/* ---- the line at the bottom, and what can be done now ---- */

static void tell(void)
{
    MENUITEM *at[4];
    char b[200];
    int i;
    at[0] = &menu_m_base1;
    at[1] = &menu_m_base2;
    at[2] = &menu_m_base3;
    at[3] = &menu_m_base4;
    if (busy && *now)
    {
        strcpy(b, now + (*now == ' '));
    }
    else
    {
        sprintf(b, "Baseline: %.24s.  Blitter %s.  %s for each test%s", base[active_base].used ? base[active_base].name : "none", blitter_desc(), dur_ticks == 100 ? "0.5 s" : dur_ticks == 200 ? "1 s" : "3 s", long_run ? ", ten times" : "");
    }
    ctl_set_text(&main_line, b);
    for (i = 0; i < MAX_BASE && i < 4; i++)
    {
        sprintf(b, "%c: %.28s", 'A' + i, base[i].used ? base[i].name : "-");
        menu_label(at[i], b);
        menu_enable(at[i], base[i].used && !busy);
        menu_check(at[i], base[i].used && i == active_base);
    }
    menu_enable(&menu_m_run, !busy);
    menu_enable(&menu_m_all, !busy);
    menu_enable(&menu_m_stop, busy);
    menu_enable(&menu_m_blitter, !busy && engine_can_switch());
    toolbar_enable(&main_bar, 0, !busy);
    toolbar_enable(&main_bar, 1, !busy);
    toolbar_enable(&main_bar, 2, busy);
}

void show_results(void)
{
    if (frm_main.win)
    {
        refresh_tests();
        tell();
    }
}

void show_test(const char *what)
{
    strncpy(now, what, sizeof now - 1);
    if (*what && cur_run >= 0 && frm_main.win && tests[cur_run].group != group && table_picked(&main_groups, -1) != tests[cur_run].group)
    {
        group = tests[cur_run].group;           /* the list follows the measuring */
        table_pick(&main_groups, -1, 0);
        table_pick(&main_groups, group, 1);
        ctl_redraw(&main_groups);
        fill_tests();
    }
    tell();
}

void show_progress(int percent, const char *what)
{
    if (percent < 0)
    {
        form_title(&frm_progress, what);
        ctl_set_text(&progress_what, "");
        ctl_set(&progress_done, 0);
        form_show(&frm_progress);
        return;
    }
    if (percent > 100)
    {
        form_close(&frm_progress);
        return;
    }
    if (what)
    {
        ctl_set_text(&progress_what, what);
    }
    ctl_set(&progress_done, percent);
    app_poll();
}

/* ---- the columns: 1 % is at the bottom, 10000 % at the top, 100 % in the middle ---- */

static int height_of(long percent, int h)       /* a scale of powers of ten, without floating point */
{
    static const short tens[] = { 0, 30, 48, 60, 70, 78, 85, 90, 95, 100 };             /* 100 * log10 of 1 to 10 */
    long v = percent < 1 ? 1 : percent, low;
    int d = 0, i;
    while (v >= 100)
    {
        v /= 10;
        d++;
    }
    if (v >= 10)
    {
        low = v % 10;
        v /= 10;
        d++;
    }
    else
    {
        low = 0;
    }
    i = (int)v - 1;
    d = d * 100 + tens[i] + (tens[i + 1] - tens[i]) * (int)low / 10;
    return (int)((long)(d > 400 ? 400 : d) * h / 400);
}

static int chart_step(CONTROL *c, int *w, int *h)
{
    GRECT r;
    ctl_rect(c, &r);
    *w = r.w;
    *h = r.h - 2;
    return many ? (r.w - 48) / many : 1;
}

void on_chart_draw(FORM *f, CONTROL *c)
{
    int w, h, step = chart_step(c, &w, &h), i, line, picked = table_picked(&main_list, -1), base_there = base[active_base].used;
    long most = 1;
    (void)f;
    draw_color(BLACK);
    if (!many || step < 2)
    {
        return;
    }
    for (i = 0; i < many; i++)
    {
        if (res[shown[i]].state == RS_OK && res[shown[i]].score > most)
        {
            most = res[shown[i]].score;
        }
    }
    line = h / 2;
    draw_color(DARK_GREY);
    if (base_there)
    {
        draw_dash(2);
        draw_line(40, h / 4, w - 1, h / 4);
        draw_line(40, h * 3 / 4, w - 1, h * 3 / 4);
        draw_dash(0);
        draw_line(40, line, w - 1, line);
        draw_text(2, h / 4 - draw_text_height() / 2, " 10x");
        draw_text(2, line - draw_text_height() / 2, "100%");
        draw_text(2, h * 3 / 4 - draw_text_height() / 2, " 10%");
    }
    for (i = 0; i < many; i++)
    {
        int t = shown[i], x = 44 + i * step, y, thick = step > 4 ? step - 2 : step - 1;
        long p = per_cent(t);
        if (picked >= 0 && table_tag(&main_list, picked) == t)
        {
            draw_color(LIGHT_GREY);
            draw_box(x - 1, 0, thick + 2, h);
        }
        if (res[t].state != RS_OK)
        {
            continue;
        }
        if (p >= 0)
        {
            y = h - height_of(p, h);
            draw_color(p >= 100 ? GREEN : RED);
            if (draw_colours() < 4)
            {
                draw_pattern(p >= 100 ? 0 : 4);
            }
            draw_box(x, y < line ? y : line, thick, y < line ? line - y : y > line ? y - line : 1);
            draw_pattern(0);
        }
        else if (!base_there)
        {
            y = (int)(res[t].score * (long)h / most);
            draw_color(BLUE);
            draw_box(x, h - y, thick, y ? y : 1);
        }
    }
}

void on_chart(FORM *f, CONTROL *c)
{
    int w, h, step = chart_step(c, &w, &h), i = step ? ((int)f->x - 44) / step : -1, row;
    if (i < 0 || i >= many || f->x < 44)
    {
        return;
    }
    for (row = 0; row < table_rows(&main_list); row++)
    {
        if (table_tag(&main_list, row) == shown[i])
        {
            table_pick(&main_list, -1, 0);
            table_pick(&main_list, row, 1);
            ctl_redraw(&main_list);
            ctl_redraw(c);
        }
    }
}

/* ---- choosing tests ---- */

static void chosen_again(void)
{
    fill_groups();
    refresh_tests();
}

void on_groups(FORM *f, CONTROL *c)
{
    int row = table_picked(c, -1);
    (void)f;
    if (row >= 0 && table_tag(c, row) != group)
    {
        group = (int)table_tag(c, row);
        fill_tests();
    }
}

void on_group(FORM *f, CONTROL *c)
{
    int i, on = 0;
    (void)f;
    (void)c;
    if (busy)
    {
        return;
    }
    for (i = 0; i < ntests; i++)
    {
        on |= tests[i].group == group && !res[i].sel;
    }
    for (i = 0; i < ntests; i++)
    {
        if (tests[i].group == group)
        {
            res[i].sel = on;
        }
    }
    chosen_again();
}

void on_test(FORM *f, CONTROL *c)
{
    int row, first = table_picked(c, -1), on;
    (void)f;
    if (busy || first < 0)
    {
        return;
    }
    on = !res[table_tag(c, first)].sel;
    for (row = first; row >= 0; row = table_picked(c, row))
    {
        res[table_tag(c, row)].sel = on;
    }
    chosen_again();
}

static void choose(int what)                    /* -1: all, -2: none, or a group */
{
    int i;
    if (busy)
    {
        return;
    }
    for (i = 0; i < ntests; i++)
    {
        res[i].sel = what == -1 || tests[i].group == what;
    }
    chosen_again();
}

void m_every(FORM *f, CONTROL *c)
{
    choose(-1);
}

void m_none(FORM *f, CONTROL *c)
{
    choose(-2);
}

void m_only(FORM *f, CONTROL *c)
{
    choose(group);
}

/* ---- measuring ---- */

static int refuse(void)                         /* one thing after another */
{
    if (busy)
    {
        app_say("The tests are still running.");
    }
    return busy;
}

void m_run(FORM *f, CONTROL *c)
{
    if (!refuse())
    {
        engine_run(0);
    }
}

void m_all(FORM *f, CONTROL *c)
{
    if (!refuse())
    {
        engine_run(1);
    }
}

void m_stop(FORM *f, CONTROL *c)
{
    abort_run = 1;
}

/* ---- files ---- */

static int ask(const char *title, const char *mask, const char *name, char *path)
{
    static char folder[130];
    char *q;
    sprintf(path, "%s%s", folder, name);
    if (!file_pick(path, title, mask))
    {
        return 0;
    }
    strcpy(folder, path);
    q = strrchr(folder, '\\');
    if (q)
    {
        q[1] = 0;
    }
    else
    {
        *folder = 0;
    }
    return 1;
}

static void written(int ok, const char *path)
{
    if (ok)
    {
        desk_refresh(path);
    }
    else
    {
        app_say("The file could not be written.");
    }
}

void m_load(FORM *f, CONTROL *c)
{
    char path[160];
    int slot;
    if (refuse() || !ask("Load a baseline", "*.FBP", "", path))
    {
        return;
    }
    slot = baseline_load(path);
    if (slot < 0)
    {
        app_say("There are no FBench results in that file.");
        return;
    }
    active_base = slot;
    show_results();
}

void m_save(FORM *f, CONTROL *c)
{
    char path[160];
    if (!refuse() && ask("Save this machine's profile", "*.FBP", "MACHINE.FBP", path))
    {
        written(profile_save(path), path);
    }
}

void m_text(FORM *f, CONTROL *c)
{
    char path[160];
    if (!refuse() && ask("Report as text", "*.TXT", "FBENCH.TXT", path))
    {
        written(fb_export(path), path);
    }
}

void m_pdf(FORM *f, CONTROL *c)
{
    char path[160];
    int i, any = 0, ok;
    if (refuse())
    {
        return;
    }
    for (i = 0; i < ntests; i++)
    {
        any |= res[i].state != RS_NONE;
    }
    if (!any && !app_yes("No tests have been run yet. A report that only describes the machine?"))
    {
        return;
    }
    if (ask("Report as PDF", "*.PDF", "RESULTS.PDF", path))
    {
        prog_open("Report");
        ok = machine_report(path);
        prog_close();
        written(ok, path);
    }
}

void m_blitter(FORM *f, CONTROL *c)
{
    char path[160], said[100];
    if (refuse() || !app_yes("This runs the chosen tests twice, without and with the blitter, and compares them in a PDF file. Start?"))
    {
        return;
    }
    if (ask("Blitter report", "*.PDF", "BLITTER.PDF", path))
    {
        engine_blitter(path, said);
        if (*said)
        {
            app_say(said);
        }
    }
}

void m_compare(FORM *f, CONTROL *c)
{
    char path[160], said[120], *q;
    if (refuse() || !ask("A profile in the folder to compare", "*.FBP", "", path))
    {
        return;
    }
    q = strrchr(path, '\\');
    if (q)
    {
        q[1] = 0;
    }
    else
    {
        *path = 0;
    }
    engine_compare(path, said);
    app_say(said);
}

/* ---- baselines ---- */

static void baseline(int i)
{
    if (base[i].used && !busy)
    {
        active_base = i;
        show_results();
    }
}

void m_base1(FORM *f, CONTROL *c)
{
    baseline(0);
}

void m_base2(FORM *f, CONTROL *c)
{
    baseline(1);
}

void m_base3(FORM *f, CONTROL *c)
{
    baseline(2);
}

void m_base4(FORM *f, CONTROL *c)
{
    baseline(3);
}

void m_clear(FORM *f, CONTROL *c)
{
    if (!busy)
    {
        baseline_clear();
        show_results();
    }
}

/* ---- the window ---- */

void m_results(FORM *f, CONTROL *c)
{
    form_show(&frm_main);
    ctl_set(&main_page, 0);
}

void m_machine(FORM *f, CONTROL *c)
{
    form_show(&frm_main);
    sysinfo_collect();
    fill_info();
    ctl_set(&main_page, 1);
}

void on_bar(FORM *f, CONTROL *c)
{
    static const HANDLER does[] = { m_run, m_all, m_stop, NULL, m_load, m_save, m_pdf };
    int i = (int)ctl_value(c);
    if (i >= 0 && i < 7 && does[i])
    {
        does[i](f, c);
    }
}

void on_key(FORM *f, CONTROL *c)
{
    if ((f->keycode & 255) == ' ' && table_picked(&main_list, -1) >= 0)
    {
        on_test(f, &main_list);
        f->keycode = 0;
    }
    else if ((f->keycode & 255) == 27 && busy)
    {
        abort_run = 1;
        f->keycode = 0;
    }
}

void on_open(FORM *f, CONTROL *c)
{
    fill_groups();
    fill_tests();
    fill_info();
    tell();
}

void on_main_done(FORM *f, CONTROL *c)
{
    abort_run = quit_app = 1;
    app_quit();
}

void m_quit(FORM *f, CONTROL *c)
{
    on_main_done(f, c);
}

/* ---- settings ---- */

void on_setup_open(FORM *f, CONTROL *c)
{
    char *b = malloc(MAX_FONTS * 40);
    int i;
    ctl_set_text(&setup_name, machine_desc);
    ctl_set(&setup_length, dur_ticks == 100 ? 0 : dur_ticks == 200 ? 1 : 2);
    if (b)
    {
        *b = 0;
        for (i = 0; i < nfonts; i++)
        {
            strcat(b, i ? "\n" : "");
            strcat(b, fonts[i].name);
        }
        ctl_set_text(&setup_font, b);
        free(b);
    }
    ctl_set(&setup_font, gfont);
    ctl_enable(&setup_font, nfonts > 1);
    ctl_set(&setup_ten, long_run);
    ctl_set(&setup_blitter, blitter_on);
    ctl_enable(&setup_blitter, engine_can_switch());
    ctl_set(&setup_mouse, mouse_vis);
    ctl_set(&setup_polite, polite);
}

void on_setup_ok(FORM *f, CONTROL *c)
{
    static const short ticks[] = { 100, 200, 600 };
    if (strcmp(ctl_text(&setup_name), machine_desc))
    {
        engine_describe(ctl_text(&setup_name));
        set_setting_text("machine", machine_desc);
    }
    dur_ticks = ticks[ctl_value(&setup_length)];
    engine_font((int)ctl_value(&setup_font));
    long_run = (short)ctl_value(&setup_ten);
    mouse_vis = (short)ctl_value(&setup_mouse);
    polite = (short)ctl_value(&setup_polite);
    if (engine_can_switch() && ctl_value(&setup_blitter) != blitter_on)
    {
        blit_set((short)ctl_value(&setup_blitter));
    }
    set_setting_number("ticks", dur_ticks);
    set_setting_number("ten", long_run);
    set_setting_number("mouse", mouse_vis);
    set_setting_number("polite", polite);
    sysinfo_collect();
    fill_info();
    tell();
}

void m_setup(FORM *f, CONTROL *c)
{
    if (!refuse())
    {
        form_show(&frm_setup);
    }
}

void app_start(void)
{
    hook_end = engine_end;
    if (!engine_start())
    {
        app_say("The VDI gives no workstation.");
        app_quit();
        return;
    }
    dur_ticks = setting_number("ticks", dur_ticks);
    long_run = (short)setting_number("ten", long_run);
    mouse_vis = (short)setting_number("mouse", mouse_vis);
    polite = (short)setting_number("polite", polite);
    engine_describe(setting_text("machine", ""));
    ctl_set_text(&about_version, "Version " APP_VERSION);
    form_show(&frm_main);
}
