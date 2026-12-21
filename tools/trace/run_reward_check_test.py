"""Test reward_check_ysjp (Phase 3C-9, review_jp/06_phase3c_plan.md chapter 17): the reward part of the JP profile,
checked by the run.

Runs --reward-check (tools/trace/ys_reward_check.c: the hooks through app/ys_reward.c, the player's reader) at the same
time on:
  1. the USA trace (ys_trace) on a USA recording (the control of the method): KILLS_USA kills, each paid, the walker
     read at the profile's address ($2022) the only walker whose HP reached 0 in that frame, GOLD and EXP stored as the
     hooks read them;
  2. the JP trace (ys_trace_jp) on the user's recording (with its save), the whole of it: the same, KILLS_JP kills;
  3. the JP trace on the first WRONG_FRAMES frames, reading the walker one byte further (--reward-check-walker, the
     profile's + 1): kills found, and in none of them is that walker the one that died (a wrong walker address fails).
A wrong hook (PC, bank or code bytes) finds no kill; a wrong walker fails 1/2 as 3 does; wrong GOLD or EXP addresses
(common part) fail the stores.

Usage: python tools/trace/run_reward_check_test.py <ys_trace> <usa.cue> <usa_session.txt> <usa_frames>
           <ys_trace_jp> <jp.cue> <jp_bios.pce> <jp_session.txt> <output dir>
           --kills-usa N --kills-jp N --wrong WALKER_HEX WRONG_FRAMES
The sessions' saves are the .brm next to them. Exit code: 0 = ok, 1 = failed, 77 = a disc or BIOS missing (skipped).
"""
import argparse
import os
import re
import subprocess
import sys


def session_frames(path):
    for line in open(path, encoding="utf-8"):
        m = re.match(r"# frames: (\d+)", line)
        if m:
            return m.group(1)
    raise SystemExit(f"run_reward_check_test: no '# frames:' line in {path}")


SUMMARY = re.compile(r"reward check: (\d+) kills, (\d+) paid, (\d+) event sums, (\d+) lost; the kill's walker died in "
                     r"the frame (\d+) of (\d+) \(the only one in (\d+); 1st other: (-?\d+)\); GOLD stored as read "
                     r"(\d+) of (\d+), EXP (\d+) of (\d+)")


def summary(name, out):
    m = SUMMARY.search(out)
    for line in out.splitlines():
        if line.startswith("reward check: ") and ("kills," in line or "read at" in line or "NOT THIS" in line):
            print(f"  {name}: {line}")
    if not m:
        print(out[-1500:])
        return None
    return [int(x) for x in m.groups()]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    for n in ("usa_trace", "usa_cue", "usa_session", "usa_frames", "jp_trace", "jp_cue", "jp_bios", "jp_session",
              "out"):
        ap.add_argument(n)
    ap.add_argument("--kills-usa", type=int, required=True)
    ap.add_argument("--kills-jp", type=int, required=True)
    ap.add_argument("--wrong", nargs=2, required=True)
    a = ap.parse_args()
    for f in (a.usa_cue, a.jp_cue, a.jp_bios):
        if not os.path.isfile(f):
            print(f"reward_check_test: skipped, {f} not found")
            return 77
    os.makedirs(a.out, exist_ok=True)
    usa_bram = os.path.splitext(a.usa_session)[0] + ".brm"
    jp_bram = os.path.splitext(a.jp_session)[0] + ".brm"
    jp_base = [a.jp_trace, "--frame", "--bios", a.jp_bios, "--input", a.jp_session, "--bram", jp_bram]
    runs = {
        "USA": [a.usa_trace, "--frame", "--reward-check", "--input", a.usa_session, "--bram", usa_bram, a.usa_cue,
                a.usa_frames, os.path.join(a.out, "usa.ppm")],
        "JP": jp_base + ["--reward-check", a.jp_cue, session_frames(a.jp_session), os.path.join(a.out, "jp.ppm")],
        "JP wrong": jp_base + ["--reward-check-walker", a.wrong[0], a.jp_cue, a.wrong[1],
                               os.path.join(a.out, "jp_wrong.ppm")],
    }
    procs = {k: subprocess.Popen(v, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, encoding="utf-8",
                                 errors="replace") for k, v in runs.items()}
    outs = {}
    for k, p in procs.items():
        outs[k] = p.communicate(timeout=1800)[0]
        if p.returncode != 0:
            print(f"{k}: exit {p.returncode}")
    fails = []
    for k in runs:
        if procs[k].returncode != 0:
            fails.append(f"{k}: exit {procs[k].returncode}")
    for name, want in (("USA", a.kills_usa), ("JP", a.kills_jp)):
        s = summary(name, outs[name])
        if not s:
            fails.append(f"{name}: no summary")
            continue
        kills, paid, _ev, lost, died, n, alone, _first, gold_ok, gold, exp_ok, exp = s
        if kills != want or paid != want or lost or n != want or died != want or alone != want:
            fails.append(f"{name}: {kills} kills, {paid} paid, {lost} lost, walker died {died} of {n} (alone {alone}); "
                         f"expected {want} each")
        if gold != want or gold_ok != want or exp != want or exp_ok != want:
            fails.append(f"{name}: GOLD stored {gold_ok} of {gold}, EXP {exp_ok} of {exp}; expected {want} each")
    s = summary("JP wrong", outs["JP wrong"])
    if not s:
        fails.append("JP wrong: no summary")
    elif s[5] == 0 or s[4] != 0:
        fails.append(f"JP wrong: the walker at ${a.wrong[0]} died in {s[4]} of {s[5]} kills (expected 0 of at least 1)")
    for f in fails:
        print("FAILED: " + f)
    print(f"reward_check_test: {'FAILED' if fails else 'OK'}")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
