/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Dubwise FM contributors */
/* Undo and redo for what the hands do (the 2026-11 QoL review 2; interface spec 4.6: "Undo everything").
 * HOME + REC undoes, HOME + GLO redoes (HOME + PLAY is the rewind). Every change the player makes to the desk is kept
 * as its old and new value: parameters (mutes, solos, levels, sends, knobs, the Big Knob, sounds, the key ...), pattern
 * steps, a riddim template, a scene recalled, a scene stored over (12.14). A press of a key or a button starts a new step of the history; a knob's
 * turns run together into one. Not kept: what lets go by itself (throws, freeze, push, dive, drop to wet, drum and
 * bass, the crash), the transport and song capture, the rewind; a demo, a slot or a restore loaded clears it.
 * The last song capture (REC) is still undone by HOME + REC when it is the latest thing done.
 * 1,024 changes (12 KB of the pool); a step that would not fit drops the oldest. Main loop only. Part of the unity
 * build: dub.c includes it. */

#define UNDO_N 1024u
typedef struct {
    int32_t was, now;                            /* (a step packed: 25 bits) */
    uint16_t key;                                /* a parameter's ID, or CTL_STEP_KEY | a step or a pattern's settings */
    uint8_t start;                               /* 1: the first change of a step of the history */
    uint8_t rsv;
} undo_ev_t;
#define UNDO_SCENE_KEY 0x7F00u                       /* | the scene: a store over it (was, now: its copy's serial) */
typedef char undo_scene_key_free[P_NIDS <= UNDO_SCENE_KEY ? 1 : -1];
static PLAT_POOL undo_ev_t undo_ring[UNDO_N];
static uint32_t undo_n, undo_cur;                    /* kept; done (the rest are redoable) */
static uint8_t undo_live, undo_busy, undo_new;   /* the hands' input now; undo itself working; next is a new step */
static uint32_t undo_tag, undo_t, undo_seq, undo_last_seq;   /* the input that started this step, when; steps so far */

static int undo_kept(uint32_t key)
{
    if (key & CTL_STEP_KEY)
        return 1;
    if (key >= P_CH_BASE && key < P_CH_BASE + NCH * CH_STRIDE && (key - P_CH_BASE) % CH_STRIDE == CHF_THROW_AMT)
        return 0;                                /* (a throw's amount, set by its key's velocity: part of the throw) */
    return key != P_PLAY && key != P_SONG_REC && key != P_SPIN && key != P_SHOT && key != P_TAILS && mot_momentary(key) < 0;
}

static void undo_drop_oldest(void)               /* the oldest step out (the ring full) */
{
    uint32_t k = 1, i;
    while (k < undo_n && !undo_ring[k].start)
        k++;
    for (i = k; i < undo_n; i++)
        undo_ring[i - k] = undo_ring[i];
    undo_n -= k;
    undo_cur = undo_cur > k ? undo_cur - k : 0;
}

static void ml_touched(uint32_t id);
static void undo_add(uint32_t key, int32_t old, int32_t nw)   /* a change by the hands, into the history */
{
    undo_ev_t *e;
    if (undo_cur < undo_n)                           /* a new change: the redo is gone */
        undo_n = undo_cur;
    if (!undo_new && undo_n) {                   /* the step going on already changed this: its entry takes the new
                                                  * value (the first "was" stays), so a step never holds more than one
                                                  * entry a key. A run of riddims on KNOB 4 is one step, and each riddim
                                                  * rewrites hundreds of the same steps: twelve of them once overflowed
                                                  * the ring and took the work before them out of reach (Schoolhouse
                                                  * Q2). */
        uint32_t i = undo_n;
        while (i-- > 0u) {
            if (undo_ring[i].key == (uint16_t)key) {
                undo_ring[i].now = nw;
                return;
            }
            if (undo_ring[i].start)
                break;
        }
    }
    if (undo_n == UNDO_N) {
        undo_drop_oldest();
        if (undo_n == UNDO_N) {                    /* (a step bigger than the whole ring: nothing kept of it) */
            undo_n = undo_cur = 0;
            return;
        }
    }
    e = &undo_ring[undo_n++];
    e->key = (uint16_t)key;
    e->was = old;
    e->now = nw;
    e->start = undo_new || undo_n == 1u;
    if (e->start) {
        undo_seq++;
        undo_last_seq = undo_seq;
    }
    undo_new = 0;
    undo_cur = undo_n;
}

static void undo_watch(uint32_t key, int32_t old, int32_t nw)   /* control.c: each change to the mirror */
{
    if (undo_live && !undo_busy && !(key & CTL_STEP_KEY))
        ml_touched(key);                         /* (MIDI learn: the parameter the hands touched last) */
    if (undo_live && !undo_busy && undo_kept(key))
        undo_add(key, old, nw);
}

static void undo_scene(uint32_t s, uint32_t serial)   /* a scene stored (12.14): its copy's serial (arrange.c) */
{
    if (undo_live && !undo_busy)
        undo_add(UNDO_SCENE_KEY | s, (int32_t)serial, (int32_t)serial);
}

static void undo_join(void) { undo_new = 0; }   /* (the next change: part of the step before, as tap tempo's) */
static uint32_t undo_seq_next(void) { return ++undo_seq; }   /* (a song capture's place among the steps) */
static void undo_live_set(int on)
{
    static int hooked;
    if (!hooked) {
        ctl_set_watch(undo_watch);
        hooked = 1;
    }
    undo_live = (uint8_t)on;
}

static void undo_reset(void)                     /* a load: the history no longer applies */
{
    undo_n = undo_cur = 0;
    undo_new = 1;
}

static void undo_mark(uint32_t tag, uint32_t now)   /* the hands: a new step unless the same knob, still turning */
{
    if (tag != undo_tag || now - undo_t > 700u || tag >= 0x1000u)
        undo_new = 1;
    undo_tag = tag;
    undo_t = now;
}

static uint8_t undo_scn, undo_scn_at;            /* the step undone held a scene: 1 changed back, 2 its copy gone; which */
static void undo_apply(const undo_ev_t *e, int back)
{
    int32_t v = back ? e->was : e->now;
    if ((e->key & 0xFF00u) == UNDO_SCENE_KEY) {
        undo_scn = scene_swap(e->key & 0xFFu, (uint32_t)v) ? 1 : 2;
        undo_scn_at = (uint8_t)(e->key & 0xFFu);
    } else if (e->key & CTL_STEP_KEY) {
        ctl_step_key_set(e->key, v);
    } else {
        ctl_set(e->key, v);
    }
}

static int undo_back(void)                       /* 1: a step undone */
{
    uint32_t i;
    if (!undo_cur)
        return 0;
    undo_busy = 1;
    for (i = undo_cur; i-- > 0;) {
        undo_apply(&undo_ring[i], 1);
        if (undo_ring[i].start)
            break;
    }
    undo_cur = i;
    undo_busy = 0;
    undo_new = 1;
    return 1;
}

static int undo_fwd(void)                        /* 1: a step redone */
{
    uint32_t i = undo_cur;
    if (undo_cur >= undo_n)
        return 0;
    undo_busy = 1;
    do
        undo_apply(&undo_ring[i++], 0);
    while (i < undo_n && !undo_ring[i].start);
    undo_cur = i;
    undo_busy = 0;
    undo_new = 1;
    return 1;
}

static void undo_key(int redo)                   /* HOME + REC, HOME + GLO */
{
    int ok;
    char t[32];
    if (!redo && arr.has_undo && arr_cap_seq > undo_last_seq) {   /* the song capture is the latest: that first */
        song_undo_last();
        return;
    }
    undo_scn = 0;
    ok = redo ? undo_fwd() : undo_back();
    if (ok) {
        set_dirty = 1;
        dub_init();
        st.sig = su_sig = ks.sig = fx_sig = arr.sig = 0;
    }
    t[0] = 0;
    if (undo_scn) {
        arr_scene_name(undo_scn_at, t);
        text_cat(t, undo_scn == 2u ? " TOO LONG AGO" : redo ? " AGAIN" : " AS IT WAS");
    }
    app_say(redo ? "REDO" : "UNDO", !ok ? "NOTHING MORE" : t);
}

#ifdef PLAT_HOST
static int undo_expect(const char *what, int *got)
{
    if (!strcmp(what, "undo_n"))
        *got = (int)undo_n;
    else if (!strcmp(what, "undo_cur"))
        *got = (int)undo_cur;
    else
        return 0;
    return 1;
}
#endif
