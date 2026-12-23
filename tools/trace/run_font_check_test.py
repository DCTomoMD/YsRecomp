"""Test menu_font_ysjp (3D, review_jp/06_phase3c_plan.md chapter 23): the menu_font part of the JP profile, checked by
the run.

Runs --font-check (tools/trace/ys_font_check.c: the copy through app/menu_font.c, the player's reader) at the same time
on:
  1. the USA trace (ys_trace) on a USA recording (the control of the method): the font is found;
  2. the JP trace (ys_trace_jp) on the user's recording (with its save), the whole of it: the font is found, and the
     game itself writes with those tiles, in the font's order, the lines of its SELECT menu (MENU_WORDS, at least one of
     them with the profile's arrow on its left) and the H.P numbers (N/N);
  3. the JP trace on the same recording, reading the tiles 1 further (--font-check-shift 1): never found.
A wrong first tile, arrow or checksum fails 2 as 3 does (the checksum covers the 39 tiles and the arrow).

Usage: python tools/trace/run_font_check_test.py <ys_trace> <usa.cue> <usa_session.txt> <usa_frames>
           <ys_trace_jp> <jp.cue> <jp_bios.pce> <jp_session.txt> <output dir>
The sessions' saves are the .brm next to them. Exit code: 0 = ok, 1 = failed, 77 = a disc or BIOS missing (skipped).
"""
import argparse
import os
import re
import subprocess
import sys

MENU_WORDS = ("EQUIPMENT", "INVENTORY", "STATUS", "LOAD", "SAVE", "SPEED")
SUMMARY = re.compile(r"font check: font in VRAM from frame (-?\d+), (\d+) frames with it, (\d+) without it after")
WORD = re.compile(r"font check: word (\S+) at frame (\d+), with the arrow at (-?\d+)")


def session_frames(path):
    with open(path, encoding="utf-8") as f:
        for line in f:
            m = re.match(r"# frames: (\d+)", line)
            if m:
                return m.group(1)
    raise SystemExit(f"run_font_check_test: no '# frames:' line in {path}")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    for n in ("usa_trace", "usa_cue", "usa_session", "usa_frames", "jp_trace", "jp_cue", "jp_bios", "jp_session",
              "out"):
        ap.add_argument(n)
    a = ap.parse_args()
    for f in (a.usa_cue, a.jp_cue, a.jp_bios):
        if not os.path.isfile(f):
            print(f"font_check_test: skipped, {f} not found")
            return 77
    os.makedirs(a.out, exist_ok=True)
    frames = session_frames(a.jp_session)
    jp = [a.jp_trace, "--frame", "--bios", a.jp_bios, "--input", a.jp_session,
          "--bram", os.path.splitext(a.jp_session)[0] + ".brm"]
    runs = {
        "USA": [a.usa_trace, "--frame", "--font-check", "--input", a.usa_session,
                "--bram", os.path.splitext(a.usa_session)[0] + ".brm", a.usa_cue, a.usa_frames,
                os.path.join(a.out, "usa.ppm")],
        "JP": jp + ["--font-check", a.jp_cue, frames, os.path.join(a.out, "jp.ppm")],
        "JP wrong": jp + ["--font-check-shift", "1", a.jp_cue, frames, os.path.join(a.out, "jp_wrong.ppm")],
    }
    procs = {k: subprocess.Popen(v, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, encoding="utf-8",
                                 errors="replace") for k, v in runs.items()}
    fails, found, words = [], {}, {}
    for k, p in procs.items():
        out = p.communicate(timeout=1800)[0]
        for line in out.splitlines():
            if line.startswith("font check: ") and not re.search(r"word \d", line):
                print(f"  {k}: {line}")
        m = SUMMARY.search(out)
        if p.returncode != 0 or not m:
            print(out[-1500:])
            fails.append(f"{k}: exit {p.returncode}, {'no summary' if not m else 'with a summary'}")
            continue
        found[k] = int(m.group(2))
        words[k] = {w: int(arrow) for w, _, arrow in WORD.findall(out)}
    for k in ("USA", "JP"):
        if found.get(k, 0) == 0:
            fails.append(f"{k}: the font was not found in VRAM")
    if found.get("JP wrong", 0) != 0:
        fails.append(f"JP wrong: the font was found in {found['JP wrong']} frames with the tiles 1 further")
    jpw = words.get("JP", {})
    missing = [w for w in MENU_WORDS if w not in jpw]
    if missing:
        fails.append(f"JP: the game did not write {', '.join(missing)} with these tiles")
    if not any(jpw.get(w, -1) >= 0 for w in MENU_WORDS):
        fails.append("JP: the arrow was never on the left of a menu line")
    hp = [w for w in jpw if re.fullmatch(r"\d+/\d+", w)]
    print(f"  JP: {len(hp)} different N/N numbers, e.g. {', '.join(hp[:3])}")
    if not hp:
        fails.append("JP: no H.P numbers written with these tiles")
    for f in fails:
        print("FAILED: " + f)
    print(f"font_check_test: {'FAILED' if fails else 'OK'}")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
