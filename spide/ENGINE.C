/* The FBench of the folder above without its menu and windows: main program, blitter, pens, the window that is drawn into, and the events while tests run.
 * Nothing calls the rest, so it is not linked. Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see ../LICENSE) */
#include <port.h>
#include <portform.h>
/* the results are drawn, scrolled and clicked as in the FBench above, but in a canvas of MAIN.FRM */
static void fb_rect(int win, int what, GRECT *r);
static void fb_text(int win, int what, const char *s);
#undef wind_get_grect
#define wind_get_grect(win, what, r) fb_rect(win, what, r)
#undef wind_set_str
#define wind_set_str(win, what, s) fb_text(win, what, s)
#undef menu_icheck
#define menu_icheck(tree, item, on) ((void)0)     /* MAIN.C looks after its menu */
#undef menu_ienable
#define menu_ienable(tree, item, on) ((void)0)
#define results_hide old_results_hide
#define results_show old_results_show
#define main old_main
#define results_changed old_results_changed
#define set_test_info old_set_test_info
#define prog_open old_prog_open
#define prog_set old_prog_set
#define prog_close old_prog_close
#define fb_run old_fb_run
#include "../fbench.c"
#undef results_changed
#undef set_test_info
#undef prog_open
#undef prog_set
#undef prog_close
#undef fb_run
#undef results_hide
#undef results_show

/* in MAIN.C. ENGINE.H is for files that know forms */
void show_results(void);
void show_test(const char *what);
void show_progress(int percent, const char *what);
extern int (*hook_message)(short *msg);
extern void (*hook_end)(void);
void *_app_menu_tree(void);
int app_poll(void);
void ui_results(int show);
void ui_view(GRECT *r);
void ui_line(const char *s);
void ui_title(const char *s);
extern int (*hook_first)(short *msg);

static int is_results(int win)
{
    return win > 0 && win == wins[WN_RESULTS].h;
}

static void fb_rect(int win, int what, GRECT *r)
{
    GRECT view;
    if (!is_results(win) || (what != WF_WORKXYWH && what != WF_FIRSTXYWH && what != WF_NEXTXYWH))
    {
        wind_rect(win, what, r);
        return;
    }
    ui_view(&view);
    if (what == WF_WORKXYWH)
    {
        *r = view;
        return;
    }
    do
    {
        wind_rect(win, what, r);
        what = WF_NEXTXYWH;
    }
    while (r->w > 0 && r->h > 0 && !rc_intersect(&view, r));
}

static void fb_text(int win, int what, const char *s)
{
    if (!is_results(win))
    {
        wind_str(win, what, s);
    }
    else if (what == WF_INFO)
    {
        ui_line(s);
    }
}

/* the window of the results is out of the way while tests run */
void results_hide(void)
{
    ui_results(0);
    drain_events();
}

void results_show(void)
{
    ui_results(1);
}

/* ---- what the measuring calls ---- */
void results_changed(void)
{
    old_results_changed();
    show_results();
}

void set_test_info(const char *s)               /* before each test: time for clicks in our own window, on Stop above all */
{
    old_set_test_info(s);
    show_test(s);
    if (!app_poll())
    {
        abort_run = quit_app = 1;
    }
}

void prog_open(const char *title)
{
    show_progress(-1, title);
}

void prog_set(short percent, const char *what)
{
    show_progress(percent > 100 ? 100 : percent, what);
}

void prog_close(void)
{
    show_progress(101, "");
}

void fb_run(short all)
{
    menu_tree = _app_menu_tree();               /* one test draws the menu bar */
    run_tests(all);
    show_test("");
    show_results();
}

/* ---- */
static int mine(short window)
{
    return win_find(window) != NULL && !is_results(window);
}

static int message(short *msg)
{
    if (msg[0] == FB_PING || mine(msg[3]))
    {
        handle_message(msg);
        return 1;
    }
    return 0;
}

static int (*first_before)(short *msg);

/* the scroll bar of the results */
static int first(short *msg)
{
    if (first_before && first_before(msg))
    {
        return 1;
    }
    if ((msg[0] == WM_ARROWED || msg[0] == WM_VSLID) && is_results(msg[3]))
    {
        handle_message(msg);
        return 1;
    }
    return 0;
}

/* the window of the results is open now, or closed: 0 */
void engine_window(int win)
{
    WIN *w = &wins[WN_RESULTS];
    w->h = win;
    if (win)
    {
        w->kind = VSLIDE;
        w->draw = results_draw;
        w->lh = char_h + 4;
        win_sliders(w);
        results_title();
        ui_title(res_title);
        update_res_info();
    }
}

void engine_sized(void)
{
    win_sliders(&wins[WN_RESULTS]);
}

void engine_draw(int x, int y, int wide, int high)
{
    WIN *w = &wins[WN_RESULTS];
    GRECT work, r;
    short p[4];
    r.x = x;
    r.y = y;
    r.w = wide;
    r.h = high;
    if (w->h <= 0)
    {
        return;
    }
    ui_view(&work);
    if (rc_intersect(&work, &r))
    {
        p[0] = r.x;
        p[1] = r.y;
        p[2] = r.x + r.w - 1;
        p[3] = r.y + r.h - 1;
        vs_clip(vdi_h, 1, p);
        w->draw(w, &work, &r);
        vs_clip(vdi_h, 0, p);
    }
}

void engine_click(int x, int y)
{
    handle_click(x, y);
}

/* the keys, as in a list */
void engine_scroll(int what)                    /* WA_... */
{
    short m[8];
    memset(m, 0, sizeof m);
    m[0] = WM_ARROWED;
    m[3] = wins[WN_RESULTS].h;
    m[4] = what;
    handle_message(m);
}

void engine_choose(int group)
{
    select_group(group);
}

void engine_info(void)                          /* the line at the top of the results */
{
    update_res_info();
}

int engine_start(void)
{
    static char nothing[2];
    short i;
    mtree[0].ob_spec.free_string = nothing;     /* the old menu bar is not there */
    app_id = aes_info(2);
    portform_own = mine;
    hook_message = message;
    first_before = hook_first;
    hook_first = first;
    magic_present = get_cookie(0x4D616758L, NULL);
    multitask = _AESnumapps != 1 || magic_present;
    mouse_vis = polite = multitask;
    phys_h = graf_handle(&char_w, &char_h, &box_w, &box_h);
    vdi_h = open_vwk(work_out);
    if (vdi_h <= 0)
    {
        return 0;
    }
    vq_extnd(vdi_h, 1, ext_out);
    scr_w = work_out[0] + 1;
    scr_h = work_out[1] + 1;
    ncolors = work_out[13];
    planes = ext_out[4];
    vst_alignment(vdi_h, 0, 5, &i, &i);
    vsf_perimeter(vdi_h, 0);
    wind_get_grect(0, WF_WORKXYWH, &desk);
    cpu_type = cpu_probe();
    blit_detect();
    pens_update();
    init_path();
    strcpy(home_dir, last_path);
    fonts_init();
    tests_init();
    baseline_builtin();
    sysinfo_collect();
    build_rows();
    fb_rexx_open();
    return 1;
}

void engine_end(void)
{
    if (vdi_h > 0)
    {
        testwin_close();
        if (blitter_present && !blitter_fixed)
        {
            blit_set(blitter_orig);
        }
        fonts_exit();
        v_clsvwk(vdi_h);
        vdi_h = 0;
    }
}

void engine_run(int all)
{
    fb_run(all);
}

void engine_font(int which)
{
    gfont = nfonts ? which % nfonts : 0;
}

const char *engine_font_name(void)
{
    return nfonts ? fonts[gfont].name : "system";
}

void engine_describe(const char *text)
{
    memset(machine_desc, 0, sizeof machine_desc);
    strncpy(machine_desc, text, sizeof machine_desc - 1);
    sysinfo_collect();
}

int engine_can_switch(void)
{
    return blitter_present && !blitter_fixed;
}

/* all profiles in a folder; said: 80 letters */
int engine_compare(const char *folder, char *said)
{
    char out[260];
    short n = 0, total = 0, ok;
    sprintf(out, "%sCOMPARE.PDF", folder);
    prog_open("Compare the profiles of a folder");
    ok = profiles_report(folder, out, &n, &total);
    prog_close();
    if (ok)
    {
        desk_refresh(out);
    }
    if (!n)
    {
        strcpy(said, "There are no profiles (*.FBP) in that folder.");
    }
    else if (!ok)
    {
        strcpy(said, "COMPARE.PDF could not be written there.");
    }
    else
    {
        sprintf(said, "%d of %d profiles are compared in COMPARE.PDF, in the same folder.", n, total);
    }
    return ok;
}

/* the chosen tests without and with the blitter. The results stay, against those without as a baseline */
int engine_blitter(const char *path, char *said)
{
    RESULT *off = malloc(sizeof(RESULT) * MAX_TESTS), *on = malloc(sizeof(RESULT) * MAX_TESTS);
    short before = blitter_on, ok, slot;
    strcpy(said, "There is not enough memory.");
    if (!off || !on)
    {
        free(off);
        free(on);
        return 0;
    }
    blit_set(0);
    menu_tree = _app_menu_tree();
    ok = run_tests(0) && !abort_run && !quit_app;
    memcpy(off, res, sizeof(RESULT) * MAX_TESTS);
    if (ok)
    {
        blit_set(1);
        ok = run_tests(0) && !abort_run && !quit_app;
        memcpy(on, res, sizeof(RESULT) * MAX_TESTS);
    }
    blit_set(before);
    show_test("");
    strcpy(said, "It was stopped.");
    if (ok)
    {
        prog_open("Blitter report");
        ok = blit_report(path, off, on);
        prog_close();
        strcpy(said, ok ? "" : "The report could not be written.");
        if (ok)
        {
            desk_refresh(path);
        }
        for (slot = 0; slot < MAX_BASE - 1 && base[slot].used; slot++)
        {
        }
        baseline_from_results(slot, "Blitter off (this run)", off);
        memcpy(res, on, sizeof(RESULT) * MAX_TESTS);
        active_base = slot;
    }
    free(off);
    free(on);
    show_results();
    return ok;
}
