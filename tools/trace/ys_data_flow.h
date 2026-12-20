/*
 * --data-flow FILE: where the values the game stores come from (Phase 3C-8b, review_jp/06_phase3c_plan.md chapter 15).
 *
 * Before each instruction (pce->on_instruction, in the interpreter and in the recompiled code) the instruction is
 * decoded (tools/trace/ys_ram_opcodes.h) and three things are followed through the run:
 *   - the registers A, X and Y: the instructions that made their values since they were last loaded (LDA, then ADC,
 *     SBC, AND, ORA, EOR, shifts, INC/DEC; LDX/LDY, INX...; the transfers TAX, SAY... carry them; PHA/PLA, PHX/PLX,
 *     PHY/PLY keep them, also across interrupts), written down at each store and compare and at TAM;
 *   - the carry: the instruction that set it last (CMP, CPX, CPY, ADC, SBC, shifts, CLC, SEC), written down at each
 *     ADC, SBC, ROL, ROR;
 *   - the (zp) and (zp),Y reads: which TAM mapped the bank they land in, with that TAM's accumulator.
 * Per frame it also notes the indexes X of the abs,X instructions on the work RAM, the stores of A whose value came
 * from the same abs,X byte minus something and reached 0 or borrowed, the bytes given with --data-flow-watch that
 * changed, and the VDC memory width register (MWR, register 9: the size of the background map).
 * Reads no profile: it works for every edition. The script tools/trace/engine_flow.py reads the file.
 */
#ifndef YS_DATA_FLOW_H
#define YS_DATA_FLOW_H

#include "pce_trace.h"

/* Help text of the options, for TraceExt.help. */
#define YS_DATA_FLOW_HELP \
    "  --data-flow FILE       where the stored values come from: accumulator, carry, TAM of the (zp) reads,\n" \
    "                         abs,X indexes per frame, decrements to 0, VDC MWR (tools/trace/ys_data_flow.c;\n" \
    "                         read by tools/trace/engine_flow.py)\n" \
    "  --data-flow-watch A[,A...]  with --data-flow: the frames where these RAM bytes (hex) changed\n"

/* Option argv[*i] (TraceExt.arg): 1 = one of ours, 0 = not ours, -1 = error. */
int ys_data_flow_arg(int argc, char **argv, int *i);
/* Chains pce->on_instruction (calls the previous observer too). Nonzero = error. */
int ys_data_flow_setup(TraceRun *r);
/* End of a console frame. */
void ys_data_flow_frame(TraceRun *r, long frame);
/* Writes the file. Nonzero = error. */
int ys_data_flow_done(TraceRun *r, long frames);

#endif
