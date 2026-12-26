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
int  engine_can_switch(void);                   /* the blitter off and on */

/* in MAIN.C, for the measuring */
void show_results(void);
void show_test(const char *what);
void show_progress(int percent, const char *what);      /* -1: starts, with a title; 101: done */
#endif
