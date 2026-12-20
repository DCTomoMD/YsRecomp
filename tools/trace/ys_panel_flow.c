/*
 * --panel-flow FILE: see ys_panel_flow.h (Phase 3C-8c). Reads no profile.
 *
 * The file (text; <code> = physical bank of the code and CPU address, "81:765E", as in --data-flow):
 *   F <frame> <row 0> | <row 2> | <row 4> | <ram>   the panel when its cells or the RAM changed: each row is the 40 map
 *                                                   words (hex, palette << 12 | tile); <ram> the bytes of the
 *                                                   --panel-flow-ram ranges in order (hex, 2 digits each)
 *   F <frame> -                                     the panel is not on whole map cells (as app/ys_panel.c: nothing read)
 *   W <code> <low> <row> <col0>-<col1> <count> <values>
 *                                                   VRAM words the instruction <code> wrote in the panel's row <row>
 *                                                   (0-5), columns col0..col1: <low> is the instruction that stored the
 *                                                   low byte (VDC $0002: ST1, STA/STX/STY abs, abs,X, abs,Y, or a block
 *                                                   transfer; "-" if none since the last word); <values> the different
 *                                                   words written, "word:count" (the first VALUES of them, "..." if more)
 *   D <count>                                       VRAM words written in the panel by DMA (no instruction)
 * Panel cells: as app/ys_panel.c (map line $2212 + 1 + YS_IMG_PANEL_Y - YS_SCROLL_LOW_ROW, column $220E, the map size from
 * the MWR) at the moment of the write.
 */
#include "ys_panel_flow.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app/ys_scroll.h"
#include "profile/ys_profile.h"
#include "util/u8file.h"
#include "ys_ram_opcodes.h"

#define ROWS 6
#define COLS 40
#define MAX_W 512
#define VALUES 24
#define MAX_RANGES 8

typedef struct WEntry {
    uint32_t code, low; /* bank << 16 | pc, + 1 (low 0 = none) */
    int row, c0, c1;
    long count;
    int nval, more;
    uint16_t val[VALUES];
    long vcount[VALUES];
} WEntry;

static const char *g_path;
static FILE *g_out;
static Pce *g_main;
static void (*g_prev)(Pce *pce, int after);
static void (*g_prev_write)(void *ctx, uint16_t addr, uint16_t value, int dma);
static void *g_prev_write_ctx;
static uint32_t g_cur, g_low; /* the instruction running; the last store of the VDC data low byte */
static WEntry g_w[MAX_W];
static int g_nw, g_full;
static long g_dma;
static uint16_t g_lo[MAX_RANGES], g_hi[MAX_RANGES];
static int g_nranges;
static char *g_last;
static size_t g_line_size;

static uint8_t rd_cpu(Pce *pce, uint16_t a)
{
    uint32_t p = huc6280_phys(&pce->cpu, a);
    return (p >> 13) == 0xFF ? 0 : pce_bus_read(pce, p); /* the I/O bank: reading it is not free of side effects */
}

/* The panel's first map cell and the map size, as app/ys_panel.c; 0 = not on whole cells */
static int panel_at(const Pce *pce, int *row0, int *col0, int *bw, int *bh)
{
    const uint8_t *ram = pce->ram;
    int bxr = (ram[0x020E] | ram[0x020F] << 8) & 0x3FF, byr = (ram[0x0212] | ram[0x0213] << 8) & 0x1FF;
    int mwr = pce->vdc.reg[9];
    static const int k_bat_w[4] = { 32, 64, 128, 128 };
    *bw = k_bat_w[(mwr >> 4) & 3];
    *bh = mwr & 0x40 ? 64 : 32;
    int line = byr + 1 + (YS_IMG_PANEL_Y - YS_SCROLL_LOW_ROW);
    if ((line & 7) || (bxr & 7))
        return 0;
    *row0 = line / 8;
    *col0 = bxr / 8;
    return 1;
}

static int is_vdc_low(const Pce *pce, uint16_t a)
{
    return a < 0x2000 && pce->cpu.mpr[0] == 0xFF && (a & 0x1FFF) < 0x400 && (a & 3) == 2;
}

static void on_instruction(Pce *pce, int after)
{
    if (g_prev)
        g_prev(pce, after);
    if (after || pce != g_main)
        return;
    HuC6280 *c = &pce->cpu;
    uint16_t pc = c->pc;
    g_cur = ((uint32_t)c->mpr[pc >> 13] << 16 | pc) + 1;
    uint8_t op = rd_cpu(pce, pc);
    int mode = k_ram_opcodes[op].mode;
    uint16_t w1 = (uint16_t)(rd_cpu(pce, (uint16_t)(pc + 1)) | rd_cpu(pce, (uint16_t)(pc + 2)) << 8);
    if (op == 0x13) /* ST1 */
        g_low = g_cur;
    else if (k_ram_opcodes[op].kind == RK_WR && (mode == RM_ABS || mode == RM_ABSX || mode == RM_ABSY)) {
        uint16_t a = (uint16_t)(w1 + (mode == RM_ABSX ? c->x : mode == RM_ABSY ? c->y : 0));
        if (is_vdc_low(pce, a))
            g_low = g_cur;
    } else if (mode == RM_BLOCK) {
        uint16_t dst = (uint16_t)(rd_cpu(pce, (uint16_t)(pc + 3)) | rd_cpu(pce, (uint16_t)(pc + 4)) << 8);
        if (dst < 0x2000 && pce->cpu.mpr[0] == 0xFF && (dst & 0x1FFF) < 0x400)
            g_low = g_cur;
    }
}

static void on_write(void *ctx, uint16_t addr, uint16_t value, int dma)
{
    (void)ctx;
    if (g_prev_write)
        g_prev_write(g_prev_write_ctx, addr, value, dma);
    int row0, col0, bw, bh;
    if (!panel_at(g_main, &row0, &col0, &bw, &bh) || addr >= bw * bh)
        return;
    int row = ((int)(addr / bw) - row0 + bh) % bh, col = ((int)(addr % bw) - col0 + bw) % bw;
    if (row >= ROWS || col >= COLS)
        return;
    if (dma) {
        g_dma++;
        return;
    }
    uint32_t low = g_low;
    g_low = 0;
    WEntry *e = NULL;
    for (int i = 0; i < g_nw && !e; i++)
        if (g_w[i].code == g_cur && g_w[i].low == low && g_w[i].row == row)
            e = &g_w[i];
    if (!e) {
        if (g_nw == MAX_W) {
            g_full = 1;
            return;
        }
        e = &g_w[g_nw++];
        memset(e, 0, sizeof(*e));
        e->code = g_cur;
        e->low = low;
        e->row = row;
        e->c0 = e->c1 = col;
    }
    e->count++;
    e->c0 = col < e->c0 ? col : e->c0;
    e->c1 = col > e->c1 ? col : e->c1;
    for (int k = 0; k < e->nval; k++)
        if (e->val[k] == value) {
            e->vcount[k]++;
            return;
        }
    if (e->nval < VALUES) {
        e->val[e->nval] = value;
        e->vcount[e->nval++] = 1;
    } else
        e->more = 1;
}

int ys_panel_flow_arg(int argc, char **argv, int *i)
{
    if (strcmp(argv[*i], "--panel-flow") == 0) {
        if (*i + 1 >= argc) {
            printf("--panel-flow needs a file\n");
            return -1;
        }
        g_path = argv[++*i];
        return 1;
    }
    if (strcmp(argv[*i], "--panel-flow-ram") == 0) {
        if (*i + 1 >= argc) {
            printf("--panel-flow-ram needs ranges\n");
            return -1;
        }
        const char *s = argv[++*i];
        while (*s) {
            char *end, *end2;
            unsigned long a = strtoul(s, &end, 16), b = a;
            if (*end == '-')
                b = strtoul(end + 1, &end2, 16), end = end2;
            if (end == s || a < 0x2000 || b > 0x3FFF || b < a || g_nranges == MAX_RANGES || (*end && *end != ',')) {
                printf("--panel-flow-ram: bad ranges %s (hex A-B in $2000-$3FFF, at most %d)\n", argv[*i], MAX_RANGES);
                return -1;
            }
            g_lo[g_nranges] = (uint16_t)a;
            g_hi[g_nranges++] = (uint16_t)b;
            s = *end == ',' ? end + 1 : end;
        }
        return 1;
    }
    return 0;
}

int ys_panel_flow_setup(TraceRun *r)
{
    if (!g_path) {
        if (g_nranges) {
            printf("--panel-flow-ram needs --panel-flow\n");
            return 1;
        }
        return 0;
    }
    if (r->lockstep) {
        printf("--panel-flow does not work together with --lockstep\n");
        return 1;
    }
    g_out = u8_fopen(g_path, "w");
    if (!g_out) {
        printf("panel-flow: could not write %s\n", g_path);
        return 1;
    }
    size_t nram = 0;
    for (int k = 0; k < g_nranges; k++)
        nram += (size_t)(g_hi[k] - g_lo[k] + 1);
    g_line_size = 3 * (COLS * 5 + 3) + 2 * nram + 16;
    g_last = calloc(2, g_line_size);
    if (!g_last) {
        printf("panel-flow: out of memory\n");
        return 1;
    }
    g_main = r->pce;
    g_prev = r->pce->on_instruction;
    r->pce->on_instruction = on_instruction;
    g_prev_write = r->pce->vdc.write_hook;
    g_prev_write_ctx = r->pce->vdc.write_hook_ctx;
    r->pce->vdc.write_hook = on_write;
    r->pce->vdc.write_hook_ctx = NULL;
    return 0;
}

void ys_panel_flow_frame(TraceRun *r, long frame)
{
    if (!g_out)
        return;
    const Pce *pce = r->pce;
    char *line = g_last + g_line_size, *p = line;
    int row0, col0, bw, bh;
    if (!panel_at(pce, &row0, &col0, &bw, &bh))
        p += sprintf(p, "-");
    else {
        for (int r2 = 0; r2 < ROWS; r2 += 2) {
            for (int c = 0; c < COLS; c++)
                p += sprintf(p, "%s%04X", c ? " " : "", pce->vdc.vram[((row0 + r2) % bh) * bw + (col0 + c) % bw]);
            p += sprintf(p, " | ");
        }
        for (int k = 0; k < g_nranges; k++)
            for (int a = g_lo[k]; a <= g_hi[k]; a++)
                p += sprintf(p, "%02X", pce->ram[a - 0x2000]);
    }
    if (strcmp(line, g_last) != 0) {
        fprintf(g_out, "F %ld %s\n", frame, line);
        memcpy(g_last, line, g_line_size);
    }
}

int ys_panel_flow_done(void)
{
    if (!g_out)
        return 0;
    for (int i = 0; i < g_nw; i++) {
        const WEntry *e = &g_w[i];
        fprintf(g_out, "W %02X:%04X ", (e->code - 1) >> 16, (e->code - 1) & 0xFFFF);
        if (e->low)
            fprintf(g_out, "%02X:%04X", (e->low - 1) >> 16, (e->low - 1) & 0xFFFF);
        else
            fprintf(g_out, "-");
        fprintf(g_out, " %d %d-%d %ld", e->row, e->c0, e->c1, e->count);
        for (int k = 0; k < e->nval; k++)
            fprintf(g_out, " %04X:%ld", e->val[k], e->vcount[k]);
        fprintf(g_out, "%s\n", e->more ? " ..." : "");
    }
    fprintf(g_out, "D %ld\n", g_dma);
    int bad = ferror(g_out) != 0;
    bad |= fclose(g_out) != 0;
    g_out = NULL;
    if (bad || g_full) {
        printf("panel-flow: %s\n", bad ? "could not write the file" : "too many writers (MAX_W)");
        return 1;
    }
    printf("panel-flow: %d writers\n", g_nw);
    return 0;
}
