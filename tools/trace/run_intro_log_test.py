"""Test intro_log_ysjp: the intro and intro_skip parts of a profile, checked by the run (Phase 3C-11,
review_jp/06_phase3c_plan.md chapter 19).

Runs a trace tool with --intro-log (tools/trace/ys_intro_log.c) and compares its summary with what is expected: the screen
fades the intro script really runs (address, value, frame: found from the code bytes, whatever the profile lists), the
frames where app/ys_intro.c (reading the profile) reports each screen and the main menu, the 1st frame where the game
takes RUN, the frame of the disc's first program. The same with the USA disc (no BIOS) as the control of the method:
its four fades and three screens are those of app_intro_ys.

Usage: run_intro_log_test.py --case NAME EXE FRAMES EXPECT [EXPECT...] -- TRACE ARGS [--case ...]
  EXPECT: fades=$4C59(FF)@657[,...]  or  key=value with key in first, nec, logo, copyright, menu, accepted
  TRACE ARGS: the trace tool's arguments before the frame count (the disc .cue last); a missing file (disc, BIOS) = 77.
Prints "intro_log_test: OK" when every case matches.
"""
import os
import re
import subprocess
import sys
import tempfile

KEYS = {"first": "first program", "nec": "nec", "logo": "logo", "copyright": "copyright", "menu": "menu",
        "accepted": "RUN first accepted"}


def parse_cases(argv):
    cases, i = [], 0
    while i < len(argv):
        if argv[i] != "--case":
            raise SystemExit(f"expected --case, got {argv[i]}")
        name, exe, frames = argv[i + 1], argv[i + 2], argv[i + 3]
        j = argv.index("--", i + 4)
        expects = argv[i + 4:j]
        k = j + 1
        while k < len(argv) and argv[k] != "--case":
            k += 1
        cases.append((name, exe, frames, expects, argv[j + 1:k]))
        i = k
    return cases


def run_case(name, exe, frames, expects, args):
    for a in args:
        if a.lower().endswith((".cue", ".pce")) and not os.path.exists(a):
            print(f"{name}: no file {a}: test skipped.")
            return None
    with tempfile.TemporaryDirectory() as tmp:
        r = subprocess.run([exe, "--frame", "--intro-log", *args, frames, os.path.join(tmp, "x.ppm")],
                           capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=900)
    lines = [l for l in r.stdout.splitlines() if l.startswith("intro-log:")]
    print("\n".join(f"{name}: {l}" for l in lines))
    if r.returncode != 0:
        print(f"{name}: FAILED: exit code {r.returncode}\n{r.stderr[-500:]}")
        return False
    fades = next((l for l in lines if l.startswith("intro-log: screen fades")), "")
    got_fades = ",".join(re.findall(r"\$[0-9A-F]{4}\([0-9A-F]{2}\)@\d+", fades))
    summary = next((l for l in lines if l.startswith("intro-log: first program")), "")
    ok = True
    for e in expects:
        key, want = e.split("=", 1)
        if key == "fades":
            got = got_fades
        else:
            m = re.search(re.escape(KEYS[key]) + r" (-?\d+)", summary)
            got = m.group(1) if m else None
        if got != want:
            print(f"{name}: FAILED: {key} = {got}, expected {want}")
            ok = False
    return ok


def main():
    results = [run_case(*c) for c in parse_cases(sys.argv[1:])]
    if any(r is None for r in results):
        return 77
    ok = all(results)
    print("intro_log_test: OK" if ok else "intro_log_test: FAILED")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
