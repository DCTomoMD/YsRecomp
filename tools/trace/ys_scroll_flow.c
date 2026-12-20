/* The game's mid-image scroll changes in the trace tools: see ys_scroll_flow.h (Phase 3C-7) */
#include "ys_scroll_flow.h"

#include <stdio.h>
#include <string.h>

#include "app/ys_scroll.h"
#include "pce/vce.h"
#include "profile/ys_profile.h"

/* VDC register numbers (PCERecomp/runtime/pce/vdc.c; docs/hardware) */
#define VDC_CR 0x05
#define VDC_BXR 0x07
#define VDC_BYR 0x08

static int g_on;
static Pce *g_main;                          /* the run's console (not the lockstep reference) */
static void (*g_prev)(Pce *pce, int after); /* the hook installed before this one */
static long g_frame = 1;

typedef struct Check {
    long n, bxr_ok, byr_ok;
    long first_bad;      /* frame of the 1st mismatch (0 = none) */
    uint16_t bad_bxr, bad_byr, want_bxr, want_byr;
} Check;

static Check g_map, g_wrap;
static long g_low, g_line_high, g_wrap_x_zero;
static long g_map_late, g_wrap_late, g_low_late;
static int g_map_line = -1; /* map_line at the last map hook */
static long g_late_first; /* frame of the 1st late hook */ /* hooks reached after the line before the map's start / the lower frame's */
static int g_pending = -1; /* hook whose JSR has not returned */
static uint16_t g_ret, g_want_bxr, g_want_byr;
static uint16_t g_cr_prev;
static int g_cr_seen;
static long g_cr_changes, g_cr_equal, g_cr_first_bad;
static uint8_t g_cr_bad, g_cr_want;

static uint8_t read_logical(Pce *pce, uint16_t addr)
{
    return pce_bus_read(pce, (uint32_t)pce->cpu.mpr[addr >> 13] * 0x2000 + (addr & 0x1FFF));
}

static uint8_t ram(const Pce *pce, uint16_t addr) /* logical address $2000-$3FFF */
{
    return pce->ram[addr & 0x1FFF];
}

static int which_hook(Pce *pce)
{
    const YsScrollProfile *p = g_ys_profile.scroll;
    if (pce->cpu.mpr[2] != p->bank)
        return -1;
    for (int h = 0; h < YS_SCROLL_HOOKS; h++) {
        if (p->hooks[h].pc != pce->cpu.pc)
            continue;
        for (int k = 0; k < (int)sizeof(p->hooks[h].sig); k++)
            if (read_logical(pce, (uint16_t)(pce->cpu.pc + k)) != p->hooks[h].sig[k])
                return -1;
        return h;
    }
    return -1;
}

static void returned(Pce *pce)
{
    Check *c = g_pending == YS_SCROLL_HOOK_MAP ? &g_map : &g_wrap;
    uint16_t bxr = (uint16_t)(pce->vdc.reg[VDC_BXR] & 0x3FF), byr = (uint16_t)(pce->vdc.reg[VDC_BYR] & 0x1FF);
    c->n++;
    c->bxr_ok += bxr == g_want_bxr;
    c->byr_ok += byr == g_want_byr;
    if ((bxr != g_want_bxr || byr != g_want_byr) && !c->first_bad) {
        c->first_bad = g_frame;
        c->bad_bxr = bxr;
        c->bad_byr = byr;
        c->want_bxr = g_want_bxr;
        c->want_byr = g_want_byr;
    }
    g_pending = -1;
}

static void on_instruction(Pce *pce, int after)
{
    if (g_prev)
        g_prev(pce, after);
    if (after || pce != g_main)
        return;
    const YsScrollProfile *p = g_ys_profile.scroll;
    uint16_t cr = pce->vdc.reg[VDC_CR];
    if (g_cr_seen && cr != g_cr_prev) {
        uint8_t want = ram(pce, p->cr);
        g_cr_changes++;
        if ((cr & 0xFF) == want)
            g_cr_equal++;
        else if (!g_cr_first_bad) {
            g_cr_first_bad = g_frame;
            g_cr_bad = (uint8_t)cr;
            g_cr_want = want;
        }
    }
    g_cr_prev = cr;
    g_cr_seen = 1;
    if (g_pending >= 0 && pce->cpu.pc == g_ret && pce->cpu.mpr[2] == p->bank) {
        returned(pce);
        return;
    }
    int h = which_hook(pce);
    if (h < 0)
        return;
    uint16_t map_x = (uint16_t)((ram(pce, p->map_x) | ram(pce, (uint16_t)(p->map_x + 1)) << 8) & 0x3FF);
    uint8_t line = ram(pce, p->map_line);
    int row = pce->vce.vpos - VCE_ACTIVE_FIRST_LINE; /* image line being drawn (app/ys_scroll.c, image_row) */
    switch (h) {
    case YS_SCROLL_HOOK_MAP:
        g_want_bxr = map_x;
        g_want_byr = line ? (uint16_t)(line - 1) : 0x1FF;
        g_line_high += line >= 0x81;
        g_map_late += row >= YS_SCROLL_MAP_ROW;
        if (row >= YS_SCROLL_MAP_ROW && !g_late_first)
            g_late_first = g_frame;
        g_map_line = line;
        break;
    case YS_SCROLL_HOOK_WRAP: {
        int zero = (ram(pce, p->wrap_flags) & p->wrap_x_zero) != 0;
        g_wrap_x_zero += zero;
        /* the ring's line 256 shows (256 - map_line) lines below the map's start */
        if (g_map_line > 0 && row >= YS_SCROLL_MAP_ROW + 0x100 - g_map_line) {
            g_wrap_late++;
            if (!g_late_first)
                g_late_first = g_frame;
        }
        g_want_bxr = zero ? 0 : map_x;
        g_want_byr = 0x1FF;
        break;
    }
    default:
        if (row >= YS_SCROLL_LOW_ROW) {
            g_low_late++;
            if (!g_late_first)
                g_late_first = g_frame;
        }
        g_low++; /* System Card work area ($220E, $2212): kept in the code, nothing of the profile to check */
        return;
    }
    g_pending = h;
    g_ret = (uint16_t)(pce->cpu.pc + 3);
}

int ys_scroll_flow_arg(int argc, char **argv, int *i)
{
    (void)argc;
    if (strcmp(argv[*i], "--scroll-flow") != 0)
        return 0;
    g_on = 1;
    return 1;
}

int ys_scroll_flow_setup(TraceRun *r)
{
    if (!g_on)
        return 0;
    if (r->lockstep) {
        printf("--scroll-flow does not work together with --lockstep\n");
        return 1;
    }
    if (!g_ys_profile.scroll) {
        printf("scroll-flow: the profile has no scroll part\n");
        g_on = 0;
        return 0;
    }
    g_main = r->pce;
    g_prev = r->pce->on_instruction;
    r->pce->on_instruction = on_instruction;
    return 0;
}

void ys_scroll_flow_frame(TraceRun *r, long frame)
{
    (void)r;
    g_frame = frame + 1;
}

static void print_check(const char *name, const Check *c)
{
    printf("scroll-flow: %s: %ld calls, BXR as predicted %ld, BYR as predicted %ld", name, c->n, c->bxr_ok, c->byr_ok);
    if (c->first_bad)
        printf("; 1st mismatch frame %ld: BXR $%03X BYR $%03X, predicted $%03X $%03X", c->first_bad, c->bad_bxr,
               c->bad_byr, c->want_bxr, c->want_byr);
    printf("\n");
}

void ys_scroll_flow_done(void)
{
    if (!g_on)
        return;
    print_check("map", &g_map);
    printf("scroll-flow: map line >= $81 (ring wrap next) in %ld calls\n", g_line_high);
    print_check("wrap", &g_wrap);
    printf("scroll-flow: wrap with BXR 0 (flag) in %ld calls; low (not checked) %ld calls\n", g_wrap_x_zero, g_low);
    printf("scroll-flow: late (on or after the line that should show the change): map %ld, wrap %ld, low %ld (1st: frame "
           "%ld)\n", g_map_late, g_wrap_late, g_low_late, g_late_first);
    printf("scroll-flow: CR changed %ld times, low byte = the cr byte of RAM %ld", g_cr_changes, g_cr_equal);
    if (g_cr_first_bad)
        printf("; 1st mismatch frame %ld: CR low $%02X, RAM $%02X", g_cr_first_bad, g_cr_bad, g_cr_want);
    printf("\n");
}
