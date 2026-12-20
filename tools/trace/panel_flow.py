"""The HUD panel's values from what the game writes on it (Phase 3C-8c, review_jp/06_phase3c_plan.md chapter 16).

Reads the --panel-flow file of a trace (tools/trace/ys_panel_flow.c: the panel's map cells when they change, with the RAM
of --panel-flow-ram, and who wrote each cell) and its --data-flow file (tools/trace/ys_data_flow.c), and derives, from
the edition's [C] anchors (GOLD, EXP and H.P in RAM), the values of the profile's panel part:
  1. the digit tiles: the 5 cells whose words are D + the decimal digits of GOLD (D the same in all frames, GOLD taking
     more than one value). Frames whose digit cells are all D are the panel being drawn (the label routine writes a
     template with 0 in the numbers, the numbers come the next frames, maybe before the RAM holds them: the load
     screen passes each save through it, app/ys_panel.h): counted apart. Frames of the panel = the others whose text row
     has GOLD's digits; the rest (other screens there) must have no cell in D..D+9;
  2. the numbers: the runs of digit tiles in the text row, the same columns in every frame of the panel; for each run, the
     RAM bytes (little-endian, the width the module reads: 1 for the max H.P, 3 for the next level, 1, 3, 2 for the
     anchors) whose decimal value is that run's in every frame. A byte the game copies from another candidate (a
     --data-flow store "STA <it> <- LDA <other>") is a copy, not the value: dropped. Each run must have one address;
     the runs right of a separator ("/") are the maximum (after H.P) and the next level (after EXP);
  3. the labels: the cells left of each run up to the previous blank, the same in every frame; tile_h, tile_e, tile_g
     are the 1st cell of the label before the H.P, EXP and GOLD runs; the label range is the smallest and largest label
     cell seen; the blank is the cell between the groups; the slash the separator cell; tile_m (M.P) is not in Ys I and
     stays UNKNOWN unless the run shows a 4th label;
  4. the bars (the row 2 of the panel, the player's): the side cell left of the bar's 1st inner cell (YS_BAR_FIRST_COL,
     the same in every frame); in each frame, with H.P h and max m from 2, the inner cell i is the "left" tile when
     8 * (i + 1) <= h and the "lost" tile when h <= 8 * i and 8 * (i + 1) <= m: each must be one tile in all frames;
  5. who writes them: the writers (--panel-flow W lines) of the text row and of the bars, with the --data-flow chains of
     the store of their low byte (the game's own conversion: ASCII through a table, the bar's tile table).
Prints "panel flow: <name> <value>" lines and compares them with --expect NAME=VALUE (decimal tiles, hex addresses).
Exit code: 0 = all as expected, 1 = a value not found, not unique or other than expected.

Usage: python tools/trace/panel_flow.py <panel_flow.txt> <data_flow.txt> --ram RANGES --gold HEX --exp HEX --hp HEX
           [--bar-first-col N] [--expect NAME=VALUE ...]
"""
import argparse
import re
import sys

COLS = 40


def parse_ranges(text):
    out = []
    for part in text.split(","):
        a, _, b = part.partition("-")
        out.append((int(a, 16), int(b or a, 16)))
    return out


def load(path, ranges):
    frames, writers = [], []
    addrs = [a for lo, hi in ranges for a in range(lo, hi + 1)]
    with open(path, encoding="utf-8") as f:
        for line in f:
            t = line.split()
            if t[0] == "F":
                fr = int(t[1])
                if t[2] == "-":
                    frames.append((fr, None, None, None, None))
                    continue
                body = line.split(None, 2)[2].split("|")
                rows = [[int(w, 16) for w in body[k].split()] for k in range(3)]
                raw = body[3].strip()
                ram = {a: int(raw[2 * k:2 * k + 2], 16) for k, a in enumerate(addrs)}
                frames.append((fr, rows[0], rows[1], rows[2], ram))
            elif t[0] == "W":
                writers.append((t[1], t[2], int(t[3]), t[4], int(t[5]), t[6:]))
    return frames, writers, addrs


def value(ram, a, n):
    if any(a + k not in ram for k in range(n)):
        return None
    return sum(ram[a + k] << (8 * k) for k in range(n))


def digits(v, n):
    return [int(c) for c in str(v).zfill(n)[-n:]] if v is not None and len(str(v)) <= n else None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("panel_flow")
    ap.add_argument("data_flow")
    ap.add_argument("--ram", required=True)
    ap.add_argument("--gold", required=True)
    ap.add_argument("--exp", required=True)
    ap.add_argument("--hp", required=True)
    ap.add_argument("--bar-first-col", type=int, default=8)
    ap.add_argument("--expect", nargs="*", default=[])
    a = ap.parse_args()
    ranges = parse_ranges(a.ram)
    frames, writers, addrs = load(a.panel_flow, ranges)
    gold, exp, hp = int(a.gold, 16), int(a.exp, 16), int(a.hp, 16)
    found, fails = {}, []

    def say(name, v, note=""):
        found[name] = v
        shown = f"{v:X}" if isinstance(v, int) and name.endswith("addr") else str(v)
        print(f"panel flow: {name} {shown}{note}")

    valid = [f for f in frames if f[1] is not None]
    # 1. digit tiles from GOLD (frames with GOLD above 0: the template's zeros below cannot match)
    seen = {}
    for fr, r0, _, _, ram in valid:
        d = digits(value(ram, gold, 2), 5)
        if d is None or not any(d):
            continue
        for c in range(COLS - 4):
            base = (r0[c + 4] & 0xFFF) - d[4]
            if all((r0[c + k] & 0xFFF) == base + d[k] for k in range(5)):
                seen.setdefault((c, base), []).append(fr)
    if not seen:
        print("FAILED: no 5 cells with GOLD's digits")
        return 1
    (gcol, dbase), _ = max(seen.items(), key=lambda kv: len(kv[1]))

    def digit_cells(r0):
        return [w & 0xFFF for w in r0 if dbase <= (w & 0xFFF) <= dbase + 9]

    # the panel being drawn: the label routine writes a template whose numbers are all 0, the numbers come the next
    # frames (the RAM may not hold them yet: the load screen passes each save through it); a shown panel has a max H.P
    zeros = [f[0] for f in valid if digit_cells(f[1]) and all(t == dbase for t in digit_cells(f[1]))]
    panel, others = [], []
    for f in valid:
        if f[0] in zeros:
            continue
        d = digits(value(f[4], gold, 2), 5)
        ok = d is not None and all((f[1][gcol + k] & 0xFFF) == dbase + d[k] for k in range(5))
        (panel if ok else others).append(f)
    golds = {value(f[4], gold, 2) for f in panel}
    say("tile_digit_first", dbase, f" (GOLD at columns {gcol}-{gcol + 4} in {len(panel)} panel changes, "
                                   f"{len(golds)} GOLD values)")
    if len(golds) < 2:
        fails.append("GOLD did not change: the digit tiles are not shown by the run")
    bad = [f[0] for f in others if digit_cells(f[1])]
    print(f"panel flow: changes on whole cells {len(valid)}: with the numbers {len(panel)}, the template's zeros "
          f"{len(zeros)}{' (frames ' + ' '.join(map(str, zeros)) + ')' if zeros else ''}, other screens "
          f"{len(others)} (with a digit tile {len(bad)}{', 1st at frame %d' % bad[0] if bad else ''})")
    if bad:
        fails.append(f"{len(bad)} changes have digit tiles other than GOLD's")

    # 2. runs of digits, the same columns in every panel frame
    def is_digit(w):
        return dbase <= (w & 0xFFF) <= dbase + 9

    def runs_of(r0):
        out, c = [], 0
        while c < COLS:
            if is_digit(r0[c]):
                s = c
                while c < COLS and is_digit(r0[c]):
                    c += 1
                out.append((s, c - 1))
            else:
                c += 1
        return out

    runs = runs_of(panel[0][1])
    if any(runs_of(f[1]) != runs for f in panel):
        fails.append("the digit runs are not in the same columns in every panel frame")
    copies = set()
    with open(a.data_flow, encoding="utf-8") as f:
        for line in f:
            m = re.match(r"S \S+ ST[AXY] \$([0-9A-F]{4}) <- LD[AXY] \$([0-9A-F]{4}) =", line)
            if m:
                copies.add((int(m.group(1), 16), int(m.group(2), 16)))
    widths = {}
    for s, e in runs:
        n = e - s + 1
        cands = []
        for width in (1, 2, 3):
            for addr in addrs:
                if all(value(f[4], addr, width) is not None and
                       [(f[1][c] & 0xFFF) - dbase for c in range(s, e + 1)] == digits(value(f[4], addr, width), n)
                       for f in panel):
                    cands.append((addr, width))
        vals = {tuple(f[1][s:e + 1]) for f in panel}
        addrs_found = sorted({c[0] for c in cands})
        kept = [x for x in addrs_found if not any((x, o) in copies for o in addrs_found if o != x)]
        widths[(s, e)] = (kept, cands, len(vals))
    # name the runs: the anchors, then the run right of a separator
    names = {}
    for (s, e), (kept, cands, nv) in widths.items():
        for name, addr in (("hp", hp), ("exp", exp), ("gold", gold)):
            if addr in kept:
                names[(s, e)] = name
    sep = {}
    for (s, e) in widths:
        if (s, e) in names:
            continue
        left = [r for r in widths if r[1] == s - 2]
        if left and left[0] in names:
            sep[(s, e)] = s - 1
            names[(s, e)] = {"hp": "hp_max", "exp": "next_level"}.get(names[left[0]], "?")
    want_width = {"hp_max": 1, "next_level": 3}
    for (s, e), (kept, cands, nv) in sorted(widths.items()):
        name = names.get((s, e), "?")
        ok = [x for x in kept if (x, want_width.get(name, 0)) in cands] if name in want_width else kept
        dropped = sorted(set(c[0] for c in cands) - set(kept))
        print(f"panel flow: run columns {s}-{e} ({nv} values): {name}; RAM "
              f"{' '.join('%X' % x for x in ok) or 'none'}"
              f"{' (copies dropped: ' + ' '.join('%X' % x for x in dropped) + ')' if dropped else ''}")
        if name in want_width:
            if len(ok) != 1:
                fails.append(f"{name}: {len(ok)} addresses")
            else:
                say(name + "_addr", ok[0], f" ({nv} values)")
            if nv < 2:
                fails.append(f"{name}: one value only in the run")
    if set(names.values()) < {"hp", "exp", "gold", "hp_max", "next_level"}:
        fails.append(f"runs named {sorted(names.values())}")
    seps = {(panel[0][1][c] & 0xFFF) for c in sep.values()}
    if len(seps) != 1 or any((f[1][c] & 0xFFF) not in seps for f in panel for c in sep.values()):
        fails.append("the separator is not one tile")
    else:
        say("tile_slash", seps.pop())
        say("tile_digit_last", found["tile_slash"])

    # 3. labels
    r0 = panel[0][1]
    run_starts = {s: names.get((s, e)) for (s, e) in widths}
    blanks = set()
    labels = {}
    groups = []
    c = 0
    while c < COLS:
        w = r0[c] & 0xFFF
        if not is_digit(r0[c]) and c not in sep.values():
            s = c
            while c < COLS and not is_digit(r0[c]) and c not in sep.values():
                c += 1
            groups.append((s, c - 1))
        else:
            c += 1
    for s, e in groups:
        cells = [r0[k] & 0xFFF for k in range(s, e + 1)]
        nxt = run_starts.get(e + 1)
        # the group before a run: blank(s), then the label, then one blank before the digits
        body = cells[:-1] if nxt else cells
        lead = 0
        while lead < len(body) and body[lead] == (cells[-1] if nxt else -1):
            lead += 1
        if nxt:
            blanks.add(cells[-1])
            label = body[lead:]
            labels[nxt] = label
    if any(tuple(f[1]) != tuple(panel[0][1]) and [(f[1][k] & 0xFFF) for k in range(COLS) if not is_digit(f[1][k])] !=
           [(r0[k] & 0xFFF) for k in range(COLS) if not is_digit(r0[k])] for f in panel):
        fails.append("the label cells change between panel frames")
    if len(blanks) != 1:
        fails.append(f"blank: {sorted(blanks)}")
    else:
        say("tile_blank", blanks.pop())
    for name, key in (("hp", "tile_h"), ("exp", "tile_e"), ("gold", "tile_g")):
        if not labels.get(name):
            fails.append(f"no label before {name}")
        else:
            say(key, labels[name][0], f" (label {' '.join(map(str, labels[name]))})")
    alll = [t for v in labels.values() for t in v]
    if alll:
        say("tile_label_first", min(alll))
        say("tile_label_last", max(alll), " (the labels of this run)")
    print("panel flow: tile_m UNKNOWN (no M.P label in the run)" if len(labels) < 4 else
          f"panel flow: a 4th label {labels}")

    # 4. bars (row 2: the player's)
    bfc = a.bar_first_col
    sides = {f[2][bfc - 1] & 0xFFF for f in panel}
    if len(sides) != 1:
        fails.append(f"bar side: {sorted(sides)}")
    else:
        say("tile_bar_side", sides.pop())
    left, lost = {}, {}
    hpmax_addr = found.get("hp_max_addr")
    for f in panel:
        h = value(f[4], hp, 1)
        m = value(f[4], hpmax_addr, 1) if hpmax_addr is not None else None
        if h is None or m is None:
            continue
        for i in range(COLS - bfc):
            t = f[2][bfc + i] & 0xFFF
            if 8 * (i + 1) <= h:
                left[t] = left.get(t, 0) + 1
            elif h <= 8 * i and 8 * (i + 1) <= m:
                lost[t] = lost.get(t, 0) + 1
    for name, d in (("tile_bar_yellow", left), ("tile_bar_red", lost)):
        if len(d) != 1:
            fails.append(f"{name}: {d}")
        else:
            t, n = next(iter(d.items()))
            say(name, t, f" ({n} cells)")

    # 5. writers
    text_w = sorted({(w[0], w[1]) for w in writers if w[2] == 0 and any(
        dbase <= (int(v.split(":")[0], 16) & 0xFFF) <= dbase + 9 for v in w[5] if ":" in v)})
    bar_w = sorted({(w[0], w[1]) for w in writers if w[2] == 2 and any(
        (int(v.split(":")[0], 16) & 0xFFF) in (found.get("tile_bar_yellow"), found.get("tile_bar_red"))
        for v in w[5] if ":" in v)})
    chains = {}
    with open(a.data_flow, encoding="utf-8") as f:
        for line in f:
            t = line.split(None, 2)
            if t[0] == "S":
                chains.setdefault(t[1], []).append(t[2].strip())
    for what, ws in (("digits", text_w), ("bars", bar_w)):
        for code, low in ws:
            print(f"panel flow: {what} written by {code}, low byte by {low}: "
                  f"{' ; '.join(chains.get(low, ['(no chain)']))}")
        if not ws:
            fails.append(f"no writer of the {what}")

    for e in a.expect:
        k, _, v = e.partition("=")
        if k not in found:
            fails.append(f"{k}: not found")
            continue
        want = int(v, 16) if k.endswith("addr") else int(v)
        if found[k] != want:
            fails.append(f"{k}: found {found[k]:X}, expected {want:X}" if k.endswith("addr") else
                         f"{k}: found {found[k]}, expected {want}")
    for f in fails:
        print("FAILED: " + f)
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
