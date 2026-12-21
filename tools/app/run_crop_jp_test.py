"""Test app_crop_ysjp (Phase 3C-8c, review_jp/06_phase3c_plan.md chapter 16): the border crop and the enemy health bars
in the JP player, now that the panel part is in its profile.

Runs YsIandII_JP on the user's recording (games/ys_jp/sessions, with a fresh copy of its save each round, --turbo):
  1. "frame" (no smooth motion) and "fill" (smooth motion), DUMP + 10 frames: the same console state at the end (the
     crop does not change the game), border seen and images cropped in both; in "frame", the image shown at frame DUMP
     (--screen-dump) is compared with the USA player's at USA_FRAME (YsRecomp, "frame", a USA recording at a frame
     with the same panel numbers): the same size, and every different pixel inside MAP (rows Y0-Y1, columns X0-X1 of
     the image: the map). So the border and the panel are the USA's to the pixel: nothing of the frame's top shows
     below the panel (06 13.8, report 1: the JP VDC shows the frame elsewhere, the crop cuts by the game's geometry);
  2. "fill" with smooth motion, enemy health bars and reward popups, the whole recording: border seen, images
     cropped, the bars drawn in at least MIN_BARS frames (the summary's "Enemy HP bars" line; the recording has fights
     and kills) and, Phase 3C-9 (06 chapter 17), a popup made for each of the POPUPS kill rewards the game paid (the
     summary's "Reward popups: N of M" line: N = M = POPUPS; the kills --reward-check counts on the same recording).

Usage: run_crop_jp_test.py JP_EXE JP_CUE JP_BIOS JP_SESSION.txt DUMP USA_EXE USA_CUE USA_SESSION.txt USA_FRAME FOLDER
           --map Y0 Y1 X0 X1 --min-bars N --popups N
The JP session's save is the .brm next to it. Exit code: 0 = ok, 1 = failed, 77 = a disc or BIOS missing (skipped).
"""
import argparse
import os
import re
import shutil
import struct
import subprocess
import sys


def frames_of(session):
    for line in open(session, encoding="utf-8"):
        m = re.match(r"# frames: (\d+)", line)
        if m:
            return int(m.group(1))
    raise SystemExit(f"run_crop_jp_test: no '# frames:' line in {session}")


def run(exe, args, env):
    r = subprocess.run([exe, *args], capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=1800,
                       env=env)
    state = re.search(r"Console state: ([0-9A-F]{8})", r.stdout)
    crop = re.search(r"Border crop: (\d+) of (\d+) frames with the border; (\d+) cropped images", r.stdout)
    bars = re.search(r"Enemy HP bars: (\d+) frames with a bar", r.stdout)
    pops = re.search(r"Reward popups: (\d+) of (\d+) kill rewards shown", r.stdout)
    run.popups = tuple(int(x) for x in pops.groups()) if pops else None
    for line in r.stdout.splitlines():
        if line.startswith(("Border crop", "Enemy HP bars", "Reward popups", "Console state", "Window closed")):
            print("  " + line)
    if r.returncode != 0:
        print(r.stdout[-1500:])
        print(r.stderr[-1500:])
    return r, state.group(1) if state else None, tuple(int(x) for x in crop.groups()) if crop else None, \
        int(bars.group(1)) if bars else None


def load_bmp(path):
    d = open(path, "rb").read()
    off = struct.unpack_from("<I", d, 10)[0]
    w, h = struct.unpack_from("<ii", d, 18)
    stride = w * 4
    rows = [d[off + y * stride:off + (y + 1) * stride] for y in range(abs(h))]
    if h > 0:
        rows.reverse()
    return w, abs(h), rows


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    for n in ("jp_exe", "jp_cue", "jp_bios", "jp_session", "dump", "usa_exe", "usa_cue", "usa_session", "usa_frame",
              "out"):
        ap.add_argument(n)
    ap.add_argument("--map", nargs=4, type=int, required=True)
    ap.add_argument("--min-bars", type=int, required=True)
    ap.add_argument("--popups", type=int, required=True)
    a = ap.parse_args()
    for f in (a.jp_cue, a.jp_bios, a.usa_cue):
        if not os.path.isfile(f):
            print(f"crop_jp_test: skipped, {f} not found")
            return 77
    os.makedirs(a.out, exist_ok=True)
    env = dict(os.environ, PCE_HIDDEN_WINDOW="1", SDL_AUDIO_DRIVER="dummy")
    bram = os.path.splitext(a.jp_session)[0] + ".brm"
    dump = int(a.dump)
    fails, states = [], {}

    def jp_round(name, crop, smooth, frames, extra=(), popups=0):
        ini = os.path.join(a.out, f"{name}.ini")
        with open(ini, "w", encoding="utf-8") as f:
            f.write(f"; crop test\nfullscreen=0\ncrop={crop}\nsmooth_motion={smooth}\nenemy_hp_bars=1\n"
                    f"reward_popups={popups}\n")
        save = os.path.join(a.out, f"{name}.brm")
        shutil.copyfile(bram, save)
        print(f"--- JP {name}: crop={crop}, smooth_motion={smooth}, {frames} frames")
        r, state, crop_n, bars = run(a.jp_exe, ["--bios", a.jp_bios, a.jp_cue, "--input", a.jp_session, "--save", save,
                                                "--frames", str(frames), "--config", ini, "--turbo", *extra], env)
        if r.returncode != 0 or f"Window closed after {frames} frames" not in r.stdout:
            fails.append(f"{name}: the game did not reach {frames} frames (exit {r.returncode})")
        if not crop_n or crop_n[0] < 20 or crop_n[2] < 20:
            fails.append(f"{name}: not enough border seen / cropped images: {crop_n}")
        return state, bars

    # 1. frame and fill: the same game; the frame image against the USA one
    shots = os.path.join(a.out, "jp_frame")
    os.makedirs(shots, exist_ok=True)
    for f in os.listdir(shots):
        os.remove(os.path.join(shots, f))
    states["frame"], _ = jp_round("frame", "frame", 0, dump + 10,
                                  ["--screen-dump", str(dump), "1", shots, "--screen-dump-wait"])
    states["fill"], _ = jp_round("fill_short", "fill", 1, dump + 10)
    if not states["frame"] or states["frame"] != states["fill"]:
        fails.append(f"different console state: {states}")
    ushots = os.path.join(a.out, "usa_frame")
    os.makedirs(ushots, exist_ok=True)
    for f in os.listdir(ushots):
        os.remove(os.path.join(ushots, f))
    uini = os.path.join(a.out, "usa_frame.ini")
    with open(uini, "w", encoding="utf-8") as f:
        f.write("; crop test\nfullscreen=0\ncrop=frame\nsmooth_motion=0\n")
    uframe = int(a.usa_frame)
    print(f"--- USA frame: crop=frame, {uframe + 10} frames")
    r, _, _, _ = run(a.usa_exe, [a.usa_cue, "--input", a.usa_session, "--frames", str(uframe + 10), "--config", uini,
                                 "--turbo", "--screen-dump", str(uframe), "1", ushots, "--screen-dump-wait"],
                     dict(env, PCE_USER_DIR=os.path.join(a.out, "usa_user")))
    jp_img = os.path.join(shots, f"q{dump:06d}_0.bmp")
    us_img = os.path.join(ushots, f"q{uframe:06d}_0.bmp")
    if not os.path.isfile(jp_img) or not os.path.isfile(us_img):
        fails.append(f"no image: {jp_img if not os.path.isfile(jp_img) else us_img}")
    else:
        wa, ha, ra = load_bmp(jp_img)
        wb, hb, rb = load_bmp(us_img)
        y0, y1, x0, x1 = a.map
        if (wa, ha) != (wb, hb):
            fails.append(f"image sizes: JP {wa}x{ha}, USA {wb}x{hb}")
        else:
            outside = inside = 0
            for y in range(ha):
                if ra[y] == rb[y]:
                    continue
                for x in range(wa):
                    if ra[y][4 * x:4 * x + 4] != rb[y][4 * x:4 * x + 4]:
                        if y0 <= y <= y1 and x0 <= x <= x1:
                            inside += 1
                        else:
                            outside += 1
            print(f"frame image {wa}x{ha} against the USA one: {inside} different pixels in the map, {outside} outside")
            if outside or not inside:
                fails.append(f"frame image: {outside} different pixels outside the map ({inside} inside)")

    # 2. the whole recording in fill with smooth motion: the enemy health bars and the reward popups
    total = frames_of(a.jp_session)
    _, bars = jp_round("fill", "fill", 1, total, popups=1)
    if bars is None or bars < a.min_bars:
        fails.append(f"enemy health bars drawn in {bars} frames (at least {a.min_bars})")
    if run.popups != (a.popups, a.popups):
        fails.append(f"reward popups (shown, paid): {run.popups}, expected ({a.popups}, {a.popups})")
    for f in fails:
        print("FAILED: " + f)
    print(f"crop_jp_test: {'FAILED' if fails else 'OK'}")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
