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

/* ---- the results: the FBench above draws them ---- */

void ui_view(GRECT *r)
{
    ctl_rect(&main_view, r);
    r->x++;
    r->y++;
    r->w -= 2;
    r->h -= 2;
}

void ui_line(const char *s)
{
    ctl_set_text(&main_line, s + (*s == ' '));
}

void ui_title(const char *s)
{
    char b[70];
    sprintf(b, "%.66s", s + (*s == ' '));
    form_title(&frm_main, b);
}

void on_view_draw(FORM *f, CONTROL *c)
{
    GRECT r;
    int x, y, w, h;
    (void)f;
    ctl_rect(c, &r);
    draw_area(&x, &y, &w, &h);
    engine_draw(r.x + x, r.y + y, w, h);
}

void on_view_click(FORM *f, CONTROL *c)
{
    GRECT r;
    ctl_rect(c, &r);
    engine_click(r.x + (int)f->x, r.y + (int)f->y);
}

/* closed while tests run, and open again afterwards */
void ui_results(int show)
{
    static int was;
    if (show && was)
    {
        form_show(&frm_main);
        engine_window(frm_main.win);
    }
    else if (!show)
    {
        was = frm_main.win > 0;
        if (was)
        {
            form_close(&frm_main);
        }
    }
}

/* ---- the machine ---- */

static void fill_info(void)
{
    char b[200], *q;
    int i;
    table_clear(&sysinfo_info);
    for (i = 0; i < nsys; i++)
    {
        if (sysline[i][0] == '#')
        {
            table_add(&sysinfo_info, sysline[i] + 1, BLUE, 0);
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
        table_add(&sysinfo_info, b, BLACK, 0);
    }
    ctl_redraw(&sysinfo_info);
}

/* ---- what can be done now ---- */

static void tell(void)
{
    static MENUITEM *const at[4] = { &menu_m_base1, &menu_m_base2, &menu_m_base3, &menu_m_base4 };
    static MENUITEM *const idle[] = { &menu_m_run, &menu_m_all, &menu_m_ten, &menu_m_polite, &menu_m_load, &menu_m_clear, &menu_m_pdf, &menu_m_text, &menu_m_save, &menu_m_compare, &menu_m_desc, NULL };
    char b[60];
    int i;
    for (i = 0; i < 4; i++)
    {
        sprintf(b, "%c: %.28s", 'A' + i, base[i].used ? base[i].name : "(empty)");
        menu_label(at[i], b);
        menu_enable(at[i], base[i].used && !busy);
        menu_check(at[i], base[i].used && i == active_base);
    }
    for (i = 0; idle[i]; i++)
    {
        menu_enable(idle[i], !busy);
    }
    menu_enable(&menu_m_blitrep, !busy && engine_can_switch());
    menu_enable(&menu_m_blitter, !busy && engine_can_switch());
    menu_check(&menu_m_blitter, blitter_on);
    menu_check(&menu_m_short, dur_ticks == 100);
    menu_check(&menu_m_norm, dur_ticks == 200);
    menu_check(&menu_m_long, dur_ticks == 600);
    menu_check(&menu_m_ten, long_run);
    menu_enable(&menu_m_font, nfonts > 1);
    menu_check(&menu_m_mouse, mouse_vis);
    menu_check(&menu_m_polite, polite);
}

void show_results(void)
{
    tell();
}

void show_test(const char *what)
{
    (void)what;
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

/* ---- choosing tests ---- */

static void choose(int what)                    /* -1: all, -2: none, or a group */
{
    if (!busy)
    {
        engine_choose(what);
        ctl_redraw(&main_view);
    }
}

#define DO(name, what) void name(FORM *f, CONTROL *c) { (void)f; (void)c; what; }
DO(m_every, choose(-1))
DO(m_none, choose(-2))
DO(m_g0, choose(GRP_VDI))
DO(m_g1, choose(GRP_AES))
DO(m_g2, choose(GRP_ALIGN))
DO(m_g3, choose(GRP_FULL))
DO(m_g4, choose(GRP_GDOS))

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
    engine_info();
    results_changed();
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

void m_blitrep(FORM *f, CONTROL *c)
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
        engine_info();
        results_changed();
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
        engine_info();
        results_changed();
    }
}

/* ---- the windows ---- */

void m_results(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    if (!busy)
    {
        form_show(&frm_main);
        engine_window(frm_main.win);
    }
}

void m_machine(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    sysinfo_collect();
    form_show(&frm_sysinfo);
    fill_info();
}

/* a window that is closed comes back from the menu */
void on_window_done(FORM *f, CONTROL *c)
{
    (void)c;
    if (f == &frm_main)
    {
        engine_window(0);
    }
}

void on_main_size(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    engine_sized();
}

void on_bar(FORM *f, CONTROL *c)
{
    static const HANDLER does[] = { m_run, m_all, NULL, m_load, m_save, m_pdf };
    int i = (int)ctl_value(c);
    if (i >= 0 && i < 6 && does[i])
    {
        does[i](f, c);
    }
}

void on_key(FORM *f, CONTROL *c)
{
    static const struct
    {
        short scan, what;
    } way[] = { { 0x48, 2 }, { 0x50, 3 }, { 0x49, 0 }, { 0x51, 1 } };
    int i, scan = f->keycode >> 8 & 255, shift = f->keycode & 255;
    (void)c;
    for (i = 0; i < 4; i++)
    {
        if (scan == way[i].scan)
        {
            engine_scroll(i < 2 && shift ? i : way[i].what);    /* with Shift a page */
            f->keycode = 0;
        }
    }
}

void m_quit(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    abort_run = quit_app = 1;
    app_quit();
}

/* ---- options ---- */

static void changed(const char *name, int value)
{
    set_setting_number(name, value);
    engine_info();
    tell();
}

static void how_long(int ticks)
{
    dur_ticks = ticks;
    changed("ticks", ticks);
}

static void next_font(void)
{
    if (nfonts > 1)
    {
        engine_font(gfont + 1);
        engine_info();
    }
}

static void switch_blitter(void)
{
    if (engine_can_switch() && !busy)
    {
        blitter_on = !blitter_on;
        blit_set(blitter_on);
        sysinfo_collect();
        if (frm_sysinfo.win)
        {
            fill_info();
        }
        engine_info();
        tell();
    }
}

DO(m_short, how_long(100))
DO(m_norm, how_long(200))
DO(m_long, how_long(600))
DO(m_ten, long_run = !long_run; changed("ten", long_run))
DO(m_mouse, mouse_vis = !mouse_vis; changed("mouse", mouse_vis))
DO(m_polite, polite = !polite; changed("polite", polite))
DO(m_font, next_font())
DO(m_blitter, switch_blitter())
DO(m_desc, ctl_set_text(&desc_name, machine_desc); form_show(&frm_desc))

void on_desc_ok(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    engine_describe(ctl_text(&desc_name));
    set_setting_text("machine", machine_desc);
    if (frm_sysinfo.win)
    {
        fill_info();
    }
    if (frm_main.win)
    {
        engine_window(frm_main.win);            /* its title has the description */
    }
}

/* the results take the left of the screen, the machine the right */
static void place_windows(void)
{
    GRECT d;
    int w;
    wind_rect(0, WF_WORKXYWH, &d);
    w = d.w > 78 * app_cw ? 78 * app_cw : d.w;
    form_place(&frm_main, d.x, d.y, w, d.h);
    w = d.w > 82 * app_cw ? 82 * app_cw : d.w - app_cw;
    form_place(&frm_sysinfo, d.x + d.w - w, d.y + d.h / 4, w, d.h * 3 / 4);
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
    place_windows();
    m_results(NULL, NULL);
    tell();
}
