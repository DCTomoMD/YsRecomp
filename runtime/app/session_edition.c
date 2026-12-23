/* The edition of a recorded session: see session_edition.h */
#include "app/session_edition.h"

#include <stdio.h>
#include <string.h>

#include "profile/ys_profile.h"
#include "util/u8file.h"

static const char *base_name(const char *path)
{
    const char *b = path;
    for (const char *c = path; *c; c++)
        if (*c == '/' || *c == '\\')
            b = c + 1;
    return b;
}

int session_edition_read(const char *path, char *out, size_t out_size)
{
    static const char key[] = "# edition:";
    snprintf(out, out_size, "%s", SESSION_EDITION_NONE);
    FILE *f = u8_fopen(path, "rb");
    if (!f)
        return -1;
    char line[256];
    int line_start = 1, found = 0;
    while (!found && fgets(line, sizeof(line), f)) {
        size_t len = strlen(line);
        int starts = line_start;
        line_start = len > 0 && line[len - 1] == '\n'; /* a longer line goes on in the next piece */
        if (!starts || strncmp(line, key, sizeof(key) - 1) != 0)
            continue;
        const char *v = line + sizeof(key) - 1;
        while (*v == ' ' || *v == '\t')
            v++;
        size_t n = strcspn(v, " \t\r\n");
        if (n >= out_size)
            n = out_size - 1;
        memcpy(out, v, n);
        out[n] = 0;
        found = 1;
    }
    fclose(f);
    return found;
}

int session_edition_same(const char *tag, const char *own)
{
    /* It accepts or refuses the file, it chooses no behaviour (tools/check_layers.py, rule 7, names this file) */
    return strcmp(tag, own) == 0;
}

int session_edition_check(const char *path, char *msg, size_t msg_size)
{
    char recorded[64];
    const YsIdentity *own = g_ys_profile.identity;
    int r = session_edition_read(path, recorded, sizeof(recorded));
    if (r < 0) {
        snprintf(msg, msg_size, "Could not read the script %s", path);
        return 0;
    }
    if (session_edition_same(recorded, own->edition_id))
        return 1;
    snprintf(msg, msg_size,
             "The session %s is of edition '%s'%s, but %s is edition '%s':\n"
             "it cannot be replayed here. Replay it with the program of edition '%s'.",
             base_name(path), recorded,
             r ? "" : " (it has no \"# edition:\" line: sessions from before the line are of edition '"
                      SESSION_EDITION_NONE "')",
             own->app_id, own->edition_id, recorded);
    return 0;
}
