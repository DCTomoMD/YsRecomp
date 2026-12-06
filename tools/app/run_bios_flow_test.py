"""Test: the player flow of an edition that needs the real System Card (review_jp/04_phase3b_plan.md, 3B-5).

Runs the player with no arguments (the player version: settings, System Card, disc folder), with no window and no
sound (PCE_HIDDEN_WINDOW=1: no dialogs either; SDL_AUDIO_DRIVER=dummy) and the user's data in the output folder
(PCE_USER_DIR). Every file it uses is made here: a small .cue with one data track of zero bytes and a "System Card"
file of a fixed byte pattern; nothing comes from a disc or a BIOS.

Without --disc (no disc or BIOS needed), each case writes a settings file and checks the lines the player prints:
  no-bios     no bios_file in the settings (game_folder set): it stops at the System Card, before looking at the
              disc ("No System Card (BIOS) file is set ...", "No System Card chosen: quitting.", exit code 0);
  missing     bios_file is a file that does not exist: the same stop, with the file's path in the message;
  empty       bios_file is an empty file: "<name> is not a System Card file (it is empty).";
  other-crc   bios_file is the made-up file: a warning with its CRC32 (computed here) and the profile's expected one,
              then the disc check of the made-up .cue (a profile without a title text: review_jp/04, B2-2) says it is
              not the edition's disc, and it stops ("No folder chosen: quitting.");
  dev         a .cue on the command line and no --bios: the development message (exit code 1).
In every case the settings are not rewritten (nothing was chosen; the game did not run) and no save is written.

With --disc CUE --bios BIOS --frames N (77 without them): the settings name the real System Card and the real disc's
folder; the player checks the System Card's CRC32 ("..., as expected."), finds the disc and runs N frames (--turbo) on
the interpreter to the end. No image or sound is compared.

Usage: python tools/app/run_bios_flow_test.py <player> <output dir> [--disc CUE --bios BIOS --frames N]
Exit code: 0 = ok, 1 = failed, 77 = --disc given but the disc or the BIOS is missing (test skipped).
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
import zlib

SECTOR = 2352


def run(player, user, args=()):
    env = dict(os.environ, PCE_HIDDEN_WINDOW="1", SDL_AUDIO_DRIVER="dummy", PCE_USER_DIR=user + os.sep)
    r = subprocess.run([player, *args], capture_output=True, text=True, encoding="utf-8", errors="replace", env=env,
                       timeout=900)
    return r.returncode, r.stdout + r.stderr


def ini_path(player, user):
    """The settings file the player reads: <app id>.ini (its --version line starts with the app id)."""
    code, text = run(player, user, ["--version"])
    m = re.match(r"^(\S+) edition \S+\s*$", text)
    if code != 0 or not m:
        sys.exit(f"FAILED: unexpected --version output: {text!r}")
    return os.path.join(user, m.group(1) + ".ini"), m.group(1)


def write(path, data, mode="w"):
    with open(path, mode, **({} if "b" in mode else {"encoding": "utf-8", "newline": "\n"})) as f:
        f.write(data)


def fresh(folder):
    if os.path.isdir(folder):
        shutil.rmtree(folder)
    os.makedirs(folder)


class Checker:
    def __init__(self):
        self.ok = True

    def expect(self, case, cond, what, text=None):
        if not cond:
            self.ok = False
            print(f"FAILED [{case}]: {what}")
            if text is not None:
                print("  output:\n    " + "\n    ".join(text.strip().splitlines()[-25:]))
        return cond


def make_disc(folder):
    """A .cue with one MODE1/2352 track of 16 zero sectors: a valid image that is no game."""
    os.makedirs(folder, exist_ok=True)
    write(os.path.join(folder, "game.bin"), bytes(SECTOR * 16), "wb")
    write(os.path.join(folder, "game.cue"), 'FILE "game.bin" BINARY\n  TRACK 01 MODE1/2352\n    INDEX 01 00:00:00\n')


def rom_free(player, out):
    c = Checker()
    disc = os.path.join(out, "disc")
    make_disc(disc)
    fake = os.path.join(out, "fake.pce")
    data = bytes((i * 7 + 3) & 0xFF for i in range(8192))
    write(fake, data, "wb")
    fake_crc = zlib.crc32(data) & 0xFFFFFFFF
    empty = os.path.join(out, "empty.pce")
    write(empty, b"", "wb")
    missing = os.path.join(out, "no such file.pce")

    cases = [
        ("no-bios", None, [r"^No System Card \(BIOS\) file is set in the settings \(bios_file\)\.$"]),
        ("missing", missing, [r"^System Card " + re.escape(missing) + r": This System Card file is missing or could not"
                              r" be read:$", "^" + re.escape(missing) + "$"]),
        ("empty", empty, [r"^System Card " + re.escape(empty) + r": empty\.pce is not a System Card file \(it is "
                          r"empty\)\.$"]),
        ("other-crc", fake, [r"^Warning: fake\.pce is not the System Card file this edition was tested with$",
                             rf"^\(CRC32 {fake_crc:08X}; expected [0-9A-F]{{8}}\)\. The game will start with it anyway\.$",
                             r"^Folder " + re.escape(disc) + r": game\.cue is not .+, or it is a copy with other tracks "
                             r"and other data than the supported one$",
                             r"^No folder chosen: quitting\.$"]),
    ]
    for name, bios, lines in cases:
        user = os.path.join(out, "user_" + name)
        fresh(user)
        ini, app_id = ini_path(player, user)
        settings = f"game_folder={disc}\n" + (f"bios_file={bios}\n" if bios else "")
        write(ini, settings)
        code, text = run(player, user)
        c.expect(name, code == 0, f"exit code {code}, expected 0", text)
        for pat in lines:
            c.expect(name, re.search(pat, text, re.M), f"no line matching {pat!r}", text)
        stops_at_bios = name != "other-crc"
        if stops_at_bios:
            c.expect(name, re.search(r"^No System Card chosen: quitting\.$", text, re.M),
                     "did not stop at the System Card", text)
            c.expect(name, "Folder " not in text and "No folder chosen" not in text,
                     "looked at the disc folder before the System Card", text)
        else:
            c.expect(name, "No System Card chosen" not in text, "stopped at the System Card", text)
        with open(ini, encoding="utf-8") as f:
            c.expect(name, f.read() == settings, "the settings were rewritten")
        c.expect(name, not os.path.exists(os.path.join(user, "saves")), "a save folder was written")
        if c.ok:
            print(f"ok [{name}]")

    user = os.path.join(out, "user_dev")
    fresh(user)
    _, app_id = ini_path(player, user)
    code, text = run(player, user, [os.path.join(disc, "game.cue")])
    c.expect("dev", code == 1, f"exit code {code}, expected 1", text)
    c.expect("dev", re.search(r"needs the System Card \(BIOS\) file\. Run: " + re.escape(app_id) +
                              r" --bios <System Card file> <\.cue file>, or run " + re.escape(app_id) +
                              r" with no arguments to choose the file\.$", text, re.M), "no development message", text)
    if c.ok:
        print("ok [dev]")
    return c.ok


def real_disc(player, out, cue, bios, frames):
    c = Checker()
    user = os.path.join(out, "user_real")
    fresh(user)
    ini, _ = ini_path(player, user)
    bios = os.path.abspath(bios)
    folder = os.path.dirname(os.path.abspath(cue))
    settings = f"game_folder={folder}\nbios_file={bios}\n"
    write(ini, settings)
    with open(bios, "rb") as f:
        crc = zlib.crc32(f.read()) & 0xFFFFFFFF
    code, text = run(player, user, ["--turbo", "--frames", str(frames)])
    name = "real"
    c.expect(name, code == 0, f"exit code {code}, expected 0", text)
    c.expect(name, re.search(rf"^System Card {re.escape(os.path.basename(bios))}: CRC32 {crc:08X}, as expected\.$",
                             text, re.M), "the System Card was not reported as the expected one", text)
    c.expect(name, not re.search(r"^Warning:", text, re.M), "a warning was printed", text)
    # The player is built with the generated C whenever the disc and BIOS are there (Phase 3C-1)
    c.expect(name, re.search(r"^Running the recompiled code", text, re.M), "no 'Running the recompiled code' line",
             text)
    c.expect(name, re.search(r"^Console state: [0-9A-F]{8}$", text, re.M), f"did not get to frame {frames}", text)
    c.expect(name, not re.search(r"^FAILED", text, re.M), "the run reported a failure", text)
    c.expect(name, re.search(r"^Save written to " + re.escape(os.path.join(user, "saves")), text, re.M),
             "the save was not written next to the settings", text)
    # The game adds its default settings when it runs (app_load_settings); the two keys given here stay as they were
    with open(ini, encoding="utf-8") as f:
        kept = [line for line in f.read().splitlines() if line.startswith(("game_folder=", "bios_file="))]
    c.expect(name, kept == settings.splitlines(), f"game_folder/bios_file changed: {kept}")
    if c.ok:
        print("ok [real]: System Card checked, disc found, ran to the end on the interpreter")
    return c.ok


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("player")
    ap.add_argument("out")
    ap.add_argument("--disc")
    ap.add_argument("--bios")
    ap.add_argument("--frames", type=int, default=600)
    a = ap.parse_args()
    out = os.path.abspath(a.out)
    os.makedirs(out, exist_ok=True)
    if a.disc or a.bios:
        missing = [p for p in (a.disc, a.bios) if not p or not os.path.exists(p)]
        if missing:
            print(f"missing disc or BIOS ({' / '.join(str(p) for p in missing)}): test skipped")
            return 77
        ok = real_disc(a.player, out, a.disc, a.bios, a.frames)
    else:
        ok = rom_free(a.player, out)
    print("OK" if ok else "RESULT: failed")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
