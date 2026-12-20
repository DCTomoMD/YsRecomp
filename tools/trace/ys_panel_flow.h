/*
 * --panel-flow FILE (Phase 3C-8c): what the game writes on the HUD panel and with what is in RAM, reading no profile.
 * The panel is the 6 x 40 map cells shown from image line YS_IMG_PANEL_Y (profile/ys_profile.h, both editions [C] in
 * 3C-8a), found as app/ys_panel.c finds them (System Card $220E/$2212 and the VDC MWR). Read by tools/trace/panel_flow.py.
 */
#ifndef YS_PANEL_FLOW_H
#define YS_PANEL_FLOW_H

#include "pce_trace.h"

#define YS_PANEL_FLOW_HELP \
    "  --panel-flow FILE      the panel cells the game writes (who writes each one, from which store of the low\n" \
    "                         byte) and, when they change, the cells with the RAM of --panel-flow-ram; reads no\n" \
    "                         profile (tools/trace/ys_panel_flow.c; read by tools/trace/panel_flow.py)\n" \
    "  --panel-flow-ram A-B[,A-B...]  with --panel-flow: RAM ranges (hex, $2000-$3FFF) written with the cells\n"

int ys_panel_flow_arg(int argc, char **argv, int *i); /* 1 = taken, -1 = error, 0 = not this option */
int ys_panel_flow_setup(TraceRun *r);
void ys_panel_flow_frame(TraceRun *r, long frame);
int ys_panel_flow_done(void);

#endif
