#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Dubwise FM contributors
"""9.H2: the spring on the second core sounds the same as on the first, bit for bit. Two runs of the simulator from
switch-on, the second core running (its job) and held (the first core does it, as the device's fallback does), with
the snare into the spring and the echo, and the echo's return into the spring (the cross-send the split made a segment
late in both): the two recordings must be identical. Run by tests/run_tests.sh."""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "app/build/host"
HOST = OUT / "dubwise_host"

SCRIPT = """wait 600
cpu2 {c}
expect cpu2 {c}
param ch2.spring 127
param ch2.echo 127
param spring.decay 100
param xs.e2s 80
param xs.s2e 40
tap PLAY
wav cpu2same{c}.wav
wait 8000
key w9 down 120
wait 1600
key w9 up
wait 2000
key b0 down 120
wait 100
key b0 up
wait 3000
wavstop
"""


def run(c):
    p = OUT / f"cpu2same{c}.txt"
    p.write_text(SCRIPT.format(c=c))
    r = subprocess.run([str(HOST), str(p), str(OUT)], capture_output=True, text=True)
    if r.returncode or "EXPECTATIONS FAILED" in r.stdout:
        print(r.stdout[-2000:])
        sys.exit(1)
    return (OUT / f"cpu2same{c}.wav").read_bytes()


a, b = run(1), run(0)
if a != b:
    print(f"FAIL the second core's spring differs from the first's ({len(a)} vs {len(b)} bytes)")
    sys.exit(1)
print(f"ok the spring on the second core and on the first: identical ({len(a)} bytes, a throw and a crash in it)")
