# Questions from the Dubwise Schoolhouse

The [lessons](https://github.com/DocRuzzy/dubwise-schoolhouse) for first-time owners are written in their own
repository. These questions came up while planning them and can only be answered from the firmware's side. **Write the
answer under each question** (Answer:). The lessons will follow it.

Q1 to Q7 were seen in the simulator on **v0.11.0-beta** (`6981591`), and Q8 to Q10 on **v0.11.2-beta** (`c67146e`), not on
a real FM-1. Line numbers and file names are as of those releases.

## Answered (2026-12-25)

### Q10. Should the screen say CUED for a scene change that the song plays back?

Record a song in which scenes change the mutes, leave the desk on the last scene, and play it back with ONCE. The sound is
right. But in every bar where the song's scene differs from the desk you left, the screen says **CUED 5 6, LANDS IN 1
BAR**, and boxes 5 and 6 flash, bar after bar. Nothing is cued, and nothing lands:

```
wait 900
listen
# scene 1 is everybody, scene 2 is without channels 5 and 6; the desk is left on scene 2
tap HOME
wait 100
press SAVE
wait 50
tapkey w0
release SAVE
said SCENE 1 STORED
tap HOME
wait 100
tapkey w4
tapkey w5
wait 300
tap HOME
wait 100
press SAVE
wait 50
tapkey w1
release SAVE
said SCENE 2 STORED
wait 200
tapkey w1
wait 200
tap HOME
wait 300
# bars 1-2 scene 2, bars 3-4 scene 1, bars 5-6 scene 2 (PRESET calls them back)
tap REC
tap PLAY
wait 3960
turn PRESET -1
wait 6320
turn PRESET 1
wait 6320
tap PLAY
wait 300
tap REC
said SONG CAPTURE OFF
press HOME
wait 100
tap LFO
release HOME
said SONG ONCE
tap PLAY
wait 1560
expect eng.ch5.mute 1
# bar 3: the engine has channel 5 on (right); the screen's own value still says muted (this one fails)
wait 6400
expect eng.ch5.mute 0
expect ui.ch5.mute 0
wait 3200
expect eng.ch5.mute 0
wait 3200
expect eng.ch5.mute 1
```

Seen the same on main (`5fa463b`). With the same moves made by tapping White 5 and White 6 instead of calling scenes, the
screen is right.

The likely cause, from reading the code and not proven: the screen calls a channel cued when its own value differs from the
engine's (`cued()` in `app/dub.c`). Moves by hand are sent back to the screen as the song replays them (`ctl_follow()` in
`app/engine/control.c`), but the mutes a scene or a bar sets (`song_apply()` and `scene_apply()` in
`app/engine/engine.c`) don't seem to be.

Lesson 12 tells the learner to ignore it.

*Affects lesson 12.*

**Answer:** No, it was a bug, and you had the cause right (the owner, 2026-12-25; roadmap 12.11). It did more than flash:
the first tap on such a mute key did nothing. The screen now follows the song's bars. Your script passes. After the song
stops, the desk stays as its last bar left it, on the screen as in the sound.

### The findings in the Schoolhouse's `FINDINGS.md` not asked here (9, 10, 12, 14, 15, 16)

All fixed (the owner, 2026-12-25; roadmap 12.12 to 12.14), for the release after v0.11.2-beta:

- **9, the spring on a throw:** leaning on black 1 now gives a channel that already goes to the spring up to twice as
  much. Lesson 4 can use the snare.
- **10, drop to wet:** the echo's return comes up by as much as 6 dB while black 5 is held.
- **12, kept notes out of sight:** the STEPS page turns to the first note kept.
- **14, old markers:** a new take from bar 1 clears them from the bars it records over. A marker put on a bar not yet
  recorded stays.
- **15, PRESET:** it counts from the scene last recalled or stored.
- **16, a store over a scene:** HOME + REC brings the old scene back, and HOME + GLO the new one.

### Q8. Should SAVE + REC keep a phrase from the bar that has just ended?

New project, hold White 7 and press REC (KEYS), PLAY. Play two notes in bar 2. As bar 3 gets going, hold SAVE and press
REC. It says **KEEP, NOTHING PLAYED**, though the notes were played a second or two ago. Pressed before bar 2 ends, the
same notes are kept:

```
wait 900
listen
key w6 down
wait 300
tap REC
wait 100
key w6 up
tap PLAY
wait 3560
key w7 down 100
wait 300
key w7 up
wait 500
key w9 down 100
wait 300
key w9 up
# 1536 is still bar 2: KEPT 2 NOTES. 2536 is 0.9 s into bar 3: KEEP NOTHING PLAYED
wait 2536
press SAVE
tap REC
release SAVE
said KEPT 2 NOTES
```

The likely cause, from reading `capture()` in `app/steps.c`: the window ends at the end of the bar playing now and is one
pattern length long, so with the default 16 steps it holds only the bar playing now. People mostly decide they liked
something after they've finished playing it, which is just after the line.

The same window has a second edge: a note played right on beat one of its oldest bar is dropped. With a two-bar pattern,
three notes on beats 1, 2 and 3 of bar 7, kept in bar 8, gave KEPT 2 NOTES. That fits REC OFFSET moving the first note a
few milliseconds before the line, but I haven't proven it.

Could it take the bar before when the bar playing now has no notes in it, or for a while after the line? And could the
window start a little early, so a downbeat counts, as it does for an armed pass? Whatever you choose, the manual's "the
notes of the last pattern's length (up to the end of this bar)" would need to say it.

Lesson 8 works around it: it makes the lead's pattern four bars long first (HOME + OCT+, twice).

*Affects lesson 8.*

**Answer:** Yes to both (the owner, 2026-12-25; roadmap 12.9). Your script now says KEPT 2 NOTES.

- **After the line:** the window is still one pattern long. If nothing has been played in the bar playing now, it ends
  with the bar before. So you have one bar to decide; after a whole empty bar, a one-bar pattern has nothing to keep.
  Once a note is played in the new bar, the window ends with that bar, as before.
- **The downbeat:** you were right, REC OFFSET put it before the line (12 ms by default). The window now opens half a
  step early.
- **Also found:** notes from before a stop could be kept in the next run. A stop now forgets them.

The manual says so. Lesson 8's four-bar pattern isn't needed for this any more, but a longer pattern still keeps a
longer phrase. It is in the release after v0.11.2-beta.

### Q9. Should SECTION go to the last part of the song once LOOP has come round?

A song of eight bars with INTRO at bar 1, DUB at bar 3 and VERSE at bar 5, on LOOP. Choose SECTION (HOME + LFO) while bar
3 plays. The first time round, bars 3 and 4 repeat, as they should. The second time round, it jumps to bar 5 and repeats
bars 5 to 8, the last part of the song:

```
wait 900
listen
tap REC
tap PLAY
wait 25000
tap PLAY
wait 500
tap REC
expect ui.song.len 8
tap HOME
tapkey b0
turn K1 2
tapkey b3
turn K1 2
tapkey b1
press HOME
tap LFO
tap LFO
release HOME
said SONG LOOP
tap PLAY
# 6760 is bar 3 the first time round: then 4, 3, 4. 32360 is bar 3 the second time: then 5, 6, 7
wait 32360
expect song_bar 3
press HOME
tap LFO
release HOME
said SONG SECTION
wait 3200
expect song_bar 4
wait 3200
expect song_bar 3
wait 3200
expect song_bar 4
```

Chosen in bars 1 to 5 and 7 of the first time round, it always kept the right part. Chosen in bars 9 to 13, 19 and 20
of playing, it always went to the last part.

The likely cause, from reading `song_line()` in `app/engine/engine.c` and not proven: `song_shift` isn't moved on when
LOOP wraps, so after the first time round `pos` is past `len`. SECTION then takes `pos >= len` as the end of the song's
last part and goes back to that part's start.

Lesson 10 works around it: stop, play from the start, and choose SECTION the first time your part comes by.

*Affects lessons 10 and 12.*

**Answer:** No, it was a bug, and you had the cause right (the owner's go-ahead, 2026-12-25; roadmap 12.10). SECTION now
repeats the part you're in, however many times LOOP has come round. The same cause hit ONCE: chosen after LOOP had come
round, it stopped at the next bar line; now it plays to the song's end. Lesson 10's workaround isn't needed from the
release after v0.11.2-beta.

## Answered (2026-12-24)

All seven. The fixes are on main after the pull request that carries these answers, and in the release after
v0.11.0-beta.

### Q1. Should a rewind during a song capture throw the take away?

REC on the desk, PLAY, dub for eight bars, HOME + PLAY (the rewind), two more bars, stop, REC. The song is then only the
2 bars after the rewind, and HOME + REC doesn't bring the longer take back.

Is that meant? If not, which would you want: the rewind refused while capturing, the first take kept, or undo bringing
it back? The manual now warns about it; the warnings (the HOME + PLAY row and "The song") come out if this changes.

*Affects lessons 10 and 12.*

**Answer:** Not meant to be lost. The owner's decision (2026-12-24): the take restarts, as a pull-up should, but it is
undoable. Built (roadmap 12.8): the screen says REWIND, TAKE STARTS AGAIN, the take so far is kept, and HOME + REC
brings it back at its full length (it says SONG, FIRST TAKE BACK). There is one undo copy, so once a rewind has kept a
take, the song from before the capture can no longer be returned to. A take of one bar or less isn't kept. The manual's
two warnings are rewritten to say this. `app/tests/rewindtake.txt`. Simulator only.

### Q2. Should browsing riddims be able to wipe your own steps for good?

New project, SEQ, White 3 (adds a kick). Turn KNOB 4 quickly through 12 riddims, then HOME + REC. Undo stops at a riddim
passed on the way, the next undo says NOTHING MORE, and the added kick is gone. Up to 10 quick clicks (the most tried
below 12) undo in one step as expected.

The likely cause, from reading `app/undo.c` and not proven: the history holds 1,024 changes (`UNDO_N`), and a run of
riddims overflows it. Could a run of riddims keep only the state before it began? The manual now says to choose the
riddim first.

*Affects lesson 6.*

**Answer:** No, and it was a bug; the cause was as you read it. A run of riddims on KNOB 4 is one step of the history, each
riddim rewrites hundreds of the same steps, and twelve overflowed the ring, so the step was dropped whole and took
what came before it out of reach. Fixed (roadmap 12.7): a step of the history now keeps one entry for each thing it
changed, so a run of any length undoes in one step and the work before it is still there. `app/tests/undoriddims.txt`
does your twelve clicks and fails on the old code. The manual's warning to choose the riddim first can come out once
the lessons are on the release with this fix (see Q7). Simulator only.

### Q3. Is KEYS first, then REC to record, the final behaviour of "hold a white key + REC"?

The simulator does this, and the manual's section 3c describes it. The manual's quick start and controls table said it
records at once; they are corrected in the same pull request as this file. Three places still say the old thing and were
left alone:

- `app/docs/cheatsheet.html`, "First ten minutes": "Hold a white key + REC to record that part."
- `docs/hardware-test-guide.md`, section 8, "Record a channel now". (A later part of section 8 has it right.)
- `app/help.c`, the REC help card on the FM-1's own screen: "WHITE 1-8 HELD + REC: RECORD THAT CHANNEL NOW."

If KEYS first is final, should these change too?

*Affects lessons 7 and 8.*

**Answer:** Yes, KEYS first is final (the owner's request of 2026-12-24: a way to play without recording). The three places
are corrected: the cheat sheet's first ten minutes, the hardware test guide's section 8 (now "Play a channel now, then
record it"), and the help card ("WHITE 1-8 HELD + REC: PLAY THAT CHANNEL (KEYS).").

### Q4. Should the screen reader say MUTE LEAD when you hold White 7 for its keyboard?

Stopped, hold White 7 and press REC. It says MUTE LEAD, then KEYS. The lead isn't muted afterwards, but nothing says
that the mute was taken back.

*Affects lessons 7 and 8.*

**Answer:** No. The key's press says MUTE or UNMUTE before the firmware can know REC is coming, so that stays, but the hold now
ends by saying where the mute is: **KEYS NOT MUTED: REC RECORDS** (or KEYS MUTED: REC RECORDS for a channel that was
muted before the hold). Roadmap 12.7.

### Q5. Could one of the two "captures" have another name?

SAVE + REC on the STEPS page says CAPTURED and keeps the notes you just played. REC on the desk says SONG CAPTURE and
records the song. The lessons will say "keep what you played" and "record your dub", so a learner will meet "capture" on
the screen for both.

*Affects lessons 8 and 10.*

**Answer:** Yes. The owner's decision (2026-12-24): the notes' one is renamed. SAVE + REC now says **KEPT 3 NOTES** (and KEEP,
NOTHING PLAYED / KEEP, WHILE PLAYING). SONG CAPTURE stays for the song. The manual and cheat sheet call it "keep what
you just played". Roadmap 12.8.

### Q6. Is the lead's INST value meant to touch the one beside it?

ALGORITHM to LEAD, EDIT twice: on LEAD BANK 1 the bottom line reads MELODICA64, because MELODICA runs into BRIGHT's 64.

*Affects lesson 11's pictures.*

**Answer:** No. A value too wide for its knob's column is now drawn smaller, so MELODICA sits under INST and clear of BRIGHT's 64.
The same rule covers every knob row, not only the lead's. Roadmap 12.7.

### Q7. Which release should the lessons be checked against?

Each lesson states the release it was checked on. They are planned on v0.11.0-beta. Is a release coming soon that is
worth waiting for, or that would change any of the controls above?

*Affects every lesson.*

**Answer:** Wait for the next release after v0.11.0-beta: it carries the fixes for Q1, Q2, Q4, Q5 and Q6, and Q1, Q4 and Q5
change words on the screen that lessons 7, 8 and 10 show. No control moves. **That release is v0.11.2-beta** (its tag is the
commit that merged these answers). The manual's riddim warning (Q2) came out after it, on main.

