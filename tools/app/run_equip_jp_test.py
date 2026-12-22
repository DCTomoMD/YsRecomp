"""Test equip_ysjp (Phase 3C-14, review_jp/06_phase3c_plan.md chapter 22): the visual equipment on the JP disc.

On the user's recording with the 1st sword (frame 7789) and the 1st shield (10870) equipped, at the same time:
1. ys_trace_jp --equip-check (tools/trace/ys_equip_check.c) on the whole recording: the slots change in those frames; the
   hero's sprite is one of the 36 frames taken from the disc, all 12 poses of the 3 sets are seen, and the set is the one
   the slots say, but for at most MAX_LAG frames (the game changes the drawings a little after the slots);
2. the same up to frame 13000 with the slots read one byte further: the set must be wrong in most frames with equipment
   (a wrong address fails);
3. the JP player (--turbo) with visual_equipment=1 and 0: SHOTS images from frame SHOT (Adol standing still in the
   field with both). In --turbo an image can show a frame a little older than its name, so every image of one run is
   compared with every one of the other: in the closest pair (the same frame) they differ, and only inside a box of
   Adol's size (16x32 console pixels). A frame without the equipment drawn would give an equal pair (fails).

Usage: run_equip_jp_test.py JP_EXE JP_TRACE CUE BIOS SESSION.txt FRAMES SHOT MAX_LAG FOLDER
Exit code: 0 = ok, 1 = failed, 77 = disc or BIOS missing (skipped).
"""
import glob
import os
import re
import shutil
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

SCALE = 2  # the window: 2x the console's lines
SHOTS = 12
SUMMARY = re.compile(r"equip check: hero's sprite in (\d+) frames, one of the 36 in (\d+) \(1st other: \d+\); the set the "
                     r"slots say (\d+) .*\nequip check: no sword (\d+) \((\d+) poses\), sword (\d+) \((\d+)\), sword and "
                     r"shield (\d+) \((\d+)\)")
SLOTS = ("frame 7789 slots FF FF FF -> 00 FF FF", "frame 10870 slots 00 FF FF -> 00 00 FF")


def bmp(path):
    with open(path, "rb") as f:
        data = f.read()
    off, w, h, bpp = (struct.unpack_from("<I", data, 10)[0], struct.unpack_from("<i", data, 18)[0],
                      struct.unpack_from("<i", data, 22)[0], struct.unpack_from("<H", data, 28)[0])
    if bpp != 32:
        raise ValueError(f"{path}: {bpp} bits")
    rows = [data[off + y * w * 4:off + (y + 1) * w * 4] for y in range(abs(h))]
    return w, abs(h), rows


def box(a, b):
    """(pixels that differ, width and height of the box around them)"""
    (w, h, ra), (_, _, rb) = a, b
    ys = [y for y in range(h) if ra[y] != rb[y]]
    pts = [(x, y) for y in ys for x in range(w) if ra[y][x * 4:x * 4 + 3] != rb[y][x * 4:x * 4 + 3]]
    if not pts:
        return 0, 0, 0
    xs = [x for x, _ in pts]
    return len(pts), max(xs) - min(xs) + 1, ys[-1] - ys[0] + 1


def main():
    exe, trace, cue, bios, session, frames, shot, max_lag, work = sys.argv[1:10]
    frames, shot, max_lag = int(frames), int(shot), int(max_lag)
    if not os.path.exists(cue) or not os.path.exists(bios):
        print(f"No disc ({cue}) or BIOS ({bios}): test skipped.")
        return 77
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(work)
    bram = os.path.splitext(session)[0] + ".brm"

    def run(args, env=None):
        return subprocess.run(args, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=1800,
                              env=env)

    def check(name, n, *opts):
        return run([trace, "--frame", *opts, "--input", session, "--bram", bram, "--bios", bios, cue, str(n),
                    os.path.join(work, name + ".ppm")])

    def player(on):
        folder = os.path.join(work, f"equipment_{on}")
        os.makedirs(folder)
        ini, save = os.path.join(folder, "p.ini"), os.path.join(folder, "s.brm")
        with open(ini, "w", encoding="utf-8") as f:
            f.write(f"fullscreen=0\nvisual_equipment={on}\nsmooth_motion=0\nsmooth_fades=0\ncrop=off\n")
        shutil.copyfile(bram, save)
        return run([exe, "--bios", bios, cue, "--config", ini, "--save", save, "--input", session, "--turbo", "--frames",
                    str(shot + SHOTS + 10), "--window-size", "512", "480", "--screen-dump", str(shot), str(SHOTS),
                    folder, "--screen-dump-wait"], dict(os.environ, PCE_USER_DIR=folder)), folder

    with ThreadPoolExecutor(4) as pool:
        right = pool.submit(check, "right", frames, "--equip-check")
        wrong = pool.submit(check, "wrong", 13000, "--equip-check-slots", "2C71")
        on, off = pool.submit(player, 1), pool.submit(player, 0)
        right, wrong, (r_on, d_on), (r_off, d_off) = right.result(), wrong.result(), on.result(), off.result()

    fails = []
    for name, r in (("trace", right), ("trace, wrong slots", wrong), ("player on", r_on), ("player off", r_off)):
        if r.returncode != 0:
            fails.append(f"{name}: exit {r.returncode}\n{r.stdout[-500:]}\n{r.stderr[-300:]}")
    for name, r in (("right", right), ("wrong", wrong)):
        m = SUMMARY.search(r.stdout)
        if not m:
            fails.append(f"{name}: no summary")
            continue
        hero, known, ok, n0, p0, n1, p1, n2, p2 = map(int, m.groups())
        print(f"{name}: hero in {hero} frames, one of the 36 in {known}, the slots' set in {ok}; "
              f"poses {p0}, {p1}, {p2}; frames {n0}, {n1}, {n2}")
        if name == "right":
            for s in SLOTS:
                if s not in r.stdout:
                    fails.append(f"no line '{s}'")
            if (p0, p1, p2) != (12, 12, 12):
                fails.append("not every pose of the 3 sets seen")
            if known < hero * 0.99:
                fails.append(f"hero not recognized in {hero - known} of {hero} frames")
            if known - ok > max_lag:
                fails.append(f"{known - ok} frames in another set than the slots' (at most {max_lag})")
        elif known - ok < (n1 + n2) * 0.5:
            fails.append("the wrong slots address was not noticed")
    shots = [sorted(glob.glob(os.path.join(d, "*.bmp"))) for d in (d_on, d_off)]
    if min(map(len, shots)) < SHOTS // 2:
        fails.append(f"the player saved {len(shots[0])} and {len(shots[1])} images")
    else:
        imgs = [[bmp(s) for s in side] for side in shots]
        boxes = [box(a, b) for a in imgs[0] for b in imgs[1]]
        n, bw, bh = min(boxes)
        print(f"player, frames {shot}-{shot + SHOTS - 1}: closest pair, {n} pixels changed by the equipment, in a box of "
              f"{bw}x{bh} (window {imgs[0][0][0]}x{imgs[0][0][1]})")
        if n == 0:
            fails.append("an image is the same with and without the equipment")
        if bw > 16 * SCALE + 4 or bh > 32 * SCALE + 4:
            fails.append("changed outside Adol")
    for f in fails:
        print("FAILED:", f)
    print("equip_jp_test: FAILED" if fails else "equip_jp_test: OK")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
