"""Checks RAM addresses of one edition against the USA one by running both (Phase 3C-2, review_jp/06_phase3c_plan.md
chapter 8).

Input: two files of `--ram-access` (tools/trace/ys_ram_watch.c), one per edition, and a list of addresses to check
(games/ys_jp/ram_check.txt). Method (decided 2026-12-18, the user's answers):

1. Pairing. Each recorded instruction has its code bytes. From them the script decodes up to 8 instructions
   (PCERecomp's opcode table), stopping after a JMP, BRA, RTS, RTI or BRK (what follows is other code), and keeps
   their "skeleton": opcodes, immediates, zero-page operands and branch offsets as they are, every 16-bit operand
   (absolute addresses, JSR/JMP targets, block transfers) masked. Instructions of the same physical bank with the
   same skeleton in both runs are paired when the skeleton is there only once in each edition (among the
   instructions that touched RAM in the run). Copies of the same code are not paired: their order is not the same in
   both editions (bank $80, 2026-12-18: four copies of STZ $2EE9.. / STZ $2F12.. in another order). Tier 2, for what
   tier 1 left: the same with the immediates masked too (an immediate can be the byte of a RAM address:
   LDA #$BF / STA $10 / LDA #$2A / STA $11). Tier 3, for what is still left (short code that is there many times):
   by position. The paired instructions of the same bank within ANCHOR bytes before and after a USA instruction are
   anchors; each says where its JP instruction should be (the JP anchor + the same distance). When every anchor in
   range says the same place, and the JP instruction there is unpaired and has the same tier 2 skeleton, they pair.
2. An address. The USA byte A and its candidate A' are [C] when: some USA instruction has A as its operand; every
   USA instruction with operand A has a pair whose operand is A'; and every JP instruction with operand A' has a pair
   whose operand is A. Anything else is [U], with the reason (not reached, an instruction without a pair, a pair with
   another operand).
   "Operand" = the address written in the instruction (abs, abs,X, abs,Y, TST, zero page as $20xx, JMP pointer), not
   the address the index or the pointer gave.
3. The bands (03 6.1): for every pair whose operands are both in RAM, delta = JP operand - USA operand. The script
   lists the runs of equal delta over the USA addresses, the points where it changes and the addresses with more than
   one delta.
4. The checks of the method itself (exit 1 when one fails): a hook pair of 03 chapter 5 (`hook` lines) that both
   runs executed must not be paired with any other instruction; a `ram` line marked C (03: [C] by signature) must not
   meet a pair whose operand is another address; two pairs must not give one USA address two deltas. Without a pair (not unique, not reached) is "not checked", not a
   failure.

    python tools/trace/ram_match.py USA.txt JP.txt [--check games/ys_jp/ram_check.txt] [--out REPORT.md]
"""
import argparse
import os
import sys
from collections import defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
import pcerecomp_dir  # noqa: E402

sys.path.insert(0, os.path.join(pcerecomp_dir.PCERECOMP, "tools", "recomp"))
from pcerecomp.opcodes import OPCODES  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(HERE))
SKELETON_INSTRUCTIONS = 8
ANCHOR = 128  # bytes, tier 3
WORD_MODES = {"abs", "absx", "absy", "ind", "indx"}       # operand bytes 1-2
IMM_WORD_MODES = {"immabs", "immabsx"}                    # operand bytes 2-3
ZP_MODES = {"zp", "zpx", "zpy", "izx", "izy", "izp", "zprel"}  # byte 1
IMM_ZP_MODES = {"immzp", "immzpx"}                         # byte 2


class Run:
    def __init__(self, path):
        self.codes = {}                 # id -> (bank, pc, bytes)
        self.access = defaultdict(set)  # id -> {(address, 'R'|'W')}
        with open(path, encoding="utf-8") as f:
            for line in f:
                p = line.split()
                if not p or p[0].startswith("#"):
                    continue
                if p[0] == "C":
                    self.codes[int(p[1])] = (int(p[2], 16), int(p[3], 16),
                                             bytes.fromhex(p[4]) if len(p) > 4 else b"")
                elif p[0] == "A":
                    self.access[int(p[1])].add((int(p[2], 16), p[3]))
        self.operand = {i: operand(b) for i, (_, _, b) in self.codes.items()}
        self.by_skel = [defaultdict(list), defaultdict(list)]  # tier 1, tier 2
        for i, (bank, pc, b) in sorted(self.codes.items(), key=lambda kv: (kv[1][0], kv[1][1], kv[0])):
            for tier in (0, 1):
                sk = skeleton(b, tier == 1)
                if sk is not None:
                    self.by_skel[tier][(bank, sk)].append(i)


END_FLOWS = {"jump", "jump_ind", "return", "brk", "illegal"}


def skeleton(code, mask_imm=False):
    """The instruction and the next ones with the 16-bit operands masked (and the immediates, with mask_imm);
    None if not even the first is whole."""
    out, k, n = [], 0, 0
    while n < SKELETON_INSTRUCTIONS and k < len(code):
        op = OPCODES[code[k]]
        if k + op.size > len(code):
            break
        b = list(code[k:k + op.size])
        if op.mode in WORD_MODES:
            b[1] = b[2] = None
        elif op.mode in IMM_WORD_MODES:
            b[2] = b[3] = None
        elif op.mode == "block":
            b[1:7] = [None] * 6
        if mask_imm and op.mode in ("imm", "immzp", "immzpx", "immabs", "immabsx"):
            b[1] = None
        out.append(tuple(b))
        k += op.size
        n += 1
        if op.flow in END_FLOWS:
            break
    return tuple(out) if out else None


def operand(code):
    """The RAM-space address written in the first instruction ($20xx for zero page), or None."""
    if not code:
        return None
    op = OPCODES[code[0]]
    if len(code) < op.size:
        return None
    if op.mode in WORD_MODES and op.mnemonic != "JSR" and not (op.mnemonic == "JMP" and op.mode == "abs"):
        return code[1] | code[2] << 8
    if op.mode in IMM_WORD_MODES:
        return code[2] | code[3] << 8
    if op.mode in ZP_MODES:
        return 0x2000 | code[1]
    if op.mode in IMM_ZP_MODES:
        return 0x2000 | code[2]
    return None


def pairs(usa, jp):
    """USA id -> JP id and JP id -> USA id, for skeletons there once in the same bank of both runs."""
    u2j, j2u = {}, {}
    for tier in (0, 1):
        for key, uids in usa.by_skel[tier].items():
            jids = jp.by_skel[tier].get(key, [])
            if len(uids) != 1 or len(jids) != 1 or uids[0] in u2j or jids[0] in j2u:
                continue
            u2j[uids[0]] = jids[0]
            j2u[jids[0]] = uids[0]
    # tier 3: by position next to the pairs of tiers 1 and 2 (not next to the pairs of tier 3 itself)
    anchors = defaultdict(list)  # bank -> [(USA pc, JP pc)]
    for i, j in u2j.items():
        anchors[usa.codes[i][0]].append((usa.codes[i][1], jp.codes[j][1]))
    jp_at = defaultdict(list)
    for j, (bank, pc, _) in jp.codes.items():
        jp_at[(bank, pc)].append(j)
    found = {}
    for i, (bank, pc, b) in usa.codes.items():
        if i in u2j:
            continue
        places = {jpc + (pc - upc) for upc, jpc in anchors.get(bank, []) if abs(pc - upc) <= ANCHOR}
        if len(places) != 1:
            continue
        sk = skeleton(b, True)
        cand = [j for j in jp_at.get((bank, places.pop()), [])
                if j not in j2u and skeleton(jp.codes[j][2], True) == sk]
        if len(cand) == 1:
            found.setdefault(cand[0], []).append(i)
    for j, ids in found.items():
        if len(ids) == 1:
            u2j[ids[0]] = j
            j2u[j] = ids[0]
    return u2j, j2u


def read_check(path):
    rams, hooks = [], []
    with open(path, encoding="utf-8") as f:
        for line in f:
            line = line.split("#", 1)[0].strip() if not line.lstrip().startswith("ram") and \
                not line.lstrip().startswith("hook") else line.strip()
            p = line.split()
            if not p:
                continue
            if p[0] == "ram":
                rams.append((int(p[1], 16), int(p[2]), int(p[3], 16), p[4], " ".join(p[5:])))
            elif p[0] == "hook":
                hooks.append((int(p[1], 16), int(p[2], 16), int(p[3], 16), " ".join(p[4:])))
    return rams, hooks


def where(run, i):
    bank, pc, _ = run.codes[i]
    return f"{bank:02X}:{pc:04X}"


def check_byte(usa, jp, u2j, j2u, a, a2):
    """[C] or [U] for the USA byte a and the JP byte a2, with the reason."""
    us = [i for i, op in usa.operand.items() if op == a]
    js = [i for i, op in jp.operand.items() if op == a2]
    if not us and not js:
        return "U", "not reached in either run", 0
    if not us:
        return "U", f"not reached in the USA run (JP: {len(js)})", 0
    if not js:
        return "U", f"not reached in the JP run (USA: {len(us)})", 0
    bad = []
    for i in us:
        j = u2j.get(i)
        if j is None:
            bad.append(f"USA {where(usa, i)} without a pair")
        elif jp.operand[j] != a2:
            bad.append(f"USA {where(usa, i)} -> JP {where(jp, j)} uses ${jp.operand[j]:04X}")
    for j in js:
        i = j2u.get(j)
        if i is None:
            bad.append(f"JP {where(jp, j)} without a pair")
        elif usa.operand[i] != a:
            bad.append(f"JP {where(jp, j)} <- USA {where(usa, i)} uses ${usa.operand[i]:04X}")
    if bad:
        return "U", "; ".join(bad[:4]) + (f" (+{len(bad) - 4})" if len(bad) > 4 else ""), len(us)
    return "C", f"{len(us)} instruction(s), all paired", len(us)


def bands(usa, jp, u2j):
    deltas = defaultdict(set)  # USA operand -> {delta}
    banks = defaultdict(set)   # USA operand -> {physical bank of the code}
    for i, j in u2j.items():
        a, b = usa.operand[i], jp.operand[j]
        if a is not None and b is not None and 0x2000 <= a < 0x4000 and 0x2000 <= b < 0x4000:
            deltas[a].add(b - a)
            banks[a].add(usa.codes[i][0])
    return deltas, banks


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("usa")
    ap.add_argument("jp")
    ap.add_argument("--check", default=os.path.join(ROOT, "games", "ys_jp", "ram_check.txt"))
    ap.add_argument("--out", help="also write the report (Markdown) here")
    a = ap.parse_args()

    usa, jp = Run(a.usa), Run(a.jp)
    u2j, j2u = pairs(usa, jp)
    rams, hooks = read_check(a.check)
    lines, failed = [], 0

    lines.append(f"USA: {len(usa.codes)} instructions; JP: {len(jp.codes)}; pairs: {len(u2j)}")
    lines.append("")
    lines.append("## hook pairs (03 chapter 5)")
    lines.append("")
    lines.append("| bank | USA | JP | name | result |")
    lines.append("|---|---|---|---|---|")
    for bank, upc, jpc, name in hooks:
        ui = [i for i, (b, pc, _) in usa.codes.items() if b == bank and pc == upc]
        ji = [i for i, (b, pc, _) in jp.codes.items() if b == bank and pc == jpc]
        # only the code of the hook: other programs loaded at the same place are other instructions
        sks = {skeleton(usa.codes[i][2], True) for i in ui} & {skeleton(jp.codes[j][2], True) for j in ji}
        ui = [i for i in ui if skeleton(usa.codes[i][2], True) in sks]
        ji = [j for j in ji if skeleton(jp.codes[j][2], True) in sks]
        if not ui or not ji:
            res = "not run in both (or other code there)"
        elif any(u2j.get(i, -1) not in ji for i in ui if i in u2j) or \
                any(j2u.get(j, -1) not in ui for j in ji if j in j2u):
            res = "WRONG PAIR"
            failed += 1
        elif any(u2j.get(i) in ji for i in ui):
            res = "paired"
        else:
            res = "no pair (not checked)"
        lines.append(f"| {bank:02X} | {upc:04X} | {jpc:04X} | {name} | {res} |")

    lines.append("")
    lines.append("## addresses (03 6.2, 5.5, 5.8)")
    lines.append("")
    lines.append("| USA | JP | 03 | name | result | why |")
    lines.append("|---|---|---|---|---|---|")
    for first, count, jfirst, status, name in rams:
        for k in range(count):
            res, why, n = check_byte(usa, jp, u2j, j2u, first + k, jfirst + k)
            if status == "C" and " uses $" in why:
                failed += 1
                why += " **(was [C] by signature)**"
            lines.append(f"| ${first + k:04X} | ${jfirst + k:04X} | {status} | {name} | **{res}** | {why} |")

    deltas, banks = bands(usa, jp, u2j)
    lines.append("")
    lines.append("## bands: JP operand - USA operand over the paired instructions")
    lines.append("")
    runs = []
    for addr in sorted(deltas):
        d = deltas[addr]
        key = next(iter(d)) if len(d) == 1 else None
        if runs and runs[-1][2] == key and key is not None:
            runs[-1][1] = addr
            runs[-1][3] += 1
            runs[-1][4] |= banks[addr]
        else:
            runs.append([addr, addr, key, 1, set(banks[addr])])
    lines.append("The code banks: $00-$03 System Card, $80-$87 the game (CD RAM), $F8 code running in the work RAM.")
    lines.append("")
    lines.append("| USA from | USA to | delta | addresses seen | code banks |")
    lines.append("|---|---|---|---|---|")
    for lo, hi, d, n, bk in runs:
        ds = f"{d:+d}" if d is not None else "several: " + ", ".join(f"{x:+d}" for x in sorted(deltas[lo]))
        lines.append(f"| ${lo:04X} | ${hi:04X} | {ds} | {n} | {' '.join(f'{b:02X}' for b in sorted(bk))} |")

    several = [x for x in sorted(deltas) if len(deltas[x]) > 1]
    if several:  # two pairs disagree about one address: one of them is wrong (the pairing failed)
        failed += len(several)
        lines.append("")
        lines.append("**pairs that disagree** (a wrong pair): " + ", ".join(f"${x:04X}" for x in several))
    text = "\n".join(lines) + "\n"
    print(text)
    if a.out:
        with open(a.out, "w", encoding="utf-8") as f:
            f.write(text)
    print("ram_match: OK" if not failed else f"ram_match: {failed} check(s) failed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
