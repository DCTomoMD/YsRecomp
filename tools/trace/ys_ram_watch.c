/*
 * --ram-access FILE (ys_ram_watch.h): the instructions that read and write the work RAM.
 *
 * The file (text, one line per item):
 *   C <id> <bank> <pc> <bytes>         the code of an instruction: physical bank and CPU address of its first byte,
 *                                     and up to 32 bytes from there as they were when it ran (hex). The same bank:pc
 *                                     gets a new id when the bytes there change (code loaded from the disc into RAM)
 *   A <id> <address> <R|W> <count>     instruction <id> read (R) or wrote (W) the RAM byte <address> ($2000-$3FFF)
 *                                     <count> times
 * What is counted: the data the instruction reads or writes through its operand (all addressing modes), the 2 bytes of
 * the zero-page pointer of the (zp), (zp,X), (zp),Y modes and of JMP (abs) / JMP (abs,X), the zero-page byte at X of
 * ORA/AND/EOR/ADC after SET (T flag), and every byte of the block transfers (TII, TDD, TIN, TIA, TAI). Not counted: the
 * stack (PHA, JSR, RTS, interrupts...), and the C BIOS (runtime/bios/hle.h: the pseudo-instructions are not decoded).
 */
#include "ys_ram_watch.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util/u8file.h"
#include "ys_ram_opcodes.h"

#define WINDOW 32

typedef struct Code {
    uint8_t bank, len;
    uint16_t pc;
    uint8_t bytes[WINDOW];
    int32_t older; /* the previous code seen at the same bank:pc, or -1 */
} Code;

typedef struct Slot { /* bank:pc -> the code there now */
    uint32_t key;     /* bank << 16 | pc, + 1 (0 = empty) */
    int32_t code;     /* the code there now */
    int32_t head;     /* the newest code seen there (chain through Code.older) */
    uint32_t gen;     /* sum of pce->ram_gen of the spans the window covers when it was read */
} Slot;

typedef struct Count { /* (code, address, kind) -> count */
    uint64_t key;      /* code << 16 | address << 1 | write, + 1 (0 = empty) */
    uint64_t n;
} Count;

static const char *g_path;
static void (*g_prev)(Pce *pce, int after);
static Code *g_codes;
static int32_t g_ncodes, g_capcodes;
static Slot *g_slots;
static uint32_t g_nslots, g_capslots; /* capacity: power of 2 */
static Count *g_counts;
static uint64_t g_ncounts, g_capcounts;
static uint64_t g_instr_seen, g_accesses;
static int g_oom;

static uint64_t mix64(uint64_t x)
{
    x ^= x >> 33;
    x *= 0xFF51AFD7ED558CCDull;
    x ^= x >> 33;
    x *= 0xC4CEB9FE1A85EC53ull;
    x ^= x >> 33;
    return x;
}

static int slots_grow(void)
{
    uint32_t cap = g_capslots ? g_capslots * 2 : 1u << 14;
    Slot *s = (Slot *)calloc(cap, sizeof *s);
    if (!s)
        return -1;
    for (uint32_t i = 0; i < g_capslots; i++) {
        if (!g_slots[i].key)
            continue;
        uint32_t h = (uint32_t)mix64(g_slots[i].key) & (cap - 1);
        while (s[h].key)
            h = (h + 1) & (cap - 1);
        s[h] = g_slots[i];
    }
    free(g_slots);
    g_slots = s;
    g_capslots = cap;
    return 0;
}

static Slot *slot_get(uint32_t key)
{
    if ((g_nslots + 1) * 2 > g_capslots && slots_grow() != 0)
        return NULL;
    uint32_t h = (uint32_t)mix64(key) & (g_capslots - 1);
    while (g_slots[h].key && g_slots[h].key != key)
        h = (h + 1) & (g_capslots - 1);
    if (!g_slots[h].key) {
        g_slots[h].key = key;
        g_slots[h].code = -1;
        g_slots[h].head = -1;
        g_nslots++;
    }
    return &g_slots[h];
}

static int counts_grow(void)
{
    uint64_t cap = g_capcounts ? g_capcounts * 2 : 1u << 16;
    Count *c = (Count *)calloc((size_t)cap, sizeof *c);
    if (!c)
        return -1;
    for (uint64_t i = 0; i < g_capcounts; i++) {
        if (!g_counts[i].key)
            continue;
        uint64_t h = mix64(g_counts[i].key) & (cap - 1);
        while (c[h].key)
            h = (h + 1) & (cap - 1);
        c[h] = g_counts[i];
    }
    free(g_counts);
    g_counts = c;
    g_capcounts = cap;
    return 0;
}

static void count_add(int32_t code, uint16_t addr, int write)
{
    if ((g_ncounts + 1) * 2 > g_capcounts && counts_grow() != 0) {
        g_oom = 1;
        return;
    }
    uint64_t key = (((uint64_t)code << 16) | ((uint64_t)(addr & 0x1FFF) << 1) | (uint64_t)write) + 1;
    uint64_t h = mix64(key) & (g_capcounts - 1);
    while (g_counts[h].key && g_counts[h].key != key)
        h = (h + 1) & (g_capcounts - 1);
    if (!g_counts[h].key) {
        g_counts[h].key = key;
        g_ncounts++;
    }
    g_counts[h].n++;
    g_accesses++;
}

/* Physical address of a CPU address with the current MPRs. */
static uint32_t phys(const Pce *pce, uint16_t a)
{
    return huc6280_phys(&pce->cpu, a);
}

static int is_ram(uint32_t p)
{
    uint32_t bank = p >> 13;
    return bank >= 0xF8 && bank <= 0xFB;
}

/* Sum of the write counters (pce->ram_gen) of the RAM spans under the window; 0 = none of it is RAM (ROM: fixed). */
static uint32_t window_gen(const Pce *pce, uint16_t pc, int *writable)
{
    uint32_t sum = 0;
    int last = -1;
    *writable = 0;
    for (int k = 0; k < WINDOW; k++) {
        uint32_t p = phys(pce, (uint16_t)(pc + k));
        uint32_t bank = p >> 13, off = p & 0x1FFF;
        int span = -1;
        if (bank >= 0x80 && bank <= 0x87)
            span = (int)((bank - 0x80) * 32 + (off >> 8));
        else if (bank >= 0xF8 && bank <= 0xFB)
            span = (int)(256 + (off >> 8));
        if (span >= 0 && span != last) {
            sum += pce->ram_gen[span];
            last = span;
            *writable = 1;
        }
    }
    return sum;
}

static int window_read(Pce *pce, uint16_t pc, uint8_t *bytes)
{
    int n = 0;
    for (; n < WINDOW; n++) {
        uint32_t p = phys(pce, (uint16_t)(pc + n));
        if ((p >> 13) == 0xFF) /* the I/O bank: reading it is not free of side effects */
            break;
        bytes[n] = pce_bus_read(pce, p);
    }
    return n;
}

/* The code id of the instruction at the CPU's PC, adding one when its bytes are new. */
static int32_t code_now(Pce *pce)
{
    uint16_t pc = pce->cpu.pc;
    uint8_t bank = pce->cpu.mpr[pc >> 13];
    Slot *s = slot_get((((uint32_t)bank << 16) | pc) + 1);
    if (!s) {
        g_oom = 1;
        return -1;
    }
    int writable;
    uint32_t gen = window_gen(pce, pc, &writable);
    /* the window may cross into the next 8 KB window, whose bank can change: read it again then too */
    int crosses = (pc & 0x1FFF) > 0x2000 - WINDOW;
    if (s->code >= 0 && !crosses && (!writable || gen == s->gen))
        return s->code;
    uint8_t bytes[WINDOW];
    int n = window_read(pce, pc, bytes);
    for (int32_t c = s->head; c >= 0; c = g_codes[c].older)
        if (g_codes[c].len == n && memcmp(g_codes[c].bytes, bytes, (size_t)n) == 0) {
            s->gen = gen;
            s->code = c;
            return c;
        }
    if (g_ncodes == g_capcodes) {
        int32_t cap = g_capcodes ? g_capcodes * 2 : 4096;
        Code *nc = (Code *)realloc(g_codes, (size_t)cap * sizeof *nc);
        if (!nc) {
            g_oom = 1;
            return -1;
        }
        g_codes = nc;
        g_capcodes = cap;
    }
    Code *c = &g_codes[g_ncodes];
    c->bank = bank;
    c->pc = pc;
    c->len = (uint8_t)n;
    memcpy(c->bytes, bytes, (size_t)n);
    /* the chain keeps every code seen at this bank:pc reachable from the newest */
    c->older = s->head;
    s->code = s->head = g_ncodes;
    s->gen = gen;
    return g_ncodes++;
}

/* Accesses of one instruction, collected before the code id is looked up (most instructions touch no RAM). */
typedef struct Acc {
    uint16_t addr;
    uint8_t write;
} Acc;

static uint8_t rd_cpu(Pce *pce, uint16_t a)
{
    uint32_t p = phys(pce, a);
    return (p >> 13) == 0xFF ? 0 : pce_bus_read(pce, p);
}

static void on_instruction(Pce *pce, int after)
{
    if (g_prev)
        g_prev(pce, after);
    if (after || g_oom)
        return;
    HuC6280 *c = &pce->cpu;
    uint16_t pc = c->pc;
    uint8_t op = rd_cpu(pce, pc);
    int mode = k_ram_opcodes[op].mode, kind = k_ram_opcodes[op].kind;
    int t = (c->p & HU_FLAG_T) && k_ram_opcodes[op].t;
    if (kind == RK_NO && !t)
        return;
    g_instr_seen++;
    uint8_t b[7];
    for (int k = 1; k < k_ram_opcodes[op].size; k++)
        b[k] = rd_cpu(pce, (uint16_t)(pc + k));
    uint16_t w1 = (uint16_t)(b[1] | (b[2] << 8));
    Acc acc[8];
    int na = 0, block = 0;
    uint16_t target = 0;
    int has_target = 1;
#define ZP(z) ((uint16_t)(0x2000u | (uint8_t)(z)))
#define PTR(z) ((uint16_t)(rd_cpu(pce, ZP(z)) | (rd_cpu(pce, ZP((uint8_t)(z) + 1)) << 8)))
    switch (mode) {
    case RM_ZP: case RM_ZPREL: target = ZP(b[1]); break;
    case RM_ZPX: target = ZP(b[1] + c->x); break;
    case RM_ZPY: target = ZP(b[1] + c->y); break;
    case RM_ABS: target = w1; break;
    case RM_ABSX: target = (uint16_t)(w1 + c->x); break;
    case RM_ABSY: target = (uint16_t)(w1 + c->y); break;
    case RM_IZX: {
        uint8_t z = (uint8_t)(b[1] + c->x);
        acc[na++] = (Acc){ ZP(z), 0 };
        acc[na++] = (Acc){ ZP(z + 1), 0 };
        target = PTR(z);
        break;
    }
    case RM_IZY: case RM_IZP:
        acc[na++] = (Acc){ ZP(b[1]), 0 };
        acc[na++] = (Acc){ ZP(b[1] + 1), 0 };
        target = (uint16_t)(PTR(b[1]) + (mode == RM_IZY ? c->y : 0));
        break;
    case RM_IND: case RM_INDX: { /* JMP: reads the 2-byte pointer */
        uint16_t a = (uint16_t)(w1 + (mode == RM_INDX ? c->x : 0));
        acc[na++] = (Acc){ a, 0 };
        acc[na++] = (Acc){ (uint16_t)(a + 1), 0 };
        has_target = 0;
        break;
    }
    case RM_IMMZP: target = ZP(b[2]); break;
    case RM_IMMZPX: target = ZP(b[2] + c->x); break;
    case RM_IMMABS: target = (uint16_t)(b[2] | (b[3] << 8)); break;
    case RM_IMMABSX: target = (uint16_t)((b[2] | (b[3] << 8)) + c->x); break;
    case RM_BLOCK: block = 1; has_target = 0; break;
    default: has_target = 0; break;
    }
    if (has_target && kind != RK_NO) {
        if (kind == RK_RD || kind == RK_RW)
            acc[na++] = (Acc){ target, 0 };
        if (kind == RK_WR || kind == RK_RW)
            acc[na++] = (Acc){ target, 1 };
    }
    if (t) { /* ORA/AND/EOR/ADC on the zero-page byte at X (huc6280_exec.h, alu) */
        acc[na++] = (Acc){ ZP(c->x), 0 };
        acc[na++] = (Acc){ ZP(c->x), 1 };
    }
#undef PTR
#undef ZP
    int32_t code = -1;
    for (int i = 0; i < na; i++) {
        if (!is_ram(phys(pce, acc[i].addr)))
            continue;
        if (code < 0 && (code = code_now(pce)) < 0)
            return;
        count_add(code, acc[i].addr, acc[i].write);
    }
    if (block) { /* huc6280_exec.h, block_transfer */
        uint16_t src = w1, dst = (uint16_t)(b[3] | (b[4] << 8)), len = (uint16_t)(b[5] | (b[6] << 8));
        uint32_t n = len ? len : 0x10000u;
        for (uint32_t i = 0; i < n; i++) {
            if (is_ram(phys(pce, src))) {
                if (code < 0 && (code = code_now(pce)) < 0)
                    return;
                count_add(code, src, 0);
            }
            if (is_ram(phys(pce, dst))) {
                if (code < 0 && (code = code_now(pce)) < 0)
                    return;
                count_add(code, dst, 1);
            }
            int alt = (i & 1) ? -1 : 1;
            switch (op) {
            case 0x73: src++; dst++; break;                         /* TII */
            case 0xC3: src--; dst--; break;                         /* TDD */
            case 0xD3: src++; break;                                /* TIN */
            case 0xE3: src++; dst = (uint16_t)(dst + alt); break;   /* TIA */
            default: src = (uint16_t)(src + alt); dst++; break;     /* TAI */
            }
        }
    }
}

int ys_ram_watch_arg(int argc, char **argv, int *i)
{
    if (strcmp(argv[*i], "--ram-access") != 0)
        return 0;
    if (*i + 1 >= argc) {
        printf("--ram-access needs a file\n");
        return -1;
    }
    g_path = argv[++*i];
    return 1;
}

int ys_ram_watch_setup(TraceRun *r)
{
    if (!g_path)
        return 0;
    if (r->lockstep) {
        printf("--ram-access does not work together with --lockstep\n");
        return 1;
    }
    g_prev = r->pce->on_instruction;
    r->pce->on_instruction = on_instruction;
    return 0;
}

static int cmp_count(const void *a, const void *b)
{
    uint64_t x = ((const Count *)a)->key, y = ((const Count *)b)->key;
    return x < y ? -1 : x > y;
}

int ys_ram_watch_done(TraceRun *r, long frames)
{
    (void)r;
    if (!g_path)
        return 0;
    if (g_oom) {
        printf("--ram-access: out of memory\n");
        return 1;
    }
    FILE *f = u8_fopen(g_path, "w");
    if (!f) {
        printf("--ram-access: could not write %s\n", g_path);
        return 1;
    }
    fprintf(f, "# ram access (tools/trace/ys_ram_watch.c): %ld frames; C <id> <bank> <pc> <bytes>, "
               "A <id> <address> <R|W> <count>\n", frames);
    for (int32_t i = 0; i < g_ncodes; i++) {
        fprintf(f, "C %d %02X %04X ", i, g_codes[i].bank, g_codes[i].pc);
        for (int k = 0; k < g_codes[i].len; k++)
            fprintf(f, "%02X", g_codes[i].bytes[k]);
        fputc('\n', f);
    }
    uint64_t n = 0;
    for (uint64_t i = 0; i < g_capcounts; i++)
        if (g_counts[i].key)
            g_counts[n++] = g_counts[i];
    qsort(g_counts, (size_t)n, sizeof *g_counts, cmp_count);
    for (uint64_t i = 0; i < n; i++) {
        uint64_t key = g_counts[i].key - 1;
        fprintf(f, "A %u %04X %c %llu\n", (unsigned)(key >> 16), (unsigned)(0x2000 | ((key >> 1) & 0x1FFF)),
                (key & 1) ? 'W' : 'R', (unsigned long long)g_counts[i].n);
    }
    int err = ferror(f);
    if (fclose(f) != 0 || err) {
        printf("--ram-access: could not write %s\n", g_path);
        return 1;
    }
    printf("ram access: %d instructions (code), %llu (instruction, byte, R/W), %llu accesses; written %s\n", g_ncodes,
           (unsigned long long)n, (unsigned long long)g_accesses, g_path);
    free(g_counts);
    g_counts = NULL;
    g_capcounts = g_ncounts = 0;
    return 0;
}
