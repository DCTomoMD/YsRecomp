/*
 * The edition of the game a recorded session belongs to (review_jp/01_profile_design.md, chapter 8; Phase 3B-6).
 *
 * The player writes "# edition: <edition id>" in the header of every session it records (the edition of the linked
 * profile). A session (or button script) without the line is from before it, when only the USA edition existed: it is
 * of edition "usa" (the sessions already recorded are not rewritten). Replaying (--input) a session of another
 * edition is refused: the buttons of one edition's disc mean nothing on another's.
 *
 * The line is a comment for whoever does not know it (PCERecomp's input_script, gg_trace): "edition:" is not a game
 * event name (lowercase letters and '_' only). The Python tools read the same line (tools/editions.py,
 * session_edition).
 */
#ifndef APP_SESSION_EDITION_H
#define APP_SESSION_EDITION_H

#include <stddef.h>

/* The edition of a session without the "# edition:" line */
#define SESSION_EDITION_NONE "usa"

/* Reads the session's edition into out (the first "# edition:" line; SESSION_EDITION_NONE without one).
 * Returns 1 when the line was there, 0 when it was not, -1 when the file could not be opened. */
int session_edition_read(const char *path, char *out, size_t out_size);

/* 1 = a file's edition tag (a session, a save state: app/savestate.c) is the edition given. It only accepts or refuses
 * the file. */
int session_edition_same(const char *tag, const char *own);

/* 1 = the session is of the linked profile's edition (it may be replayed); 0 = it is not, or it could not be read:
 * msg says why, for the log. */
int session_edition_check(const char *path, char *msg, size_t msg_size);

#endif
