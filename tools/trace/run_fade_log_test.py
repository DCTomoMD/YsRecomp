"""Test fade_log_ysjp (Phase 3C-5, review_jp/06_phase3c_plan.md chapter 11): where the game keeps its shown colors,
checked by the data flow of the run and not by the address in the profile, and the map fade's steps.

Runs the trace tool with --fade-log (tools/trace/ys_fade_log.c) and checks its summary:
  1. the callers of the fade routine wrote at least once, always inside the profile's colors (colors .. colors+$3FF),
     never at an odd address, and the lowest write is the profile's colors;
  2. the copies to the VCE ($221F cleared) took their background colors from the profile's colors and their sprite colors
     from colors+$200, 16 blocks each;
  3. after every copy the VCE colors equal the RAM words the pointers point to (and some are not black);
  4. the map fade's steps: the number of frames with a step, the first and the last (--steps), and the lowest level 0.
A wrong colors in the profile fails 1 and 2.

Usage: python tools/trace/run_fade_log_test.py <trace> <cue> <bios.pce> <script> <frames> <output dir>
           --steps N FIRST LAST
Exit code: 0 = ok, 1 = failed, 77 = disc or BIOS missing (test skipped).
"""
import argparse
import os
import re
import subprocess
import sys


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("trace")
    ap.add_argument("cue")
    ap.add_argument("bios")
    ap.add_argument("script")
    ap.add_argument("frames")
    ap.add_argument("out")
    ap.add_argument("--steps", nargs=3, type=int, required=True, metavar=("N", "FIRST", "LAST"))
    a = ap.parse_args()
    if not os.path.exists(a.cue) or not os.path.exists(a.bios):
        print("fade_log_test: disc or BIOS not found: skipped")
        return 77
    os.makedirs(a.out, exist_ok=True)
    cmd = [a.trace, "--frame", "--fade-log", "--input", a.script, "--bios", a.bios, a.cue, a.frames,
           os.path.join(a.out, "fade_log.ppm")]
    p = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8", errors="replace")
    out = p.stdout + p.stderr
    with open(os.path.join(a.out, "fade_log.txt"), "w", encoding="utf-8") as f:
        f.write(out)
    if p.returncode != 0:
        print(f"FAILED: exit code {p.returncode}")
        print("\n".join(out.splitlines()[-10:]))
        return 1
    fails = []

    m = re.search(r"profile colors \$([0-9A-F]{4})", out)
    if not m:
        print("FAILED: no fade-log summary (no fade part in the profile?)")
        return 1
    colors = int(m.group(1), 16)

    m = re.search(r"caller writes (\d+) in \$([0-9A-F]{4})-\$([0-9A-F]{4}), (\d+) inside \$3C00-\$3FFF, (\d+) odd", out)
    if not m:
        fails.append("no caller writes")
    else:
        n, lo, hi, _, odd = int(m.group(1)), int(m.group(2), 16), int(m.group(3), 16), m.group(4), int(m.group(5))
        print(f"caller writes: {n} in ${lo:04X}-${hi:04X}, {odd} odd")
        if lo != colors or hi > colors + 0x3FF or odd:
            fails.append(f"caller writes ${lo:04X}-${hi:04X} ({odd} odd) outside the profile's colors ${colors:04X}")

    ptrs = re.findall(r"(bg|spr) \$([0-9A-F]{4}) x(\d+) blocks \((\d+)\)", out)
    print("uploads: " + ", ".join(f"{k} ${v} x{b} ({c})" for k, v, b, c in ptrs))
    for kind, want in (("bg", colors), ("spr", colors + 0x200)):
        if not any(k == kind and int(v, 16) == want and b == "16" for k, v, b, _ in ptrs):
            fails.append(f"no {kind} upload from ${want:04X} (16 blocks)")

    m = re.search(r"VCE equal to RAM after the uploads: (\d+) of (\d+) colors \((\d+) not black\)", out)
    if not m or m.group(1) != m.group(2) or int(m.group(2)) == 0 or int(m.group(3)) == 0:
        fails.append("VCE not equal to RAM after the uploads" if m else "no VCE comparison")
    else:
        print(f"VCE equal to RAM: {m.group(1)} of {m.group(2)} ({m.group(3)} not black)")

    m = re.search(r"frames with a fade step (\d+) \(first (-?\d+), last (-?\d+)\), lowest level (\d+)", out)
    got = [int(m.group(i)) for i in (1, 2, 3)] if m else None
    print(f"fade steps: {got} (expected {a.steps}), lowest level {m.group(4) if m else '?'}")
    if got != a.steps or m.group(4) != "0":
        fails.append("fade steps differ")

    for f in fails:
        print("FAILED: " + f)
    print("fade_log_test: OK" if not fails else "fade_log_test: FAILED")
    return 0 if not fails else 1


if __name__ == "__main__":
    sys.exit(main())
