#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Dubwise FM contributors
"""Your own sampled instrument (roadmap 10.5; app/instr.c) through the host simulator, with the tools' own code:
three WAVs (sines at A3, E4 and A4, one 16-bit 44.1 kHz with leading silence, one 24-bit stereo 48 kHz, one 8-bit
22.05 kHz) through make_instrument.py into an image (looped zones), put over SysEx with dubwise_slots.py's framing
(kept: 66), played on the lead with SAMPLED on at each root and between (pitch within 1 %, no click at the loops),
kept over a reboot, dumped back byte for byte, the loader's bytes left erased. Then: a put cut off halfway, a
damaged image and a put while playing (refused: 65) leave the instrument there as it was (12.16); the power cut while a
put goes into its place: finished at the next start, but not once removed; removed by 58 (the built-in voice). The
tool refuses more sound than the FM-1 holds. Run by tests/run_tests.sh (after the build)."""
import math
import struct
import subprocess
import sys
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import dubwise_slots as D  # noqa: E402
import make_instrument as I  # noqa: E402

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


def write_wav(path, rate, width, ch, xs):
    with wave.open(str(path), "wb") as w:
        w.setnchannels(ch)
        w.setsampwidth(width)
        w.setframerate(rate)
        raw = bytearray()
        for x in xs:
            for _ in range(ch):
                v = max(-1.0, min(1.0, x))
                if width == 1:
                    raw.append(int(round(v * 127)) + 128)
                elif width == 2:
                    raw += struct.pack("<h", int(round(v * 32767)))
                else:
                    raw += int(round(v * 8388607)).to_bytes(3, "little", signed=True)
        w.writeframes(bytes(raw))


def tone(f, rate, secs, lead=0.0):
    """A sine with a little second harmonic and a soft attack, after `lead` seconds of silence."""
    n0 = int(lead * rate)
    return [0.0] * n0 + [0.6 * min(1.0, i / (0.01 * rate)) * (math.sin(2 * math.pi * f * i / rate)
                                                               + 0.2 * math.sin(4 * math.pi * f * i / rate))
                         for i in range(int(secs * rate))]


def hexs(frame):
    return " ".join("%02X" % b for b in frame)


def put_lines(frames):
    return "".join(f"sysex {hexs(f)}\nwait 5\n" for f in frames)


def stat(wav, *checks):
    w = subprocess.run([sys.executable, str(ROOT / "tests/wavstat.py"), str(OUT / wav), *checks], capture_output=True,
                       text=True)
    print(w.stdout.strip())
    return w.returncode == 0


write_wav(OUT / "ins_A3.wav", 44100, 2, 1, tone(220.0, 44100, 1.0, lead=0.2))
write_wav(OUT / "ins_E4.wav", 48000, 3, 2, tone(329.63, 48000, 1.0))
write_wav(OUT / "ins_A4.wav", 22050, 1, 1, tone(440.0, 22050, 1.0))
check(I.note_of("ins_A3") == 57 and I.note_of("C#4") == 61 and I.note_of("flute_Bb2") == 46 and I.note_of("x") is None,
      "notes read from file names")
image = I.from_wavs([OUT / "ins_A3.wav", OUT / "ins_E4.wav", OUT / "ins_A4.wav"], name="tones")
print(I.image_info(image))
check(len(image) <= 152 + 16384 and I.image_info(image).startswith("instrument TONES") and "looped" in I.image_info(image),
      "an image of three looped zones within 16,384 bytes")
try:
    I.image([(60, [0.1] * 16385, 0, 0)])
    check(False, "more sound than the FM-1 holds refused by the tool")
except SystemExit:
    check(True, "more sound than the FM-1 holds refused by the tool")
frames = D.instr_frames(image)


def note(n, wav, hold=900):
    return f"wav {wav}\nmidi 91 {n:02X} 7F\nwait {hold}\nmidi 81 {n:02X} 00\nwait 900\nexpect ch7_db <-80\nwavstop\n"


A = f"""wait 600
listen
param ch7.echo 0
param ch7.spring 0
param v7.vibrato 0
param v7.sampled 1
expect instr 0
sysex_out
{put_lines(frames)}expect_sysex F0 7D 44 57 66 F7
expect instr 1
expect instr_holes 1
{note(57, "inst-a3.wav")}{note(64, "inst-e4.wav")}{note(69, "inst-a4.wav")}{note(60, "inst-c4.wav")}{note(76, "inst-e5.wav")}reboot
wait 600
expect instr 1
sysex_log out:instr.syx
sysex F0 7D 44 57 55 F7
wait 5000
sysex_log off
"""
(OUT / "instr.syx").unlink(missing_ok=True)
check(run(A, "instr_put.txt") == 0, "put (three zones), played across the range, kept over a reboot")
for wav, f in (("inst-a3.wav", 220.0), ("inst-e4.wav", 329.63), ("inst-a4.wav", 440.0), ("inst-c4.wav", 261.63),
               ("inst-e5.wav", 659.26)):
    check(stat(wav, "peak<-3", "dc<-45", "tail<-60", "click<-30", f"zc_hz>{f * 0.99:.1f}", f"zc_hz<{f * 1.01:.1f}"),
          f"{wav}: {f:.0f} Hz within 1 %, its loop without a click, silent after")
raw = (OUT / "instr.syx").read_bytes() if (OUT / "instr.syx").exists() else b""
d = D.InstrDump()
for f in D.frames_of(raw):
    d.take(f)
check(d.done == image, "dumped back byte for byte (%s)" % (len(d.done) if isinstance(d.done, bytes) else d.done))

bad = bytearray(image)
bad[400] ^= 0x55
B = f"""wait 600
listen
param ch7.echo 0
param v7.sampled 1
{put_lines(frames)}expect instr 1
sysex_out
{put_lines(frames[:len(frames) // 2])}reboot
wait 600
expect instr 1
sysex_out
{put_lines(D.instr_frames(bytes(bad)))}expect_sysex F0 7D 44 57 65 F7
expect instr 1
sysex F0 7D 44 57 58 F7
wait 20
expect instr 0
wav inst-none.wav
midi 91 45 7F
wait 500
midi 81 45 00
wait 2000
wavstop
sysex_out
{put_lines(D.instr_frames(bytes(bad)))}expect_sysex F0 7D 44 57 65 F7
expect instr 0
slotcut 5000
{put_lines(frames)}slotcut 0
power
wait 600
expect instr 1
expect instr_holes 1
slotcut 5000
{put_lines(frames)}slotcut 0
sysex F0 7D 44 57 58 F7
wait 20
power
wait 600
expect instr 0
sysex_out
{put_lines(frames)}expect_sysex F0 7D 44 57 66 F7
expect instr 1
tap PLAY
wait 200
sysex_out
sysex {hexs(frames[0])}
wait 20
expect_sysex F0 7D 44 57 65 F7
sysex F0 7D 44 57 58 F7
wait 20
expect_sysex F0 7D 44 57 65 F7
expect instr 1
tap PLAY
wait 500
sysex_out
sysex F0 7D 44 57 58 F7
wait 20
expect_sysex F0 7D 44 57 66 F7
expect instr 0
sysex_out
sysex F0 7D 44 57 55 F7
wait 200
expect_sysex F0 7D 44 57 69 F7
"""
check(run(B, "instr_cut.txt") == 0, "cut off, damaged, playing: the instrument as it was; a power cut finished; removed by 58")
check(stat("inst-none.wav", "rms>-45", "tail<-60"), "nothing loaded: the built-in voice plays")
sys.exit(1 if fails else 0)
