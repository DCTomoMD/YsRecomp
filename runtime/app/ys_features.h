/*
 * The PC-side features and the parts of the profile each one reads (review_jp/01_profile_design.md, 4.3). A part
 * left NULL in the linked profile turns its features off: the code asks this table, never which edition it is
 * (tools/check_layers.py, rule 7). Each module also returns early on its own NULL part (the second guard), so a
 * feature that is off reads nothing from the profile even if its setting is on.
 */
#ifndef APP_YS_FEATURES_H
#define APP_YS_FEATURES_H

typedef enum YsFeature {
    YS_FEATURE_SMOOTH_MOTION,    /* smooth_motion (app/motion.c) */
    YS_FEATURE_CROP,             /* crop, hud_background, crop_hud_names (app/crop.c) */
    YS_FEATURE_SMOOTH_FADES,     /* smooth_fades (app/fade.c) */
    YS_FEATURE_EQUIPMENT,        /* visual_equipment (app/equip.c; also needs the generated frames) */
    YS_FEATURE_INSTANT_DIALOG,   /* instant_dialog (app/ys_dialog.c) */
    YS_FEATURE_REWARD_POPUPS,    /* reward_popups (app/ys_reward.c) */
    YS_FEATURE_ENEMY_BARS,       /* enemy_bars (app/battle.c: the engine's sprite list) */
    YS_FEATURE_INTRO_SKIP,       /* intro_to_menu (app/intro_skip.c, app/ys_intro.c) */
    YS_FEATURE_CD_SWITCH_FIX,    /* the old CD track muted when the game switches songs with a fade on (app/ys_music.c) */
    YS_FEATURE_LAUNCHER_SFX,     /* the launcher's sound effects (app/launcher_sound.c) */
    YS_FEATURE_MENU_FONT,        /* the game's font in the options menu (app/menu_font.c) */
    YS_FEATURE_DISC_CHECK,       /* the disc is told apart and accepted (app/disc_id.c) */
    YS_FEATURE_COUNT
} YsFeature;

/* What the PC side does on its own, without an option in the settings or the menu, that also reads parts of the
 * profile (review_jp/04_phase3b_plan.md, B5-6). Off when a part is NULL, like a feature, but not one of the
 * YS_FEATURE_COUNT features (their count, "N of 12", stays the same): reported on its own line. */
typedef enum YsBehaviour {
    YS_BEHAVIOUR_OPENING_MENU_LOCK, /* the options menu does not open during the game's opening (app/ys_screen.c,
                                       ys_screen_in_opening; main.c, g_emu.opening) */
    /* The fixes of the game's image defects that run without an option (main.c, prep_run; review_jp/
     * 05_jp_disabled_features.md, B6-3): each needs what the game's hooks recorded in the frame, so without the part
     * the frame carries nothing and the fix does nothing */
    YS_BEHAVIOUR_TORN_WINDOW_FIX,   /* app/game_fixes.c, fix_torn_window: the game's windows (YsWinFrame) */
    YS_BEHAVIOUR_LATE_SCROLL_FIX,   /* app/game_fixes.c, fix_scroll: the scroll the game wanted (YsScrollFrame) */
    YS_BEHAVIOUR_LATE_FRAME_FIX,    /* app/motion.c, motion_fix_late: the engine's sprite list (YsFrameList) */
    YS_BEHAVIOUR_WINDOW_FRONT_FIX,  /* app/game_fixes.c, fix_window: the game's windows (YsWinFrame) */
    /* Phase 3C-6 (review_jp/06_phase3c_plan.md chapter 12): on the framed game screen (ys_screen_layout), the border
     * and the panel darken with the game's map fade and whiten with its flash, with any crop setting (app/crop.c,
     * crop_frame: darken, whiten; main.c, prep_run). Where the map ends is the crop's geometry (CROP_MAP_X/Y) */
    YS_BEHAVIOUR_BORDER_FADE,       /* app/ys_screen.c, ys_screen_layout: the program running */
    /* Phase 3C-8a (chapter 14): Ys II's gameplay program gets the framed layout (crop, the border fade, the
     * equipment and bars that need the framed screen) only when the profile confirms it (screen.game2_program) */
    YS_BEHAVIOUR_YS2_SCREEN,        /* app/ys_screen.c, ys_screen_layout */
    /* Phase 3C-14 (chapter 22): the visual equipment also on the ice floors (Adol's other palette and the reflection) only
     * when the profile confirms them (equip.ice_pal); otherwise he is as on the console there */
    YS_BEHAVIOUR_EQUIP_ICE,         /* app/equip.c, equip_ice_pose, equip_colors */
    YS_BEHAVIOUR_COUNT
} YsBehaviour;

/* 1 when every part of the profile the feature reads is there */
int ys_feature_available(YsFeature f);
/* Short English name for logs ("smooth motion") */
const char *ys_feature_name(YsFeature f);
/* The first missing part of the profile ("engine"), or NULL when the feature is available */
const char *ys_feature_missing(YsFeature f);
/* The same for a behaviour */
int ys_behaviour_available(YsBehaviour b);
const char *ys_behaviour_name(YsBehaviour b);
const char *ys_behaviour_missing(YsBehaviour b);
/* The features the linked profile cannot run, one line each on stdout, in the order of YsFeature:
 * "profile <edition>: feature '<name>' disabled (<first missing part> UNKNOWN)", then the behaviours it cannot run,
 * "profile <edition>: behaviour '<name>' disabled (<first missing part> UNKNOWN)". Prints nothing when everything is
 * available (the USA edition); returns how many features are off (the behaviours are not counted). */
int ys_profile_report(void);

#endif
