/*
 * Profile of Ys I & II (Japan), PC Engine CD-ROM2 (Phase 3B-2, review_jp/04_phase3b_plan.md): the identity, the BIOS
 * policy and the disc's fingerprint only. Every feature is off (NULL) until its values are confirmed on the Japanese
 * disc (Phase 3C); no value of the USA edition is copied here.
 */
#include "profile/ys_profile.h"

/* Names chosen for this edition (review_jp/01_profile_design.md, P6, P9, P10; 04, 3B-2): English, ASCII */
static const YsIdentity k_identity = {
    .edition_id = "jp",
    .app_id = "YsIandII_JP",
    .ini_name = "YsIandII_JP.ini",
    .window_title = "Ys I & II (Japan)",
    .disc_name = "Ys I & II (Japan)",
    /* Launcher (3B-7, Q7-1): ASCII, the Japanese release only (1989-12-21, the date already in app/launcher.c) */
    .launcher_name = "Ys I & II",
    .launcher_date = "JP 1989",
};

/* Redump format (.cue + 43 .bin), measured on the user's disc with `app_tests --fingerprint <cue>`
 * (review_jp/03_disc_analysis.md, 3.2). No title text: the edition is told by the numbers only. */
static const YsDiscIdentity k_disc = {
    .track_count = 43,
    .toc_crc = 0xD09EEBFBu,
    .data_crc = 0xD47ABAE2u,
    .title = 0,
    .title_sector = 0,
    .game_name = "Ys I & II",
    .version_name = "Ys I & II, Japan",
};

/* The real System Card is required (P1, P12: the kanji font is in it). CRC32 of the user's System Card 3.0
 * (review_jp/03_disc_analysis.md, 8.1); another one gives a warning and still starts (04, Q5). */
static const YsBiosPolicy k_bios = {
    .required = 1,
    .check_crc = 1,
    .crc = 0x6D9A73EFu,
};

/* app/ys_fade.c (Phase 3C-5, review_jp/06_phase3c_plan.md chapter 11): the two code sequences are found on the Japanese disc
 * with the same bytes, count and files (review_jp/03_disc_analysis.md, 5.8 [C]); the offsets inside them follow from the
 * bytes. The caller's bytes and the shown colors' address were checked by the data flow of the run (--fade-log, 06 11.4). */
static const YsFadeProfile k_fade = {
    /* STX zp_lo; STA zp_lo+1; TXA; AND #7; ASL; ASL; ASL; ORA level; TAX; LDA table,X */
    .transform = { 0x86, 0xFFFF, 0x85, 0xFFFF, 0x8A, 0x29, 0x07, 0x0A, 0x0A, 0x0A,
                   0x05, 0xFFFF, 0xAA, 0xBD, 0xFFFF, 0xFFFF },
    .level_at = 11,
    .table_at = 14,
    .family_at = 16,
    .scenes_op = 0x65,
    /* the caller: (LDA zp;) DEY; STA (dest),Y */
    .caller_skip_op = 0xA5,
    .caller_op = { 0x88, 0x91 },
    /* LDA (zp); TAX; AND #7; TAY; LDA table,Y; STA $00; TXA; AND #$38; CMP #$38; BEQ +2; ADC #8 */
    .flash = { 0xB2, 0xFFFF, 0xAA, 0x29, 0x07, 0xA8, 0xB9, 0xFFFF, 0xFFFF, 0x85, 0x00,
               0x8A, 0x29, 0x38, 0xC9, 0x38, 0xF0, 0x02, 0x69, 0x08 },
    .flash_zp_at = 1,
    .colors = 0x3C00,
};

/* app/ys_scroll.c (Phase 3C-7, review_jp/06_phase3c_plan.md chapter 13): hooks of review_jp/03_disc_analysis.md 5.3 [C]
 * (bank $80 of programs $08 and $30); the RAM checked by the data flow of the run (--scroll-log, 06 13.4) */
static const YsScrollProfile k_scroll = {
    .bank = 0x80,
    .hooks = {
        [YS_SCROLL_HOOK_MAP] = { 0x4ADE, { 0x20, 0x58, 0x4A } },
        [YS_SCROLL_HOOK_WRAP] = { 0x4B02, { 0x20, 0x85, 0x4A } },
        [YS_SCROLL_HOOK_LOW] = { 0x4AD5, { 0x20, 0x72, 0x4A } },
    },
    .map_x = 0x2C2E,
    .map_line = 0x2C30,
    .cr = 0x20F3,
    .wrap_flags = 0x2082,
    .wrap_x_zero = 0x40,
};

/* app/ys_windows.c (Phase 3C-7, 06 chapter 13): hooks of 03 5.2 [C] (bank $81: the same PCs and bytes as the USA disc, the
 * masks' address $4F75 in the skipped bytes; bank $82: the layout switch, with the JP JSR $53AE at the end of "back to
 * the split", R2-5); the RAM checked by the data flow of the run (--windows-log, 06 13.4) */
static const YsWindowsProfile k_windows = {
    .bank = 0x81,
    .hooks = {
        [YS_WIN_HOOK_OPENING] = { 0x6031, { 0x20, 0x48, 0x61, 0x20, 0x61 }, 0 },
        [YS_WIN_HOOK_DRAWN] = { 0x6037, { 0x20, 0x75, 0x4F, 0x20, 0x7F }, 6 },
        [YS_WIN_HOOK_OPEN] = { 0x6040, { 0xE6, 0x3E, 0x60, 0xA5, 0x3E }, 0 },
        [YS_WIN_HOOK_CLOSING] = { 0x604D, { 0x20, 0xDE, 0x61, 0xA5, 0x43 }, 0 },
        [YS_WIN_HOOK_RESTORED] = { 0x6057, { 0x20, 0x43, 0x61, 0x20, 0x57 }, 0 },
        [YS_WIN_HOOK_CLOSED] = { 0x605D, { 0x20, 0x75, 0x4F, 0x60, 0xA5 }, 6 },
    },
    .layout_bank = 0x82,
    .one_scroll_pc = { 0x7B0D, 0x7AAC },
    .one_scroll_sig = { 0x17, 0xF5, 0xA9, 0x68, 0x8D, 0x10, 0x22, 0xA9, 0x00, 0x8D, 0x11, 0x22 },
    .split_pc = { 0x7B43, 0x7AE2 },
    .split_sig = { 0xA9, 0x48, 0x8D, 0x10, 0x22, 0xA9, 0x01, 0x8D, 0x11, 0x22, 0x20, 0xAE, 0x53 },
    .count = 0x203E,
    .rect = 0x203F,
    .camera_x = 0x2C36,
    .camera_y = 0x2C38,
    .stack_len = 0x33C5,
    .stack = 0x33C6,
};

/* The disc program running (app/ys_screen.c; 06_phase3c_plan.md, 12.4 and chapter 14): the loader and the 1st call
 * (03, 5.4 signatures); the program numbers by the run ($04 runs the title menu, whose 2nd item picks $01 through the
 * table at $80:489C; $08 from 03, 5.4); the screen geometry of $08 and $01 checked by --screen-log (crop_detect) */
static const YsScreenProfile k_screen = {
    .bank = 0x80,
    .loader_pc = 0x40E7,
    .loader_sig = { 0xDA, 0x20, 0x7E, 0x41 }, /* PHX; JSR $417E */
    .boot_pc = 0x40DC,
    .boot_sig = { 0x20, 0x00, 0x48 }, /* JSR $4800 */
    .intro_program = 0x04,
    .game1_program = 0x08,
    .game2_program = YS_PROGRAM_UNKNOWN, /* $30 (03, 5.4), but its screen geometry not seen yet (chapter 14) */
    .load_program = 0x01,
};

const YsProfile g_ys_profile = {
    .identity = &k_identity,
    .disc = &k_disc,
    .bios = &k_bios,
    .fade = &k_fade,
    .screen = &k_screen,
    .scroll = &k_scroll,
    .windows = &k_windows,
    /* music, reward, intro, dialog, common, engine, panel, equip, menu_font,
     * launcher_sfx, intro_skip, trace: NULL (UNKNOWN on the Japanese disc; feature off) */
};
