/*
 * --panel-check: the panel part of the profile checked against the run (Phase 3C-8c, review_jp/06_phase3c_plan.md
 * chapter 16). Reads g_ys_profile.panel and .common through app/ys_panel.c and app/crop.c, the readers the player uses.
 *
 * Per console frame with the panel on whole map cells (ys_panel_read):
 *   - HUD: the labels and numbers crop_hud_layout finds, and its bars;
 *   - next level: the one read from RAM (YsPanel.next_level) is the number the game wrote right of the "/" after the
 *     EXP label, and the EXP left that the HUD shows (crop_next_exp: next level - the EXP written on the panel) equals
 *     next level - EXP from RAM (frames without that number, other screens, counted apart);
 *   - bar: the player's bar (the 1st) lit as long as the max H.P in RAM (1 pixel per point).
 * Frames whose numbers are the template's zeros (the panel being drawn, tools/trace/panel_flow.py) are counted apart.
 */
#ifndef YS_PANEL_CHECK_H
#define YS_PANEL_CHECK_H

#include "pce_trace.h"

#define YS_PANEL_CHECK_HELP \
    "  --panel-check          the panel part of the profile against the run: the next level and the player's bar\n" \
    "                         read with the profile against what the game shows (tools/trace/ys_panel_check.c)\n"

int ys_panel_check_arg(int argc, char **argv, int *i); /* 1 = taken, 0 = not this option */
int ys_panel_check_setup(TraceRun *r);                  /* nonzero = error (no panel or common part) */
void ys_panel_check_frame(TraceRun *r, long frame);
void ys_panel_check_done(void);

#endif
