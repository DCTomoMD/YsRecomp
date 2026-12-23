"""Test app_package_ys: the player package runs in a clean folder.

Builds the package (make_package.py) and checks that the folder and the .zip hold only YsRecomp.exe and README.txt.
Then extracts the .zip into a Windows temporary folder (outside the project: no reference/, roms/, build/),
puts next to the .exe a YsRecomp.ini with only the disc folder (as it is after the player picks it; the
folder picker window would block the test) and runs the .exe with no game arguments, from inside that folder:
  - the disc is recognized and the recompiled code runs 600 frames;
  - the save goes to saves/ next to the .exe (2 KB);
  - with record_sessions=1, the recorded session goes to sessions/ next to the .exe.
Also checks that building the package again keeps YsRecomp.ini, saves/, sessions/ and menu_font.bin.

--edition jp (Phase 3B-7, test app_package_ysjp): the JP edition's package (YsIandII_JP, README from
package/README_jp*.txt), with the System Card file in the settings too (--bios: bios_file, required by that edition).
It runs the JP generated C ("Running the recompiled code" line, since Phase 3C-1); menu_font.bin and
launcher_sfx.bin are not shipped, as in the USA edition.

Usage: run_package_test.py [--edition usa|jp] [--bios FILE] YsRecomp.exe DISC_FOLDER WORK_FOLDER
Without the disc in the folder (or, for jp, the BIOS file): checks only the package and exits with 77 (skipped).
"""
import argparse
import glob
import os
import shutil
import subprocess
import sys
import tempfile
import zipfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import make_package  # noqa: E402
import editions  # noqa: E402  (tools/, put on the path by make_package)

# Per edition: the line that says which code ran (the JP edition has its generated C since Phase 3C-1)
CODE_LINE = {"usa": "Running the recompiled code", "jp": "Running the recompiled code"}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("exe")
    ap.add_argument("game_dir")
    ap.add_argument("work")
    editions.add_argument(ap)
    ap.add_argument("--bios", help="System Card file written to the settings (bios_file; needed by jp)")
    a = ap.parse_args()
    exe, game_dir, work = a.exe, a.game_dir, a.work
    p = make_package.Package(a.edition)
    name = p.exe
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(work)
    r = make_package.make(exe, work, a.edition)
    if not r:
        print("FAILED: the package was not built")
        return 1
    folder, zip_path = r
    images = make_package.launcher_images()
    expected = sorted(list(p.files) + (["launcher"] if images else []))
    if sorted(os.listdir(folder)) != expected:
        print(f"FAILED: the package folder has {sorted(os.listdir(folder))}, expected {expected}")
        return 1
    with zipfile.ZipFile(zip_path) as z:
        names = sorted(z.namelist())
    want = sorted([f"{name}/{n}" for n in p.files] + [f"{name}/launcher/{n}" for n in images])
    if names != want:
        print(f"FAILED: the zip has {names}")
        return 1
    print(f"OK: package with {expected} ({os.path.getsize(zip_path) // 1024} KB zipped)")
    # Build again on top of a folder that was played in: configuration, saves and sessions stay
    for sub in ("saves", "sessions", "stale") + p.PLAYER_DATA[a.edition]:
        os.makedirs(os.path.join(folder, sub))
        open(os.path.join(folder, sub, "x"), "w").close()
    for f_name in (f"{name}.ini", "menu_font.bin", "launcher_sfx.bin", "stale.txt"):
        open(os.path.join(folder, f_name), "w").close()
    make_package.make(exe, work, a.edition)
    kept = sorted(os.listdir(folder))
    if kept != sorted(expected + list(p.keep)):
        print(f"FAILED: after building again, the folder has {kept}")
        return 1
    print(f"OK: building again keeps the player's {', '.join(p.keep)} (and nothing else)")

    if not glob.glob(os.path.join(game_dir, "*.cue")):
        print(f"No .cue in {game_dir}: running-package test skipped.")
        return 77
    if a.edition != "usa" and not (a.bios and os.path.isfile(a.bios)):
        print(f"No System Card file ({a.bios}): running-package test skipped.")
        return 77
    clean = tempfile.mkdtemp(prefix="ysrecomp_package_")
    try:
        with zipfile.ZipFile(zip_path) as z:
            z.extractall(clean)
        game = os.path.join(clean, name)
        ini = os.path.join(game, f"{name}.ini")
        with open(ini, "w", encoding="utf-8") as f:
            f.write(f"fullscreen=0\nrecord_sessions=1\ngame_folder={os.path.abspath(game_dir)}\n")
            if a.bios:
                f.write(f"bios_file={os.path.abspath(a.bios)}\n")
        r = subprocess.run([os.path.join(game, f"{name}.exe"), "--frames", "600", "--turbo"], cwd=game,
                           capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=300)
        out = r.stdout + r.stderr
        ok = True
        if r.returncode != 0:
            print(out[-3000:])
            print(f"FAILED: exited with code {r.returncode}")
            ok = False
        for line in (CODE_LINE[a.edition], "Window closed after 600 frames"):
            if line not in out:
                print(f"FAILED: '{line}' missing from the output")
                ok = False
        saves = glob.glob(os.path.join(game, "saves", "*.brm"))
        if len(saves) != 1 or os.path.getsize(saves[0]) != 2048:
            print(f"FAILED: save expected in saves/ next to the .exe (2048 bytes); found: {saves}")
            ok = False
        # record_sessions=1: the session goes to sessions/ next to the .exe (without the recording's .tmp)
        rec = sorted(os.listdir(os.path.join(game, "sessions"))) if os.path.isdir(os.path.join(game, "sessions")) else []
        txt = [n for n in rec if n.endswith(".txt")]
        if len(txt) != 1 or len(rec) != 1:
            print(f"FAILED: expected 1 session in sessions/ next to the .exe; found: {rec}")
            ok = False
        else:
            with open(os.path.join(game, "sessions", txt[0]), encoding="utf-8") as f:
                head = f.read()
            if "# frames: 600\n" not in head:
                print(f"FAILED: the recorded session does not have '# frames: 600':\n{head[:500]}")
                ok = False
        print("OK: the package ran in a clean folder and reached the game." if ok else "FAILED")
        return 0 if ok else 1
    finally:
        shutil.rmtree(clean, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
