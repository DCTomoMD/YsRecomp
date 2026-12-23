/* Save states of the PC version: see savestate.h */
#include "app/savestate.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "app/disc_id.h"
#include "app/session_edition.h"
#include "util/u8file.h"

static const char MAGIC[8] = { 'Y', 'S', 'S', 'T', 'A', 'T', 'E', 0 };
#define HEADER_SIZE 20      /* MAGIC, format, sections, total size */
#define SECTION_OVERHEAD 12 /* name, length, CRC32 */
#define FILE_MAX (64u << 20) /* a larger file is not a state (one is ~250 KB) */

enum { S_HEAD, S_CONS, S_SCRN, S_HERO, S_WIND, S_FADE, S_INTR, SECTIONS };
static const char k_names[SECTIONS][5] = { "HEAD", "CONS", "SCRN", "HERO", "WIND", "FADE", "INTR" };

/* ---- Bytes: each io_* function below lists the fields of one structure once, for writing and for reading ---- */

typedef struct Io {
    uint8_t *out;       /* writing (NULL: only measures); reading: NULL */
    const uint8_t *in;  /* reading */
    size_t size, pos;
    int bad;            /* reading: past the end or a value out of range */
} Io;

static uint64_t io_bits(Io *io, uint64_t v, int bytes)
{
    if (!io->in) {
        for (int i = 0; io->out && i < bytes; i++)
            io->out[io->pos + (size_t)i] = (uint8_t)(v >> (8 * i));
        io->pos += (size_t)bytes;
        return v;
    }
    if (io->bad || io->size - io->pos < (size_t)bytes) {
        io->bad = 1;
        return 0;
    }
    uint64_t r = 0;
    for (int i = 0; i < bytes; i++)
        r |= (uint64_t)io->in[io->pos + (size_t)i] << (8 * i);
    io->pos += (size_t)bytes;
    return r;
}

static void io_u8(Io *io, uint8_t *v) { *v = (uint8_t)io_bits(io, *v, 1); }
static void io_u16(Io *io, uint16_t *v) { *v = (uint16_t)io_bits(io, *v, 2); }
static void io_u32(Io *io, uint32_t *v) { *v = (uint32_t)io_bits(io, *v, 4); }
static void io_int(Io *io, int *v) { *v = (int)(int32_t)(uint32_t)io_bits(io, (uint32_t)(int32_t)*v, 4); }
/* long: 4 bytes on Windows, 8 on macOS; only counters, clipped to what fits */
static void io_long(Io *io, long *v)
{
    int64_t r = (int64_t)io_bits(io, (uint64_t)(int64_t)*v, 8);
    *v = r > 0x7FFFFFFF ? 0x7FFFFFFFL : r < -0x7FFFFFFF ? -0x7FFFFFFFL : (long)r;
}
static void io_bytes(Io *io, uint8_t *v, int n)
{
    for (int i = 0; i < n; i++)
        io_u8(io, &v[i]);
}
static void in_range(Io *io, long v, long min, long max)
{
    if (io->in && (v < min || v > max))
        io->bad = 1;
}

static void io_head(Io *io, SaveStateId *id, int64_t *time)
{
    io_bytes(io, (uint8_t *)id->edition, SAVESTATE_EDITION_LEN);
    in_range(io, id->edition[SAVESTATE_EDITION_LEN - 1], 0, 0);
    io_u32(io, &id->bios_crc);
    io_u8(io, &id->bios_in_c);
    io_u32(io, &id->toc_crc);
    io_u32(io, &id->data_crc);
    *time = (int64_t)io_bits(io, (uint64_t)*time, 8);
}

static void io_window(Io *io, YsWindow *w)
{
    io_u8(io, &w->col);
    io_u8(io, &w->row);
    io_u8(io, &w->w);
    io_u8(io, &w->h);
    io_u8(io, &w->page);
    io_u8(io, &w->bat_x);
    in_range(io, w->bat_x, 0, 63);
    io_u8(io, &w->bat_y);
    in_range(io, w->bat_y, 0, 31);
    io_u8(io, &w->state);
    in_range(io, w->state, 0, YS_WIN_CLOSING);
    io_u8(io, &w->vis0);
    io_u8(io, &w->vis1);
    io_u8(io, &w->done);
    io_u8(io, &w->chg_row);
    io_u8(io, &w->start_row);
}

static void io_windows(Io *io, YsWindows *w)
{
    for (int i = 0; i < YS_WIN_MAX; i++)
        io_window(io, &w->win[i]);
    io_int(io, &w->count);
    in_range(io, w->count, 0, YS_WIN_MAX);
    io_int(io, &w->n3e_extra);
    io_int(io, &w->last_ok);
    io_long(io, &w->opens);
    io_long(io, &w->closes);
    io_long(io, &w->frames);
    io_long(io, &w->mismatch);
    io_long(io, &w->first_mismatch);
    io_int(io, &w->prev_n);
    in_range(io, w->prev_n, 0, YS_WIN_MAX);
    for (int i = 0; i < YS_WIN_MAX; i++)
        for (int k = 0; k < 4; k++)
            io_int(io, &w->prev_r[i][k]);
    io_int(io, &w->snap_n);
    in_range(io, w->snap_n, 0, YS_WIN_MAX);
    for (int i = 0; i < YS_WIN_MAX; i++)
        io_window(io, &w->snap_win[i]);
    io_int(io, &w->gone_n);
    in_range(io, w->gone_n, 0, YS_WIN_MAX);
    io_int(io, &w->layout_switch);
    for (int i = 0; i < YS_WIN_MAX; i++)
        io_window(io, &w->gone[i]);
    io_int(io, &w->last_sprites_ok);
    io_bytes(io, w->last_own, YS_ACTORS);
    for (int i = 0; i < YS_ACTORS * 4; i++)
        io_u16(io, &w->last_sat[i]);
}

static void io_fade_colors(Io *io, YsFadeColor c[512])
{
    for (int i = 0; i < 512; i++) {
        io_u16(io, &c[i].src);
        in_range(io, c[i].src, 0, 0x1FF);
        io_u8(io, &c[i].level);
        in_range(io, c[i].level, 0, 7);
        io_u8(io, &c[i].add);
        in_range(io, c[i].add, 0, 7);
        io_u8(io, &c[i].on);
        io_u32(io, &c[i].when);
    }
}

static void io_fade(Io *io, YsFade *f)
{
    io_fade_colors(io, f->ram);
    io_fade_colors(io, f->vce);
    io_fade_colors(io, f->prev);
    io_bytes(io, f->table, sizeof(f->table));
    io_int(io, &f->table_ok);
    io_u32(io, &f->frames);
    io_long(io, &f->transforms);
    io_long(io, &f->flashes);
    io_long(io, &f->uploads);
    io_long(io, &f->unknown_dest);
    io_u8(io, &f->display_on);
    io_u8(io, &f->display_seen);
    io_u8(io, &f->req);
}

static void io_section(Io *io, int s, SaveStateFile *f)
{
    switch (s) {
    case S_HEAD:
        io_head(io, &f->id, &f->time);
        break;
    case S_CONS:
        if (io->in) {
            f->console = io->in + io->pos;
            f->console_size = io->size - io->pos;
        } else if (io->out) {
            memcpy(io->out + io->pos, f->console, f->console_size);
        }
        io->pos += f->console_size;
        break;
    case S_SCRN:
        io_int(io, &f->program);
        in_range(io, f->program, -1, 255);
        break;
    case S_HERO:
        io_u8(io, &f->hero);
        if (f->hero != YS_NO_ACTOR)
            in_range(io, f->hero, 0, YS_ACTORS - 1);
        break;
    case S_WIND:
        io_windows(io, &f->windows);
        break;
    case S_FADE:
        io_fade(io, &f->fade);
        break;
    case S_INTR: {
        int v = (int)f->intro_screen;
        io_int(io, &v);
        in_range(io, v, INTRO_SCREEN_LOADING, INTRO_SCREEN_MENU);
        if (!io->bad)
            f->intro_screen = (IntroScreen)v;
        break;
    }
    }
}

/* ---- The whole file ---- */

SaveStateResult savestate_encode(const SaveStateId *id, int64_t time, const uint8_t *console, size_t console_size,
                                 const SaveStatePc *pc, uint8_t **out, size_t *out_size)
{
    SaveStateFile *f = calloc(1, sizeof(*f));
    if (!f)
        return SAVESTATE_NO_MEMORY;
    f->id = *id;
    f->time = time;
    f->console = console;
    f->console_size = console_size;
    f->program = pc->screen->program;
    f->hero = pc->engine->hero;
    f->intro_screen = pc->intro->screen;
    f->windows = *pc->windows;
    f->fade = *pc->fade;
    size_t len[SECTIONS], total = HEADER_SIZE;
    for (int s = 0; s < SECTIONS; s++) {
        Io m = { 0 };
        io_section(&m, s, f);
        len[s] = m.pos;
        total += SECTION_OVERHEAD + len[s];
    }
    uint8_t *data = total <= FILE_MAX ? calloc(1, total) : NULL;
    if (!data) {
        free(f);
        return SAVESTATE_NO_MEMORY;
    }
    memcpy(data, MAGIC, sizeof(MAGIC));
    Io io = { data, NULL, total, sizeof(MAGIC), 0 };
    io_bits(&io, SAVESTATE_FORMAT, 4);
    io_bits(&io, SECTIONS, 4);
    io_bits(&io, total, 4);
    for (int s = 0; s < SECTIONS; s++) {
        size_t start = io.pos;
        memcpy(data + io.pos, k_names[s], 4);
        io.pos += 4;
        io_bits(&io, len[s], 4);
        io_section(&io, s, f);
        io_bits(&io, disc_crc32(0, data + start, io.pos - start), 4);
    }
    free(f);
    *out = data;
    *out_size = total;
    return SAVESTATE_OK;
}

static uint32_t get32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

SaveStateResult savestate_decode(const SaveStateId *mine, const uint8_t *data, size_t size, SaveStateFile *f)
{
    memset(f, 0, sizeof(*f));
    if (size < HEADER_SIZE || memcmp(data, MAGIC, sizeof(MAGIC)) != 0)
        return SAVESTATE_DAMAGED;
    if (get32(data + 8) != SAVESTATE_FORMAT)
        return SAVESTATE_OTHER_FORMAT;
    if (get32(data + 12) != SECTIONS || get32(data + 16) != size)
        return SAVESTATE_DAMAGED;
    size_t pos = HEADER_SIZE;
    for (int s = 0; s < SECTIONS; s++) {
        if (size - pos < SECTION_OVERHEAD || memcmp(data + pos, k_names[s], 4) != 0)
            return SAVESTATE_DAMAGED;
        size_t len = get32(data + pos + 4);
        if (len > size - pos - SECTION_OVERHEAD ||
            disc_crc32(0, data + pos, 8 + len) != get32(data + pos + 8 + len))
            return SAVESTATE_DAMAGED;
        Io io = { NULL, data + pos + 8, len, 0, 0 };
        io_section(&io, s, f);
        if (io.bad || io.pos != len)
            return SAVESTATE_DAMAGED;
        pos += SECTION_OVERHEAD + len;
    }
    if (pos != size)
        return SAVESTATE_DAMAGED;
    if (mine) {
        if (!session_edition_same(f->id.edition, mine->edition))
            return SAVESTATE_OTHER_EDITION;
        if (mine->bios_crc != f->id.bios_crc || mine->bios_in_c != f->id.bios_in_c)
            return SAVESTATE_OTHER_BIOS;
        if (mine->toc_crc != f->id.toc_crc || mine->data_crc != f->id.data_crc)
            return SAVESTATE_OTHER_DISC;
    }
    return SAVESTATE_OK;
}

void savestate_apply(const SaveStateFile *f, SaveStatePc *pc)
{
    pc->screen->program = f->program;
    pc->intro->screen = f->intro_screen;
    pc->intro->bios_wait = 0;
    *pc->windows = f->windows;
    *pc->fade = f->fade;
    ys_engine_init(pc->engine);
    pc->engine->hero = f->hero;
    ys_scroll_init(pc->scroll);
    ys_reward_init(pc->reward);
}

/* ---- Files ---- */

void savestate_path(const char *dir, int slot, char *path, size_t size)
{
    snprintf(path, size, "%sslot%d.state", dir, slot);
}

/* The whole file under a temporary name, removed if it cannot be written (e.g. disk full) */
static SaveStateResult write_temporary(const char *tmp, const uint8_t *data, size_t size)
{
    FILE *f = u8_fopen(tmp, "wb");
    if (!f)
        return SAVESTATE_FILE_ERROR;
    size_t n = fwrite(data, 1, size, f);
    if (fclose(f) != 0 || n != size) {
        SDL_RemovePath(tmp);
        return SAVESTATE_FILE_ERROR;
    }
    return SAVESTATE_OK;
}

SaveStateResult savestate_write(const char *dir, int slot, const uint8_t *data, size_t size)
{
    char path[1100], tmp[1110], bak[1110];
    savestate_path(dir, slot, path, sizeof(path));
    snprintf(tmp, sizeof(tmp), "%s.tmp", path);
    snprintf(bak, sizeof(bak), "%s.bak", path);
    if (dir[0])
        SDL_CreateDirectory(dir);
    if (write_temporary(tmp, data, size) != SAVESTATE_OK) /* the slot stays as it was */
        return SAVESTATE_FILE_ERROR;
    if (SDL_GetPathInfo(path, NULL) && !SDL_RenamePath(path, bak)) {
        SDL_RemovePath(tmp);
        return SAVESTATE_FILE_ERROR;
    }
    if (!SDL_RenamePath(tmp, path)) {
        SDL_RenamePath(bak, path); /* the previous one back in its place */
        return SAVESTATE_FILE_ERROR;
    }
    return SAVESTATE_OK;
}

SaveStateResult savestate_write_file(const char *path, const uint8_t *data, size_t size)
{
    char tmp[1110];
    if (snprintf(tmp, sizeof(tmp), "%s.tmp", path) >= (int)sizeof(tmp) ||
        write_temporary(tmp, data, size) != SAVESTATE_OK)
        return SAVESTATE_FILE_ERROR;
    if (!SDL_RenamePath(tmp, path)) {
        SDL_RemovePath(tmp);
        return SAVESTATE_FILE_ERROR;
    }
    return SAVESTATE_OK;
}

SaveStateResult savestate_read(const char *dir, int slot, uint8_t **data, size_t *size)
{
    char path[1100];
    savestate_path(dir, slot, path, sizeof(path));
    return savestate_read_file(path, data, size);
}

SaveStateResult savestate_read_file(const char *path, uint8_t **data, size_t *size)
{
    SDL_PathInfo info;
    if (!SDL_GetPathInfo(path, &info))
        return SAVESTATE_EMPTY;
    if (info.type != SDL_PATHTYPE_FILE || info.size > FILE_MAX)
        return SAVESTATE_DAMAGED;
    FILE *f = u8_fopen(path, "rb");
    if (!f)
        return SAVESTATE_FILE_ERROR;
    size_t want = (size_t)info.size;
    uint8_t *p = malloc(want ? want : 1);
    if (!p) {
        fclose(f);
        return SAVESTATE_NO_MEMORY;
    }
    size_t n = fread(p, 1, want, f);
    fclose(f);
    if (n != want) {
        free(p);
        return SAVESTATE_FILE_ERROR;
    }
    *data = p;
    *size = want;
    return SAVESTATE_OK;
}

const char *savestate_message(SaveStateResult result)
{
    switch (result) {
    case SAVESTATE_OK: return "ok";
    case SAVESTATE_EMPTY: return "the slot is empty";
    case SAVESTATE_FILE_ERROR: return "the file could not be read or written";
    case SAVESTATE_NO_MEMORY: return "out of memory";
    case SAVESTATE_DAMAGED: return "the file is damaged or is not a save state";
    case SAVESTATE_OTHER_FORMAT: return "made by another version of the program (another format)";
    case SAVESTATE_OTHER_EDITION: return "made by another edition of the game";
    case SAVESTATE_OTHER_BIOS: return "made with another System Card (BIOS)";
    case SAVESTATE_OTHER_DISC: return "made with another disc";
    }
    return "?";
}
