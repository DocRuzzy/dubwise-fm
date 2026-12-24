# Plan: a versioned settings object (9.H4) and factory sounds that follow a new version (9.H8)

**Status: approved by the owner and built (2026-12-24, v0.9).** `settings2.txt` and `factoryfollow.txt` are the
tests. Two details differ from the text below, neither changing what a player sees:

- `SND2` keeps the values first and its new fields after them (not a header before), so the old `SND1` record is a
  prefix of it and loads with no second struct.
- A factory patch's id is the CRC-16 of its channel and name, not a number written in its table. It holds through a
  reordered list; a patch renamed later needs an alias line (`pl_fid`, patches.c). `pl_ids_unique` checks no two
  patches of a channel collide.
- The message counts only channels whose sound changed, and SAVE lights (the save still holds the old values).

As approved: Both change a stored format, so the rule in `CLAUDE.md`
applies: what changes, the version bump, the converter for old saves, and the test that loads an old save.

Why now: after 1.0 people's saves exist, and each later change needs a converter. These two set the formats that
later versions can add to without one.

## Part 1. The settings object (9.H4)

### What is there now

`OBJ_SETTINGS` holds `settings_t` (app.c), magic `DUB@`, a fixed C struct:

- the tempo, the launch quantise, the DUB page's four knobs, the Big Knob's place;
- `setup[P_NGLOBAL]`: the globals by their parameter id (29 of them from `P_LEAD` on);
- the chord lane (16 bytes);
- `fx[32]`: the FX page's 29 parameters, in the order of a table in the code.

Three things make it fragile:

1. **Its size is its version.** A load whose size isn't `sizeof(settings_t)` falls back to the defaults. A new global
   grows `P_NGLOBAL` and so the struct: every user's settings would reset, silently.
2. **So new settings went into spare bytes.** The Dice's line is in a byte that was padding. The seven knob colours
   and the Big Knob's resonance are packed into bits of the last three `fx` bytes. There are no spare bytes left
   worth the name.
3. **Values are bytes.** A setting over 255 or below 0 doesn't fit without another special case.

### The new format: `DST2`, a list of (id, value)

```
header  4 B   magic "DST2"
        2 B   version (1)
        2 B   count n
entries n x   2 B id, 2 B value (int16)
tail    2 B   CRC-16 of everything before it
```

- **An id is the parameter's id** in the one id space (`params.h`, append only): the tempo is `P_TEMPO`, a chord
  lane bar is `P_CHORD0 + bar`. Settings that aren't parameters (the knob colours) get ids from a reserved range,
  `0x7F00` up, listed in one table.
- **What is written:** every setting the old struct kept, each as one entry. About 85 entries: 350 bytes
  (the store's object limit is 3,840).
- **Loading:** an entry whose id this firmware knows is set (clamped to its range, as today). An id it doesn't know
  is skipped. A setting with no entry takes its default. So:
  - a new setting in a later version: no converter, old saves load, the new setting starts at its default;
  - a save from a newer firmware on an older one: what the older one knows loads; the rest is dropped at its next
    save (said once on the screen: "NEWER SETTINGS: SOME IGNORED").
- **A bad CRC or magic:** the defaults, as today.

### The converter

At a load, `OBJ_SETTINGS` with the magic `DUB@` and the old size is read with the old struct (kept in the code as
`settings_v1_t`, with its `fx` table and the packed colour bits frozen as they are today) and applied. Nothing is
written until the next SAVE or autosave, which writes `DST2`. So an FM-1 that goes back to an older firmware before
saving still has its old settings.

Going back after saving: the older firmware sees a magic it doesn't know and starts from the defaults (the project,
sounds, patterns and patches are untouched: they are other objects). The backup tool's `.dwb` files hold objects
whole, so an old backup restores through the same converter.

### What does not change

Slots (`DSL5`), scenes, patterns, the song, the patch library, the desk object, the one-shots, SysEx dumps. A slot
already keeps a project's parameters by id.

### Cost

- RAM: about 150 B less (`settings_t set` goes: the control side's values are the source; the object is built in
  the pattern store's buffer at a save, as the desk's is).
- Flash: about +0.6 KB (the reader, the old struct's converter). CPU: none (main loop, at boot and at a save).

### Tests (`settings2.txt`, and the old ones unchanged)

1. `oldsettings` (a host command, as `oldsave`, `oldslot4`): writes a `DUB@` record with every field off its
   default, restarts; every value is expected, the knob colours and the Big Knob's resonance included. SAVE, restart:
   the same values, and the object now reads `DST2`.
2. An entry with an unknown id and one out of range: the first skipped, the second clamped, the rest loaded.
3. A wrong CRC: the defaults.
4. `fixture_v03.txt` (a real v0.3 save) still passes.

## Part 2. Factory sounds that follow a new version (9.H8)

### The problem

`OBJ_SOUND` (`SND1`) keeps every voice parameter of all eight channels as values. When a release retunes a factory
patch (v0.4.3 took the demo's lead from 88 to 62), someone whose channel sits on that patch, never touched, keeps
the old sound for ever, because their save can't say "this was the factory patch, unedited".

### The change: `SND2` says where each channel's sound came from

```
header  4 B   magic "SND2"
        2 B   factory content version at the save (FACTORY_VER)
        8 x 2 B   per channel: the factory patch's id it holds unedited, or 0 (edited, or a user patch)
values        as SND1
```

- **A factory patch gets a fixed 16-bit id** in its table (it keeps it if the patch is renamed or the list is
  reordered). The kits' voices and INIT have ids too.
- **`FACTORY_VER`** is a number bumped by any release that changes a factory patch, a kit or a voice default.
- **At a save:** a channel whose sound equals a factory patch exactly records that patch's id; otherwise 0.
- **At a load:** if the save's factory version is older than the firmware's, each channel with an id loads that
  patch as the firmware has it now. A channel with 0, or an id that no longer exists, loads its saved values. Said
  once: "FACTORY SOUNDS UPDATED: n CHANNELS".
- **The converter:** `SND1` loads as today. At its first save it becomes `SND2`, each channel compared with the
  current factory patches (equal: its id; else 0). So sounds retuned between an old save and 1.0 are not updated
  backwards: only what is unedited from 1.0 on follows.

### What follows, and what doesn't (the owner's decision)

| | Recommended | Why |
| --- | --- | --- |
| A channel's sound on an unedited factory patch or kit voice | **Follows** | The case 9.H8 names. |
| User patches (the library's 16 a channel), edited sounds | Never | The player's own. |
| Patterns from a riddim template, never edited | **Stay as saved** | A project's notes are its music; a corrected riff reaching into a saved song is a surprise. A corrected template is there to load again. |
| Settings never changed, when a default changes | **Stay as saved** (Part 1 writes every setting) | A desk that behaves differently after an update, with nothing touched, is worse than a stale default. |
| Scenes and slots | Stay as saved | They are snapshots: holding what was heard is their purpose. |
| The demo and UK STEPPERS | Already follow | They are built from the code at each load. |

### Cost

RAM 20 B, flash about +0.5 KB, no CPU.

### Tests (`factoryfollow.txt`)

1. A save with channel 6 on a factory patch unedited and channel 4 edited, its factory version set one lower, and
   the factory table's test double changed: channel 6 loads the new values, channel 4 its saved ones.
2. An id that no longer exists: the saved values.
3. `oldsound` (`SND1`) loads as before; saved, it reads `SND2` with the right ids.
4. The same factory version: nothing is replaced.

## Questions for the owner

1. **Part 1 as written?** (A list of ids and values; old saves converted at their first save.)
2. **Part 2's table:** sounds follow; patterns, settings, scenes and slots stay. Or should unedited settings or
   template patterns follow too?
3. **Order:** both before 1.0, Part 1 first (the SIMPLE setting, 9.H3, is the first new setting to use it).
