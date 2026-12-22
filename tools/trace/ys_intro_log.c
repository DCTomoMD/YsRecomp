/* --intro-log: see ys_intro_log.h (Phase 3C-11) */
#include "ys_intro_log.h"

#include <stdio.h>
#include <string.h>

#include "app/ys_intro.h"
#include "app/ys_screen.h"
#include "profile/ys_profile.h"

#define RAM(p, a) ((p)->ram[(a) - 0x2000])
#define MAX_FADES 16

/* A screen fade of the intro script (docs/ys_notes.md, "Intro"): byte 7 is the screen's own value */
static const uint8_t k_fade[9] = { 0x18, 0x06, 0x00, 0x00, 0x05, 0x00, 0x00, 0x00, 0x00 };
#define FADE_ANY 7

static const char *const k_screen_name[] = { "loading", "nec", "logo", "copyright", "menu" };

static int g_on;
static Pce *g_main;
static void (*g_prev)(Pce *pce, int after);
static YsScreen g_screen;
static YsIntro g_intro;
static long g_frame; /* the frame being run (the next one ys_intro_log_frame gets) */

static struct {
    uint16_t addr;
    uint8_t value;
    long frame;
} g_fades[MAX_FADES];
static int g_nfades, g_fades_overflow;

static IntroScreen g_last_screen = INTRO_SCREEN_LOADING;
static long g_screen_frame[INTRO_SCREEN_MENU + 1];
static int g_last_mask = -1, g_last_accepted = -1;
static long g_first_program = -1, g_first_accepted = -1, g_mask_changes, g_accepted_changes;

static uint8_t code_byte(Pce *pce, uint16_t a)
{
    return pce_bus_read(pce, (uint32_t)pce->cpu.mpr[a >> 13] * 0x2000 + (a & 0x1FFF));
}

/* The script loop about to run the operation at the script pointer: note it if it is a screen fade */
static void script_op(Pce *pce)
{
    const YsIntroProfile *p = g_ys_profile.intro;
    uint16_t op = (uint16_t)(RAM(pce, p->script) | RAM(pce, p->script + 1) << 8);
    for (int k = 0; k < (int)sizeof(k_fade); k++)
        if (k != FADE_ANY && code_byte(pce, (uint16_t)(op + k)) != k_fade[k])
            return;
    for (int i = 0; i < g_nfades; i++)
        if (g_fades[i].addr == op)
            return;
    if (g_nfades == MAX_FADES) {
        g_fades_overflow = 1;
        return;
    }
    uint8_t v = code_byte(pce, (uint16_t)(op + FADE_ANY));
    g_fades[g_nfades].addr = op;
    g_fades[g_nfades].value = v;
    g_fades[g_nfades].frame = g_frame;
    g_nfades++;
    printf("intro-log: frame %ld script screen fade at $%04X (%02X)\n", g_frame, op, v);
}

static void on_instruction(Pce *pce, int after)
{
    if (g_prev)
        g_prev(pce, after);
    if (after || pce != g_main)
        return;
    ys_screen_hook(&g_screen, pce);
    ys_intro_hook(&g_intro, pce, g_screen.program);
    const YsIntroProfile *p = g_ys_profile.intro;
    if (p && g_ys_profile.screen && pce->cpu.pc == p->script_pc && pce->cpu.mpr[2] == p->bank &&
        g_screen.program == g_ys_profile.screen->intro_program)
        script_op(pce);
}

int ys_intro_log_arg(int argc, char **argv, int *i)
{
    (void)argc;
    if (strcmp(argv[*i], "--intro-log") != 0)
        return 0;
    g_on = 1;
    return 1;
}

int ys_intro_log_setup(TraceRun *r)
{
    if (!g_on)
        return 0;
    if (!g_ys_profile.intro || !g_ys_profile.screen)
        printf("intro-log: the profile has no intro or screen part: nothing is recognized\n");
    ys_screen_init(&g_screen);
    ys_intro_init(&g_intro);
    for (int s = 0; s <= INTRO_SCREEN_MENU; s++)
        g_screen_frame[s] = -1;
    g_screen_frame[INTRO_SCREEN_LOADING] = 0;
    g_main = r->pce;
    g_prev = r->pce->on_instruction;
    r->pce->on_instruction = on_instruction;
    return 0;
}

void ys_intro_log_frame(TraceRun *r, long frame)
{
    if (!g_on)
        return;
    const Pce *pce = r->pce;
    if (g_first_program < 0 && g_screen.program != -1) {
        g_first_program = frame;
        printf("intro-log: frame %ld first disc program $%02X\n", frame, g_screen.program);
    }
    if (g_intro.screen != g_last_screen) {
        g_last_screen = g_intro.screen;
        g_screen_frame[g_last_screen] = frame;
        printf("intro-log: frame %ld screen %s\n", frame, k_screen_name[g_last_screen]);
    }
    const YsIntroProfile *p = g_ys_profile.intro;
    if (p && g_ys_profile.screen && g_screen.program == g_ys_profile.screen->intro_program) {
        int mask = RAM(pce, p->mask);
        if (mask != g_last_mask) {
            g_last_mask = mask;
            g_mask_changes++;
            printf("intro-log: frame %ld mask $%02X\n", frame, mask);
        }
        int acc = ys_intro_run_accepted(pce, g_screen.program);
        if (acc != g_last_accepted) {
            g_last_accepted = acc;
            g_accepted_changes++;
            if (acc && g_first_accepted < 0)
                g_first_accepted = frame;
            printf("intro-log: frame %ld RUN %s\n", frame, acc ? "accepted" : "not accepted");
        }
    }
    g_frame = frame + 1;
}

void ys_intro_log_done(void)
{
    if (!g_on)
        return;
    printf("intro-log: screen fades %d%s:", g_nfades, g_fades_overflow ? " (more not kept)" : "");
    for (int i = 0; i < g_nfades; i++)
        printf(" $%04X(%02X)@%ld", g_fades[i].addr, g_fades[i].value, g_fades[i].frame);
    printf("\nintro-log: first program %ld, nec %ld, logo %ld, copyright %ld, menu %ld, RUN first accepted %ld, mask "
           "changes %ld\n",
           g_first_program, g_screen_frame[INTRO_SCREEN_NEC], g_screen_frame[INTRO_SCREEN_LOGO],
           g_screen_frame[INTRO_SCREEN_COPYRIGHT], g_screen_frame[INTRO_SCREEN_MENU], g_first_accepted, g_mask_changes);
}
