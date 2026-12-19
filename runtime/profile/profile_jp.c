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

const YsProfile g_ys_profile = {
    .identity = &k_identity,
    .disc = &k_disc,
    .bios = &k_bios,
    .fade = &k_fade,
    /* music, screen, scroll, reward, windows, intro, dialog, common, engine, panel, equip, menu_font,
     * launcher_sfx, intro_skip, trace: NULL (UNKNOWN on the Japanese disc; feature off) */
};
