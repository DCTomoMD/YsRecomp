/*
 * The save state a recorded session starts from (review_jp/07_savestate_design.md, 3.7; Phase 3E-4).
 *
 * Loading a state while the session is being recorded closes the recording there and starts another one, whose header
 * says "# state: <session_X.state>": the console right after the load (the game's own save included), next to the
 * session. Its frames count from 0 again. Whoever replays it must put that state in the console first. The file is one
 * of a slot (app/savestate.h): it holds data of the disc and the BIOS, so these sessions never go into the repository.
 *
 * Without the file the session cannot be replayed at all: the buttons would run from the power-on and mean nothing.
 * Whoever does not know the line takes it for a comment and does exactly that (PCERecomp's own pce_trace, gg_trace);
 * the player, this project's trace tools and the Python tools refuse.
 */
#ifndef APP_SESSION_STATE_H
#define APP_SESSION_STATE_H

#include <stddef.h>
#include <stdint.h>

#include "app/savestate.h"

/* The path of the state the session starts from, in the session's own folder: 1 = it has one, 0 = it has none (it
 * starts from the power-on), -1 = the session could not be opened */
int session_state_path(const char *session, char *path, size_t size);

/* Reads and checks it, without comparing it with the running game (savestate_decode does it, with the id). 1 = read
 * (*data: free with free(); f points into it), 0 = the session has none, -1 = it cannot be replayed: msg says why. */
int session_state_open(const char *session, uint8_t **data, size_t *size, SaveStateFile *f, char *msg, size_t msg_size);

#endif
