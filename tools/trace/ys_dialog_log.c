/* Instant dialog in the trace tools: see ys_dialog_log.h (moved from ys_trace_ext.c in Phase 3C-3, same output) */
#include "ys_dialog_log.h"

#include <stdio.h>
#include <string.h>

#include "app/ys_dialog.h"
#include "profile/ys_profile.h"

static const TraceRun *g_run; /* the run (ys_dialog_log_input) */
static int g_dialog_forced, g_dialog_on;
static int g_dialog_log;
static struct {
    long first, last, hits, slow_frames;
    int x, pc, smin, smax, limit, open;
    long total_frames, count;
    long waits, zeroed; /* per-letter waits (slow text); speeds zeroed by the option */
} g_dlg;

static void dialog_log_close(void)
{
    if (!g_dlg.open)
        return;
    if (g_dlg.limit >= 0)
        printf("dialog: frames %ld-%ld task %02X program %04X speed %02X-%02X limit $92=%02X (%ld tests)\n",
               g_dlg.first, g_dlg.last, g_dlg.x, g_dlg.pc, g_dlg.smin, g_dlg.smax, g_dlg.limit, g_dlg.hits);
    else /* the profile has no engine part: the byte the text compares with is not known */
        printf("dialog: frames %ld-%ld task %02X program %04X speed %02X-%02X (%ld tests)\n", g_dlg.first, g_dlg.last,
               g_dlg.x, g_dlg.pc, g_dlg.smin, g_dlg.smax, g_dlg.hits);
    g_dlg.total_frames += g_dlg.last - g_dlg.first + 1;
    g_dlg.count++;
    g_dlg.open = 0;
}

static void dialog_log_patch(Pce *pce)
{
    if (pce != g_run->pce) { /* the lockstep reference: only the option */
        if (g_dialog_on)
            ys_dialog_patch(pce);
        return;
    }
    if (ys_dialog_wait_at(pce))
        g_dlg.waits++;
    if (!ys_dialog_at(pce))
        return;
    int speed = pce->ram[(g_ys_profile.dialog->speed + pce->cpu.x) & 0x1FFF];
    long frame = (long)pce->vce.frame_count;
    if (speed) {
        if (g_dlg.open && (g_dlg.x != pce->cpu.x || frame > g_dlg.last + 120))
            dialog_log_close();
        if (!g_dlg.open) {
            g_dlg.open = 1;
            g_dlg.first = frame;
            g_dlg.x = pce->cpu.x;
            g_dlg.pc = pce->cpu.pc;
            g_dlg.smin = g_dlg.smax = speed;
            g_dlg.hits = 0;
        }
        g_dlg.last = frame;
        g_dlg.hits++;
        /* the byte the text compares with (SBC $92) */
        g_dlg.limit = g_ys_profile.engine ? pce->ram[g_ys_profile.engine->unit - 0x2000] : -1;
        if (speed < g_dlg.smin)
            g_dlg.smin = speed;
        if (speed > g_dlg.smax)
            g_dlg.smax = speed;
    }
    if (g_dialog_on) {
        if (speed)
            g_dlg.zeroed++;
        ys_dialog_patch(pce);
    }
}

void ys_dialog_log_input(TraceRun *r, long frames_done)
{
    InputEvent e;
    g_run = r;
    while (input_script_event(r->input, "dialog", frames_done, &e))
        if (e.n >= 1)
            g_dialog_on = (int)e.v[0];
    if (g_dialog_forced)
        g_dialog_on = 1;
    if (g_dialog_log)
        r->pce->game_patch = dialog_log_patch;
    else
        ys_dialog_set(r->pce, g_dialog_on);
}

void ys_dialog_log_state(TraceRun *r, long frames_done)
{
    g_dialog_on = 0;
    ys_dialog_log_input(r, frames_done);
}

int ys_dialog_log_arg(int argc, char **argv, int *i)
{
    (void)argc;
    if (strcmp(argv[*i], "--instant-dialog") == 0)
        g_dialog_forced = 1;
    else if (strcmp(argv[*i], "--dialog-log") == 0)
        g_dialog_log = 1;
    else
        return 0;
    return 1;
}

void ys_dialog_log_done(void)
{
    if (!g_dialog_log)
        return;
    dialog_log_close();
    printf("dialog: %ld slow stretches, %ld frames; per-letter waits: %ld; zeroed speeds: %ld (option %s)\n",
           g_dlg.count, g_dlg.total_frames, g_dlg.waits, g_dlg.zeroed, g_dialog_on ? "on" : "off");
}
