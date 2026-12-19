/* The CD track switch fix in the trace tools: see ys_music_log.h (Phase 3C-4) */
#include "ys_music_log.h"

#include <stdio.h>
#include <string.h>

#include "app/ys_music.h"
#include "cd/cdrom.h"
#include "profile/ys_profile.h"

static int g_music_log, g_call_hook;
static Pce *g_main;                            /* the run's console (not the lockstep reference) */
static void (*g_prev)(Pce *pce, int after);   /* the hook installed before this one */
static long g_plays, g_plays_fading, g_muted, g_muted_list[64];
static int g_mutes_prev;

/* The routine at pc in its bank, with the profile's bytes: the game is about to play a song */
static int music_routine_at(Pce *pce, uint16_t pc)
{
    const YsMusicProfile *m = g_ys_profile.music;
    if (!m || pce->cpu.pc != pc || pce->cpu.mpr[2] != m->bank)
        return 0;
    for (int k = 0; k < (int)sizeof(m->sig); k++)
        if (pce_bus_read(pce, (uint32_t)m->bank * 0x2000 + ((m->pc + k) & 0x1FFF)) != m->sig[k])
            return 0;
    return 1;
}

static void on_instruction(Pce *pce, int after)
{
    if (g_prev)
        g_prev(pce, after);
    if (after || pce != g_main)
        return;
    if (g_call_hook)
        ys_music_hook(pce);
    if (music_routine_at(pce, g_ys_profile.music ? g_ys_profile.music->fade_pc : 0)) {
        g_plays++;
        if (pce->cd && cdrom_fader_enabled(pce->cd, 0) && pce->cd->audio.state == CD_AUDIO_PLAYING)
            g_plays_fading++;
    }
}

int ys_music_log_arg(int argc, char **argv, int *i)
{
    (void)argc;
    if (strcmp(argv[*i], "--music-log") != 0)
        return 0;
    g_music_log = 1;
    return 1;
}

int ys_music_log_setup(TraceRun *r, int hook_set)
{
    if (!g_music_log)
        return 0;
    if (r->lockstep) {
        printf("--music-log does not work together with --lockstep\n");
        return 1;
    }
    g_main = r->pce;
    g_call_hook = !hook_set;
    g_prev = r->pce->on_instruction;
    r->pce->on_instruction = on_instruction;
    return 0;
}

void ys_music_log_frame(TraceRun *r, long frame)
{
    if (!g_music_log || !r->pce->cd)
        return;
    int mutes = r->pce->cd->audio.pc_mutes;
    if (mutes > g_mutes_prev && g_muted++ < 64)
        g_muted_list[g_muted - 1] = frame;
    g_mutes_prev = mutes;
}

void ys_music_log_done(void)
{
    if (!g_music_log)
        return;
    printf("music: %ld song plays, %ld with a CD fade on and a track playing\n", g_plays, g_plays_fading);
    printf("music: old CD track silenced: %ld:", g_muted);
    for (long k = 0; k < g_muted && k < 64; k++)
        printf(" %ld", g_muted_list[k]);
    printf("\n");
}
