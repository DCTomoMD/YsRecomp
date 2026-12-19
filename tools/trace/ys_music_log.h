/*
 * The CD track switch fix in the trace tools (app/ys_music.h): --music-log runs the hook on the game's song routine
 * and, at the end, says how many times the routine played a song, how many of those with a CD fade on and a track
 * playing, and the frames where the old track was muted (CdAudio.pc_mutes). Shared by ys_trace_ext.c (pce_trace,
 * ys_trace) and ys_trace_jp.c (Phase 3C-4). Reads g_ys_profile.music; with it NULL nothing is recognized.
 * Only observes: the mute flag changes no console state (the trace's mix does not hide it, see mix.h hide_cd_pop).
 */
#ifndef YS_MUSIC_LOG_H
#define YS_MUSIC_LOG_H

#include "pce_trace.h"

/* Help text of the option, for TraceExt.help. */
#define YS_MUSIC_LOG_HELP \
    "  --music-log            the game's song plays and the old CD track muted (app/ys_music.h)\n"

/* Option argv[*i] (TraceExt.arg): 1 = it was the option above, 0 = not ours. */
int ys_music_log_arg(int argc, char **argv, int *i);
/* TraceExt.setup, before ys_ram_watch_setup (which chains the observers set before it). hook_set = the instruction
 * hook already installed calls ys_music_hook (ys_trace_ext.c's engine_hooks); 0 = this file calls it. */
int ys_music_log_setup(TraceRun *r, int hook_set);
/* End of each frame (TraceExt.frame): the frames where the old track was muted. */
void ys_music_log_frame(TraceRun *r, long frame);
/* After the last frame (TraceExt.done): the summary. */
void ys_music_log_done(void);

#endif
