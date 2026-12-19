/* The game's fades in the trace tools: see ys_fade_log.h (Phase 3C-5) */
#include "ys_fade_log.h"

#include <stdio.h>
#include <string.h>

#include "app/ys_fade.h"
#include "cd/cdrom.h"
#include "profile/ys_profile.h"

#define STA_IND_Y 0x91 /* STA (zp),Y (HuC6280) */
#define REQ 0x21F      /* System Card work area: color request, then the two pointers and block counts */
#define PTR 0x220
#define MAX_PTRS 8

static int g_on;
static Pce *g_main;                          /* the run's console (not the lockstep reference) */
static void (*g_prev)(Pce *pce, int after); /* the hook installed before this one */
static YsFade g_fade;
static YsFadeFrame g_frame;

/* 1. writes of the callers */
static int g_sta_pending;
static uint16_t g_sta_pc;
static long g_entries, g_other_caller, g_writes, g_writes_in, g_writes_odd;
static uint16_t g_wmin = 0xFFFF, g_wmax;

/* 2./3. uploads */
static uint8_t g_req;
static long g_uploads, g_reads, g_cmp, g_equal, g_equal_lit;
static struct {
    int part;
    uint16_t ptr;
    int blocks;
    long n;
} g_ptrs[MAX_PTRS];
static int g_nptrs, g_ptr_overflow;

/* frames */
static long g_step_frames, g_first_step = -1, g_last_step = -1;
static int g_min_level = YS_FADE_FULL, g_last_level = -1, g_last_add = -1, g_last_n = -1;

static uint8_t read_logical(const Pce *pce, uint16_t addr)
{
    uint8_t bank = pce->cpu.mpr[addr >> 13];
    if (bank >= 0x80 && bank <= 0x87 && pce->cd)
        return pce->cd->ram[(bank - 0x80) * 0x2000 + (addr & 0x1FFF)];
    if (bank == 0xF8)
        return pce->ram[addr & 0x1FFF];
    return pce_bus_read((Pce *)pce, (uint32_t)bank * 0x2000 + (addr & 0x1FFF));
}

static uint16_t ram_word(const Pce *pce, uint16_t addr) /* logical address $2000-$3FFF */
{
    return (uint16_t)(pce->ram[addr & 0x1FFF] | pce->ram[(addr + 1) & 0x1FFF] << 8);
}

static int transform_at(const Pce *pce, uint16_t pc)
{
    const YsFadeProfile *p = g_ys_profile.fade;
    for (int k = 0; k < (int)(sizeof(p->transform) / sizeof(p->transform[0])); k++)
        if (p->transform[k] != 0xFFFF && read_logical(pce, (uint16_t)(pc + k)) != p->transform[k])
            return 0;
    return 1;
}

/* Entry of the fade routine: the STA (zp),Y of its caller, after the return */
static void on_entry(Pce *pce)
{
    const YsFadeProfile *p = g_ys_profile.fade;
    g_entries++;
    uint8_t s = pce->cpu.s;
    uint16_t ret = (uint16_t)((pce->ram[0x100 + (uint8_t)(s + 1)] | pce->ram[0x100 + (uint8_t)(s + 2)] << 8) + 1);
    if (read_logical(pce, ret) == p->caller_skip_op)
        ret = (uint16_t)(ret + 2);
    if (read_logical(pce, ret) != p->caller_op[0] || read_logical(pce, (uint16_t)(ret + 1)) != STA_IND_Y) {
        g_other_caller++;
        return;
    }
    g_sta_pending = 1;
    g_sta_pc = (uint16_t)(ret + 1);
}

static void on_sta(Pce *pce)
{
    g_sta_pending = 0;
    uint8_t zp = read_logical(pce, (uint16_t)(g_sta_pc + 1));
    uint16_t a = (uint16_t)(ram_word(pce, (uint16_t)(0x2000 + zp)) + pce->cpu.y);
    g_writes++;
    g_wmin = a < g_wmin ? a : g_wmin;
    g_wmax = a > g_wmax ? a : g_wmax;
    g_writes_in += a >= 0x3C00 && a <= 0x3FFF;
    g_writes_odd += a & 1;
}

static void note_ptr(int part, uint16_t ptr, int blocks)
{
    for (int k = 0; k < g_nptrs; k++)
        if (g_ptrs[k].part == part && g_ptrs[k].ptr == ptr && g_ptrs[k].blocks == blocks) {
            g_ptrs[k].n++;
            return;
        }
    if (g_nptrs == MAX_PTRS) {
        g_ptr_overflow++;
        return;
    }
    g_ptrs[g_nptrs].part = part;
    g_ptrs[g_nptrs].ptr = ptr;
    g_ptrs[g_nptrs].blocks = blocks;
    g_ptrs[g_nptrs].n = 1;
    g_nptrs++;
}

/* The request was cleared: the copy ended. The VCE colors against the RAM words the pointers point to */
static void on_upload(Pce *pce, uint8_t req)
{
    if (req & 1) {
        g_reads++; /* read request (from the VCE to RAM) */
        return;
    }
    g_uploads++;
    for (int part = 0; part < 2; part++) {
        uint16_t ptr = ram_word(pce, (uint16_t)(0x2000 + PTR + 3 * part));
        int blocks = pce->ram[PTR + 2 + 3 * part];
        note_ptr(part, ptr, blocks);
        for (int i = 0; i < blocks * 16 && i < 256; i++) {
            uint16_t a = (uint16_t)(ptr + 2 * i);
            if (a < 0x2000 || a > 0x3FFE)
                continue;
            uint16_t ram = (uint16_t)(ram_word(pce, a) & 0x1FF);
            uint16_t vce = (uint16_t)(pce->vce.color[part * 256 + i] & 0x1FF);
            g_cmp++;
            if (ram == vce) {
                g_equal++;
                g_equal_lit += ram != 0;
            }
        }
    }
}

static void on_instruction(Pce *pce, int after)
{
    if (g_prev)
        g_prev(pce, after);
    if (after || pce != g_main || !g_ys_profile.fade)
        return;
    uint8_t req = pce->ram[REQ];
    if (g_req && !req)
        on_upload(pce, g_req);
    g_req = req;
    ys_fade_hook(&g_fade, pce);
    uint16_t pc = pce->cpu.pc;
    if (g_sta_pending && pc == g_sta_pc && read_logical(pce, pc) == STA_IND_Y)
        on_sta(pce);
    uint8_t bank = pce->cpu.mpr[pc >> 13];
    if (bank >= 0x80 && bank <= 0x87 && read_logical(pce, pc) == g_ys_profile.fade->transform[0] && transform_at(pce, pc))
        on_entry(pce);
}

int ys_fade_log_arg(int argc, char **argv, int *i)
{
    (void)argc;
    if (strcmp(argv[*i], "--fade-log") != 0)
        return 0;
    g_on = 1;
    return 1;
}

int ys_fade_log_setup(TraceRun *r)
{
    if (!g_on)
        return 0;
    if (r->lockstep) {
        printf("--fade-log does not work together with --lockstep\n");
        return 1;
    }
    ys_fade_init(&g_fade);
    g_main = r->pce;
    g_prev = r->pce->on_instruction;
    r->pce->on_instruction = on_instruction;
    return 0;
}

void ys_fade_log_frame(TraceRun *r, long frame)
{
    if (!g_on || !g_ys_profile.fade)
        return;
    ys_fade_frame(&g_fade, r->pce, &g_frame);
    int steps = 0, on = 0;
    for (int i = 0; i < 512; i++) {
        steps += g_frame.step[i];
        on += g_frame.c[i].on;
    }
    if (steps) {
        g_step_frames++;
        if (g_first_step < 0)
            g_first_step = frame;
        g_last_step = frame;
        g_min_level = g_frame.map_level < g_min_level ? g_frame.map_level : g_min_level;
    }
    int n = g_frame.map_colors > 0;
    if (g_frame.map_level != g_last_level || g_frame.map_add != g_last_add || n != g_last_n || steps)
        printf("fade-log: frame %ld level %d brightening %d (background colors %d, in the fade %d, steps %d)\n", frame,
               g_frame.map_level, g_frame.map_add, g_frame.map_colors, on, steps);
    g_last_level = g_frame.map_level;
    g_last_add = g_frame.map_add;
    g_last_n = n;
}

void ys_fade_log_done(void)
{
    if (!g_on)
        return;
    if (!g_ys_profile.fade) {
        printf("fade-log: no fade part in the profile: nothing recognized\n");
        return;
    }
    printf("fade-log: routine entries %ld (other caller %ld); caller writes %ld", g_entries, g_other_caller, g_writes);
    if (g_writes)
        printf(" in $%04X-$%04X, %ld inside $3C00-$3FFF, %ld odd", g_wmin, g_wmax, g_writes_in, g_writes_odd);
    printf("\n");
    printf("fade-log: uploads %ld (reads %ld); pointers:", g_uploads, g_reads);
    for (int k = 0; k < g_nptrs; k++)
        printf(" %s $%04X x%d blocks (%ld)", g_ptrs[k].part ? "spr" : "bg", g_ptrs[k].ptr, g_ptrs[k].blocks, g_ptrs[k].n);
    if (g_ptr_overflow)
        printf(" (+%d more)", g_ptr_overflow);
    printf("\n");
    printf("fade-log: VCE equal to RAM after the uploads: %ld of %ld colors (%ld not black)\n", g_equal, g_cmp, g_equal_lit);
    printf("fade-log: frames with a fade step %ld (first %ld, last %ld), lowest level %d; profile colors $%04X\n",
           g_step_frames, g_first_step, g_last_step, g_min_level, g_ys_profile.fade->colors);
    printf("fade-log: app/ys_fade.c: %ld calls of the fade routine (%ld with unknown destination), %ld of the flash, %ld "
           "copies to the VCE\n",
           g_fade.transforms, g_fade.unknown_dest, g_fade.flashes, g_fade.uploads);
}
