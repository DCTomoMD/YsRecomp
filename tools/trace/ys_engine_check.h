/*
 * --engine-check: the engine part of the profile checked against the run (Phase 3C-8b, review_jp/06_phase3c_plan.md
 * chapter 15). Reads g_ys_profile.engine and .common through app/ys_engine.c, the reader the player uses.
 *
 * Per console frame, with the list the VDC showed (ys_frame_shown_list):
 *   - sprites: the list's table (VRAM at the end of the build, R13) equals the VDC's sprite table of the frame;
 *   - steps: for each walker of two lists in a row (the same character, in the middle of a step, moved by the game in
 *     that frame), the pixels moved and the accumulator are what accumulator + speed gives with the unit
 *     (docs/ys_notes.md, "Walkers"); a walker whose accumulator and pixels left did not change is counted as held still;
 *   - HP: a walker with a max HP has HP <= max;
 *   - hero: the character the hero routine created.
 * Not checked here: the masks (the current mask is only meaningful for the walkers the game hides, app/ys_masks.c
 * is_mask); their address is checked by the data flow (--data-flow, tools/trace/engine_flow.py).
 * The USA trace (ys_trace) gives it the list of its own engine hooks; the others install the engine hook here.
 */
#ifndef YS_ENGINE_CHECK_H
#define YS_ENGINE_CHECK_H

#include "app/ys_engine.h"
#include "pce_trace.h"

#define YS_ENGINE_CHECK_HELP \
    "  --engine-check         the engine part of the profile against the run: sprite list = VDC table, walker\n" \
    "                         steps, HP <= max (tools/trace/ys_engine_check.c)\n" \
    "  --engine-dump FROM TO  with the checks: per frame FROM..TO-1 the list, the camera and the hero's walker\n"

/* Option argv[*i] (TraceExt.arg): 1 = it was --engine-check or --engine-dump, 0 = not ours. */
int ys_engine_check_arg(int argc, char **argv, int *i);
/* As if --engine-check was given (--equip-check reads its list). */
void ys_engine_check_enable(void);
/* The list the last frame showed (own = 1), NULL = none. */
const YsList *ys_engine_check_list(void);
/* 1 = the option was given. */
int ys_engine_check_on(void);
/* own = 1: installs app/ys_engine.c's hook itself (chains pce->on_instruction). Nonzero = error (no engine part). */
int ys_engine_check_setup(TraceRun *r, int own);
/* End of a console frame. fl = the frame's list when the caller runs the engine (own = 0), NULL otherwise. */
void ys_engine_check_frame(TraceRun *r, long frame, const YsFrameList *fl);
void ys_engine_check_done(void);

#endif
