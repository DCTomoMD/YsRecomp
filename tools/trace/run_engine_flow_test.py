"""Test engine_flow_ysjp (Phase 3C-8b, review_jp/06_phase3c_plan.md chapter 15): the engine and common parts of the JP
profile, checked by the run.

Runs the JP trace tool (ys_trace_jp) on the user's recording (games/ys_jp/sessions, with its save) and, as the control of
the method, the USA one (ys_trace) on a USA recording with fights, both with --data-flow, --data-flow-watch <EXP> and
--engine-check, at the same time. Then for each edition:
  1. tools/trace/engine_flow.py derives the walkers' speed, unit, mask, HP and max HP, the front cells and the number of
     walkers from what the game does with them, from that edition's [C] anchors, and compares them with --*-expect
     (the profile's values): the USA run must find the USA profile's, the JP run the JP profile's;
  2. --engine-check (tools/trace/ys_engine_check.c, the player's own reader app/ys_engine.c with the profile): in every
     frame with a list the sprite table built from the hooks equals the VDC's, every walker step is what accumulator +
     speed and the unit give, every HP is at most its max, and the hero was created;
  3. for the JP run, the counts of 2 (--jp-counts FRAMES STEPS HP), from its run.
A wrong value in the JP engine part fails 1 (the derived address differs) or 2 (the list, the steps or the HP).

Usage: python tools/trace/run_engine_flow_test.py <ys_trace> <usa.cue> <usa_bios.pce> <usa_session.txt>
           <ys_trace_jp> <jp.cue> <jp_bios.pce> <jp_session.txt> <output dir>
           --usa-anchors ACC NEXT ACTOR EXP ATTR_BANK --usa-expect NAME=HEX ...
           --jp-anchors ACC NEXT ACTOR EXP ATTR_BANK --jp-expect NAME=HEX ... --jp-counts FRAMES STEPS HP
The JP session's save is the .brm next to it. Exit code: 0 = ok, 1 = failed, 77 = a disc or BIOS missing (skipped).
"""
import argparse
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))


def session_frames(path):
    for line in open(path, encoding="utf-8"):
        m = re.match(r"# frames: (\d+)", line)
        if m:
            return m.group(1)
    raise SystemExit(f"run_engine_flow_test: no '# frames:' line in {path}")


def engine_check(name, out, counts=None):
    fails = []
    m = re.search(r"engine check: (\d+) frames with a list; sprite table equal (\d+) \(1st other: (-?\d+)\)", out)
    s = re.search(r"engine check: walker steps (\d+), as accumulator \+ speed and the unit give (\d+) \(1st other: "
                  r"(-?\d+)\), held still (\d+); HP (\d+), at most the max (\d+) \(1st other: (-?\d+)\)", out)
    h = re.search(r"; hero (character \d+|not created)", out)
    if not m or not s or not h:
        return [f"{name}: no engine check lines"]
    frames, equal, steps, steps_ok, hp, hp_ok = (int(v) for v in (m.group(1), m.group(2), s.group(1), s.group(2),
                                                                     s.group(5), s.group(6)))
    print(f"{name}: {frames} frames with a list, sprite table equal {equal}; steps {steps}, as predicted {steps_ok}, "
          f"held still {s.group(4)}; HP {hp}, at most the max {hp_ok}; hero {h.group(1)}")
    if not frames or equal != frames:
        fails.append(f"{name}: sprite table equal in {equal} of {frames} frames (1st other: {m.group(3)})")
    if not steps or steps_ok != steps:
        fails.append(f"{name}: {steps_ok} of {steps} walker steps as predicted (1st other: {s.group(3)})")
    if not hp or hp_ok != hp:
        fails.append(f"{name}: HP at most the max {hp_ok} of {hp} (1st other: {s.group(7)})")
    if h.group(1) == "not created":
        fails.append(f"{name}: the hero routine did not run")
    if counts and [frames, steps, hp] != counts:
        fails.append(f"{name}: counts {[frames, steps, hp]}, expected {counts}")
    return fails


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    for n in ("usa_trace", "usa_cue", "usa_bios", "usa_session", "jp_trace", "jp_cue", "jp_bios", "jp_session", "out"):
        ap.add_argument(n)
    ap.add_argument("--usa-anchors", nargs=5, required=True)
    ap.add_argument("--usa-expect", nargs="+", required=True)
    ap.add_argument("--jp-anchors", nargs=5, required=True)
    ap.add_argument("--jp-expect", nargs="+", required=True)
    ap.add_argument("--jp-counts", nargs=3, type=int, required=True)
    a = ap.parse_args()
    for f in (a.usa_cue, a.usa_bios, a.jp_cue, a.jp_bios):
        if not os.path.isfile(f):
            print(f"engine_flow_test: skipped, {f} not found")
            return 77
    os.makedirs(a.out, exist_ok=True)
    jp_bram = os.path.splitext(a.jp_session)[0] + ".brm"
    runs = {}
    for name, trace, cue, bios, session, anchors, bram in (
            ("usa", a.usa_trace, a.usa_cue, a.usa_bios, a.usa_session, a.usa_anchors, None),
            ("jp", a.jp_trace, a.jp_cue, a.jp_bios, a.jp_session, a.jp_anchors, jp_bram)):
        flow = os.path.join(a.out, f"{name}_flow.txt")
        cmd = [trace, "--frame", "--input", session] + (["--bram", bram] if bram else []) + [
            "--data-flow", flow, "--data-flow-watch", anchors[3], "--engine-check", "--bios", bios, cue,
            session_frames(session), os.path.join(a.out, f"{name}.ppm")]
        runs[name] = (subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                                       encoding="utf-8", errors="replace"), flow, anchors)
    fails = []
    for name, (p, flow, anchors) in runs.items():
        out, _ = p.communicate()
        with open(os.path.join(a.out, f"{name}.log"), "w", encoding="utf-8") as f:
            f.write(out)
        if p.returncode != 0:
            fails.append(f"{name}: trace exit code {p.returncode}: " + " / ".join(out.splitlines()[-3:]))
            continue
        acc, nxt, actor, exp, attr_bank = anchors
        expect = a.usa_expect if name == "usa" else a.jp_expect
        q = subprocess.run([sys.executable, os.path.join(HERE, "engine_flow.py"), flow, "--acc", acc, "--next", nxt,
                            "--actor", actor, "--exp", exp, "--attr-bank", attr_bank, "--expect"] + expect,
                           capture_output=True, text=True, encoding="utf-8")
        for line in q.stdout.splitlines():
            if line.startswith(("engine flow:", "FAILED")):
                print(f"{name}: {line}")
        if q.returncode != 0:
            fails.append(f"{name}: engine_flow.py found other values")
        fails += engine_check(name, out, a.jp_counts if name == "jp" else None)
    for f in fails:
        print("FAILED: " + f)
    print(f"engine_flow_test: {'FAILED' if fails else 'OK'}")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
