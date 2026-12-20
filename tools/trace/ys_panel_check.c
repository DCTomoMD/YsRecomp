/* --panel-check: see ys_panel_check.h (Phase 3C-8c) */
#include "ys_panel_check.h"

#include <stdio.h>
#include <string.h>

#include "app/crop.h"
#include "app/ys_panel.h"
#include "profile/ys_profile.h"

static int g_on;
static long g_whole, g_hud, g_items[CROP_HUD_ITEMS + 1], g_zeros;
static long g_next_ok, g_next_bad, g_next_first = -1, g_next_none;
static long g_bar, g_bar_ok, g_bar_first = -1, g_two_bars;

int ys_panel_check_arg(int argc, char **argv, int *i)
{
    (void)argc;
    if (strcmp(argv[*i], "--panel-check") != 0)
        return 0;
    g_on = 1;
    return 1;
}

int ys_panel_check_setup(TraceRun *r)
{
    (void)r;
    if (!g_on)
        return 0;
    if (!g_ys_profile.panel || !g_ys_profile.common) {
        printf("--panel-check: the profile has no panel or common part\n");
        return 1;
    }
    return 0;
}

static uint32_t ram24(const uint8_t *ram, uint16_t a)
{
    return ram[a - 0x2000] | (uint32_t)ram[a + 1 - 0x2000] << 8 | (uint32_t)ram[a + 2 - 0x2000] << 16;
}

void ys_panel_check_frame(TraceRun *r, long frame)
{
    if (!g_on)
        return;
    static YsPanel p;
    ys_panel_read(r->pce, &p);
    if (!p.valid)
        return;
    g_whole++;
    int digits = 0, nonzero = 0;
    for (int c = 0; c < YS_PANEL_COLS; c++) {
        int t = YS_TILE(p.cell[0][c]);
        if (t >= YS_TILE_DIGIT_FIRST && t < YS_TILE_DIGIT_FIRST + 10) {
            digits++;
            nonzero |= t != YS_TILE_DIGIT_FIRST;
        }
    }
    if (digits && !nonzero) {
        g_zeros++;
        return;
    }
    CropHudLayout h;
    crop_hud_layout(&p, &h);
    if (!h.n)
        return;
    g_hud++;
    g_items[h.n <= CROP_HUD_ITEMS ? h.n : CROP_HUD_ITEMS]++;
    g_two_bars += h.bars == 2;
    const uint8_t *ram = r->pce->ram;
    /* the number right of the "/" after the EXP label, as the game wrote it */
    int shown = -1;
    for (int c = 0; c < YS_PANEL_COLS && shown < 0; c++)
        if (YS_TILE(p.cell[0][c]) == YS_TILE_E) {
            int k = c, v = 0, any = 0;
            while (k < YS_PANEL_COLS && YS_TILE(p.cell[0][k]) != YS_TILE_SLASH)
                k++;
            for (k++; k < YS_PANEL_COLS; k++) {
                int t = YS_TILE(p.cell[0][k]);
                if (t < YS_TILE_DIGIT_FIRST || t >= YS_TILE_DIGIT_FIRST + 10)
                    break;
                v = v * 10 + t - YS_TILE_DIGIT_FIRST;
                any = 1;
            }
            shown = any ? v : -2;
        }
    uint32_t exp = ram24(ram, g_ys_profile.common->exp);
    int want = (int)p.next_level > (int)exp ? (int)p.next_level - (int)exp : 0;
    if (shown < 0)
        g_next_none++; /* no EXP label or no number right of its "/" (another screen) */
    else if ((uint32_t)shown == p.next_level && crop_next_exp(&p) == want)
        g_next_ok++;
    else if (g_next_bad++ == 0)
        g_next_first = frame;
    if (h.bars >= 1) {
        g_bar++;
        if (h.bar_len[0] == ram[g_ys_profile.panel->hp_max - 0x2000])
            g_bar_ok++;
        else if (g_bar_first < 0)
            g_bar_first = frame;
    }
}

void ys_panel_check_done(void)
{
    if (!g_on)
        return;
    printf("panel check: %ld frames on whole cells, %ld with the template's zeros, %ld with the HUD (labels:", g_whole,
           g_zeros, g_hud);
    for (int k = 1; k <= CROP_HUD_ITEMS; k++)
        if (g_items[k])
            printf(" %d in %ld", k, g_items[k]);
    printf("; 2 bars in %ld)\n", g_two_bars);
    printf("panel check: next level as shown %ld of %ld (1st other: %ld; not shown %ld); player bar as long as the max "
           "H.P %ld of %ld (1st other: %ld)\n", g_next_ok, g_next_ok + g_next_bad, g_next_first, g_next_none, g_bar_ok,
           g_bar, g_bar_first);
}
