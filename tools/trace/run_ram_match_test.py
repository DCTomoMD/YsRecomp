"""Test ram_match_ysjp (Phase 3C-2, review_jp/06_phase3c_plan.md chapter 8): the RAM addresses of the JP edition
checked by running both editions.

Runs the USA trace tool (ys_trace) on tests/input/ys_game.txt (9000 frames) and the JP one (ys_trace_jp) on
tests/input/ys_jp_boot.txt (6000 frames), both with their real BIOS and --ram-access, then tools/trace/ram_match.py
with games/ys_jp/ram_check.txt. Passes when ram_match finds no failure of the method (a hook pair of 03 chapter 5
paired with another instruction, a [C] address paired with another one, two deltas for one address) and every address
in --expect-c is [C]. The report goes to <output dir>/ram_match.md.

Usage: python tools/trace/run_ram_match_test.py <ys_trace> <usa.cue> <usa_bios.pce> <ys_trace_jp> <jp.cue>
           <jp_bios.pce> <output dir> [--expect-c USA_ADDRESS ...]
Exit code: 0 = ok, 1 = failed, 77 = a disc or BIOS missing (test skipped).
"""
import argparse
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))


def run(cmd):
    p = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8", errors="replace")
    if p.returncode != 0:
        print(f"FAILED: {' '.join(cmd[:2])}... exit code {p.returncode}")
        print("\n".join((p.stdout + p.stderr).splitlines()[-10:]))
        return False
    return True


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("usa_trace")
    ap.add_argument("usa_cue")
    ap.add_argument("usa_bios")
    ap.add_argument("jp_trace")
    ap.add_argument("jp_cue")
    ap.add_argument("jp_bios")
    ap.add_argument("out")
    ap.add_argument("--expect-c", nargs="*", default=[], help="USA addresses (hex) that must come out [C]")
    a = ap.parse_args()
    for f in (a.usa_cue, a.usa_bios, a.jp_cue, a.jp_bios):
        if not os.path.isfile(f):
            print(f"ram_match_test: skipped, {f} not found")
            return 77
    os.makedirs(a.out, exist_ok=True)
    usa_txt, jp_txt = os.path.join(a.out, "usa_game.txt"), os.path.join(a.out, "jp_boot.txt")
    if not run([a.usa_trace, "--frame", "--input", os.path.join(ROOT, "tests", "input", "ys_game.txt"),
                "--ram-access", usa_txt, "--bios", a.usa_bios, a.usa_cue, "9000", os.path.join(a.out, "usa.ppm")]):
        return 1
    if not run([a.jp_trace, "--frame", "--input", os.path.join(ROOT, "tests", "input", "ys_jp_boot.txt"),
                "--ram-access", jp_txt, "--bios", a.jp_bios, a.jp_cue, "6000", os.path.join(a.out, "jp.ppm")]):
        return 1
    report = os.path.join(a.out, "ram_match.md")
    p = subprocess.run([sys.executable, os.path.join(HERE, "ram_match.py"), usa_txt, jp_txt, "--out", report],
                       capture_output=True, text=True, encoding="utf-8")
    last = p.stdout.strip().splitlines()[-1] if p.stdout.strip() else ""
    print(last)
    ok = p.returncode == 0
    with open(report, encoding="utf-8") as f:
        rows = [line.split("|") for line in f if line.startswith("| $")]
    result = {}
    for r in rows:
        if len(r) > 5 and "**" in r[5]:
            result.setdefault(r[1].strip(), set()).add(r[5].strip().strip("*"))
    for addr in a.expect_c:
        key = "$" + addr.upper().lstrip("$")
        if result.get(key) != {"C"}:
            print(f"FAILED: {key} is {sorted(result.get(key, {'missing'}))}, expected [C]")
            ok = False
    print(f"ram_match_test: {'OK' if ok else 'FAILED'} (report {report})")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
