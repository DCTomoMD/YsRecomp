/*
 * The disc program running in the trace tools (app/ys_screen.h): --screen-log runs the screen hook on its own YsScreen
 * and prints each program the game starts (the frame, the number the loader got in A, the screen layout the profile
 * gives it), then the sequence at the end. Shared by ys_trace_ext.c (pce_trace, ys_trace) and ys_trace_jp.c
 * (Phase 3C-6). Reads g_ys_profile.screen; with it NULL nothing is recognized. Only observes: the hook reads the code
 * bytes and the CPU registers, and changes no console state.
 */
#ifndef YS_SCREEN_LOG_H
#define YS_SCREEN_LOG_H

#include "pce_trace.h"

/* Help text of the option, for TraceExt.help. */
#define YS_SCREEN_LOG_HELP \
    "  --screen-log           the game programs started by the loader and their screen layout (app/ys_screen.h)\n"

/* Option argv[*i] (TraceExt.arg): 1 = it was the option above, 0 = not ours. */
int ys_screen_log_arg(int argc, char **argv, int *i);
/* TraceExt.setup, before ys_ram_watch_setup (which chains the observers set before it). */
int ys_screen_log_setup(TraceRun *r);
/* End of each frame (TraceExt.frame): the frame number the next program starts in. */
void ys_screen_log_frame(TraceRun *r, long frame);
/* After the last frame (TraceExt.done): the sequence. */
void ys_screen_log_done(void);

#endif
