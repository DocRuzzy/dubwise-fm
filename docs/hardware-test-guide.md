# Dubwise FM: the hardware test, step by step

**For v0.4.2, 2026-12-24.** This is the hardware test list (`hardware-test-list.md`) with the button presses written
out. Work through it with the FM-1 in front of you, tick the boxes, and write readings in the tables. Nothing here has
run on an FM-1 before, so anything odd is worth a note.

**To report:** open an issue with the "Beta test report" form
(https://github.com/DocRuzzy/dubwise-fm/issues/new?template=beta-report.md). One finding an issue is easiest to act on.
Any section helps; **Install and remove** and **Saving** help most.

---

## 0. Finding your way around

### The names used here

| In this guide | On the FM-1 |
| --- | --- |
| **White 1 … White 16** | The white keys, counted from the left. Whites 1–8 mute channels 1–8; whites 9–16 throw them. |
| **Black 1 … Black 11** | The black keys, counted from the left. |
| **The channels** | 1 KICK, 2 SNR (snare/rim), 3 HAT, 4 BASS, 5 SKNK (skank), 6 ORGN (organ), 7 LEAD (melodica or horns), 8 VOX (sirens) |
| **SETUP** | The SETUP page: press the **GLO** button. |
| **The Big Knob** | The **SELECT** knob. The knobs don't press down: what the manual once called "pressing the Big Knob" is the **SEL** button. |
| **KNOB 1–4** | The four knobs under the screen, left to right. |
| **ALGORITHM, PRESET** | The two knobs with those names. |
| **HOME, GLO, SEQ, ARP, EDIT, FX, REC, PLAY, SAVE, SEL, OCT−, OCT+, ENV** | The buttons with those names. |
| **Tap** | Press and let go. **Hold** means keep it down while you do the next thing. |
| **Turn a knob one click** | One detent. "Up" is clockwise. |

### Pages, and getting back

- **The DUB page** is the main page: eight channel strips, the echo, the Big Knob. **HOME** brings you back to it from
  any other page. (On the DUB page, HOME goes to ARRANGE; press HOME again to come back.)
- **SETUP (GLO):** a list of settings. **KNOB 1** moves through the list; **KNOB 2** changes the item you're on (or
  opens it). The selected item is highlighted. **The list wraps around:** from the top (CYCLE), turning KNOB 1 *left*
  reaches the bottom items in a few clicks. In order from the bottom: NEW PROJECT, UK STEPPERS, DEMO SONG, LOAD KIT,
  LOAD SLOT, SAVE TO SLOT. Always check the name on the screen rather than counting clicks.
- **The PERF page (performance):** GLO, then turn KNOB 1 until **PERFORMANCE** is selected, then turn KNOB 2 one click.
  HOME leaves it. **While the PERF page is open, the keys don't mute or throw.** Set up what you want to measure on
  the DUB page first, then open PERF to read it. The music keeps playing.
- **The FX page:** press **FX**. Each further press of FX goes to the next bank; its name is at the top:
  ECHO, SPRING, CROSS, TAPE, PHASER, DRIVE, GATE, WIDTH, BI-PHASE, ECHO TYPE. KNOB 1–4 change what the bottom line
  shows. HOME leaves it.
- **A sound (the SOUND view):** turn **ALGORITHM** to move the focus (a line under a strip) to a channel, then press
  **EDIT**. PRESET steps through that channel's patches.
  **On v0.4.2, HOME doesn't close it** (from v0.4.3 it does): the DUB page comes back, but KNOB 1–4 stay on the sound (the bottom line shows its
  names, such as DRAWBAR · LENGTH · CLICK · DETUNE, instead of TIME · FB · ECHO · SPRG). To get the echo knobs back:
  hold any **White 1–8**, press **EDIT**, let go of the white key, then press **EDIT** once more. (EDIT alone steps
  through every bank of the sound before it gets back.)
- **Help:** hold any button for a second on its own: its help card shows. The next press puts the page back.
- **"Asks twice":** loading the demo, UK STEPPERS or a slot over unsaved changes, and NEW PROJECT, show AGAIN TO
  CONFIRM. Do the same thing again within 3 seconds.
- **Undo:** HOME + REC (hold HOME, tap REC).

### Starting points you'll need

**A new project** (a clean start: the ONE DROP riddim, everything else empty):
1. Stop if playing (PLAY).
2. Press **GLO**.
3. Turn **KNOB 1** left until **NEW PROJECT** is selected.
4. Turn **KNOB 2** one click. If the screen says AGAIN TO CONFIRM, turn it one more click.
5. Press **HOME**, then **PLAY**. ONE DROP plays: kick and rim on beat 3, the bass, the skank on 2 and 4.

**The demo song** (RIGHTEOUS DUB, 2 min 17 s, uses almost every sound and effect):
1. Stop if playing.
2. **GLO**, turn **KNOB 1** left until **DEMO SONG** is selected.
3. Turn **KNOB 2** one click (a second click if it asks again).
4. **HOME**, then **PLAY**. The song plays once and stops by itself; the screen names each section as it comes.

**UK STEPPERS** (140 BPM, the busiest riddim):
1. Stop if playing.
2. **GLO**, turn **KNOB 1** left until **UK STEPPERS** is selected.
3. Turn **KNOB 2** one click (a second if it asks again).
4. **HOME**, then **PLAY**.

The demo and UK STEPPERS replace the current patterns and sounds. Until you SAVE, switching off brings your last save
back.

---

## About you and your FM-1

| | |
| --- | --- |
| Tester | |
| Date | |
| Firmware (the release, e.g. dubwise-0.4.2) | |
| Flash chip (JEDEC id, from step 1.3): 856014 or B36014 | |
| Firmware you came from | |
| Listening on: speaker / headphones / line out into … | |

**With every finding, note:** what you did (from one of the starting points above), what happened, what you expected,
how you were listening, whether it happens every time, and a phone recording or photo if it's a sound or the screen.

If the sound drops out, clicks or freezes: open the PERF page straight away (GLO, KNOB 1 to PERFORMANCE, KNOB 2) and
write down what it shows.

---

## 1. Install and remove

Do these first. They make sure nobody gets stuck. Start from an FM-1 on M-VAVE's V15. Plug the FM-1 straight into the
computer (no USB hub) and use Chrome or Edge.

1. - [ ] **Install.** Open https://docruzzy.github.io/dubwise-fm/install/, press **Install**, allow MIDI when the
   browser asks, and don't unplug until it's done. (Or download `dubwise-0.4.2.fwsc` from the release page and use the
   Firmware Hub's installer, or, from a checkout of the repo, `python3 base/tools/fm1_install.py dubwise-0.4.2.fwsc`.)
   After the restart the boot splash shows the SpIllt Beats mark, then the DUB page.
2. - [ ] **The name.** On the computer, the FM-1 now shows up as **DUBWISE FM-1** (as a MIDI device and as an audio
   device).
3. - [ ] **The identity and the flash chip** (needs a checkout of the repo and Python): run
   `python3 base/tools/fm1_install.py --info`. It should report `FM-1_382…`. Write down the JEDEC id it prints:
   `856014` (the older Puya chip) or `B36014` (the newer UC25HQ80). We'd like reports from both.
4. - [ ] **Leave it.** Install V15 (or another firmware) over Dubwise with its installer. It installs and starts.
5. - [ ] **Come back from another firmware.** From a Felucca one, then from SLOOP, LOOM-8 or X0X: install Dubwise,
   then remove it again. Note any firmware that refuses.
6. - [ ] **The recovery path.** If an install fails: plug straight into the computer (no hub), restore stock with the
   web installer or M-VAVE's FM1 Open, then install again. Were the README's steps enough?

Notes:

---

## 2. Stability and CPU

Every CPU figure we have is a simulator estimate. Your readings replace them.

**Reading the PERF page.** (On v0.4.2, TOTAL reads double: halve it. v0.4.3 fixes it.) It lists what each part of
the sound costs, then:
- **TOTAL:** the average load, as a % of what the FM-1 can do.
- **PEAK:** the heaviest moment in the last 2 seconds.
- **DROPOUTS:** how many times the sound missed its deadline since switch-on. It only counts up, so note it before
  and after each test. If it goes up, something dropped out.
- **CLOCK:** the chip's speed in MHz.
- **TIER:** STUDIO (everything), FOUR-TRACK or SEVEN-INCH (the FM-1 simplified the sound because it was working too
  hard).
- **STACK M · I** (bottom right): bytes of two memory areas never used since switch-on. Amber under 512, red under 256.
  Red is worth reporting.

**For each case:** set it up, let it play a minute, then open the PERF page (**GLO**, **KNOB 1** to **PERFORMANCE**,
**KNOB 2** one click), wait a few seconds and copy the row. **HOME** to go back.

| Case | TOTAL | PEAK | DROPOUTS (before → after) | TIER | CLOCK | STACK M · I | Notes |
| --- | --- | --- | --- | --- | --- | --- | --- |
| A. New project, playing | | | | | | | |
| B. Demo song, start to end | | | | | | | |
| C. UK STEPPERS, every effect on | | | | | | | |
| D. The heavy scene | | | | | | | |
| E. Bulk changes while playing | | | | | | | |

**A. A new project, playing.** Follow "A new project" in section 0, let it play a minute, read PERF.

**B. The demo song.** Load and play the demo (section 0). Open the PERF page straight after PLAY and leave it open: the
song keeps playing. Watch PEAK through the whole song and write down the highest you see, and the TIER if it changes.

**C. UK STEPPERS with every effect on.**
1. Load UK STEPPERS and press PLAY (section 0).
2. Press **FX** until the top says **PHASER**: turn **KNOB 1** right until it says **MIX**.
3. Press **FX** (now **DRIVE**): turn **KNOB 1** right until it says **MIX**.
4. Press **FX** (now **GATE**): turn **KNOB 1** right one click to turn the **SPRING GATE** on.
5. Press **FX** until the top says **ECHO TYPE**: turn **KNOB 1** to **BBD**.
6. Press **FX** until the top says **CROSS**: turn **KNOB 1** (ECHO>SPR) and **KNOB 2** (SPR>ECHO) about halfway up.
7. **HOME**. Check the bottom line reads **TIME · FB · ECHO · SPRG**. If it shows a sound's names instead (say DRAWBAR
   · LENGTH · CLICK · DETUNE), a SOUND view is still open: hold any **White 1–8**, press **EDIT**, let go, press
   **EDIT** again. Then turn **KNOB 3** (echo return) and **KNOB 4** (spring return) well up.
8. Let it play a minute, then read PERF.

**D. The heavy scene.** Continue from C, still playing:
1. **Organ to the B-3:** turn **ALGORITHM** until the line is under **ORGN**, press **EDIT**, then turn **PRESET**
   until the footer says **B3 PERC**. On this first page (MAIN), turn **KNOB 3 (ROTARY)** to **FAST**. Close the view: hold **White 6**, press **EDIT**, let go, press **EDIT**
   again (the bottom line is back to TIME · FB · ECHO · SPRG).
2. **The desk to MCI:** **GLO**, turn **KNOB 1** to **DESK**, turn **KNOB 2** to **MCI**. **HOME**.
3. **EQ on every channel:** hold **White 1** and press **EDIT** (the STRIP opens: LO, MID, FREQ, HI). Let go of
   White 1. Turn **KNOB 1 (LO)** up a few clicks, **KNOB 2 (MID)** up a few, **KNOB 4 (HI)** down a few. Turn
   **ALGORITHM** one click to go to the next channel's STRIP and do the same, through all eight. Then press **EDIT** once: the knobs are back on the echo.
4. **Pan:** hold **Whites 1, 3, 5 and 7** and turn **ALGORITHM** left a few clicks. Then hold **Whites 2, 4, 6 and 8**
   and turn it right a few clicks. (A small amber tick at each strip's foot shows its pan.)
5. **Two throws latched on:** tap **White 10** twice quickly (the snare's throw stays on), then **White 13** twice
   quickly (the skank's).
6. Let it play a minute, then read PERF.
7. **Sirens on top:** go back (**HOME**), hold **Black 7** (siren B) for 10 seconds while listening for clicks, then
   open PERF at once and read PEAK. (The PERF page doesn't take keys, so the siren can't be held while it's open.)
8. To stop the latched throws: tap **White 10** and **White 13** once each.

**E. Bulk changes while playing** (these load a lot at once, where a dropout is most likely). Note DROPOUTS on the
PERF page first, then on the DUB page while playing:
1. **A scene recall:** press **HOME** (ARRANGE page). Hold **SAVE** and tap **White 1** (stores scene 1). Press
   **HOME** (DUB page), mute two channels (tap **White 3**, **White 5**). **HOME** again (ARRANGE): hold **SAVE**, tap
   **White 2** (scene 2). Now tap **White 1**, wait for it to land, tap **White 2**, and so on, five or six times.
2. **A Dice roll:** hold **HOME** and tap **EDIT** (the focused channel gets a new random sound). Do it five times.
   Undo the rolls afterwards with HOME + REC if you like.
3. **A kit:** stop first (kits load while stopped): **GLO**, **KNOB 1** to **LOAD KIT**, **KNOB 2** picks a kit,
   press **SAVE** (twice if it asks), then **HOME**, **PLAY**.
4. Open PERF. Did DROPOUTS go up? Did you hear a click at any of these moments?

**Then:**

- [ ] **A 30-minute session**, playing and stopped, with no clicks or dropouts (DROPOUTS still the same at the end).
- [ ] **The guard:** did the TIER ever change by itself? If so, what was playing, and did you hear it change?
- [ ] **The push can't run away:** turn **KNOB 2 (FB)** all the way up (the bottom line shows INF). Throw the snare
  (hold **White 10** for a bar), and as you let go, hold **Black 3** firmly for 20 seconds. It should ring and
  saturate but never blow up or go silent. Let go, turn KNOB 2 back down.
- [ ] **Silence after stopping:** stop (PLAY), wait for the echo and spring to die away. Real silence: no hiss, hum or
  thump. (Tapping PLAY twice quickly, within 0.4 s, cuts the tails at once.)
- [ ] **The screen keeps up:** while playing, the knobs and the cycle bar in the header never lag the sound.

Notes:

---

## 3. The panel

Start each from **a new project, playing**. The simulator can't tell us how the keys feel.

**The black keys 2 and 3 only work on what's already in the echo.** By default nothing goes in until you throw, and the
repeats die within about a second. So for those two tests, turn **KNOB 2 (FB)** up first (towards 5 s on the bottom
line), and press them while the repeats are still ringing.

- [ ] **Throws feel immediate.** Tap **White 10** (the snare's throw) as the snare hits on beat 3: the throw catches
  that hit, not the next. Try **White 9** (kick) and **White 12** (bass) too.
- [ ] **Even velocity across the throw keys** (THROW VELOCITY is on by default). Hit **White 9**, **12** and **16**
  equally hard: about the same size of throw from each. Note any key that seems hotter or colder.
- [ ] **The top-row throws (Whites 13–16) have velocity only, no pressure.** A throw there is still usable.
- [ ] **Black 1 with a throw:** hold **White 10**, then press **Black 1** lightly: a little spring is added to the
  throw. Lean in on Black 1: all of it. (Black 1 on its own crashes the spring.)
- [ ] **Black 2, the freeze:** KNOB 2 up. Hold **White 10** for a bar so the snare's repeats are ringing. Just after a
  snare hit, press and hold **Black 2**, then let go of White 10: the repeat keeps looping, unchanged, until you let go
  of Black 2.
- [ ] **Black 3, the push:** KNOB 2 up. Throw the snare (hold **White 10** for a bar), let go, and straight away hold
  **Black 3**. A light touch only just tips it over (it builds slowly); lean in hard and it swells and screams; ease
  off and it settles.
- [ ] **Black 4, the tape dive:** with repeats ringing, hold **Black 4**: a light touch sags the pitch, leaning in
  dives deep; let go and it comes back up.
- [ ] **Black 5, drop to wet:** with repeats ringing, hold **Black 5** lightly: part of the band drops out; lean in:
  all of it, only the echo and spring left; let go: the band is back.
- [ ] **Blacks 6 and 7, the sirens:** hold one and lean in: the pitch rises smoothly, up to an octave, with no steps.
- [ ] **How far a light touch reaches** on Blacks 1 and 3–7. A plain tap is about half the move. Too little, or right?
- [ ] **Mutes land on the line:** tap **OCT+** until the header's Q shows **CYCLE**. Tap **White 4** (bass) any time:
  it blinks and waits. In the cycle's last 4 bars the header turns amber and a big number counts down 4, 3, 2, 1; the bass drops on the one. Tap OCT− back
  to **1** (bar) afterwards.
- [ ] **SEL and the Big Knob:** turn the **Big Knob** up a few clicks, then press **SEL**: it switches between
  high-pass and low-pass (the screen says which). Hold **White 4**, turn the Big Knob a few clicks, then press **SEL**:
  the bass's own filter goes OFF at once.
- [ ] **The Big Knob's steps** click evenly, and none is skipped when you turn it fast.
- [ ] **The lights:** the knob colours and key lights match the manual, and read clearly in daylight and in the dark.
- [ ] **The screen:** readable at arm's length. Hold **White 4** and turn **KNOB 2** a few clicks: the bass's strip
  name turns amber and underlined (its filter is in). Turn it back. Nothing flickers or tears.
- [ ] **The knob caps** (Adafruit 5542, 6 mm shaft) fit, and their colours match the labels on the screen.
- [ ] **The battery:** the header's battery reading, and BATTERY LOW, come at a sensible point.

Notes:

---

## 4. Saving

A lost save is the worst bug an instrument can have. Switch off and on often while testing.

- [ ] **SAVE, then off and on.** Change things: the tempo (hold **HOME**, turn the **Big Knob**), mute a channel, turn
  KNOB 1–4, set a channel's EQ (section 2D step 3) and pan. Press **SAVE**. Switch off and on: all of it is back.
- [ ] **Autosave.** Change something, stop, and leave the FM-1 alone for a few seconds: **SAVE's light goes out**.
  Switch off and on: the change is there.
- [ ] **Switching off while playing** (or pulling the USB power) never damages the last save.
- [ ] **Song slots** (stopped only): **GLO**, **KNOB 1** to **SAVE TO SLOT**, **KNOB 2** picks slot 1–4, press **SAVE**.
  Do this for all four with something different in each. Then **LOAD SLOT**: **KNOB 2** picks, **SAVE** loads. Each
  comes back as it was. (LOAD SLOT works only while stopped: check it refuses while playing.)
- [ ] **Backup and restore over USB** (needs a checkout of the repo, Python and `pip install mido python-rtmidi`):
  `python3 base/tools/fm1_backup.py backup mine.dwb`; change things; `python3 base/tools/fm1_backup.py restore mine.dwb`
  (confirm on the FM-1 with SEL, stopped). It's as it was.
- [ ] **An old save** (only if you ran v0.3 before): a project saved by v0.3 loads after updating, with the EQ flat and
  everything else as it was.
- [ ] **A patch** (stopped): **ALGORITHM** to BASS, **EDIT**, change a few knobs. Hold **SAVE** and turn **PRESET**:
  it's kept as BASS 01. To rename: with it showing, hold **SAVE**, turn **KNOB 1** to move along the name and **KNOB
  2** to change the letter, let go of SAVE. Switch off and on: name and sound are kept.
- [ ] **Your own one-shots** (needs the repo and Python): `python3 tools/dubwise_slots.py shots put a.wav b.wav c.wav`
  (1.5 s of audio in all). They play on **Blacks 8, 9, 10**. `shots factory` puts BIM, HORN and LASER back.
- [ ] **NEW PROJECT** (section 0) gives a clean start and keeps your SETUP choices and the four slots.

Notes:

---

## 5. Connections

- [ ] **OUTPUT AUTO.** **GLO**, **KNOB 1** to **OUTPUT**: the row shows AUTO and what it's using. Nothing in the
  headphone jack: SPEAKER (BASS+). Plug headphones in: it switches to the plain LINE. Unplug: back to BASS+.
- [ ] **The low end stays mono** on headphones with channels panned hard (section 2D step 4): the kick and bass stay in
  the middle.
- [ ] **No hum, hiss or thump** at the line out, on USB power and on battery.
- [ ] **USB audio recording.** On the computer, choose **DUBWISE FM-1** as the input and record: channels 1–2 are the
  mix. **GLO**, **USB STEMS** (KNOB 1) set to **CHANNELS** (KNOB 2): channels 3–10 are each channel on its own track,
  in time, no dropouts.
- [ ] **Playing the computer's audio through the FM-1:** choose **DUBWISE FM-1** as the computer's output. Clean? How
  much delay?
- [ ] **MIDI CLOCK IN:** **GLO**, **MIDI CLOCK** set to **IN**. Start a DAW or drum machine sending clock over USB:
  Dubwise starts, stops and follows the tempo; the bars stay in step for 10 minutes.
- [ ] **MIDI CLOCK OUT:** set **MIDI CLOCK** to **OUT**: another device follows Dubwise.
- [ ] **MIDI LEARN:** **GLO**, **MIDI LEARN**, turn **KNOB 2** up, move a Dubwise control (say KNOB 2 on the DUB page),
  then your controller's knob: the controller now moves it. Try a knob, a fader and a pad.
- [ ] **A USB keyboard into the FM-1:** **GLO**, **USB PORT** to **KEYBOARD**, then plug a USB-MIDI keyboard into the
  FM-1's own USB port through a powered hub (the FM-1 gives the port no power). It plays the bass. Set it back to
  COMPUTER after (no computer connection while it's on KEYBOARD).
- [ ] **The SMC-Mixer as the desk** (if you have one): as above, with the mixer in its DAW mode. The screen says
  SMC-MIXER: THE DESK; its eight strips move Dubwise's.

(The live input, your computer's audio on channel 8, isn't in this release.)

Notes:

---

## 6. Listening

These sounds were set on studio monitors from the simulator. Judge them on the FM-1's speaker and on headphones.

| What | How to hear it | Listen for | Your verdict |
| --- | --- | --- | --- |
| The demo song | Section 0 | Vox and sirens not too loud; the horns punchy and horn-like | |
| The horns | ALGORITHM to LEAD, EDIT, EDIT again (the raw settings): turn INST to HORN, then FM+HORN; play the keys | A tongued attack and a brassy blare, not a synth pad | |
| A hat throw | Mute the hats (White 3), hold White 11 | Audible in the echo? Gritty or clean? | |
| A hat throw with the spring | Hold White 11, lean on Black 1 | Should hats go to the spring by default? | |
| The bass, SUB and DRIVE up | ALGORITHM to BASS, EDIT twice (raw settings), find SUB and DRIVE, turn up | The sub clean under the drive | |
| The seven kits | GLO, LOAD KIT, each in turn (stopped), then PLAY | Each like its room; levels even between kits | |
| The organ: BUBBLE and B-3, the Leslie | ALGORITHM to ORGN, EDIT, PRESET to B3 SOFT or B3 PERC; KNOB 3 ROTARY SLOW / FAST | The registrations and the Leslie's speed | |
| Dice rolls | HOME + EDIT, a few times on different channels | Rolls stay musical; none silent, painful or too loud | |
| The sirens | Hold Black 6, Black 7; VOX's SOUND view, SHAPE: CLASSIC or NJD | Level against the band; the lean's octave | |
| The deejay voice | VOX's SOUND view, EDIT again: SAY to a shout; then Black 8 | Intelligible enough; its level in the echo | |
| The spring | Black 1 (crash); hold White 13 (the skank's throw) | Long and splashy, not crushed or metallic | |
| The echo, TAPE and BBD | FX to ECHO TYPE; TAPE bank WOW up | Warm repeats; the wow subtle | |
| Big Knob RESONANCE | GLO, BIG KNOB RESONANCE: LOW, HIGH; turn the Big Knob | The steps ring musically, not painfully | |
| Channel EQ and pan | Section 2D steps 3–4 | The MID sweep (KNOB 3) smooth; the shelves useful | |
| DESK: MCI against CLEAN | GLO, DESK | MCI thickens loud channels without mud | |
| The speaker, OUTPUT BASS+ | No headphones; UK STEPPERS | Bass present without the speaker rattling | |

Notes:

---

## 7. Playing it

The tests prove each feature works. Only people can say whether it's playable. The most useful report is from someone
who has never seen Dubwise.

- [ ] **The first ten minutes:** a first-timer follows the quick start at the top of the manual (or the cheat sheet)
  with no other help. Where do they get stuck? What do they try first?
- [ ] **The runway:** with Q on CYCLE (section 3), can a first-timer drop the bass exactly on the one, from the
  countdown alone, without counting?
- [ ] **Drill C1** (mutes on the line) and **C4 drills 1–2** (the echo pushed to the edge and back) from the mastery
  guide (`docs/mastery-guide.md`).
- [ ] **A 15-minute dub** of the demo or UK STEPPERS: what did you reach for that wasn't there, or was too deep in
  the menus?
- [ ] **The help cards** (hold any button a second) **and the cheat sheet:** enough to find a feature without the full
  manual?
- [ ] **Too much?** Would a SIMPLE setting help: mutes, throws, four knobs and the Big Knob, everything else asleep?
- [ ] **Beyond reggae:** would a neutral template (four-on-the-floor with chord stabs) make you use it more?
- [ ] **Reading a value while turning:** would a large readout of the value, fading after a second, help?
- [ ] **Accessibility:** GLO, REDUCED MOTION; and the screen reader (the FM-1 Screen Reader page) if you use one.

Notes:

---

## What these results decide (the owner's list)

| Decision | Waits on | Roadmap |
| --- | --- | --- |
| Replace the ×80 estimate with measured figures | Section 2's table | 9.H2 |
| How much headroom the Studio tier keeps | Section 2, cases C and D | 9.H2 |
| Build the second-core split (echo and spring), or drop it | Section 2's table | 9.H2 |
| Spread bulk changes (scene, slot, kit, patch, Dice) over time | Section 2, case E | 9.H5 |
| A quieter first step before a tier drop | Whether a tier drop is heard | 9.H6 |
| A SIMPLE setting; a neutral template | Section 7 | 9.H3 |
| The hats' throw: echo only, or the spring by default | Section 6 | 9.14 / 9.H3 |
| How far a light touch reaches on Blacks 1, 3–7 | Section 3 | 9.15 / 9.16 |
| Whether the push should build faster from a quiet tail, or the default feedback be longer | Section 3, Blacks 2 and 3 | 9.H3 |
| The large value readout; one rule for buttons with several pages | Section 7 | 9.H7 |
| A versioned settings object for the next settings | Before any new setting | 9.H4 |
