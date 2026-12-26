/* The FBench of the folder above without its menu and windows: main program, blitter, pens, the window that is drawn into, and the events while tests run.
 * Nothing calls the rest, so it is not linked. Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see ../LICENSE) */
#include <port.h>
#include <portform.h>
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

/* in MAIN.C. ENGINE.H is for files that know forms */
void show_results(void);
void show_test(const char *what);
void show_progress(int percent, const char *what);
extern int (*hook_message)(short *msg);
extern void (*hook_end)(void);
void *_app_menu_tree(void);
int app_poll(void);

/* ---- what the measuring calls ---- */
void results_changed(void)
{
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
    return win_find(window) != NULL;
}

static int message(short *msg)
{
    if (msg[0] == FB_PING || win_find(msg[3]))
    {
        handle_message(msg);
        return 1;
    }
    return 0;
}

int engine_start(void)
{
    short i;
    app_id = aes_info(2);
    portform_own = mine;
    hook_message = message;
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
