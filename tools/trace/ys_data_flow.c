/*
 * --data-flow FILE (ys_data_flow.h): where the values the game stores come from.
 *
 * The file (text, one line per item; <code> = physical bank of the code and CPU address, "81:765E"):
 *   S <code> <store> <- <steps> = <count>       a store of A, X or Y (STA, STX, STY) and the instructions that made
 *                                                 the register since it was loaded, oldest first ("...n" when more than
 *                                                 CHAIN of them; TAX, SAY... carry the steps from one register to another)
 *   K <code> <compare> <- <steps> = <count>     a CMP, CPX or CPY and the instructions that made the register
 *   T <code> TAM #$nn <- <steps> = <count>      a TAM and the instructions that made A
 *   C <code> <instr> <- <instr> = <count>       an instruction that uses the carry and the one that set it
 *   I <code> <instr> slot <s> bank $bb <- <code> TAM #$nn <- <steps> = <count>
 *                                                 a (zp), (zp),Y or (zp,X) access, the MPR slot its address falls in,
 *                                                 the physical bank there and the TAM that mapped it (with its A)
 *   X <code> <instr> frames <n> distinct <min>-<max> x <min>-<max>
 *                                                 an abs,X instruction on the work RAM: in how many frames it ran, how
 *                                                 many different X per frame and the X seen
 *   Z <frame> <code> <base> x <x> a <a> c <carry>  a store abs,X of a value loaded from the same abs,X byte and then
 *                                                 SBC: the result 0 or a borrow (carry clear)
 *   E <frame> <address> <old> <new>               a byte of --data-flow-watch changed during the frame
 *   M <value> <frames>                            VDC register 9 (MWR) at the end of the frames
 *   Zn <code> <base> <n>                          how many Z events that store had (only the first MAX_Z are Z lines)
 * Instructions: their mnemonic and operand as written ("ADC $2A66,X"; zero page as $20nn). The C BIOS (runtime/bios/hle.h)
 * is not decoded. Interrupts: A follows PHA/PLA, so an interrupt that saves A gives it back with its steps.
 */
#include "ys_data_flow.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util/u8file.h"
#include "ys_ram_opcodes.h"

#define CHAIN 6
#define STACK 64
#define MAX_Z 400   /* Z lines per store instruction and table */
#define MAX_ZKEYS 256
#define MAX_WATCH 16

typedef struct Step {
    uint8_t op, mode;
    uint16_t opnd;
} Step;

typedef struct Chain {
    uint8_t n, more; /* steps kept, steps dropped */
    Step s[CHAIN];
} Chain;

enum { K_STORE = 'S', K_CMP = 'K', K_TAM = 'T', K_CARRY = 'C', K_IND = 'I' };

typedef struct Key { /* zeroed before it is filled: it is hashed as bytes */
    uint8_t kind, bank, op, mode;
    uint16_t pc, opnd;
    uint8_t slot, mpr, tam_bank, tam_imm;
    uint16_t tam_pc;
    uint8_t pad[2];
    Chain chain;
} Key;

typedef struct Entry {
    Key key;
    uint64_t count;
    int used;
} Entry;

typedef struct XEntry { /* abs,X instruction */
    uint32_t key;       /* bank << 16 | pc, + 1 (0 = empty) */
    uint8_t op;
    uint16_t base;
    uint8_t bits[32];   /* X seen in this frame */
    int touched;
    long frames;
    int dmin, dmax, xmin, xmax;
} XEntry;

static const char *g_path;
static void (*g_prev)(Pce *pce, int after);
static Pce *g_main;
static long g_frame = 1;
static Entry *g_tab;
static size_t g_ntab, g_captab;
static XEntry *g_x;
static size_t g_nx, g_capx;
static uint32_t *g_touched;
static size_t g_ntouched, g_captouched;
static Chain g_a, g_xr, g_yr; /* what made A, X and Y */
static Chain g_stack[STACK];
static int g_sp;
static Step g_carry;
static int g_carry_known;
static Key g_slot_tam[8]; /* per MPR slot: the TAM that mapped it (kind 0 = none seen) */
static char *g_z;
static size_t g_zlen, g_zcap;
static long g_nz, g_zdropped;
static struct { uint32_t key; uint16_t base; long n; } g_zkeys[MAX_ZKEYS]; /* per bank:pc and table: events */
static int g_nzkeys;
static uint16_t g_watch[MAX_WATCH];
static uint8_t g_watch_prev[MAX_WATCH];
static int g_nwatch, g_watch_init;
static char *g_e;
static size_t g_elen, g_ecap;
static struct { uint16_t value; long frames; } g_mwr[64];
static int g_nmwr;
static int g_oom;

/* ---- helpers ---- */

static uint8_t rd_cpu(Pce *pce, uint16_t a)
{
    uint32_t p = huc6280_phys(&pce->cpu, a);
    return (p >> 13) == 0xFF ? 0 : pce_bus_read(pce, p); /* the I/O bank: reading it is not free of side effects */
}

static uint64_t hash_bytes(const void *p, size_t n)
{
    const uint8_t *b = p;
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; i++)
        h = (h ^ b[i]) * 1099511628211ull;
    return h;
}

static int tab_grow(void)
{
    size_t cap = g_captab ? g_captab * 2 : 4096;
    Entry *t = calloc(cap, sizeof(Entry));
    if (!t)
        return 0;
    for (size_t i = 0; i < g_captab; i++) {
        if (!g_tab[i].used)
            continue;
        size_t j = (size_t)hash_bytes(&g_tab[i].key, sizeof(Key)) & (cap - 1);
        while (t[j].used)
            j = (j + 1) & (cap - 1);
        t[j] = g_tab[i];
    }
    free(g_tab);
    g_tab = t;
    g_captab = cap;
    return 1;
}

static void tab_add(const Key *k)
{
    if (g_oom)
        return;
    if ((g_ntab + 1) * 2 > g_captab && !tab_grow()) {
        g_oom = 1;
        return;
    }
    size_t j = (size_t)hash_bytes(k, sizeof(Key)) & (g_captab - 1);
    while (g_tab[j].used) {
        if (memcmp(&g_tab[j].key, k, sizeof(Key)) == 0) {
            g_tab[j].count++;
            return;
        }
        j = (j + 1) & (g_captab - 1);
    }
    g_tab[j].used = 1;
    g_tab[j].key = *k;
    g_tab[j].count = 1;
    g_ntab++;
}

static int x_grow(void)
{
    size_t cap = g_capx ? g_capx * 2 : 4096;
    XEntry *t = calloc(cap, sizeof(XEntry));
    if (!t)
        return 0;
    g_ntouched = 0; /* rebuilt below */
    for (size_t i = 0; i < g_capx; i++) {
        if (!g_x[i].key)
            continue;
        size_t j = (size_t)(hash_bytes(&g_x[i].key, 4) & (cap - 1));
        while (t[j].key)
            j = (j + 1) & (cap - 1);
        t[j] = g_x[i];
        if (t[j].touched)
            g_touched[g_ntouched++] = (uint32_t)j;
    }
    free(g_x);
    g_x = t;
    g_capx = cap;
    return 1;
}

static XEntry *x_get(uint32_t key)
{
    if ((g_nx + 1) * 2 > g_capx && !x_grow())
        return NULL;
    size_t j = (size_t)(hash_bytes(&key, 4) & (g_capx - 1));
    while (g_x[j].key && g_x[j].key != key)
        j = (j + 1) & (g_capx - 1);
    if (!g_x[j].key) {
        g_x[j].key = key;
        g_x[j].dmin = 1 << 30;
        g_x[j].xmin = 1 << 30;
        g_x[j].xmax = -1;
        g_nx++;
    }
    if (!g_x[j].touched) {
        if (g_ntouched == g_captouched) {
            size_t cap = g_captouched ? g_captouched * 2 : 1024;
            uint32_t *t = realloc(g_touched, cap * sizeof(uint32_t));
            if (!t)
                return NULL;
            g_touched = t;
            g_captouched = cap;
        }
        g_touched[g_ntouched++] = (uint32_t)j;
        g_x[j].touched = 1;
    }
    return &g_x[j];
}

static void text_add(char **buf, size_t *len, size_t *cap, const char *s)
{
    size_t n = strlen(s);
    if (*len + n + 1 > *cap) {
        size_t c = *cap ? *cap * 2 : 65536;
        while (c < *len + n + 1)
            c *= 2;
        char *t = realloc(*buf, c);
        if (!t) {
            g_oom = 1;
            return;
        }
        *buf = t;
        *cap = c;
    }
    memcpy(*buf + *len, s, n + 1);
    *len += n;
}

/* ---- the instructions ---- */

/* The 6502 ALU group of an opcode (bits 5-7): 0 ORA 1 AND 2 EOR 3 ADC 4 STA 5 LDA 6 CMP 7 SBC; -1 = not one */
static int alu_group(uint8_t op)
{
    if (op == 0x89) /* BIT #imm */
        return -1;
    if ((op & 3) == 1 || (op & 0x1F) == 0x12) /* the (zp) mode of the HuC6280 */
        return op >> 5;
    return -1;
}

static int is_shift(uint8_t op) /* ASL, ROL, LSR, ROR: 0 = no, 1 = ASL/LSR, 2 = ROL/ROR (they also use the carry) */
{
    switch (op) {
    case 0x06: case 0x0A: case 0x0E: case 0x16: case 0x1E:
    case 0x46: case 0x4A: case 0x4E: case 0x56: case 0x5E:
        return 1;
    case 0x26: case 0x2A: case 0x2E: case 0x36: case 0x3E:
    case 0x66: case 0x6A: case 0x6E: case 0x76: case 0x7E:
        return 2;
    }
    return 0;
}

static const char *mnemonic(uint8_t op)
{
    static const char *alu[8] = { "ORA", "AND", "EOR", "ADC", "STA", "LDA", "CMP", "SBC" };
    int g = alu_group(op);
    if (g >= 0)
        return alu[g];
    switch (op) {
    case 0x06: case 0x0A: case 0x0E: case 0x16: case 0x1E: return "ASL";
    case 0x26: case 0x2A: case 0x2E: case 0x36: case 0x3E: return "ROL";
    case 0x46: case 0x4A: case 0x4E: case 0x56: case 0x5E: return "LSR";
    case 0x66: case 0x6A: case 0x6E: case 0x76: case 0x7E: return "ROR";
    case 0x1A: return "INC";
    case 0x3A: return "DEC";
    case 0x8A: return "TXA";
    case 0x98: return "TYA";
    case 0x68: return "PLA";
    case 0x62: return "CLA";
    case 0x22: return "SAX";
    case 0x42: return "SAY";
    case 0x43: return "TMA";
    case 0x53: return "TAM";
    case 0xE0: case 0xE4: case 0xEC: return "CPX";
    case 0xC0: case 0xC4: case 0xCC: return "CPY";
    case 0xA2: case 0xA6: case 0xAE: case 0xB6: case 0xBE: return "LDX";
    case 0xA0: case 0xA4: case 0xAC: case 0xB4: case 0xBC: return "LDY";
    case 0x86: case 0x8E: case 0x96: return "STX";
    case 0x84: case 0x8C: case 0x94: return "STY";
    case 0xAA: return "TAX";
    case 0xA8: return "TAY";
    case 0x02: return "SXY";
    case 0xE8: return "INX";
    case 0xCA: return "DEX";
    case 0xC8: return "INY";
    case 0x88: return "DEY";
    case 0xFA: return "PLX";
    case 0x7A: return "PLY";
    case 0x18: return "CLC";
    case 0x38: return "SEC";
    case 0x28: return "PLP";
    case 0x40: return "RTI";
    }
    return NULL;
}

static void instr_text(char *out, size_t size, Step s)
{
    const char *m = mnemonic(s.op);
    char mbuf[8];
    if (!m) {
        snprintf(mbuf, sizeof(mbuf), "op%02X", s.op);
        m = mbuf;
    }
    switch (s.mode) {
    case RM_IMM: snprintf(out, size, "%s #$%02X", m, s.opnd & 0xFF); break;
    case RM_ZP: snprintf(out, size, "%s $%04X", m, s.opnd); break;
    case RM_ZPX: snprintf(out, size, "%s $%04X,X", m, s.opnd); break;
    case RM_ZPY: snprintf(out, size, "%s $%04X,Y", m, s.opnd); break;
    case RM_ABS: snprintf(out, size, "%s $%04X", m, s.opnd); break;
    case RM_ABSX: snprintf(out, size, "%s $%04X,X", m, s.opnd); break;
    case RM_ABSY: snprintf(out, size, "%s $%04X,Y", m, s.opnd); break;
    case RM_IZX: snprintf(out, size, "%s ($%04X,X)", m, s.opnd); break;
    case RM_IZY: snprintf(out, size, "%s ($%04X),Y", m, s.opnd); break;
    case RM_IZP: snprintf(out, size, "%s ($%04X)", m, s.opnd); break;
    case RM_ACC: snprintf(out, size, "%s A", m); break;
    default: snprintf(out, size, "%s", m); break;
    }
}

static void chain_text(char *out, size_t size, const Chain *c)
{
    size_t len = 0;
    out[0] = 0;
    if (!c->n) {
        snprintf(out, size, "?");
        return;
    }
    for (int i = 0; i < c->n && len + 1 < size; i++) {
        char t[40];
        instr_text(t, sizeof(t), c->s[i]);
        len += (size_t)snprintf(out + len, size - len, "%s%s", i ? " | " : "", t);
    }
    if (c->more && len + 1 < size)
        snprintf(out + len, size - len, " | ...%d", c->more);
}

static void reg_start(Chain *c, Step s)
{
    memset(c, 0, sizeof(*c));
    c->n = 1;
    c->s[0] = s;
}

static void reg_append(Chain *c, Step s)
{
    if (c->n < CHAIN)
        c->s[c->n++] = s;
    else if (c->more < 255)
        c->more++;
}

static void reg_copy(Chain *to, const Chain *from, Step s) /* TAX, TXA...: the source's steps and the transfer */
{
    *to = *from;
    reg_append(to, s);
}

static void reg_swap(Chain *a, Chain *b)
{
    Chain t = *a;
    *a = *b;
    *b = t;
}

static void push(const Chain *c)
{
    if (g_sp < STACK)
        g_stack[g_sp] = *c;
    g_sp++;
}

static void pull(Chain *c, Step s)
{
    if (g_sp > 0 && --g_sp < STACK)
        *c = g_stack[g_sp];
    else
        reg_start(c, s);
}

#define chain_start(s) reg_start(&g_a, s)
#define chain_append(s) reg_append(&g_a, s)

static void on_instruction(Pce *pce, int after)
{
    if (g_prev)
        g_prev(pce, after);
    if (after || g_oom || pce != g_main)
        return;
    HuC6280 *c = &pce->cpu;
    uint16_t pc = c->pc;
    uint8_t op = rd_cpu(pce, pc);
    int mode = k_ram_opcodes[op].mode, size = k_ram_opcodes[op].size;
    uint8_t b[4] = { 0 };
    for (int k = 1; k < size && k < 4; k++)
        b[k] = rd_cpu(pce, (uint16_t)(pc + k));
    uint16_t w1 = (uint16_t)(b[1] | (b[2] << 8));
    Step st = { op, (uint8_t)mode, 0 };
    switch (mode) {
    case RM_IMM: st.opnd = b[1]; break;
    case RM_ZP: case RM_ZPX: case RM_ZPY: case RM_IZX: case RM_IZY: case RM_IZP: case RM_ZPREL:
        st.opnd = (uint16_t)(0x2000 | b[1]);
        break;
    case RM_ABS: case RM_ABSX: case RM_ABSY: st.opnd = w1; break;
    default: break;
    }
    uint8_t bank = c->mpr[pc >> 13];
    int g = alu_group(op);

    /* abs,X on the work RAM: the X of the frame */
    if (mode == RM_ABSX && w1 >= 0x2000 && w1 < 0x4000) {
        uint32_t key = ((uint32_t)bank << 16 | pc) + 1;
        XEntry *x = x_get(key);
        if (!x) {
            g_oom = 1;
            return;
        }
        x->op = op;
        x->base = w1;
        x->bits[c->x >> 3] |= (uint8_t)(1 << (c->x & 7));
    }

    /* the (zp) reads and writes: the TAM that mapped their bank */
    if (mode == RM_IZX || mode == RM_IZY || mode == RM_IZP) {
        uint8_t z = (uint8_t)(b[1] + (mode == RM_IZX ? c->x : 0));
        uint16_t ptr = (uint16_t)(rd_cpu(pce, (uint16_t)(0x2000 | z)) | (rd_cpu(pce, (uint16_t)(0x2000 | (uint8_t)(z + 1))) << 8));
        uint16_t target = (uint16_t)(ptr + (mode == RM_IZY ? c->y : 0));
        Key k;
        memset(&k, 0, sizeof(k));
        k.kind = K_IND;
        k.bank = bank;
        k.pc = pc;
        k.op = op;
        k.mode = (uint8_t)mode;
        k.opnd = st.opnd;
        k.slot = (uint8_t)(target >> 13);
        k.mpr = c->mpr[target >> 13];
        if (g_slot_tam[k.slot].kind) {
            k.tam_bank = g_slot_tam[k.slot].bank;
            k.tam_pc = g_slot_tam[k.slot].pc;
            k.tam_imm = g_slot_tam[k.slot].tam_imm;
            k.chain = g_slot_tam[k.slot].chain;
        }
        tab_add(&k);
    }

    /* the carry: who set it, for the instructions that use it */
    int shift = is_shift(op);
    if (g == 3 || g == 7 || shift == 2) {
        Key k;
        memset(&k, 0, sizeof(k));
        k.kind = K_CARRY;
        k.bank = bank;
        k.pc = pc;
        k.op = op;
        k.mode = (uint8_t)mode;
        k.opnd = st.opnd;
        if (g_carry_known) {
            k.chain.n = 1;
            k.chain.s[0] = g_carry;
        }
        tab_add(&k);
    }
    switch (op) {
    case 0x18: case 0x38: case 0xE0: case 0xE4: case 0xEC: case 0xC0: case 0xC4: case 0xCC:
        g_carry = st;
        g_carry_known = 1;
        break;
    case 0x28: case 0x40: /* PLP, RTI: from the stack */
        g_carry_known = 0;
        break;
    default:
        if (g == 3 || g == 6 || g == 7 || shift) {
            g_carry = st;
            g_carry_known = 1;
        }
        break;
    }

    /* stores and compares of A, X and Y, TAM */
    const Chain *reg = NULL;
    int store = 0;
    switch (op) {
    case 0x86: case 0x8E: case 0x96: reg = &g_xr; store = 1; break;
    case 0x84: case 0x8C: case 0x94: reg = &g_yr; store = 1; break;
    case 0xE0: case 0xE4: case 0xEC: reg = &g_xr; break;
    case 0xC0: case 0xC4: case 0xCC: reg = &g_yr; break;
    default:
        if (g == 4 || g == 6) {
            reg = &g_a;
            store = g == 4;
        }
        break;
    }
    if (reg) {
        Key k;
        memset(&k, 0, sizeof(k));
        k.kind = store ? K_STORE : K_CMP;
        k.bank = bank;
        k.pc = pc;
        k.op = op;
        k.mode = (uint8_t)mode;
        k.opnd = st.opnd;
        k.chain = *reg;
        tab_add(&k);
        /* a decrement to 0 or below of the same abs,X byte */
        if (g == 4 && mode == RM_ABSX && g_a.n >= 2 && g_a.s[0].mode == RM_ABSX && alu_group(g_a.s[0].op) == 5 &&
            g_a.s[0].opnd == w1) {
            int sbc = 0;
            for (int i = 1; i < g_a.n; i++)
                sbc |= alu_group(g_a.s[i].op) == 7;
            if (sbc && (c->a == 0 || !(c->p & HU_FLAG_C))) {
                uint32_t zk = (uint32_t)bank << 16 | pc;
                int zi = 0;
                while (zi < g_nzkeys && !(g_zkeys[zi].key == zk && g_zkeys[zi].base == w1))
                    zi++;
                if (zi == g_nzkeys && g_nzkeys < MAX_ZKEYS) {
                    g_zkeys[zi].key = zk;
                    g_zkeys[zi].base = w1;
                    g_nzkeys++;
                }
                long seen = zi < g_nzkeys ? g_zkeys[zi].n++ : MAX_Z;
                if (seen < MAX_Z) {
                    char line[96];
                    snprintf(line, sizeof(line), "Z %ld %02X:%04X $%04X x %u a %u c %d\n", g_frame, bank, pc, w1,
                             c->x, c->a, c->p & HU_FLAG_C ? 1 : 0);
                    text_add(&g_z, &g_zlen, &g_zcap, line);
                    g_nz++;
                } else if (zi == g_nzkeys) {
                    g_zdropped++;
                }
            }
        }
    } else if (op == 0x53) { /* TAM #imm: the slots of the set bits */
        Key k;
        memset(&k, 0, sizeof(k));
        k.kind = K_TAM;
        k.bank = bank;
        k.pc = pc;
        k.op = op;
        k.mode = (uint8_t)mode;
        k.opnd = st.opnd;
        k.tam_imm = b[1];
        k.chain = g_a;
        tab_add(&k);
        for (int s = 0; s < 8; s++)
            if (b[1] & (1 << s))
                g_slot_tam[s] = k;
    }

    /* what this instruction does to A */
    if (g == 5) {
        chain_start(st);
    } else if (g == 0 || g == 1 || g == 2 || g == 3 || g == 7) {
        chain_append(st);
    } else {
        switch (op) {
        case 0x0A: case 0x2A: case 0x4A: case 0x6A: case 0x1A: case 0x3A:
            chain_append(st);
            break;
        case 0x62: case 0x43: /* CLA, TMA */
            chain_start(st);
            break;
        case 0x8A: reg_copy(&g_a, &g_xr, st); break; /* TXA */
        case 0x98: reg_copy(&g_a, &g_yr, st); break; /* TYA */
        case 0xAA: reg_copy(&g_xr, &g_a, st); break; /* TAX */
        case 0xA8: reg_copy(&g_yr, &g_a, st); break; /* TAY */
        case 0x22: reg_swap(&g_a, &g_xr); break;     /* SAX */
        case 0x42: reg_swap(&g_a, &g_yr); break;     /* SAY */
        case 0x02: reg_swap(&g_xr, &g_yr); break;    /* SXY */
        case 0xA2: case 0xA6: case 0xAE: case 0xB6: case 0xBE: reg_start(&g_xr, st); break;
        case 0xA0: case 0xA4: case 0xAC: case 0xB4: case 0xBC: reg_start(&g_yr, st); break;
        case 0xE8: case 0xCA: reg_append(&g_xr, st); break;
        case 0xC8: case 0x88: reg_append(&g_yr, st); break;
        case 0x48: push(&g_a); break;  /* PHA */
        case 0xDA: push(&g_xr); break; /* PHX */
        case 0x5A: push(&g_yr); break; /* PHY */
        case 0x68: pull(&g_a, st); break;
        case 0xFA: pull(&g_xr, st); break;
        case 0x7A: pull(&g_yr, st); break;
        }
    }
}

/* ---- options, frames, file ---- */

int ys_data_flow_arg(int argc, char **argv, int *i)
{
    if (strcmp(argv[*i], "--data-flow") == 0) {
        if (*i + 1 >= argc) {
            printf("--data-flow needs a file\n");
            return -1;
        }
        g_path = argv[++*i];
        return 1;
    }
    if (strcmp(argv[*i], "--data-flow-watch") == 0) {
        if (*i + 1 >= argc) {
            printf("--data-flow-watch needs addresses\n");
            return -1;
        }
        const char *s = argv[++*i];
        while (*s) {
            char *end;
            unsigned long a = strtoul(s, &end, 16);
            if (end == s || a < 0x2000 || a > 0x3FFF || g_nwatch == MAX_WATCH) {
                printf("--data-flow-watch: bad address list %s (hex $2000-$3FFF, at most %d)\n", argv[*i], MAX_WATCH);
                return -1;
            }
            g_watch[g_nwatch++] = (uint16_t)a;
            s = *end == ',' ? end + 1 : end;
        }
        return 1;
    }
    return 0;
}

int ys_data_flow_setup(TraceRun *r)
{
    if (!g_path) {
        if (g_nwatch) {
            printf("--data-flow-watch needs --data-flow\n");
            return 1;
        }
        return 0;
    }
    if (r->lockstep) {
        printf("--data-flow does not work together with --lockstep\n");
        return 1;
    }
    g_main = r->pce;
    g_prev = r->pce->on_instruction;
    r->pce->on_instruction = on_instruction;
    return 0;
}

void ys_data_flow_frame(TraceRun *r, long frame)
{
    if (!g_path || g_oom)
        return;
    Pce *pce = r->pce;
    for (size_t i = 0; i < g_ntouched; i++) {
        XEntry *x = &g_x[g_touched[i]];
        int d = 0;
        for (int k = 0; k < 256; k++)
            if (x->bits[k >> 3] & (1 << (k & 7))) {
                d++;
                if (k < x->xmin)
                    x->xmin = k;
                if (k > x->xmax)
                    x->xmax = k;
            }
        x->frames++;
        if (d < x->dmin)
            x->dmin = d;
        if (d > x->dmax)
            x->dmax = d;
        memset(x->bits, 0, sizeof(x->bits));
        x->touched = 0;
    }
    g_ntouched = 0;
    for (int w = 0; w < g_nwatch; w++) {
        uint8_t v = pce->ram[g_watch[w] & 0x1FFF];
        if (g_watch_init && v != g_watch_prev[w]) {
            char line[64];
            snprintf(line, sizeof(line), "E %ld $%04X %u %u\n", frame, g_watch[w], g_watch_prev[w], v);
            text_add(&g_e, &g_elen, &g_ecap, line);
        }
        g_watch_prev[w] = v;
    }
    g_watch_init = 1;
    uint16_t mwr = pce->vdc.reg[9];
    int m = 0;
    while (m < g_nmwr && g_mwr[m].value != mwr)
        m++;
    if (m == g_nmwr && g_nmwr < 64)
        g_mwr[g_nmwr++].value = mwr;
    if (m < g_nmwr)
        g_mwr[m].frames++;
    g_frame = frame + 1;
}

static int cmp_entry(const void *a, const void *b)
{
    const Entry *x = *(const Entry *const *)a, *y = *(const Entry *const *)b;
    if (x->key.kind != y->key.kind)
        return x->key.kind - y->key.kind;
    if (x->key.bank != y->key.bank)
        return x->key.bank - y->key.bank;
    if (x->key.pc != y->key.pc)
        return x->key.pc - y->key.pc;
    return memcmp(&x->key, &y->key, sizeof(Key));
}

int ys_data_flow_done(TraceRun *r, long frames)
{
    (void)r;
    if (!g_path)
        return 0;
    if (g_oom) {
        printf("--data-flow: out of memory\n");
        return 1;
    }
    FILE *f = u8_fopen(g_path, "w");
    if (!f) {
        printf("--data-flow: could not write %s\n", g_path);
        return 1;
    }
    fprintf(f, "# --data-flow (tools/trace/ys_data_flow.c), %ld frames\n", frames);
    Entry **list = malloc((g_ntab ? g_ntab : 1) * sizeof(Entry *));
    if (!list) {
        fclose(f);
        return 1;
    }
    size_t n = 0;
    for (size_t i = 0; i < g_captab; i++)
        if (g_tab[i].used)
            list[n++] = &g_tab[i];
    qsort(list, n, sizeof(Entry *), cmp_entry);
    for (size_t i = 0; i < n; i++) {
        const Key *k = &list[i]->key;
        char ins[40], ch[400];
        Step self = { k->op, k->mode, k->opnd };
        instr_text(ins, sizeof(ins), self);
        chain_text(ch, sizeof(ch), &k->chain);
        switch (k->kind) {
        case K_IND:
            if (k->tam_pc || k->tam_bank)
                fprintf(f, "I %02X:%04X %s slot %u bank $%02X <- %02X:%04X TAM #$%02X <- %s = %llu\n", k->bank, k->pc, ins,
                        k->slot, k->mpr, k->tam_bank, k->tam_pc, k->tam_imm, ch, (unsigned long long)list[i]->count);
            else
                fprintf(f, "I %02X:%04X %s slot %u bank $%02X <- none = %llu\n", k->bank, k->pc, ins, k->slot, k->mpr,
                        (unsigned long long)list[i]->count);
            break;
        case K_TAM:
            fprintf(f, "T %02X:%04X TAM #$%02X <- %s = %llu\n", k->bank, k->pc, k->tam_imm, ch,
                    (unsigned long long)list[i]->count);
            break;
        default:
            fprintf(f, "%c %02X:%04X %s <- %s = %llu\n", k->kind, k->bank, k->pc, ins, ch,
                    (unsigned long long)list[i]->count);
            break;
        }
    }
    free(list);
    for (size_t i = 0; i < g_capx; i++) {
        const XEntry *x = &g_x[i];
        if (!x->key || !x->frames)
            continue;
        char ins[40];
        Step s = { x->op, RM_ABSX, x->base };
        instr_text(ins, sizeof(ins), s);
        fprintf(f, "X %02X:%04X %s frames %ld distinct %d-%d x %d-%d\n", (x->key - 1) >> 16, (x->key - 1) & 0xFFFF, ins,
                x->frames, x->dmin, x->dmax, x->xmin, x->xmax);
    }
    if (g_z)
        fputs(g_z, f);
    for (int z = 0; z < g_nzkeys; z++)
        fprintf(f, "Zn %02X:%04X $%04X %ld\n", g_zkeys[z].key >> 16, g_zkeys[z].key & 0xFFFF, g_zkeys[z].base, g_zkeys[z].n);
    if (g_zdropped)
        fprintf(f, "Z_dropped %ld (more than %d tables)\n", g_zdropped, MAX_ZKEYS);
    if (g_e)
        fputs(g_e, f);
    for (int m = 0; m < g_nmwr; m++)
        fprintf(f, "M $%04X %ld\n", g_mwr[m].value, g_mwr[m].frames);
    fclose(f);
    printf("data flow: %zu items, %zu abs,X instructions, %ld decrements to 0, %d MWR values; written %s\n", n, g_nx, g_nz,
           g_nmwr, g_path);
    return 0;
}
