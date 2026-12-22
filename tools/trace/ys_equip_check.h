/* --equip-check: the equip part of the profile and the frames generated from the disc, checked by the run (Phase 3C-14,
 * review_jp/06_phase3c_plan.md chapter 22). In each frame with the engine's list, with the player's readers
 * (app/equip.c): what is equipped (equip_read), the hero's sprite of the list and which of the 36 generated frames its
 * drawing in VRAM is (equip_frame_of). The game itself swaps his drawings with the equipment, so the set of the frame
 * must be the one the slots say. */
#ifndef YS_EQUIP_CHECK_H
#define YS_EQUIP_CHECK_H

#include "pce_trace.h"

#define YS_EQUIP_CHECK_HELP \
    "  --equip-check          the equip part of the profile against the run: the hero's drawing is one of the 36 frames\n" \
    "                         and of the set the equipment slots say (tools/trace/ys_equip_check.c; with --engine-check)\n" \
    "  --equip-check-slots HEX  the same, reading the slots at HEX instead of the profile's (a wrong one must fail)\n"

/* Option argv[*i] (TraceExt.arg): 1 = it was ours (it also turns --engine-check on, whose list it reads), 0 = not. */
int ys_equip_check_arg(int argc, char **argv, int *i);
/* Nonzero = error (no equip part, no generated frames). */
int ys_equip_check_setup(TraceRun *r);
/* End of a console frame, after ys_engine_check_frame. */
void ys_equip_check_frame(TraceRun *r, long frame);
void ys_equip_check_done(void);

#endif
