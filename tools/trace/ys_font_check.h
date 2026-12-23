/*
 * --font-check: the menu_font part of the profile checked against the run (3D, review_jp/06_phase3c_plan.md chapter
 * 23). Reads g_ys_profile.menu_font; the tiles go through app/menu_font.c (menu_font_capture), the reader the player
 * uses. Only reads the console.
 *
 * Per frame, at its end:
 *   - whether the player would copy the font (the CRC32 of the profile's tiles in VRAM): the 1st frame, how many, and
 *     how many without it after the 1st;
 *   - while it is there, the words (4 or more letters) and the N/N numbers that the game wrote in the background map
 *     with the profile's tiles, read with the order of the font (0-9 : / A-C solid D-Z), and whether the profile's
 *     arrow is in the cell to the left. One line per different word; the game's own words say what each tile is.
 * --font-check-shift N reads the tiles N further instead (the test shows a wrong tile number fails).
 */
#ifndef YS_FONT_CHECK_H
#define YS_FONT_CHECK_H

#include "pce_trace.h"

#define YS_FONT_CHECK_HELP \
    "  --font-check           the menu_font part of the profile against the run: the frames with the game's font in\n" \
    "                         VRAM and the words the game writes with its tiles (tools/trace/ys_font_check.c)\n" \
    "  --font-check-shift N   the same, reading the tiles N further than the profile's (a wrong one must fail)\n"

int ys_font_check_arg(int argc, char **argv, int *i); /* 1 = taken, 0 = not this option */
int ys_font_check_setup(TraceRun *r);                  /* nonzero = error (no menu_font part) */
void ys_font_check_frame(TraceRun *r, long frame);
void ys_font_check_done(void);

#endif
