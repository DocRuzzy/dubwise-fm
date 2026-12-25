# Dubwise FM

<p>
  <img src="app/docs/img/splash.png" width="240" alt="The boot screen: the SpIllt Beats mark screen-printed on cream paper, DUBWISE, SPILLT BEATS">
  <img src="app/docs/img/screen-playing.png" width="240" alt="The DUB page playing: eight channel strips, the echo and the Big Knob">
</p>

**A reggae and dub mixing desk you play live, as firmware for the M-VAVE FM-1.**

> [!IMPORTANT]
> **Beta: more testers wanted.** Dubwise FM runs on the owner's FM-1, and so far only there. If you have one, install
> it, work through any part of the **[hardware test list](docs/hardware-test-list.md)**
> ([step by step](docs/hardware-test-guide.md), every button press written out: installing and removing it, saving,
> how the keys feel, how it sounds, whether it keeps up) and
> **[send a beta test report](https://github.com/DocRuzzy/dubwise-fm/issues/new?template=beta-report.md)**. One
> section is a real help; the install and saving checks help most. If anything goes wrong,
> [getting back to stock](#install-and-getting-back) takes a few minutes.

In dub, the mixing desk is the instrument. King Tubby, Lee "Scratch" Perry, Scientist and the engineers after them took
a finished riddim and remade it live at the board: dropping instruments out on the one, throwing a snare or a word into
a tape echo until it rang, striking the spring reverb like a drum, and stepping a high-pass filter until the band
evaporated. Dubwise FM puts that desk under your fingers: an eight-channel band (drums, bass, skank, organ, a melodica
or horn lead, and sirens and shouts), each channel with a mute and a throw, feeding a tape echo and a spring you can
kick. A countdown "runway" lands every move on the one.

**You play every bar. Nothing plays itself.** Every drop, throw and sweep is yours. You can record those moves into a
song, recall them as scenes, or save them as versions.

**Plain facts before you install it:**
- **Tested on one FM-1, its author's.** It installs, plays and saves there, and its faults found there have been
  fixed as they came up. Most new features are checked first in the simulator and the browser version, and some of the
  newest haven't been tried on the device yet. Other units and other hands are what it needs next.
- **No Bluetooth MIDI.** The radio is switched off on purpose: its memory went to the echo and the spring. MIDI works
  over USB and the TRS jack.
- **No live audio input yet.** Dubbing a computer's audio through the desk waits on a change to fm1-base
  ([`docs/upstream/`](docs/upstream/)). Today: your own one-shots on channel 8, the eight stems out over USB, and the
  band itself.
- **Not DUB-1.** DUB-1 is a fine dub-techno firmware for the FM-1 that composes as it plays. Dubwise is Kingston
  roots dub, and it plays nothing until you do ([`docs/dub1-comparison-2026-11.md`](docs/dub1-comparison-2026-11.md)).

## What it can do

- **The desk.** Quantised mutes and solos, throws to the echo or the spring (as hard as you hit), drum-and-bass and
  drop-to-wet on one key each, the Big Knob (a stepped high-pass, or pressed, a stepped low-pass), cross-sends, and a
  DESK setting that colours every strip like a 1970s console (MCI) or leaves it clean.
- **Every channel its own filter and EQ.** Hold a channel's key and turn the Big Knob: that channel alone steps
  through the filter while the band plays on. Hold the kick, snare and hats keys and the drums filter as one; press
  the knob and they snap back. Each strip also has a low and high shelf and a mid you sweep: Scientist's EQ moves.
  The song records every click and sweep, and scenes and SAVE keep the whole desk.
- **The effects.** A tape echo with push, freeze, a tape dive, wow and flutter, a 2T and a 3T head, ping-pong and
  width, and a second echo type (a bucket brigade, darker as it gets longer); a two-spring reverb you can crash; a dual
  phaser; tape drive; a snare-keyed spring gate.
- **The band.** Each voice has models to pick from:
  - kick (SINE, FM THUMP, BOOM, 808), rim (CROSS-STICK, SNARE, SYNDRUM, 808) and hats (METAL, NOISE, 808);
  - an FM bass (ROUND, PLUCK, HOLLOW, STEPPERS) with a sub under it;
  - the skank (FM, or plucked strings);
  - the organ (the bubble, or a tonewheel B-3 with a rotary speaker);
  - the lead (FM MELODICA, BRASS, a free REED melodica, HORN, or FM+HORN layered);
  - two sirens (CLASSIC or NJD), one-shots, and a deejay who says sixteen shouts.
- **The sequencer.** Riddims to start from: ONE DROP, ROCKERS, STEPPERS, FLYERS, UK STEPPERS, a neutral FOUR FLOOR,
  and seventy-eight drum and bass lines from the records (REAL ROCK, STALAG, SATTA MASSA, SLENG TENG and the rest).
  Four patterns a channel, step locks, flams and ratchets, chance and trig conditions (1ST, A:B, PRE, FILL), swing,
  all locked to a key and a chord lane if you want.
- **Playing and recording.** Hold a channel's key and press REC to play it on the keys with nothing written. REC
  again records, like a looper. SAVE + REC keeps what you just played along. With the keys on, FX throws what you're
  playing into the echo until the end of the bar, so your hands never leave the instrument.
- **Songs and versions.** Sixteen scenes, a song of up to 512 bars that keeps every move you make inside each bar
  and plays once, loops, or loops the section you're in; four song slots, sound patches and factory kits, Dice (a
  randomiser you fire) and morph between two patches.
- **More sound.** A horn section (more horns under the note you play, in octaves, thirds or sixths from the key), an
  air horn that blasts three times in tempo, a percussion kit on channel 8, a bounce that sums a group of channels
  through one to three generations of tape, and your own sampled instrument on the lead, loaded over USB.
- **Around it.** MIDI clock in and out, MIDI learn, a USB MIDI keyboard, the SMC-Mixer as a hardware desk, ten
  channels of USB audio (the mix plus stems), backup over USB, autosave, and undo.
- **For everyone.** Help cards on every button, a screen reader, reduced motion, big countdown numerals, a SIMPLE
  mode that puts the deeper controls to sleep, and three screen modes (INFO, SPLIT, SHOW).

**Play it in your browser:** https://docruzzy.github.io/dubwise-fm/emu/ (the same firmware code, compiled to
WebAssembly).

**Learn it:** the [manual](https://docruzzy.github.io/dubwise-fm/manual/), the one-page
[cheat sheet](https://docruzzy.github.io/dubwise-fm/cheat/), and the
[Dubwise Schoolhouse](https://docruzzy.github.io/dubwise-schoolhouse/), lessons for first-time owners, with pictures,
sounds and a booklet to print.

A **SpIllt Beats** release, by DocRuzzy.

## Built on the dub greats

Every tool in Dubwise is modelled on a technique the dub engineers used, as documented in interviews, studio histories
and the gear itself. The research, with its sources and where they disagree, is in
[`docs/mastery-guide.md`](docs/mastery-guide.md). Dubwise is inspired by this work. It isn't affiliated with or endorsed
by any of the artists, studios or labels named here.

### The desk as the instrument

| In Dubwise | Inspired by |
|---|---|
| **Quantised mutes, solos and the runway.** Mute keys that land on the next beat, bar or phrase, a fraction early. A countdown shows when the next 8/16/32-bar line arrives. | Tubby mixed live: tracks were "dropped out and brought back as the tape played", and the engineer was compared to a jazz soloist. The "fraction before the beat" timing is from *Sound On Sound*'s dub workshop. |
| **Drum and bass** (black 11, held): everything but the rhythm section drops out. | The earliest name for a dub was "bass and drum". Think of Tubby's drum-and-bass sections against Augustus Pablo's melodica on *King Tubbys Meets Rockers Uptown*. |
| **Drop to wet** (black 5, held): the dry desk drops out, and only the echo and spring keep sounding. | The classic dub breakdown: the band goes, the effects carry the song. |
| **Throws.** Hold a key to send a channel into the echo or spring at full level, before the fader and even when muted. Hit harder for a bigger throw. | The echo throw: a single word, snare or horn stab sent into the delay and left to ring. |
| **Scenes and versions.** 16 recallable desks, each optionally with its own patterns. | Versioning: one riddim becomes a vocal cut, a DJ cut and a dub (Bunny Lee, Coxsone Dodd's rhythm library, Joe Gibbs). |
| **Songs that keep your moves.** Up to 512 bars of mutes, scenes and section markers, plus every throw and knob turn inside each bar. Punch in one control without touching the rest. | The one-take mixing pass, where the dub is the performance. |

### The effects

| In Dubwise | Inspired by |
|---|---|
| **The Big Knob.** A steep, stepped high-pass filter: OFF, then 70, 100, 150, 250, 500 Hz, 1, 2, 3, 5 and 7.5 kHz. It jumps between steps with no smoothing, because the click of each step is the sound. Optional finer 20- and 40-step settings. | King Tubby's "Big Knob": a passive Altec 9069B high-pass filter on the MCI desk he bought from Dynamic Sounds in 1972. Scientist says much of the "phasing" heard on Tubby's records was really this filter. |
| **The tape echo.** Each repeat is darker than the last (filters inside the feedback loop) and saturated like tape. **Push** drives it past self-oscillation, **freeze** holds the loop, and **tape dive** slows the tape so the repeats bend down in pitch. | The Roland RE-201 Space Echo at Perry's Black Ark, and tape-loop echoes: repeats fed back through tape saturation; turning Repeat Rate while it rings makes the pitch glide. |
| **The spring and its crash.** A two-spring reverb you can strike for a thunderclap, even with nothing sent to it. | Tubby physically hit his spring unit. Nick Manasseh confirms striking the spring with a stick. The Black Ark spring was a Grampian. |
| **Cross-sends and feedback.** The echo's return fed into the spring and back. Capped, so it can't run away. | Returns brought back on full channel strips that can send to themselves, the feedback routing *Sound On Sound* and Mad Professor describe as the basic technique. |
| **The dual Bi-Phase.** Two six-stage phasers, alone, cascaded into twelve stages, or swept against each other in stereo. | The Mu-Tron Bi-Phase at the Black Ark, a Perry, Black Ark and On-U signature, on hi-hats, chops and whole mixes. |
| **Ping-pong echo and echo width.** Stereo only on the returns. The bass and kick stay centred and mono. | Mad Professor: "I took dub into the world of stereo". Many 1970s dubs were mono for sound systems and 7-inch singles, and later dub kept stereo mostly in the effect returns. |
| **Tape drive.** The bass or the whole mix pushed into tape saturation. | Daniel Boyle's tape-saturated passes ("slam it really hard") on the bass. |
| **DESK: MCI.** Each strip softly saturates after its fader, so a busy mix thickens the way an overdriven board did. Or set it to CLEAN. | Tubby's MCI board, after the Airwindows console models (MIT). It keeps the fader-before-drive order Airwindows gives for MCI consoles ("which overdrives easily"). |
| **Each channel's own Big Knob and EQ.** Hold a channel's key and turn the Big Knob: only that channel steps through the filter (up: high-pass, down: low-pass). Several keys held move together, the drums as one; press the knob to snap them back. Hold a key and press EDIT for its EQ: blunt low and high shelves and a mid you sweep. | Tubby filtering one instrument "into a faint squeal, then gone" while the riddim held, and Scientist's EQ sweeps: "sometimes you can hear the frequency changin'". The mastery guide's drill: the stepped filter on the drum bus, and "3-band shelving or peaking plus one stepped HPF per channel". |
| **The Big Knob as a low-pass.** Press the knob: the same steps, now taking the top off instead. | The Altec 9068B, the 9069B's stepped low-pass sibling: the pair sold together. |
| **The 3T head and the BBD.** A third playback head at three times the delay, and a bucket-brigade echo type that darkens as the delay gets longer. | The RE-201's three heads (1 : 2 : 3), and the bucket-brigade delays that came after tape. |
| **Snare-keyed spring gate.** Every snare opens the spring briefly, so a long reverb is chopped into a rhythmic tail. | Gates on reverb returns, as at Mad Professor's Ariwa studio (DS201 gates) and in *Sound On Sound*'s "skatter" gate. |

### The band and the sound system

| In Dubwise | Inspired by |
|---|---|
| **Riddims:** ONE DROP, ROCKERS, STEPPERS, FLYERS and UK STEPPERS, and the drum and bass lines of seventy-eight records, to start from and then edit step by step. | One drop's kick and rim on beat 3 alone. Rockers from Channel One around 1976, with Sly Dunbar's double rimshot. Steppers' kick on every beat, Channel One onwards and the UK sound-system standard after Jah Shaka. The flying cymbal: Santa Davis, 1974, named by Bunny Lee. |
| **FM voices:** a staccato bass that leaves beat 1 empty, a tight rim, a choked hi-hat, the skank chop on 2 and 4, the organ bubble, and melodica and brass. | The Kingston session conventions, like the skank as "the piston of a steam engine", and Augustus Pablo's melodica. |
| **The B-3 and its rotary speaker**, beside the FM bubble: drawbars, percussion, chorus-vibrato, a Leslie slow, fast and braking. | The organ bubble of the Kingston sessions, played on Hammonds. Built on setBfree (GPL). |
| **The free-reed melodica and the HORN**, fitted to recordings: the reed's buzz from melodica takes, the horn's bell and breath from trumpet and saxophone takes. HORN can be layered with the FM BRASS. | Augustus Pablo's melodica, and the horn sections of the Kingston studios. The fitting tools and their sources are in `tools/melodica/` and `tools/brass/`. |
| **Sirens and one-shots** (BIM, HORN, LASER), thrown into the echo like a word. Hold HOME to play a one-shot backwards. The NJD shape: the sound-system siren box's rise and fall. A deejay voice (LPC, like a speak-and-spell) says shouts on black 8. | Jah Shaka's siren, and the NJD box of the UK sound systems. Tubby's test tones on deep echo. Vocal snippets thrown into the delay. The deejays who toasted over Tubby's versions. Adrian Sherwood turning the reel over to mix backwards. |
| **Rewind** (HOME + PLAY): the record dragged back, a beat's silence, then from the top. | Sound-system rewind culture: "pull up, selecta, come again". |
| **A mono low end, each channel panned above it.** Below about 150 Hz everything stays in the middle; above it, each channel has a pan (hold its key, turn ALGORITHM). | Tubby's sound system amplified bass and treble separately, and sound systems want the bass solid and centred. The stereo dub records place their instruments, and Mad Professor took dub "into the world of stereo". |
| **Guard tiers: Studio, Four-track, Seven-inch.** When the processor is busy, Dubwise steps down rather than drop out. | The cheap and cast-off four-track systems the greats worked on, and the seven-inch single. |

There's also a demo, **RIGHTEOUS DUB**: an original 41-bar riddim and dub in the 1970s Kingston manner, with the
engineer's moves built in, that tours every voice, model and effect (SETUP → DEMO SONG). The manual ends with a few hidden things for those who read to the end.

## Built on open work

Dubwise stands on other people's open code and published research. Every source is credited in
[`CREDITS.md`](CREDITS.md) and in the file that uses it:

- **The platform:** fm1-base (Charles Vestal) and felucca-bsp (Leo Kuroshita / Hügelton Instruments), MPL-2.0.
- **Voices:** Mutable Instruments Plaits' drums (Émilie Gillet, MIT) for the 808s; setBfree (GPL) for the B-3 and
  its Leslie; the STK (Perry Cook and Gary Scavone) for the plucked skank; Puranik and Scavone's free-reed paper
  (DAFx-23) for the REED; SPELLBOX's LPC speech chip (with espeak-ng's phonemes) for the deejay.
- **Effects:** Airwindows' consoles (Chris Johnson, MIT) for DESK MCI; Holters and Parker (DAFx 2018) and chowdsp for
  the BBD; Bilbao and Parker (EURASIP 2011) and Surge XT's spring (Jatin Chowdhury) for the spring's chirp and shake.
- **Other FM-1 firmwares** (Felucca, DUB-1, X0X and those on fm1-emu): ideas, and where their GPL code is adapted, credit.
- **Recordings** from Freesound (CC0 and CC BY) for fitting the melodica and the horns. Only measured numbers go into the
  firmware, never the audio.

## Install and getting back

- **Install:** download the newest `dubwise-X.Y.Z.fwsc` from
  [Releases](https://github.com/DocRuzzy/dubwise-fm/releases) (betas are marked pre-release) and install it with the
  [install page](https://docruzzy.github.io/dubwise-fm/install/) or the [Firmware Hub](https://thefirmwarehub.com)'s
  web installer, or `python3 base/tools/fm1_install.py dubwise-X.Y.Z.fwsc`. (A local `./build.sh` writes
  `app/build/dubwise.fwsc` instead.) The boot splash shows the SpIllt Beats mark, and the FM-1 appears on the computer as
  DUBWISE FM-1.
- **Leave it:** install any other firmware (M-VAVE's V15, or another from the hub) over Dubwise. The package carries
  the update loader, so nothing extra is needed.
- **If an install fails:** plug the FM-1 straight into the computer (no USB hub), restore the stock firmware with the
  web installer or M-VAVE's FM1 Open, then install again.

## Status

**Beta, running on the owner's FM-1: [more testers wanted](docs/hardware-test-list.md).** The roadmap is built
through block 12 (the desk and sequencer, the signature tone, colour and leads, the session, sound design, the FM-1
survey's borrowings, the riddims from the records, recording and the screen, and what the device has shown since) and
checked by 116 host-simulator scenarios with audio analysis. Version 1.0 is the release to the Firmware Hub. The device package
builds and passes fm1-base's install simulation. The live USB-audio input waits on a proposed fm1-base change
([`docs/upstream/`](docs/upstream/)). See [`docs/roadmap.md`](docs/roadmap.md), the manual in
[`app/docs/MANUAL.md`](app/docs/MANUAL.md), and the release checklist in
[`docs/release-checklist.md`](docs/release-checklist.md).

## Layout
| Path | What |
|---|---|
| `app/` | The firmware (started from fm1-base's template) |
| `base/` | [fm1-base](https://github.com/charlesvestal/fm1-base) as a pinned submodule (MPL-2.0), with [felucca-bsp](https://github.com/hugelton/felucca-bsp) inside |
| `docs/` | Design principles, roadmap, interface spec, prior-art notes, the dub mastery guide, reviews |
| `tools/` | Generators (the one-shots, the B-3's and horn's tables) and the fitting tools (melodica, brass) |
| `CLAUDE.md` | Rules and context for AI-assisted development |

## Build
```
git clone --recursive https://github.com/DocRuzzy/dubwise-fm
tests/run_tests.sh        # host simulator + scenario tests (any Linux/macOS with a C compiler and Python 3 + Pillow)
./build.sh --web          # browser emulator (emscripten 6.0.10): serve app/build/emu/ over HTTP
./build.sh                # device package app/build/dubwise.fwsc (JieLi Linux x86-64 toolchain + AC79 SDK files; see base/README.md)
python3 base/tools/fm1_install.py app/build/dubwise.fwsc
```
On Windows, use WSL2: the JieLi toolchain is Linux x86-64 only. Releases are built and signed on GitHub from a
`vX.Y` tag (`.github/workflows/release.yml`). The browser version publishes from `main` (`pages.yml`).

Installing custom firmware is at your own risk. The web installer and M-VAVE's updater can restore the stock firmware.

## Licence
GPL-3.0-only (see `LICENSE`). Files derived from fm1-base's template keep their MPL-2.0 headers, and fm1-base and
felucca-bsp are MPL-2.0. See `CREDITS.md`.

M-VAVE and FM-1 are trademarks of their owners. Dubwise FM is not affiliated with M-VAVE, Hügelton Instruments or the
fm1-base project. Artists, studios and labels are named to credit their techniques, not to claim any connection.
