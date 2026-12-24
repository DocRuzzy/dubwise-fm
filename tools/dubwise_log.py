#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Dubwise FM contributors
"""DEV LOG's computer side (app/devlog.c): what the FM-1's PERF page shows, kept in a file while you play.

  python3 tools/dubwise_log.py [--csv run.csv] [--port NAME] [--seconds N]
      Listens to an FM-1 whose SETUP > DEV LOG is on USB: a row a second, printed and (with --csv) written to a CSV
      file a spreadsheet opens. Ctrl-C stops it. Costs are % of the FM-1's block.
  python3 tools/dubwise_log.py stats [--port NAME]
      Reads the snapshots SETUP > DEV LOG: FLASH has kept in the FM-1 (one every 5 minutes, the last 60, and one a
      crash): fm1-base's own tool does the reading (base/tools/fm1_remote.py stats).

Columns: time (the computer's), up_s (the FM-1's uptime), play, tier, shed, cpu2, page, bpm, total, peak (the costliest
block of that second), drops (heard), silent, core2, stack_main / stack_irq / stack_c2 (bytes never used; blank: not
known), then each part: cmd, ch1..ch8, mix, echo, spring, out. Needs mido and python-rtmidi, as dubwise_slots.py."""
import struct
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

HDR = bytes([0x7D, 0x44, 0x57])
PARTS = ["cmd", "ch1", "ch2", "ch3", "ch4", "ch5", "ch6", "ch7", "ch8", "mix", "echo", "spring", "out"]
TIERS = ["studio", "four-track", "seven-inch", "?"]
COLUMNS = ["time", "up_s", "play", "tier", "shed", "cpu2", "page", "bpm", "total", "peak", "drops", "silent", "core2",
           "stack_main", "stack_irq", "stack_c2"] + PARTS


def unpack7(data):
    """The slots' 7-bit packing (dubwise_slots.py pack7): 7 bytes as 8, the first holding their top bits."""
    out = bytearray()
    for i in range(0, len(data), 8):
        g = data[i:i + 8]
        for k, b in enumerate(g[1:]):
            out.append(b | ((g[0] >> k) & 1) << 7)
    return bytes(out)


def parse(frame):
    """A DEV LOG frame (F0 7D 44 57 70 .. F7) as a dict of the columns (no 'time'), or None if it isn't one."""
    if len(frame) < 8 or frame[0] != 0xF0 or frame[1:4] != HDR or frame[4] != 0x70 or frame[-1] != 0xF7:
        return None
    raw = unpack7(frame[5:-1])
    if len(raw) < 26 or raw[0] != 1:
        return None
    n = raw[3]
    if len(raw) < 26 + 2 * n:
        return None
    up, tempo, total, peak, drops, silent, core2 = struct.unpack_from("<IHHHHHH", raw, 4)
    stacks = struct.unpack_from("<HHH", raw, 20)
    d = {"up_s": round(up / 1000.0, 1), "play": raw[1] & 1, "tier": TIERS[raw[1] >> 4 & 3], "shed": raw[1] >> 1 & 1,
         "cpu2": raw[1] >> 2 & 1, "page": raw[2], "bpm": tempo / 10.0, "total": total / 10.0, "peak": peak / 10.0,
         "drops": drops, "silent": silent, "core2": core2 / 10.0}
    for name, v in zip(("stack_main", "stack_irq", "stack_c2"), stacks):
        d[name] = "" if v == 0xFFFF else v
    costs = struct.unpack_from("<%dH" % n, raw, 26)
    for i, name in enumerate(PARTS):
        d[name] = costs[i] / 10.0 if i < n else ""
    return d


def frames_of(raw):
    i = 0
    while True:
        a = raw.find(b"\xF0", i)
        b = raw.find(b"\xF7", a) if a >= 0 else -1
        if a < 0 or b < 0:
            return
        yield raw[a:b + 1]
        i = b + 1


def row(d, stamp=""):
    return [stamp] + [d[c] for c in COLUMNS[1:]]


def line(d):
    worst = max(PARTS, key=lambda p: d[p] if d[p] != "" else -1)
    return ("%7.1fs %s %-10s total %5.1f%%  peak %5.1f%%  drops %d  silent %d  core2 %4.1f%%  top %s %.1f%%%s" % (
        d["up_s"], "PLAY" if d["play"] else "stop", d["tier"], d["total"], d["peak"], d["drops"], d["silent"],
        d["core2"], worst, d[worst], "  SHEDDING" if d["shed"] else ""))


def main(argv=None):
    import argparse
    ap = argparse.ArgumentParser(prog="dubwise_log.py", description=__doc__.split("\n\n")[0])
    ap.add_argument("cmd", nargs="?", default="log", choices=["log", "stats"])
    ap.add_argument("--csv")
    ap.add_argument("--port")
    ap.add_argument("--seconds", type=float, default=0.0)
    o = ap.parse_args(argv)
    if o.cmd == "stats":
        import subprocess
        tool = Path(__file__).resolve().parents[1] / "base" / "tools" / "fm1_remote.py"
        return subprocess.call([sys.executable, str(tool), "stats"] + (["--port", o.port] if o.port else []))
    import csv
    import dubwise_slots as D
    inp, _ = D.open_ports(o.port)
    f = open(o.csv, "w", newline="") if o.csv else None
    w = csv.writer(f) if f else None
    if w:
        w.writerow(COLUMNS)
    print("listening (SETUP > DEV LOG: USB on the FM-1); Ctrl-C stops")
    end, got = (time.time() + o.seconds) if o.seconds else None, 0
    try:
        while end is None or time.time() < end:
            for m in inp.iter_pending():
                if m.type != "sysex":
                    continue
                d = parse(bytes([0xF0, *m.data, 0xF7]))
                if d is None:
                    continue
                got += 1
                print(line(d))
                if w:
                    w.writerow(row(d, time.strftime("%H:%M:%S")))
                    f.flush()
            time.sleep(0.02)
    except KeyboardInterrupt:
        pass
    if f:
        f.close()
    print("%d rows%s" % (got, " -> " + o.csv if o.csv else ""))
    if not got:
        print("nothing came: is DEV LOG on USB (GLO, KNOB 1 to DEV LOG, KNOB 2), and the FM-1's USB PORT on COMPUTER?")
    return 0


if __name__ == "__main__":
    sys.exit(main())
