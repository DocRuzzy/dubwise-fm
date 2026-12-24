# Hardware results: the owner's FM-1 (from 2026-12-24)

The first readings of Dubwise on a real FM-1 (roadmap 9.H1), with v0.4.2, taken from the PERF page by the owner while
working through `hardware-test-guide.md`. Clock 360 MHz throughout.

**Read TOTAL as half.** v0.4.2's PERF page summed TOTAL twice (its drawing loop runs in two bands, and the sum sat
inside it); v0.4.3 fixes it (`perfpage.txt`). Halved, every TOTAL below sits just under its PEAK, as an average must.
The guard was never affected: it uses the engine's own sum, which is why it rightly stayed on STUDIO at a displayed
130 %. The same loop made PEAK's window about 1 s instead of 2 s.

## Stability and CPU

| Case | TOTAL shown (true ≈ half) | PEAK | DROPOUTS (count after) | TIER | Notes |
| --- | --- | --- | --- | --- | --- |
| A. New project, playing | 60–86 % (30–43) | 48–51 % | 4 | STUDIO | Steady at 4 while playing: from switch-on and the load |
| B. Demo song | up to 127 % (≈63) | 70–80 % | 6 | STUDIO | +2 from loading the demo twice; none while it played |
| UK STEPPERS, loaded | 85–95 % (43–48) | 57 % | 11 | STUDIO | +5 on the load, then steady |
| C. UK STEPPERS, every effect on | 109 % (≈55) | 66 % | 32 | STUDIO | +21 while setting the effects up; none while it played |
| D. Heavy scene | 130 % (≈65) | 75–80 %; 90 % with siren B held | 54 | STUDIO | +22 while it was set up; **steady while it played untouched** (the owner) |

**Parts, as % of the block (the page's averages, read by eye):**

| Part | Estimate (simulator ×80, new project) | New project | UK STEPPERS, effects on | Heavy scene |
| --- | --- | --- | --- | --- |
| Spring | 28 | 16.5 | 16.9 | — |
| Out | 4 | 8.0 | 13.4 | 14.5 |
| Echo | 0.4 | ~0.2 | 6.6 | — |
| Kick | 6.9 | ~0.2 | 3.4 | — |
| Organ | 0.6 | 0.4, jumps to 5–6 | — | — |
| Bass | 0.2 | 0.2–2.7 | — | — |

## What this shows so far

- **Steady playing holds.** PEAK stays under 100 % in every case and the light cases play without dropouts.
- **Every dropout came from a change, none from steady playing,** even on the heavy scene with every effect on: switch-on and a new project (4),
  loading the demo (+1 each), UK STEPPERS (+5), turning the effects on one click at a time (+21). That is roadmap 9.H5's
  question, answered: bulk changes need spreading over blocks. It is the first fix to make.
- **The guard never stepped down,** and by its own measure (the true average, about 65 % at most) it shouldn't have:
  its line is 75 %. But PEAK reached 75–90 % on the heavy scene, so an average-based guard can miss single heavy
  blocks. 9.H6 (a quieter step before a tier drop) and the guard's input (the peak, or the dropout count) are now
  decisions with data behind them.
- **The ×80 rule doesn't hold per part.** The spring costs less than estimated, the output stage (the speaker's BASS+
  shaping, and the phaser and drive when on the mix) about twice as much. 9.H2 replaces the estimate with these.
- **The second core (9.H2).** The spring and echo together are 17–24 % of the block on the busy cases. Moving them to
  the second core would bring the heavy scene's peak from 75–90 % to roughly 55–70 %.

## Other findings

- The knobs don't press down: the manual's "press the Big Knob" is the SEL button (fixed in the docs and the help card).
- HOME doesn't close a SOUND view: the knobs stay on the sound (the guide now says how to get back).
- The demo's melody (the lead: melodica, then the horns) is too loud: in the simulator it peaks 5–10 dB above the bass,
  the horns loudest.
- Black 2 and 3 act only on what's in the echo; the cheat sheet's order lets it empty first.
