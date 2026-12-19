/* The disc program running in the trace tools: see ys_screen_log.h (Phase 3C-6) */
#include "ys_screen_log.h"

#include <stdio.h>
#include <string.h>

#include "app/crop.h"
#include "app/ys_screen.h"
#include "profile/ys_profile.h"

#define SEQ_MAX 64

static int g_screen_log;
static Pce *g_main;                          /* the run's console (not the lockstep reference) */
static void (*g_prev)(Pce *pce, int after); /* the hook installed before this one */
static YsScreen g_screen;
static long g_frame = 1;                     /* the frame being run (1 = the first) */
static long g_boots, g_seq_n;
static int g_seq[SEQ_MAX];

static const char *layout_name(int layout)
{
    return layout == CROP_SCREEN_GAME ? "game" : layout == CROP_SCREEN_LOAD ? "load" : "none";
}

/* The call of the 1st program without the loader (app/ys_screen.c): at boot and after a reset */
static int boot_call(Pce *pce)
{
    const YsScreenProfile *p = g_ys_profile.screen;
    if (!p || pce->cpu.pc != p->boot_pc || pce->cpu.mpr[2] != p->bank)
        return 0;
    for (int k = 0; k < (int)sizeof(p->boot_sig); k++)
        if (pce_bus_read(pce, (uint32_t)p->bank * 0x2000 + ((p->boot_pc + k) & 0x1FFF)) != p->boot_sig[k])
            return 0;
    return 1;
}

static void on_instruction(Pce *pce, int after)
{
    if (g_prev)
        g_prev(pce, after);
    if (after || pce != g_main)
        return;
    long loads = g_screen.loads;
    /* At the loader's first instruction the top of the stack is the caller's JSR return address (its last byte) */
    uint8_t s = pce->cpu.s;
    uint16_t from = (uint16_t)(pce_bus_read(pce, (uint32_t)pce->cpu.mpr[1] * 0x2000 + 0x100 + (uint8_t)(s + 1)) |
                               pce_bus_read(pce, (uint32_t)pce->cpu.mpr[1] * 0x2000 + 0x100 + (uint8_t)(s + 2)) << 8);
    from = (uint16_t)(from - 2); /* the JSR */
    if (boot_call(pce)) {
        printf("screen: frame %ld: 1st program called without the loader\n", g_frame);
        g_boots++;
    }
    ys_screen_hook(&g_screen, pce);
    if (g_screen.loads != loads) {
        printf("screen: frame %ld: program $%02X (layout %s), loader called from $%04X\n", g_frame,
               g_screen.program & 0xFF, layout_name(ys_screen_layout(g_screen.program)), from);
        if (g_seq_n < SEQ_MAX)
            g_seq[g_seq_n] = g_screen.program;
        g_seq_n++;
    }
}

int ys_screen_log_arg(int argc, char **argv, int *i)
{
    (void)argc;
    if (strcmp(argv[*i], "--screen-log") != 0)
        return 0;
    g_screen_log = 1;
    return 1;
}

int ys_screen_log_setup(TraceRun *r)
{
    if (!g_screen_log)
        return 0;
    if (r->lockstep) {
        printf("--screen-log does not work together with --lockstep\n");
        return 1;
    }
    ys_screen_init(&g_screen);
    g_main = r->pce;
    g_prev = r->pce->on_instruction;
    r->pce->on_instruction = on_instruction;
    return 0;
}

void ys_screen_log_frame(TraceRun *r, long frame)
{
    (void)r;
    g_frame = frame + 1;
}

void ys_screen_log_done(void)
{
    if (!g_screen_log)
        return;
    printf("screen: %ld calls without the loader; %ld programs started:", g_boots, g_seq_n);
    for (long k = 0; k < g_seq_n && k < SEQ_MAX; k++)
        printf(" $%02X", g_seq[k] & 0xFF);
    printf("\n");
}
