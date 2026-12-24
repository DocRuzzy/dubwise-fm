# The records' riddims (roadmap 10.7)

- `sloop_riddims_db.js`: a copy of **sloop-DUB**'s riddim database, `tools/riddims_db.js` in
  [altessproduction/sloop-dub-fm1](https://github.com/altessproduction/sloop-dub-fm1) (GPL-3.0-only), commit `0a7a47c`
  (2026-11-20): the data of its "Riddim Collection" page. By its own notes it holds the 38 riddims of *The Riddim Real
  Book (Tab)*, the 36 of a "RIDDIM MIDI" pack, and Sleng Teng (Jammy's, 1985). Kept here unchanged so the table can be
  made again from source.
- `gen_records.py`: makes `app/engine/riddim_rec.h` (the table the firmware carries) and `docs/riddims-records.md` (every
  riddim with its credits). Run it after changing the database or the conversion: `python3 tools/riddims/gen_records.py`.

The owner's decision (2026-12-24): borrowed as sloop-DUB carries them, credited, and easy to take out. To take them all
out, build with `DW_RECORD_RIDDIMS` 0 (`app/engine/riddim.h`): the list ends at SATTA and the table isn't compiled. To
take one out, delete its entry from the database and run the generator.

The compositions are their authors'. A rights holder who wants a riddim out: open an issue on DocRuzzy/dubwise-fm.
