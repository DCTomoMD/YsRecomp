"""Tests app_state_*_ysjp: the player's save states (review_jp/07_savestate_design.md, S7 and S8).

go_on (S7): saving, quitting, starting again and loading goes on with the same images. One run replays a recorded session
and saves a slot at each point (--state-test: slot 1 with a real F5), and plays on. Another run of the program, started
from nothing, loads the slots one after the other (slot 1 with F7) and replays the session from each point. After each load,
every image prepared for the window must be the one of the first run, from the very first one, and at the end the console
must be in the same state. The images in between (smooth motion) need what the file does not keep and fills up again
after a load (the engine's lists, the walkers' steps): POINT:N says until which image they may differ (E-5 in the design).
POINT:N:1 = the very first image may differ too: Adol's visible equipment and the enemies' bars need the engine's list,
which comes with the second one (1/60 s).

bram (S8): the game's own save survives a load. A session in which the game writes its save: state before it, load after
it; the save file written at the end must be the new one, not the one the state was made with (what each state holds is
looked up in its file).

recording: while a session is being recorded a load is refused (the recording holds only buttons: it could not be
replayed). The state is a good one, made just before; the console must go on as in a recording without the load.

Usage: run_state_app_test.py go_on EXE CUE BIOS SESSION.txt POINT:N[:1],... FOLDER [--length N]
       run_state_app_test.py bram EXE CUE BIOS SESSION.txt SAVE_AT LOAD_AT FOLDER
       run_state_app_test.py recording EXE CUE BIOS SESSION.txt SAVE_AT FOLDER
"""
import argparse
import os
import re
import shutil
import subprocess
import sys

INI = "; save states test\nfullscreen=0\ncrop=fill\nsmooth_motion=1\nvisual_equipment=1\nenemy_hp_bars=1\n" \
      "reward_popups=1\nsmooth_fades=1\nrecord_sessions=0\n"
FIRST_LOAD = 120  # frames of the new run before the first load (still on the System Card's screens)


def bram_of(session):
    """The save the session started from (session.brm, when it has one)"""
    path = os.path.splitext(session)[0] + ".brm"
    return path if os.path.exists(path) else None


class Player:
    def __init__(self, a):
        self.exe, self.cue, self.bios, self.session, self.work = a.exe, a.cue, a.bios, a.session, a.folder
        self.ini = os.path.join(self.work, "state.ini")

    def start(self, name, ops, frames):
        """Starts the player with its own copy of the session's save; the slots are in FOLDER/states"""
        save = os.path.join(self.work, name + ".brm")
        source = bram_of(self.session)
        if source:
            shutil.copyfile(source, save)
        hashes = os.path.join(self.work, name + ".hash")
        r = subprocess.run([self.exe, "--bios", self.bios, self.cue, "--input", self.session, "--save", save, "--config",
                            self.ini, "--window-size", "960", "540", "--turbo", "--frames", str(frames),
                            "--prep-hashes", hashes, "--state-test", ops],
                           capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=300)
        with open(os.path.join(self.work, name + ".txt"), "w", encoding="utf-8") as f:
            f.write(r.stdout + r.stderr)
        if r.returncode != 0 or f"Window closed after {frames} frames" not in r.stdout or "FAILED" in r.stdout:
            print((r.stdout + r.stderr)[-2000:])
            raise SystemExit(f"FAILED ({name}): the game did not reach {frames} frames (exit {r.returncode})")
        with open(hashes, encoding="utf-8") as f:
            images = {int(l.split()[0]): l.split()[1:] for l in f if l.strip()}
        states = {(what, int(slot)): (int(frame), int(image)) for slot, what, frame, image in
                  re.findall(r"^State (\d) (saved|loaded) after frame (\d+) \(image (\d+)\)", r.stdout, re.M)}
        console = re.search(r"^Console state: (\w+)", r.stdout, re.M).group(1)
        return images, states, console, save


def go_on(a):
    points, settle, first_images = zip(*(([int(v) for v in p.split(":")] + [0])[:3] for p in a.points.split(",")))
    p = Player(a)
    frames = points[-1] + a.length
    first = p.start("first", ",".join(f"save@{f}/{i + 1}" for i, f in enumerate(points)), frames)
    loads = [FIRST_LOAD + i * a.length for i in range(len(points))]
    again = p.start("again", ",".join(f"load@{at}={f}/{i + 1}" for i, (at, f) in enumerate(zip(loads, points))),
                    loads[-1] + a.length)
    fails = 0
    for i, f in enumerate(points):
        saved, loaded = first[1].get(("saved", i + 1)), again[1].get(("loaded", i + 1))
        if not saved or not loaded:
            print(f"point {f}: FAILED: {'loaded' if saved else 'saved'}: no such line")
            fails += 1
            continue
        # The console's frame f + k is image saved + k; after the load, one number is skipped
        differ, between, missing = [], [], 0
        for k in range(1, a.length + 1):
            x, y = first[0].get(saved[1] + k), again[0].get(loaded[1] + 1 + k)
            if x is None or y is None:
                missing += 1
                continue
            if x[0] != y[0]:
                differ.append(k)
            if x[1] != y[1]:
                between.append(k)
        still = sum(first[0].get(saved[1] + k, ["", "0" * 8])[1] == "0" * 8 for k in range(1, a.length + 1))
        last = between[-1] if between else 0
        ok = not missing and last <= settle[i] and all(k <= first_images[i] for k in differ)
        fails += not ok
        print(f"point {f}: slot {i + 1}, image {saved[1]} -> {loaded[1]}; {a.length} images, {missing} missing, "
              f"{len(differ)} different (allowed: the first {first_images[i]}); smooth motion "
              f"different until image {last} (at most {settle[i]}; {still} with nothing to move){'' if ok else ' FAILED'}")
    print(f"console at the end: {first[2]} and {again[2]}")
    if first[2] != again[2]:
        print("FAILED: the console did not end in the same state")
        fails += 1
    return fails


def bram(a):
    p = Player(a)
    # Slot 2, saved right before the load, holds the save as the game had just written it
    _, states, _, after = p.start("load", f"save@{a.save_at},save@{a.load_at - 1}/2,load@{a.load_at}={a.save_at}",
                                  a.load_at + a.length)
    slot = [open(os.path.join(a.folder, "states", f"slot{n}.state"), "rb").read() for n in (1, 2)]
    old, kept = open(bram_of(a.session), "rb").read(), open(after, "rb").read()
    fails = 0
    for ok, what in ((("loaded", 1) in states, "the state was loaded"),
                     (len(old) == len(kept) == 2048, "both saves have 2048 bytes"),
                     (old in slot[0] and old not in slot[1], "the state was made before the game wrote its save"),
                     (kept != old and kept in slot[1], "after the load the save is still the one the game wrote")):
        print(f"{'ok' if ok else 'FAILED'}: {what}")
        fails += not ok
    return fails


def recording(a):
    p = Player(a)
    p.start("save", f"save@{a.save_at}", a.save_at + a.length)
    out, console = [], []
    for name, ops in (("plain", []), ("refused", ["--state-test", f"load@{FIRST_LOAD}={a.save_at}"])):
        rec = os.path.join(a.folder, name)
        os.makedirs(rec)
        r = subprocess.run([p.exe, "--bios", p.bios, p.cue, "--record", rec, "--save", os.path.join(rec, "game.brm"),
                            "--config", p.ini, "--turbo", "--frames", str(FIRST_LOAD * 2)] + ops,
                           capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=300)
        out.append(r.stdout)
        m = re.search(r"^Console state: (\w+)", r.stdout, re.M)
        console.append(m.group(1) if r.returncode == 0 and m else None)
        if r.returncode:
            print((r.stdout + r.stderr)[-2000:])
    fails = 0
    for ok, what in ((os.path.exists(os.path.join(a.folder, "states", "slot1.state")), "there is a state to load"),
                     ("State 1 not loaded: the session is being recorded." in out[1], "the load was refused, with the reason"),
                     ("State 1 loaded" not in out[1], "nothing was loaded"),
                     (console[0] and console[0] == console[1], f"the console went on the same ({console[0]}, {console[1]})"),
                     (f"({FIRST_LOAD * 2} frames," in out[1], "the recording has every frame")):
        print(f"{'ok' if ok else 'FAILED'}: {what}")
        fails += not ok
    return fails


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="mode", required=True)
    for name in ("go_on", "bram", "recording"):
        s = sub.add_parser(name)
        for arg in ("exe", "cue", "bios", "session"):
            s.add_argument(arg)
        if name == "go_on":
            s.add_argument("points")
            s.add_argument("folder")
        else:
            s.add_argument("save_at", type=int)
            if name == "bram":
                s.add_argument("load_at", type=int)
            s.add_argument("folder")
        s.add_argument("--length", type=int, default=250 if name == "go_on" else 30)
    a = ap.parse_args()
    for path in (a.cue, a.bios):
        if not os.path.exists(path):
            print(f"No Ys disc or System Card ({path}): test skipped.")
            return 77
    shutil.rmtree(a.folder, ignore_errors=True)
    os.makedirs(a.folder)
    with open(os.path.join(a.folder, "state.ini"), "w", encoding="utf-8") as f:
        f.write(INI)
    fails = {"go_on": go_on, "bram": bram, "recording": recording}[a.mode](a)
    print("state_app_test: " + ("OK" if not fails else f"FAILED ({fails})"))
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
