"""The engine's walker and front-cell RAM found from the run's data flow (Phase 3C-8b, review_jp/06_phase3c_plan.md
chapter 15).

Input: a file of `--data-flow` (tools/trace/ys_data_flow.c) of a run with walking, fights and kills, written with
`--data-flow-watch <EXP>`, and the addresses already [C] in the edition (the anchors). The script derives the others
from what the game itself does with them (docs/ys_notes.md, "Walkers", "How the game builds the masks", "Enemies"):

  speed    the store to the accumulator `STA acc,X <- LDA V,X | ADC acc,X`                         -> V
  unit     the store to the accumulator `STA acc,X <- LDA acc,X | SBC U`                           -> U
  mask     the copy of the next step's mask `STA M,X <- LDA next,X` (abs,X, M != next)              -> M
  hp       the abs,X byte that a SBC took to 0 (Z lines), in the same frame as every rise of EXP of a kill,
           and only then                                                                           -> H
  hpmax    the byte HP is set from, `STA H,X <- LDA M,X`, which the game also copies next to HP
           (`STA b <- LDA H,X` and `STA b+1 <- LDA M,X`, the enemy bar)                            -> M
  front    the 16-bit compare of tile - base with the count: `CMP c+1 <- ... | SBC b+1` and
           `CPY c <- ... | SBC b`                                                                  -> base b, count c
  attr     the (zp),Y read in the bank that a TAM took from the attribute bank anchor              -> zp
  walkers  the CPX #n of the loop that looks for a free walker (`LDX #k | INX ...`) and then sets
           the walker -> character table                                                          -> n

Each value must come out as exactly one address; `--expect NAME=HEX` compares it (exit 1 if one differs or is not
found). The VDC MWR values (the background map size) are listed for the record.

    python tools/trace/engine_flow.py FLOW.txt --acc 2ADE --next 2BCE --actor 2736 --exp 2ABB --attr-bank 2C51
        [--expect speed=2A66 ...]
"""
import argparse
import re
import sys
from collections import defaultdict

LINE = re.compile(r"^([SKCTI]) (\S+) (.*?) <- (.*) = (\d+)$")


def hexa(s):
    return int(s.lstrip("$"), 16)


def read(path):
    flows, z, e, mwr = [], [], defaultdict(list), []
    for line in open(path, encoding="utf-8"):
        line = line.rstrip("\n")
        m = LINE.match(line)
        if m:
            flows.append((m.group(1), m.group(2), m.group(3), m.group(4), int(m.group(5))))
            continue
        t = line.split()
        if not t:
            continue
        if t[0] == "Z":  # Z frame code $base x X a A c C
            z.append((int(t[1]), t[2], hexa(t[3]), int(t[5]), int(t[7])))
        elif t[0] == "E":  # E frame $addr old new
            e[int(t[1])].append((hexa(t[2]), int(t[3]), int(t[4])))
        elif t[0] == "M":
            mwr.append((hexa(t[1]), int(t[2])))
    return flows, z, e, mwr


def one(found, name, why):
    vals = sorted(found)
    if len(vals) == 1:
        return vals[0], f"{name}: ${vals[0]:04X} ({why})"
    return None, f"{name}: {'not found' if not vals else 'more than one: ' + ', '.join(f'${v:04X}' for v in vals)} ({why})"


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("flow")
    ap.add_argument("--acc", required=True, help="walker accumulator (hex)")
    ap.add_argument("--next", required=True, help="walker next-step mask (hex)")
    ap.add_argument("--actor", required=True, help="walker -> character (hex)")
    ap.add_argument("--exp", required=True, help="the player's EXP, low byte (hex; also given to --data-flow-watch)")
    ap.add_argument("--attr-bank", required=True, help="bank of the front-cell attributes (hex)")
    ap.add_argument("--expect", nargs="*", default=[], help="NAME=HEX")
    a = ap.parse_args()
    acc, nxt, actor, exp, attr_bank = (int(v, 16) for v in (a.acc, a.next, a.actor, a.exp, a.attr_bank))
    flows, zs, es, mwr = read(a.flow)
    stores = [f for f in flows if f[0] == "S"]
    out = {}
    notes = []

    # speed and unit: the stores to the accumulator
    speed, unit = set(), set()
    for _, code, ins, src, n in stores:
        if ins != f"STA ${acc:04X},X":
            continue
        m = re.fullmatch(r"LDA \$([0-9A-F]{4}),X \| ADC \$%04X,X" % acc, src)
        if m:
            speed.add(int(m.group(1), 16))
        m = re.fullmatch(r"LDA \$%04X,X \| SBC \$([0-9A-F]{4})" % acc, src)
        if m:
            unit.add(int(m.group(1), 16))
    out["speed"], t = one(speed, "speed", f"STA ${acc:04X},X <- LDA V,X | ADC ${acc:04X},X")
    notes.append(t)
    out["unit"], t = one(unit, "unit", f"STA ${acc:04X},X <- LDA ${acc:04X},X | SBC U")
    notes.append(t)

    # mask: the copy of the next step's mask
    mask = set()
    for _, code, ins, src, n in stores:
        m = re.fullmatch(r"STA \$([0-9A-F]{4}),X", ins)
        if m and src == f"LDA ${nxt:04X},X" and int(m.group(1), 16) != nxt:
            mask.add(int(m.group(1), 16))
    out["mask"], t = one(mask, "mask", f"STA M,X <- LDA ${nxt:04X},X")
    notes.append(t)

    # hp: decrements to 0 that come with the rise of EXP of a kill, in the same frame
    exp_rise = {f for f, ch in es.items() if any(addr == exp and new != old for addr, old, new in ch)}
    by_base = defaultdict(list)
    for frame, code, base, x, val in zs:
        by_base[base].append(frame)
    hp = set()
    kills = 0
    for base, frames in by_base.items():
        if frames and all(f in exp_rise for f in frames):
            hp.add(base)
            kills = len(frames)
    out["hp"], t = one(hp, "hp", f"SBC to 0 with EXP rising in the same frame, {kills} kills")
    notes.append(t)

    # hpmax: HP is set from it, and the game copies both side by side (the enemy bar)
    hpmax = set()
    if out["hp"] is not None:
        h = out["hp"]
        set_from = set()
        for _, code, ins, src, n in stores:
            m = re.fullmatch(r"LDA \$([0-9A-F]{4}),X", src)
            if ins == f"STA ${h:04X},X" and m and int(m.group(1), 16) != h:
                set_from.add(int(m.group(1), 16))
        copies = defaultdict(set)  # destination -> source
        for _, code, ins, src, n in stores:
            m = re.fullmatch(r"STA \$([0-9A-F]{4})", ins)
            s = re.fullmatch(r"LDA \$([0-9A-F]{4}),X", src)
            if m and s:
                copies[int(m.group(1), 16)].add(int(s.group(1), 16))
        for dst, srcs in copies.items():
            if h in srcs:
                for cand in copies.get(dst + 1, ()):
                    if cand in set_from:
                        hpmax.add(cand)
    out["hpmax"], t = one(hpmax, "hpmax", "STA hp,X <- LDA M,X and the pair copy (b <- hp,X, b+1 <- M,X)")
    notes.append(t)

    # front: tile - base compared with the count, 16 bits
    compares = [f for f in flows if f[0] == "K"]
    hi = set()
    lo = set()
    for _, code, ins, src, n in compares:
        m = re.fullmatch(r"CMP \$([0-9A-F]{4})", ins)
        s = re.search(r"\| SBC \$([0-9A-F]{4})$", src)
        if m and s:
            hi.add((int(s.group(1), 16), int(m.group(1), 16)))
        m = re.fullmatch(r"CP[XY] \$([0-9A-F]{4})", ins)
        if m and s:
            lo.add((int(s.group(1), 16), int(m.group(1), 16)))
    pairs = {(b, c) for b, c in lo if (b + 1, c + 1) in hi}
    out["front_base"], t = one({b for b, c in pairs}, "front_base", "tile - base: SBC b, SBC b+1")
    notes.append(t)
    out["front_count"], t = one({c for b, c in pairs}, "front_count", "compared: CPY c, CMP c+1")
    notes.append(t)

    # attr: the (zp),Y read in the bank from the attribute bank anchor
    attr = set()
    for kind, code, ins, src, n in flows:
        m = re.fullmatch(r"LDA \(\$([0-9A-F]{4})\),Y slot \d+ bank \$[0-9A-F]{2}", ins)
        if kind == "I" and m and re.search(r"TAM #\$[0-9A-F]{2} <- LDA \$%04X$" % attr_bank, src):
            attr.add(int(m.group(1), 16))
    out["front_attr"], t = one(attr, "front_attr", f"LDA (zp),Y in the bank TAM took from ${attr_bank:04X}")
    notes.append(t)

    # walkers: the free-walker loop (CPX #n after LDX #k / INX), whose bank:page also stores the walker -> character
    xs = [l for l in open(a.flow, encoding="utf-8") if l.startswith("X ")]
    actor_pcs = set()
    for l in xs:
        t_ = l.split()
        if t_[2] == "STA" and t_[3] == f"${actor:04X},X":
            bank, pc = t_[1].split(":")
            actor_pcs.add((bank, int(pc, 16)))
    walkers = set()
    for _, code, ins, src, n in compares:
        m = re.fullmatch(r"CPX #\$([0-9A-F]{2})", ins)
        if not m or not re.fullmatch(r"LDX #\$[0-9A-F]{2}( \| INX)+( \| \.\.\.\d+)?", src):
            continue
        bank, pc = code.split(":")
        pc = int(pc, 16)
        if any(b == bank and 0 < p - pc < 0x80 for b, p in actor_pcs):
            walkers.add(int(m.group(1), 16))
    out["walkers"], t = one(walkers, "walkers", f"CPX #n of the free-walker loop before STA ${actor:04X},X")
    notes.append(t)

    for n in notes:
        print("engine flow: " + n)
    print("engine flow: VDC MWR " + ", ".join(f"${v:04X} ({c} frames)" for v, c in mwr))
    ok = True
    for e in a.expect:
        name, val = e.split("=")
        want = int(val, 16)
        if out.get(name) != want:
            got = out.get(name)
            print(f"FAILED: {name} is {'not found' if got is None else f'${got:04X}'}, expected ${want:04X}")
            ok = False
    print(f"engine_flow: {'OK' if ok else 'FAILED'}")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
