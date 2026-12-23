/*
 * The trace tool of the editions other than usa (ys_trace_jp, cmake/ys_edition.cmake, ys_edition_recomp_other):
 * PCERecomp's pce_trace with the Ys options of the parts the edition's profile has. Today: --ram-access
 * (ys_ram_watch.h, reads no profile; Phase 3C-2), --instant-dialog, --dialog-log (ys_dialog_log.h, the dialog
 * part; Phase 3C-3), --music-log (ys_music_log.h, the music part; Phase 3C-4) and --fade-log
 * (ys_fade_log.h, the fade part; Phase 3C-5), --screen-log (ys_screen_log.h, the screen part; Phase 3C-6), --scroll-flow and --windows-flow (ys_scroll_flow.h,
 * ys_windows_flow.h, the scroll and windows parts; Phase 3C-7), --data-flow (ys_data_flow.h, reads no profile) and --engine-check (ys_engine_check.h, the engine and
 * common parts; Phase 3C-8b), --panel-flow (ys_panel_flow.h, reads no profile) and --panel-check (ys_panel_check.h, the panel and common parts;
 * Phase 3C-8c), --reward-check (ys_reward_check.h, the reward, common and engine parts; Phase 3C-9), --intro-log (ys_intro_log.h, the
 * intro and screen parts; Phase 3C-11), --equip-check (ys_equip_check.h, the equip, engine and common parts;
 * Phase 3C-14), --font-check (ys_font_check.h, the menu_font part; 3D). The other Ys options (ys_trace_ext.c) read parts the JP
 * profile does not have yet
 * (review_jp/05_jp_disabled_features.md).
 * Sessions with "# menu" repeat the chip music of the options menu (app/menu_chip.h; reads no profile; Phase 3C-10),
 * as the player and ys_trace do.
 */
#include "app/menu_chip.h"
#include "ys_data_flow.h"
#include "ys_dialog_log.h"
#include "ys_engine_check.h"
#include "ys_equip_check.h"
#include "ys_fade_log.h"
#include "ys_font_check.h"
#include "ys_intro_log.h"
#include "ys_music_log.h"
#include "ys_panel_check.h"
#include "ys_panel_flow.h"
#include "ys_reward_check.h"
#include "ys_ram_watch.h"
#include "ys_screen_log.h"
#include "ys_scroll_flow.h"
#include "ys_session_state.h"
#include "ys_windows_flow.h"

static int jp_arg(int argc, char **argv, int *i)
{
    if (ys_dialog_log_arg(argc, argv, i))
        return 1;
    if (ys_music_log_arg(argc, argv, i))
        return 1;
    if (ys_fade_log_arg(argc, argv, i))
        return 1;
    if (ys_intro_log_arg(argc, argv, i))
        return 1;
    if (ys_screen_log_arg(argc, argv, i))
        return 1;
    if (ys_scroll_flow_arg(argc, argv, i))
        return 1;
    if (ys_windows_flow_arg(argc, argv, i))
        return 1;
    if (ys_engine_check_arg(argc, argv, i))
        return 1;
    if (ys_equip_check_arg(argc, argv, i))
        return 1;
    if (ys_panel_check_arg(argc, argv, i))
        return 1;
    if (ys_reward_check_arg(argc, argv, i))
        return 1;
    if (ys_font_check_arg(argc, argv, i))
        return 1;
    int d = ys_data_flow_arg(argc, argv, i);
    if (d)
        return d;
    d = ys_panel_flow_arg(argc, argv, i);
    if (d)
        return d;
    return ys_ram_watch_arg(argc, argv, i);
}

static int jp_setup(TraceRun *r)
{
    if (ys_music_log_setup(r, 0) != 0)
        return 1;
    if (ys_fade_log_setup(r) != 0)
        return 1;
    if (ys_intro_log_setup(r) != 0)
        return 1;
    if (ys_screen_log_setup(r) != 0)
        return 1;
    if (ys_scroll_flow_setup(r) != 0)
        return 1;
    if (ys_windows_flow_setup(r) != 0)
        return 1;
    if (ys_data_flow_setup(r) != 0)
        return 1;
    if (ys_panel_flow_setup(r) != 0)
        return 1;
    if (ys_panel_check_setup(r) != 0)
        return 1;
    if (ys_engine_check_setup(r, 1) != 0)
        return 1;
    if (ys_equip_check_setup(r) != 0)
        return 1;
    if (ys_reward_check_setup(r) != 0)
        return 1;
    if (ys_font_check_setup(r) != 0)
        return 1;
    return ys_ram_watch_setup(r); /* last: it chains the observers set above */
}

/* Session events (TraceExt.input): chip music of the options menu (as ys_trace_ext.c) and instant dialog. */
static void jp_input(TraceRun *r, long frame)
{
    InputEvent e;
    int from_state = ys_session_state_input(r, frame); /* "# state:": the console starts from it */
    while ((frame > 0 || from_state) && input_script_event(r->input, "menu", frame, &e)) /* menu opened in the session */
        if (e.n >= 2) {
            menu_chip_replay(r->pce, e.v[0], (int)e.v[1]);
            if (r->ref)
                menu_chip_replay(r->ref, e.v[0], (int)e.v[1]);
        }
    ys_dialog_log_input(r, frame);
}

/* The console now holds a save state (TraceExt.state): the menu's music is already in it, the dialog option is not. */
static void jp_state(TraceRun *r, long frame)
{
    ys_dialog_log_state(r, frame);
}

static void jp_frame(TraceRun *r, long frame)
{
    ys_music_log_frame(r, frame);
    ys_fade_log_frame(r, frame);
    ys_intro_log_frame(r, frame);
    ys_screen_log_frame(r, frame);
    ys_scroll_flow_frame(r, frame);
    ys_windows_flow_frame(r, frame);
    ys_data_flow_frame(r, frame);
    ys_panel_flow_frame(r, frame);
    ys_panel_check_frame(r, frame);
    ys_engine_check_frame(r, frame, NULL);
    ys_equip_check_frame(r, frame);
    ys_reward_check_frame(r, frame);
    ys_font_check_frame(r, frame);
}

static int jp_done(TraceRun *r, long frames, const char *path)
{
    (void)path;
    if (ys_ram_watch_done(r, frames) != 0)
        return 1;
    ys_dialog_log_done();
    ys_music_log_done();
    ys_fade_log_done();
    ys_intro_log_done();
    ys_screen_log_done();
    ys_scroll_flow_done();
    ys_windows_flow_done();
    ys_engine_check_done();
    ys_equip_check_done();
    ys_panel_check_done();
    ys_reward_check_done();
    ys_font_check_done();
    if (ys_panel_flow_done() != 0)
        return 1;
    return ys_data_flow_done(r, frames);
}

static const TraceExt jp_trace_ext = { "Ys", "  (with --frame)\n" YS_DIALOG_LOG_HELP YS_FADE_LOG_HELP YS_INTRO_LOG_HELP YS_MUSIC_LOG_HELP YS_RAM_WATCH_HELP YS_SCREEN_LOG_HELP
                                           YS_SCROLL_FLOW_HELP YS_WINDOWS_FLOW_HELP YS_DATA_FLOW_HELP YS_PANEL_FLOW_HELP YS_PANEL_CHECK_HELP YS_REWARD_CHECK_HELP YS_ENGINE_CHECK_HELP YS_EQUIP_CHECK_HELP YS_FONT_CHECK_HELP
                                           "  Sessions with \"# menu\" repeat the chip music of the options menu (app/menu_chip.h).\n",
                                       jp_arg, jp_setup, jp_input, jp_frame, jp_done, jp_state };

int main(int argc, char **argv)
{
    int stop = ys_session_state_open(argc, argv); /* a session that starts from a save state ("# state:") */
    if (stop)
        return stop;
    return pce_trace_main(argc, argv, &jp_trace_ext);
}
