/*
 * Instant dialog in the trace tools (app/ys_dialog.h): --instant-dialog turns it on from reset; the session turns it
 * on and off ("# dialog"); --dialog-log lists the text stretches the game writes slowly (speed other than 0) and, at
 * the end, a summary (read by tools/trace/run_dialog_test.py). Shared by ys_trace_ext.c (pce_trace, ys_trace) and
 * ys_trace_jp.c (Phase 3C-3). Reads g_ys_profile.dialog; with it NULL nothing is recognized (no stretches, no waits).
 */
#ifndef YS_DIALOG_LOG_H
#define YS_DIALOG_LOG_H

#include "pce_trace.h"

/* Help text of the options, for TraceExt.help. */
#define YS_DIALOG_LOG_HELP \
    "  --instant-dialog       instant dialog from reset (app/ys_dialog.h; a session turns it on with \"# dialog\")\n" \
    "  --dialog-log           the text stretches the game writes slowly\n"

/* Option argv[*i] (TraceExt.arg): 1 = it was one of the options above, 0 = not ours. */
int ys_dialog_log_arg(int argc, char **argv, int *i);
/* Session events (TraceExt.input): "# dialog" and the option, each frame. */
void ys_dialog_log_input(TraceRun *r, long frame);
/* The console now holds a save state (TraceExt.state): the option as the session had it after <frame> frames. */
void ys_dialog_log_state(TraceRun *r, long frame);
/* After the last frame (TraceExt.done): with --dialog-log, the last stretch and the summary. */
void ys_dialog_log_done(void);

#endif
