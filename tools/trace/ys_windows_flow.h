/*
 * The game's windows in the trace tools (app/ys_windows.h): --windows-flow checks, by the run's data flow, the RAM the
 * windows part names (Phase 3C-7):
 *   - its own YsWindows through ys_windows_hook and ys_windows_frame: each frame, the windows the hooks saw open
 *     against the game's counter (count) and the game's stack (stack_len, stack), which hold the rect bytes read at
 *     opening (the module's own check: frames and mismatches);
 *   - the background map cells (BAT, 64x32) the game writes to VRAM between "opening" and "frame ready" of each window,
 *     against the cell the module computes from the rect and the camera (camera_x, camera_y): the columns and lines
 *     written, relative to it;
 *   - the screen layout switch (one_scroll, split) hooks seen.
 * Shared by ys_trace_ext.c (pce_trace, ys_trace) and ys_trace_jp.c. Reads g_ys_profile.windows; with it NULL nothing is
 * recognized. Only observes: it reads code bytes, RAM and the words written to VRAM (Vdc.write_hook, chained), and
 * changes no console state.
 */
#ifndef YS_WINDOWS_FLOW_H
#define YS_WINDOWS_FLOW_H

#include "pce_trace.h"

/* Help text of the option, for TraceExt.help. */
#define YS_WINDOWS_FLOW_HELP \
    "  --windows-flow          the window hooks' RAM against the game's counter, stack and map writes (app/ys_windows.h)\n"

/* Option argv[*i] (TraceExt.arg): 1 = it was the option above, 0 = not ours. */
int ys_windows_flow_arg(int argc, char **argv, int *i);
/* TraceExt.setup, before ys_ram_watch_setup (which chains the observers set before it). */
int ys_windows_flow_setup(TraceRun *r);
/* End of each frame (TraceExt.frame). */
void ys_windows_flow_frame(TraceRun *r, long frame);
/* After the last frame (TraceExt.done): the counts. */
void ys_windows_flow_done(void);

#endif
