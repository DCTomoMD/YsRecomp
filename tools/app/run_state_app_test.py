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
looked up in its file). The session is recorded again: the recording from the load on must start with the new save too.
While the game has its save open (frame OPEN_AT ends like that), a save and a load must wait for the next frame. With the
save taken as open for longer (busy@ in --state-test), they wait for as long as it is, and after 60 frames they are refused:
nothing is written and nothing is loaded. Closing the game while a save waits: the game goes on until it is made or refused.

split (S10): loading a state while the session is being recorded closes the recording there and starts another one from the
state. A recorded session is played (and recorded again) with a state saved at SAVE_AT and loaded three times, the last
time one frame after the one before (two recordings usually within the same second: they need different names). Each of
the four recordings is then replayed in the player: every image and the sound of every frame must be the ones of when it
was played; and in the trace tool, the ones from a state with the lockstep (recompiled code against the interpreter),
which must end with the same console as the player. The options menu's music and the instant dialog noted in the session must be in each recording, counted from its
own start, and so must the F12 mark. Last, a recording whose folder cannot be made: the state is loaded, and the
recording stops; and one whose end cannot be written when the load closes it: the player is told, and the next one starts.

Usage: run_state_app_test.py go_on EXE CUE BIOS SESSION.txt POINT:N[:1],... FOLDER [--length N]
       run_state_app_test.py bram EXE CUE BIOS SESSION.txt SAVE_AT OPEN_AT LOAD_AT FOLDER
       run_state_app_test.py split EXE CUE BIOS SESSION.txt SAVE_AT FOLDER --trace YS_TRACE [--length N]
"""
import argparse
import concurrent.futures
import glob
import os
import re
import shutil
import struct
import subprocess
import sys
import time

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

    def start(self, name, ops, frames, more=(), closed=None):
        """Starts the player with its own copy of the session's save; the slots are in FOLDER/states.
        closed: the frame it must close on, when it is not the one asked for"""
        save = os.path.join(self.work, name + ".brm")
        source = bram_of(self.session)
        if source:
            shutil.copyfile(source, save)
        hashes = os.path.join(self.work, name + ".hash")
        r = subprocess.run([self.exe, "--bios", self.bios, self.cue, "--input", self.session, "--save", save, "--config",
                            self.ini, "--window-size", "960", "540", "--turbo", "--frames", str(frames),
                            "--prep-hashes", hashes, "--state-test", ops, *more],
                           capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=300)
        with open(os.path.join(self.work, name + ".txt"), "w", encoding="utf-8") as f:
            f.write(r.stdout + r.stderr)
        if r.returncode != 0 or f"Window closed after {closed or frames} frames" not in r.stdout or "FAILED" in r.stdout:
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


def events(p, name):
    """What the run's output says of the requests, in order: when they were asked for, served or refused"""
    found = re.findall(r"^(State \d (?:saved|loaded)) after frame (\d+)|^--state-test: (asked|gave up) on frame (\d+)|"
                       r"^(State \d not (?:saved|loaded)): the game did not finish writing its save",
                       read(os.path.join(p.work, name + ".txt")), re.M)
    return [" ".join(v for v in line if v) for line in found]


def bram(a):
    p = Player(a)
    # Slot 2, saved right before the load, holds the save as the game had just written it
    # Slot 3 is asked for on the frame that ends with the game's save open; the second load too, on the same frame again
    open_again = a.load_at + a.open_at - a.save_at
    _, states, _, after = p.start("load", f"save@{a.save_at},save@{a.open_at}/3,save@{a.load_at - 1}/2,"
                                  f"load@{a.load_at}={a.save_at},load@{open_again}={a.save_at}",
                                  open_again + a.length, ["--record", os.path.join(a.folder, "rec")])
    waited = events(p, "load")
    p.start("wait", f"busy@120=30,load@120={a.save_at},busy@300=100,save@300/4,busy@500=100,load@500={a.save_at}", 620)
    refused = events(p, "wait")
    # Closing on frame 300, with a save that waits since 290: the game's save is open for 40 frames, or for too long
    p.start("quit", f"load@120={a.save_at},busy@290=40,save@290/3", 300, closed=330)
    p.start("quit_late", f"load@120={a.save_at},busy@290=100,save@290/4", 300, closed=350)
    closing = events(p, "quit") + events(p, "quit_late")
    recorded = b"".join(read(path, "rb") for path in glob.glob(os.path.join(a.folder, "rec", "*.state")))
    slot = [open(os.path.join(a.folder, "states", f"slot{n}.state"), "rb").read() for n in (1, 2)]
    old, kept = open(bram_of(a.session), "rb").read(), open(after, "rb").read()
    fails = 0
    for ok, what in ((("loaded", 1) in states, "the state was loaded"),
                     (len(old) == len(kept) == 2048, "both saves have 2048 bytes"),
                     (old in slot[0] and old not in slot[1], "the state was made before the game wrote its save"),
                     (kept != old and kept in slot[1], "after the load the save is still the one the game wrote"),
                     (kept in recorded and old not in recorded,
                      "the recording that starts at the load has the save the game wrote, not the state's"),
                     (waited == [f"State 1 saved {a.save_at}", f"asked {a.open_at}", f"State 3 saved {a.open_at + 1}",
                                 f"State 2 saved {a.load_at - 1}", f"State 1 loaded {a.load_at}",
                                 f"asked {open_again}", f"State 1 loaded {open_again + 1}"],
                      f"with the game's save open, a save and a load wait for the next frame: {waited}"),
                     (refused == ["asked 120", "State 1 loaded 150", "asked 300", "gave up 360", "State 4 not saved",
                                  "asked 500", "gave up 560", "State 1 not loaded"],
                      f"they wait for 30 frames and are refused after 60: {refused}"),
                     (closing == ["State 1 loaded 120", "asked 290", "State 3 saved 330",
                                  "State 1 loaded 120", "asked 290", "gave up 350", "State 4 not saved"],
                      f"closing the game while a save waits: it is made, or refused after 60 frames: {closing}"),
                     (not os.path.exists(os.path.join(a.folder, "states", "slot4.state")),
                      "the refused save wrote no file")):
        print(f"{'ok' if ok else 'FAILED'}: {what}")
        fails += not ok
    return fails


def sections(data):
    """The sections of a state (name: contents): a slot's file (YSSTATE) or the console's own block (PCESTATE)"""
    count, pos, out = struct.unpack_from("<I", data, 12)[0], 20, {}
    for _ in range(count):
        size = struct.unpack_from("<I", data, pos + 4)[0]
        out[data[pos:pos + 4].decode().strip()] = data[pos + 8:pos + 8 + size]
        pos += 12 + size
    return out


def read(path, mode="r"):
    with open(path, mode, **({} if "b" in mode else {"encoding": "utf-8"})) as f:
        return f.read()


def numbered(path):
    """{number: the rest of the line} of a hashes file"""
    return {int(line.split()[0]): line.split()[1:] for line in read(path).splitlines()}


def play(a, name, session, args, frames):
    """Runs the player in its own folder (settings, slots, save). Returns (exit code, output, the folder)"""
    folder = os.path.join(a.folder, name)
    os.makedirs(folder)
    with open(os.path.join(folder, "state.ini"), "w", encoding="utf-8") as f:
        f.write(INI)
    save = os.path.join(folder, "game.brm")
    if bram_of(session):
        shutil.copyfile(bram_of(session), save)
    r = subprocess.run([a.exe, "--bios", a.bios, a.cue, "--input", session, "--save", save, "--config",
                        os.path.join(folder, "state.ini"), "--window-size", "960", "540", "--turbo", "--frames",
                        str(frames), "--prep-hashes", os.path.join(folder, "images"), "--sound-hashes",
                        os.path.join(folder, "sound")] + args,
                       capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=300)
    with open(os.path.join(folder, "output.txt"), "w", encoding="utf-8") as f:
        f.write(r.stdout + r.stderr)
    return r.returncode, r.stdout, folder


def split(a):
    fails = 0

    def expect(ok, what):
        nonlocal fails
        print(f"{'ok' if ok else 'FAILED'}: {what}")
        fails += not ok
        return ok

    # The session, with the instant dialog on from a little before the state
    session = os.path.join(a.folder, "played.txt")
    shutil.copyfile(bram_of(a.session), os.path.join(a.folder, "played.brm"))
    with open(session, "w", encoding="utf-8", newline="\n") as f:
        f.write(read(a.session) + f"# dialog {a.save_at - 100} 1\n")
    at = [a.save_at + 100, a.save_at + 160, a.save_at + 161]  # frames of the loads
    end = at[-1] + a.length
    lengths = [y - x for x, y in zip([0] + at, at + [end])]
    code, out, folder = play(a, "play", session, [
        "--record", os.path.join(a.folder, "rec"), "--state-test",
        ",".join([f"save@{a.save_at}"] + [f"load@{f}={a.save_at}" for f in at] + [f"save@{end - 1}/2"]),
        "--mark-test", str(at[-1] + 100)], end)
    loads = [(int(f), int(i)) for f, i in re.findall(r"^State 1 loaded after frame (\d+) \(image (\d+)\)", out, re.M)]
    recorded = re.findall(r"^Session recorded to (.+) \((\d+) frames,", out, re.M)
    if not expect(code == 0 and [f for f, _ in loads] == at, f"played with the loads {loads}") or \
            not expect([int(n) for _, n in recorded] == lengths,
                       f"four recordings, of {[int(n) for _, n in recorded]} frames"):
        print(out[-2000:])
        return fails
    files = [path for path, _ in recorded]
    base = [os.path.splitext(os.path.basename(path))[0] for path in files]
    text = [read(path) for path in files]
    expect(len(set(base)) == 4 and len(os.listdir(os.path.join(a.folder, "rec"))) == 8,
           f"four names, each with its save or state: {base}")
    expect("# state:" not in text[0] and "# save:" in text[0], "the first one starts from the power-on")
    for k in (1, 2, 3):
        expect(f"# state: {base[k]}.state\n" in text[k] and "# save:" not in text[k], f"{base[k]} starts from its state")
    # Events of the session, in each recording's own frames
    menu = [int(f) for f in re.findall(r"^# menu (\d+) ", read(a.session), re.M) if a.save_at < int(f) < at[0]]
    for k, start in enumerate((0, a.save_at, a.save_at, a.save_at)):
        got = [int(f) for f in re.findall(r"^# menu (\d+) ", text[k], re.M)]
        n = lengths[k]
        expect(menu and got == [f - start for f in menu if f - start < n], f"recording {k + 1}: '# menu' on {got}")
        got = re.findall(r"^# dialog (\d+) (\d)", text[k], re.M)
        expect(got == [(str(a.save_at - 100 if k == 0 else 0), "1")], f"recording {k + 1}: '# dialog' {got}")
    marks = [re.search(r"^# marks \(F12\):(.*)$", t, re.M).group(1).split() for t in text]
    seen = loads[-1][1] + 1  # the image number of the last recording's frame 0
    expect(not any(marks[:-1]) and len(marks[-1]) == 1 and at[-1] + 100 - seen <= int(marks[-1][0]) <= a.length,
           f"the F12 mark is only in the last one: {marks}")

    # Each one replayed, in the player and in the trace tool
    def replay(k):
        return play(a, f"replay{k + 1}", files[k], ["--state-test", f"save@{lengths[k] - 1}/4"], lengths[k])

    def trace(k, options=()):
        cmd = [a.trace, "--frame", "--input", files[k], "--bios", a.bios, *options]
        if k == 0:  # an ordinary session: its lockstep is the test recomp_lockstep_menu_ysjp
            cmd += ["--bram", os.path.splitext(files[0])[0] + ".brm"]
        elif not options:
            cmd += ["--lockstep"]
        r = subprocess.run(cmd + [a.cue, str(lengths[k]), os.path.join(a.folder, f"trace{k + 1}.ppm")],
                           capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=300)
        return r.returncode, r.stdout + r.stderr

    with concurrent.futures.ThreadPoolExecutor(2) as ex:  # two at a time: the test has PROCESSORS 2
        replays, traces = [ex.submit(replay, k) for k in range(4)], [ex.submit(trace, k) for k in range(4)]
        # The last one again, with the player's volumes (which the lockstep's reference does not get), for its console
        last = ex.submit(trace, 3, ["--volumes", "100,100,100,100,100,1", "--state-save", str(lengths[3] - 1),
                                    os.path.join(a.folder, "trace.state")])
        replays, traces = [f.result() for f in replays], [f.result() for f in traces]
    images, sound = numbered(os.path.join(folder, "images")), numbered(os.path.join(folder, "sound"))
    for k in range(4):
        n = lengths[k]
        code, out_k, folder_k = replays[k]
        images_k, sound_k = numbered(os.path.join(folder_k, "images")), numbered(os.path.join(folder_k, "sound"))
        image0, frame0 = (loads[k - 1][1] + 1, loads[k - 1][0]) if k else (0, 0)
        # In the first one, the images are compared from where every one was prepared in both (state_test_wait_prep)
        start = a.save_at - 500 if k == 0 else 1
        pairs = [(images.get(image0 + f), images_k.get(f)) for f in range(start, n + 1)]
        missing = sum(x is None or y is None for x, y in pairs)
        differ = [start + i for i, (x, y) in enumerate(pairs) if x != y]
        sounds = [f for f in range(1, n + 1) if sound.get(frame0 + f) != sound_k.get(f) or f not in sound_k]
        expect(code == 0 and not missing and not differ,
               f"recording {k + 1} replayed: {len(pairs)} images, {missing} missing, different: {differ[:8]}")
        expect(not sounds, f"recording {k + 1} replayed: the sound of {n} frames, different: {sounds[:8]}")
        code, out_k = traces[k]
        ok = code == 0 and (k == 0 or ("LOCKSTEP OK" in out_k and "starts from a save state: loaded" in out_k))
        expect(ok, f"recording {k + 1} in the trace tool: "
                   f"{(re.findall(r'LOCKSTEP.*', out_k) or ['ran to the end'])[0] if ok else out_k[-900:]}")
    console = [re.search(r"^Console state: (\w+)", o, re.M).group(1) for o in (out, replays[3][1])]
    expect(console[0] == console[1], f"the last one ends with the same console: {console}")
    # One frame before the end, the whole console: played, replayed and in the trace tool (with the same volumes)
    if not expect(last.result()[0] == 0, "the last one in the trace tool, with the player's volumes"):
        print(last.result()[1][-900:])
        return fails
    played, again = (sections(sections(read(os.path.join(where, "states", f"slot{n}.state"), "rb"))["CONS"])
                     for where, n in ((folder, 2), (replays[3][2], 4)))
    tool = sections(read(os.path.join(a.folder, "trace.state"), "rb"))
    for what, other in (("replayed", again), ("in the trace tool", tool)):
        differ = [name for name in played if played[name] != other.get(name)]
        expect(len(played) > 8 and not differ, f"the last one {what}: the whole console as when it was played "
                                               f"({len(played)} sections; different: {differ})")

    # The state cannot be written next to the recording (its folder would be inside a file): the load goes on, the
    # recording stops
    stopped = os.path.join(a.folder, "stopped")
    os.makedirs(os.path.join(stopped, "states"))
    shutil.copyfile(os.path.join(folder, "states", "slot1.state"), os.path.join(stopped, "states", "slot1.state"))
    for name, text in (("state.ini", INI), ("file", "")):
        with open(os.path.join(stopped, name), "w", encoding="utf-8") as f:
            f.write(text)
    r = subprocess.run([a.exe, "--bios", a.bios, a.cue, "--record", os.path.join(stopped, "file", "rec"), "--save",
                        os.path.join(stopped, "game.brm"), "--config", os.path.join(stopped, "state.ini"), "--turbo",
                        "--frames", "200", "--state-test", f"load@{FIRST_LOAD}={a.save_at}"],
                       capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=300)
    expect(r.returncode == 0 and f"State 1 loaded after frame {FIRST_LOAD}" in r.stdout and
           "Recording stopped: the state could not be written" in r.stdout and
           'notice "RECORDING STOPPED"' in r.stdout and "Window closed after 200 frames" in r.stdout,
           "without a place for the state: loaded, and the recording stopped")

    # The end of the first recording cannot be written: folders already have the names it may get (the time it starts)
    cut = os.path.join(a.folder, "cut")
    shutil.copytree(os.path.join(stopped, "states"), os.path.join(cut, "states"))
    with open(os.path.join(cut, "state.ini"), "w", encoding="utf-8") as f:
        f.write(INI)
    now = time.time()
    for s in range(120):
        os.makedirs(os.path.join(cut, "rec", time.strftime("session_%Y%m%d_%H%M%S.txt", time.localtime(now + s))))
    r = subprocess.run([a.exe, "--bios", a.bios, a.cue, "--record", os.path.join(cut, "rec"), "--save",
                        os.path.join(cut, "game.brm"), "--config", os.path.join(cut, "state.ini"), "--turbo",
                        "--frames", "200", "--state-test", f"load@{FIRST_LOAD}={a.save_at}"],
                       capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=100)
    left = glob.glob(os.path.join(cut, "rec", "*.tmp"))
    expect(r.returncode == 0 and "Could not write the session to" in r.stdout and
           'notice "OLD RECORDING INCOMPLETE"' in r.stdout and len(left) == 1 and
           f"# frames: {FIRST_LOAD}\n" in read(left[0]) and
           re.search(r"^Session recorded to .+ \(80 frames,", r.stdout, re.M),
           f"the end of the old recording not written: the player is told, {len(left)} .tmp file, and the new one goes on")
    return fails


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="mode", required=True)
    for name in ("go_on", "bram", "split"):
        s = sub.add_parser(name)
        for arg in ("exe", "cue", "bios", "session"):
            s.add_argument(arg)
        if name == "go_on":
            s.add_argument("points")
            s.add_argument("folder")
        else:
            s.add_argument("save_at", type=int)
            if name == "bram":
                s.add_argument("open_at", type=int)
                s.add_argument("load_at", type=int)
            s.add_argument("folder")
        if name == "split":
            s.add_argument("--trace", required=True)
        s.add_argument("--length", type=int, default=30 if name == "bram" else 250)
    a = ap.parse_args()
    for path in (a.cue, a.bios):
        if not os.path.exists(path):
            print(f"No Ys disc or System Card ({path}): test skipped.")
            return 77
    shutil.rmtree(a.folder, ignore_errors=True)
    os.makedirs(a.folder)
    with open(os.path.join(a.folder, "state.ini"), "w", encoding="utf-8") as f:
        f.write(INI)
    fails = {"go_on": go_on, "bram": bram, "split": split}[a.mode](a)
    print("state_app_test: " + ("OK" if not fails else f"FAILED ({fails})"))
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
