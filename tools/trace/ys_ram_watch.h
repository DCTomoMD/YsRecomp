/*
 * --ram-access FILE: which instructions read and write the work RAM (Phase 3C-2, review_jp/06_phase3c_plan.md).
 *
 * Before each instruction (pce->on_instruction, in the interpreter and in the recompiled code) the instruction is
 * decoded (tools/trace/ys_ram_opcodes.h, generated from PCERecomp's opcode table) and the addresses it will touch are
 * computed from the registers, as the interpreter does (huc6280_exec.h). Every access that lands on the work RAM
 * (physical banks $F8-$FB, one 8 KB RAM in pce_bus_read/pce_bus_write) is counted per instruction, with the address in
 * the CPU's usual view ($2000-$3FFF). The code bytes of each instruction are written too, so that a script can pair the
 * instructions of two editions (tools/trace/ram_match.py). Reads no profile: it works for every edition.
 */
#ifndef YS_RAM_WATCH_H
#define YS_RAM_WATCH_H

#include "pce_trace.h"

/* Help text of the option, for TraceExt.help. */
#define YS_RAM_WATCH_HELP \
    "  --ram-access FILE      which instructions read and write the work RAM ($2000-$3FFF; physical banks\n" \
    "                         $F8-$FB): per instruction its code bytes and, per RAM byte, how many reads and\n" \
    "                         writes (tools/trace/ys_ram_watch.c; read by tools/trace/ram_match.py)\n"

/* Option argv[*i] (TraceExt.arg): 1 = it was --ram-access, 0 = not ours, -1 = error. */
int ys_ram_watch_arg(int argc, char **argv, int *i);
/* After the extension's own setup: chains pce->on_instruction (calls the previous observer too). Nonzero = error. */
int ys_ram_watch_setup(TraceRun *r);
/* Writes the file. Nonzero = error. */
int ys_ram_watch_done(TraceRun *r, long frames);

#endif
