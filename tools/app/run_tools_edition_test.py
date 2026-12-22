"""Test tools_edition_args (Phase 3B-7, M2-4): the edition argument of the tools CMake calls with explicit arguments.

For each tool below (no disc, no BIOS, no executable needed; nothing is built or run but the tool itself):
  1. --help exits with 0 and lists --edition;
  2. --edition with an unknown edition exits with 2 and says so (tools/editions.py), before reading any other
     argument (the dummy paths given are never opened);
  3. the equipment previews refuse the JP edition with exit code 1 and the reason (no sessions with the
     menu open and on the ice for the pages; the game's frames: equip_frames.py), and use none of the USA edition's values.
make_icon.py has no edition argument: the icon is the same for every edition (review_jp/04_phase3b_plan.md, Q4).

Usage: python tools/app/run_tools_edition_test.py
"""
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TOOLS = ("tools/equip/equip_preview.py", "tools/equip/equip_ice_preview.py", "tools/app/run_app_start_test.py",
         "tools/app/run_launcher_test.py", "tools/package/make_package.py", "tools/package/run_package_test.py",
         "tools/package/run_package_test_macos.py")
# Positional arguments each tool needs to get past argparse (never opened: the edition is checked first)
DUMMY = {"tools/equip/equip_preview.py": ["no_trace", "no.cue", "no.pce"],
         "tools/equip/equip_ice_preview.py": ["no_trace", "no.cue", "no.pce"],
         "tools/package/make_package.py": ["no_exe", "no_out"]}
DUMMY_DEFAULT = ["no_exe", "no_disc_dir", "no_work"]


def run(tool, *args):
    r = subprocess.run([sys.executable, os.path.join(ROOT, tool), *args], capture_output=True, text=True,
                       encoding="utf-8", errors="replace", cwd=ROOT, timeout=60)
    return r.returncode, r.stdout + r.stderr


def main():
    fails = 0

    def need(cond, msg):
        nonlocal fails
        if not cond:
            print(f"FAILED: {msg}")
            fails += 1

    for tool in TOOLS:
        dummy = DUMMY.get(tool, DUMMY_DEFAULT)
        rc, out = run(tool, "--help")
        need(rc == 0 and "--edition" in out, f"{tool} --help: exit {rc}, --edition listed: {'--edition' in out}")
        rc, out = run(tool, "--edition", "xx", *dummy)
        need(rc == 2 and "unknown edition 'xx'" in out, f"{tool} --edition xx: exit {rc} ({out.strip()[-200:]})")
        if rc == 2:
            print(f"{tool}: --help and --edition xx ok")
    for tool in ("tools/equip/equip_preview.py", "tools/equip/equip_ice_preview.py"):
        rc, out = run(tool, "--edition", "jp", *DUMMY[tool])
        need(rc == 1 and "edition jp has no equipment values" in out, f"{tool} --edition jp: exit {rc} ({out.strip()})")
        if rc == 1:
            print(f"{tool}: --edition jp refused ({out.strip()})")
    print("tools_edition_args: OK" if not fails else f"tools_edition_args: {fails} failed")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
