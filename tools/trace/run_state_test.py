"""Tests state_*_ysjp and state_*_ys (Phase 3E-2, review_jp/07_savestate_design.md chapters 6 and 10): a save state
taken in the middle of a recorded session goes on exactly like the session itself, through a file.

The session runs once without stopping (the reference), writing a state (--state-save) at each point of --points. Then:
  - another console: a new process loads each file (--state-load) and runs the next --span frames;
  - the same console: the session runs again and, --span frames after each point, goes back to it once
    (--state-rewind) and runs those frames a second time.
Compared with the reference: the image and the sound of every frame, and the CRC of every section of the console's state
(CPU, RAM, video, sound, CD, C BIOS) in the first --state-frames frames after the point and in the last one. In the
same-console run everything is compared: before, between and after the times it went back.

--expect FRAME:NAME=VALUE  the point really is in the middle of something: what --state-hashes says is in progress there
                           (e.g. 4100:scsi=4, reading data from the disc; 3300:adpcm=1; 2672:drawn=+, not zero)
--break FRAME:SECTION      control of the method: the same state with that section as the point --break-from left it (its
                           CRC right, so it is accepted) must NOT go on like the reference, in sections other than the
                           broken one. If it did, the comparison would not notice a section that is not saved.
--line TEXT                runs a copy of the session with this line added (e.g. "# dialog 0 1": an event that changes a
                           setting kept outside the state)
--lockstep                 (instead of the two comparisons) the console that loads the state runs the recompiled code
                           against the interpreter, both from the state, and must also equal the reference.

Usage: python tools/trace/run_state_test.py <trace> <cue> <session.txt> <frames> <output dir> --points N,N,... [options]
The session's save is the .brm next to it. Without --bios: the BIOS in C. The .state files hold data from the disc: they
are deleted at the end (--keep leaves them). Exit code: 0 = ok, 1 = failed, 77 = disc or BIOS missing (skipped).
"""
import argparse
import os
import struct
import subprocess
import sys
import zlib
from concurrent.futures import ThreadPoolExecutor

JOBS = 2  # runs at the same time (PROCESSORS in CMakeLists.txt)


def rows(path, first=0):
    """[(frame, rest of the line)] of a --hashes or --state-hashes file."""
    with open(path, encoding="utf-8") as f:
        out = [(int(n), rest) for n, rest in (line.rstrip("\n").split(" ", 1) for line in f)]
    return [r for r in out if r[0] > first]


def sections(line):
    return dict(x.split("=") for x in line.split(" | ")[0].split())


def in_progress(line):
    return dict(x.split("=") for x in line.split(" | ")[1].split())


def split_state(data):
    """The state's header and its sections {name: contents} (runtime/pce/state.h)."""
    parts, pos = {}, 20
    while pos < len(data):
        name, length = data[pos:pos + 4], struct.unpack_from("<I", data, pos + 4)[0]
        parts[name.decode().strip()] = data[pos:pos + 8 + length]
        pos += 12 + length
    return data[:20], parts


def with_section(data, name, other):
    """data with the section <name> of the state <other>, and right sums."""
    head, parts = split_state(data)
    parts[name] = split_state(other)[1][name]
    body = b"".join(p + struct.pack("<I", zlib.crc32(p)) for p in parts.values())
    return head[:16] + struct.pack("<I", 20 + len(body)) + body


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    for n in ("trace", "cue", "session", "frames", "out"):
        ap.add_argument(n)
    ap.add_argument("--bios")
    ap.add_argument("--points", required=True)
    ap.add_argument("--line")
    ap.add_argument("--span", type=int, default=250)
    ap.add_argument("--state-frames", type=int, default=10)
    ap.add_argument("--expect", action="append", default=[])
    ap.add_argument("--break", dest="broken", action="append", default=[])
    ap.add_argument("--break-from", type=int)
    ap.add_argument("--lockstep", action="store_true")
    ap.add_argument("--keep", action="store_true")
    a = ap.parse_args()
    for f in (a.cue, a.bios):
        if f and not os.path.isfile(f):
            print(f"state_test: skipped, {f} not found")
            return 77
    frames, span = int(a.frames), a.span
    points = sorted(int(p) for p in a.points.split(","))
    if points[-1] + span > frames:
        print("state_test: the last point does not fit in the frames")
        return 1
    os.makedirs(a.out, exist_ok=True)
    fails = []

    def path(name):
        return os.path.join(a.out, name)

    def state(n):
        return path(f"p{n}.state")

    session = a.session
    if a.line:
        session = path("session.txt")
        with open(a.session, encoding="utf-8") as f, open(session, "w", encoding="utf-8") as g:
            g.write(a.line + "\n" + f.read())
    base = [a.trace, "--frame", "--input", session]
    if a.bios:
        base += ["--bios", a.bios]
    bram = os.path.splitext(a.session)[0] + ".brm"
    if os.path.isfile(bram):
        base += ["--bram", bram]

    def ranges(at):
        out = []
        for p in at:
            out += ["--state-hashes-in", str(p), str(p + a.state_frames),
                    "--state-hashes-in", str(p + span), str(p + span)]
        return out

    def run(name, options, last):
        """Runs the trace tool; its (image and sound, state) rows, or None if it failed."""
        for ext in ("h", "s"):
            if os.path.exists(path(f"{name}.{ext}")):
                os.remove(path(f"{name}.{ext}"))
        r = subprocess.run(base + ["--hashes", path(f"{name}.h"), "--state-hashes", path(f"{name}.s")] + options +
                           [a.cue, str(last), path(f"{name}.ppm")], capture_output=True, text=True, encoding="utf-8",
                           errors="replace")
        if r.returncode != 0:
            fails.append(f"{name}: exit {r.returncode}: {(r.stdout + r.stderr)[-600:]}")
            return None
        if "--lockstep" in options and "LOCKSTEP OK" not in r.stdout:
            fails.append(f"{name}: no LOCKSTEP OK: {r.stdout[-600:]}")
            return None
        return rows(path(f"{name}.h")), rows(path(f"{name}.s"))

    def differences(got, want_av, want_state):
        """(first different frame of the image or sound, first different (frame, sections) of the state)"""
        av = next((n for n, x in got[0] if want_av.get(n) != x), None)
        st = None
        for n, x in got[1]:
            if want_state.get(n) != x:
                w, g = sections(want_state[n]), sections(x)
                st = n, sorted(k for k in w.keys() | g.keys() if w.get(k) != g.get(k)) or ["(in progress)"]
                break
        return av, st

    saves = []
    for p in points:
        saves += ["--state-save", str(p), state(p)]
    try:
        with ThreadPoolExecutor(JOBS) as pool:
            ref_job = pool.submit(run, "reference", saves + ranges(points), frames)
            same_job = None
            if not a.lockstep:
                back = [x for p in points for x in ("--state-rewind", str(p), str(p + span))]
                same_job = pool.submit(run, "same", back + ranges(points), frames)
            ref = ref_job.result()
            if ref is None:
                same_job = None
            else:
                want_av, want_state = dict(ref[0]), dict(ref[1])
                if len(ref[0]) != frames:
                    fails.append(f"reference: {len(ref[0])} frames instead of {frames}")
                for e in a.expect:
                    n, what = e.split(":")
                    key, value = what.split("=")
                    got = in_progress(want_state[int(n)]).get(key)
                    if got is None or (got == "0" if value == "+" else got != value):
                        fails.append(f"point {n}: expected {what}, found {key}={got}")

                def other(p):
                    mode = ["--lockstep"] if a.lockstep else []
                    return run(f"from{p}", mode + ["--state-load", str(p), state(p)] + ranges([p]), p + span)

                def broken(b):
                    n, name = b.split(":")
                    with open(state(int(n)), "rb") as f, open(state(a.break_from), "rb") as g:
                        data = with_section(f.read(), name, g.read())
                    file = path(f"broken{n}_{name}.state")
                    with open(file, "wb") as f:
                        f.write(data)
                    return run(f"broken{n}_{name}", ["--state-load", n, file] + ranges([int(n)]), int(n) + span)

                good = 0
                for p, got in zip(points, pool.map(other, points)):
                    if got is None:
                        continue
                    if [n for n, _ in got[0]] != list(range(p + 1, p + span + 1)) or \
                            [n for n, _ in got[1]] != [*range(p + 1, p + a.state_frames + 1), p + span]:
                        fails.append(f"from {p}: not the frames asked for")
                        continue
                    av, st = differences(got, want_av, want_state)
                    if av or st:
                        fails.append(f"from {p}: image/sound differs at {av}, state at {st}")
                    else:
                        good += 1
                print(f"  another console{' (lockstep)' if a.lockstep else ''}: {good} of {len(points)} points go on "
                      f"the same for {span} frames")
                for b, got in zip(a.broken, pool.map(broken, a.broken)):
                    if got is None:
                        continue
                    name = b.split(":")[1]
                    seen = set()
                    for n, x in got[1]:
                        w, g = sections(want_state[n]), sections(x)
                        seen |= {k for k in w if w[k] != g.get(k)}
                    av, _ = differences(got, want_av, want_state)
                    print(f"  control {b}: image/sound differs from {av}, state in {' '.join(sorted(seen)) or '-'}")
                    if not av and not seen - {name}:
                        fails.append(f"control {b}: went on as if the section were right")
            if same_job:
                same = same_job.result()
                if same is not None:
                    order, n, left = [], 1, list(points)
                    while n <= frames:
                        order.append(n)
                        if left and n == left[0] + span:
                            n = left.pop(0)
                        n += 1
                    av, st = differences(same, want_av, want_state)
                    if [n for n, _ in same[0]] != order:
                        fails.append("same console: not the frames asked for")
                    elif av or st:
                        fails.append(f"same console: image/sound differs at {av}, state at {st}")
                    else:
                        print(f"  same console: went back {len(points)} times, {len(order)} frames equal the reference")
    finally:
        if not a.keep:
            for name in os.listdir(a.out):
                if name.endswith(".state"):
                    os.remove(path(name))
    for f in fails:
        print("FAILED: " + f)
    print(f"state_test: {'FAILED' if fails else 'OK'}")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
