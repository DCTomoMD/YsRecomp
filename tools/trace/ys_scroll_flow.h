/*
 * The game's mid-image scroll changes in the trace tools (app/ys_scroll.h): --scroll-flow checks, by the run's data flow,
 * the RAM the scroll part names (Phase 3C-7). At each hook of the part (the JSR of the change) it reads the RAM the
 * hook reads, and when the JSR returns it compares the VDC's registers with what that RAM predicts:
 *   map:  BXR = map_x (2 bytes), BYR = map_line - 1 (map_line 0: $1FF);
 *   wrap: BXR = 0 with the wrap_x_zero bit of wrap_flags, else map_x; BYR = $1FF;
 * and at every change of the VDC's CR, its low byte against the cr byte of RAM. Shared by ys_trace_ext.c (pce_trace,
 * ys_trace) and ys_trace_jp.c. Reads g_ys_profile.scroll; with it NULL nothing is recognized. Only observes: it reads
 * the code bytes, RAM and the VDC registers, and changes no console state.
 */
#ifndef YS_SCROLL_FLOW_H
#define YS_SCROLL_FLOW_H

#include "pce_trace.h"

/* Help text of the option, for TraceExt.help. */
#define YS_SCROLL_FLOW_HELP \
    "  --scroll-flow           the scroll hooks' RAM against the VDC registers the game sets (app/ys_scroll.h)\n"

/* Option argv[*i] (TraceExt.arg): 1 = it was the option above, 0 = not ours. */
int ys_scroll_flow_arg(int argc, char **argv, int *i);
/* TraceExt.setup, before ys_ram_watch_setup (which chains the observers set before it). */
int ys_scroll_flow_setup(TraceRun *r);
/* End of each frame (TraceExt.frame). */
void ys_scroll_flow_frame(TraceRun *r, long frame);
/* After the last frame (TraceExt.done): the counts. */
void ys_scroll_flow_done(void);

#endif
