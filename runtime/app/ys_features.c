/* The PC-side features and the parts of the profile each one reads: see ys_features.h */
#include "app/ys_features.h"

#include <stddef.h>
#include <stdio.h>

#include "profile/ys_profile.h"

/* The parts in the order they are checked (the first missing one is the one reported) */
typedef enum Part {
    P_DISC, P_MUSIC, P_SCREEN, P_SCROLL, P_REWARD, P_WINDOWS, P_INTRO, P_DIALOG, P_FADE, P_COMMON, P_ENGINE, P_PANEL,
    P_EQUIP, P_MENU_FONT, P_LAUNCHER_SFX, P_INTRO_SKIP,
    P_SCREEN_GAME2, /* not a part: the screen part's Ys II program (YS_PROGRAM_UNKNOWN: not confirmed), Phase 3C-8a */
    P_EQUIP_ICE,    /* not a part: the equip part's ice palette (YS_PALETTE_UNKNOWN: not confirmed), Phase 3C-14 */
    P_COUNT
} Part;

static const char *const k_part_name[P_COUNT] = {
    "disc", "music", "screen", "scroll", "reward", "windows", "intro", "dialog", "fade", "common", "engine", "panel",
    "equip", "menu_font", "launcher_sfx", "intro_skip", "screen.game2_program",
    "equip.ice_pal",
};

static int part_present(Part p)
{
    const YsProfile *y = &g_ys_profile;
    const void *const parts[P_COUNT] = {
        y->disc, y->music, y->screen, y->scroll, y->reward, y->windows, y->intro, y->dialog, y->fade, y->common,
        y->engine, y->panel, y->equip, y->menu_font, y->launcher_sfx, y->intro_skip, y->screen,
        y->equip,
    };
    if (p == P_SCREEN_GAME2)
        return y->screen && y->screen->game2_program != YS_PROGRAM_UNKNOWN;
    if (p == P_EQUIP_ICE)
        return y->equip && y->equip->ice_pal != YS_PALETTE_UNKNOWN;
    return parts[p] != NULL;
}

#define PARTS_MAX 6
typedef struct FeatureParts {
    const char *name;
    int n;
    Part part[PARTS_MAX];
} FeatureParts;

/* review_jp/01_profile_design.md, 4.3, with what each module reads (the hooks in main.c's app_instruction_hook and
 * the frame's readers): the sprite list is the engine's (engine, common), the HUD and the bars the panel's */
static const FeatureParts k_features[YS_FEATURE_COUNT] = {
    [YS_FEATURE_SMOOTH_MOTION] = { "smooth motion", 5, { P_ENGINE, P_COMMON, P_WINDOWS, P_SCROLL, P_SCREEN } },
    [YS_FEATURE_CROP] = { "crop", 3, { P_SCREEN, P_PANEL, P_WINDOWS } },
    [YS_FEATURE_SMOOTH_FADES] = { "smooth fades", 1, { P_FADE } },
    [YS_FEATURE_EQUIPMENT] = { "visual equipment", 1, { P_EQUIP } },
    [YS_FEATURE_INSTANT_DIALOG] = { "instant dialog", 1, { P_DIALOG } },
    [YS_FEATURE_REWARD_POPUPS] = { "reward popups", 5, { P_REWARD, P_COMMON, P_ENGINE, P_PANEL, P_WINDOWS } },
    [YS_FEATURE_ENEMY_BARS] = { "enemy bars", 4, { P_ENGINE, P_COMMON, P_PANEL, P_WINDOWS } },
    [YS_FEATURE_INTRO_SKIP] = { "intro skip", 3, { P_INTRO, P_INTRO_SKIP, P_SCREEN } },
    [YS_FEATURE_CD_SWITCH_FIX] = { "CD track switch fix", 1, { P_MUSIC } },
    [YS_FEATURE_LAUNCHER_SFX] = { "launcher sound effects", 1, { P_LAUNCHER_SFX } },
    [YS_FEATURE_MENU_FONT] = { "game font in the menu", 1, { P_MENU_FONT } },
    [YS_FEATURE_DISC_CHECK] = { "disc check", 1, { P_DISC } },
};

/* B5-6: ys_screen_in_opening reads the screen part (the intro program) and needs intro_skip (the intro's last frame).
 * B6-3: the image fixes read what the hooks put in the frame: the windows (app/ys_windows.c), the scroll
 * (app/ys_scroll.c) and the engine's sprite list (app/ys_engine.c, which needs engine and common).
 * 3C-6: the border's fade and flash need the framed screen, which comes from the program running (the screen part).
 * 3C-8a: the screen part can leave the Ys II program unconfirmed (its geometry not seen).
 * 3C-14: the equip part can leave the ice palette unconfirmed (the ice floors not seen) */
static const FeatureParts k_behaviours[YS_BEHAVIOUR_COUNT] = {
    [YS_BEHAVIOUR_OPENING_MENU_LOCK] = { "options menu closed during the opening", 2, { P_SCREEN, P_INTRO_SKIP } },
    [YS_BEHAVIOUR_TORN_WINDOW_FIX] = { "torn window fix", 1, { P_WINDOWS } },
    [YS_BEHAVIOUR_LATE_SCROLL_FIX] = { "late scroll split fix", 1, { P_SCROLL } },
    [YS_BEHAVIOUR_LATE_FRAME_FIX] = { "late frame fix", 2, { P_ENGINE, P_COMMON } },
    [YS_BEHAVIOUR_WINDOW_FRONT_FIX] = { "item window in front of the portrait", 1, { P_WINDOWS } },
    [YS_BEHAVIOUR_BORDER_FADE] = { "border and panel follow the map fade", 1, { P_SCREEN } },
    [YS_BEHAVIOUR_YS2_SCREEN] = { "Ys II framed screen", 2, { P_SCREEN, P_SCREEN_GAME2 } },
    [YS_BEHAVIOUR_EQUIP_ICE] = { "equipment on the ice", 2, { P_EQUIP, P_EQUIP_ICE } },
};

static const char *first_missing(const FeatureParts *fp)
{
    for (int i = 0; i < fp->n; i++)
        if (!part_present(fp->part[i]))
            return k_part_name[fp->part[i]];
    return NULL;
}

const char *ys_feature_missing(YsFeature f)
{
    if ((unsigned)f >= YS_FEATURE_COUNT)
        return "feature";
    return first_missing(&k_features[f]);
}

const char *ys_behaviour_missing(YsBehaviour b)
{
    if ((unsigned)b >= YS_BEHAVIOUR_COUNT)
        return "behaviour";
    return first_missing(&k_behaviours[b]);
}

int ys_behaviour_available(YsBehaviour b)
{
    return ys_behaviour_missing(b) == NULL;
}

const char *ys_behaviour_name(YsBehaviour b)
{
    return (unsigned)b < YS_BEHAVIOUR_COUNT ? k_behaviours[b].name : "?";
}

int ys_feature_available(YsFeature f)
{
    return ys_feature_missing(f) == NULL;
}

const char *ys_feature_name(YsFeature f)
{
    return (unsigned)f < YS_FEATURE_COUNT ? k_features[f].name : "?";
}

int ys_profile_report(void)
{
    int off = 0;
    for (int f = 0; f < YS_FEATURE_COUNT; f++) {
        const char *missing = ys_feature_missing((YsFeature)f);
        if (!missing)
            continue;
        printf("profile %s: feature '%s' disabled (%s UNKNOWN)\n", g_ys_profile.identity->edition_id,
               ys_feature_name((YsFeature)f), missing);
        off++;
    }
    for (int b = 0; b < YS_BEHAVIOUR_COUNT; b++) {
        const char *missing = ys_behaviour_missing((YsBehaviour)b);
        if (missing)
            printf("profile %s: behaviour '%s' disabled (%s UNKNOWN)\n", g_ys_profile.identity->edition_id,
                   ys_behaviour_name((YsBehaviour)b), missing);
    }
    fflush(stdout);
    return off;
}
