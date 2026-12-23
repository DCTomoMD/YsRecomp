/* The save state a recorded session starts from: see session_state.h */
#include "app/session_state.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util/u8file.h"

/* Length of the folder part of a path, with the separator */
static size_t folder_len(const char *path)
{
    size_t n = 0;
    for (size_t i = 0; path[i]; i++)
        if (path[i] == '/' || path[i] == '\\')
            n = i + 1;
    return n;
}

int session_state_path(const char *session, char *path, size_t size)
{
    static const char key[] = "# state:";
    FILE *f = u8_fopen(session, "rb");
    if (!f)
        return -1;
    char line[1200];
    int line_start = 1, found = 0;
    while (!found && fgets(line, sizeof(line), f)) {
        size_t len = strlen(line);
        int starts = line_start;
        line_start = len > 0 && line[len - 1] == '\n'; /* a longer line goes on in the next piece */
        if (!starts || strncmp(line, key, sizeof(key) - 1) != 0)
            continue;
        char *v = line + sizeof(key) - 1;
        v += strspn(v, " \t");
        v[strcspn(v, "\r\n")] = 0;
        /* only the name counts: the session and its state may have been moved together */
        snprintf(path, size, "%.*s%s", (int)folder_len(session), session, v + folder_len(v));
        found = 1;
    }
    fclose(f);
    return found;
}

int session_state_open(const char *session, uint8_t **data, size_t *size, SaveStateFile *f, char *msg, size_t msg_size)
{
    char path[2300];
    int r = session_state_path(session, path, sizeof(path));
    if (r < 0)
        snprintf(msg, msg_size, "Could not read the script %s", session);
    if (r <= 0)
        return r;
    SaveStateResult e = savestate_read_file(path, data, size);
    if (e == SAVESTATE_OK) {
        e = savestate_decode(NULL, *data, *size, f);
        if (e == SAVESTATE_OK)
            return 1;
        free(*data);
        *data = NULL;
    }
    snprintf(msg, msg_size, "The session starts from a save state, %s:\n%s. It cannot be replayed without it.", path,
             e == SAVESTATE_EMPTY ? "the file is missing (it must be next to the session)" : savestate_message(e));
    return -1;
}
