"""Tests screen_log_ysjp (Phase 3C-8a, review_jp/06_phase3c_plan.md chapter 14) and screen_log_load_ysjp (Phase 3C-8b,
chapter 15: the load screen, on the user's recording): the screen part of the profile, checked by the run and not by the
values in the profile.

Runs the trace tool with --screen-log (tools/trace/ys_screen_log.c) and checks its output:
  1. the 1st program is called once without the loader, and the loader starts the programs of --programs, in that
     order and at those frames (NUMBER@FRAME, hex number);
  2. the geometry: in every frame of a framed program (game, load) the image has that border's shape (app/crop.c,
     crop_detect, with the fixed YS_IMG_* measurements) or is all black, and no frame of another program has a border
     shape;
  3. the frame counts (--geometry GAME_FRAMES GAME_SHAPE LOAD_FRAMES LOAD_SHAPE), from the run of the edition.
A wrong loader or program number fails 1; a geometry that does not fit the edition's image fails 2.
--load-without N FIRST LAST: the load program has exactly N frames without the shape, from FIRST to LAST, and LAST is at
most 2 frames before the next program starts: the game erasing the load screen before the next program (14.3; the USA
edition does the same, test windows_ys1). Without it, no frame may lack the shape.
--bram FILE: the CD save memory the session starts from (a recording made from a save).

Usage: python tools/trace/run_screen_log_test.py <trace> <cue> <bios.pce> <script> <frames> <output dir>
           --programs 04@362 ... --geometry N N N N [--load-without N FIRST LAST] [--bram FILE]
Exit code: 0 = ok, 1 = failed, 77 = disc or BIOS missing (test skipped).
"""
import argparse
import os
import re
import subprocess
import sys


def check(out, programs, geometry, load_without=None):
    fails = []
    boots = len(re.findall(r"screen: frame \d+: 1st program called without the loader", out))
    print(f"calls without the loader: {boots}")
    if boots != 1:
        fails.append(f"{boots} calls without the loader, expected 1")
    got = [f"{n}@{f}" for f, n in re.findall(r"screen: frame (\d+): program \$([0-9A-F]{2}) ", out)]
    print("programs: " + " ".join(got))
    if got != [p.upper() for p in programs]:
        fails.append(f"programs {got}, expected {programs}")
    counts = []
    for name in ("game", "load"):
        m = re.search(rf"screen: geometry, {name} program: (\d+) frames, (\d+) with that border shape in the image, "
                      rf"(\d+) black, (\d+) without it \(1st: (-?\d+)", out)
        if not m:
            return fails + [f"no geometry line for the {name} program"]
        frames, shape, black, off, first = (int(m.group(i)) for i in range(1, 6))
        last = int(re.search(r"last: (-?\d+)", out[m.end():]).group(1))
        print(f"{name}: {frames} frames, {shape} with the shape, {black} black, {off} without it")
        if name == "load" and load_without:
            n, f1, f2 = load_without
            after = [int(f) for f, _ in re.findall(r"screen: frame (\d+): program \$([0-9A-F]{2}) ", out) if int(f) > f2]
            if (off, first, last) != (n, f1, f2):
                fails.append(f"load program: {off} frames without the border shape ({first}-{last}), expected {n} "
                             f"({f1}-{f2})")
            elif not after or after[0] - last > 2:
                fails.append(f"load program: the frames without the border shape end at {last}, not right before the "
                             f"next program ({after[0] if after else 'none'})")
        elif off:
            fails.append(f"{name} program: {off} frames without the border shape (1st: {first})")
        counts += [frames, shape]
    m = re.search(r"screen: geometry, no border: (\d+) frames, (\d+) black, (\d+) with a border shape in the image "
                  r"\(1st: (-?\d+)", out)
    if not m:
        return fails + ["no geometry line for the other programs"]
    print(f"other programs: {m.group(1)} frames, {m.group(3)} with a border shape")
    if int(m.group(3)):
        fails.append(f"{m.group(3)} frames of other programs with a border shape (1st: {m.group(4)})")
    if counts != geometry:
        fails.append(f"counts {counts}, expected {geometry}")
    return fails


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("trace")
    ap.add_argument("cue")
    ap.add_argument("bios")
    ap.add_argument("script")
    ap.add_argument("frames")
    ap.add_argument("out")
    ap.add_argument("--programs", nargs="+", required=True)
    ap.add_argument("--geometry", nargs=4, type=int, required=True)
    ap.add_argument("--load-without", nargs=3, type=int)
    ap.add_argument("--bram")
    a = ap.parse_args()
    if not os.path.exists(a.cue) or not os.path.exists(a.bios):
        print("screen_log_test: disc or BIOS not found: skipped")
        return 77
    os.makedirs(a.out, exist_ok=True)
    cmd = [a.trace, "--frame", "--screen-log", "--input", a.script] + (["--bram", a.bram] if a.bram else []) + [
        "--bios", a.bios, a.cue, a.frames, os.path.join(a.out, "screen_log.ppm")]
    p = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8", errors="replace")
    out = p.stdout + p.stderr
    with open(os.path.join(a.out, "screen_log.txt"), "w", encoding="utf-8") as f:
        f.write(out)
    if p.returncode != 0:
        print(f"FAILED: exit code {p.returncode}")
        print("\n".join(out.splitlines()[-10:]))
        return 1
    fails = check(out, a.programs, a.geometry, a.load_without)
    for f in fails:
        print("FAILED: " + f)
    if fails:
        return 1
    print("screen_log_test: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
