/* Sessions recorded from a save state on: see ys_session_state.h */
#include "ys_session_state.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app/session_state.h"
#include "pce/state.h"

static uint8_t *g_data;
static SaveStateFile g_file; /* points into g_data */
static int g_on;

int ys_session_state_open(int argc, char **argv)
{
    const char *session = NULL, *follows = NULL;
    int frame_mode = 0;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--input") == 0 && i + 1 < argc)
            session = argv[++i];
        else if (strcmp(argv[i], "--frame") == 0)
            frame_mode = 1;
        else if (strcmp(argv[i], "--coverage") == 0 || strcmp(argv[i], "--bios-profile") == 0 ||
                 strcmp(argv[i], "--bat-writers") == 0)
            follows = argv[i];
    }
    char msg[2600];
    size_t size;
    int r = session ? session_state_open(session, &g_data, &size, &g_file, msg, sizeof(msg)) : 0;
    if (r < 0) {
        printf("%s\n", msg);
        return 1;
    }
    if (r == 0)
        return 0;
    if (!frame_mode || follows) {
        printf("The session starts from a save state: %s\n",
               !frame_mode ? "it needs --frame" : "it does not work with --coverage, --bios-profile or --bat-writers, "
                                                  "which follow the console from the power-on");
        return 2;
    }
    g_on = 1;
    return 0;
}

int ys_session_state_input(TraceRun *r, long frame)
{
    if (!g_on || frame != 0 || !g_data)
        return g_on;
    /* --volumes: turned on later, on the first frame, the chip filter would start again and change the sound */
    psg_set_filter(&r->pce->psg, r->pce->mix.on && r->pce->mix.chip_filter);
    PceStateResult e = pce_state_load(r->pce, g_file.console, g_file.console_size, 0);
    if (e == PCE_STATE_OK && r->ref)
        e = pce_state_load(r->ref, g_file.console, g_file.console_size, 0);
    if (e != PCE_STATE_OK) {
        printf("The session starts from a save state that cannot be loaded: %s\n", pce_state_message(e));
        exit(1); /* TraceExt.input cannot refuse, and going on would replay it from the power-on */
    }
    free(g_data);
    g_data = NULL;
    r->pce->pad_buttons = input_script_seek(r->input, 0, r->pce->pad_buttons);
    printf("The session starts from a save state: loaded\n");
    return 1;
}
