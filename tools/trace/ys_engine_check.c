/* --engine-check: see ys_engine_check.h (Phase 3C-8b) */
#include "ys_engine_check.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "profile/ys_profile.h"

static int g_on, g_own;
static Pce *g_main;
static void (*g_prev)(Pce *pce, int after);
static YsEngine g_eng;
static YsFrameList g_fl;
static YsList g_last; /* the list checked in the previous frame */
static int g_last_ok;

static long g_frames, g_sat_equal, g_sat_first_bad;
static long g_steps, g_steps_ok, g_steps_first_bad, g_steps_still;
static long g_hp, g_hp_ok, g_hp_first_bad;
static int g_hero = YS_NO_ACTOR;
static int g_units[256];
static int g_shown_bad;
static long g_dump_from, g_dump_to; /* --engine-dump FROM TO */

static void on_instruction(Pce *pce, int after)
{
    if (g_prev)
        g_prev(pce, after);
    if (pce == g_main)
        ys_engine_hook(pce, after);
}

int ys_engine_check_arg(int argc, char **argv, int *i)
{
    if (strcmp(argv[*i], "--engine-dump") == 0 && *i + 2 < argc) {
        g_dump_from = atol(argv[++*i]);
        g_dump_to = atol(argv[++*i]);
        g_on = 1;
        return 1;
    }
    if (strcmp(argv[*i], "--engine-check") != 0)
        return 0;
    g_on = 1;
    return 1;
}

void ys_engine_check_enable(void)
{
    g_on = 1;
}

const YsList *ys_engine_check_list(void)
{
    return g_own && g_fl.shown_ok ? &g_fl.shown : NULL;
}

int ys_engine_check_on(void)
{
    return g_on;
}

int ys_engine_check_setup(TraceRun *r, int own)
{
    if (!g_on)
        return 0;
    if (!g_ys_profile.engine || !g_ys_profile.common) {
        printf("--engine-check: the profile of this edition has no engine part\n");
        return 1;
    }
    if (r->lockstep) {
        printf("--engine-check does not work together with --lockstep\n");
        return 1;
    }
    g_main = r->pce;
    g_own = own;
    if (own) {
        ys_engine_init(&g_eng);
        g_ys_engine = &g_eng;
        g_prev = r->pce->on_instruction;
        r->pce->on_instruction = on_instruction;
    }
    return 0;
}

static void bad(long *first, long frame)
{
    if (!*first)
        *first = frame;
}

/* The walkers of two lists in a row: the step as the game makes it ($81 every frame: accumulator += speed; while
 * accumulator >= unit and pixels are left: - unit, 1 pixel) */
static void check_steps(const YsList *a, const YsList *b, long frame)
{
    if (b->seq != a->seq + 1 || !a->unit || a->unit != b->unit)
        return;
    for (int w = 0; w < YS_WALKERS; w++) {
        if (a->w_actor[w] == YS_NO_ACTOR || a->w_actor[w] != b->w_actor[w] || !a->w_vel[w] || a->w_vel[w] != b->w_vel[w] ||
            !a->w_left[w] || b->w_left[w] > a->w_left[w])
            continue;
        if (b->w_acc[w] == a->w_acc[w] && b->w_left[w] == a->w_left[w]) {
            g_steps_still++; /* not moved by the game in this frame (a walker held still, e.g. while talking) */
            continue;
        }
        int total = a->w_acc[w] + a->w_vel[w], n = total / a->unit;
        if (n > a->w_left[w])
            n = a->w_left[w];
        g_steps++;
        if (b->w_left[w] == a->w_left[w] - n && b->w_acc[w] == ((total - n * a->unit) & 0xFF)) {
            g_steps_ok++;
        } else {
            bad(&g_steps_first_bad, frame);
            if (g_shown_bad < 8) {
                g_shown_bad++;
                printf("engine check: frame %ld walker %d character %d: speed %d unit %d accumulator %d -> %d, pixels left "
                       "%d -> %d (expected %d -> %d)\n",
                       frame, w, a->w_actor[w], a->w_vel[w], a->unit, a->w_acc[w], b->w_acc[w], a->w_left[w],
                       b->w_left[w], (total - n * a->unit) & 0xFF, a->w_left[w] - n);
            }
        }
    }
}

void ys_engine_check_frame(TraceRun *r, long frame, const YsFrameList *fl)
{
    if (!g_on)
        return;
    if (g_own) {
        ys_engine_frame(&g_eng, &g_fl);
        fl = &g_fl;
    }
    const YsEngine *e = g_own ? &g_eng : g_ys_engine;
    if (e && e->hero != YS_NO_ACTOR)
        g_hero = e->hero;
    if (!fl || !fl->shown_ok) {
        g_last_ok = 0;
        return;
    }
    const YsList *l = &fl->shown;
    g_frames++;
    if (memcmp(l->sat, r->pce->vdc.sat, sizeof(l->sat)) == 0)
        g_sat_equal++;
    else
        bad(&g_sat_first_bad, frame);
    g_units[l->unit]++;
    for (int w = 0; w < YS_WALKERS; w++) {
        if (l->w_actor[w] == YS_NO_ACTOR)
            continue;
        if (l->w_hpmax[w]) {
            g_hp++;
            if (l->w_hp[w] <= l->w_hpmax[w])
                g_hp_ok++;
            else
                bad(&g_hp_first_bad, frame);
        }
    }
    if (frame >= g_dump_from && frame < g_dump_to) {
        int hero = e ? e->hero : YS_NO_ACTOR;
        printf("engine dump: frame %ld kind %d list %ld cam %u,%u", frame, fl->kind, l->seq, l->cam_x, l->cam_y);
        if (hero < YS_ACTORS)
            printf(" hero %d at %d,%d drawn %d", hero, l->ax[hero], l->ay[hero], l->drawn[hero]);
        for (int w = 0; w < YS_WALKERS; w++)
            if (l->w_actor[w] == hero)
                printf(" | walker %d vel %d acc %d left %d unit %d", w, l->w_vel[w], l->w_acc[w], l->w_left[w], l->unit);
        printf("\n");
    }
    if (g_last_ok)
        check_steps(&g_last, l, frame);
    g_last = *l;
    g_last_ok = 1;
}

void ys_engine_check_done(void)
{
    if (!g_on)
        return;
    printf("engine check: %ld frames with a list; sprite table equal %ld (1st other: %ld)\n", g_frames, g_sat_equal,
           g_sat_first_bad);
    printf("engine check: walker steps %ld, as accumulator + speed and the unit give %ld (1st other: %ld), held still %ld; "
           "HP %ld, at most the max %ld (1st other: %ld)\n",
           g_steps, g_steps_ok, g_steps_first_bad, g_steps_still, g_hp, g_hp_ok, g_hp_first_bad);
    printf("engine check: units");
    for (int u = 0; u < 256; u++)
        if (g_units[u])
            printf(" %d (%d frames)", u, g_units[u]);
    if (g_hero == YS_NO_ACTOR)
        printf("; hero not created\n");
    else
        printf("; hero character %d\n", g_hero);
    const YsEngine *e = g_own ? &g_eng : g_ys_engine;
    if (e) /* late frame: the list the console never showed, in place of the repeated one (app/ys_engine.h) */
        printf("engine check: late frames with the list swapped %ld\n", e->late_frames);
}
