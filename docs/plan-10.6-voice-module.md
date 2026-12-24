# Plan: a loadable voice module in a channel (10.6)

**Status: for the owner's decision (2026-12-24). No code. Recommended: after 1.0, and after 10.5.**

## What it is

Someone else's synthesis code, built on a computer, loaded while stopped into one channel in place of its built-in
voice. Where 10.5 loads recordings, this loads an instrument that is computed: a different organ, a string machine,
a drum voice.

## Why it is much harder than 10.5

| | 10.5, samples | 10.6, code |
| --- | --- | --- |
| A bad file | A bad sound | **A crash, or a frozen FM-1.** Native code can't be checked for what it will do, only that it is whole. |
| Where it runs | Our player | From the flash, at a fixed address it was built for, with RAM at a fixed address too |
| What an author needs | WAV files and one script | The JieLi compiler, our header, a host build to test with |
| Memory | The pool block chosen in 10.5 | A reserved block of pool (8–16 KB) that is the module's alone, used or not |
| CPU | Known, small | Unknown: must be measured and enforced while it runs |
| Our promise | None beyond the format | **A binary interface kept stable for good:** every change after 1.0 must not break loaded modules |

## How it would work

- **The interface (ABI 1):** a header (`dw_voice.h`): a magic, the ABI's version, the module's size and CRC, the RAM
  it wants, and four entry points as the built-in voices have them (`voices.c`): configure from its 32 fields,
  note on, note off, render n mono samples at 44.1 kHz. It may call nothing of ours but a small table of maths
  helpers passed to it. Floats only.
- **Where it lives:** the 56 KiB free in the flash window the one-shots use; it is built for that address. Its RAM
  is a fixed block of pool, cleared before it starts.
- **Before anything of it runs:** the header, size, CRC and ABI are checked. A module for another ABI is refused by
  name.
- **While it runs:** its render is timed every block. Over its budget (its channel's share, say 8 % of a block) for
  several blocks: it is switched off until the next load and the built-in voice plays, said on the screen. The
  guard tiers hold.
- **If it crashes:** fm1-base restarts the FM-1 and keeps a crash record. A flag set before the module's first
  call and cleared after a clean block means the restart finds "the module was running" and comes up with it
  switched off. So a bad module costs one restart, not a bricked desk.
- **fm1-dock's `.dock` instruments** can't load as they are (each is linked to a 272 KiB RAM block we use for the
  echo, spring and motion). A header modelled on its `hb_module.h` would make porting their GPL instruments a
  rebuild, with credit.

## What it costs us

- Pool: 8–16 KB reserved for good (with 10.5's option A that leaves under 10 KB free: one or the other, or memory
  freed first).
- Flash: the window above; about 3 KB of loader code. RAM: ~0.2 KB.
- A host and browser build of the same interface, so a module can be tested in the simulator.
- Documentation, an example module, and the interface kept stable from then on.

## Recommendation

1. **Not before 1.0.** It is the one item on the list that can make the FM-1 restart in a player's hands by loading
   a file, and it commits us to an interface for good.
2. **10.5 first.** Most of "I'd like another instrument here" is met by samples, with none of these risks.
3. **If you want it after that:** build ABI 1 with one module of our own (the melodica moved out into a module is
   the honest test of the interface), ship it marked experimental, and open it to others only once it has held on
   real FM-1s.

## Questions for the owner

1. Agree to hold this until after 1.0 and after 10.5?
2. If it is built: is 8 KB of RAM a module enough for the instruments you imagine people loading, or should the
   reserve be 16 KB (and 10.5 take option B or C)?
