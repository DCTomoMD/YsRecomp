/* --font-check: see ys_font_check.h */
#include "ys_font_check.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app/menu_font.h"
#include "profile/ys_profile.h"

#define MAX_WORDS 256
#define MAX_LEN 24
#define SHIFT_MAX 1000 /* the tiles read stay inside VRAM (2048 tiles) */

typedef struct Word {
    char s[MAX_LEN];
    long first, first_arrow; /* frames; first_arrow -1 = never with the arrow on its left */
} Word;

static int g_on, g_shift;
static long g_first = -1, g_with, g_without, g_first_without = -1;
static Word g_words[MAX_WORDS];
static int g_word_count, g_words_lost;

/* The character of a map cell in the order of the font, or 0 */
static char cell_char(uint16_t cell)
{
    static const char k_order[] = "0123456789:/ABC DEFGHIJKLMNOPQRSTUVWXYZ"; /* the space = the solid tile */
    int k = (cell & 0x0FFF) - (MENU_FONT_FIRST + g_shift);
    return k >= 0 && k < MENU_FONT_TILES && k_order[k] != ' ' ? k_order[k] : 0;
}

static void add_word(const char *s, int arrow, long frame)
{
    int i = 0;
    while (i < g_word_count && strcmp(g_words[i].s, s) != 0)
        i++;
    if (i == g_word_count) {
        if (g_word_count == MAX_WORDS) {
            g_words_lost++;
            return;
        }
        Word *w = &g_words[g_word_count++];
        snprintf(w->s, sizeof(w->s), "%s", s);
        w->first = frame;
        w->first_arrow = -1;
    }
    if (arrow && g_words[i].first_arrow < 0)
        g_words[i].first_arrow = frame;
}

/* Words of letters and N/N numbers; the HUD's plain numbers change all the time and say nothing more */
static int worth(const char *s)
{
    int letters = 0, digits = 0, slash = 0;
    for (; *s; s++) {
        letters += *s >= 'A' && *s <= 'Z';
        digits += *s >= '0' && *s <= '9';
        slash += *s == '/';
    }
    return (letters >= 4 && !digits && !slash) || (digits >= 2 && slash == 1 && !letters);
}

static void read_map(const Vdc *vdc, long frame)
{
    static const int k_width[4] = { 32, 64, 128, 128 };
    int mwr = vdc->reg[9], w = k_width[mwr >> 4 & 3], h = mwr & 0x40 ? 64 : 32;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w;) {
            char s[MAX_LEN];
            int n = 0, x0 = x;
            char c;
            while (x < w && n < MAX_LEN - 1 && (c = cell_char(vdc->vram[y * w + x])) != 0) {
                s[n++] = c;
                x++;
            }
            s[n] = 0;
            if (!n)
                x++;
            else if (worth(s))
                add_word(s, x0 > 0 && (vdc->vram[y * w + x0 - 1] & 0x0FFF) == MENU_FONT_ARROW + g_shift, frame);
        }
}

int ys_font_check_arg(int argc, char **argv, int *i)
{
    if (strcmp(argv[*i], "--font-check-shift") == 0 && *i + 1 < argc) {
        g_shift = atoi(argv[++*i]);
        if (g_shift < 1 || g_shift > SHIFT_MAX) {
            printf("--font-check-shift: 1 to %d\n", SHIFT_MAX);
            exit(1);
        }
        g_on = 1;
        return 1;
    }
    if (strcmp(argv[*i], "--font-check") != 0)
        return 0;
    g_on = 1;
    return 1;
}

int ys_font_check_setup(TraceRun *r)
{
    (void)r;
    if (!g_on)
        return 0;
    if (!g_ys_profile.menu_font) {
        printf("--font-check: the profile has no menu_font part\n");
        return 1;
    }
    printf("font check: tiles %d-%d and %d\n", MENU_FONT_FIRST + g_shift, MENU_FONT_FIRST + g_shift + MENU_FONT_TILES - 1,
           MENU_FONT_ARROW + g_shift);
    return 0;
}

void ys_font_check_frame(TraceRun *r, long frame)
{
    if (!g_on)
        return;
    if (menu_font_capture(&r->pce->vdc.vram[g_shift * 16])) {
        if (g_first < 0)
            g_first = frame;
        g_with++;
        read_map(&r->pce->vdc, frame);
    } else if (g_first >= 0) {
        g_without++;
        if (g_first_without < 0)
            g_first_without = frame;
    }
}

void ys_font_check_done(void)
{
    if (!g_on)
        return;
    for (int i = 0; i < g_word_count; i++)
        printf("font check: word %s at frame %ld, with the arrow at %ld\n", g_words[i].s, g_words[i].first,
               g_words[i].first_arrow);
    printf("font check: font in VRAM from frame %ld, %ld frames with it, %ld without it after (1st: %ld); %d words, "
           "%d not kept\n", g_first, g_with, g_without, g_first_without, g_word_count, g_words_lost);
}
