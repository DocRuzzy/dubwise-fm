# The other "dub" firmwares compared (2026-12-24)

The owner asked: other FM-1 firmwares now have "dub" in their name. How do they compare with Dubwise FM, are any of
them forks of it, did they borrow from it, and should Dubwise borrow from them?

**Short answer.**
- None is a fork of Dubwise. None contains its code, credits it or mentions it.
- One of them, aviron3's, is also called "DUBWISE": a separate Felucca fork that shares only the name.
- Four small ideas are worth taking after the hardware steps (9.H). They are roadmap 10.1–10.4.

## How this was checked

- **Finding them.** GitHub repository search ("fm1 dub", "fm-1 dub", "dub m-vave", "dub felucca", "dub fm1-base")
  and the Firmware Hub's catalogue (`thefirmwarehub.com/catalog.json`, 579 entries), searched for dub, reggae and
  riddim.
- **The nine reggae and dub ones** were cloned read-only on 2026-12-24 and nothing in them was built or run.
- **Code overlap.** Every line of 40 characters or more in each repo was compared with every line in Dubwise's
  tree, leaving out lines that also appear in fm1-base. The most any repo shared was five lines, all boilerplate: an
  SPDX header, `sys.path.insert(...)`, `ROOT = Path(__file__)...`, and the `app_host_cmd` declaration from the
  template.
- **Distinctive names and text.** A search for Dubwise-specific identifiers and phrases (`P_LEAN`, `eng_echo_g`,
  `MOT_NMOM`, `FM-1_382`, `SpIllt`, "Seven-inch", "runway", "Big Knob", "struck spring" and others) found none of
  them in any repo.
- **Documents read.** READMEs, manuals, plans and the main sources, by two read-only research passes.

## The firmwares

| Firmware | Repo | Hub | What it is | Plays itself? | Base, licence | First commit |
|---|---|---|---|---|---|---|
| DUB-1 | sbegueria/fm1-dub | yes | A dub techno machine you steer; 1.6.0 (2026-12-03) added reggae parts | Yes | AMB-1, GPL-3.0 | 2026-10 |
| RIDDIM ROOTS | tskorbenko/riddim-roots-fm1 | no | A six-piece reggae band with an automatic "dub engineer" (README in Ukrainian) | Yes | FM1 Open SDK V14, GPL-3.0 + SDK exception | 2026-11-02 |
| sloop-DUB | altessproduction/sloop-dub-fm1 | yes | A four-track groovebox with a dub wing, and 75 riddims transcribed from records | No | SLOOP (Felucca), GPL-3.0 | 2026-11-08 |
| DUB-BOX | altessproduction/DUB-BOX-FM1 | yes | Dub effects on audio from a computer (USB) or a phone (Bluetooth); no synths or sequencer | No | fm1-audio-router (fm1-base), GPL-3.0 overall | 2026-11-10 |
| "DUBWISE" | aviron3/fm-1 | no | Felucca 1.8.1 with a chord-stab engine and a tape echo, made in one day | No | Felucca, GPL-3.0 | 2026-11-11 |
| KO DUB | kosmar/ko-dub | no | Six "dub era" pattern packs, with an automatic DJ that does the throws and drops | Mostly | Dinghy, GPL-3.0 | 2026-11-20 |
| RIDDIM | saulofilho/riddim-fm1 | no | A roots groovebox whose drummer plays itself; its dub desk is planned, not built | Half | GR!MM (Dinghy), GPL-3.0 | 2026-11-25 (its own work) |
| DuBStatioN | altessproduction/DuB-StatioN-FM1 | yes | A two-deck MP3 DJ tool with automix | Partly | fm1-base, MPL-2.0 | 2026-12-17 |
| DUB-CLASH | imijes/DUB-CLASH | no | A soundclash game: dub over riddims, scored against three computer opponents | Partly | fm1-base, MPL-2.0 | 2026-12-18 |

Not compared, because they are another genre that only uses the word dub:
- dub techno: Submerged, DDT-Box, Atmosphere OS, bono, soft-wax, jmfk's DUB;
- bass music: DUBPLATE, a DARK-1 fork;
- techno: Phreak;
- DUB-1 forks: FM1-DUB200 and pokidokiman's.

### Notes on the closest ones

- **RIDDIM is the closest in concept.**
  - It plans the same band (drums, sub bass, skank, organ bubble, melodica, horns), "a dub desk to version the tune",
    a spring, a tape echo, throws, mutes that land on the bar, and ONE DROP, ROCKERS, STEPPERS and FLYERS.
  - Its reggae work is 14 commits on 2026-11-25, 17 days after Dubwise began. Its PLAN.md names sloop-DUB and DUB-1
    as its neighbours, not Dubwise.
  - Its drummer and band lines play themselves, and the planned VERSION mixes the dub on its own.
  - The desk is not built.
  - These are the genre's common parts; nothing points to Dubwise as the source.
- **DUB-1 is moving onto Dubwise's ground,** with a one-drop kick, skank on 2 and 4, steppers, and riffs measured
  from Augustus Pablo and Mad Professor records. It still generates the music and the player steers. Its 1.6.0
  credits its own reggae study.
- **DUB-CLASH also starts from fm1-base's template layout,** like Dubwise. Its plumbing is different, though:
  - a ring of MIDI-style events (`evq.h`), with parameters as MIDI CC numbers, not one parameter ID space with an
    overflow resend;
  - its CLAUDE.md and CREDITS forbid GPL code.
  - Its stepped high-pass uses the same corners as the Big Knob. Those are public values from the hardware, and it
    credits "1970s Kingston passive HPFs".
- **The three altessproduction firmwares are one line of work:** sloop-DUB, then DUB-BOX (its dub modules ported
  from sloop-DUB), then DuBStatioN. DuBStatioN's `echo.c` and `siren.c` are marked MPL-2.0 but say they come from
  DUB-BOX, where that code is GPL-3.0-only. That is the same author's choice; it would matter only if Dubwise took
  those files, and Dubwise is GPL either way.

## How Dubwise compares

- **What only Dubwise has.** No other firmware has a full desk you play by hand:
  - eight channel strips with mutes that land on the beat and throws;
  - an echo you can push into feedback;
  - a spring you can kick;
  - the stepped Big Knob;
  - the countdown that lands each move on the one;
  - pressure on the black keys.

  Most of the others dub for the player (KO DUB, RIDDIM ROOTS, RIDDIM's planned VERSION, DUB-1's virtual mixer) or are
  effects for outside audio (DUB-BOX, DuBStatioN). "The desk is the instrument and nothing plays itself"
  (`design-principles.md`) is still Dubwise's own position.
- **What the others have that Dubwise lacks:** time on real FM-1s, and in DUB-1's case real players and bug reports.
  That is the gap that matters (9.H).

## The name

- **aviron3's "DUBWISE"**, first commit 2026-11-11 11:06 −0800, three days after Dubwise began. It never refers to
  Dubwise FM.
  - Its package keeps Felucca's development identity, FM-1_900, which about 25 Hub entries share.
  - Its USB names stay Hügelton's and Felucca's defaults.
  - It isn't on the Firmware Hub.

  There is no technical collision with Dubwise FM (`FM-1_382XXYYZZ`, USB "DUBWISE FM-1"), but the name could confuse
  someone searching. Listing on the Hub after the hardware test (release checklist) makes the listing the reference.
- **DUBPLATE uses `FM-1_38000000`.** That is eight digits against Dubwise's nine, so no identity is equal, though it
  sits near Dubwise's prefix.

## What Dubwise already has of what they advertise

- **The tape echo:**
  - the echo bends pitch when its time changes (a slewed read head, `engine.c` around `echo_line_t`);
  - the tape dive, with pressure (9.16);
  - wow and flutter;
  - the 3T head;
  - BBD.
- **The rest:**
  - one-shots, including LASER (5.14);
  - effects that go idle when silent (P1.2, 9.1);
  - FEEL recording and nudge;
  - throws and mutes recorded as motion;
  - "take over by hand": touching a control overrides its recorded motion until the bar line.

## Worth borrowing (roadmap 10.1–10.4, after 9.H)

| # | Idea | From (licence) | Where | Why for Dubwise |
|---|---|---|---|---|
| 10.1 | A synare: a sine with a fast pitch drop and an exponential decay, its own echo send | DUB-BOX (GPL-3.0) | `src/apps/fm1-audio-gateway/dub_core.h`, `dub_synare_t`, `dub_synare_trigger` | The syn-drum "pew" of late-70s dub. A few lines and nearly no CPU; fits as a one-shot or a kit voice |
| 10.2 | A notch at the centre of centred knobs: a few clicks inside a short time to leave 0 | DUB-1 (GPL-3.0) | `firmware/src/app/ui.c`; its MANUAL, centred knobs | Pan, EQ and other centred values don't drift off centre while playing live |
| 10.3 | The hand wins over automation for a few seconds after a touch | RIDDIM ROOTS (GPL-3.0 + exception) | `src/fw/rr_fx.c` (its manual-priority rule) | **Mostly built already:** a touch overrides that control's motion until the bar line. Only the length differs (theirs 4 s) |
| 10.4 | Longer echoes in the same memory: the tape runs at ½, ¼ … speed when the time is too long for the line | KO DUB (GPL-3.0) | `firmware/src/dub_dsp.h`, `dub_delay_samples()` | Today a time too long for the line falls back to the next shorter division. Half speed keeps the time asked, with darker repeats, which suits dub. No RAM |

Each one, if built, gets the usual statement of CPU, RAM and flash cost and its guard tier. Code adapted from these GPL
sources gets credit in the file header and in `CREDITS.md` (CLAUDE.md).

**A reference, not an item.** DUB-CLASH carries Bass Something 2's RE-201 Space Echo and spring tank (MPL-2.0,
`app/engine/echo.c`, `tank.c`). Read it if the hardware test finds Dubwise's spring or echo lacking.

**Not taken:**
- **Riddims and riffs transcribed from records** (sloop-DUB's bank, DUB-1's riffs). They carry a composition
  copyright risk, and the fidelity policy would have to judge them first.
- **Automatic dubbing** (KO DUB's DJ mode, RIDDIM ROOTS' dub engineer, RIDDIM's VERSION, DUB-1's virtual mixer).
  This breaks "nothing plays itself".
- **DJ isolators with kills** (DUB-BOX, DuBStatioN, DUB-CLASH). They are a DJ mixer's tool, not a dub desk's. The
  channel EQ (8.1) and the Big Knob cover the desk's version.
- **Gesture scoring and audio BPM detection** (DUB-CLASH). Interesting, but outside the instrument.
