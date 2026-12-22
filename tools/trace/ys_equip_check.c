/* --equip-check: see ys_equip_check.h (Phase 3C-14) */
#include "ys_equip_check.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app/equip.h"
#include "profile/ys_profile.h"
#include "ys_engine_check.h"

static int g_on;
static uint16_t g_slots; /* the profile's, or --equip-check-slots */
static long g_hero, g_known, g_set_ok, g_first_unknown, g_first_other;
static long g_set[3], g_poses[3];  /* frames in each set; the poses seen (bits 0-11) */
static long g_pal_full, g_pal_other; /* the hero's palette equal to the generated one, or not (fades, black) */
static long g_not_adol;            /* sprites of the hero's character in another palette or size: not looked at */
static uint8_t g_prev_slots[3];
static int g_prev_ok;

int ys_equip_check_arg(int argc, char **argv, int *i)
{
    if (strcmp(argv[*i], "--equip-check-slots") == 0 && *i + 1 < argc) {
        long a = strtol(argv[++*i], NULL, 16);
        if (a < 0x2000 || a > 0x3FFD) {
            printf("--equip-check-slots: %s is not work RAM ($2000-$3FFD, hex)\n", argv[*i]);
            exit(1);
        }
        g_slots = (uint16_t)a;
    } else if (strcmp(argv[*i], "--equip-check") != 0) {
        return 0;
    }
    g_on = 1;
    ys_engine_check_enable();
    return 1;
}

int ys_equip_check_setup(TraceRun *r)
{
    (void)r;
    if (!g_on)
        return 0;
    if (!g_ys_profile.equip || !g_equip_table) {
        printf("--equip-check: no equip part in the profile or no frames generated from the disc\n");
        return 1;
    }
    if (!g_slots)
        g_slots = g_ys_profile.equip->slots;
    printf("equip check: the slots read at $%04X\n", g_slots);
    return 0;
}

void ys_equip_check_frame(TraceRun *r, long frame)
{
    if (!g_on)
        return;
    const YsList *l = ys_engine_check_list();
    EquipInfo info;
    equip_read(r->pce, &info);
    if (!l || info.game == EQUIP_GAME_NONE || l->hero >= YS_ACTORS) {
        g_prev_ok = 0;
        return;
    }
    const uint8_t *s = &r->pce->ram[g_slots - 0x2000];
    if (g_prev_ok && memcmp(s, g_prev_slots, 3) != 0)
        printf("equip check: frame %ld slots %02X %02X %02X -> %02X %02X %02X\n", frame, g_prev_slots[0], g_prev_slots[1],
               g_prev_slots[2], s[0], s[1], s[2]);
    memcpy(g_prev_slots, s, 3);
    g_prev_ok = 1;
    if (memcmp(l->sat, r->pce->vdc.sat, sizeof(l->sat)) != 0)
        return;
    const uint16_t *col = &r->pce->vce.color[256 + g_ys_profile.equip->adol_pal * 16];
    for (int i = 0; i < 64; i++) {
        const uint16_t *e = &l->sat[i * 4];
        if (l->owner[i] != l->hero || !(e[0] & 0x3FF))
            continue;
        if ((e[3] & 0x0F) != g_ys_profile.equip->adol_pal || (e[3] & 0x0100) || ((e[3] >> 12) & 3) != 1) {
            g_not_adol++; /* the character number drew something else (a portrait's pieces) */
            continue;
        }
        g_hero++;
        int fi = equip_frame_of(g_equip_table, r->pce->vdc.vram, e);
        if (fi < 0) {
            if (!g_first_unknown)
                g_first_unknown = frame;
            continue;
        }
        g_known++;
        int set = g_equip_table->frame[fi].set;
        int want = s[1] != 0xFF ? EQUIP_SET_SS : s[0] != 0xFF ? EQUIP_SET_SWORD : EQUIP_SET_NOSWORD;
        g_set[set]++;
        g_poses[set] |= 1L << (fi % (EQUIP_FRAMES / 3));
        if (set == want)
            g_set_ok++;
        else if (!g_first_other)
            g_first_other = frame;
        int same = 1;
        for (int c = 1; c < 16; c++)
            same &= (col[c] & 0x1FF) == g_equip_table->pal[c];
        g_pal_full += same;
        g_pal_other += !same;
    }
}

static int poses(long bits)
{
    int n = 0;
    for (; bits; bits &= bits - 1)
        n++;
    return n;
}

void ys_equip_check_done(void)
{
    if (!g_on)
        return;
    printf("equip check: hero's sprite in %ld frames, one of the 36 in %ld (1st other: %ld); the set the slots say "
           "%ld (1st other: %ld); other sprites of his character %ld\n", g_hero, g_known, g_first_unknown, g_set_ok,
           g_first_other, g_not_adol);
    printf("equip check: no sword %ld (%d poses), sword %ld (%d), sword and shield %ld (%d); palette as generated %ld, "
           "other %ld\n", g_set[0], poses(g_poses[0]), g_set[1], poses(g_poses[1]), g_set[2], poses(g_poses[2]),
           g_pal_full, g_pal_other);
}
