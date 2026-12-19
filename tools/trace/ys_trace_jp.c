/*
 * The trace tool of the editions other than usa (ys_trace_jp, cmake/ys_edition.cmake, ys_edition_recomp_other):
 * PCERecomp's pce_trace with the Ys options of the parts the edition's profile has. Today: --ram-access
 * (ys_ram_watch.h, reads no profile; Phase 3C-2), --instant-dialog, --dialog-log (ys_dialog_log.h, the dialog
 * part; Phase 3C-3), --music-log (ys_music_log.h, the music part; Phase 3C-4) and --fade-log
 * (ys_fade_log.h, the fade part; Phase 3C-5) and --screen-log (ys_screen_log.h, the screen part; Phase 3C-6). The other Ys options (ys_trace_ext.c) read parts the JP profile does not have yet
 * (review_jp/05_jp_disabled_features.md).
 */
#include "ys_dialog_log.h"
#include "ys_fade_log.h"
#include "ys_music_log.h"
#include "ys_ram_watch.h"
#include "ys_screen_log.h"

static int jp_arg(int argc, char **argv, int *i)
{
    if (ys_dialog_log_arg(argc, argv, i))
        return 1;
    if (ys_music_log_arg(argc, argv, i))
        return 1;
    if (ys_fade_log_arg(argc, argv, i))
        return 1;
    if (ys_screen_log_arg(argc, argv, i))
        return 1;
    return ys_ram_watch_arg(argc, argv, i);
}

static int jp_setup(TraceRun *r)
{
    if (ys_music_log_setup(r, 0) != 0)
        return 1;
    if (ys_fade_log_setup(r) != 0)
        return 1;
    if (ys_screen_log_setup(r) != 0)
        return 1;
    return ys_ram_watch_setup(r); /* last: it chains the observers set above */
}

static void jp_input(TraceRun *r, long frame)
{
    ys_dialog_log_input(r, frame);
}

static void jp_frame(TraceRun *r, long frame)
{
    ys_music_log_frame(r, frame);
    ys_fade_log_frame(r, frame);
    ys_screen_log_frame(r, frame);
}

static int jp_done(TraceRun *r, long frames, const char *path)
{
    (void)path;
    if (ys_ram_watch_done(r, frames) != 0)
        return 1;
    ys_dialog_log_done();
    ys_music_log_done();
    ys_fade_log_done();
    ys_screen_log_done();
    return 0;
}

static const TraceExt jp_trace_ext = { "Ys", "  (with --frame)\n" YS_DIALOG_LOG_HELP YS_FADE_LOG_HELP YS_MUSIC_LOG_HELP YS_RAM_WATCH_HELP YS_SCREEN_LOG_HELP,
                                       jp_arg, jp_setup, jp_input, jp_frame, jp_done };

int main(int argc, char **argv)
{
    return pce_trace_main(argc, argv, &jp_trace_ext);
}
