"""Test: the player of an edition that needs the real BIOS boots its disc with it and runs to the end.

Runs the player (YsIandII_JP) with --bios, the disc, a button script, --turbo and --frames N (no window shown, no
sound: PCE_HIDDEN_WINDOW, SDL_AUDIO_DRIVER=dummy; the user's data in the output folder: PCE_USER_DIR) and checks:
  1. it ran to the end (exit code 0) and printed no FAILED line;
  2. it ran the edition's generated C ("Running the recompiled code" line; Phase 3C-1. Before it, the JP player
     had none and this checked "Interpreter only");
  3. it got to the last frame ("Console state:" line, printed after --frames N).
The features whose parts of the profile are NULL stay off on the way (runtime/app/ys_features.c): a module that read
a NULL part would crash the program, so getting to the end with every option at its default is what this checks.
No image or sound is compared: no value taken from the disc's pictures or text is kept here.

Usage: python tools/app/run_app_boot_test.py <player> <image.cue> <bios.pce> <buttons.txt> <frames> <output dir>
Exit code: 0 = ok, 1 = failed, 77 = no disc or BIOS (test skipped).
"""
import argparse
import os
import re
import subprocess
import sys


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("player")
    ap.add_argument("cue")
    ap.add_argument("bios")
    ap.add_argument("buttons")
    ap.add_argument("frames", type=int)
    ap.add_argument("out")
    a = ap.parse_args()

    missing = [p for p in (a.cue, a.bios) if not os.path.exists(p)]
    if missing:
        print(f"missing disc or BIOS ({' / '.join(missing)}): test skipped")
        return 77
    os.makedirs(a.out, exist_ok=True)
    env = dict(os.environ, PCE_HIDDEN_WINDOW="1", SDL_AUDIO_DRIVER="dummy", PCE_USER_DIR=os.path.join(a.out, "user"))
    cmd = [a.player, "--bios", a.bios, "--input", a.buttons, "--turbo", "--frames", str(a.frames),
           "--save", os.path.join(a.out, "boot.brm"), a.cue]
    r = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8", errors="replace", env=env, timeout=900)
    text = r.stdout + r.stderr
    lines = text.strip().splitlines()
    print("\n".join(lines[:40] + (["..."] + lines[-20:] if len(lines) > 60 else lines[40:])))
    ok = True
    if r.returncode != 0:
        print(f"FAILED: the player ended with code {r.returncode}")
        ok = False
    if re.search(r"^FAILED", text, re.M):
        print("FAILED: the run reported a failure (see message above)")
        ok = False
    if not re.search(r"^Running the recompiled code", text, re.M):
        print("FAILED: no 'Running the recompiled code' line (built without the generated C?)")
        ok = False
    if not re.search(r"^Console state: [0-9A-F]{8}$", text, re.M):
        print(f"FAILED: the player did not get to frame {a.frames} (no 'Console state:' line)")
        ok = False
    print("OK: the player booted the disc with the BIOS on the interpreter and ran to the end" if ok
          else "RESULT: failed")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
