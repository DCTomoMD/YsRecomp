/* The game's windows in the trace tools: see ys_windows_flow.h (Phase 3C-7) */
#include "ys_windows_flow.h"

#include <stdio.h>
#include <string.h>

#include "app/ys_windows.h"
#include "profile/ys_profile.h"

#define BAT_W 64 /* the map cells the module assumes (app/ys_windows.c, set_bat) */
#define BAT_H 32
#define SHOW_MAX 64

static int g_on;
static Pce *g_main;                          /* the run's console (not the lockstep reference) */
static void (*g_prev)(Pce *pce, int after); /* the hook installed before this one */
static void (*g_prev_write)(void *ctx, uint16_t addr, uint16_t value, int dma);
static void *g_prev_write_ctx;
static YsWindows g_w;
static long g_frame = 1;

/* map writes of the window being drawn (opening, frame not ready) */
static int g_drawing;      /* index + 1 of the window in g_w.win */
static YsWindow g_draw;    /* it, as at opening */
static long g_draw_frame;
static long g_writes, g_dma;
static int g_dx0, g_dx1, g_dy0, g_dy1;
static long g_drawn, g_inside; /* windows drawn; of them, with every write inside col..col+w-1, row..row+h-1 */
static long g_moved_x, g_moved_y; /* of those inside, with the camera's cell not 0 in X, in Y (the camera counted) */
static long g_shown;

/* screen layout switch */
static long g_one_scroll[2], g_split[2];

static uint8_t read_logical(Pce *pce, uint16_t addr)
{
    return pce_bus_read(pce, (uint32_t)pce->cpu.mpr[addr >> 13] * 0x2000 + (addr & 0x1FFF));
}

static int code_is(Pce *pce, const uint8_t *sig, int n)
{
    for (int k = 0; k < n; k++)
        if (read_logical(pce, (uint16_t)(pce->cpu.pc + k)) != sig[k])
            return 0;
    return 1;
}

static void layout_hooks(Pce *pce)
{
    const YsWindowsProfile *p = g_ys_profile.windows;
    if (pce->cpu.mpr[3] != p->layout_bank)
        return;
    for (int k = 0; k < 2; k++) {
        if (pce->cpu.pc == p->one_scroll_pc[k] && code_is(pce, p->one_scroll_sig, (int)sizeof(p->one_scroll_sig)))
            g_one_scroll[k]++;
        if (pce->cpu.pc == p->split_pc[k] && code_is(pce, p->split_sig, (int)sizeof(p->split_sig)))
            g_split[k]++;
    }
}

static void end_drawing(void)
{
    g_drawn++;
    int inside = g_writes > 0 && g_dx0 >= 0 && g_dy0 >= 0 && g_dx1 < g_draw.w && g_dy1 < g_draw.h;
    g_inside += inside;
    g_moved_x += inside && g_draw.bat_x != g_draw.col;
    g_moved_y += inside && g_draw.bat_y != g_draw.row;
    if (g_shown++ < SHOW_MAX)
        printf("windows-flow: frame %ld: window col %d row %d w %d h %d page %d, cell %d,%d: %ld map writes (%ld by "
               "DMA), columns %d..%d lines %d..%d from the cell%s\n",
               g_draw_frame, g_draw.col, g_draw.row, g_draw.w, g_draw.h, g_draw.page, g_draw.bat_x, g_draw.bat_y,
               g_writes, g_dma, g_dx0, g_dx1, g_dy0, g_dy1, inside ? "" : " (outside the window)");
    g_drawing = 0;
}

static void on_write(void *ctx, uint16_t addr, uint16_t value, int dma)
{
    (void)ctx;
    if (g_prev_write)
        g_prev_write(g_prev_write_ctx, addr, value, dma);
    if (!g_drawing || addr >= BAT_W * BAT_H)
        return;
    /* relative to the window's cell, with the map's wrap (a little room to the left and above) */
    int dx = ((addr % BAT_W) - g_draw.bat_x + BAT_W + 8) % BAT_W - 8;
    int dy = ((addr / BAT_W) - g_draw.bat_y + BAT_H + 4) % BAT_H - 4;
    if (!g_writes++) {
        g_dx0 = g_dx1 = dx;
        g_dy0 = g_dy1 = dy;
    }
    g_dx0 = dx < g_dx0 ? dx : g_dx0;
    g_dx1 = dx > g_dx1 ? dx : g_dx1;
    g_dy0 = dy < g_dy0 ? dy : g_dy0;
    g_dy1 = dy > g_dy1 ? dy : g_dy1;
    g_dma += dma != 0;
}

static void on_instruction(Pce *pce, int after)
{
    if (g_prev)
        g_prev(pce, after);
    if (after || pce != g_main)
        return;
    layout_hooks(pce);
    int before = g_w.count;
    ys_windows_hook(&g_w, pce);
    if (g_drawing) {
        const YsWindow *t = g_drawing <= g_w.count ? &g_w.win[g_drawing - 1] : NULL;
        if (!t || t->done || t->state != YS_WIN_OPENING)
            end_drawing();
    }
    if (g_w.count == before + 1 && g_w.win[g_w.count - 1].state == YS_WIN_OPENING) {
        if (g_drawing)
            end_drawing();
        g_drawing = g_w.count;
        g_draw = g_w.win[g_w.count - 1];
        g_draw_frame = g_frame;
        g_writes = g_dma = 0;
    }
}

int ys_windows_flow_arg(int argc, char **argv, int *i)
{
    (void)argc;
    if (strcmp(argv[*i], "--windows-flow") != 0)
        return 0;
    g_on = 1;
    return 1;
}

int ys_windows_flow_setup(TraceRun *r)
{
    if (!g_on)
        return 0;
    if (r->lockstep) {
        printf("--windows-flow does not work together with --lockstep\n");
        return 1;
    }
    if (!g_ys_profile.windows) {
        printf("windows-flow: the profile has no windows part\n");
        g_on = 0;
        return 0;
    }
    ys_windows_init(&g_w);
    g_main = r->pce;
    g_prev = r->pce->on_instruction;
    r->pce->on_instruction = on_instruction;
    g_prev_write = r->pce->vdc.write_hook;
    g_prev_write_ctx = r->pce->vdc.write_hook_ctx;
    r->pce->vdc.write_hook = on_write;
    r->pce->vdc.write_hook_ctx = NULL;
    return 0;
}

void ys_windows_flow_frame(TraceRun *r, long frame)
{
    if (!g_on)
        return;
    ys_windows_frame(&g_w, r->pce, frame);
    g_frame = frame + 1;
}

void ys_windows_flow_done(void)
{
    if (!g_on)
        return;
    if (g_drawing)
        end_drawing();
    printf("windows-flow: %ld opened, %ld closed; %ld frames checked against the counter and the stack, %ld not matching",
           g_w.opens, g_w.closes, g_w.frames, g_w.mismatch);
    if (g_w.mismatch)
        printf(" (1st: frame %ld)", g_w.first_mismatch);
    printf("\n");
    printf("windows-flow: %ld windows drawn, %ld with every map write inside the window from its cell (of them, the "
           "camera's cell not 0: %ld in X, %ld in Y)\n", g_drawn, g_inside, g_moved_x, g_moved_y);
    printf("windows-flow: layout switch: single scroll Ys I %ld, Ys II %ld; back to the split Ys I %ld, Ys II %ld\n",
           g_one_scroll[0], g_one_scroll[1], g_split[0], g_split[1]);
}
