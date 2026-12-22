"""Test sfx_numbers_ysjp: which effects the game's own menus ask for, from a recorded session (Phase 3C-13,
review_jp/06_phase3c_plan.md chapter 21; the launcher_sfx part of the profile: cursor and confirm).

Replays the session with --watch-ram 22E1 (the request byte of the System Card's PSG driver: the number, and bit 7 once
the driver took it) and checks, for each given button press of the session, that the game asked for the expected effect
in the next frames. The presses are read from the session itself: one that is not there is a failure.

Usage: run_sfx_numbers_test.py TRACE SESSION BRAM CUE BIOS FRAMES EXPECT [EXPECT...]
  EXPECT: FRAME:BUTTON=NN  (e.g. 2656:UP=13: the button goes down at frame 2656; effect $13 within 3 frames)
Without the disc, the BIOS or the session: exit code 77. Prints "sfx_numbers_test: OK".
"""
import os
import re
import subprocess
import sys
import tempfile

WITHIN = 3  # frames from the press to the request


def presses(session):
    """{frame: buttons} of the session's input lines."""
    out = {}
    with open(session, encoding="utf-8") as f:
        for line in f:
            m = re.match(r"(\d+)\s+(\S.*?)\s*$", line)
            if m:
                out[int(m.group(1))] = m.group(2)
    return out


def main():
    if len(sys.argv) < 8:
        print(__doc__)
        return 2
    exe, session, bram, cue, bios, frames = sys.argv[1:7]
    for path in (session, bram, cue, bios):
        if not os.path.isfile(path):
            print(f"No file {path}: test skipped.")
            return 77
    with tempfile.TemporaryDirectory() as tmp:
        r = subprocess.run([exe, "--frame", "--watch-ram", "22E1", "--input", session, "--bram", bram, "--bios", bios, cue,
                            frames, os.path.join(tmp, "x.ppm")],
                           capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=600)
    if r.returncode != 0:
        print(f"FAILED: exit code {r.returncode}\n{r.stderr[-500:]}")
        return 1
    asked = [(int(f), int(v, 16)) for f, v in
             re.findall(r"^frame (\d+): RAM 22E1 [0-9A-F]{2} -> ([0-9A-F]{2});", r.stdout, re.M)]
    asked = [(f, v) for f, v in asked if v and not v & 0x80]  # bit 7: taken by the driver; 0: the driver's reset
    pressed = presses(session)
    ok = True
    for e in sys.argv[7:]:
        m = re.fullmatch(r"(\d+):(\w+)=([0-9A-Fa-f]{2})", e)
        if not m:
            print(f"bad expectation {e}")
            return 2
        frame, button, number = int(m.group(1)), m.group(2), int(m.group(3), 16)
        got = [v for f, v in asked if frame <= f <= frame + WITHIN]
        good = pressed.get(frame) == button and got == [number]
        ok &= good
        print(f"{'ok' if good else 'FAILED'}: frame {frame} {pressed.get(frame)}: "
              f"{' '.join(f'${v:02X}' for v in got) or 'no effect'} (expected {button}: ${number:02X})")
    print("sfx_numbers_test: OK" if ok else "sfx_numbers_test: FAILED")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
