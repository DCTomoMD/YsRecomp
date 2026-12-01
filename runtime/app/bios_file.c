#include "app/bios_file.h"

#include <stdio.h>

#include "app/disc_id.h"
#include "pce/pce.h"
#include "util/u8file.h"

/* The largest file pce_load_rom_memory takes: 0x80 banks, plus a 512-byte copier header (PCERecomp pce.c) */
#define BIOS_MAX_SIZE ((long)(0x80u * PCE_BANK_SIZE) + 512L)

static const char *file_name(const char *path)
{
    const char *base = path;
    for (const char *c = path; *c; c++)
        if (*c == '/' || *c == '\\')
            base = c + 1;
    return base;
}

BiosCheck bios_check_file(const char *path, const YsBiosPolicy *policy, uint32_t *crc, char *msg, size_t msg_size)
{
    *crc = 0;
    FILE *f = path && path[0] ? u8_fopen(path, "rb") : NULL;
    if (!f) {
        snprintf(msg, msg_size, "This System Card file is missing or could not be read:\n%s", path ? path : "");
        return BIOS_UNREADABLE;
    }
    long size = 0;
    uint32_t c = 0;
    uint8_t buf[8192];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0 && size <= BIOS_MAX_SIZE) {
        c = disc_crc32(c, buf, n);
        size += (long)n;
    }
    int failed = ferror(f);
    fclose(f);
    if (failed) {
        snprintf(msg, msg_size, "This System Card file could not be read:\n%s", path);
        return BIOS_UNREADABLE;
    }
    if (size == 0 || size > BIOS_MAX_SIZE) {
        snprintf(msg, msg_size, "%s is not a System Card file (%s).", file_name(path),
                 size == 0 ? "it is empty" : "it is larger than any System Card");
        return BIOS_BAD_SIZE;
    }
    *crc = c;
    if (!policy->check_crc) {
        snprintf(msg, msg_size, "System Card %s: CRC32 %08X, not checked.", file_name(path), (unsigned)c);
        return BIOS_OK;
    }
    if (c != policy->crc) {
        snprintf(msg, msg_size,
                 "%s is not the System Card file this edition was tested with\n"
                 "(CRC32 %08X; expected %08X). The game will start with it anyway.",
                 file_name(path), (unsigned)c, (unsigned)policy->crc);
        return BIOS_CRC_DIFF;
    }
    snprintf(msg, msg_size, "System Card %s: CRC32 %08X, as expected.", file_name(path), (unsigned)c);
    return BIOS_OK;
}
