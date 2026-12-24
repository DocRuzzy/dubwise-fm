#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Dubwise FM contributors
"""Your own sampled instrument for the lead channel (roadmap 10.5; app/instr.c has the image's layout), from WAV
recordings of single notes:

  python3 tools/make_instrument.py A3.wav E4.wav A4.wav -o mine.dwinst [--name FLUTE] [--no-loop] [--trim DB]

Each file is one note, named by it: A3.wav, C#4.wav, Bb2.wav, or anything ending in the note (flute_E4.wav). Or give
the roots yourself: --roots 57,64,69 (MIDI numbers, A4 = 69). Any rate, mono or stereo, 8 to 32-bit PCM. Up to 8
notes; a note between two recordings plays the nearer one, shifted.

The FM-1 holds 16,384 bytes in all (0.74 s at 22,050 Hz, 8-bit mu-law), so every recording is cut to its share:
its start (the attack) is kept, and a loop is made near the end of its share for the sustain, a whole number of the
note's cycles long, its join crossfaded. So this suits sounds that sustain: a melodica, a horn, a flute, a voice, an
organ stop. --no-loop plays each once to its end instead (a pluck, a hit). Leading silence is trimmed.

Send the image with  python3 tools/dubwise_slots.py instrument put mine.dwinst  (the FM-1 stopped), then turn the
lead's SAMPLED on (its SOUND view). """
import math
import re
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import make_oneshots as M  # noqa: E402  (read_wav, mulaw, fnv1a: the same sound format)

RATE = 22050
MAX = 16384                                       # app/engine/voices.h VOICE_INSTR_MAX
ZONES = 8
MAGIC = b"INS1"
HEAD = 152
NOTE = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}


def note_of(name):
    """'A3', 'C#4', 'Bb2' at the end of a file's name -> its MIDI number (A4 = 69), or None."""
    m = re.search(r"([A-Ga-g])([#b]?)(-?\d)$", name)
    if not m:
        return None
    n = NOTE[m.group(1).upper()] + (1 if m.group(2) == "#" else -1 if m.group(2) == "b" else 0)
    return 12 * (int(m.group(3)) + 1) + n


def hz(note):
    return 440.0 * 2.0 ** ((note - 69) / 12.0)


def trim_start(s, floor=0.01):
    """The leading silence off (everything before the first sample over 1 % of the peak, less 2 ms)."""
    pk = max((abs(v) for v in s), default=0.0)
    if pk <= 0.0:
        return s
    for i, v in enumerate(s):
        if abs(v) > floor * pk:
            return s[max(0, i - int(0.002 * RATE)):]
    return s


def make_zone(s, root, share, loop=True):
    """One recording as a zone: (floats, loop start, loop length). share: the samples it may use."""
    s = trim_start(s)
    if len(s) < 8:
        raise SystemExit("a recording has no sound in it")
    if not loop or len(s) <= share and not loop:
        s = s[:share]
        k = min(len(s), int(0.010 * RATE))        # no loop: faded at its end (no click)
        return [v * min(1.0, (len(s) - 1 - i) / k) if k else v for i, v in enumerate(s)], 0, 0
    period = RATE / hz(root)
    n = min(len(s), share)
    cycles = max(1, int((n * 0.45) / period))     # the loop: about the last 45 % of its share, whole cycles
    ll = int(round(cycles * period))
    if ll < 2 or ll + 8 > n:
        ll = max(2, min(n - 8, int(round(period))))
    ls = n - ll - 1                               # (one sample after the loop: the player interpolates into it)
    out = s[:n]
    xf = min(ls, ll // 2, int(0.02 * RATE))       # the join: the loop's end faded into what led up to its start
    for i in range(xf):
        a = (i + 1) / (xf + 1)
        j = ls + ll - xf + i
        out[j] = out[j] * (1.0 - a) + out[ls - xf + i] * a
    out[ls + ll] = out[ls]                        # the sample after the loop is the loop's first
    return out, ls, ll


def image(zones, name="YOURS"):
    """zones: (root, floats, loop start, loop length), any order. The image app/instr.c takes."""
    zones = sorted(zones, key=lambda z: z[0])[:ZONES]
    if not zones:
        raise SystemExit("no recordings")
    data, ent = b"", []
    for k, (root, s, ls, ll) in enumerate(zones):
        lo = 0 if k == 0 else (zones[k - 1][0] + root) // 2 + 1
        hi = 127 if k == len(zones) - 1 else (root + zones[k + 1][0]) // 2
        ent.append(struct.pack("<BBBBHHHHb3x", root, lo, hi, 64, len(data), len(s), ls, ll, 0))
        data += bytes(M.mulaw(v) for v in s)
    if len(data) > MAX:
        raise SystemExit("%d bytes of sound; the FM-1 holds %d" % (len(data), MAX))
    while len(ent) < ZONES:
        ent.append(bytes(16))
    nm = "".join(c for c in name.upper() if " " <= c <= "~")[:8].ljust(8).encode("ascii")
    head = MAGIC + struct.pack("<II", len(data), M.fnv1a(data)) + bytes([1, 0, len(zones), 0]) + nm + b"".join(ent)
    assert len(head) == HEAD
    return head + data


def image_info(im):
    if len(im) < HEAD or im[:4] != MAGIC:
        return "not a Dubwise instrument image"
    n, s = struct.unpack_from("<II", im, 4)
    if n + HEAD != len(im) or M.fnv1a(im[HEAD:]) != s or im[12] != 1:
        return "a damaged instrument image"
    names = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]
    parts = []
    for k in range(im[14]):
        root, lo, hi, _, off, ln, ls, ll = struct.unpack_from("<BBBBHHHH", im, 24 + 16 * k)
        parts.append("%s%d %.2f s%s" % (names[root % 12], root // 12 - 1, ln / RATE, " looped" if ll else ""))
    return "instrument %s: %s (%.2f of %.2f s)" % (im[16:24].decode("ascii", "replace").strip(), ", ".join(parts),
                                                    n / RATE, MAX / RATE)


def from_wavs(files, roots=None, name="YOURS", loop=True):
    if len(files) > ZONES:
        raise SystemExit("%d recordings; the FM-1 takes %d" % (len(files), ZONES))
    if roots is None:
        roots = [note_of(Path(f).stem) for f in files]
        if None in roots:
            raise SystemExit("name each file by its note (A3.wav, C#4.wav), or give --roots")
    share = MAX // len(files)
    return image([(r, *make_zone(M.read_wav(f), r, share, loop)) for f, r in zip(files, roots)], name)


def main():
    import argparse
    ap = argparse.ArgumentParser(prog="make_instrument.py", description=__doc__.split("\n\n")[0])
    ap.add_argument("wav", nargs="+")
    ap.add_argument("-o", "--out", required=True)
    ap.add_argument("--name", default=None)
    ap.add_argument("--roots", default=None, help="MIDI numbers, comma-separated, one a file")
    ap.add_argument("--no-loop", action="store_true")
    o = ap.parse_args()
    roots = [int(x) for x in o.roots.split(",")] if o.roots else None
    im = from_wavs(o.wav, roots, o.name or Path(o.out).stem, not o.no_loop)
    Path(o.out).write_bytes(im)
    print(image_info(im))
    return 0


if __name__ == "__main__":
    sys.exit(main())
