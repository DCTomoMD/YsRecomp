"""Test: a session that starts from a save state is refused by whoever cannot start from it (review_jp/07, S11; 3E-4).

Loading a state while recording starts a recording with "# state: <name>.state" in its header, and the state next to it
(runtime/app/session_state.h). Without that file its buttons mean nothing: replaying them from the power-on would show
some other game without a word. Every file is made here (no disc, no BIOS): a made-up "System Card" and .cue, as in
run_session_edition_test.py.
  plain     the same session without the line runs in the player and in the trace tool (so the refusals below come from
            the line)
  missing   the state is not there: both refuse (exit code 1), say that the file is missing, and run nothing
  damaged   the state is there but is not one: both refuse it (exit code 1), and run nothing
  geargrafx check_session.py, which compares with Geargrafx, says NOT COMPARED and exits with 3 (neither equal nor
            different), with or without the file
  bios      run_bios_check.py leaves it out

Usage: python tools/app/run_session_state_test.py <player> <trace tool> <output dir>
Exit code: 0 = ok, 1 = failed.
"""
import argparse
import os
import re
import subprocess
import sys

import run_bios_flow_test as bf
import run_session_edition_test as se

TRACE = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "trace")


def run(cmd):
    r = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=300)
    return r.returncode, r.stdout + r.stderr


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    for arg in ("player", "trace", "out"):
        ap.add_argument(arg)
    a = ap.parse_args()
    out = os.path.abspath(a.out)
    bf.fresh(out)
    os.makedirs(os.path.join(out, "user"))
    bf.make_disc(os.path.join(out, "disc"))
    cue, bios = os.path.join(out, "disc", "game.cue"), os.path.join(out, "fake.pce")
    bf.write(bios, bytes((i * 7 + 3) & 0xFF for i in range(8192)), "wb")
    c = bf.Checker()
    _, text = bf.run(a.player, os.path.join(out, "user"), ["--version"])
    m = re.match(r"^\S+ edition (\S+)\s*$", text)
    if not m:
        print(f"FAILED: unexpected --version output: {text!r}")
        return 1
    own = m.group(1)

    def session(name, state):
        path = os.path.join(out, f"session_{name}.txt")
        bf.write(path, f"# A made-up session (tools/app/run_session_state_test.py)\n# edition: {own}\n# game: {cue}\n"
                       f"# bios: {bios}\n" + (f"# state: {state}\n" if state else "") + "# frames: 3\n0 -\n2 RUN\n")
        return path

    def replay(path):
        """(who, exit code, output, did it run?) of the player and of the trace tool"""
        code, text = se.run_player(a.player, out, ["--input", path])
        yield "player", code, text, se.ran(text)
        image = os.path.join(out, "end.ppm")
        if os.path.exists(image):
            os.remove(image)
        code, text = run([a.trace, "--frame", "--input", path, "--bios", bios, cue, "3", image])
        yield "trace", code, text, os.path.exists(image)

    for who, code, text, ran in replay(session("plain", None)):
        c.expect("plain", code == 0 and ran, f"{who}: exit code {code}, did not run to the end", text)
    missing, damaged = session("missing", "session_missing.state"), session("damaged", "session_damaged.state")
    bf.write(os.path.join(out, "session_damaged.state"), bytes(range(256)) * 8, "wb")
    for name, path, reason in (("missing", missing, "the file is missing (it must be next to the session)"),
                               ("damaged", damaged, "the file is damaged or is not a save state")):
        for who, code, text, ran in replay(path):
            c.expect(name, code == 1 and not ran, f"{who}: exit code {code} (expected 1), ran: {ran}", text)
            c.expect(name, "starts from a save state" in text and reason in text, f"{who}: no reason", text)
        code, text = run([sys.executable, os.path.join(TRACE, "check_session.py"), path])
        c.expect("geargrafx", code == 3 and "NOT COMPARED" in text and "EQUAL" not in text,
                 f"check_session.py: exit code {code}, expected 3", text)
    code, text = run([sys.executable, os.path.join(TRACE, "run_bios_check.py"), "--edition", own, "--bios-check", a.trace,
                      missing])  # never run: the only session is left out
    c.expect("bios", code == 77 and "1 session(s) that start from a save state (# state:) left out" in text,
             f"run_bios_check.py: exit code {code}, expected 77", text)
    print("session_state_test: " + ("OK" if c.ok else "FAILED"))
    return 0 if c.ok else 1


if __name__ == "__main__":
    sys.exit(main())
