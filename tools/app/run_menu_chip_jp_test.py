"""Test app_menu_chip_ysjp (Phase 3C-10, review_jp/06_phase3c_plan.md chapter 18): the options menu's chip music on the JP
disc does not change the picture.

While the options menu is open, the BIOS sound driver step runs on a copy of the console and, on close, the console
receives the RAM the driver changed (app/menu_chip.h). The step is the target of the BIOS entry psg_driver ($E0E1):
$E6CF in System Card 3.0. Before 3C-10 the copy always jumped to $E6E8 (System Card 2.0 USA), the middle of the 3.0
driver, and the RAM it changed made the background and the HUD vanish after Resume (06 13.8, report 2).

The user's recording (seven "# menu" lines; after the one at FRAME the background vanished) is replayed twice: as it is
and without its "# menu" lines.
1. ys_trace_jp (the console alone): the image after FRAMES frames is the same both ways.
2. The JP player (--turbo): the window's (first) image at frame FRAMES - 10 has as many lit pixels both ways (at least 97%),
   and at least MIN_LIT (the background shows).

Usage: run_menu_chip_jp_test.py JP_EXE JP_TRACE CUE BIOS SESSION.txt FRAMES MIN_LIT FOLDER
Exit code: 0 = ok, 1 = failed, 77 = disc or BIOS missing (skipped).
"""
import glob
import os
import shutil
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor


def run(args, env=None):
    return subprocess.run(args, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=1800,
                          env=env)


def bmp_lit(path):
    with open(path, "rb") as f:
        data = f.read()
    offset, width, height, bpp = (struct.unpack_from("<I", data, 10)[0], struct.unpack_from("<i", data, 18)[0],
                                  abs(struct.unpack_from("<i", data, 22)[0]), struct.unpack_from("<H", data, 28)[0])
    if bpp != 32:
        raise ValueError(f"{path}: {bpp} bits")
    return sum(1 for i in range(offset, offset + width * height * 4, 4) if data[i] or data[i + 1] or data[i + 2])


def main():
    exe, trace, cue, bios, session, frames, min_lit, work = sys.argv[1:9]
    frames, min_lit = int(frames), int(min_lit)
    if not os.path.exists(cue) or not os.path.exists(bios):
        print(f"No disc ({cue}) or BIOS ({bios}): test skipped.")
        return 77
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(work)
    bram = os.path.splitext(session)[0] + ".brm"
    with open(session, encoding="utf-8") as f:
        lines = f.readlines()
    menus = [l.split()[2] for l in lines if l.startswith("# menu ")]
    print(f"Recording: {len(menus)} menu lines (frames {', '.join(menus)})")
    plain = os.path.join(work, "no_menu.txt")
    with open(plain, "w", encoding="utf-8") as f:
        f.writelines(l for l in lines if not l.startswith("# menu "))
    ok = len(menus) > 0
    if not ok:
        print("FAILED: the recording has no menu line")

    def console(name, script):
        ppm = os.path.join(work, f"{name}.ppm")
        r = run([trace, "--frame", "--input", script, "--bram", bram, "--bios", bios, cue, str(frames), ppm])
        return r, ppm

    def player(name, script):
        folder = os.path.join(work, name)
        shots = os.path.join(folder, "shots")
        os.makedirs(shots)
        ini = os.path.join(folder, "p.ini")
        with open(ini, "w", encoding="utf-8") as f:
            f.write("fullscreen=0\n")
        save = os.path.join(folder, "s.brm")
        shutil.copyfile(bram, save)
        env = dict(os.environ, PCE_USER_DIR=folder)
        r = run([exe, "--bios", bios, cue, "--config", ini, "--save", save, "--input", script, "--turbo", "--frames",
                 str(frames), "--window-size", "512", "480", "--screen-dump", str(frames - 10), "1", shots,
                 "--screen-dump-wait"], env)
        return r, sorted(glob.glob(os.path.join(shots, "*.bmp")))

    with ThreadPoolExecutor(4) as pool:
        jobs = {("console", "menu"): pool.submit(console, "menu", session),
                ("console", "plain"): pool.submit(console, "plain", plain),
                ("player", "menu"): pool.submit(player, "menu", session),
                ("player", "plain"): pool.submit(player, "plain", plain)}
        res = {k: v.result() for k, v in jobs.items()}

    for kind in ("console", "player"):
        for name in ("menu", "plain"):
            r = res[(kind, name)][0]
            if r.returncode != 0:
                print(f"FAILED: {kind} {name}: code {r.returncode}\n{r.stdout[-600:]}\n{r.stderr[-300:]}")
                ok = False
    if ok:
        with open(res[("console", "menu")][1], "rb") as f:
            a = f.read()
        with open(res[("console", "plain")][1], "rb") as f:
            b = f.read()
        same = a == b
        print(f"Console, frame {frames}: image {'the same' if same else 'DIFFERENT'} with and without the menu lines")
        ok &= same
        shots_menu, shots_plain = res[("player", "menu")][1], res[("player", "plain")][1]
        if not shots_menu or not shots_plain:
            print(f"FAILED: player images {len(shots_menu)} and {len(shots_plain)}")
            ok = False
        else:
            lit_menu, lit_plain = bmp_lit(shots_menu[0]), bmp_lit(shots_plain[0])
            print(f"Player, frame {frames - 10}: {lit_menu} lit pixels with the menu lines, {lit_plain} without")
            if lit_plain < min_lit or lit_menu < lit_plain * 0.97:
                print(f"FAILED: background missing (at least {min_lit} and 97% of the image without the menu lines)")
                ok = False
    print("menu_chip_jp_test: OK" if ok else "menu_chip_jp_test: FAILED")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
