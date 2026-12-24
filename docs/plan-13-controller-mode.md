# Plan 13: the SMK-37 Elite, and Dubwise as a controller (draft for the owner's OK)

**Status: a draft. Nothing here is built.** The owner, 2026-12-24: "I'm going to get an SMK-37 Elite, and I'll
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
| 13.2 | Controller mode: the MIDI list below, sent | dubwise-fm | This plan's OK (two new settings). |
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

**SETUP, two new rows:**

- **CONTROLLER**: OFF (the default), ON (Dubwise plays and sends), MIDI ONLY (it sends, its own voices are silent; the
  echo and spring too).
- **DESK CHANNEL**: the MIDI channel the desk's messages go out on, 1–16 (16 by default).

They are two new settings appended to the settings object (DST2 carries new ids; an older firmware skips them). That
is a stored-format addition, so it waits for this plan's OK.

**Out over USB and the TRS jack.** Cost: no DSP; a few hundred bytes of code; no pool. All tiers.

### The MIDI list (draft 1)

Everything is sent **when it takes effect**, not when the key goes down: a mute waiting for the bar line is sent on
the bar line.

**The desk, on the DESK CHANNEL:**

| Gesture | Message | Value |
|---|---|---|
| Mute, channels 1–8 | CC 20–27 | 127 muted, 0 playing. A solo is sent as the mutes it makes. |
| Level, channels 1–8 (the Elite's faders; a held key + KNOB 1) | CC 12–19 | 0–127 |
| Throw to the echo, channels 1–8 | CC 28–35 | The throw's amount while held, 0 when it lets go (by hand, or at the bar's end from the keys) |
| Throw to the spring, channels 1–8 (the lean, or a spring destination) | CC 36–43 | As above |
| Big Knob | CC 44 | Its step × 12: 0 (OFF) to 120 (7.5 kHz) |
| Echo TIME | CC 45 | Its step × 12 (1/16 … 1/2) |
| Echo FB | CC 46 | 0–127 |
| Echo return | CC 47 | 0–127 |
| Spring return | CC 48 | 0–127 |
| Echo hold (black 2) | CC 50 | 127 while held |
| Dub push (black 3) | CC 51 | How hard, while held; 0 at let-go |
| Tape dive (black 4) | CC 52 | How hard, while held; 0 at let-go |
| Drop to wet (black 5) | CC 53 | 127 while held |
| Drum and bass (black 11) | CC 54 | 127 while held |
| Siren A, siren B (black 6, 7) | Notes 60, 61 | Velocity and pressure: how hard |
| BIM, HORN, LASER (black 8, 9, 10) | Notes 62, 63, 64 | Velocity. The HORN's triple is three notes in tempo. |
| Spring crash (black 1) | Note 65 | Velocity |
| Rewind (HOME + PLAY) | Note 66 | |
| Scene 1–16 | Notes 0–15 | When it lands |
| Pattern A–D of channel 1–8 | Notes 16–47 (16 + channel × 4 + pattern) | When it lands. In Live: an 8 × 4 clip grid. |

**The transport:** MIDI Start, Stop and 24 clocks a beat, as MIDI CLOCK OUT does today (controller mode turns it on).

**The notes, each channel on its own MIDI channel 1–8** (kick 1, snare 2, hats 3, bass 4, skank 5, organ 6, lead 7,
vox 8):

- What the keys play in KEYS and while recording: note, velocity, and how long.
- What the sequencer plays (so Dubwise's riddims drive the MPC's or Live's instruments): on, with a third setting if
  you'd rather keep that off. Drums send note 36; the hats 42 closed, 46 open.

**Not sent:** the STEPS page's editing, SETUP, the SOUND views (Dubwise's own voices mean nothing to another synth),
song capture and playback (the song's moves are sent as the moves they are).

### Open questions

1. **Two-way?** If Live or the MPC sends the same messages back, should Dubwise's LEDs and screen follow (a mute
   clicked in Live lights its key)? Proposed: yes, later, as 13.4.
2. **Do the DESK CHANNEL's numbers clash with anything you already use?** They are all in the range MIDI leaves
   undefined (CC 12–54).
3. **MIDI ONLY: should the echo and spring stay on** for audio coming in? Dubwise has no audio input today, so
   proposed: silent.

## 13.3 The templates (dubwise-schoolhouse)

- **Ableton Live:** eight tracks named as the channels, return A an echo, return B a spring reverb, a high-pass on the
  master. CC 20–27 to the track mutes, 12–19 to the volumes, 28–35 to send A, 36–43 to send B, 44 to the filter, 45–48
  to the echo's time and feedback and the two returns, 53 to a rack that drops the dry signal, notes 0–15 to scene
  launch, 16–47 to the clip grid. Live's MIDI mapping does all of this.
- **MPC:** a project template with the same eight tracks and two sends, and a MIDI Learn map. **Not checked:** how
  much of the MPC's mixer (mutes, sends) can be MIDI-learned. That is the first thing to test on the owner's MPC, and
  it may change this list.
- Lessons: "the same dub, in Ableton" and "the same dub, on the MPC", after lesson 12.

## Not verified

The Elite's chip and controls; anything on a real FM-1, MPC or Live Set. The MIDI list is a paper design.
