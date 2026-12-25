# Dubwise FM: the hardware test, step by step

**Updated 2026-12-24.** This is the hardware test list (`hardware-test-list.md`) with the button presses written
out. Work through it with the FM-1 in front of you, tick the boxes, and write readings in the tables. Sections 1–7 are
the standing checks; section 8 is everything added since the first test session. The first session's readings:
`hardware-results-2026-12.md`.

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
| **HOME, GLO, SEQ, ARP, EDIT, FX, REC, PLAY, SAVE, SEL, LFO, OCT−, OCT+, ENV** | The buttons with those names. |
| **Tap** | Press and let go. **Hold** means keep it down while you do the next thing. |
| **Turn a knob one click** | One detent. "Up" is clockwise. |

### Pages, and getting back

- **The DUB page** is the main page: eight channel strips, the echo, the Big Knob. **HOME** brings you back to it from
  any other page. (On the DUB page, HOME goes to ARRANGE; press HOME again to come back.)
- **SETUP (GLO):** a list of settings. **KNOB 1** moves through the list; **KNOB 2** changes the item you're on (or
  opens it). The selected item is highlighted. Rows are coloured by kind (amber playing, teal sound, red recording,
  blue connections, purple screen and knobs, grey system, green the project), lighter and darker on alternate rows.
  What you reach for most is at the top. **The list wraps around:** from the top (CYCLE), turning KNOB 1 *left*
  reaches the bottom items in a few clicks. In order from the bottom: NEW PROJECT, UK STEPPERS, DEMO SONG, LOAD KIT,
  LOAD SLOT, SAVE TO SLOT, then PERFORMANCE and DEV LOG. Always check the name on the screen rather than counting
  clicks. (The ORDER row switches the list to GROUPED: each kind together.)
- **The PERF page (performance):** GLO, then turn KNOB 1 *left* seven clicks to **PERFORMANCE**, then turn KNOB 2 one click.
  HOME leaves it. **While the PERF page is open, the keys don't mute or throw.** Set up what you want to measure on
  the DUB page first, then open PERF to read it. The music keeps playing.
- **The FX page:** press **FX**. Each further press of FX goes to the next bank; its name is at the top:
  ECHO, SPRING, CROSS, TAPE, PHASER, DRIVE, GATE, STEREO, BI-PHASE, ECHO TYPE. KNOB 1–4 change what the bottom line
  shows. HOME leaves it.
- **A sound (the SOUND view):** turn **ALGORITHM** to move the focus (a line under a strip) to a channel, then press
  **EDIT**. PRESET steps through that channel's patches. **HOME** closes it: the knobs go back to the echo (the bottom
  line reads TIME · FB · ECHO · SPRG).
- **The screen's modes (LFO):** a tap of **LFO** on the DUB page steps INFO (the page as described here) → SPLIT (the
  middle a live scene) → SHOW (the whole screen a sound system). The keys and knobs work the same in all three. Tap
  LFO until it says INFO to get the usual page back.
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

**Reading the PERF page.** It lists what each part of the sound costs, then:
- **TOTAL:** the average load, as a % of what the FM-1 can do.
- **PEAK:** the heaviest moment in the last 2 seconds.
- **DROPOUTS** (heard ones only): how many times the sound missed its deadline while playing, or with
  echoes still ringing. It only counts up, so note it before and after each test. If it goes up, something dropped out.
- **SILENT**: the same count while stopped and quiet. Saving writes to the FM-1's memory, which holds the
  sound for a moment; stopped and silent, nobody hears it. These are expected (a few for each save) and harmless.
- **CLOCK:** the chip's speed in MHz.
- **TIER:** STUDIO (everything), FOUR-TRACK or SEVEN-INCH (the FM-1 simplified the sound because it was working too
  hard).
- **STACK M · I** (bottom right): bytes of two memory areas never used since switch-on. Amber under 512, red under 256.
  Red is worth reporting. The label reads **STACK 2 n**: the same for the second core's stack.
- **2CPU or 1CPU** (top right): 2CPU while the second core runs the spring (its row reads **SPRING 2**, its
  cost there). 1CPU means it was switched off after a fault and the first core does everything until you switch off:
  please report it, with what was playing.

**For each case:** set it up, let it play a minute, then open the PERF page (**GLO**, **KNOB 1** to **PERFORMANCE**,
**KNOB 2** one click), wait a few seconds and copy the row. **HOME** to go back.

| Case | TOTAL | PEAK | DROPOUTS (before → after) | TIER | 2CPU? · SPRING 2 | STACK M · I · 2 | Notes |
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
7. **HOME**. Check the bottom line reads **TIME · FB · ECHO · SPRG** (if not, press HOME again). Then turn **KNOB 3**
   (echo return) and **KNOB 4** (spring return) well up.
8. Let it play a minute, then read PERF.

**D. The heavy scene.** Continue from C, still playing:
1. **Organ to the B-3:** turn **ALGORITHM** until the line is under **ORGN**, press **EDIT**, then turn **PRESET**
   until the footer says **B3 PERC**. On this first page (MAIN), turn **KNOB 3 (ROTARY)** to **FAST**. **HOME** closes
   the view.
2. **The desk to MCI:** **GLO**, turn **KNOB 1** to **DESK**, turn **KNOB 2** to **MCI**. **HOME**.
3. **EQ on every channel:** hold **White 1** and press **EDIT** (the STRIP opens: LO, MID, FREQ, HI). Let go of
   White 1. Turn **KNOB 1 (LO)** up a few clicks, **KNOB 2 (MID)** up a few, **KNOB 4 (HI)** down a few. Turn
   **ALGORITHM** one click to go to the next channel's STRIP and do the same, through all eight. **HOME** when done.
   (LO, MID and HI stop at 0 on the way through: three quick clicks go past it.)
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
5. **Which changes drop out** (the question roadmap 9.21 waits on). Playing, note DROPOUTS, then do one kind of
   change at a time for half a minute and read it again: (a) turning effects on and off on the FX page; (b) PRESET
   through a channel's patches; (c) scene recalls; (d) nothing at all, for comparison. Write which of them moved
   **DROPOUTS** (not SILENT): ______

**Then:**

- [ ] **A 30-minute session**, playing and stopped, with no clicks or dropouts (DROPOUTS still the same at the end).
- [ ] **The quiet step**: on the heavy scene, does the PERF page ever say **TIER (SHEDDING)**? If the
  B-3 is playing with the FULL Leslie when it does, can you hear it change?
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
| The record riddims | STEPS, KNOB 4 past SATTA (section 8) | Do they sound like the records? Note any wrong note or chord | |
| SYNARE | The rim's SOUND view, PRESET to SYNARE; throw it (White 10) | The syn-drum "pew": level, length | |
| Long echoes | KNOB 1 TIME to 1/2 at 72 BPM (section 8) | Darker repeats, still clean; the time glide | |
| The sirens on the beat | VOX SYNC 1/4 (section 8) | Siren A's tones swapping on the beat | |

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

## 8. Added since the first session

Start each from **a new project**, unless it says otherwise.

### The second core: the spring on it

- [ ] **PERF says 2CPU** (top right) after switching on, and still 2CPU after the 30-minute session.
- [ ] **The heavy scene again** (section 2, case D): write its PEAK here: ______ (in the first session it was 75–80 %, 90 % with
  the siren). It should be lower by about the spring's share. And DROPOUTS while it plays untouched: ______.
- [ ] **STACK 2** (on the STACK label) is never amber or red. Its lowest reading: ______.
- [ ] **No change in sound:** the spring (Black 1, throws to it) sounds as it did.

### Long echoes: the tape slows down

1. Set the tempo to 72: hold **HOME** and turn the **Big Knob** until the header says 72.0.
2. Turn **KNOB 1 (TIME)** right until it says **1/2**.
3. Throw the snare (hold **White 10** for a bar).
- [ ] The repeats come back **on time** (a half note apart), **darker** the longer the time, and clean.
- [ ] Turning TIME between 1/4 and 1/2 while repeats ring **glides the pitch** like tape, with no clicks.
- [ ] A **tape dive** (Black 4) on a long echo works and comes back.

### The centre notch

- [ ] **Pan:** hold **White 5** and turn **ALGORITHM** from left through the centre: it **stops at CENTRE**. Three quick
  clicks the same way go past. Slow clicks (a second apart) never leave it.
- [ ] **EQ:** hold **White 4** and press **EDIT** (the STRIP): LO, MID and HI stop at FLAT the same way.
- [ ] **MAIN macros** (any channel's SOUND view, first page) stop at 0 the same way.
- [ ] Does the stop feel right, or should leaving it take fewer (or more) clicks?

### SYNARE

- [ ] **ALGORITHM** to **SNR**, **EDIT**, turn **PRESET** to **SYNARE**, **HOME**. The rim is a falling "pew"; throw it
  (White 10) for the dub repeat.

### The record riddims and riffs

On the STEPS page (**SEQ**), **KNOB 4** goes past UK STEPPERS and FOUR FLOOR (a neutral four-on-the-floor) to **NILE, ZION, SATTA** (DUB-1's riffs), then 75 riddims
from the records (**AFRICAN BEAT, REAL ROCK, STALAG, SATTA MASSA, SLENG TENG** …; the full list with each record:
`docs/riddims-records.md`). Each loads on the next bar while playing.

- [ ] A riddim loads its drums, bass, skank and organ (and a melody where it has one), and **its chords**: see them on
  the KEY page's second bank (**ARP**, **ARP** again).
- [ ] **By ear**, against the originals, for any you know: note the riddim and what's wrong (a bass note, a chord, the
  drums). Ten checked well beat seventy-five glanced at.
- [ ] The long names fit the STEPS page's footer.

### Play a channel now, then record it

- [ ] Playing, hold **White 4** (bass) and press **REC**: the STEPS page opens on the bass with a **blue frame**
  (KEYS). Play the keys: nothing is written. The bass's mute didn't change (the screen says NOT MUTED or MUTED).
- [ ] **REC** again: recording (red frame, "1/1" at the top right). **REC** stops it (blue again); **HOME** goes back.
- [ ] On an empty channel (hold **White 7**, the lead, + **REC**, then **REC** again): an **amber frame** and a big
  **count-in** (4, 3, 2, 1) to the bar, then red as it records one pass, then blue.
- [ ] Stopped: hold a white key + **REC**, then **REC** again: notes go in step by step, and **PLAY** counts a pass in.
- [ ] **REC alone** on the DUB page is still the song's capture.

### Capture: keep what you just played

1. On the STEPS page of the lead, playing: **REC** once (KEYS: the keyboard plays, nothing is recorded).
2. Play a phrase you like, without recording.
3. Hold **SAVE** and press **REC**, in the same bar or in the next one before you play again: "KEPT n NOTES".
- [ ] The phrase is in the pattern, where you played it. **HOME + REC** takes it all back at once.

### The screen's modes on LFO

- [ ] **LFO** steps SCREEN SPLIT → SHOW → INFO.
- [ ] **SHOW is smooth** (about 15 frames a second) and **the keys don't lag**: mutes still land on the line, throws
  still catch the hit, the Big Knob still steps at once.
- [ ] **Dropouts in SHOW:** note DROPOUTS, play two minutes untouched in SHOW, check again: ______ → ______.
- [ ] In SHOW: the stacks pump with the kick and bass, the **reels turn** (slower on a long echo or a dive, backwards on
  a rewind: HOME + PLAY), the spring tank shakes on a crash (Black 1), the **beacon** turns with a siren, a **throw
  flies** into the echo or spring, a muted channel's lamp dims, and a turned knob's value shows for a moment.
- [ ] In INFO: a mute **flashes its strip** as it lands; a scene recall flashes the strips it changes.
- [ ] Does SHOW look good on the FM-1's screen? What would you add or take away?

### The sirens on the beat

1. **ALGORITHM** to **VOX**, **EDIT**, then **EDIT** twice more to the third bank: **SYNC** (KNOB 3).
2. Set **SYNC** to **1/4**, **HOME**, then hold **Black 6** (siren A) while playing.
- [ ] Siren A's two tones **swap on the beat**, and stay on it if you change the tempo.
- [ ] Siren B (Black 7) sweeps **from the beat**. Try 1/8 and 1 BAR.
- [ ] **FREE** brings back RATE's own speed.
- [ ] Should the phaser's rate sync to the beat too?

### Dropouts, new riddims, percussion, settings

- [ ] **DROPOUTS and SILENT** (the PERF page): section 2's "which changes drop out" (2E step 5). This is the reading
  that matters most.
- [ ] **FOUR FLOOR:** on the STEPS page (**SEQ**), **KNOB 4** one click past UK STEPPERS: a kick on every beat, a clap
  on 2 and 4, chord stabs. Does the desk (mutes, throws, the Big Knob) make sense over it?
- [ ] **Your one-shots in a pattern:** **SEQ**, then **Black 8** (the VOX channel's steps). Tap **White 1**: a step.
  Play: the one-shot sounds on the one. With the step held (or just touched), **KNOB 2** picks SHOT 1, 2 or 3.
- [ ] **The percussion kit:** on the same page keep turning **KNOB 2** past SHOT 3: NYA BASS, FUNDE, REPEATER, CONGA,
  SLAP, BONGO, SHAKER, TAMBOURINE, COWBELL, WOODBLOCK, CLAVE. Put a few on different steps. **By ear, each one:** like
  the instrument? Too loud, too quiet, too long, too short, too high, too low? (They are set by the numbers so far;
  your notes, or recordings of the real ones, are what tune them.)
- [ ] **A roll on it:** hold **ENV** and tap a lit step: FLAM, then X2, X3, X4.
- [ ] The sirens and the one-shots on the black keys still play over the kit.
- [ ] **SIMPLE:** **GLO**, **KNOB 1** to **SIMPLE** (the fourth row), **KNOB 2** one click: ON. **HOME**.
  Hand the FM-1 to someone who has never seen it. Mutes, throws, the four knobs, the Big Knob and the black keys
  work; the other buttons say SIMPLE. Is it the right set? Anything missed, anything that should also sleep?
  (GLO, the same row, KNOB 2 back: OFF.)
- [ ] **SETUP's list:** are the colours and the order quicker to find things in? Try **ORDER: GROUPED** too. Which
  rows are in the wrong place for you?
- [ ] **The air horn** (Black 9): three blasts, two short and one long, in time with the tempo (try 75 and 140 BPM).
  Does it sound like a sound system's horn: the attack opening up, nasal, brash, with body? Into the echo?
- [ ] **Black 11 (drum and bass)** makes no sound of its own: held, the skank, organ, lead and vox drop out. Try it on
  the demo or UK STEPPERS, where there is more to take away.
- [ ] **The phaser on the beat:** **FX** to **PHASER**, KNOB 1 to **MIX**; **FX** to **BI-PHASE**, **KNOB 3 (SYNC)** to
  **1 BAR**. Playing, the sweep comes round with the bar. Try 1/4.
- [ ] **Your settings survived the update:** everything you had set in SETUP and on the FX page (and your knob
  colours) is as you left it after an update. (The settings are stored a new way since your first session.)

### The bounce, the horn section, your own instrument

- [ ] **The bounce:** press **FX** until the top says **BOUNCE** (the last bank). **KNOB 1 (GENERATIONS)** to 1, then
  2, then 3, playing. Each should sound denser and darker, like a tape copied again. **KNOB 2 (GROUP)**: DRUMS,
  DRUMS+BASS, BAND, ALL BUT VOX, ALL. **KNOB 3 (DRIVE)**: how hard. By ear: is one generation too much, three too
  dark? Read PERF with three generations on ALL.
- [ ] **The horn section:** **ALGORITHM** to **LEAD**, **EDIT**, **EDIT** again until INST shows; set INST to **HORN**.
  Keep pressing **EDIT** to the bank with **SECTION**: OCTAVE, 3RDS, 3RDS+6THS. Play the lead (hold **White 7** and
  press **REC** for its keyboard). Do the harmonies fit the key? Is it as loud as one horn, no louder?
- [ ] **Your own instrument** (needs a computer with Python and the `mido` package): record two or three notes of
  something that sustains (a melodica, a whistle, your voice on "aah") as WAV files named by their notes, then, the
  FM-1 stopped: `python3 tools/dubwise_slots.py instrument put A3.wav E4.wav A4.wav`. On the FM-1: LEAD's SOUND view,
  the bank with **SAMPLED**, on. Play it. Does it sound like the recording? Does the held note loop smoothly? Is it
  in tune with the bass? Switch off and on: still there?

Notes:

---

### Let the FM-1 take the readings (DEV LOG)

Instead of copying the PERF page by hand (needs a computer with Python, `mido` and `python-rtmidi`):

1. On the FM-1: **GLO**, **KNOB 1** left eight clicks to **DEV LOG**, **KNOB 2** one click: **USB**. **HOME**.
2. On the computer, the FM-1 plugged in: `python3 tools/dubwise_log.py --csv session.csv`
3. Play: work through section 2's cases, saying out loud or noting the time when you start each. A row a second is
   printed and saved. Ctrl-C to stop. Send the CSV file with your report.

- [ ] The rows arrive, one a second, and the figures match the PERF page's.
- [ ] **The question 9.21 waits on:** in the CSV, when does the **drops** column step: at which kind of change?
- [ ] **A long session without a computer:** DEV LOG to **FLASH**, play for an hour or more, then plug in and run
  `python3 tools/dubwise_log.py stats`. Send what it prints. (Expect a tiny gap in the sound now and then while FLASH
  is on. Turn DEV LOG **OFF** after.)

### Playing an instrument, throwing from the keys, loops

- [ ] **Just play:** on the desk, hold **White 7** (the lead) and press **REC**. A blue frame: KEYS. Play the keys, with
  the band and stopped. Nothing is written (the steps above stay as they were).
- [ ] **Record:** **REC** again. On an empty pattern: amber, a count-in, then red for one pass, then back to blue with
  your part looping. **REC** on a pattern with notes: red at once, **REC** again to stop.
- [ ] **Keep what you played:** in KEYS, play a phrase with the band, then hold **SAVE** and press **REC**.
- [ ] **Throw from the keys:** in KEYS, playing, tap **FX** and keep playing: what you play goes to the echo until the
  end of the bar, then stops by itself. Tap **FX** twice quickly: to the end of the loop. Is FX the right button for
  it under your hand?
- [ ] **Leaving:** **SEQ** (the steps again) or **HOME** (the desk).
- [ ] **Loop the song:** **HOME + LFO** until the header shows **LOOP**. The song goes round.
- [ ] **Loop one part:** with markers on the song (ARRANGE, the black keys), **HOME + LFO** to **SECT** while it plays:
  that part goes round. **HOME + LFO** back to LOOP: it plays on. With no song recorded, SONG OFF is the plain loop:
  every channel's pattern, round and round.

### Fixes from the lessons

- [ ] **Spring on a snare throw:** playing, hold **White 10**, then lean hard on **Black 1**: more spring, clearly, and
  not harsh.
- [ ] **Drop to wet:** throw the snare, then hold **Black 5** firmly: the echo comes up as the band goes, without a jump
  in level that hurts. Let go: the band is back as it was.
- [ ] **A song with mute changes, played back:** the strips show what you hear, and none blinks by itself. Tap a mute:
  it lands on the next line.
- [ ] **Undo a scene:** store over a scene (**SAVE** held + its white key), then **HOME + REC**: recalling it brings the
  old one.

### The lights and the echo's stereo

- [ ] **LIGHTS:** **GLO**, **KNOB 1** right four clicks to **LIGHTS**, **KNOB 2** to **DIM**, then **NIGHT**. In a dim room:
  is DIM low enough? NIGHT? Can you still tell on from muted, and see PLAY's green flash? Any flicker in DIM, looking
  straight at them or moving your eyes?
- [ ] **SAVE**, power off and on: the lights come back as you left them.
- [ ] On headphones, **FX** to **STEREO**, a throw ringing: **KNOB 2 (R TIME)** to x1.50: the right side falls between the
  left's repeats. The change bends, it doesn't click.
- [ ] **KNOB 3 (PING-PONG)** to **R-L**: the first repeat on the right. **KNOB 4 (SPREAD)** down: they close to the middle.
- [ ] **FX** to **ECHO TYPE**, **KNOB 2 (ECHO PAN)** hard over: the echo is on that side; the bass's echo stays central.
- [ ] The PERF page with R TIME and ECHO PAN both on: how much does the echo's part rise?

### Controller mode (with a computer: any MIDI monitor, or Ableton Live)

- [ ] **GLO** (SETUP), **KNOB 1** to **CONTROLLER**, **KNOB 2** up: ON: PLAYS AND SENDS. MIDI CLOCK went to OUT.
- [ ] In a MIDI monitor, on channel 16: tap **White 1** stopped: CC 20 goes 127, and 0 at the next tap.
- [ ] Playing, tap **White 4**: CC 23 arrives **on the bar line**, with the mute, not when you tapped.
- [ ] Hold **White 10** (a throw): CC 29 while held, 0 at the let-go. Turn the **Big Knob**: CC 44 in steps of 12.
- [ ] Hold **Black 6** (a siren): note 60 while held. **Black 9** (the horn): note 63, three times in tempo.
- [ ] Play the lead's keys (hold **White 7** + **REC**): notes on channel 7, each with its off.
- [ ] **SEQ OUT** on: the riddim's kick arrives as note 36 on channel 1, the bass on channel 4.
- [ ] **Two-way:** send CC 20 value 127 on channel 16 from the computer: the kick mutes on the FM-1.
- [ ] **MIDI ONLY:** the FM-1 is silent and still sends. Back to OFF: nothing is sent.
- [ ] Does anything arrive late or doubled? Does the FM-1's own sound change at all with CONTROLLER on?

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
| Keep the second core, or take its RAM back | Section 8: 2CPU stays, PEAK lower, STACK 2 | 9.H2 |
| SHOW's frame rate (15 a second), and whether it costs dropouts or key feel | Section 8 | 11.2 |
| Fix wrong notes or chords in the record riddims | Section 8, by ear | 10.7 |
| Sync the phaser's rates to the beat too | Section 8, the sirens' SYNC | 11.5 |
