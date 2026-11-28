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

/* 1 when every part of the profile the feature reads is there */
int ys_feature_available(YsFeature f);
/* Short English name for logs ("smooth motion") */
const char *ys_feature_name(YsFeature f);
/* The first missing part of the profile ("engine"), or NULL when the feature is available */
const char *ys_feature_missing(YsFeature f);
/* The features the linked profile cannot run, one line each on stdout, in the order of YsFeature:
 * "profile <edition>: feature '<name>' disabled (<first missing part> UNKNOWN)". Prints nothing when every feature
 * is available (the USA edition); returns how many are off. */
int ys_profile_report(void);

#endif
