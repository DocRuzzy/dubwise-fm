#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Dubwise FM contributors
"""Roadmap 12.15, through the host simulator: a put that fails (damaged, cut short, playing) leaves the slot as it was;
one the power cuts short while the slot is written is finished at the next start; the slots' states asked for in one
message; a damaged slot shown and refused as one. Run by tests/run_tests.sh (after the build).
HOST=... runs another build (an older one fails)."""
import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import dubwise_slots as D  # noqa: E402

OUT = ROOT / "app/build/host"
HOST = os.environ.get("HOST", str(OUT / "dubwise_host"))
fails = 0


def run(script, name):
    """The script's own checks, and what the FM-1 sent."""
    global fails
    log = OUT / f"{name}.syx"
    log.unlink(missing_ok=True)
    p = OUT / f"{name}.txt"
    p.write_text(f"wait 900\nlisten\nsysex_log out:{name}.syx\n" + script + "\nsysex_log off\n")
    r = subprocess.run([HOST, str(p), str(OUT)], capture_output=True, text=True)
    bad = [l for l in r.stdout.splitlines() + r.stderr.splitlines() if "FAIL" in l]
    if r.returncode or bad:
        fails += 1
        print(name, *bad, sep="\n  ")
    return list(D.frames_of(log.read_bytes())) if log.exists() else []


def check(what, ok):
    global fails
    print("  ok" if ok else "  FAIL", what)
    fails += not ok


def sysex(frames, gap=2):
    return "\n".join("sysex " + f.hex(" ").upper() + f"\nwait {gap}" for f in frames) + "\n"


def states(frames):
    return [D.status(f) for f in frames if D.status(f)]


ASK = sysex([D.STATUS_REQUEST], 50)
SAVE1 = "tap GLO\nwait 30\nturn K1 -6\nwait 30\ntap SAVE\nwait 300\nsaid SLOT 1 SAVED\n"   # (SETUP: SAVE TO SLOT)
SAVED1 = "param tempo 1000\nwait 50\n" + SAVE1

# slot 1 at 100 BPM, dumped; then another image, at 150 BPM
f = run(SAVED1 + sysex([D.dump_request(0)], 2000), "safe_a")
d = D.Dump(0)
for x in f:
    d.take(x)
a = d.done
f = run(SAVED1.replace("1000", "1500") + sysex([D.dump_request(0)], 2000), "safe_b")
d = D.Dump(0)
for x in f:
    d.take(x)
b = d.done
if not isinstance(a, bytes) or not isinstance(b, bytes) or a == b:
    sys.exit(f"no images: {a if isinstance(a, str) else ''} {b if isinstance(b, str) else ''}")
broken = bytearray(b)
broken[len(b) // 2] ^= 0x55
nothead = b"\0" * 16 + b[16:]


def after(put, name, extra=""):
    """What slot 1 (saved, image a) holds after `put`: its dump, and the answers to the put."""
    f = run(SAVED1 + put + extra + sysex([D.dump_request(0)], 2000), name)
    d = D.Dump(0)
    for x in f:
        d.take(x)
    return d.done, [x[4] for x in f if x[4] in (0x15, 0x16)]


got, ans = after(sysex(D.put_frames(0, bytes(broken))), "safe_broken")
check("a damaged image is refused, the slot as it was", got == a and ans == [0x15])
got, ans = after(sysex(D.put_frames(0, b)[:40]), "safe_short")
check("a put cut short leaves the slot as it was", got == a and ans == [])
got, ans = after(sysex(D.put_frames(0, nothead)), "safe_head")
check("no slot image: refused, the slot as it was", got == a and 0x15 in ans and 0x16 not in ans)
fr = D.put_frames(0, b)
got, ans = after(sysex(fr[:-1]) + "tap PLAY\nwait 200\n" + sysex(fr[-1:], 100) + "tap PLAY\nwait 200\n", "safe_play")
check("PLAY pressed during a put: refused, the slot as it was", got == a and ans == [0x15])
got, ans = after(sysex(fr), "safe_good")
check("a good put replaces it", got == b and ans == [0x16])

# the power cut while the checked image goes into the slot, at three places; the next start finishes it
for cut in (16, 5000, len(b) - 100):
    got, ans = after(f"slotcut {cut}\n" + sysex(fr) + "slotcut 0\npower\nwait 900\n", f"safe_cut{cut}")
    check(f"the power cut at byte {cut} of the copy: the new project is there after the restart", got == b)
# .. and it isn't written again over what is saved there later
got, ans = after(f"slotcut 5000\n" + sysex(fr) + "slotcut 0\n" + "tap SAVE\nwait 300\npower\nwait 900\n", "safe_later")
check("a save after a copy cut short is the one kept", got == a)

# the states in one message: all empty; slot 1 saved; slot 1 damaged (a bit of its body cleared) and shown so
f = states(run(ASK, "safe_state0"))
check("four empty slots", f == [[(0, 0, 0)] * 4])
want = (1, len(a), int.from_bytes(a[8:12], "little"))
f = states(run(SAVED1 + ASK, "safe_state1"))
check("slot 1 saved, its length and sum the image's", f == [[want] + [(0, 0, 0)] * 3])
k = next(i for i in range(3000, len(a)) if a[i])
f = states(run(SAVED1 + f"""data_write 0x{0x97000 + k:X} 00
expect data_rc 0
power
wait 900
""" + ASK + """tap GLO
wait 30
turn K1 1
wait 30
said LOAD SLOT SLOT 1 (DAMAGED)
tap SAVE
wait 100
said SLOT 1 DAMAGED: WON'T LOAD
turn K1 -1
wait 30
said SAVE TO SLOT TO 1 (DAMAGED)
tap SAVE
wait 100
tap SAVE
wait 300
said SLOT 1 SAVED
""" + ASK, "safe_state2"))
check("slot 1 damaged, then saved over", len(f) == 2 and f[0][0] == (2, want[1], want[2]) and f[1][0][0] == 1)
print("slot safety:", "FAIL" if fails else "ok")
sys.exit(1 if fails else 0)
