#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Dubwise FM contributors
"""DEV LOG (app/devlog.c, tools/dubwise_log.py) through the host simulator: off, nothing is sent; on USB a frame a
second, read with the tool's own parser (the transport, the tempo, the tier and the shed, the dropouts heard and
silent, a part's cost, the total as the PERF page's sum); FLASH turns fm1-base's snapshots on and off; SETUP's row;
kept over a restart. Run by tests/run_tests.sh (after the build)."""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import dubwise_log as L  # noqa: E402

OUT = ROOT / "app/build/host"
HOST = OUT / "dubwise_host"
fails = 0


def check(ok, what):
    global fails
    print(("  ok " if ok else "FAIL ") + what)
    fails += not ok


def run(script, name):
    p = OUT / name
    p.write_text(script)
    r = subprocess.run([str(HOST), str(p), str(OUT)], capture_output=True, text=True)
    bad = [line for line in r.stdout.splitlines() if "FAIL" in line]
    print("\n".join(bad) or f"  ok {name}")
    return r.returncode


A = """wait 600
listen
expect ui.dev.log 0
sysex_log out:devlog.syx
wait 2500
expect devlog_sent 0
expect stats_on 0
param dev.log 1
wait 2500
expect devlog_sent >1
tap PLAY
wait 3200
xrun 2
wait 1200
param dev.load 80
wait 1300
param dev.load 0
tap PLAY
wait 6000
xrun 3
wait 1200
param dev.log 0
wait 100
sysex_log off
expect devlog_sent >10
# FLASH: the platform's snapshots on, and off again
param dev.log 2
wait 100
expect stats_on 1
param dev.log 0
wait 100
expect stats_on 0
# SETUP's row (just above SIMPLE), and kept over a restart
tap GLO
wait 30
turn K1 -8
wait 30
said DEV LOG
turn K2 1
wait 30
said DEV LOG USB: TO A COMPUTER
expect ui.dev.log 1
tap HOME
tap SAVE
wait 100
reboot
wait 600
expect ui.dev.log 1
"""
(OUT / "devlog.syx").unlink(missing_ok=True)
check(run(A, "devlog.txt") == 0, "off: nothing; USB: a frame a second; FLASH: the snapshots' switch; SETUP; kept")
raw = (OUT / "devlog.syx").read_bytes() if (OUT / "devlog.syx").exists() else b""
rows = [d for d in (L.parse(f) for f in L.frames_of(raw)) if d]
check(len(rows) >= 12, f"{len(rows)} rows parsed by the tool")
if rows:
    ups = [r["up_s"] for r in rows]
    check(all(0.9 <= b - a <= 1.2 for a, b in zip(ups, ups[1:])), "a second apart")
    check(rows[0]["play"] == 0 and any(r["play"] for r in rows) and rows[-1]["play"] == 0, "the transport seen")
    check(all(r["bpm"] == 75.0 and r["tier"] in L.TIERS for r in rows), "the tempo, a tier")
    check(any(r["shed"] for r in rows) and not rows[-1]["shed"], "the shed seen (dev.load 80), and over")
    check(rows[-1]["drops"] == 2 and rows[-1]["silent"] == 3, f"dropouts heard 2, silent 3 (got {rows[-1]['drops']}, "
          f"{rows[-1]['silent']})")
    playing = [r for r in rows if r["play"]]
    check(bool(playing) and max(r["ch1"] for r in playing) > 0 and max(r["total"] for r in playing) > 0
          and all(abs(sum(r[p] for p in L.PARTS) - r["total"]) < 0.7 for r in rows), "the parts' costs, summing to the total")
    check(all(r["peak"] >= 0 and r["cpu2"] in (0, 1) for r in rows) and len(L.row(rows[0], "t")) == len(L.COLUMNS),
          "every column there")
check(L.parse(b"\xF0\x7D\x44\x57\x66\xF7") is None and L.parse(b"\xF0\x7D\x44\x57\x70\x00\x01\xF7") is None,
      "other frames and a short one refused by the parser")
sys.exit(1 if fails else 0)
