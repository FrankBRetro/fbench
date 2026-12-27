/* What the window and the measuring of FBench share. The measuring is that of the FBench in the folder above. Copyright (c) 2026 Francis C Bullen.
 * SPDX-License-Identifier: MIT (see ../LICENSE) */
#ifndef ENGINE_H
#define ENGINE_H
#include <form.h>
#include "../fbench.h"

int  engine_start(void);                        /* 0: no workstation */
void engine_end(void);
void engine_run(int all);
void engine_font(int which);
const char *engine_font_name(void);
void engine_describe(const char *text);         /* this machine, for reports */
int  engine_compare(const char *folder, char *said);
int  engine_blitter(const char *path, char *said);
void engine_window(int win);                    /* the results have a window now, or 0 */
void engine_sized(void);
void engine_draw(int x, int y, int w, int h);   /* a part of the results, on the screen */
void engine_click(int x, int y);
void engine_scroll(int what);
void engine_choose(int group);                  /* -1: all tests, -2: none */
void engine_info(void);
int  engine_can_switch(void);                   /* the blitter off and on */

/* in MAIN.C, for the measuring */
void ui_results(int show);
void ui_view(GRECT *r);
void ui_line(const char *s);
void ui_title(const char *s);
void show_results(void);
void show_test(const char *what);
void show_progress(int percent, const char *what);      /* -1: starts, with a title; 101: done */
#endif
