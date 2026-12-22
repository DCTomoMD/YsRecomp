"""Test app_start_ys: YsRecomp opens the way the player opens it, with no game arguments.

Creates a test configuration (YsRecomp.ini) pointing at the disc folder, runs
`YsRecomp --config <ini> --frames N` and checks that:
  - the disc was recognized from the folder (no folder picker window: it would block the test);
  - the game ran with the recompiled code until the end of the frames;
  - the save was written to saves/ next to the configuration (portable version), 2 KB.

--edition jp (Phase 3B-7, test app_start_ysjp): the player of the JP edition (YsIandII_JP.ini), with the System Card
file in the configuration too (--bios: that edition needs the real BIOS, bios_file), and that the configuration keeps
bios_file. Since Phase 3C-1 it runs the JP generated C too ("Running the recompiled code"; before, "Interpreter only").
Phase 3B-8 (B5-3): the settings keys of the features the player says are disabled at start ("feature '<name>'
disabled" lines) are not written to the configuration (their default would not be what the game does); with every
feature available (usa) there is nothing to check.

Usage: run_app_start_test.py [--edition usa|jp] [--bios FILE] PLAYER DISC_FOLDER WORK_FOLDER
Without the disc in the folder (or, for jp, the BIOS file): exit code 77 (skipped).
"""
import argparse
import glob
import os
import re
import shutil
import subprocess
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
import editions  # noqa: E402

# Per edition: the line that says which code ran (the JP edition has its generated C since Phase 3C-1; the player is
# built with it whenever the disc and BIOS this test needs were there at configuration)
CODE_LINE = {"usa": ("Running the recompiled code", "did not run the recompiled code"),
             "jp": ("Running the recompiled code", "did not run the recompiled code")}

# Per edition: instant_dialog written when the settings file does not have it (g_ys_profile.dialog->on_by_default;
# review_jp/06_phase3c_plan.md chapter 20)
DIALOG_LINE = {"usa": "instant_dialog=1", "jp": "instant_dialog=0"}

# The settings keys of the features that have one (runtime/main.c, k_feature_keys), by the name in the start log
FEATURE_KEYS = {"smooth motion": ("smooth_motion",), "crop": ("crop", "hud_background"),
                "smooth fades": ("smooth_fades",), "visual equipment": ("visual_equipment",),
                "instant dialog": ("instant_dialog",), "reward popups": ("reward_popups",),
                "enemy bars": ("enemy_hp_bars",), "intro skip": ("intro_to_menu",)}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("exe")
    ap.add_argument("game_dir")
    ap.add_argument("work")
    editions.add_argument(ap)
    ap.add_argument("--bios", help="System Card file written to the configuration (bios_file; needed by jp)")
    a = ap.parse_args()
    exe, game_dir, work = a.exe, a.game_dir, a.work
    ed = editions.get(a.edition)
    if not glob.glob(os.path.join(game_dir, "*.cue")):
        print(f"No .cue in {game_dir}: test skipped.")
        return 77
    if ed.id != "usa" and not (a.bios and os.path.isfile(a.bios)):
        print(f"No System Card file ({a.bios}): test skipped.")
        return 77
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(work)
    ini = os.path.join(work, f"{ed.exe}.ini")
    with open(ini, "w", encoding="utf-8") as f:
        f.write("; test configuration\nfullscreen=0\n")
        f.write(f"game_folder={os.path.abspath(game_dir)}\n")
        if a.bios:
            f.write(f"bios_file={os.path.abspath(a.bios)}\n")

    r = subprocess.run([exe, "--config", ini, "--frames", "600", "--turbo"], capture_output=True, text=True,
                       encoding="utf-8", errors="replace", timeout=300)
    print(r.stdout)
    print(r.stderr)
    ok = True
    if r.returncode != 0:
        print(f"FAILED: exited with code {r.returncode}")
        ok = False
    line, problem = CODE_LINE[ed.id]
    if line not in r.stdout:
        print(f"FAILED: {problem}")
        ok = False
    if "Window closed after 600 frames" not in r.stdout:
        print("FAILED: did not reach 600 frames")
        ok = False
    saves = glob.glob(os.path.join(work, "saves", "*.brm"))
    if len(saves) != 1 or os.path.getsize(saves[0]) != 2048:
        print(f"FAILED: save expected in {work}/saves (2048 bytes); found: {saves}")
        ok = False
    with open(ini, encoding="utf-8") as f:
        text = f.read()
        if os.path.abspath(game_dir) not in text:
            print("FAILED: the configuration lost the game folder")
            ok = False
        if a.bios and f"bios_file={os.path.abspath(a.bios)}" not in text.splitlines():
            print("FAILED: the configuration lost the System Card file")
            ok = False
        # display options: the missing ones are written; the one the test set (windowed) stays
        for key in ("fullscreen=0", "resolution=desktop", "refresh_rate=auto", "vsync=1", "window_scale=3"):
            if key not in text.splitlines():
                print(f"FAILED: the configuration does not have {key}")
                ok = False
        if DIALOG_LINE[ed.id] not in text.splitlines():
            print(f"FAILED: the configuration does not have {DIALOG_LINE[ed.id]} (the edition's default)")
            ok = False
        # B5-3: no key for a disabled feature (the test's ini had none)
        keys = {line.split("=", 1)[0] for line in text.splitlines() if "=" in line}
        disabled = re.findall(r"^profile \w+: feature '([^']+)' disabled", r.stdout, re.M)
        for name in disabled:
            for key in FEATURE_KEYS.get(name, ()):
                if key in keys:
                    print(f"FAILED: the configuration has {key}, but the feature '{name}' is disabled")
                    ok = False
        if disabled:
            print(f"OK: no settings key for the {len(disabled)} disabled features")
    print("OK: the game opened from the folder stored in the configuration." if ok else "FAILED")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
