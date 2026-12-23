/*
 * Profile of Ys I & II (Japan), PC Engine CD-ROM2 (Phase 3B-2, review_jp/04_phase3b_plan.md): the identity, the BIOS
 * policy and the disc's fingerprint only. Every feature is off (NULL) until its values are confirmed on the Japanese
 * disc (Phase 3C); no value of the USA edition is copied here.
 */
#include "profile/ys_profile.h"

#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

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

/* The intro program (app/ys_intro.c; 06_phase3c_plan.md chapter 19): the script loop, the menu routine and its mask from the
 * disc's code (03, 5.5 signatures); by the run (--ram-access on the boot script) the loop reads the script with LDA ($62)
 * in bank $80 of window 2, and the button routine $48A1 does LDA $3A (lock), LDA $2228, AND $2EBE (mask), SMB0 $24
 * (hurry, bit 0). Screens: 0 = none on this disc (it has no fade of the "from NEC" and logo screens, 03, 5.5) */
static const YsIntroProfile k_intro = {
    .bank = 0x80,
    .script_pc = 0x59B5,
    .script_sig = { 0xB2, 0x62, 0xC9, 0xFF }, /* LDA ($62); CMP #$FF */
    .menu_pc = 0x494C,
    .menu_sig = { 0xA9, 0x08, 0x8D, 0xBE, 0x2E }, /* LDA #$08; STA $2EBE (only RUN counts) */
    .screens = {
        [YS_INTRO_OP_NEC] = { 0, { 0 } },
        [YS_INTRO_OP_LOGO] = { 0, { 0 } },
        /* the only screen fade of the script (--intro-log: $4C59 at frame 657 of the boot script; the copyright notice
         * lights up after it, and the button mask is set 162 frames before, as 160 before the USA copyright) */
        [YS_INTRO_OP_COPYRIGHT] = { 0x4C59, { 0x18, 0x06, 0x00, 0x00, 0x05, 0x00, 0x00, 0xFF, 0x00 } },
    },
    .script = 0x2062,
    .lock = 0x203A,
    .flags = 0x2024,
    .hurry = 1,
    .mask = 0x2EBE,
};

/* Skipping the intro (app/intro_skip.c, app/ys_intro.c; 06_phase3c_plan.md chapter 19). The System Card 3.0 screen waits
 * for RUN in the loop at $01:C8C4 (window 6): LDA $222D (the newly pressed buttons its VSync pad routine $E4D8 writes);
 * CMP #$08 (RUN) (--ram-access before the RUN of the boot script). max_frames: "Skip intro" in YsIandII_JP presses RUN on
 * frames 4, 361 and 491 and stops on the main menu at frame 918 (06 19); with the USA margin (4000 for ~2400): 918 x 5/3 =
 * 1530, up to the hundred */
static const YsIntroSkipProfile k_intro_skip = {
    .max_frames = 1600,
    .bios_wait_bank = 0x01,
    .bios_wait_pc = 0xC8C4,
    .bios_wait_sig = { 0xAD, 0x2D, 0x22, 0xC9, 0x08 }, /* LDA $222D; CMP #$08 */
};

/* RAM read by more than one module (06_phase3c_plan.md 8.6: tools/trace/ram_match.py on the boot script) */
static const YsCommonRam k_common = {
    .walker_actor = 0x2736,
    .exp = 0x2ABB,
    .gold = 0x2C40,
};

/* EXP and GOLD paid when an enemy dies (app/ys_reward.c; 06_phase3c_plan.md chapter 17). PCs, banks and code bytes:
 * 03, 5.7 (the JP disc). The kill rows have their own 12 bytes (the sound routine's address differs in both bytes from
 * the USA disc), no skipped byte. The walker hit: the kill code's own LDX $22 ($2022), and --reward-check on the
 * user's recording (the walker read there is the one whose HP reached 0 in that frame). The Ys II rows are the disc's
 * bytes, not seen running yet (no Ys II recording). */
static const YsRewardHook k_reward_hooks[] = {
    /* LDA #$17 / JSR $5DF4|$5DF9 (sound) / LDX $22 / LDA #$02 / STA $2826,X */
    { 0x78C8, 0x81, YS_REWARD_KILL, 12,
      { 0xA9, 0x17, 0x20, 0xF4, 0x5D, 0xA6, 0x22, 0xA9, 0x02, 0x9D, 0x26, 0x28 }, 0 },
    { 0x7907, 0x81, YS_REWARD_KILL, 12,
      { 0xA9, 0x17, 0x20, 0xF9, 0x5D, 0xA6, 0x22, 0xA9, 0x02, 0x9D, 0x26, 0x28 }, 0 },
    /* STY $2C40 / STA $2C41 / RTS */
    { 0x70B1, 0x82, YS_REWARD_GOLD, 7, { 0x8C, 0x40, 0x2C, 0x8D, 0x41, 0x2C, 0x60 }, 0 },
    { 0x716A, 0x82, YS_REWARD_GOLD, 7, { 0x8C, 0x40, 0x2C, 0x8D, 0x41, 0x2C, 0x60 }, 0 },
    /* STY $2ABB / STX $2ABC / STA $2ABD / RTS */
    { 0x7096, 0x82, YS_REWARD_EXP, 10, { 0x8C, 0xBB, 0x2A, 0x8E, 0xBC, 0x2A, 0x8D, 0xBD, 0x2A, 0x60 }, 0 },
    { 0x714F, 0x82, YS_REWARD_EXP, 10, { 0x8C, 0xBB, 0x2A, 0x8E, 0xBC, 0x2A, 0x8D, 0xBD, 0x2A, 0x60 }, 0 },
};
static const YsRewardProfile k_reward = {
    .hooks = k_reward_hooks,
    .hook_count = COUNT(k_reward_hooks),
    .walker = 0x2022, /* LDX $22 in the kill rows */
};

/* The engine's sprite list (app/ys_engine.c; 06_phase3c_plan.md chapter 15). Routines: 03, 5.1 (the JP code bytes).
 * Characters, camera and the walker accumulator, steps left and next mask: 8.6 (ram_match.py). The walkers' speed,
 * unit, current mask, HP and max HP, and the front cells: the run's data flow (tools/trace/ys_data_flow.c,
 * tools/trace/engine_flow.py on the user's recording games/ys_jp/sessions/session_20261218_161957; chapter 15) */
static const YsEngineProfile k_engine = {
    .bank = 0x80,
    .hooks = {
        /* start of the build: LDA #1 / EOR $2215 */
        [YS_ENGINE_HOOK_START] = { 0x4D55, { 0xA9, 0x01, 0x4D, 0x15, 0x22 } },
        /* a character (X): LDA $2F37,X / BIT #8 */
        [YS_ENGINE_HOOK_ACTOR] = { 0x4DA9, { 0xBD, 0x37, 0x2F, 0x89, 0x08 } },
        /* a piece (line already written): STY $0002 / STA $0003 */
        [YS_ENGINE_HOOK_PIECE] = { 0x4E5D, { 0x8C, 0x02, 0x00, 0x8D, 0x03 } },
        /* end (after ex_sprdma): CLI / RTS */
        [YS_ENGINE_HOOK_END] = { 0x4DA7, { 0x58, 0x60, 0xBD, 0x37, 0x2F } },
    },
    /* Ys I mine light: $86:7133 (window $6000) LDX $769C / LDA $2F77,Y / STA $2F77,X ... */
    .copy_bank = 0x86,
    .copy_pc = 0x7133,
    .copy_sig = { 0xAE, 0x9C, 0x76, 0xB9, 0x77, 0x2F },
    .copy_light = 0x769C,
    /* $7514 in Ys I, $7516 in Ys II (window $6000), with the new number in A: STA $76 / TAY / CLA / STA $2EF7,Y */
    .hero_pc = { 0x7514, 0x7516 },
    .hero_sig = { 0x85, 0x76, 0xA8, 0x62, 0x99, 0xF7, 0x2E },
    .actor_x_lo = 0x2F77,
    .actor_x_hi = 0x2FB7,
    .actor_y_lo = 0x2FF7,
    .actor_y_hi = 0x3037,
    .actor_flags = 0x2F37,
    .actor_pose = 0x2EF7,
    .actor_state = 0x2EB5,
    .camera_x = 0x2C32,
    .camera_y = 0x2C34,
    .walker_vel = 0x2A66,    /* STA $2ADE,X <- LDA $2A66,X | ADC $2ADE,X */
    .walker_acc = 0x2ADE,
    .walker_left = 0x2B3E,
    .walker_mask = 0x2B9E,   /* STA $2B9E,X <- LDA $2BCE,X (the next step's mask becomes the current one) */
    .walker_next = 0x2BCE,
    .walker_hp = 0x2A36,     /* SBC (the damage) to 0, and EXP and GOLD rise in the same frame */
    .walker_hpmax = 0x28E6,  /* STA $2A36,X <- LDA $28E6,X; the enemy bar copies $2A36,X and $28E6,X */
    .unit = 0x2092,          /* STA $2ADE,X <- LDA $2ADE,X | SBC $2092 */
    .front_base = 0x205F,    /* tile - ($5F/$60) ... */
    .front_count = 0x205D,   /* ... compared with $5E (CMP) and $5D (CPY) */
    .front_attr = 0x2052,    /* LDA ($52),Y in the bank TAM got from $2C51 */
    .front_attr_bank = 0x2C51,
    .front_bits = 0x2C54,
    .front_bits_bank = 0x2C56,
};

/* The HUD panel (app/ys_panel.c; 06_phase3c_plan.md chapter 16): what the game writes on it, from the run
 * (tools/trace/ys_panel_flow.c, tools/trace/panel_flow.py on the user's recording; the same method finds the USA
 * profile's values on a USA recording). The numbers: in every frame of the panel, the text row's runs are the decimal
 * digits (tiles from 449) of H.P $2C42, of $2C47, of EXP $2ABB, of $2C49 and of GOLD $2C40 (GOLD, EXP: 8.6); the
 * digits come from the game's text routine ($81:6600 STA $0002 <- LDA $660E,X | ADC $307B: ASCII through a table).
 * The bars: the bar routine's own immediates ($82:74A1: LDA #$FA, #$FB, #$1A | ADC $307B), as the cells show */
static const YsPanelProfile k_panel = {
    .next_level = 0x2C49, /* the run right of EXP's "/" (3 values in the run); 8.6's [C] byte $2C48 is another */
    .hp_max = 0x2C47,     /* the run right of H.P's "/"; the game copies it to the bar ($366C <- $2C47, chapter 15) */
    .tile_blank = 256,
    .tile_label_first = 257,
    .tile_label_last = 265, /* the labels of Ys I (H.P, EXP, GOLD); Ys II's M.P not seen */
    .tile_h = 257,
    .tile_e = 260,
    .tile_g = 262,
    .tile_m = YS_TILE_UNKNOWN, /* M.P: Ys II only, whose program is not confirmed yet (screen.game2_program) */
    .tile_digit_first = 449,
    .tile_digit_last = 460, /* the "/" ends the range, as on the USA disc */
    .tile_slash = 460,
    .tile_bar_side = 282,
    .tile_bar_yellow = 506,
    .tile_bar_red = 507,
};

/* app/ys_dialog.c (Phase 3C-12, review_jp/06_phase3c_plan.md chapter 20): 03, 5.6 [C] (the 26 bytes found on the Japanese
 * disc, at these three places); run: the slow text at the start of Ys I (program $08, $5BCD) in the user's recording
 * session_20261218_161957. The other two programs' places: the disc's bytes only, not seen running */
static const YsDialogProfile k_dialog = {
    .bank = 0x80,
    .test_pc = { 0x5894, 0x5BCD, 0x5BD2 }, /* programs $01 and $52, $08 (Ys I), $30 (Ys II) */
    .sig = { 0xBD, 0xF6, 0x27, 0x18, 0x7D, 0x26, 0x28, 0x9D, 0x26, 0x28, 0xBD, 0xF6, 0x27,
             0xF0, 0x1D, 0xBD, 0x26, 0x28, 0x38, 0xE5, 0x92, 0xB0, 0x12, 0x20, 0x2A, 0x40 },
    .sig_test = 10, /* the LDA $27F6,X before the BEQ */
    .sig_wait = 23, /* the JSR $402A */
    .speed = 0x27F6,
    .on_by_default = 0, /* the user's choice (06, 20.2): the text letter by letter, as the game shows it */
};

/* The launcher's effects, taken by the hidden console (app/launcher_sound.c; 06_phase3c_plan.md chapter 21). Numbers: the
 * PSG driver's requests ($22E1) in the user's recording session_20261218_161957: $13 when the direction buttons move a
 * menu's cursor, $12 when the button confirms or a window opens; $17 = an enemy dies (03_disc_analysis.md 5.7).
 * Frames: ys_trace_jp with System Card 3.0 and no save, --watch-ram 22D1: RUN on the System Card screen, at the copyright
 * and at the goddess (the frames of "Skip intro", chapter 19; main menu at 918), at the menu ("Beginning") and every 40
 * frames through the prologue: the game gives its tables to the driver at frame 2332. max_frames: the USA margin (7000 for
 * ~3705) on 2332 = 4406, up to the hundred. $20E7: the driver's own play function, $02:C142 (LDA $E7; AND #$7F; STA $E7) */
static const YsLauncherSfxProfile k_launcher_sfx = {
    .numbers = { 0x13, 0x12, 0x17 },
    .fixed = { { 4, 10 }, { 361, 367 }, { 491, 497 } },
    .first_pulse = 940,
    .pulse_every = 40,
    .pulse_len = 6,
    .max_frames = 4500,
    .settle = 150,
    .sfx_flags = 0x20E7,
    .sfx_play_mask = 0x7F,
};

/* app/equip.c (Phase 3C-14, review_jp/06_phase3c_plan.md chapter 22): the table of items and its values in both games are
 * the disc's (03, chapter 7 [C]); slots: 06 8.6 [C], and in the user's recording session_20261222_220805 the 1st byte
 * becomes 0 when the 1st sword is equipped, the 2nd when the 1st shield is. adol_pal: the hero's sprite in that run
 * (--equip-check). The ice floors were not seen on this disc: ice_pal UNKNOWN */
static const YsEquipProfile k_equip = {
    .items_bank = 0x82,
    .items = 0x6326,
    .ys1_items = { 0, 5, 10, 15 },
    .ys2_items = { 0, 6, 12, 18 },
    .slots = 0x2C70,
    .adol_pal = 13,
    .ice_pal = YS_PALETTE_UNKNOWN,
};

/* app/menu_font.c (3D, review_jp/06_phase3c_plan.md chapter 23): the tiles are what the game itself writes in the
 * background map in the user's recording session_20261222_220805 (--font-check: INVENTORY, EQUIPMENT... and the H.P
 * numbers with 449-487 in the font's order, 504 on the left of the menu's chosen line); crc: these tiles in VRAM in that
 * run (the same drawings as on the USA disc) */
static const YsMenuFontProfile k_menu_font = {
    .first = 449,
    .arrow = 504,
    .crc = 0xAADA7A4Cu,
};

const YsProfile g_ys_profile = {
    .identity = &k_identity,
    .disc = &k_disc,
    .bios = &k_bios,
    .fade = &k_fade,
    .screen = &k_screen,
    .scroll = &k_scroll,
    .windows = &k_windows,
    .common = &k_common,
    .engine = &k_engine,
    .panel = &k_panel,
    .reward = &k_reward,
    .intro = &k_intro,
    .intro_skip = &k_intro_skip,
    .dialog = &k_dialog,
    .launcher_sfx = &k_launcher_sfx,
    .equip = &k_equip,
    .menu_font = &k_menu_font,
    /* music, trace: NULL (UNKNOWN on the Japanese disc; feature off) */
    .save_states = 1, /* the user's decision (review_jp/07_savestate_design.md, Q68) */
};
