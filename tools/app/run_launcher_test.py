"""Test app_launcher_ys: the start menu before the game, with keys pressed automatically.

Runs `YsRecomp --config <ini> --launcher-test <folder> --frames 120 --turbo` twice (Ys III, Ys IV,
"not released", back to Ys I & II and start) in a new folder and checks that:
  - 1st time: the hidden console records the 3 Ys effects, stores launcher_sfx.bin and copies the menu font;
  - 2nd time: the effects come from launcher_sfx.bin (without the hidden console);
  - Ys I & II was chosen and the game ran the requested frames;
  - the 3 saved screens exist, have an image (are not black) and differ from each other.

--edition jp (Phase 3B-7, test app_launcher_ysjp): the player of the JP edition (YsIandII_JP), with the System Card
file in the settings (--bios, required by that edition). Since Phase 3C-13 its profile has the launcher effects: the
hidden console runs with that BIOS file, and launcher_sfx.bin must hold the effects $13, $12 and $17, each one with sound.
Since 3D it has the menu font too: menu_font.bin must be written, as in the USA edition. Its own game ("Ys I & II", the profile's launcher name) is
chosen; the screens and the options menu as above.

Usage: run_launcher_test.py [--edition usa|jp] [--bios FILE] PLAYER DISC_FOLDER WORK_FOLDER
Without the disc (or, for jp, the BIOS file): exit code 77 (skipped).
"""
import argparse
import glob
import hashlib
import os
import shutil
import struct
import subprocess
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
import editions  # noqa: E402

# Per edition: the launcher's first game (identity.launcher_name of runtime/profile/profile_<id>.c) and whether its
# profile has the launcher effects (launcher_sfx) and the menu font (menu_font)
EXPECT = {"usa": ("Ys Book I & II", True, True), "jp": ("Ys I & II", True, True)}
# Effect numbers checked in launcher_sfx.bin (cursor, confirm, "not released"); usa: app_launcher_ys keeps its checks
SFX_NUMBERS = {"jp": [0x13, 0x12, 0x17]}


def read_sfx(path):
    """[(number, samples, peak)] of launcher_sfx.bin (app/launcher_sound.c: 8-byte magic; number, count, stereo)."""
    with open(path, "rb") as f:
        d = f.read()
    out, p = [], 8
    while p < len(d):
        number, n = struct.unpack_from("<BI", d, p)
        pcm = struct.unpack_from(f"<{n * 2}h", d, p + 5)
        out.append((number, n, max(map(abs, pcm), default=0)))
        p += 5 + n * 4
    return out


def lit_fraction(bmp):
    """Fraction of pixels that are not black (SDL 24- or 32-bit BMP)."""
    with open(bmp, "rb") as f:
        d = f.read()
    off = struct.unpack("<I", d[10:14])[0]
    w, h = struct.unpack("<ii", d[18:26])
    bp = struct.unpack("<H", d[28:30])[0] // 8
    stride = (w * bp + 3) & ~3
    lit = total = 0
    for y in range(0, abs(h), 4):
        row = d[off + y * stride: off + y * stride + w * bp]
        for x in range(0, w, 4):
            total += 1
            lit += sum(row[x * bp: x * bp + 3]) > 30
    return lit / max(total, 1)


def run(exe, ini, work):
    r = subprocess.run([exe, "--config", ini, "--launcher-test", work, "--frames", "120", "--turbo"],
                       capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=300)
    print(r.stdout)
    print(r.stderr)
    return r


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("exe")
    ap.add_argument("game_dir")
    ap.add_argument("work")
    editions.add_argument(ap)
    ap.add_argument("--bios", help="System Card file written to the settings (bios_file; needed by jp)")
    a = ap.parse_args()
    exe, game_dir, work = a.exe, a.game_dir, a.work
    ed = editions.get(a.edition)
    game, has_sfx, has_font = EXPECT[ed.id]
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
    ok = True

    def need(cond, msg):
        nonlocal ok
        if not cond:
            print(f"FAILED: {msg}")
            ok = False

    r = run(exe, ini, work)
    need(r.returncode == 0, f"1st time exited with code {r.returncode}")
    if has_sfx:
        need("recorded by the hidden console: 3 of 3" in r.stdout, "the hidden console did not record the 3 effects")
        need(os.path.isfile(os.path.join(work, "launcher_sfx.bin")), "launcher_sfx.bin was not written")
    else:  # NULL part of the profile: nothing taken from the disc for the launcher
        need("hidden console" not in r.stdout and "Ys effects" not in r.stdout,
             "effects were recorded or read, but the profile has no launcher effects")
        need(not os.path.exists(os.path.join(work, "launcher_sfx.bin")), "launcher_sfx.bin was written")
    if has_font:
        need(os.path.isfile(os.path.join(work, "menu_font.bin")), "the menu font was not copied")
    else:
        need(not os.path.exists(os.path.join(work, "menu_font.bin")), "menu_font.bin was written")
    if ed.id in SFX_NUMBERS and os.path.isfile(os.path.join(work, "launcher_sfx.bin")):
        sfx = read_sfx(os.path.join(work, "launcher_sfx.bin"))
        print("launcher_sfx.bin:", ", ".join(f"${n:02X} {c / 44100:.2f} s peak {p}" for n, c, p in sfx))
        need([n for n, _, _ in sfx] == SFX_NUMBERS[ed.id], "launcher_sfx.bin: other effect numbers")
        need(all(c > 0 and p > 500 for _, c, p in sfx), "launcher_sfx.bin: a silent effect")
    need(f"Launcher: {game} chosen" in r.stdout, f"{game} was not chosen")
    need("Window closed after 120 frames" in r.stdout, "the game did not run after the launcher")
    need("options menu opened" in r.stdout and "options menu closed" in r.stdout,
         "the options menu did not open and close in the launcher")
    shots = [os.path.join(work, f"launcher_{t}.bmp") for t in (40, 70, 110, 150)]
    hashes = set()
    for s in shots:
        if not os.path.isfile(s):
            need(False, f"screen {s} was not saved")
            continue
        frac = lit_fraction(s)
        need(frac > 0.3, f"{os.path.basename(s)}: only {frac:.0%} of the screen has an image")
        with open(s, "rb") as f:
            hashes.add(hashlib.md5(f.read()).hexdigest())
    need(len(hashes) == 4, "saved screens are equal (the choice, the message or the menu did not change the image)")

    r = run(exe, ini, work)
    need(r.returncode == 0, f"2nd time exited with code {r.returncode}")
    if has_sfx:
        need("Ys effects read from" in r.stdout and "hidden console" not in r.stdout,
             "2nd time: the effects did not come from launcher_sfx.bin")
    else:
        need("hidden console" not in r.stdout and "Ys effects" not in r.stdout, "2nd time: effects recorded or read")
    need(f"Launcher: {game} chosen" in r.stdout, f"2nd time: {game} was not chosen")
    if has_sfx:
        print("OK: start menu, Ys effects and start of the game." if ok else "FAILED")
    else:
        print(f"OK: start menu without effects ({ed.id}: no launcher_sfx in the profile) and start of the game."
              if ok else "FAILED")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
