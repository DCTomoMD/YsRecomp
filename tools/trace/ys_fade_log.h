/*
 * The game's fades in the trace tools (app/ys_fade.h). --fade-log checks, from the data flow of the run and not from the
 * address of the shown colors in the profile, where the game keeps its shown colors (Phase 3C-5):
 *   1. writes: the RAM addresses that the callers of the fade routine (found by g_ys_profile.fade->transform) really
 *      write, observed at their STA (zp),Y after the routine returns;
 *   2. uploads: when the color request ($221F, System Card work area) is cleared, the pointers at $2220/$2221 and
 *      $2223/$2224 and the blocks of 16 colors at $2222/$2225;
 *   3. VCE: right after each upload, whether the VCE colors equal the RAM words the pointers point to.
 * It also runs app/ys_fade.c (reading g_ys_profile.fade->colors) and gives the map fade's steps per frame, as --fades of
 * ys_trace_ext.c. Shared by ys_trace_ext.c (pce_trace, ys_trace) and ys_trace_jp.c. With g_ys_profile.fade NULL nothing
 * is recognized. Only observes: no console state changes.
 */
#ifndef YS_FADE_LOG_H
#define YS_FADE_LOG_H

#include "pce_trace.h"

/* Help text of the option, for TraceExt.help. */
#define YS_FADE_LOG_HELP \
    "  --fade-log             where the fade writes and what the BIOS copies to the VCE; the map fade's steps (app/ys_fade.h)\n"

/* Option argv[*i] (TraceExt.arg): 1 = it was the option above, 0 = not ours. */
int ys_fade_log_arg(int argc, char **argv, int *i);
/* TraceExt.setup, before ys_ram_watch_setup (which chains the observers set before it). */
int ys_fade_log_setup(TraceRun *r);
/* End of each frame (TraceExt.frame): the map fade's level and steps. */
void ys_fade_log_frame(TraceRun *r, long frame);
/* After the last frame (TraceExt.done): the summary. */
void ys_fade_log_done(void);

#endif
