/*
 * Sessions recorded from a save state on ("# state:" in the header, runtime/app/session_state.h; Phase 3E-4), for the
 * trace tools with the Ys extension: the console (and the lockstep reference) starts from that state, with the game's
 * save it holds, and the session's frame 0 is that point. Without the file the program refuses the session: from the
 * power-on its buttons would mean nothing. As with --state-load, the Ys logs do not know what happened before.
 */
#ifndef YS_SESSION_STATE_H
#define YS_SESSION_STATE_H

#include "pce_trace.h"

/* Before pce_trace_main: looks for the state of the --input session. 0 = go on, otherwise the program's exit code (the
 * message was already shown). */
int ys_session_state_open(int argc, char **argv);
/* TraceExt.input, before anything else in it: on frame 0, puts the state in. Returns 1 when the session has one (its
 * events may be on frame 0 too). */
int ys_session_state_input(TraceRun *r, long frame);

#endif
