# Plan: your own sampled instrument in a channel (10.5)

**Status: built (2026-12-24, v0.10), on the lead, with memory option A (the owner's choice: 16 KB of pool).**
`instrument.txt` and `tests/instr_transfer_test.py` are the tests. Differences from the text below: a zone's entry
is 16 bytes, not 12 (the header 152); the SysEx commands are 55–58 (answers 67–69, 66, 65); the image is not in
the backup tool's list (the one-shots aren't either: both are kept with `get`). The bass and chord channels are
not done. It adds a stored format (the instrument's image in the
flash, and which channel uses it), so the rule in `CLAUDE.md` applies.

## What it is

Recordings of a real instrument, made on a computer, loaded while stopped, played in place of one tonal channel's
built-in voice: the lead first (the melodica's channel), then the bass, the skank's and organ's chords. Not swapped
live: loaded like the one-shots are today, there until replaced.

It is data, not code: a bad file can make a bad sound, never a crash.

## The limit that shapes it: memory, not flash

The render may not read the flash (a hard rule: a flash write stops all flash reads, and the autosave writes while
a held note may still be sounding). So the samples are copied into the pool at boot, as the one-shots are, and
**the pool decides how long they can be**:

- Pool free today: 37.8 KB (the review's rule is to keep 40 KB free; the bounce's 1.5 KB took it just under).
- The flash has room for far more: 56 KiB free in the window the one-shots use.

| Option | Pool for the instrument | Sound at 22,050 Hz, µ-law | What it costs |
| --- | --- | --- | --- |
| **A (recommended)** | 16 KB | 0.74 s in all: four zones of ~0.18 s, each an attack and a short loop | The pool's free floor goes to ~20 KB. The review notes ~40 KB more can be freed if a later feature needs it. |
| B | 0 (shares the one-shots' 33 KB) | 1.5 s in all | Your own one-shots and the instrument can't both be loaded: one or the other. |
| C | 8 KB | 0.37 s: two zones, or a single-cycle set | The floor stays near 30 KB; only simple sustained sounds fit. |

Short loops suit what a dub lead is: a melodica, a horn, a flute, an organ stop. They don't suit a piano's long
decay.

## The format: `INS1` (flash, after the one-shots' area)

```
0    "INS1"
4    version (1), channel kind it was made for (lead / bass / chord), zones n (1..8), flags
8    the data's length; FNV-1a over the data (a write cut short, or damage: no instrument, the built-in voice plays)
16   a name (8, for the screen)
24   n zones of 12: root note, lowest and highest note it covers, offset (2), length (2), loop start (2),
     loop length (2; 0: no loop, it plays once and ends), level trim, fine tune (cents)
     the data: 8-bit µ-law at 22,050 Hz (the one-shots' format: the same tools make it)
```

- **Playing:** the note's zone, resampled from its root (linear interpolation, as the horn's tables are read),
  through the channel's own envelope: ATTACK and RELEASE, velocity, the vibrato on the lead. The strip, sends,
  throws and locks work as on any voice.
- **Which channel uses it** is a voice field appended to that channel (`VL_SAMPLED` on the lead: 0 the built-in voice,
  1 the loaded instrument), saved with the sound like any other field: 0 in older saves, so they sound as they did.
  If no instrument is loaded, 1 plays the built-in voice.
- **Loading:** over USB SysEx with the framing the one-shots use (dump, pieces, a final check), from
  `tools/dubwise_slots.py instrument put FILE`, and from the web editor later. Refused while playing.
- **Making one:** `tools/make_instrument.py` from WAV files named by their root note (`A3.wav`, `E4.wav` ...): it
  trims, finds a loop (or takes one you mark), converts, and reports what fits. WAV is the one sound format FM-1
  firmwares share, so recordings made for a sampler firmware can be used as sources.

## Old saves and versions

- Nothing existing changes format: the image is a new flash area (5 sectors of the one-shots' window, after them),
  and the choice is an appended voice field. No converter is needed.
- An image with another magic or version, or a bad sum: ignored, the built-in voice plays.
- The backup tool's list gains the area.

## Cost

- Pool: the option chosen (16 KB for A). RAM: about 100 B of playback state. Flash: ~2 KB of code.
- CPU: a table read and an interpolation a sample, half-rate data: less than the FM melodica. All tiers.

## Tests (`instrument.txt`)

1. A test image (two zones, a sine at each root): notes across the range play at the right pitch (`zc_hz`), loop
   without a click, end with RELEASE, no DC.
2. A bad sum, a wrong version, an image cut short: the built-in voice plays; nothing crashes.
3. `VL_SAMPLED` 1 with nothing loaded: the built-in voice. An older save (the field absent): as before.
4. Loading refused while playing; the image there after a restart.

## Questions for the owner

1. **Memory: A, B or C?** (A: 16 KB of pool, the free floor to ~20 KB.)
2. **The lead first,** the bass and the chord channels after it works there?
3. Is a looped ~0.2 s a zone enough for what you want to load, or is it a longer, unlooped sound you have in mind
   (then B, sharing the one-shots' memory, is the only way to get 1.5 s)?
