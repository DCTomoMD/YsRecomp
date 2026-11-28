/* The PC-side features and the parts of the profile each one reads: see ys_features.h */
#include "app/ys_features.h"

#include <stddef.h>
#include <stdio.h>

#include "profile/ys_profile.h"

/* The parts in the order they are checked (the first missing one is the one reported) */
typedef enum Part {
    P_DISC, P_MUSIC, P_SCREEN, P_SCROLL, P_REWARD, P_WINDOWS, P_INTRO, P_DIALOG, P_FADE, P_COMMON, P_ENGINE, P_PANEL,
    P_EQUIP, P_MENU_FONT, P_LAUNCHER_SFX, P_INTRO_SKIP, P_COUNT
} Part;

static const char *const k_part_name[P_COUNT] = {
    "disc", "music", "screen", "scroll", "reward", "windows", "intro", "dialog", "fade", "common", "engine", "panel",
    "equip", "menu_font", "launcher_sfx", "intro_skip",
};

static int part_present(Part p)
{
    const YsProfile *y = &g_ys_profile;
    const void *const parts[P_COUNT] = {
        y->disc, y->music, y->screen, y->scroll, y->reward, y->windows, y->intro, y->dialog, y->fade, y->common,
        y->engine, y->panel, y->equip, y->menu_font, y->launcher_sfx, y->intro_skip,
    };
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
    [YS_FEATURE_MENU_MUSIC] = { "menu music", 1, { P_MUSIC } },
    [YS_FEATURE_LAUNCHER_SFX] = { "launcher sound effects", 1, { P_LAUNCHER_SFX } },
    [YS_FEATURE_MENU_FONT] = { "game font in the menu", 1, { P_MENU_FONT } },
    [YS_FEATURE_DISC_CHECK] = { "disc check", 1, { P_DISC } },
};

const char *ys_feature_missing(YsFeature f)
{
    if ((unsigned)f >= YS_FEATURE_COUNT)
        return "feature";
    const FeatureParts *fp = &k_features[f];
    for (int i = 0; i < fp->n; i++)
        if (!part_present(fp->part[i]))
            return k_part_name[fp->part[i]];
    return NULL;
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
    fflush(stdout);
    return off;
}
