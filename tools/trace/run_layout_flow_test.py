"""Tests scroll_flow_ysjp and windows_flow_ysjp (Phase 3C-7, review_jp/06_phase3c_plan.md chapter 13): the RAM the scroll
and windows parts of the profile name, checked by the data flow of the run and not by the address in the profile.

--scroll (tools/trace/ys_scroll_flow.c): runs the trace tool with --scroll-flow and checks its summary:
  1. at every map and ring wrap hook, the VDC's BXR and BYR after the JSR are what the profile's RAM predicts
     (map_x, map_line, wrap_flags), with at least one call of each and one wrap with the flag;
  2. every change of the VDC's CR has the low byte of the profile's cr byte;
  3. the number of calls (--counts MAP WRAP FLAG CR), from the run of the edition.
--windows (tools/trace/ys_windows_flow.c): runs it with --windows-flow and checks:
  1. no frame where the windows the hooks saw open differ from the game's counter and stack (count, stack_len,
     stack, with the rect bytes read at opening), with at least one frame checked;
  2. every window drawn has its map writes inside the window, from the cell the profile's rect and camera give;
  3. the number of windows opened, closed and drawn, the frames checked and the layout switch hooks seen
     (--counts OPENED CLOSED FRAMES DRAWN ONE_SCROLL_YS1 SPLIT_YS1), from the run of the edition.
A wrong address in the profile fails 1 or 2 (06 13.4: the USA addresses on the JP disc do).

Usage: python tools/trace/run_layout_flow_test.py --scroll|--windows <trace> <cue> <bios.pce> <script> <frames>
           <output dir> --counts N ...
Exit code: 0 = ok, 1 = failed, 77 = disc or BIOS missing (test skipped).
"""
import argparse
import os
import re
import subprocess
import sys


def run(a, option, name):
    os.makedirs(a.out, exist_ok=True)
    cmd = [a.trace, "--frame", option, "--input", a.script, "--bios", a.bios, a.cue, a.frames,
           os.path.join(a.out, name + ".ppm")]
    p = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8", errors="replace")
    out = p.stdout + p.stderr
    with open(os.path.join(a.out, name + ".txt"), "w", encoding="utf-8") as f:
        f.write(out)
    if p.returncode != 0:
        print(f"FAILED: exit code {p.returncode}")
        print("\n".join(out.splitlines()[-10:]))
        return None
    return out


def check_scroll(out, counts):
    fails = []
    got = {}
    for name in ("map", "wrap"):
        m = re.search(rf"scroll-flow: {name}: (\d+) calls, BXR as predicted (\d+), BYR as predicted (\d+)", out)
        if not m:
            return [f"no {name} line (no scroll part in the profile?)"]
        n, bxr, byr = (int(m.group(i)) for i in (1, 2, 3))
        print(f"{name}: {n} calls, BXR as predicted {bxr}, BYR as predicted {byr}")
        if n == 0 or bxr != n or byr != n:
            fails.append(f"{name}: VDC registers not as the profile's RAM predicts")
        got[name] = n
    m = re.search(r"scroll-flow: wrap with BXR 0 \(flag\) in (\d+) calls", out)
    got["flag"] = int(m.group(1)) if m else -1
    if got["flag"] <= 0:
        fails.append("no ring wrap with the flag")
    m = re.search(r"scroll-flow: CR changed (\d+) times, low byte = the cr byte of RAM (\d+)", out)
    if not m:
        return fails + ["no CR line"]
    print(f"CR: {m.group(1)} changes, {m.group(2)} equal to RAM")
    got["cr"] = int(m.group(1))
    if got["cr"] == 0 or m.group(2) != m.group(1):
        fails.append("CR not equal to the profile's cr byte")
    want = dict(zip(("map", "wrap", "flag", "cr"), counts))
    if len(counts) != 4 or got != want:
        fails.append(f"counts {got}, expected {want}")
    return fails


def check_windows(out, counts):
    fails = []
    m = re.search(r"windows-flow: (\d+) opened, (\d+) closed; (\d+) frames checked against the counter and the stack, "
                  r"(\d+) not matching", out)
    if not m:
        return ["no windows-flow summary (no windows part in the profile?)"]
    opened, closed, frames, bad = (int(m.group(i)) for i in (1, 2, 3, 4))
    print(f"windows: {opened} opened, {closed} closed, {frames} frames checked, {bad} not matching")
    if frames == 0 or bad:
        fails.append("the hooks' windows differ from the game's counter and stack")
    m = re.search(r"windows-flow: (\d+) windows drawn, (\d+) with every map write inside", out)
    drawn, inside = (int(m.group(1)), int(m.group(2))) if m else (-1, -2)
    print(f"drawn: {drawn}, inside {inside}")
    if drawn <= 0 or inside != drawn:
        fails.append("map writes outside the window from its cell (rect or camera)")
    m = re.search(r"layout switch: single scroll Ys I (\d+), Ys II (\d+); back to the split Ys I (\d+), Ys II (\d+)", out)
    one, split = (int(m.group(1)), int(m.group(3))) if m else (-1, -1)
    print(f"layout switch: single scroll Ys I {one}, back to the split Ys I {split}")
    got = [opened, closed, frames, drawn, one, split]
    if got != counts:
        fails.append(f"counts {got}, expected {counts}")
    return fails


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    kind = ap.add_mutually_exclusive_group(required=True)
    kind.add_argument("--scroll", action="store_true")
    kind.add_argument("--windows", action="store_true")
    ap.add_argument("trace")
    ap.add_argument("cue")
    ap.add_argument("bios")
    ap.add_argument("script")
    ap.add_argument("frames")
    ap.add_argument("out")
    ap.add_argument("--counts", nargs="+", type=int, required=True)
    a = ap.parse_args()
    tag = "scroll_flow_test" if a.scroll else "windows_flow_test"
    if not os.path.exists(a.cue) or not os.path.exists(a.bios):
        print(f"{tag}: disc or BIOS not found: skipped")
        return 77
    out = run(a, "--scroll-flow" if a.scroll else "--windows-flow", "scroll_flow" if a.scroll else "windows_flow")
    if out is None:
        return 1
    fails = check_scroll(out, a.counts) if a.scroll else check_windows(out, a.counts)
    for f in fails:
        print("FAILED: " + f)
    if fails:
        return 1
    print(f"{tag}: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
