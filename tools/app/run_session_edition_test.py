"""Test: a recorded session belongs to one edition of the game (review_jp/01_profile_design.md, chapter 8; 3B-6).

The player writes "# edition: <id>" in the header of the sessions it records, and refuses to replay (--input) a
session of another edition (runtime/app/session_edition.c); a session without the line is from before it: edition
usa. The Python tools refuse the same way (tools/editions.py, session_edition).

Every file is made here (no disc, no BIOS): the player runs in development (--bios with a made-up "System Card",
a .cue of 16 zero sectors) for 3 frames (--turbo), with no window and no sound and the user's data in the output
folder; nothing it runs is checked but that it runs to the end.
  record          --record: the session written has the "# edition: <own>" line (own = the player's edition, from
                  --version);
  replay-own      that session replays (--input): it runs to the end;
  none / usa / zz a session without the line (edition usa), with "# edition: usa" and with a made-up edition: refused
                  with the message (exit code 1, nothing runs), unless it is the player's own edition;
  tool-*          tools/trace/check_session.py: a session of the player's edition with --edition of another one, and
                  one without the line with --edition <own> (when own is not usa), exit with 2 and the reason; with
                  --edition <own>, a session of its edition gets past the check (it stops later, at its header without
                  'game' or 'frames').

Usage: python tools/app/run_session_edition_test.py <player> <output dir>
Exit code: 0 = ok, 1 = failed.
"""
import argparse
import glob
import os
import re
import subprocess
import sys

import run_bios_flow_test as bf

HERE = os.path.dirname(os.path.abspath(__file__))
CHECK_SESSION = os.path.join(os.path.dirname(HERE), "trace", "check_session.py")
NONE = "usa"  # the edition of a session without the line (runtime/app/session_edition.h, SESSION_EDITION_NONE)


def run_player(player, out, args):
    env = dict(os.environ, PCE_HIDDEN_WINDOW="1", SDL_AUDIO_DRIVER="dummy", PCE_USER_DIR=os.path.join(out, "user") +
               os.sep)
    r = subprocess.run([player, "--bios", os.path.join(out, "fake.pce"), *args, "--turbo", "--frames", "3",
                        os.path.join(out, "disc", "game.cue")],
                       capture_output=True, text=True, encoding="utf-8", errors="replace", env=env, cwd=out,
                       timeout=300)
    return r.returncode, r.stdout + r.stderr


def ran(text):
    return re.search(r"^Console state: [0-9A-F]{8}$", text, re.M) is not None


def write_session(path, edition):
    head = "# A made-up session (tools/app/run_session_edition_test.py)\n"
    if edition is not None:
        head += f"# edition: {edition}\n"
    bf.write(path, head + "0 -\n")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("player")
    ap.add_argument("out")
    a = ap.parse_args()
    out = os.path.abspath(a.out)
    bf.fresh(out)
    os.makedirs(os.path.join(out, "user"))
    bf.make_disc(os.path.join(out, "disc"))
    bf.write(os.path.join(out, "fake.pce"), bytes((i * 7 + 3) & 0xFF for i in range(8192)), "wb")
    c = bf.Checker()
    code, text = bf.run(a.player, os.path.join(out, "user"), ["--version"])
    m = re.match(r"^(\S+) edition (\S+)\s*$", text)
    if code != 0 or not m:
        print(f"FAILED: unexpected --version output: {text!r}")
        return 1
    app_id, own = m.groups()

    # record: the header names the player's edition
    rec = os.path.join(out, "recorded")
    code, text = run_player(a.player, out, ["--record", rec])
    files = sorted(glob.glob(os.path.join(rec, "session_*.txt")))
    c.expect("record", code == 0 and ran(text), f"exit code {code}, did not run to the end", text)
    if c.expect("record", len(files) == 1, f"{len(files)} sessions recorded, expected 1", text):
        with open(files[0], encoding="utf-8") as f:
            header = f.read()
        lines = re.findall(r"^# edition: (.*)$", header, re.M)
        c.expect("record", lines == [own], f"'# edition:' lines {lines}, expected ['{own}']", header)
        if c.ok:
            print(f"ok [record]: '# edition: {own}' in the header")
        code, text = run_player(a.player, out, ["--input", files[0]])
        c.expect("replay-own", code == 0 and ran(text), f"exit code {code}, did not run to the end", text)
        c.expect("replay-own", "cannot be replayed" not in text, "refused", text)
        if c.ok:
            print("ok [replay-own]")

    for name, edition in (("none", None), ("usa", "usa"), ("zz", "zz")):
        session = os.path.join(out, f"s_{name}.txt")
        write_session(session, edition)
        recorded = edition or NONE
        code, text = run_player(a.player, out, ["--input", session])
        if recorded == own:
            c.expect(name, code == 0 and ran(text), f"exit code {code}, did not run to the end", text)
        else:
            note = (r' \(it has no "# edition:" line: sessions from before the line are of edition \'' + NONE + r"'\)"
                    if edition is None else "")
            c.expect(name, code == 1, f"exit code {code}, expected 1", text)
            c.expect(name, re.search(r"^The session " + re.escape(os.path.basename(session)) + " is of edition '" +
                                     re.escape(recorded) + "'" + note + ", but " + re.escape(app_id) +
                                     " is edition '" + re.escape(own) + "':$", text, re.M), "no refusal line", text)
            c.expect(name, re.search(r"^it cannot be replayed here\. Replay it with the program of edition '" +
                                     re.escape(recorded) + r"'\.$", text, re.M), "no second refusal line", text)
            c.expect(name, not ran(text) and not re.search(r"^(Interpreter only|Running the recompiled code)", text,
                                                           re.M), "the game ran", text)
        if c.ok:
            print(f"ok [{name}]: {'replayed' if recorded == own else 'refused'}")

    # The Python tools: tools/editions.py, session_edition (check_session.py stops before running anything)
    def tool(name, edition_line, expected, pattern):
        session = os.path.join(out, f"t_{name}.txt")
        write_session(session, edition_line)
        r = subprocess.run([sys.executable, CHECK_SESSION, session, "--edition", expected, "--work",
                            os.path.join(out, "work")], capture_output=True, text=True, encoding="utf-8",
                           errors="replace", timeout=120)
        text = r.stdout + r.stderr
        c.expect("tool-" + name, r.returncode == 2, f"exit code {r.returncode}, expected 2", text)
        c.expect("tool-" + name, re.search(pattern, text, re.M), f"no line matching {pattern!r}", text)
        if c.ok:
            print(f"ok [tool-{name}]")

    other = "zz" if own != "zz" else "yy"
    tool("other", own, other, rf"^the session is of edition '{re.escape(own)}', not '{other}'$")
    if own != NONE:
        tool("none", None, own, rf"^the session is of edition '{NONE}' \(no '# edition:' line\), not '{re.escape(own)}'$")
    tool("own", own, own, r"^session header without 'game' or 'frames'$")

    print("OK" if c.ok else "RESULT: failed")
    return 0 if c.ok else 1


if __name__ == "__main__":
    sys.exit(main())
