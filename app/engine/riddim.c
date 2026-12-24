/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Dubwise FM contributors */
/* riddim.h. The templates are the mastery guide's D1 grids, 16 steps (one bar of 4/4, "1" = step 1). */
#include "riddim.h"

#if DW_RECORD_RIDDIMS
#define RIDDIM_REC_TABLES                        /* (10.7: the records' riddims, generated) */
#include "riddim_rec.h"

static const rec_t *rec_of(int32_t t)            /* 10.7: a record riddim, 0 for the built-in ones */
{
    return t >= TPL_REC0 && t < TPL_N ? &REC[t - TPL_REC0] : 0;
}
#else
static const rec_t *rec_of(int32_t t) { (void)t; return 0; }   /* (taken out: none) */
#endif

const char *template_name(int32_t t)
{
    static const char *const N[TPL_REC0] = {"ONE DROP", "ROCKERS", "STEPPERS", "FLYERS", "UK STEPPERS", "FOUR FLOOR", "NILE", "ZION",
                                            "SATTA"};
    return rec_of(t) ? rec_of(t)->name : t >= 0 && t < TPL_REC0 ? N[t] : "";
}

int8_t default_note(uint32_t ch)
{
    static const int8_t N[NCH] = {36, 37, 42, 33, VOICING_MID, VOICING_MID, 69, 60};   /* chord channels: a voicing */
    return ch < NCH ? N[ch] : 60;
}

uint32_t lvl_vel(uint32_t lvl)
{
    static const uint8_t V[LVL_N] = {0, 48, 96, 127};
    return lvl < LVL_N ? V[lvl] : 0;
}

/* a bar as text, one char a step: '.' off, 'g' ghost, 'x' normal, 'X' accent; hats: 'o' / 'O' open */
typedef struct {
    const char *kick, *rim, *hat;
    int8_t bass[16];                             /* 0: no step */
    const char *skank, *organ;                   /* 0: the reggae ones (SKANK, BUBBLE) */
    const int8_t *riff;                          /* 10.7: a bass line of bars x 16 steps in place of bass[] (0: none) */
    uint8_t bars;
} tpl_t;
/* 10.7: the records' bass riffs, as DUB-1 measured them (Santiago Begueria, sbegueria/fm1-dub firmware/src/dsp/amb.c,
 * GPL-3.0-only: its RIFF table and notes, "measured, not heard: to be checked by ear"), written here in A, Dubwise's
 * key, a semitone at a time as the records have them; the drums a one drop under them (the records' own drums aren't
 * part of the riff). 0: no step. Credits: CREDITS.md and the manual. */
static const int8_t NILE[32] = {                 /* Augustus Pablo, "East of the River Nile" (1977): the root, a minor
                                                  * third up twice; the root, a fifth down twice (F minor there) */
    0, 0, 0, 0, 33, 0, 0, 0, 36, 0, 36, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 33, 0, 0, 0, 28, 0, 28, 0, 0, 0, 0, 0};
static const int8_t ZION[64] = {                 /* Mad Professor, "Zion": the riff round the fifth under the root (D
                                                  * minor there, a fourth down here) */
    0, 0, 0, 0, 0, 0, 0, 0, 28, 0, 28, 0, 31, 0, 31, 0,
    28, 0, 0, 0, 28, 0, 31, 0, 33, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 33, 0, 31, 0, 29, 29, 28, 0,
    26, 0, 0, 0, 26, 0, 28, 0, 33, 0, 0, 0, 0, 0, 0, 0};
static const int8_t SATTA[64] = {                /* Augustus Pablo, "Satta" (his version of the Abyssinians' "Satta
                                                  * Massagana"): resting on the one, the phrase in the bar's second half,
                                                  * on A (the record between Ab and A) */
    0, 0, 0, 0, 0, 0, 0, 28, 0, 33, 0, 33, 0, 33, 0, 0,
    0, 31, 0, 0, 0, 0, 0, 37, 0, 40, 0, 40, 0, 40, 0, 0,
    0, 0, 0, 0, 0, 0, 28, 28, 33, 33, 0, 33, 0, 33, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 28, 0, 33, 0, 33, 0, 33, 0, 0};
static const char SKANK[] = "....x.......x...";
static const char BUBBLE[] = "..lh..lh..lh..lh";

static const tpl_t TPL[TPL_REC0] = {
    /* one drop: kick and cross-stick on beat 3 only; hats in eighths */
    {"........X.......", "........X.......", "x.x.x.x.x.x.x.x.",
     {0, 0, 33, 33, 0, 0, 36, 0, 0, 0, 40, 38, 0, 0, 36, 0}, 0, 0},
    /* rockers: kick on 1 and 3 with a pickup, rim on 3 with Sly's double tap, busier hats */
    {"X.......X.....x.", ".......gX.......", "x.xgx.xgx.xgx.xg",
     {0, 0, 33, 0, 33, 0, 36, 0, 0, 0, 40, 0, 38, 0, 36, 31}, 0, 0},
    /* steppers: kick on every beat, rim on 3, hats on the off-beats */
    {"X...X...X...X...", "........X.......", "..x...x...x...x.",
     {33, 0, 0, 33, 0, 0, 36, 0, 33, 0, 0, 40, 0, 38, 0, 0}, 0, 0},
    /* flyers: the flying cymbal: open on the "and", choked by a closed hit on the beat; one drop underneath */
    {"........X.......", "........X.......", "x.o.x.o.x.o.x.o.",
     {0, 0, 33, 33, 0, 0, 36, 0, 0, 0, 40, 38, 0, 0, 36, 0}, 0, 0},
    /* UK steppers (P3.4; the mastery guide's sound-system branch, Shaka onwards): the kick on every beat, the snare
     * on 3 only (half time over it), hats on the off-beats with sixteenth ghosts, a rolling sub line, the skank
     * chopping every off-beat; no bubble */
    {"X...X...X...X...", "........X.......", "g.x.g.x.g.x.g.x.",
     {33, 0, 0, 33, 0, 0, 33, 0, 36, 0, 0, 36, 0, 0, 40, 38}, "..x...x...x...x.", "................"},
    /* FOUR FLOOR (9.H3: a neutral start for players outside reggae): the kick on every beat, a clap on 2 and 4,
     * off-beat hats, the bass on the off-beat eighths (the root, the fifth to turn the bar), chord stabs in the
     * skank's channel on a dotted figure; no bubble. The desk, the throws and the echo do the rest */
    {"X...X...X...X...", "....X.......X...", "..x...x...x...x.",
     {0, 0, 33, 0, 0, 0, 33, 0, 0, 0, 33, 0, 0, 0, 40, 33}, "...x..x...x..x..", "................"},
    /* 10.7: the records' riffs over a one drop (the bass line two or four bars, its pattern that long) */
    {"........X.......", "........X.......", "x.x.x.x.x.x.x.x.", {0}, 0, 0, NILE, 2},
    {"........X.......", "........X.......", "x.x.x.x.x.x.x.x.", {0}, 0, 0, ZION, 4},
    {"........X.......", "........X.......", "x.x.x.x.x.x.x.x.", {0}, 0, 0, SATTA, 4},
};

uint32_t template_len(int32_t t, uint32_t ch)
{
    const rec_t *r = rec_of(t);
    const tpl_t *p = &TPL[t >= 0 && t < TPL_REC0 ? t : 0];
    if (r)                                       /* 10.7: each part its own bars */
        return ch == CH_KICK || ch == CH_SNARE || ch == CH_HATS ? r->dbars * 16u
               : ch == CH_BASS ? r->bbars * 16u
               : ch == CH_SKANK ? (r->sbars ? r->sbars : 1u) * 16u
               : ch == CH_ORGAN ? (r->obars ? r->obars : 1u) * 16u
               : ch == CH_LEAD && r->lbars ? r->lbars * 16u : 0u;
    return ch == CH_BASS && p->riff ? p->bars * 16u : 0u;
}

uint32_t template_chans(int32_t t)
{
    const rec_t *r = rec_of(t);
    uint32_t m = (1u << CH_KICK) | (1u << CH_SNARE) | (1u << CH_HATS) | (1u << CH_BASS) | (1u << CH_SKANK)
                 | (1u << CH_ORGAN);
    return r && r->lbars ? m | (1u << CH_LEAD) : m;
}

int template_lane(int32_t t, uint8_t *codes)
{
    const rec_t *r = rec_of(t);
    uint32_t i;
    if (!r)
        return 0;
    for (i = 0; i < r->lane_n && i < 8u; i++)
        codes[i] = r->lane[i];
    return (int)r->lane_n;
}

static int bit(const uint32_t *w, uint32_t i) { return (int)(w[(i >> 5) & 1u] >> (i & 31u) & 1u); }

static void rec_fill(const rec_t *r, uint32_t ch, step_t *dst)   /* 10.7: a record riddim's part, its bars over and over */
{
    uint32_t i;
    for (i = 0; i < NSTEPS; i++) {
        uint32_t d = i % (r->dbars * 16u), b = i % (r->bbars * 16u);
        dst[i].lvl = LVL_OFF;
        dst[i].note = default_note(ch);
        dst[i].off = 0;
        dst[i].gate = 0;
        if (ch == CH_KICK && bit(r->kick, d))
            dst[i].lvl = LVL_NORMAL;
        else if (ch == CH_SNARE && bit(r->rim, d))
            dst[i].lvl = LVL_NORMAL;
        else if (ch == CH_HATS) {
            if (bit(r->hato, d)) {
                dst[i].lvl = LVL_NORMAL;
                dst[i].note = 46;
            } else if (bit(r->hatc, d)) {
                dst[i].lvl = LVL_NORMAL;
                dst[i].note = 42;
            } else if (bit(r->hatg, d)) {
                dst[i].lvl = LVL_GHOST;
                dst[i].note = 42;
            }
        } else if (ch == CH_BASS && r->bass[b]) {
            dst[i].lvl = LVL_NORMAL;
            dst[i].note = r->bass[b];
        } else if (ch == CH_SKANK) {             /* its rhythm, or the reggae one (2 and 4) */
            if (r->sbars ? bit(r->skank, i % (r->sbars * 16u)) : SKANK[i % 16u] == 'x')
                dst[i].lvl = LVL_NORMAL;
        } else if (ch == CH_ORGAN && r->obars && bit(r->organ, i % (r->obars * 16u))) {
            dst[i].lvl = LVL_NORMAL;
            dst[i].note = VOICING_LO;
        } else if (ch == CH_LEAD && r->lbars && r->lead[i % (r->lbars * 16u)]) {
            dst[i].lvl = LVL_NORMAL;
            dst[i].note = r->lead[i % (r->lbars * 16u)];
        }
    }
}

static uint8_t lvl_of(char c)
{
    return c == 'X' || c == 'O' ? LVL_ACCENT : c == 'x' || c == 'o' ? LVL_NORMAL : c == 'g' ? LVL_GHOST : LVL_OFF;
}

void template_fill(int32_t t, uint32_t ch, step_t *dst)
{
    uint32_t i;
    const tpl_t *p = &TPL[t >= 0 && t < TPL_REC0 ? t : 0];
    if (rec_of(t)) {
        rec_fill(rec_of(t), ch, dst);
        return;
    }
    for (i = 0; i < NSTEPS; i++) {
        uint32_t k = i % 16u;
        dst[i].lvl = LVL_OFF;
        dst[i].note = default_note(ch);
        dst[i].off = 0;
        dst[i].gate = 0;
        if (ch == CH_KICK)
            dst[i].lvl = lvl_of(p->kick[k]);
        else if (ch == CH_SNARE)
            dst[i].lvl = lvl_of(p->rim[k]);
        else if (ch == CH_HATS) {
            dst[i].lvl = lvl_of(p->hat[k]);
            dst[i].note = p->hat[k] == 'o' || p->hat[k] == 'O' ? 46 : 42;
        } else if (ch == CH_BASS && p->riff) {    /* 10.7: a riff, its bars over and over to NSTEPS */
            int8_t nt = p->riff[i % (p->bars * 16u)];
            if (nt) {
                dst[i].lvl = LVL_NORMAL;
                dst[i].note = nt;
            }
        } else if (ch == CH_BASS && p->bass[k]) {
            dst[i].lvl = LVL_NORMAL;
            dst[i].note = p->bass[k];
        } else if (ch == CH_SKANK) {             /* the skank on 2 and 4 (D2), a chop */
            dst[i].lvl = lvl_of((p->skank ? p->skank : SKANK)[k]);
        } else if (ch == CH_ORGAN) {             /* the bubble: low on the off-beat eighths, high on the sixteenth after */
            const char *o = p->organ ? p->organ : BUBBLE;
            dst[i].lvl = o[k] == '.' ? LVL_OFF : o[k] == 'h' ? LVL_GHOST : LVL_NORMAL;
            dst[i].note = o[k] == 'h' ? VOICING_HI : VOICING_LO;
        }
    }
}
