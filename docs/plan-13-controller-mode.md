# Plan 13: the SMK-37 Elite, and Dubwise as a controller

**Status: 13.2 (controller mode) is built, on the FM-1 firmware, simulator only (2026-12-25). 13.1 waits for the
keyboard; 13.3 is the Schoolhouse's.** The owner, 2026-12-24: "I'm going to get an SMK-37 Elite, and I'll
probably end up using it most of the time for Dubwise. Then I want it to also act as a controller with the exact same
functions when used with my MPC or with Ableton Live."

## The idea

Dubwise already knows what each gesture means: a mute that lands on the bar line, a throw that lets go, the Big Knob's
steps. A **controller mode** sends each of those out as MIDI when it happens. The MPC and Ableton Live each get one
template that answers those messages. The hands then do the same thing in all three places, and the timing rules stay
in the keyboard, where they already work.

Three pieces, in this order:

| Item | What | Where | Needs |
|---|---|---|---|
| 13.1 | Dubwise on the SMK-37 Elite | dubwise-fm | The keyboard on the desk. Its chip is not confirmed (the Pro's is the FM-1's AC791N). |
| 13.2 | Controller mode: the MIDI list below, sent | dubwise-fm | **Built** (the owner's OK, 2026-12-25: now, before the Elite; two-way; the sequencer's notes as an option). |
| 13.3 | The Ableton Live Set, the MPC template, and lessons for both | dubwise-schoolhouse | 13.2's list, fixed. |

## 13.1 The Elite

- Unknown until one is here: the chip, the screen, how the pads, faders and knobs are read, and the installer's
  identity for it. Reviews say the Elite and Pro share community firmware tools and that the Elite's pads differ.
- The Elite has pads and faders the FM-1 lacks. Proposed: **faders 1–8 are the channels' levels; pads are the throws**
  (pressure is the throw's amount). The FM-1's layout stays as it is.
- **Sound out (looked up 2026-12-24, from the maker's manual and reviews; not from a unit):** one 3.5 mm audio output
  for headphones or powered speakers, a 3.5 mm MIDI out, USB-C, a 1/4" sustain pedal input. **No built-in speaker**
  (the FM-1 has one), so Dubwise on the Elite is heard on headphones or a small powered speaker. No speaker mod is
  published; the usual way on other keyboards is a small class-D amplifier board (a PAM8403) on the audio output and a
  speaker where there is room, and whether the Elite has the room or the spare power is unknown without a teardown.
- A review describes the Pro as a USB audio interface too. If the Elite is one, Dubwise's sound could reach the MPC
  or the computer on the same cable as its MIDI. Unverified; to check when it arrives.
- This is a port of the platform layer (fm1-base's side), not of the app. If fm1-base has no SMK-37 target, that is an
  upstream proposal first (`base/` is never edited here).

## 13.2 Controller mode

**SETUP, three rows** (as built):

- **CONTROLLER**: OFF (the default), ON (Dubwise plays and sends), MIDI ONLY (it sends, and its own output is silent,
  the echo and spring with it). Turning it on turns MIDI CLOCK to OUT if it was off.
- **DESK CHANNEL**: the MIDI channel the desk's messages go out on, 1–16 (16 by default).
- **SEQ OUT**: OFF (only what the keys play goes out as notes) or ON (the riddim's notes too, so Dubwise's patterns
  play the other end's instruments). OFF is for when the MPC or Live runs its own patterns.

One new setting, `P_CTRL` (0x03C; the three packed into it), appended to the settings object (DST2 carries new ids;
an older firmware skips it).

**Out over USB only: the FM-1 has no MIDI out jack** (its TRS jack is an input). The Elite has a 3.5 mm MIDI out, to
use in 13.1. Cost, measured on the device build: no DSP; 3.9 KB of code (the image 454,304 B); 1.1 KB of RAM (.data+.bss 88,024 of
98,304 B: 10.3 KB free, under the review's 16 KB rule, which earlier features had already passed); no pool. All tiers.

**The owner's use (2026-12-25):** the Elite standalone and as a controller should work the same way, and both ways
round should be possible: the MPC's or Live's patterns with Dubwise as the desk (SEQ OUT off), or Dubwise's riddims
playing their instruments (SEQ OUT on). The control numbers will be revised later: a foot controller and other devices
share the setup.

### The MIDI list (as built, draft 1 of the numbers)

Everything is sent **when it takes effect**, not when the key goes down: a mute waiting for the bar line is sent on
the bar line.

**The desk, on the DESK CHANNEL:**

| Gesture | Message | Value |
|---|---|---|
| Mute, channels 1–8 | CC 20–27 | 127 muted, 0 playing. A solo is sent as the mutes it makes. |
| Level, channels 1–8 (the Elite's faders; a held key + KNOB 1) | CC 12–19 | 0–127 |
| Throw to the echo, channels 1–8 | CC 28–35 | The throw's amount while held, 0 when it lets go (by hand, or at the bar's end from the keys) |
| Throw to the spring, channels 1–8 (the lean, or a spring destination) | CC 36–43 | As above |
| Big Knob | CC 44 | Its step × 3: 0 (OFF), 12 (70 Hz), 24 … 120 (7.5 kHz); the finer 20- and 40-step settings fall between |
| Echo TIME | CC 45 | Its step × 12 (1/16 … 1/2) |
| Echo FB | CC 46 | 0–127 (its 0–100, scaled) |
| Echo return | CC 47 | 0–127 |
| Spring return | CC 48 | 0–127 |
| Echo hold (black 2) | CC 50 | 127 while held |
| Dub push (black 3) | CC 51 | How hard, while held; 0 at let-go |
| Tape dive (black 4) | CC 52 | How hard, while held; 0 at let-go |
| Drop to wet (black 5) | CC 53 | 127 while held |
| Drum and bass (black 11) | CC 54 | 127 while held |
| Siren A, siren B (black 6, 7) | Notes 60, 61 | On while held, with how hard it was hit |
| The one-shots (BIM, HORN, LASER on black 8, 9, 10; your own up to eight) | Notes 62–69 | Velocity. The HORN's triple is three notes in tempo. |
| Spring crash (black 1) | Note 70 | |
| Rewind (HOME + PLAY) | Note 71 | |
| Scene 1–16 | Notes 0–15 | When it lands |
| Pattern A–D of channel 1–8 | Notes 16–47 (16 + channel × 4 + pattern) | When it lands. In Live: an 8 × 4 clip grid. |

**The transport:** MIDI Start, Stop and 24 clocks a beat, as MIDI CLOCK OUT does today (controller mode turns it on).

**The notes, each channel on its own MIDI channel 1–8** (kick 1, snare 2, hats 3, bass 4, skank 5, organ 6, lead 7,
vox 8):

- What the keys play in KEYS and while recording: note, velocity, and how long.
- What the sequencer plays, with SEQ OUT on. The kick sends 36, the snare 38 (37–40 as played), the hats 42 closed and
  46 open. The skank and organ send their chord's three notes as a short stab (a held B-3 chord is a stab too, for
  now). The bass and lead send their own note-offs; the drums' follow 60 ms after.
- Notes that came in as MIDI are never sent back out.

**Not sent:** the STEPS page's editing, SETUP, the SOUND views (Dubwise's own voices mean nothing to another synth),
song capture and playback (the song's moves are sent as the moves they are).

### Two-way (built)

The same CCs coming in on the DESK CHANNEL move the desk, and are not sent back: the levels, the mutes (at once: the
other end chose its moment), the throws to the echo, the Big Knob, the echo's TIME, FB and return, the spring's return,
hold, drop to wet, and drum and bass. A value the desk snaps (the Big Knob's step) is sent back as taken. **Not yet
two-way:** the notes (scenes, pattern launches, sirens, one-shots), the throws to the spring, push and dive.

### Timing

The CCs are compared and sent once a frame of the main loop, so a mute's message follows its bar line by up to a
frame. The notes go out from the 1 kHz tick, within about a block of the engine striking them. Neither has been
measured on a device.

### Answered (the owner, 2026-12-25)

1. Two-way: yes. 2. The numbers are fine for now, and will be revised. 3. MIDI ONLY: silent.

## 13.3 The templates (dubwise-schoolhouse)

- **Ableton Live:** eight tracks named as the channels, return A an echo, return B a spring reverb, a high-pass on the
  master. CC 20–27 to the track mutes, 12–19 to the volumes, 28–35 to send A, 36–43 to send B, 44 to the filter, 45–48
  to the echo's time and feedback and the two returns, 53 to a rack that drops the dry signal, notes 0–15 to scene
  launch, 16–47 to the clip grid. Live's MIDI mapping does all of this.
- **MPC (the owner's is an MPC Live mk1, on the latest firmware):** a project template with the same eight tracks and
  two sends, and a MIDI Learn map. From Akai's manual (the 2.x software's) and forum threads, MIDI Learn reaches a
  track's mixer Volume, Pan, Mute and Solo, and a program's Sends 1–4; one thread says the MIDI input must be set to
  Control with Track on for Learn to see the messages. **Not checked on an MPC, nor on the 3.x firmware.** The FM-1
  plugs into one of the MPC's USB-A ports as a MIDI device.
- Lessons: "the same dub, in Ableton" and "the same dub, on the MPC", after lesson 12.

## Not verified

The Elite's chip and controls; anything on a real FM-1, MPC or Live Set. Controller mode is checked in the simulator
(`app/tests/controller.txt`), where the messages are counted as sent, not received by another program.
