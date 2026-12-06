"""Test: the player version refuses a folder without the edition's disc (review_jp/04_phase3b_plan.md, 3B-6, Q1).

Runs the player with no arguments (the player version), with no window and no sound (PCE_HIDDEN_WINDOW=1: no
dialogs; SDL_AUDIO_DRIVER=dummy) and the user's data in the output folder (PCE_USER_DIR). The settings name a made-up
"System Card" (bios_file: the edition's profile warns about its CRC32 and goes on, tools/app/run_bios_flow_test.py)
and the folder of each case (game_folder). The disc check (runtime/app/disc_id.c) must refuse it with its message,
and the player stops ("No folder chosen: quitting.", exit code 0) without rewriting the settings or writing a save.

Without --other (no disc needed; every file is made here, nothing comes from a disc or a BIOS):
  no-cue       an empty folder: "There is no .cue file in this folder:" and the folder;
  missing-bin  a .cue whose .bin is not there: "This file is missing or could not be read:" and the .bin's name;
  bad-cue      a .cue with a TRACK line before any FILE line: "... is not a valid .cue sheet" and the reason;
  not-game     a valid image of 16 zero sectors: "... is not <game>, or it is a copy with other tracks and other data
               than the supported one" (a profile without a title text tells its disc by its numbers only).
With --other CUE (77 when it is empty or missing): the folder of another edition's disc is refused with the not-game
message (the numbers of one edition's disc are not another's).

Usage: python tools/app/run_disc_test.py <player> <output dir> [--other CUE]
Exit code: 0 = ok, 1 = failed, 77 = --other given but the disc is not there (test skipped).
"""
import argparse
import os
import re
import sys

import run_bios_flow_test as bf


def check_case(player, out, name, folder, lines, c):
    user = os.path.join(out, "user_" + name)
    bf.fresh(user)
    ini, _ = bf.ini_path(player, user)
    settings = f"game_folder={folder}\nbios_file={os.path.join(out, 'fake.pce')}\n"
    bf.write(ini, settings)
    code, text = bf.run(player, user)
    c.expect(name, code == 0, f"exit code {code}, expected 0", text)
    c.expect(name, re.search(r"^Warning: fake\.pce is not the System Card file", text, re.M),
             "the made-up System Card was not checked first", text)
    for pat in lines + [r"^No folder chosen: quitting\.$"]:
        c.expect(name, re.search(pat, text, re.M), f"no line matching {pat!r}", text)
    c.expect(name, not re.search(r"^Interpreter only|^Running the recompiled code|^Console state:", text, re.M), "the game started", text)
    with open(ini, encoding="utf-8") as f:
        c.expect(name, f.read() == settings, "the settings were rewritten")
    c.expect(name, not os.path.exists(os.path.join(user, "saves")), "a save folder was written")
    if c.ok:
        print(f"ok [{name}]")


def not_game(folder, cue_name):
    return (r"^Folder " + re.escape(folder) + ": " + re.escape(cue_name) +
            r" is not .+, or it is a copy with other tracks and other data than the supported one$")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("player")
    ap.add_argument("out")
    ap.add_argument("--other", help="another edition's disc (.cue), whose folder must be refused")
    a = ap.parse_args()
    out = os.path.abspath(a.out)
    os.makedirs(out, exist_ok=True)
    bf.write(os.path.join(out, "fake.pce"), bytes((i * 7 + 3) & 0xFF for i in range(8192)), "wb")
    c = bf.Checker()

    if a.other is not None:
        if not a.other or not os.path.exists(a.other):
            print(f"missing disc ({a.other or 'none given'}): test skipped")
            return 77
        folder = os.path.dirname(os.path.abspath(a.other))
        check_case(a.player, out, "other-edition", folder, [not_game(folder, os.path.basename(a.other))], c)
    else:
        empty = os.path.join(out, "no_cue")
        bf.fresh(empty)
        check_case(a.player, out, "no-cue", empty,
                   [r"^Folder " + re.escape(empty) + r": There is no \.cue file in this folder:$",
                    "^" + re.escape(empty) + "$"], c)

        missing = os.path.join(out, "missing_bin")
        bf.fresh(missing)
        bf.write(os.path.join(missing, "game.cue"),
                 'FILE "game.bin" BINARY\n  TRACK 01 MODE1/2352\n    INDEX 01 00:00:00\n')
        check_case(a.player, out, "missing-bin", missing,
                   [r"^Folder " + re.escape(missing) + r": This file is missing or could not be read:$",
                    r"^game\.bin$"], c)

        bad = os.path.join(out, "bad_cue")
        bf.fresh(bad)
        bf.write(os.path.join(bad, "game.bin"), bytes(bf.SECTOR * 16), "wb")
        bf.write(os.path.join(bad, "game.cue"), '  TRACK 01 MODE1/2352\nFILE "game.bin" BINARY\n')
        check_case(a.player, out, "bad-cue", bad,
                   [r"^Folder " + re.escape(bad) + r": The file game\.cue is not a valid \.cue sheet$",
                    r"^\(TRACK before FILE\)\.$"], c)

        game = os.path.join(out, "not_game")
        bf.fresh(game)
        bf.make_disc(game)
        check_case(a.player, out, "not-game", game, [not_game(game, "game.cue")], c)

    print("OK" if c.ok else "RESULT: failed")
    return 0 if c.ok else 1


if __name__ == "__main__":
    sys.exit(main())
