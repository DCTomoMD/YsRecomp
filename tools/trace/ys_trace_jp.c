/*
 * The trace tool of the editions other than usa (ys_trace_jp, cmake/ys_edition.cmake, ys_edition_recomp_other):
 * PCERecomp's pce_trace with the Ys options of the parts the edition's profile has. Today: --ram-access
 * (ys_ram_watch.h, reads no profile; Phase 3C-2) and --instant-dialog, --dialog-log (ys_dialog_log.h, the dialog
 * part; Phase 3C-3). The other Ys options (ys_trace_ext.c) read parts the JP profile does not have yet
 * (review_jp/05_jp_disabled_features.md).
 */
#include "ys_dialog_log.h"
#include "ys_ram_watch.h"

static int jp_arg(int argc, char **argv, int *i)
{
    if (ys_dialog_log_arg(argc, argv, i))
        return 1;
    return ys_ram_watch_arg(argc, argv, i);
}

static int jp_setup(TraceRun *r)
{
    return ys_ram_watch_setup(r);
}

static void jp_input(TraceRun *r, long frame)
{
    ys_dialog_log_input(r, frame);
}

static int jp_done(TraceRun *r, long frames, const char *path)
{
    (void)path;
    if (ys_ram_watch_done(r, frames) != 0)
        return 1;
    ys_dialog_log_done();
    return 0;
}

static const TraceExt jp_trace_ext = { "Ys", "  (with --frame)\n" YS_DIALOG_LOG_HELP YS_RAM_WATCH_HELP, jp_arg,
                                       jp_setup, jp_input, NULL, jp_done };

int main(int argc, char **argv)
{
    return pce_trace_main(argc, argv, &jp_trace_ext);
}
