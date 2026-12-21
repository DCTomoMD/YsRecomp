/* --reward-check: see ys_reward_check.h (Phase 3C-9) */
#include "ys_reward_check.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app/ys_engine.h"
#include "app/ys_reward.h"
#include "profile/ys_profile.h"

#define RAM(p, a) ((p)->ram[(a) - 0x2000])

static int g_on;
static uint16_t g_walker; /* the walker's RAM: the profile's, or --reward-check-walker (to see a wrong one fail) */
static Pce *g_main;
static void (*g_prev)(Pce *, int);
static YsReward g_rw;
static long g_frame;
static uint8_t g_hp0[YS_WALKERS];            /* each walker's HP at the start of the frame */
static long g_kills, g_died_ok, g_alone, g_first_bad = -1;
static long g_gold, g_gold_ok, g_exp, g_exp_ok, g_store_first_bad = -1;
static int g_want_gold = -1;                 /* GOLD the last GOLD hook stores (checked at the next hook / frame end) */
static long g_want_exp = -1;
static long g_events_seen;

static uint32_t ram16(const Pce *p, uint16_t a)
{
    return RAM(p, a) | (uint32_t)RAM(p, a + 1) << 8;
}

static uint32_t ram24(const Pce *p, uint16_t a)
{
    return ram16(p, a) | (uint32_t)RAM(p, a + 2) << 16;
}

/* The values the last hooks said they store, against RAM */
static void check_stores(const Pce *pce)
{
    if (g_want_gold >= 0) {
        g_gold++;
        if (ram16(pce, g_ys_profile.common->gold) == (uint32_t)g_want_gold)
            g_gold_ok++;
        else if (g_store_first_bad < 0)
            g_store_first_bad = g_frame;
        g_want_gold = -1;
    }
    if (g_want_exp >= 0) {
        g_exp++;
        if (ram24(pce, g_ys_profile.common->exp) == (uint32_t)g_want_exp)
            g_exp_ok++;
        else if (g_store_first_bad < 0)
            g_store_first_bad = g_frame;
        g_want_exp = -1;
    }
}

/* The kind (YS_REWARD_*) of the reward hook at this PC, or -1: the same test as app/ys_reward.c (PC, bank in window 3
 * and the code bytes), to know the hook even when it adds nothing */
static int hook_kind(Pce *pce)
{
    const YsRewardProfile *p = g_ys_profile.reward;
    uint16_t pc = pce->cpu.pc;
    for (int h = 0; h < p->hook_count; h++) {
        const YsRewardHook *r = &p->hooks[h];
        if (r->pc != pc || pce->cpu.mpr[3] != r->bank)
            continue;
        for (int k = 0; k < r->n; k++) {
            uint16_t a = (uint16_t)(pc + k);
            uint8_t b = pce_bus_read(pce, (uint32_t)pce->cpu.mpr[a >> 13] * 0x2000 + (a & 0x1FFF));
            if (!(r->skip >> k & 1) && b != r->sig[k])
                return -1;
        }
        return r->kind;
    }
    return -1;
}

static void on_instruction(Pce *pce, int after)
{
    if (g_prev)
        g_prev(pce, after);
    if (pce != g_main || after)
        return;
    int kind = hook_kind(pce);
    if (kind < 0)
        return;
    int open = g_rw.open;
    long paid = g_rw.paid;
    uint32_t gold_new = (uint32_t)(pce->cpu.y | pce->cpu.a << 8);
    uint32_t exp_new = (uint32_t)(pce->cpu.y | pce->cpu.x << 8 | pce->cpu.a << 16);
    ys_reward_hook(&g_rw, pce);
    check_stores(pce); /* the previous hook's store happened before this instruction */
    if (kind == YS_REWARD_KILL) {
        const YsEngineProfile *e = g_ys_profile.engine;
        uint8_t w = RAM(pce, g_walker);
        int died = 0, ok = 0;
        for (int k = 0; k < YS_WALKERS; k++)
            if (g_hp0[k] && RAM(pce, e->walker_hp + k) == 0) {
                died++;
                ok |= k == w;
            }
        g_kills++;
        g_died_ok += ok;
        g_alone += ok && died == 1;
        if (!ok && g_first_bad < 0)
            g_first_bad = g_frame;
        printf("reward check: kill at frame %ld: walker %u (HP %u, %u at the frame's start), character %u; %d walker(s) "
               "died in the frame%s\n", g_frame, w, w < YS_WALKERS ? RAM(pce, e->walker_hp + w) : 0,
               w < YS_WALKERS ? g_hp0[w] : 0, g_rw.cur.actor, died, ok ? "" : " NOT THIS ONE");
        return;
    }
    if (!open)
        return; /* an event reward (no kill before): its stores are not checked */
    if (kind == YS_REWARD_GOLD) {
        g_want_gold = (int)gold_new;
        return;
    }
    g_want_exp = (long)exp_new;
    if (g_rw.paid != paid) {
        const YsRewardEvent *ev = &g_rw.queue.ev[g_rw.queue.n - 1];
        printf("reward check: paid at frame %ld: +%u EXP +%u GOLD\n", g_frame, (unsigned)ev->exp, (unsigned)ev->gold);
    }
    g_rw.queue.n = 0; /* taken here: nobody else reads this YsReward */
}

int ys_reward_check_arg(int argc, char **argv, int *i)
{
    if (strcmp(argv[*i], "--reward-check-walker") == 0 && *i + 1 < argc) {
        long a = strtol(argv[++*i], NULL, 16);
        if (a < 0x2000 || a > 0x3FFF) {
            printf("--reward-check-walker: %s is not work RAM ($2000-$3FFF, hex)\n", argv[*i]);
            exit(1);
        }
        g_walker = (uint16_t)a;
        g_on = 1;
        return 1;
    }
    if (strcmp(argv[*i], "--reward-check") != 0)
        return 0;
    g_on = 1;
    return 1;
}

int ys_reward_check_setup(TraceRun *r)
{
    if (!g_on)
        return 0;
    if (!g_ys_profile.reward || !g_ys_profile.common || !g_ys_profile.engine) {
        printf("--reward-check: the profile has no reward, common or engine part\n");
        return 1;
    }
    if (r->lockstep) {
        printf("--reward-check does not work together with --lockstep\n");
        return 1;
    }
    if (!g_walker)
        g_walker = g_ys_profile.reward->walker;
    printf("reward check: the walker read at $%04X\n", g_walker);
    ys_reward_init(&g_rw);
    g_frame = 1;
    g_main = r->pce;
    g_prev = r->pce->on_instruction;
    r->pce->on_instruction = on_instruction;
    for (int k = 0; k < YS_WALKERS; k++)
        g_hp0[k] = RAM(r->pce, g_ys_profile.engine->walker_hp + k);
    return 0;
}

void ys_reward_check_frame(TraceRun *r, long frame)
{
    if (!g_on)
        return;
    check_stores(r->pce);
    if (g_rw.events != g_events_seen) {
        printf("reward check: event reward at frame %ld (%ld sums)\n", frame, g_rw.events - g_events_seen);
        g_events_seen = g_rw.events;
    }
    g_frame = frame + 1; /* the frame that runs next (frames counted from 1, as ys_trace --battle) */
    for (int k = 0; k < YS_WALKERS; k++)
        g_hp0[k] = RAM(r->pce, g_ys_profile.engine->walker_hp + k);
}

void ys_reward_check_done(void)
{
    if (!g_on)
        return;
    printf("reward check: %ld kills, %ld paid, %ld event sums, %ld lost; the kill's walker died in the frame %ld of %ld "
           "(the only one in %ld; 1st other: %ld); GOLD stored as read %ld of %ld, EXP %ld of %ld (1st other: %ld)\n",
           g_rw.kills, g_rw.paid, g_rw.events, g_rw.lost, g_died_ok, g_kills, g_alone, g_first_bad, g_gold_ok, g_gold,
           g_exp_ok, g_exp, g_store_first_bad);
}
