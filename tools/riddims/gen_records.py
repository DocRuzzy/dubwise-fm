#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Dubwise FM contributors
"""Roadmap 10.7: the records' riddims, from sloop-DUB's riddim database, as Dubwise riddims.

The source is tools/riddims/sloop_riddims_db.js, a copy of altessproduction/sloop-dub-fm1's tools/riddims_db.js (GPL-3.0-only,
commit 0a7a47c, 2026-11-20), the data of its "Riddim Collection" page. By its own notes it holds the 38 riddims of "The
Riddim Real Book (Tab)", the 36 of a "RIDDIM MIDI" pack and Sleng Teng (Jammy's, 1985): bass lines as notes, drums (the
riddim's own pattern where known, else its style's), and for 38 of them the accompaniment's tracks (skank, chords, organ,
guitar, melody, brass, sax). The owner's decision (2026-12-24): borrowed as they are, credited, and easy to take out
(app/engine/riddim.h DW_RECORD_RIDDIMS 0).

Writes:
  app/engine/riddim_rec.h   the table (do not edit by hand: run this again)
  docs/riddims-records.md   every riddim with its credits, for the manual

Per riddim: the drums (1 or 2 bars: kick; rim from the snare and the rim shot; hats closed, ghost and open), the bass
line (up to 4 bars; longer ones cut to their first 4), the skank's and the organ's rhythm from the accompaniment
(skank or guitar; organ or chords), the lead from a melody, brass or sax track, and the chord lane: from the
accompaniment's notes bar by bar where there are any, else the page's chord list one a bar, else the bass's commonest
note as a minor chord. Notes stay where the transcriptions put them (each riddim in its own key)."""
import json
import re
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / "tools/riddims/sloop_riddims_db.js"
OUT_H = ROOT / "app/engine/riddim_rec.h"
OUT_MD = ROOT / "docs/riddims-records.md"
MAXBARS = 4
NAMES = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}
CHORD_MIN, CHORD_MAJ, CHORD_7, CHORD_M7, CHORD_MAJ7 = 0, 1, 2, 3, 4   # params.h
CHORD_ROLES = ("skank", "guitar", "chords", "organ")
SKANK_ROLES = ("skank", "guitar")
ORGAN_ROLES = ("organ", "chords")
LEAD_ROLES = ("melody", "brass", "sax")


def load():
    t = SRC.read_text(encoding="utf-8")
    return json.loads(t[t.index("{"):t.rindex("}") + 1])


def short(name):
    """A name for the 12 characters of the STEPS page's footer, cut at a word."""
    n = re.sub(r"[^A-Z0-9 ']", "", name.upper()).replace("'", "")
    n = re.sub(r"^THE ", "", n)
    if len(n) <= 12:
        return n
    out = ""
    for w in n.split():
        if len((out + " " + w).strip()) > 12:
            break
        out = (out + " " + w).strip()
    return out or n[:12]


def chord_token(tok):
    """'Am' 'Bb' 'Dm7' 'C#m' 'G' -> a chord lane code (root x 8 + type), or None."""
    tok = re.sub(r"\(.*?\)", "", tok).strip()
    m = re.match(r"^([A-G])([#b]?)(maj7|m7|m|7)?$", tok)
    if not m:
        return None
    root = (NAMES[m.group(1)] + (1 if m.group(2) == "#" else -1 if m.group(2) == "b" else 0)) % 12
    q = {"m": CHORD_MIN, "m7": CHORD_M7, "7": CHORD_7, "maj7": CHORD_MAJ7, None: CHORD_MAJ}[m.group(3)]
    return root * 8 + q


def chord_of(notes):
    """A bar's notes (MIDI numbers) -> the chord they spell best (root x 8 + type), or None."""
    pcs = {n % 12 for n in notes}
    if not pcs:
        return None
    best = None
    for r in sorted(pcs):
        for q, iv in ((CHORD_MIN, (0, 3, 7)), (CHORD_MAJ, (0, 4, 7)), (CHORD_M7, (0, 3, 7, 10)), (CHORD_7, (0, 4, 7, 10))):
            hit = sum(1 for i in iv if (r + i) % 12 in pcs)
            miss = len(pcs - {(r + i) % 12 for i in iv})
            score = hit * 2 - miss - (0.5 if len(iv) == 4 else 0)
            if best is None or score > best[0]:
                best = (score, r * 8 + q)
    return best[1]


def bars_of(track, nbars):
    out = []
    for b in range(nbars):
        out.append(track[b % len(track)] if track else [])
    return out


def steps(bars, maxbars=MAXBARS):
    """[[step, note, len], ...] a bar -> {absolute step: note}, up to maxbars."""
    s = {}
    for b, bar in enumerate(bars[:maxbars]):
        for ev in bar:
            st = b * 16 + int(ev[0])
            if 0 <= ev[0] < 16 and st not in s:
                s[st] = int(ev[1])
    return s


def mask(steps_set, n):
    words = [0, 0]
    for st in steps_set:
        if st < n:
            words[st // 32] |= 1 << (st % 32)
    return words


def riddim(r, styles):
    d = r.get("drm") or styles[r["st"]]
    dbars = min(2, max(len(v) for v in d.values()))
    def dsteps(keys):
        out = set()
        for k in keys:
            for b, bar in enumerate(d.get(k, [])[:dbars]):
                out |= {b * 16 + s for s in bar}
        return out
    kick, rim = dsteps(["k"]), dsteps(["s", "rm"])
    hatc, hatg, hato = dsteps(["hc"]), dsteps(["hcg"]), dsteps(["ho"])
    bbars = min(MAXBARS, len(r["bars"]))
    bass = steps(r["bars"])
    ex = {}
    for e in r.get("ex", []):
        ex.setdefault(e["r"], e["bars"])
    skank_t = next((ex[k] for k in SKANK_ROLES if k in ex), None)
    organ_t = next((ex[k] for k in ORGAN_ROLES if k in ex), None)
    lead_t = next((ex[k] for k in LEAD_ROLES if k in ex), None)
    chord_t = next((ex[k] for k in CHORD_ROLES if k in ex), None)
    # the chord lane
    lane, how = [], ""
    if r.get("ch"):                              # the page's own chord list first: written by a person
        toks = [chord_token(t) for t in r["ch"].split("·")]
        toks = [t for t in toks if t is not None][:8]
        if toks:
            lane, how = toks, "from the chord list"
    if not lane and chord_t:
        n = min(MAXBARS, len(chord_t))
        for bar in chord_t[:n]:
            lane.append(chord_of([ev[1] for ev in bar]))
        how = "from the accompaniment's notes"
    if not lane or None in lane:
        lane = []
        for b in range(bbars):
            pcs = Counter(n % 12 for st, n in bass.items() if st // 16 == b)
            if pcs:
                lane.append(pcs.most_common(1)[0][0] * 8 + CHORD_MIN)
        lane = lane or [9 * 8 + CHORD_MIN]
        how = "from the bass (minor: a guess)"
    sbars = min(MAXBARS, len(skank_t)) if skank_t else 1
    obars = min(MAXBARS, len(organ_t)) if organ_t else 1
    skank = set(steps(skank_t).keys()) if skank_t else None
    organ = set(steps(organ_t).keys()) if organ_t else None
    lbars = min(MAXBARS, len(lead_t)) if lead_t else 0
    lead = steps(lead_t) if lead_t else {}
    return {
        "name": short(r["n"]), "full": r["n"], "aka": r.get("a", ""), "label": r.get("lb", ""), "year": r.get("y") or "",
        "style": r["st"], "bpm": r.get("bpm", []), "dbars": dbars, "kick": kick, "rim": rim, "hatc": hatc, "hatg": hatg,
        "hato": hato, "bbars": bbars, "bass": bass, "cut": len(r["bars"]) > MAXBARS, "sbars": sbars, "skank": skank,
        "obars": obars, "organ": organ, "lbars": lbars, "lead": lead, "lane": lane[:8], "how": how,
    }


def c_bytes(d, n):
    return ", ".join(str(d.get(i, 0)) for i in range(n))


def write_h(rs, gen):
    L = ["/* SPDX-License-Identifier: GPL-3.0-only",
         " * Generated by tools/riddims/gen_records.py from tools/riddims/sloop_riddims_db.js (altessproduction/sloop-dub-fm1,",
         f" * GPL-3.0-only; its riddim page of {gen}): the records' riddims (roadmap 10.7). Do not edit by hand: run the",
         " * generator again. Credits: docs/riddims-records.md. The compositions are their authors'; the transcriptions are",
         " * \"The Riddim Real Book (Tab)\"'s and a \"RIDDIM MIDI\" pack's, as sloop-DUB carries them. */",
         "/* (no #pragma once: riddim.h includes it for the count, riddim.c again with RIDDIM_REC_TABLES for the tables) */",
         "#ifndef RIDDIM_REC_N", f"#define RIDDIM_REC_N {len(rs)}u", "#endif", "#ifdef RIDDIM_REC_TABLES", ""]
    for i, r in enumerate(rs):
        L.append(f"static const int8_t REC_BASS_{i}[{r['bbars'] * 16}] = {{{c_bytes(r['bass'], r['bbars'] * 16)}}};")
        if r["lbars"]:
            L.append(f"static const int8_t REC_LEAD_{i}[{r['lbars'] * 16}] = {{{c_bytes(r['lead'], r['lbars'] * 16)}}};")
    L.append("")
    L.append("static const rec_t REC[RIDDIM_REC_N] = {")
    for i, r in enumerate(rs):
        def m(s, n):
            if s is None:
                return "{0u, 0u}"
            w = mask(s, n)
            return f"{{0x{w[0]:08X}u, 0x{w[1]:08X}u}}"
        lane = ", ".join(str(c) for c in r["lane"])
        L.append(f"    {{\"{r['name']}\", {r['dbars']}, {m(r['kick'], 32)}, {m(r['rim'], 32)}, {m(r['hatc'], 32)}, "
                 f"{m(r['hatg'], 32)}, {m(r['hato'], 32)}, {r['bbars']}, REC_BASS_{i}, "
                 f"{r['sbars'] if r['skank'] is not None else 0}, {m(r['skank'], 64)}, "
                 f"{r['obars'] if r['organ'] is not None else 0}, {m(r['organ'], 64)}, "
                 f"{r['lbars']}, {'REC_LEAD_' + str(i) if r['lbars'] else '0'}, {len(r['lane'])}, {{{lane}}}}},"
                 f"   /* {r['full']} */")
    L.append("};")
    L.append("#endif")
    OUT_H.write_text("\n".join(L) + "\n")


def write_md(rs, gen):
    names = ["C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"]
    q = {0: "m", 1: "", 2: "7", 3: "m7", 4: "maj7"}
    L = ["# The records' riddims (roadmap 10.7)", "",
         "Seventy-five riddims from the records, on the STEPS page's KNOB 4 after ONE DROP … SATTA. Each loads its drums, its",
         "bass line, the skank's and organ's rhythm, a melody where there is one, and its chords into the chord lane.", "",
         "**Where they come from.** sloop-DUB's riddim bank (altessproduction/sloop-dub-fm1, GPL-3.0-only, its page of "
         f"{gen}), which by its own notes holds the 38 riddims of *The Riddim Real Book (Tab)*, the 36 of a \"RIDDIM MIDI\"",
         "pack and Sleng Teng. Dubwise carries them as sloop-DUB does, credited; the compositions are their authors' and the",
         "transcriptions their makers'. No audio from any record. They're here to study and play: listen to the originals.",
         "A rights holder who wants one out: open an issue on DocRuzzy/dubwise-fm and it goes.", "",
         "**What to expect.** The bass lines are transcriptions, not the records: a note may be off here and there. Bass lines",
         "over four bars are cut to their first four. The chords are worked out (the column says how); a chord list with more",
         "chords than the bass has bars gets one chord a bar.", "",
         "| # | On the FM-1 | Riddim | Label | Year | Style | BPM | Bars (bass) | Chords | How |",
         "| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |"]
    for i, r in enumerate(rs):
        bpm = "–".join(str(b) for b in dict.fromkeys(r["bpm"])) if r["bpm"] else ""
        ch = " ".join(names[c // 8] + q.get(c % 8, "") for c in r["lane"])
        full = r["full"] + (f" ({r['aka']})" if r["aka"] else "")
        L.append(f"| {i + 1} | {r['name']} | {full} | {r['label']} | {r['year']} | {r['style']} | {bpm} | "
                 f"{r['bbars']}{' (cut)' if r['cut'] else ''} | {ch} | {r['how']} |")
    OUT_MD.write_text("\n".join(L) + "\n")


def main():
    j = load()
    rs = [riddim(r, j["drums"]) for r in j["list"]]
    names = Counter(r["name"] for r in rs)
    dup = [n for n, c in names.items() if c > 1]
    if dup:
        sys.exit(f"gen_records: names not unique on the FM-1: {dup}")
    write_h(rs, j.get("gen", ""))
    write_md(rs, j.get("gen", ""))
    print(f"gen_records: {len(rs)} riddims -> {OUT_H.relative_to(ROOT)}, {OUT_MD.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
