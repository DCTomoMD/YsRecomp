/*
 * --intro-log: the intro read from the run (Phase 3C-11, review_jp/06_phase3c_plan.md chapter 19).
 *
 * Runs app/ys_screen.c and app/ys_intro.c (reading g_ys_profile.screen and g_ys_profile.intro) on the run's console and
 * writes, per frame, what the player version would see:
 *   - the script's screen fades: every time the script loop (intro.script_pc, bank intro.bank, intro program) is about
 *     to run an operation with the bytes of a screen fade (18 06 00 00 05 00 00 xx 00, docs/ys_notes.md "Intro"),
 *     its address, xx and the 1st frame; whether or not the profile lists it, so that a disc's own screens show up;
 *   - the screen app/ys_intro.c reports (it only moves forward), when it changes;
 *   - the button mask (intro.mask), when it changes, and whether the game would take RUN now
 *     (ys_intro_run_accepted), when it changes;
 *   - the 1st frame of the disc's first program (YsScreen.program leaves -1): before it, the BIOS.
 * At the end a summary line "intro-log: ..." with those frames. With g_ys_profile.intro or .screen NULL nothing is
 * recognized. Only observes: no console state changes. Shared by ys_trace_ext.c (pce_trace, ys_trace) and ys_trace_jp.c.
 */
#ifndef YS_INTRO_LOG_H
#define YS_INTRO_LOG_H

#include "pce_trace.h"

/* Help text of the option, for TraceExt.help. */
#define YS_INTRO_LOG_HELP \
    "  --intro-log            the intro per frame: script screen fades, screen, button mask, RUN accepted (app/ys_intro.h)\n"

/* Option argv[*i] (TraceExt.arg): 1 = it was the option above, 0 = not ours. */
int ys_intro_log_arg(int argc, char **argv, int *i);
/* TraceExt.setup, before ys_ram_watch_setup (which chains the observers set before it). Nonzero = error. */
int ys_intro_log_setup(TraceRun *r);
/* End of each frame (TraceExt.frame). */
void ys_intro_log_frame(TraceRun *r, long frame);
/* After the last frame (TraceExt.done): the summary. */
void ys_intro_log_done(void);

#endif
