/*
 * The player's System Card (BIOS) file, for an edition whose profile requires the real one (g_ys_profile.bios,
 * review_jp/01_profile_design.md, chapter 6; review_jp/04_phase3b_plan.md, 3B-5).
 *
 * Only numbers about the user's file are compared (its size and CRC32); nothing of the BIOS is kept by the program.
 * A different CRC32 is a warning, not a refusal (04, Q5): the game still starts with that file.
 */
#ifndef PCE_APP_BIOS_FILE_H
#define PCE_APP_BIOS_FILE_H

#include <stddef.h>
#include <stdint.h>

#include "profile/ys_profile.h"

typedef enum BiosCheck {
    BIOS_OK = 0,      /* readable; its CRC32 is the policy's, or the policy does not check it */
    BIOS_CRC_DIFF,    /* readable, but its CRC32 is not the policy's (msg: the warning) */
    BIOS_UNREADABLE,  /* missing or could not be read */
    BIOS_BAD_SIZE     /* empty, or larger than any HuCard image the console loads */
} BiosCheck;

/* Reads the whole file at path and compares it with the policy. crc receives its CRC32 (0 if unreadable).
 * msg: one line (or two) for the player, in English; for BIOS_OK it says whether the CRC32 was checked. */
BiosCheck bios_check_file(const char *path, const YsBiosPolicy *policy, uint32_t *crc, char *msg, size_t msg_size);

#endif
