"""Test app_intro_ysjp: skipping the intro with the real BIOS in the JP player (Phase 3C-11,
review_jp/06_phase3c_plan.md chapter 19).

1. "Skip intro" (intro_to_menu=1 in the settings): fast-forward from frame 0; RUN is pressed by itself while the System Card screen waits
   for it and, from the copyright on, when the game accepts it; it stops when the game starts the main menu routine. The
   presses and the stop are the expected frames, and the console state is the same as a session (--input) that presses
   RUN on those frames.
2. Screen by screen (the default): a skip request on the System Card screen is not taken (the BIOS screen is the
   player's, the intro starts with the disc's first program) and the game is the same as with no request.
3. The options menu (a real Esc, --menu-press) does not open on the System Card screen nor during the intro (program -1
   and $04, the boot script), and opens in the game.

Usage: run_intro_bios_test.py EXE BIOS CUE BOOT_SCRIPT FOLDER
"""
import os
import re
import subprocess
import sys

MENU_FRAMES = 1200
MENU_PRESSES = [("pressed", 4), ("released", 6), ("pressed", 361), ("released", 362), ("pressed", 491),
                ("released", 492)]  # the System Card screen, the copyright, before the goddess
MENU_STOP = 918
SCREEN_FRAMES = 400
SCREEN_SKIP = "100"  # on the System Card screen (the disc's first program comes only after RUN there)
ESC_PRESSES = "100,1000,5000"  # System Card screen, intro, game (boot script)
ESC_FRAMES = "5200"


def run(exe, args, env):
    r = subprocess.run([exe, *args], capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=900,
                       env=env)
    m = re.search(r"Console state: ([0-9A-F]{8})", r.stdout)
    return r, (m.group(1) if m else None)


def main():
    exe, bios, cue, boot, work = sys.argv[1:6]
    for f in (bios, cue):
        if not os.path.exists(f):
            print(f"No file {f}: test skipped.")
            return 77
    os.makedirs(work, exist_ok=True)
    env = dict(os.environ, PCE_HIDDEN_WINDOW="1", SDL_AUDIO_DRIVER="dummy", PCE_USER_DIR=os.path.join(work, "user"))
    ini = os.path.join(work, "intro.ini")
    with open(ini, "w", encoding="utf-8") as f:
        f.write("fullscreen=0\n")
    base = ["--bios", bios, cue, "--config", ini, "--turbo"]
    ok = True

    # 1. Straight to the main menu: the option in the settings, as the player sets it (with --config the settings'
    # intro_to_menu wins over --intro-to-menu)
    menu_ini = os.path.join(work, "menu.ini")
    with open(menu_ini, "w", encoding="utf-8") as f:
        f.write("fullscreen=0\nintro_to_menu=1\n")
    r, state_menu = run(exe, ["--bios", bios, cue, "--config", menu_ini, "--turbo", "--save",
                              os.path.join(work, "menu.brm"), "--frames", str(MENU_FRAMES)], env)
    presses = [(k, int(q)) for k, q in re.findall(r"Straight to menu: RUN (pressed|released) on frame (\d+)", r.stdout)]
    m = re.search(r"Straight to menu: stopped on frame (\d+)", r.stdout)
    stop = int(m.group(1)) if m else None
    print(f"Straight to menu: {presses}, stopped on frame {stop}")
    if r.returncode != 0 or presses != MENU_PRESSES or stop != MENU_STOP:
        print(f"FAILED: expected {MENU_PRESSES} and the stop on {MENU_STOP} (code {r.returncode})\n{r.stdout[-800:]}")
        ok = False
    script = os.path.join(work, "straight_to_menu.txt")
    with open(script, "w", encoding="utf-8") as f:
        f.write("# edition: jp\n" + "".join(f"{q} {'RUN' if k == 'pressed' else '-'}\n" for k, q in presses))
    r2, state_same = run(exe, [*base, "--save", os.path.join(work, "same.brm"), "--frames", str(MENU_FRAMES),
                               "--input", script], env)
    if not state_menu or state_menu != state_same:
        print(f"FAILED: state differs from the session with RUN on the same frames ({state_menu}, {state_same})"
              f"\n{r2.stdout[-400:]}")
        ok = False
    else:
        print(f"Same console state as the session with RUN on those frames: {state_menu}")

    # 2. Screen by screen: a request on the System Card screen is not taken
    args = [*base, "--save", os.path.join(work, "screen.brm"), "--frames", str(SCREEN_FRAMES)]
    w, state_watch = run(exe, args, env)
    s, state_skip = run(exe, [*args, "--skip-at", SCREEN_SKIP], env)
    if "Intro: Enter skips to the next screen." not in w.stdout:
        print("FAILED: screen by screen is not on with the real BIOS")
        ok = False
    if "Fast forward" in s.stdout or not state_watch or state_watch != state_skip:
        print(f"FAILED: request on the System Card screen taken or the game changed ({state_watch}, {state_skip})")
        ok = False
    else:
        print(f"Screen by screen: request on the System Card screen not taken, same state {state_watch}")

    # 3. The options menu stays closed on the System Card screen and during the intro
    r, _ = run(exe, [*base, "--save", os.path.join(work, "esc.brm"), "--input", boot, "--frames", ESC_FRAMES,
                     "--menu-press", ESC_PRESSES], env)
    seen = re.findall(r"--menu-press: frame (\d+), program (-?\d+): menu (\w+)", r.stdout)
    print("\n".join("Esc: frame {} program {} menu {}".format(*e) for e in seen))
    if r.returncode != 0 or len(seen) != len(ESC_PRESSES.split(",")):
        print(f"FAILED: code {r.returncode}, {len(seen)} Esc\n{r.stdout[-600:]}")
        ok = False
    for frame, program, result in seen:
        want = "blocked" if int(program) in (-1, 4) else "opened"
        if result != want:
            print(f"FAILED: frame {frame}, program {program}: {result}, expected {want}")
            ok = False
    if [int(p) for _, p, _ in seen][:2] != [-1, 4] or not any(e[2] == "opened" for e in seen):
        print("FAILED: the test needs the System Card screen, the intro and the game")
        ok = False

    print("intro_bios_test: OK" if ok else "intro_bios_test: FAILED")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
