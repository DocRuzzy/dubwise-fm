# Questions from the Dubwise Schoolhouse

The [lessons](https://github.com/DocRuzzy/dubwise-schoolhouse) for first-time owners are written in their own
repository. These questions came up while planning them and can only be answered from the firmware's side. **Write the
answer under each question** (Answer:). The lessons will follow it.

Everything below was seen in the simulator on **v0.11.0-beta** (`6981591`), not on a real FM-1. Line numbers and file
names are as of that release.

## Waiting for an answer

### Q1. Should a rewind during a song capture throw the take away?

REC on the desk, PLAY, dub for eight bars, HOME + PLAY (the rewind), two more bars, stop, REC. The song is then only the
2 bars after the rewind, and HOME + REC doesn't bring the longer take back.

Is that meant? If not, which would you want: the rewind refused while capturing, the first take kept, or undo bringing
it back? The manual now warns about it; the warnings (the HOME + PLAY row and "The song") come out if this changes.

*Affects lessons 10 and 12.*

**Answer:**

### Q2. Should browsing riddims be able to wipe your own steps for good?

New project, SEQ, White 3 (adds a kick). Turn KNOB 4 quickly through 12 riddims, then HOME + REC. Undo stops at a riddim
passed on the way, the next undo says NOTHING MORE, and the added kick is gone. Up to 10 quick clicks (the most tried
below 12) undo in one step as expected.

The likely cause, from reading `app/undo.c` and not proven: the history holds 1,024 changes (`UNDO_N`), and a run of
riddims overflows it. Could a run of riddims keep only the state before it began? The manual now says to choose the
riddim first.

*Affects lesson 6.*

**Answer:**

### Q3. Is KEYS first, then REC to record, the final behaviour of "hold a white key + REC"?

The simulator does this, and the manual's section 3c describes it. The manual's quick start and controls table said it
records at once; they are corrected in the same pull request as this file. Three places still say the old thing and were
left alone:

- `app/docs/cheatsheet.html`, "First ten minutes": "Hold a white key + REC to record that part."
- `docs/hardware-test-guide.md`, section 8, "Record a channel now". (A later part of section 8 has it right.)
- `app/help.c`, the REC help card on the FM-1's own screen: "WHITE 1-8 HELD + REC: RECORD THAT CHANNEL NOW."

If KEYS first is final, should these change too?

*Affects lessons 7 and 8.*

**Answer:**

### Q4. Should the screen reader say MUTE LEAD when you hold White 7 for its keyboard?

Stopped, hold White 7 and press REC. It says MUTE LEAD, then KEYS. The lead isn't muted afterwards, but nothing says
that the mute was taken back.

*Affects lessons 7 and 8.*

**Answer:**

### Q5. Could one of the two "captures" have another name?

SAVE + REC on the STEPS page says CAPTURED and keeps the notes you just played. REC on the desk says SONG CAPTURE and
records the song. The lessons will say "keep what you played" and "record your dub", so a learner will meet "capture" on
the screen for both.

*Affects lessons 8 and 10.*

**Answer:**

### Q6. Is the lead's INST value meant to touch the one beside it?

ALGORITHM to LEAD, EDIT twice: on LEAD BANK 1 the bottom line reads MELODICA64, because MELODICA runs into BRIGHT's 64.

*Affects lesson 11's pictures.*

**Answer:**

### Q7. Which release should the lessons be checked against?

Each lesson states the release it was checked on. They are planned on v0.11.0-beta. Is a release coming soon that is
worth waiting for, or that would change any of the controls above?

*Affects every lesson.*

**Answer:**

## Answered

Nothing yet.
