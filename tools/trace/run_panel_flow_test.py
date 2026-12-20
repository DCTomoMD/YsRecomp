"""Test panel_flow_ysjp (Phase 3C-8c, review_jp/06_phase3c_plan.md chapter 16): the panel part of the JP profile,
checked by the run.

Runs the JP trace tool (ys_trace_jp) on the user's recording (games/ys_jp/sessions, with its save) and, as the control of
the method, the USA one (ys_trace) on a USA recording, both with --panel-flow, --data-flow and --panel-check, at the same
time. Then for each edition:
  1. tools/trace/panel_flow.py derives the next level and max H.P addresses and the panel's tiles from what the game
     writes on the panel, from that edition's [C] anchors (GOLD, EXP, H.P), and compares them with --*-expect (the
     profile's values): the USA run must find the USA profile's, the JP run the JP profile's;
  2. --panel-check (tools/trace/ys_panel_check.c, the player's readers app/ys_panel.c and app/crop.c with the profile):
     in every frame with the HUD, the next level read from RAM is the one the game wrote on the panel (and the NEXT the
     HUD shows is next level - EXP), and the player's bar the game drew is as long as the max H.P read from RAM;
  3. for the JP run, the counts of 2 (--jp-counts NEXT_FRAMES BAR_FRAMES TEMPLATE_FRAMES), from its run.
A wrong value in the JP panel part fails 1 (the derived value differs) or 2 (the next level or the bar).

Usage: python tools/trace/run_panel_flow_test.py <ys_trace> <usa.cue> <usa_bios.pce> <usa_session.txt>
           <ys_trace_jp> <jp.cue> <jp_bios.pce> <jp_session.txt> <output dir>
           --usa-anchors GOLD EXP HP RAM --usa-expect NAME=VALUE ...
           --jp-anchors GOLD EXP HP RAM --jp-expect NAME=VALUE ... --jp-counts NEXT BAR TEMPLATE
RAM: the --panel-flow-ram ranges. The JP session's save is the .brm next to it.
Exit code: 0 = ok, 1 = failed, 77 = a disc or BIOS missing (skipped).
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
    raise SystemExit(f"run_panel_flow_test: no '# frames:' line in {path}")


def panel_check(name, out, counts=None):
    m = re.search(r"panel check: \d+ frames on whole cells, (\d+) with the template's zeros, (\d+) with the HUD", out)
    s = re.search(r"panel check: next level as shown (\d+) of (\d+) \(1st other: (-?\d+); not shown (\d+)\); player bar "
                  r"as long as the max H.P (\d+) of (\d+) \(1st other: (-?\d+)\)", out)
    if not m or not s:
        return [f"{name}: no panel check lines"]
    zeros, hud = int(m.group(1)), int(m.group(2))
    next_ok, next_n, none, bar_ok, bar_n = (int(s.group(k)) for k in (1, 2, 4, 5, 6))
    print(f"{name}: HUD in {hud} frames (template's zeros {zeros}); next level as shown {next_ok} of {next_n}; "
          f"(not shown {none}); player bar as long as the max H.P {bar_ok} of {bar_n}")
    fails = []
    if not next_n or next_ok != next_n:
        fails.append(f"{name}: next level as shown {next_ok} of {next_n} (1st other: {s.group(3)})")
    if not bar_n or bar_ok != bar_n:
        fails.append(f"{name}: player bar {bar_ok} of {bar_n} (1st other: {s.group(7)})")
    if counts and [next_n, bar_n, zeros] != counts:
        fails.append(f"{name}: counts {[next_n, bar_n, zeros]}, expected {counts}")
    return fails


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    for n in ("usa_trace", "usa_cue", "usa_bios", "usa_session", "jp_trace", "jp_cue", "jp_bios", "jp_session", "out"):
        ap.add_argument(n)
    ap.add_argument("--usa-anchors", nargs=4, required=True)
    ap.add_argument("--usa-expect", nargs="+", required=True)
    ap.add_argument("--jp-anchors", nargs=4, required=True)
    ap.add_argument("--jp-expect", nargs="+", required=True)
    ap.add_argument("--jp-counts", nargs=3, type=int, required=True)
    a = ap.parse_args()
    for f in (a.usa_cue, a.usa_bios, a.jp_cue, a.jp_bios):
        if not os.path.isfile(f):
            print(f"panel_flow_test: skipped, {f} not found")
            return 77
    os.makedirs(a.out, exist_ok=True)
    jp_bram = os.path.splitext(a.jp_session)[0] + ".brm"
    runs = {}
    for name, trace, cue, bios, session, anchors, bram in (
            ("usa", a.usa_trace, a.usa_cue, a.usa_bios, a.usa_session, a.usa_anchors, None),
            ("jp", a.jp_trace, a.jp_cue, a.jp_bios, a.jp_session, a.jp_anchors, jp_bram)):
        pf, df = os.path.join(a.out, f"{name}_panel.txt"), os.path.join(a.out, f"{name}_flow.txt")
        cmd = [trace, "--frame", "--input", session] + (["--bram", bram] if bram else []) + [
            "--panel-flow", pf, "--panel-flow-ram", anchors[3], "--data-flow", df, "--panel-check", "--bios", bios,
            cue, session_frames(session), os.path.join(a.out, f"{name}.ppm")]
        runs[name] = (subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                                       encoding="utf-8", errors="replace"), pf, df, anchors)
    fails = []
    for name, (p, pf, df, anchors) in runs.items():
        out, _ = p.communicate()
        with open(os.path.join(a.out, f"{name}.log"), "w", encoding="utf-8") as f:
            f.write(out)
        if p.returncode != 0:
            fails.append(f"{name}: trace exit code {p.returncode}: " + " / ".join(out.splitlines()[-3:]))
            continue
        gold, exp, hp, ram = anchors
        expect = a.usa_expect if name == "usa" else a.jp_expect
        q = subprocess.run([sys.executable, os.path.join(HERE, "panel_flow.py"), pf, df, "--ram", ram, "--gold", gold,
                            "--exp", exp, "--hp", hp, "--expect"] + expect,
                           capture_output=True, text=True, encoding="utf-8")
        for line in q.stdout.splitlines():
            if line.startswith(("panel flow:", "FAILED")):
                print(f"{name}: {line}")
        if q.returncode != 0:
            fails.append(f"{name}: panel_flow.py found other values")
        fails += panel_check(name, out, a.jp_counts if name == "jp" else None)
    for f in fails:
        print("FAILED: " + f)
    print(f"panel_flow_test: {'FAILED' if fails else 'OK'}")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
