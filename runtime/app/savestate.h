/*
 * Save states of the PC version (review_jp/07_savestate_design.md): the files of the slots, around the console's own
 * block (pce/state.h), with what the player's hooks have learned from the game along the way and could not read again
 * from the console. Only the editions whose profile says so have them (YsProfile.save_states).
 *
 * File (states/slot1.state .. slot4.state, next to the settings): "YSSTATE", 0, format number, number of sections, total
 * size; then the sections, always in the same order: name (4 letters), length, contents, CRC32 (of the name, the length
 * and the contents). Little-endian, every field with a fixed width: the same on every system.
 *   HEAD  edition, BIOS (CRC32, real or rewritten in C), disc (track table and data CRC32), when it was saved
 *   CONS  the console (pce_state_save)
 *   SCRN  the disc program running (YsScreen)      HERO  Adol's character (YsEngine.hero)
 *   WIND  the game's windows (YsWindows)           FADE  where each color came from (YsFade)
 *   INTR  the intro screen (YsIntro)
 * There is no conversion between formats: a file with another number is refused. A new field in YsScreen, YsWindows,
 * YsFade or YsIntro must be added in savestate.c (and SAVESTATE_FORMAT raised): the test app_savestate fills these
 * structures and fails if a byte does not come back.
 *
 * What is not kept starts again after a load and fills up within a few frames: the engine's lists (YsEngine), the scroll
 * switches (YsScroll), a reward half paid (YsReward).
 *
 * Decoding checks everything (also the values used as indexes) before anything changes. The files are the player's: they
 * hold the console's RAM, that is, data of the disc and the BIOS. They never go into the repository.
 */
#ifndef PCE_APP_SAVESTATE_H
#define PCE_APP_SAVESTATE_H

#include <stddef.h>
#include <stdint.h>

#include "app/ys_engine.h"
#include "app/ys_fade.h"
#include "app/ys_intro.h"
#include "app/ys_reward.h"
#include "app/ys_screen.h"
#include "app/ys_scroll.h"
#include "app/ys_windows.h"
#include "pce/pce.h"

#define SAVESTATE_SLOTS 4
#define SAVESTATE_FORMAT 1
#define SAVESTATE_EDITION_LEN 16

typedef enum SaveStateResult {
    SAVESTATE_OK,
    SAVESTATE_EMPTY,         /* no file in the slot */
    SAVESTATE_FILE_ERROR,    /* the file could not be read or written */
    SAVESTATE_NO_MEMORY,
    SAVESTATE_DAMAGED,       /* not a state, cut short, or with wrong contents */
    SAVESTATE_OTHER_FORMAT,  /* made by a version of the program with another format */
    SAVESTATE_OTHER_EDITION,
    SAVESTATE_OTHER_BIOS,
    SAVESTATE_OTHER_DISC
} SaveStateResult;

/* What a state must share with the running game to be loaded */
typedef struct SaveStateId {
    char edition[SAVESTATE_EDITION_LEN]; /* YsIdentity.edition_id */
    uint32_t bios_crc;
    uint8_t bios_in_c;                   /* 1 = the BIOS rewritten in C, 0 = the real one */
    uint32_t toc_crc, data_crc;          /* DiscFingerprint (app/disc_id.h) */
} SaveStateId;

/* What the hooks know (the player's structures) */
typedef struct SaveStatePc {
    YsScreen *screen;
    YsEngine *engine;
    YsWindows *windows;
    YsFade *fade;
    YsIntro *intro;
    YsScroll *scroll;
    YsReward *reward;
} SaveStatePc;

/* A decoded file; console points into the block it was decoded from */
typedef struct SaveStateFile {
    SaveStateId id;
    int64_t time; /* seconds since 1970 (UTC) */
    const uint8_t *console;
    size_t console_size;
    int program;
    uint8_t hero;
    IntroScreen intro_screen;
    YsWindows windows;
    YsFade fade;
} SaveStateFile;

/* The whole file in a new block (*out, freed with free()) */
SaveStateResult savestate_encode(const SaveStateId *id, int64_t time, const uint8_t *console, size_t console_size,
                                 const SaveStatePc *pc, uint8_t **out, size_t *out_size);
/* Checks the block and reads it into f. mine: the running game (NULL = do not compare). */
SaveStateResult savestate_decode(const SaveStateId *mine, const uint8_t *data, size_t size, SaveStateFile *f);
/* After the console's state was loaded: what the hooks knew, and the rest of them started again */
void savestate_apply(const SaveStateFile *f, SaveStatePc *pc);

/* The file of slot (1..SAVESTATE_SLOTS) in folder dir ("" = the current one; otherwise ending in a separator) */
void savestate_path(const char *dir, int slot, char *path, size_t size);
/* Writes to a temporary file and swaps; the slot's previous file stays as slotN.state.bak. Creates the folder. */
SaveStateResult savestate_write(const char *dir, int slot, const uint8_t *data, size_t size);
/* Reads the whole file into a new block (*data, freed with free()) */
SaveStateResult savestate_read(const char *dir, int slot, uint8_t **data, size_t *size);

/* The same for a file with any name (the state of a recorded session: app/session_state.h), without the .bak. Reading:
 * SAVESTATE_EMPTY = there is no such file. */
SaveStateResult savestate_write_file(const char *path, const uint8_t *data, size_t size);
SaveStateResult savestate_read_file(const char *path, uint8_t **data, size_t *size);

/* The result in English, for the log and the menu's reason */
const char *savestate_message(SaveStateResult result);

#endif
