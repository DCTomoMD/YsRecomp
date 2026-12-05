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
    YS_FEATURE_MENU_MUSIC,       /* the music under the options menu (app/ys_music.c) */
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
