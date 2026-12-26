/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Dubwise FM contributors */
/* Song slots (2026-11 review): four saved projects beside the one SAVE keeps. A project is everything a song needs to
 * sound as it did: the desk and the effects, the sounds, the key and the chord lane, the patterns (four a channel), the
 * 16 scenes, the song (512 bars) and its motion. The device's own preferences (the runway, the screen saver,
 * MIDI clock, the guard ...) stay as they are.
 * SETUP: SAVE TO SLOT and LOAD SLOT; KNOB 2 picks the slot (1-4), the SAVE button does it. Stopped only: a flash write
 * stops the sound for a moment. A loaded project is the current one (SAVE keeps it as that).
 * Each slot is 32 KiB of the flash's data area (two free runs: 0x97000 and 0xBD000), a header written last (a save
 * cut short reads as empty), then the parameters, the patterns' settings and steps, the scenes, the song, and the
 * motion (its counts, then its moves, 2,920 at most). A slot saved before the session (DSL1: one pattern a channel,
 * scenes with copies) loads as patstore.c converts an old save. Part of the unity build: dub.c includes it. */

#define NSLOTS 4u
#define SLOT_BYTES 0x8000u
static const uint32_t SLOT_AT[NSLOTS] = {0x97000u, 0x9F000u, 0xA7000u, 0xBD000u};
#define SLOT_MAGIC 0x354C5344u                   /* "DSL5" (8.1: the scenes with each strip's EQ, SCN3's) */
#define SLOT_MAGIC4 0x344C5344u                  /* "DSL4" (6.7: steps as PST3, the CONDITION): its scenes without the
                                                  * EQ (scene_v4_t), loaded flat */
#define SLOT_MAGIC3 0x334C5344u                  /* "DSL3" (5.8, 5.9: steps as PST2; a pattern's SEED kept): the top bits
                                                  * cleared */
#define SLOT_MAGIC2 0x324C5344u                  /* "DSL2" (the session): the same layout, its drum gates cleared */
#define SLOT_MAGIC1 0x314C5344u                  /* "DSL1" (before it) */
typedef struct {
    uint32_t magic, len, sum, moves;
} slot_head_t;
#define SLOT_FIXED (P_NIDS * 2u + NCH * NPAT * (uint32_t)sizeof(pmeta_t) + NCH * NPAT * NSTEPS * (uint32_t)sizeof(step_t) \
                    + (uint32_t)sizeof scenes + (uint32_t)sizeof song + SONG_BARS)
#define SLOT_FIXED1 (P_NIDS * 2u + NCH * NSTEPS * 2u + NSCENES * (uint32_t)sizeof(scene_v1_t) \
                     + SONG_BARS * (uint32_t)sizeof(song_v1_t) + SONG_BARS)
#define SLOT_MOVES_MAX ((SLOT_BYTES - (uint32_t)sizeof(slot_head_t) - SLOT_FIXED) / (uint32_t)sizeof(mot_ev_t))
typedef char slot_fits[SLOT_FIXED + sizeof(slot_head_t) < SLOT_BYTES ? 1 : -1];
#define SLOT_FIXED4 (SLOT_FIXED - NSCENES * ((uint32_t)sizeof(scene_t) - (uint32_t)sizeof(scene_v4_t)))   /* DSL2..DSL4 */
#define SLOT_PST3(m) ((m) == SLOT_MAGIC || (m) == SLOT_MAGIC4)   /* the steps as PST3 */

static int slot_head_ok(const slot_head_t *h)    /* a whole slot of either form */
{
    uint32_t fixed = h->magic == SLOT_MAGIC ? SLOT_FIXED
                     : h->magic == SLOT_MAGIC4 || h->magic == SLOT_MAGIC3 || h->magic == SLOT_MAGIC2 ? SLOT_FIXED4
                     : h->magic == SLOT_MAGIC1 ? SLOT_FIXED1 : 0u;
    return fixed && h->moves <= SLOT_BYTES && h->len == fixed + h->moves * (uint32_t)sizeof(mot_ev_t)
           && h->len <= SLOT_BYTES - sizeof *h;
}

static int32_t su_slot;                          /* the slot the two rows point at (0..3) */
static const uint8_t *slot_moves;                /* a load's moves, written once the engine hands motion over */
static uint32_t slot_nmoves, slot_counts_off;
static uint8_t slot_buf[256];                    /* (the parameters and the motion go out through it) */

static int project_param(uint32_t id)            /* a project's, not the device's */
{
    if (id == P_TEMPO || id == P_KEY_ROOT || id == P_SCALE || id == P_LOCK || id == P_CHORD_LEN || id == P_SONG_MODE
        || id == P_SONG_LEN)
        return 1;
    if (id >= P_CHORD0 && id < P_CHORD_END)
        return 1;
    return id >= P_CH_BASE && id < P_NIDS && param_desc(id) && mot_momentary(id) < 0 && id != P_SPIN && id != P_SHOT && id != P_TAILS
           && id != P_BK_RES && id != P_JACK && id != P_THROW_SPR
           && !(id >= P_LEAN_PUSH && id <= P_LEAN_SIREN);   /* (8.10: a preference, the device's; 9.8: the jack;
                                                  * 9.15: a gesture) */
}

static const slot_head_t *slot_head(uint32_t s)  /* the slot's header in the flash, 0: empty */
{
    const uint8_t *p = plat_data(SLOT_AT[s]);
    static slot_head_t h;
    uint32_t i;
    if (!p)
        return 0;
    for (i = 0; i < sizeof h; i++)
        ((uint8_t *)&h)[i] = p[i];
    return (h.magic == SLOT_MAGIC || h.magic == SLOT_MAGIC4 || h.magic == SLOT_MAGIC3 || h.magic == SLOT_MAGIC2 || h.magic == SLOT_MAGIC1) && h.len <= SLOT_BYTES - sizeof h
           ? &h : 0;
}

static uint32_t slot_sum(uint32_t h, const uint8_t *p, uint32_t n)
{
    while (n--)
        h = (h ^ *p++) * 16777619u;
    return h;
}

static int slot_put(uint32_t *off, uint32_t *sum, const void *src, uint32_t n)   /* RAM to the slot, summed */
{
    if (plat_data_write(*off, src, n) != 0)
        return 0;
    *sum = slot_sum(*sum, (const uint8_t *)src, n);
    *off += n;
    return 1;
}

/* A slot's state (12.15): empty, saved, or damaged (a header is there, but its length or its sum is wrong: it won't
 * load). The sum reads up to 32 KB, so the answer is kept until the header changes or the slot is written */
enum { SLOT_EMPTY, SLOT_SAVED, SLOT_DAMAGED };
static struct {
    slot_head_t h;
    uint8_t known, state;
} slot_st[NSLOTS];
static uint32_t slot_state(uint32_t s)
{
    const slot_head_t *h = slot_head(s);
    if (!h)
        return SLOT_EMPTY;
    if (!slot_st[s].known || h->magic != slot_st[s].h.magic || h->len != slot_st[s].h.len || h->sum != slot_st[s].h.sum
        || h->moves != slot_st[s].h.moves) {
        slot_st[s].h = *h;
        slot_st[s].state = slot_head_ok(h) && slot_sum(2166136261u, plat_data(SLOT_AT[s]) + sizeof *h, h->len) == h->sum
                               ? SLOT_SAVED : SLOT_DAMAGED;
        slot_st[s].known = 1;
    }
    return slot_st[s].state;
}

/* The staging area (12.15, 12.16): an image from a computer (a slot's, your one-shots', your instrument's) waits here
 * until it is whole and checked, so a put that fails leaves what was there. One put at a time. Nine sectors of
 * PLAT_XDATA1, after the one-shots' and the instrument's (instr.c checks), bytes 0xF00..0xF07 of each left erased as
 * there (sh_phys). The image from the start; at the end a record: whose it is, its length and its sum, written once
 * the image is checked, zeroed once it is in its place. A power cut on the way there: the next start finds the record
 * and does it again (stage_boot) */
#define STAGE_AT (PLAT_XDATA1_LO + 14u * 4096u)
#define STAGE_SECTORS 9u
#define STAGE_MAGIC 0x31475453u                  /* "STG1" */
enum { STAGE_SHOTS = NSLOTS, STAGE_INSTR, STAGE_N };   /* whose: 0..3 a slot, then these */
typedef struct {
    uint32_t magic, what, len, img;              /* (img: the image's sum, its header too) */
    uint32_t sum;                                /* over the rest of the record */
} stage_rec_t;
#define STAGE_REC (STAGE_SECTORS * (4096u - 8u) - (uint32_t)sizeof(stage_rec_t))   /* the record's place */
static uint32_t sh_phys(uint32_t l);             /* (shots.c: the hole in each sector) */
static uint32_t sh_run(uint32_t l);
static int sh_image_ok(uint32_t len);            /* (shots.c, instr.c: the staged image is one of theirs, whole) */
static int in_image_ok(uint32_t len);
static uint32_t stage_max(uint32_t what);        /* (instr.c: the longest image, and where each lives) */
static uint32_t stage_place(uint32_t what, uint32_t *sectors, uint32_t *head);
typedef char stage_in_xdata1[STAGE_AT + STAGE_SECTORS * 4096u <= PLAT_XDATA1_HI ? 1 : -1];
typedef char stage_fits[SLOT_BYTES <= STAGE_REC ? 1 : -1];
static struct {
    int8_t on;
    uint8_t what;
    uint32_t got;
} stp;                                           /* a put coming in */

static uint32_t stage_phys(uint32_t l) { return sh_phys(l) - PLAT_XDATA1_LO + STAGE_AT; }
static int stage_write(uint32_t l, const uint8_t *src, uint32_t n)
{
    while (n) {
        uint32_t k = sh_run(l) < n ? sh_run(l) : n;
        if (plat_data_write(stage_phys(l), src, k) != 0)
            return 0;
        l += k, src += k, n -= k;
    }
    return 1;
}
static void stage_read(uint32_t l, uint8_t *dst, uint32_t n)
{
    while (n--) {
        const uint8_t *p = plat_data(stage_phys(l++));
        *dst++ = p ? *p : 0xFFu;
    }
}
static uint32_t stage_sum(uint32_t l, uint32_t n)
{
    uint32_t h = 2166136261u;
    while (n) {
        uint32_t k = sh_run(l) < n ? sh_run(l) : n;
        const uint8_t *p = plat_data(stage_phys(l));
        if (!p)
            return 0;
        h = slot_sum(h, p, k);
        l += k, n -= k;
    }
    return h;
}
static int stage_rec(stage_rec_t *r)             /* 1: an image checked, not yet known to be in its place */
{
    stage_read(STAGE_REC, (uint8_t *)r, sizeof *r);
    return r->magic == STAGE_MAGIC && r->what < STAGE_N && r->len <= stage_max(r->what)
           && r->sum == slot_sum(2166136261u, (const uint8_t *)r, sizeof *r - 4u);
}
static void stage_done(void)                     /* the record zeroed (bits only clear: no erase) */
{
    static const stage_rec_t none;
    stage_rec_t r;
    if (stage_rec(&r))
        stage_write(STAGE_REC, (const uint8_t *)&none, sizeof none);
}
#ifdef PLAT_HOST
static uint32_t slot_cut;                        /* (tests) the power goes after this many bytes of a copy; 0 never */
#endif
/* a place's byte: a slot's one after another, the others' stepping round each sector's 0xF00..0xF07 */
static uint32_t stage_dst(uint32_t what, uint32_t at, uint32_t l) { return what < NSLOTS ? at + l : sh_phys(l) - PLAT_XDATA1_LO + at; }
static int stage_out(uint32_t what, uint32_t at, uint32_t l, uint32_t n)   /* n bytes from l to their place, read back */
{
    while (n) {
        uint32_t k = sh_run(l) < n ? sh_run(l) : n, i;
        const uint8_t *q;
        k = k < sizeof slot_buf ? k : (uint32_t)sizeof slot_buf;
#ifdef PLAT_HOST
        if (slot_cut && l >= slot_cut)
            return 0;
#endif
        stage_read(l, slot_buf, k);
        if (plat_data_write(stage_dst(what, at, l), slot_buf, k) != 0)
            return 0;
        q = plat_data(stage_dst(what, at, l));
        for (i = 0; i < k; i++)
            if (!q || q[i] != slot_buf[i])
                return 0;
        l += k, n -= k;
    }
    return 1;
}
static int stage_copy(void)                      /* the staged image into its place: 1 it's there, its header last */
{
    stage_rec_t r;
    uint32_t i, at, sectors, head;
    if (!stage_rec(&r) || stage_sum(0, r.len) != r.img)
        return 0;
    at = stage_place(r.what, &sectors, &head);
    if (r.what < NSLOTS)
        slot_st[r.what].known = 0;
    for (i = 0; i < sectors; i++)
        if (plat_data_erase(at + i * 4096u) != 0)
            return 0;
    if (!stage_out(r.what, at, head, r.len - head) || !stage_out(r.what, at, 0, head))
        return 0;
    stage_done();
    return 1;
}
static void stage_boot(void)                     /* load_saved: a copy the power cut short, made again */
{
    stage_rec_t r;
    if (stage_rec(&r) && !stage_copy())
        stage_done();                            /* (it won't: not at every start) */
}
static uint32_t unpack7(const uint8_t *in, uint32_t n, uint8_t *out, uint32_t max);
static int stage_piece(uint32_t what, uint32_t idx, const uint8_t *p, uint32_t n)   /* a put's piece, 7-bit packed;
                                                  * 0 refused: playing, out of order, too long */
{
    static uint8_t raw[256];
    uint32_t i, got;
    if (idx == 0u) {
        stp.on = 0;
        if (eng_playing())
            return 0;
        for (i = 0; i < STAGE_SECTORS; i++)
            plat_data_erase(STAGE_AT + i * 4096u);
        stp.on = 1, stp.what = (uint8_t)what, stp.got = 0;
    }
    if (!stp.on || stp.what != what || idx * sizeof raw != stp.got) {
        stp.on = 0;
        return 0;
    }
    got = unpack7(p, n, raw, sizeof raw);
    if (stp.got + got > stage_max(what) || !stage_write(stp.got, raw, got)) {
        stp.on = 0;
        return 0;
    }
    stp.got += got;
    return 1;
}
static int slot_image_ok(uint32_t len)           /* the staged image is a slot's, whole */
{
    slot_head_t h;
    stage_read(0, (uint8_t *)&h, sizeof h);
    return h.len + sizeof h == len && slot_head_ok(&h) && stage_sum(sizeof h, h.len) == h.sum;
}
static int stage_end(uint32_t what, uint32_t len)   /* all sent: checked, then into its place; 0 refused */
{
    stage_rec_t r;
    int ok = stp.on && stp.what == what && len == stp.got && !eng_playing() && !slot_moves;
    stp.on = 0;
    if (!ok || !(what < NSLOTS ? slot_image_ok(len) : what == STAGE_SHOTS ? sh_image_ok(len) : in_image_ok(len)))
        return 0;
    r.magic = STAGE_MAGIC, r.what = what, r.len = len, r.img = stage_sum(0, len);
    r.sum = slot_sum(2166136261u, (const uint8_t *)&r, sizeof r - 4u);
    return stage_write(STAGE_REC, (const uint8_t *)&r, sizeof r) && stage_copy();
}

static int slot_save(uint32_t s)
{
    slot_head_t h;
    uint32_t off, sum = 2166136261u, i, b, k, total = mot_total(), ch;
    if (total > SLOT_MOVES_MAX)
        return -2;
    stage_done();                                /* (an image still waiting mustn't come back over this one) */
    slot_st[s].known = 0;
    for (i = 0; i < SLOT_BYTES / 4096u; i++)
        if (plat_data_erase(SLOT_AT[s] + i * 4096u) != 0)
            return 0;
    off = SLOT_AT[s] + (uint32_t)sizeof h;
    for (i = 0; i < P_NIDS; i += 128u) {         /* the parameters, all of them (a load takes the project's) */
        for (k = 0; k < 128u; k++) {
            int16_t v = (int16_t)ctl_get(i + k);
            slot_buf[2u * k] = (uint8_t)v;
            slot_buf[2u * k + 1u] = (uint8_t)((uint16_t)v >> 8);
        }
        if (!slot_put(&off, &sum, slot_buf, 256u))
            return 0;
    }
    for (ch = 0; ch < NCH; ch++)                 /* the patterns' settings */
        for (i = 0; i < NPAT; i++) {
            pmeta_t m = ctl_meta_get(ch, i);
            if (!slot_put(&off, &sum, &m, sizeof m))
                return 0;
        }
    for (ch = 0; ch < NCH; ch++)                 /* their steps, a pattern at a time */
        for (i = 0; i < NPAT; i++) {
            typedef char fits[NSTEPS * sizeof(step_t) <= sizeof slot_buf ? 1 : -1];
            (void)sizeof(fits);
            for (k = 0; k < NSTEPS; k++) {
                step_t st = ctl_get_step_at(ch, i, k);
                slot_buf[4u * k] = st.lvl;
                slot_buf[4u * k + 1u] = (uint8_t)st.note;
                slot_buf[4u * k + 2u] = (uint8_t)st.off;
                slot_buf[4u * k + 3u] = st.gate;
            }
            if (!slot_put(&off, &sum, slot_buf, NSTEPS * 4u))
                return 0;
        }
    if (!slot_put(&off, &sum, scenes, sizeof scenes) || !slot_put(&off, &sum, song, sizeof song)
        || !slot_put(&off, &sum, mot_n, SONG_BARS))
        return 0;
    for (b = 0; b < SONG_BARS; b++)              /* the moves, a bar's at a time */
        for (i = 0; i < mot_n[b]; i++) {
            mot_ev_t e;
            mot_get(b, i, &e);
            if (!slot_put(&off, &sum, &e, sizeof e))
                return 0;
        }
    h.magic = SLOT_MAGIC;
    h.len = off - SLOT_AT[s] - (uint32_t)sizeof h;
    h.sum = sum;
    h.moves = total;
    return plat_data_write(SLOT_AT[s], &h, sizeof h) == 0;   /* last */
}

static int slot_load(uint32_t s)
{
    const slot_head_t *hp = slot_head(s);
    const uint8_t *p;
    uint32_t i, ch, b, k2;
    slot_head_t h;
    if (!hp)
        return -1;
    h = *hp;
    p = plat_data(SLOT_AT[s]) + sizeof h;
    if (!slot_head_ok(&h) || slot_sum(2166136261u, p, h.len) != h.sum)
        return 0;
    demo_live = 0;                               /* (another song: the demo's tour stops) */
    for (i = 0; i < P_NIDS; i++)                 /* the project's parameters (the device's stay) */
        if (project_param(i))
            ctl_set(i, (int16_t)(p[2u * i] | p[2u * i + 1u] << 8));
    if (h.magic == SLOT_MAGIC1) {                /* from before the session: converted (patstore.c) */
        static scene_v1_t sv;
        const uint8_t *lens = p, *base = p + P_NIDS * 2u;
        uint32_t s2;
        p += P_NIDS * 2u + NCH * NSTEPS * 2u;
        mig_start();
        for (ch = 0; ch < NCH; ch++) {
            uint32_t id = P_CH(ch, CHF_LEN), len = lens[2u * id];
            mig_put(ch, 0, len >= 1u && len <= NSTEPS ? len : 16u, (const step_v1_t *)(const void *)(base + ch * NSTEPS * 2u));
        }
        for (s2 = 0; s2 < NSCENES; s2++, p += sizeof sv) {
            for (i = 0; i < sizeof sv; i++)
                ((uint8_t *)&sv)[i] = p[i];
            scene_put(s2, sv.used, sv.scope, sv.desk);
            if (sv.used && sv.scope == SCOPE_PATTERNS)
                for (ch = 0; ch < NCH; ch++)
                    scenes[s2].pat[ch] = (uint8_t)mig_pat(ch, sv.len[ch] >= 1u && sv.len[ch] <= NSTEPS ? sv.len[ch] : 16u,
                                                          sv.pat[ch]);
        }
        for (b = 0; b < SONG_BARS; b++, p += sizeof(song_v1_t)) {
            song_v1_t o;
            for (i = 0; i < sizeof o; i++)
                ((uint8_t *)&o)[i] = p[i];
            mig_bar(&song[b], &o);
        }
    } else {
        p += P_NIDS * 2u;
        for (ch = 0; ch < NCH; ch++)
            for (i = 0; i < NPAT; i++, p += sizeof(pmeta_t)) {
                pmeta_t m;
                m.len = p[0];
                m.grid = p[1];
                m.swing = p[2];
                m.rsv = SLOT_PST3(h.magic) || h.magic == SLOT_MAGIC3 ? p[3] : 0u;   /* (the SEED, 5.9) */
                ctl_meta_set(ch, i, m);
            }
        for (ch = 0; ch < NCH; ch++)
            for (i = 0; i < NPAT; i++) {
                uint32_t k;
                for (k = 0; k < NSTEPS; k++, p += 4) {
                    step_t st;
                    st.lvl = SLOT_PST3(h.magic) ? p[0] : h.magic == SLOT_MAGIC3 ? (uint8_t)(p[0] & 0x7Fu)
                             : (uint8_t)(p[0] & 3u);   /* (DSL3, DSL2: the converters, as PST2's and PST1's) */
                    st.note = (int8_t)(SLOT_PST3(h.magic) ? p[1] : p[1] & 0x7Fu);
                    st.off = (int8_t)p[2];
                    st.gate = h.magic == SLOT_MAGIC2 && is_drum(ch) ? 0u : p[3];
                    if (STEP_REPEAT(st) >= REP_N)
                        STEP_REPEAT_SET(st, REP_OFF);
                    ctl_step_at(ch, i, k, st);
                }
            }
        if (h.magic == SLOT_MAGIC)
            for (i = 0; i < sizeof scenes; i++)
                ((uint8_t *)scenes)[i] = *p++;
        else                                     /* (DSL2..DSL4: before 8.1, the scenes without the EQ: flat) */
            for (k2 = 0; k2 < NSCENES; k2++) {
                scene_v4_t o4;
                for (i = 0; i < sizeof o4; i++)
                    ((uint8_t *)&o4)[i] = *p++;
                scene_put(k2, o4.used, o4.scope, o4.desk);
                for (ch = 0; ch < NCH; ch++)
                    scenes[k2].pat[ch] = (uint8_t)(o4.pat[ch] < NPAT ? o4.pat[ch] : 0u);
            }
        for (k2 = 0; k2 < NSCENES; k2++)         /* (any: the EQ kept in range) */
            for (ch = 0; ch < NCH; ch++)
                for (i = 0; i < SCENE_EQ; i++)
                    scenes[k2].eq[ch][i] = (int8_t)param_clamp(P_CH(ch, CHF_LO + i), scenes[k2].eq[ch][i]);
        for (i = 0; i < sizeof song; i++)
            ((uint8_t *)song)[i] = *p++;
    }
    slot_counts_off = 0;
    slot_moves = p;                              /* the counts, then the moves: written by slot_tick */
    slot_nmoves = h.moves;
    ctl_motion(1);
    scenes_dirty = 0xFFFFu;
    song_dirty = 1;
    set_dirty = 1;
    arr.sig = 0;
    undo_reset();
    return 1;
}

static uint8_t slot_fresh;                       /* SETUP's LOAD SLOT, KNOB 3: 0 WHOLE, 1 AS NEW (v0.2: a template) */
static uint8_t slot_drop;                        /* (the slot loaded as new: its moves left out) */

static void slot_tick(void)                      /* every frame: a loaded slot's motion, once the engine lets go */
{
    const uint8_t *c, *e;
    uint32_t b, i;
    if (!slot_moves || !mot_suspended())
        return;
    c = slot_moves;
    e = c + SONG_BARS;
    mot_clear();
    for (b = 0; b < (slot_drop ? 0u : SONG_BARS); b++)
        for (i = 0; i < c[b]; i++, e += sizeof(mot_ev_t)) {
            mot_ev_t m;
            uint32_t k;
            for (k = 0; k < sizeof m; k++)
                ((uint8_t *)&m)[k] = e[k];
            mot_put(b, m.tick, m.id, m.v);
        }
    slot_moves = 0;
    slot_drop = 0;
    (void)slot_nmoves;
    ctl_motion(2);
}

/* SETUP's two rows: the value they show, and the SAVE button on them */
static void slot_value(char *t, int load)
{
    char n[8];
    uint32_t st = slot_state((uint32_t)su_slot);
    t[0] = 0;
    text_cat(t, load ? "SLOT " : "TO ");
    int_text(su_slot + 1, n);
    text_cat(t, n);
    text_cat(t, st == SLOT_SAVED ? " (SAVED)" : st == SLOT_DAMAGED ? " (DAMAGED)" : " (EMPTY)");
    if (load && slot_fresh)
        text_cat(t, " AS NEW");
}

static void slot_pick(int32_t e) { su_slot = ((su_slot + e) % (int32_t)NSLOTS + (int32_t)NSLOTS) % (int32_t)NSLOTS; }

static void slot_action(int load)
{
    char t[16], n[8];
    int r;
    t[0] = 0;
    text_cat(t, "SLOT ");
    int_text(su_slot + 1, n);
    text_cat(t, n);
    if (eng_playing()) {
        app_say(t, "STOP FIRST");
        return;
    }
    if (load && slot_state((uint32_t)su_slot) == SLOT_DAMAGED) {
        app_say(t, "DAMAGED: WON'T LOAD");
        return;
    }
    if (!load && slot_head((uint32_t)su_slot) && !confirm(CF_SLOT_SAVE + (uint32_t)su_slot, "OVERWRITE"))
        return;                          /* (a saved slot: asked again) */
    if (load && (set_dirty || scenes_dirty || mot_dirty) && slot_head((uint32_t)su_slot)
        && !confirm(CF_SLOT_LOAD + (uint32_t)su_slot, "NOT SAVED: LOAD"))
        return;                          /* (what isn't saved would go: asked again) */
    r = load ? slot_load((uint32_t)su_slot) : slot_save((uint32_t)su_slot);
    if (load && r == 1 && slot_fresh) {          /* AS NEW: its desk, sounds, key and patterns; no scenes, song or moves */
        uint32_t s2, b;
        for (s2 = 0; s2 < NSCENES; s2++)
            scenes[s2].used = 0;
        for (b = 0; b < SONG_BARS; b++)
            song[b].flags = 0;
        ctl_set(P_SONG_REC, 0);
        slot_drop = 1;
        app_say(t, "LOADED AS NEW");
        return;
    }
    app_say(t, r == 1 ? (load ? "LOADED" : "SAVED") : r == -1 ? "EMPTY" : r == -2 ? "TOO MANY MOVES" : "FAILED");
}

/* ------------------------------------------------------- slots over USB --- */
/* A slot to and from a computer (tools/dubwise_slots.py), as SysEx: F0 7D 44 57 (7D: non-commercial; "DW") CMD SLOT
 * ... F7, the data 7-bit packed (7 bytes in 8: their top bits first). The image is the slot as the flash holds it
 * (its header, then its body): what the computer keeps is a file of exactly that.
 *   01 s              dump slot s: the FM-1 answers 11 s IDX(2) DATA (a 256-byte piece at IDX x 256) .. then
 *                     12 s LEN(3) (done), or 13 s (empty)
 *   02                what the four slots hold, nothing read out (12.15; firmware before it doesn't answer): the
 *                     FM-1 answers 14 01 04, then for each slot STATE (0 empty, 1 saved, 2 damaged) LEN(3) (the image's,
 *                     as a dump's 12) SUM(5) (its header's, 7 bits at a time, the low ones first: the same LEN and SUM,
 *                     the same image). 01 is this answer's version, 04 the slots that follow
 *   21 s IDX(2) DATA  a piece of an image for slot s (IDX from 0, in order; the slot isn't touched yet: 12.15)
 *   22 s LEN(3)       the image is whole: checked (its header, its length, its sum), then copied into the slot, its
 *                     header last; the FM-1 answers 16 s (kept) or 15 s (refused: playing, out of order, damaged: the
 *                     slot as it was)
 * Main loop only (app_sysex, and the frame's slot_sx_tick: a dump goes out as the ring has room) */
#define SX_PIECE 256u
static struct {
    int8_t on;
    uint8_t slot;
    uint32_t off, len;
} sxd;
static uint8_t sx_out[10 + (SX_PIECE * 8u + 6u) / 7u];
static uint8_t sx_raw[SX_PIECE];

static uint32_t pack7(const uint8_t *in, uint32_t n, uint8_t *out)
{
    uint32_t i, k, o = 0;
    for (i = 0; i < n; i += 7u) {
        uint32_t m = n - i < 7u ? n - i : 7u, top = o++;
        out[top] = 0;
        for (k = 0; k < m; k++) {
            out[top] |= (uint8_t)((in[i + k] >> 7) << k);
            out[o++] = in[i + k] & 0x7Fu;
        }
    }
    return o;
}

static uint32_t unpack7(const uint8_t *in, uint32_t n, uint8_t *out, uint32_t max)
{
    uint32_t i = 0, o = 0, k;
    while (i < n) {
        uint32_t top = in[i++];
        for (k = 0; k < 7u && i < n && o < max; k++)
            out[o++] = (uint8_t)(in[i++] | ((top >> k) & 1u) << 7);
    }
    return o;
}

static void sx_reply(uint32_t cmd, uint32_t slot, uint32_t len3, int with_len)
{
    uint8_t f[12];
    uint32_t n = 0;
    f[n++] = 0xF0, f[n++] = 0x7D, f[n++] = 0x44, f[n++] = 0x57, f[n++] = (uint8_t)cmd, f[n++] = (uint8_t)slot;
    if (with_len)
        f[n++] = (uint8_t)(len3 & 0x7Fu), f[n++] = (uint8_t)(len3 >> 7 & 0x7Fu), f[n++] = (uint8_t)(len3 >> 14 & 0x7Fu);
    f[n++] = 0xF7;
    plat_sysex_send(f, n);
}

static void slot_sx_tick(void)                   /* every frame: a dump's next pieces, as the ring takes them */
{
    while (sxd.on && plat_sysex_room() >= sizeof sx_out) {
        uint32_t n = sxd.len - sxd.off < SX_PIECE ? sxd.len - sxd.off : SX_PIECE, i, k = 0, idx = sxd.off / SX_PIECE;
        const uint8_t *src = plat_data(SLOT_AT[sxd.slot] + sxd.off);
        if (!n) {
            sx_reply(0x12, sxd.slot, sxd.len, 1);
            sxd.on = 0;
            break;
        }
        for (i = 0; i < n; i++)
            sx_raw[i] = src[i];                  /* (the ring takes RAM) */
        sx_out[k++] = 0xF0, sx_out[k++] = 0x7D, sx_out[k++] = 0x44, sx_out[k++] = 0x57, sx_out[k++] = 0x11;
        sx_out[k++] = sxd.slot, sx_out[k++] = (uint8_t)(idx & 0x7Fu), sx_out[k++] = (uint8_t)(idx >> 7 & 0x7Fu);
        k += pack7(sx_raw, n, sx_out + k);
        sx_out[k++] = 0xF7;
        if (plat_sysex_send(sx_out, k) != 0) {
            sxd.on = 0;                          /* (no computer: given up) */
            break;
        }
        sxd.off += n;
    }
}

static int pl_sysex(const uint8_t *p, uint32_t n);   /* (patches.c: 31..37, the patches) */
static int sh_sysex(const uint8_t *p, uint32_t n);   /* (shots.c: 51..54, the one-shots) */
static int in_sysex(const uint8_t *p, uint32_t n);   /* (instr.c: 55..58, the sampled instrument) */
static int slot_sysex(const uint8_t *p, uint32_t n)   /* app_sysex: the bytes between F0 and F7; 1: ours */
{
    uint32_t cmd, s;
    if (n < 4u || p[0] != 0x7Du || p[1] != 0x44u || p[2] != 0x57u)
        return 0;
    cmd = p[3];
    if (cmd >= 0x51u && cmd <= 0x54u)            /* (shots.c: the one-shots) */
        return sh_sysex(p, n);
    if (cmd >= 0x55u && cmd <= 0x58u)            /* (instr.c: the sampled instrument, 10.5) */
        return in_sysex(p, n);
    if (cmd == 0x02u) {                          /* what the slots hold */
        uint8_t f[8u + NSLOTS * 9u];
        uint32_t k = 0, j;
        f[k++] = 0xF0, f[k++] = 0x7D, f[k++] = 0x44, f[k++] = 0x57, f[k++] = 0x14, f[k++] = 1, f[k++] = NSLOTS;
        for (s = 0; s < NSLOTS; s++) {
            uint32_t st = slot_state(s), len = st ? slot_st[s].h.len + (uint32_t)sizeof(slot_head_t) : 0u;
            uint32_t sum = st ? slot_st[s].h.sum : 0u;
            f[k++] = (uint8_t)st;
            for (j = 0; j < 3u; j++, len >>= 7)
                f[k++] = (uint8_t)(len & 0x7Fu);
            for (j = 0; j < 5u; j++, sum >>= 7)
                f[k++] = (uint8_t)(sum & 0x7Fu);
        }
        f[k++] = 0xF7;
        plat_sysex_send(f, k);
        return 1;
    }
    if (n < 5u)
        return 1;
    if ((cmd >= 0x31u && cmd <= 0x37u) || cmd == 0x40u || cmd == 0x41u)   /* (patches.c: the patches, a field set,
                                                                          * a kit) */
        return pl_sysex(p, n);
    s = p[4];
    if (s >= NSLOTS)
        return 1;
    if (cmd == 0x01u) {                          /* dump */
        const slot_head_t *h = slot_head(s);
        if (!h) {
            sx_reply(0x13, s, 0, 0);
            return 1;
        }
        sxd.on = 1, sxd.slot = (uint8_t)s, sxd.off = 0, sxd.len = (uint32_t)sizeof(slot_head_t) + h->len;
        return 1;
    }
    if (cmd == 0x21u && n >= 7u) {               /* a piece */
        if (!stage_piece(s, p[5] | (uint32_t)p[6] << 7, p + 7, n - 7u))
            sx_reply(0x15, s, 0, 0);
    } else if (cmd == 0x22u && n >= 8u)          /* whole: checked, then into the slot */
        sx_reply(stage_end(s, p[5] | (uint32_t)p[6] << 7 | (uint32_t)p[7] << 14) ? 0x16 : 0x15, s, 0, 0);
    return 1;
}

#ifdef PLAT_HOST
static void slot_old4(uint32_t s)                /* (tests) slot s as a DSL4 slot (before 8.1): its scenes without the
                                                  * EQ, the rest as it is */
{
    static uint8_t img[SLOT_BYTES];
    slot_head_t h = *slot_head(s);
    const uint8_t *p = plat_data(SLOT_AT[s]) + sizeof h;
    uint32_t pre = P_NIDS * 2u + NCH * NPAT * (uint32_t)sizeof(pmeta_t) + NCH * NPAT * NSTEPS * (uint32_t)sizeof(step_t);
    uint32_t i, k, o = 0;
    if (h.magic != SLOT_MAGIC)
        return;
    for (i = 0; i < pre; i++)
        img[o++] = p[i];
    for (k = 0; k < NSCENES; k++) {              /* each scene as scene_v4_t: the EQ left off its end */
        scene_t sc;
        scene_v4_t o4;
        for (i = 0; i < sizeof sc; i++)
            ((uint8_t *)&sc)[i] = p[pre + k * sizeof sc + i];
        o4.used = sc.used;
        o4.scope = sc.scope;
        for (i = 0; i < SCENE_DESK; i++)
            o4.desk[i] = sc.desk[i];
        for (i = 0; i < NCH; i++)
            o4.pat[i] = sc.pat[i];
        for (i = 0; i < sizeof o4; i++)
            img[o++] = ((uint8_t *)&o4)[i];
    }
    for (i = pre + (uint32_t)sizeof scenes; i < h.len; i++)
        img[o++] = p[i];
    h.magic = SLOT_MAGIC4;
    h.len = o;
    h.sum = slot_sum(2166136261u, img, o);
    for (i = 0; i < SLOT_BYTES / 4096u; i++)
        plat_data_erase(SLOT_AT[s] + i * 4096u);
    plat_data_write(SLOT_AT[s] + sizeof h, img, o);
    plat_data_write(SLOT_AT[s], &h, sizeof h);
}
#endif
