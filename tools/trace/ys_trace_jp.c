/*
 * The trace tool of the editions other than usa (ys_trace_jp, cmake/ys_edition.cmake, ys_edition_recomp_other):
 * PCERecomp's pce_trace with only the Ys options that read no profile (Phase 3C-2). Today: --ram-access
 * (ys_ram_watch.h). The other Ys options (ys_trace_ext.c) read the profile's parts, which the JP profile does not
 * have yet (review_jp/05_jp_disabled_features.md).
 */
#include "ys_ram_watch.h"

static int jp_setup(TraceRun *r)
{
    return ys_ram_watch_setup(r);
}

static int jp_done(TraceRun *r, long frames, const char *path)
{
    (void)path;
    return ys_ram_watch_done(r, frames);
}

static const TraceExt jp_trace_ext = { "Ys", "  (with --frame)\n" YS_RAM_WATCH_HELP, ys_ram_watch_arg, jp_setup, NULL,
                                       NULL, jp_done };

int main(int argc, char **argv)
{
    return pce_trace_main(argc, argv, &jp_trace_ext);
}
