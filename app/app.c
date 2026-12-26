/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* Dubwise FM's side of the contract with the platform (app.h), started from fm1-base's template: the boot, the
 * settings, MIDI in, the audio render (the engine's, engine/), the messages and the screen reader. The pages are
 * their own files (GPL-3.0-only): dub.c, the DUB page. Part of the unity build (device/unity.c, host/plat_host.c),
 * after the platform: gfx.c and announce.c are in scope. */
#include "fastmath.h"
#include "engine/engine.h"
#include "engine/control.h"
#include "engine/echo.h"
#include "engine/cpu2.h"                /* 9.H2: the second core (dub.c's perf.c too) */
#include "engine/scenes.h"
#include "engine/song.h"
#include "engine/fxv.h"
#include "engine/motion.h"
#include "engine/chordv.h"                  /* (the B-3's tables, built in the main loop: 5.15) */
#include "engine/chaneq.h"                  /* (8.1: the STRIP bank's frequency in Hz) */
#include "engine/phaser.h"                  /* (tests: phaser_lfo) */
#include "engine/voices.h"                  /* (tests: voice_sec_note) */
#include "engine/lpc.h"                     /* (the deejay voice's names: 6.6) */
#include "engine/params.c"                  /* (GPL-3.0-only: the parameters and the main loop's side of them) */
#include "engine/control.c"

/* The settings (9.H4; docs/plan-9.H4-settings-and-factory.md, Part 1). Saved as DST2: a version and a list of
 * (id, value), the id a parameter's in the one id space (or SID_*, for what isn't a parameter), then a CRC. A load
 * sets what it knows (clamped), skips an id it doesn't, and leaves what has no entry at its default: a setting added
 * later needs no converter, and a newer firmware's save loads on an older one.
 * Before v0.9 it was DUB@, a fixed struct whose size was its version (settings_v1_t: frozen here, read by the
 * converter only; SET1_* are its constants as they were, never to follow the code's). */
#define SET_MAGIC 0x44554240u            /* "DUB@": the old record */
#define SET1_NGLOBAL 32u                 /* (P_NGLOBAL as it was) */
#define SET1_NCHORD 16u                  /* (the chord lane's bars) */
typedef struct {
    uint32_t magic;
    int16_t tempo;                       /* P_TEMPO: BPM x 10 */
    uint8_t quant;                       /* P_QUANT */
    uint8_t dice_line;                   /* P_DICE_LINE (5.6; this byte was spare: an older save holds 0, off) */
    uint8_t echo_time, echo_fb, echo_ret, spring_ret;   /* the DUB page's knobs */
    uint8_t setup[SET1_NGLOBAL];         /* the globals from P_LEAD on: lead, cycle, runway .. (SETUP) */
    uint8_t chords[SET1_NCHORD];         /* the chord lane */
    uint8_t hpf_on;                      /* where the Big Knob sits */
    uint8_t fx[32];                      /* the FX page's (SET1_FX's order); [29..31]: the knob colours' 21 bits (XOR
                                          * the default set) and, bits 21-22, the Big Knob's resonance */
} settings_v1_t;
typedef char set1_size[sizeof(settings_v1_t) == 96u ? 1 : -1];
typedef char set1_ids[(P_LEAD == 3 && P_CHORD0 == 32 && P_CHORD_END == 48) ? 1 : -1];   /* (ids never move) */
#define SET2_MAGIC 0x32545344u           /* "DST2" */
#define SET2_VER 1u
#define SET2_MAX 160u                    /* entries at most (about 90 today) */
#define SID_KCOL 0x7F00u                 /* + k: knob k's colour (KCOL_*), k < KC_N */
typedef struct {
    uint32_t magic;
    uint16_t ver, n;
    struct { uint16_t id; int16_t v; } e[SET2_MAX];
    uint16_t crc_room;                   /* (the CRC-16 sits after the n entries used) */
} set2_t;
/* the sounds: every voice parameter (P_VOICE_BASE..P_NIDS), in their own store object (OBJ_SOUND) */
/* 9.H8 (the plan's Part 2): SND2 is SND1 with a tail: the factory content's version at the save, and for each
 * channel the id of the factory patch its sound was, unedited (0: edited, or a user patch). A newer firmware loads
 * those channels from its own factory patches, so a retuned patch reaches a player who never touched it; everything
 * else loads as saved. SND1 (v0.8 and before) is the same record without the tail: loaded as it is, written as SND2
 * at the next save. (The values first and the tail after, not the plan's order: the old record is then a prefix.) */
#define SOUND_MAGIC 0x534E4431u          /* "SND1" */
#define SOUND2_MAGIC 0x32444E53u         /* "SND2" */
typedef struct {
    uint32_t magic;
    int16_t v[P_NIDS - P_VOICE_BASE];
    uint16_t fver;                       /* (SND2) FACTORY_VER at the save */
    uint16_t src[NCH];                   /* (SND2) the factory patch each channel held unedited (its id), or 0 */
} sound_t;
#define SOUND1_SIZE (4u + 2u * (P_NIDS - P_VOICE_BASE))
static uint32_t factory_ver(void);       /* (patches.c) */
static uint16_t pl_src(uint32_t ch);
static int pl_follow(uint32_t ch, uint16_t id);
static void pl_factory_test(int on);
static uint8_t snd_followed;             /* channels a load took from the factory's patches as they are now */
static sound_t snd;
static const uint16_t SET_FX[] = {P_ECHO_TONE, P_ECHO_HEAD2, P_SPRING_DECAY, P_SPRING_TONE, P_XS_E2S, P_XS_S2E,
                                    P_DIVE_DEPTH, P_DIVE_TIME, P_ECHO_WIDTH, P_PH_ON, P_PH_RATE, P_PH_DEPTH, P_PH_FB,
                                    P_PH_SHAPE, P_DRIVE_ON, P_DRIVE_AMT, P_DRIVE_MIX, P_SGATE_ON, P_SGATE_HOLD,
                                    P_SGATE_REL, P_ECHO_PP, P_PH_MODE, P_PH_RATE2, P_ECHO_WOW, P_SPEAKER,
                                    P_ECHO_HEAD3, P_DESK, P_HPF_LP, P_ECHO_TYPE};   /* (7.1, 7.4, 7.5, 7.9) */
#define NSET_FX (sizeof SET_FX / sizeof SET_FX[0])
/* 8.8: the knobs' colours, matched to their caps: seven encoders, 3 bits each (21 bits) in the FX bytes' last three
 * (unused before: 0 in an older save). Stored XOR the default set, so 0 is the default set (the owner's scheme).
 * 8.10: bits 21-22 (the last byte's 5-6) the Big Knob's resonance (P_BK_RES; 0, OFF, in an older save) */
enum { KC_BIG, KC_ALGO, KC_PRESET, KC_K1, KC_K2, KC_K3, KC_K4, KC_N };
enum { KCOL_OFF, KCOL_WHITE, KCOL_RED, KCOL_ORANGE, KCOL_YELLOW, KCOL_GREEN, KCOL_BLUE, KCOL_PURPLE, KCOL_N };
#define KC_AT 29u                                /* (the old record's fx[29..31]) */
#define NSET1_FX 29u                             /* the old record's FX bytes: SET_FX's first 29, in this order */
typedef char kc_fits[NSET_FX >= NSET1_FX ? 1 : -1];
/* settings added after the old record (9.H4): any parameter id, appended here */
static const uint16_t SET_MORE[] = {P_BK_RES, P_DICE_LINE, P_PH_SYNC, P_SIMPLE, P_BOUNCE, P_BOUNCE_GEN, P_DEV_LOG, P_SETUP_ORDER,
                                    P_CTRL};
#define NSET_MORE (sizeof SET_MORE / sizeof SET_MORE[0])
static const uint8_t KC_DEF[KC_N] = {KCOL_RED, KCOL_YELLOW, KCOL_OFF, KCOL_WHITE, KCOL_ORANGE, KCOL_BLUE, KCOL_GREEN};
static uint16_t scenes_dirty;            /* (arrange.c sets the bits; saved and cleared by SAVE) */
static uint8_t set_dirty;                /* changed since the last save: SAVE is lit */
#include "patstore.c"                    /* the patterns, scenes and song in the store (GPL-3.0-only) */

static uint32_t kc_store;                 /* the knob colours: 3 bits a knob, XOR the default set (0: the defaults) */
typedef char set2_fits_pbuf[sizeof(set2_t) <= sizeof pbuf ? 1 : -1];
#define set2 (*(set2_t *)(void *)&pbuf)  /* (patstore.c's buffer: one object at a time, no RAM of its own) */
#define set1 (*(settings_v1_t *)(void *)&pbuf)
static uint8_t save_hold;                  /* a backup streaming over USB: no saves meanwhile */

/* ------------------------------------------------------------------- MIDI --- */
/* MIDI in plays the voices: channel 10 the drums by General MIDI's notes, any other the bass */
static volatile uint32_t midi_count;     /* messages in (clock and active sensing left out) */
static int32_t gm_drum(uint32_t note)    /* GM drum note -> our channel, -1 none */
{
    switch (note) {
    case 35: case 36: return CH_KICK;
    case 37: case 38: case 39: case 40: return CH_SNARE;
    case 42: case 44: case 46: return CH_HATS;
    default: return -1;
    }
}
static void ml_cc_in(uint32_t ch, uint32_t cc, uint32_t v);
static volatile uint8_t smc_active;      /* (smc.c: an SMC-Mixer on the USB host, 6.5) */
static void smc_push(uint32_t pkt);
static void midi_in(void)                /* audio interrupt: the packets that came in */
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = (pkt >> 8) & 0xFFu, d1 = (pkt >> 16) & 0x7Fu, d2 = pkt >> 24, mch = st & 0x0Fu;
        int on = (st & 0xF0u) == 0x90u && d2, off = (st & 0xF0u) == 0x80u || ((st & 0xF0u) == 0x90u && !d2);
        if (st != 0xF8u && st != 0xFEu)
            midi_count++;
        if (smc_active && port == PORT_USB && st < 0xF0u) {   /* the SMC-Mixer: the desk's, not notes (smc.c) */
            smc_push(pkt);
            continue;
        }
        if (st >= 0xF8u) {                   /* real time: the clock, Start, Continue, Stop (SETUP: MIDI CLOCK IN) */
#ifdef PLAT_HOST
            eng_clock_in(st, eng_clock_now());   /* (the host: the script's time, not the computer's) */
#else
            eng_clock_in(st, plat_midi_in_t24());
#endif
            continue;
        }
        if ((st & 0xF0u) == 0xB0u && d1 < 120u) {   /* a control change: learned (midilearn.c), on the main loop */
            ml_cc_in(mch, d1, d2 & 0x7Fu);
            continue;
        }
        if (mch == 9u) {                 /* drums ring out: note offs ignored */
            int32_t ch = gm_drum(d1);
            if (on && ch >= 0)
                eng_trig((uint32_t)ch, (int32_t)d1, d2);
        } else if (on && eng_midi_allowed((int32_t)d1))   /* the key lock, if it covers MIDI in */
            eng_trig(mch == 1u ? CH_LEAD : CH_BASS, (int32_t)d1, d2);   /* channel 2 the lead, the rest the bass */
        else if (off)
            eng_release(mch == 1u ? CH_LEAD : CH_BASS, (int32_t)d1);
    }
}

/* The live input (P2.8): the computer's audio over USB, on channel 8. It needs fm1-base's proposed
 * usb_audio_out_app option (docs/upstream/usb-audio-to-app.md): the computer's audio handed to the render, resampled to
 * its clock, and not mixed in after it. Without it, the platform mixes the computer's audio in after the render (not
 * mutable, not throwable) and channel 8 has no live input. The host simulator: a test tone (`livein HZ DB`). */
#ifdef PLAT_HOST
static float host_live_hz, host_live_amp, host_live_ph;
static int32_t host_live[2u * ENG_BLOCK];
#endif

static void live_in(uint32_t n)
{
#if defined(PLAT_HOST)
    uint32_t i;
    if (host_live_hz <= 0.0f) {
        eng_live_in(0, 0, 0.0f);
        return;
    }
    for (i = 0; i < n && i < ENG_BLOCK; i++) {
        int32_t v = (int32_t)(host_live_amp * 8388607.0f * fm_sin_turns(host_live_ph));
        host_live[2u * i] = host_live[2u * i + 1u] = v;
        host_live_ph += host_live_hz * (1.0f / 44100.0f);
        if (host_live_ph >= 1.0f)
            host_live_ph -= 1.0f;
    }
    eng_live_in(host_live, i, 8388608.0f);
#elif FM1B_UAC_OUT_APP
    uint32_t frames = 0;
    const int32_t *p = plat_usb_play_in(&frames);   /* proposed upstream: full scale 1 << 23 */
    eng_live_in(p, frames < n ? frames : n, 8388608.0f);
#else
    (void)n;
    eng_live_in(0, 0, 0.0f);
#endif
}

static void co_tick(void);               /* (ctrl.c) */
void app_tick(void)                     /* 1 kHz: the MIDI clock's messages, each at its moment */
{
    uint32_t st;
    while (eng_clock_pop(eng_clock_now(), &st))
        plat_midi_send(0x0Fu | st << 8, TO_USB);
    co_tick();                           /* (controller mode, 13.2: the engine's strikes as notes) */
}

static float stem_pk[8];                 /* (tests: the stems' peaks, 16-bit full scale) */
#ifdef PLAT_HOST
/* (tests, roadmap 5.1: replay.txt) two captures, A and B, each from the transport's first sample to its stop: the
 * engine's event log (eng_evlog) and the output, to compare a live pass with its replay */
typedef struct {
    uint32_t t, kind, id;
    int32_t v;
} cap_ev_t;
#define CAP_EV 16384u
#define CAP_SAMPLES (44100u * 60u * 2u)
static struct {
    cap_ev_t *ev;
    int32_t *pcm;
    uint32_t nev, nsmp;
} cap[2];
static int cap_armed = -1, cap_on = -1;  /* the capture waiting for the start; the one recording */
static void cap_log(uint32_t t, uint32_t kind, uint32_t id, int32_t v)
{
    if (kind == 0u && id == P_PLAY)
        return;                          /* (the transport's own start and stop: the script's, not the pass's) */
    if (cap_on >= 0 && cap[cap_on].nev < CAP_EV) {
        cap_ev_t *e = &cap[cap_on].ev[cap[cap_on].nev++];
        e->t = t;
        e->kind = kind;
        e->id = id;
        e->v = v;
    }
}
static void cap_block(const int32_t *lr, uint32_t n)   /* after a block: the capture's start, its samples, its stop */
{
    if (cap_armed >= 0 && eng_playing()) {
        cap_on = cap_armed;
        cap_armed = -1;
    }
    if (cap_on >= 0) {
        uint32_t i;
        for (i = 0; i < 2u * n && cap[cap_on].nsmp < CAP_SAMPLES; i++)
            cap[cap_on].pcm[cap[cap_on].nsmp++] = lr[i];
        if (!eng_playing())
            cap_on = -1;
    }
}
#endif
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t run = 0;
    int16_t *u = PLAT_USB_CH >= 8 ? plat_usb_ch(0, &run) : 0;   /* (a computer recording the channels 3-10) */
    const float *st;
    midi_in();
    live_in(n);
    st = eng_stems(u != 0);
    eng_render(lr, n, master_q12);       /* the commands queued, the channels, the mix (engine/engine.c) */
#ifdef PLAT_HOST
    cap_block(lr, n);
#endif
    if (st) {                            /* the stems into the USB recording (QoL 4), 16-bit, where the ring has them */
        uint32_t f, k;
        for (f = 0; f < n; f++) {
            if (!run) {
                u = plat_usb_ch(f, &run);
                if (!u)
                    break;
            }
            for (k = 0; k < 8u; k++) {
                float x = st[f * 8u + k] * 32767.0f;
                int32_t v = (int32_t)(x > 32767.0f ? 32767.0f : x < -32767.0f ? -32767.0f : x);
                if (fm_fabsf(x) > stem_pk[k])
                    stem_pk[k] = fm_fabsf(x);
                u[k] = (int16_t)(u[k] + v);
            }
            u += PLAT_USB_CH_STRIDE;
            run--;
        }
    }
}

void app_panic(void) { eng_panic(); }

/* --------------------------------------------------------------- settings --- */
static uint32_t kc_bits(void) { return kc_store & 0x1FFFFFu; }   /* the 21 bits */
static uint32_t kcol(uint32_t k)                  /* knob k's colour (KCOL_*) */
{
    return ((kc_bits() >> (3u * k)) & 7u) ^ KC_DEF[k % KC_N];
}
static void kcol_set(uint32_t k, uint32_t c)
{
    uint32_t b = kc_bits() & ~(7u << (3u * k));
    b |= ((c ^ KC_DEF[k % KC_N]) & 7u) << (3u * k);
    kc_store = b;
    set_dirty = 1;
}
/* the settings' ids, in the order written: n < 0 counts them */
static uint32_t set_id(int32_t n)
{
    static const uint16_t HEAD[] = {P_TEMPO, P_QUANT, P_ECHO_TIME, P_ECHO_FB, P_ECHO_RET, P_SPRING_RET, P_HPF_ON};
    uint32_t k = 0, i;
#define SET_ID_STEP(id_)                                                                                              \
    do {                                                                                                              \
        if (n == (int32_t)k)                                                                                          \
            return (id_);                                                                                             \
        k++;                                                                                                          \
    } while (0)
    for (i = 0; i < sizeof HEAD / sizeof HEAD[0]; i++)
        SET_ID_STEP(HEAD[i]);
    for (i = 0; i < NSET_FX; i++)
        SET_ID_STEP(SET_FX[i]);
    for (i = 0; i < NSET_MORE; i++)
        SET_ID_STEP(SET_MORE[i]);
    for (i = P_LEAD; i < P_NGLOBAL; i++)
        if (param_desc(i))
            SET_ID_STEP(i);
    for (i = P_CHORD0; i < P_CHORD_END; i++)
        SET_ID_STEP(i);
    for (i = 0; i < KC_N; i++)
        SET_ID_STEP(SID_KCOL + i);
#undef SET_ID_STEP
    return n < 0 ? k : 0xFFFFu;
}
static int set_known(uint32_t id)
{
    uint32_t i, n = set_id(-1);
    for (i = 0; i < n; i++)
        if (set_id((int32_t)i) == id)
            return 1;
    return 0;
}
static void set_apply(uint32_t id, int32_t v)    /* one setting in (a parameter's: clamped by ctl_set) */
{
    if (id >= SID_KCOL && id < SID_KCOL + KC_N) {
        uint32_t k = id - SID_KCOL, c = (uint32_t)v < KCOL_N ? (uint32_t)v : KC_DEF[k];
        kc_store = (kc_store & ~(7u << (3u * k))) | ((c ^ KC_DEF[k]) & 7u) << (3u * k);
    } else
        ctl_set(id, v);
}
static int32_t set_value(uint32_t id)
{
    return id >= SID_KCOL && id < SID_KCOL + KC_N ? (int32_t)kcol(id - SID_KCOL) : ctl_get(id);
}
static void settings_defaults(void)              /* every setting at its default (no record, or a bad one) */
{
    uint32_t i, n = set_id(-1);
    kc_store = 0;
    for (i = 0; i < n; i++) {
        uint32_t id = set_id((int32_t)i);
        if (id < SID_KCOL)
            ctl_set(id, param_def(id));
    }
}
static uint16_t pl_crc(const uint8_t *p, uint32_t n);   /* (patches.c: CRC-16/CCITT-FALSE) */
static uint8_t set_newer;                        /* 1: the record held ids this firmware doesn't know (said once) */
static int settings_store(void)                  /* the record built in pbuf and saved: 0 ok */
{
    uint32_t i, n = set_id(-1), bytes;
    uint16_t crc;
    set2.magic = SET2_MAGIC;
    set2.ver = SET2_VER;
    set2.n = (uint16_t)n;
    for (i = 0; i < n; i++) {
        uint32_t id = set_id((int32_t)i);
        set2.e[i].id = (uint16_t)id;
        set2.e[i].v = (int16_t)set_value(id);
    }
    bytes = 8u + 4u * n;
    crc = pl_crc((const uint8_t *)&set2, bytes);
    ((uint8_t *)&set2)[bytes] = (uint8_t)crc;
    ((uint8_t *)&set2)[bytes + 1u] = (uint8_t)(crc >> 8);
    return plat_store_save(OBJ_SETTINGS, &set2, bytes + 2u);
}
typedef char set2_count_fits[sizeof(set2_t) >= 8u + 4u * SET2_MAX + 2u ? 1 : -1];
static void settings_load(void)                  /* OBJ_SETTINGS into the control side: DST2, the old DUB@, or defaults */
{
    static const uint16_t SET1_FX[NSET1_FX] = {P_ECHO_TONE, P_ECHO_HEAD2, P_SPRING_DECAY, P_SPRING_TONE, P_XS_E2S,
                                               P_XS_S2E, P_DIVE_DEPTH, P_DIVE_TIME, P_ECHO_WIDTH, P_PH_ON, P_PH_RATE,
                                               P_PH_DEPTH, P_PH_FB, P_PH_SHAPE, P_DRIVE_ON, P_DRIVE_AMT, P_DRIVE_MIX,
                                               P_SGATE_ON, P_SGATE_HOLD, P_SGATE_REL, P_ECHO_PP, P_PH_MODE, P_PH_RATE2,
                                               P_ECHO_WOW, P_SPEAKER, P_ECHO_HEAD3, P_DESK, P_HPF_LP, P_ECHO_TYPE};
    int len = plat_store_load(OBJ_SETTINGS, &pbuf, sizeof pbuf);
    uint32_t i;
    set_newer = 0;
    if (len >= 10 && set2.magic == SET2_MAGIC && set2.ver >= 1u && set2.n <= SET2_MAX
        && (uint32_t)len == 8u + 4u * set2.n + 2u) {
        uint32_t bytes = 8u + 4u * set2.n;
        const uint8_t *b = (const uint8_t *)&set2;
        if (pl_crc(b, bytes) == (uint16_t)(b[bytes] | b[bytes + 1u] << 8)) {
            uint32_t n = set2.n;
            settings_defaults();                 /* (what has no entry: its default. ctl_set doesn't touch pbuf) */
            for (i = 0; i < n; i++) {
                if (set_known(set2.e[i].id))
                    set_apply(set2.e[i].id, set2.e[i].v);
                else
                    set_newer = 1;
            }
            return;
        }
    }
    if (len == (int)sizeof(settings_v1_t) && set1.magic == SET_MAGIC
        && set1.tempo == param_clamp(P_TEMPO, set1.tempo) && set1.quant < QUANT_N) {   /* the old record: converted
                                                  * (written as DST2 at the next save, not before) */
        uint32_t bits = (uint32_t)set1.fx[KC_AT] | (uint32_t)set1.fx[KC_AT + 1u] << 8 | (uint32_t)set1.fx[KC_AT + 2u] << 16;
        settings_defaults();
        ctl_set(P_TEMPO, set1.tempo);
        ctl_set(P_QUANT, set1.quant);
        ctl_set(P_DICE_LINE, set1.dice_line);
        ctl_set(P_ECHO_TIME, set1.echo_time);
        ctl_set(P_ECHO_FB, set1.echo_fb);
        ctl_set(P_ECHO_RET, set1.echo_ret);
        ctl_set(P_SPRING_RET, set1.spring_ret);
        ctl_set(P_HPF_ON, set1.hpf_on);
        for (i = 0; i < NSET1_FX; i++)
            ctl_set(SET1_FX[i], set1.fx[i]);
        ctl_set(P_BK_RES, bits >> 21 & 3u);      /* 8.10 (0 in a save from before it: OFF) */
        kc_store = bits & 0x1FFFFFu;
        for (i = P_LEAD; i < SET1_NGLOBAL; i++)
            ctl_set(i, set1.setup[i]);
        for (i = 0; i < SET1_NCHORD; i++)
            ctl_set(P_CHORD0 + i, set1.chords[i]);
        return;
    }
    settings_defaults();
}

static int save_project(int quiet);
static void settings_save(void) { save_project(0); }
static int ml_save(void);
static void ml_load(void);
static void pl_load(void);                 /* (patches.c: the patch library, 5.4) */
static void sh_load(void);                 /* (shots.c: your own one-shots, 5.14) */
static void stage_boot(void);              /* (slots.c: a put the power cut short, 12.15) */
static void in_load(void);                 /* (instr.c: your own sampled instrument, 10.5) */

/* the live desk (8.1; docs/plan-8.1-channel-eq.md, 2c): every channel field a slot keeps (levels, mutes, solos,
 * sends, throw destinations and amounts, the strip's EQ; not the throws, not the pattern, which PAT2 keeps), so a
 * project switched back on sounds as it was left. Its own object, the store's OBJ_SCNPAT0 + 4 (only a save from before
 * the session held anything there, read once at that boot; as OBJ_MAP, + 3). A save without it boots with the desk at
 * its defaults, as before 8.1 */
#define OBJ_DESK (OBJ_SCNPAT0 + 4)
#define DESK_MAGIC 0x314B5344u                   /* "DSK1" */
typedef struct {
    uint32_t magic;
    int16_t v[NCH * CH_STRIDE];
} desk_store_t;
typedef char desk_fits_pbuf[sizeof(desk_store_t) <= sizeof pbuf ? 1 : -1];
#define dsk (*(desk_store_t *)(void *)&pbuf)     /* (patstore.c's buffer: one object at a time, no RAM of its own) */
static uint32_t desk_sig;                        /* the desk as last saved or loaded (desk_tick: SAVE lit on a change) */
static int project_param(uint32_t id);          /* (slots.c) */
static int desk_keeps(uint32_t id)
{
    uint32_t f = (id - P_CH_BASE) % CH_STRIDE;
    return project_param(id) && f != CHF_PAT && f != CHF_LEN;
}
static uint32_t desk_hash(void)
{
    uint32_t i, h = 2166136261u;
    for (i = 0; i < NCH * CH_STRIDE; i++)
        if (desk_keeps(P_CH_BASE + i))
            h = (h ^ (uint16_t)ctl_get(P_CH_BASE + i)) * 16777619u;
    return h;
}
static int desk_save(void)
{
    uint32_t i;
    dsk.magic = DESK_MAGIC;
    for (i = 0; i < NCH * CH_STRIDE; i++)
        dsk.v[i] = desk_keeps(P_CH_BASE + i) ? (int16_t)ctl_get(P_CH_BASE + i) : 0;
    if (plat_store_save(OBJ_DESK, &dsk, sizeof dsk) != 0)
        return 0;
    desk_sig = desk_hash();
    return 1;
}
static void desk_load(void)
{
    uint32_t i;
    if (plat_store_load(OBJ_DESK, &dsk, sizeof dsk) == (int)sizeof dsk && dsk.magic == DESK_MAGIC)
        for (i = 0; i < NCH * CH_STRIDE; i++)
            if (desk_keeps(P_CH_BASE + i))
                ctl_set(P_CH_BASE + i, dsk.v[i]);   /* (clamped) */
    desk_sig = desk_hash();
}
static void desk_tick(void)                      /* every frame: a desk move since the save lights SAVE */
{
    if (!set_dirty && desk_hash() != desk_sig)
        set_dirty = 1;
}

static int save_project(int quiet)       /* SAVE (quiet: the autosave, which says nothing): 1 saved */
{
    if (save_hold) {                       /* (a backup streaming: what it reads must not move) */
        if (!quiet)
            app_say("SAVE", "BACKUP RUNNING");
        return 0;
    }
    snd.magic = SOUND2_MAGIC;
    {
        uint32_t i;
        for (i = 0; i < P_NIDS - P_VOICE_BASE; i++)
            snd.v[i] = (int16_t)ctl_get(P_VOICE_BASE + i);
        snd.fver = (uint16_t)factory_ver();
        for (i = 0; i < NCH; i++)
            snd.src[i] = pl_src(i);      /* (9.H8: which factory patch it is, if it is one exactly) */
    }
    if (settings_store() == 0 && plat_store_save(OBJ_SOUND, &snd, sizeof snd) == 0
        && proj_save() && ml_save() && desk_save()
        && ((eng_playing() && ctl_get(P_SONG_REC)) || mot_save())) {   /* (motion: not while it is captured) */
        set_dirty = 0;
        if (!quiet)
            app_say("SAVED", "");
        return 1;
    }
    if (!quiet)
        app_say("SAVE", "FAILED");
    return 0;
}

static void load_saved(void);

static int slot_sysex(const uint8_t *p, uint32_t n);
int app_sysex(const uint8_t *p, uint32_t n) { return slot_sysex(p, n); }   /* (slots.c) */

void app_init(void)
{
    (void)dw_cpu2_set(1);              /* 9.H2: the second core (fm1.toml cpu2): the spring's job; -1 = one core (it
                                          * didn't answer, or was barred after a failure): the render does it all */
    eng_init();                          /* every parameter at its default, on both sides of the queue */
    ctl_init();
    mot_load();                          /* the song's motion (P2.7): the flash's data area, not a store object */
    load_saved();
}

/* Backup and restore over USB (fm1.toml backup = true; tools/fm1_backup.py): the saved project and settings (the store
 * objects in APP_BACKUP_OBJS). The motion and the song slots live in the flash's data area, outside the store: a slot
 * goes to and from the computer with tools/dubwise_slots.py */
int app_backup_playing(void) { return eng_playing(); }
void app_backup_flush(void)
{
    if (set_dirty || scenes_dirty)
        settings_save();
}
void app_backup_hold(int on) { save_hold = (uint8_t)(on != 0); }
static void undo_reset(void);
void app_backup_restored(void)           /* the restored objects, read as at boot */
{
    load_saved();
    undo_reset();
    set_dirty = 0;
}

static void text_cat(char *d, const char *s);
static void int_text(int32_t v, char *b);
static void load_saved(void)             /* the store's objects into both sides of the queue (boot, a restore) */
{
    {
        int len = plat_store_load(OBJ_SOUND, &snd, sizeof snd);
        int v2 = len == (int)sizeof snd && snd.magic == SOUND2_MAGIC;
        snd_followed = 0;
        if (v2 || (len == (int)SOUND1_SIZE && snd.magic == SOUND_MAGIC)) {
            uint32_t i;
            for (i = 0; i < P_NIDS - P_VOICE_BASE; i++)
                if (param_desc(P_VOICE_BASE + i))
                    ctl_set(P_VOICE_BASE + i, snd.v[i]);   /* (clamped) */
            if (v2 && snd.fver < factory_ver())  /* 9.H8: saved under older factory content: the unedited ones follow */
                for (i = 0; i < NCH; i++)
                    if (snd.src[i] && pl_follow(i, snd.src[i]))
                        snd_followed++;
        }
    }
    proj_load();
    desk_load();                         /* (8.1: after the patterns: the desk's fields, not CHF_PAT) */
    ml_load();
    pl_load();
    stage_boot();                        /* (before what it may bring: the shots, the instrument) */
    sh_load();
    in_load();
    settings_load();                     /* (9.H4: last, as before: after the project's and the desk's objects) */
    if (set_newer)
        app_say("NEWER SETTINGS", "SOME IGNORED");
    if (snd_followed) {
        char t[24], n[8];
        t[0] = 0;
        int_text((int32_t)snd_followed, n);
        text_cat(t, "UPDATED: ");
        text_cat(t, n);
        text_cat(t, snd_followed == 1 ? " CHANNEL" : " CHANNELS");
        app_say("FACTORY SOUNDS", t);
        set_dirty = 1;                   /* (SAVE lit: the save still holds the old values) */
    }
}

/* ---------------------------------------------------------------- helpers --- */
static void text_cat(char *d, const char *s)
{
    while (*d)
        d++;
    while (*s)
        *d++ = *s++;
    *d = 0;
}

static void int_text(int32_t v, char *b)     /* signed, no padding */
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do
        t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 11);
    if (v < 0)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
}

/* ---------------------------------------------------------------- message --- */
static struct {
    char text[2][24];                    /* a short message over the header */
    uint32_t until;
    uint8_t changed;
} msg;

void app_say(const char *a, const char *b)
{
    uint32_t i;
    char t[48];
    for (i = 0; i < 23u && a && a[i]; i++)
        msg.text[0][i] = a[i];
    msg.text[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        msg.text[1][i] = b[i];
    msg.text[1][i] = 0;
    msg.until = plat_ms() + 1300u;
    msg.changed = 1;
    if (ann_on()) {                      /* and to a screen reader (announce.c, fm1-reader) */
        t[0] = 0;
        text_cat(t, msg.text[0]);
        if (msg.text[1][0]) {
            text_cat(t, " ");
            text_cat(t, msg.text[1]);
        }
        ann_say(t, 0, ANN_NOW);
    }
}

#include "dub.c"                         /* the DUB page (GPL-3.0-only) */

void app_ui_init(void)
{
    touch_on(1);                         /* velocity and pressure: the keys' readings on */
    lcd_fill(0, 0, 240, 240, C_BLACK);
    dub_init();
}

void app_input_only(void) { dub_input(); }

void app_redraw(void)                    /* (APP_REDRAW: the screen mirror lost a part) the whole screen again */
{
    dub_init();
    dub.page_drawn = 0xFFu;
    help.drawn = 0;
}

/* AUTOSAVE (SETUP, on by default; the 2026-11 QoL review): what SAVE keeps, saved by itself once nothing has been
 * touched for 4 s, stopped, the sound died away (a flash write stops the sound for a moment) and nothing being
 * loaded. Quiet: SAVE's light going out says it. A failed one waits 30 s before the next try */
static uint32_t hits_mark;                       /* (6.7 tests: hitsmark, hits) */
static uint32_t perf_ref;                        /* (9.5 tests: perfref, perf_ratio) */
static uint32_t as_fail_t;
static void autosave_tick(void)
{
    uint32_t now = plat_ms();
    if (!ctl_get(P_AUTOSAVE) || save_hold || eng_playing() || eng_spinning() || demo_moves_due || slot_moves)
        return;
    if (!(set_dirty || scenes_dirty || mot_dirty) || dub.btn || dub.keys || now - sv.last < 4000u
        || eng_out_peak() > 0.001f)
        return;
    if (as_fail_t && now - as_fail_t < 30000u)
        return;
    as_fail_t = save_project(1) ? 0u : (now ? now : 1u);
}

void app_frame(void)
{
    dub_xr_tick();                       /* 9.21: the dropouts since the last frame, heard or silent */
    dub_input();
    ml_tick();                           /* a controller's CCs, learned or applied (midilearn.c) */
    usbh_tick();                         /* the USB port: a computer or a keyboard */
    ctl_flush();                         /* parameters the full queue refused: their latest values */
    ctl_follow();                        /* (and the song's motion played back) */
    dub_speak();
    ann_tick(plat_ms());
    dub_draw();
    autosave_tick();
}

#ifdef PLAT_HOST
static int host_fails;
static int peak_db(float pk) { return pk > 1e-6f ? (int)floorf(20.0f * log10f(pk) + 0.5f) : -120; }

/* the simulator's commands (app.h APP_HOST_CMD), through the same queue as the UI:
 *   param NAME VALUE      set a parameter (ch1.mute, v4.wave, tempo, dev.tones ...: engine/params.c)
 *   flood NAME FROM TO    set it to FROM, FROM+1 .. TO, all at once (more than the queue holds: overflow)
 *   cue NAME VALUE BEATS  set it at the next multiple of BEATS beats (launch quantise)
 *   perf [reset]          print the engine's per-part profile (P0.7): host us a block, and the device's share of a
 *                         block by the x80 rule; "reset" restarts the maxima */
static int pmeta_name(const char *a, int *id);
static void host_kits(void);             /* (dub.c: kits.c's names, as JSON) */
int app_host_cmd(const char *cmd, const char *a, const char *b, const char *c, const char *d)
{
    int id;
    (void)d;
    if (!strcmp(cmd, "cpu2")) {          /* 9.H2: "cpu2 0" / "cpu2 1": the second core held or running (as the
                                          * device's fallback holds it: the first core then does the spring) */
        dw_cpu2_set(atoi(a) != 0);
        return 1;
    }
    if (!strcmp(cmd, "perf")) {
        uint32_t i, tot = 0, totmax = 0;
        if (!strcmp(a, "reset")) {
            eng_prof_reset();
            return 1;
        }
        printf("perf: part      avg us   max us   device %% (x80, avg)\n");
        for (i = 0; i < NPARTS; i++) {
            eng_prof_t p = eng_prof(i);
            tot += p.avg;
            totmax += p.max;
            printf("perf: %-8s %7.2f  %7.2f   %5.2f\n", eng_part_name(i), p.avg / 384.0, p.max / 24.0,
                   p.avg / 16.0 * 80.0 * 100.0 / ENG_BLOCK_TICKS);
        }
        printf("perf: total    %7.2f  %7.2f   %5.2f\n", tot / 384.0, totmax / 24.0,
               tot / 16.0 * 80.0 * 100.0 / ENG_BLOCK_TICKS);
        return 1;
    }
    if (!strcmp(cmd, "idle")) {          /* idle MS: as if nothing had been touched for MS longer (the saver's hour) */
        sv.last -= (uint32_t)atoi(a);
        return 1;
    }
    if (!strcmp(cmd, "splash")) {        /* the boot splash, drawn as the device draws it (the host shows none) */
        app_splash();
        return 1;
    }
    if (!strcmp(cmd, "livein")) {        /* livein HZ DB: the live input's stand-in, a sine (HZ 0: none) */
        host_live_hz = (float)atof(a);
        host_live_amp = fm_exp2f((float)atof(b) * (1.0f / 6.0206f));
        return 1;
    }
    if (!strcmp(cmd, "step")) {          /* step CH PAT I LVL [NOTE [OFF [GATE]]]: CH 1-8, PAT A-D, I from 1 */
        char pc[8] = {0};
        int ch = 1, i = 1, v[4] = {0, -1, 0, 0}, n;
        step_t st;
        n = sscanf(plat_host_line, "%*s %d %7s %d %d %d %d %d", &ch, pc, &i, &v[0], &v[1], &v[2], &v[3]);
        if (n < 4)
            return 1;
        ch = (ch - 1) & 7;
        st = ctl_get_step_at((uint32_t)ch, (uint32_t)(pc[0] - 'A') % NPAT, (uint32_t)(i - 1));
        st.lvl = (uint8_t)v[0];
        if (n >= 5)
            st.note = (int8_t)v[1];
        st.off = (int8_t)(n >= 6 ? v[2] : 0);
        st.gate = (uint8_t)(n >= 7 ? v[3] : 0);
        ctl_step_at((uint32_t)ch, (uint32_t)(pc[0] - 'A') % NPAT, (uint32_t)(i - 1), st);
        return 1;
    }
    if (!strcmp(cmd, "hitsmark")) {      /* hits counts from here (6.7) */
        hits_mark = eng_seq_hits();
        return 1;
    }
    if (!strcmp(cmd, "cond")) {          /* cond CH PAT I C: a step's CONDITION (6.7; 0..15), CH 1-8, PAT A-D, I from 1 */
        char pc[8] = {0};
        int ch = 1, i = 1, c = 0;
        step_t st;
        if (sscanf(plat_host_line, "%*s %d %7s %d %d", &ch, pc, &i, &c) < 4)
            return 1;
        ch = (ch - 1) & 7;
        st = ctl_get_step_at((uint32_t)ch, (uint32_t)(pc[0] - 'A') % NPAT, (uint32_t)(i - 1));
        STEP_COND_SET(st, c);
        ctl_step_at((uint32_t)ch, (uint32_t)(pc[0] - 'A') % NPAT, (uint32_t)(i - 1), st);
        return 1;
    }
    if (!strcmp(cmd, "capture")) {       /* capture A | B: from the next start to its stop (replay.txt) */
        int k = a[0] == 'B' ? 1 : 0;
        if (!cap[k].ev) {
            cap[k].ev = (cap_ev_t *)malloc(CAP_EV * sizeof(cap_ev_t));
            cap[k].pcm = (int32_t *)malloc(CAP_SAMPLES * sizeof(int32_t));
        }
        cap[k].nev = cap[k].nsmp = 0;
        cap_armed = k;
        eng_evlog(cap_log);
        return 1;
    }
    if (!strcmp(cmd, "voices")) {        /* voices max | min | def: every voice parameter of every channel there */
        uint32_t id;
        for (id = P_VOICE_BASE; id < P_NIDS; id++) {
            const pdesc_t *d = param_desc(id);
            if (d)
                ctl_set(id, !strcmp(a, "max") ? d->max : !strcmp(a, "min") ? d->min : d->def);
        }
        return 1;
    }
    if (!strcmp(cmd, "oldsave")) {       /* a save from before the session (patstore.c), for the next reboot */
        pst_oldsave();
        return 1;
    }
    if (!strcmp(cmd, "fields")) {        /* every voice field, as JSON (tools/site/editor: the web editor's table, 5.13) */
        uint32_t id;
        int first = 1;
        printf("FIELDS [");
        for (id = P_VOICE_BASE; id < P_NIDS; id++) {
            const pdesc_t *d = param_desc(id);
            if (!d)
                continue;
            printf("%s{\"id\":%u,\"ch\":%u,\"f\":%u,\"name\":\"%s\",\"min\":%d,\"max\":%d,\"def\":%d}",
                   first ? "" : ",", (unsigned)id, (unsigned)((id - P_VOICE_BASE) / VOICE_STRIDE),
                   (unsigned)((id - P_VOICE_BASE) % VOICE_STRIDE), d->name, (int)d->min, (int)d->max, (int)d->def);
            first = 0;
        }
        printf("]\n");
        host_kits();                     /* (and the kits, for the page's KITS: v0.2) */
        return 1;
    }
    if (!strcmp(cmd, "oldsteps")) {      /* the steps as saved before 5.8 (PST1, a drum's gate a length; patstore.c) */
        pst_oldsteps();
        return 1;
    }
    if (!strcmp(cmd, "oldmotion")) {     /* the motion as saved before 4,096 moves: 5,000 (motion.c) */
        mot_oldsave();
        return 1;
    }
    if (!strcmp(cmd, "oldsettings")) {   /* 9.H4: a DUB@ settings record as v0.8 and before wrote it, every field off
                                          * its default, for the next reboot (settings2.txt) */
        uint32_t i;
        for (i = 0; i < sizeof(settings_v1_t); i++)
            ((uint8_t *)&set1)[i] = 0;
        set1.magic = SET_MAGIC;
        set1.tempo = 1234;
        set1.quant = 2;
        set1.dice_line = 1;
        set1.echo_time = 5;
        set1.echo_fb = 77;
        set1.echo_ret = 66;
        set1.spring_ret = 55;
        set1.hpf_on = 1;
        for (i = P_LEAD; i < SET1_NGLOBAL; i++)
            set1.setup[i] = (uint8_t)param_def(i);
        set1.setup[P_CYCLE] = 2;         /* (the default: 1) */
        for (i = 0; i < SET1_NCHORD; i++)
            set1.chords[i] = (uint8_t)(8u * (i % 12u) + 1u);
        set1.fx[0] = 33;                 /* echo.tone */
        set1.fx[2] = 99;                 /* spring.decay */
        set1.fx[9] = 2;                  /* ph.on */
        set1.fx[28] = 1;                 /* echo.type */
        {                                /* knob K1 green, the Big Knob's resonance HIGH */
            uint32_t bits = ((uint32_t)(KCOL_GREEN ^ KC_DEF[KC_K1]) & 7u) << (3u * KC_K1) | 2u << 21;
            set1.fx[KC_AT] = (uint8_t)bits;
            set1.fx[KC_AT + 1u] = (uint8_t)(bits >> 8);
            set1.fx[KC_AT + 2u] = (uint8_t)(bits >> 16);
        }
        plat_store_save(OBJ_SETTINGS, &set1, sizeof(settings_v1_t));
        return 1;
    }
    if (!strcmp(cmd, "badsettings")) {   /* 9.H4: the saved DST2 record with ARG: 1 a wrong CRC; 2 an unknown id and
                                          * an out-of-range value added (its CRC right) */
        int len = plat_store_load(OBJ_SETTINGS, &pbuf, sizeof pbuf);
        uint8_t *b = (uint8_t *)&set2;
        if (len < 10 || set2.magic != SET2_MAGIC)
            return 1;
        if (atoi(a) == 1)
            b[len - 1] ^= 0x55u;
        else {
            uint32_t n = set2.n, bytes;
            uint16_t crc;
            set2.e[n].id = 0x7EEEu;      /* (no such setting) */
            set2.e[n].v = 1;
            set2.e[n + 1u].id = P_ECHO_FB;   /* (the same id again, far out of range: clamped) */
            set2.e[n + 1u].v = 30000;
            set2.n = (uint16_t)(n + 2u);
            bytes = 8u + 4u * set2.n;
            crc = pl_crc(b, bytes);
            b[bytes] = (uint8_t)crc;
            b[bytes + 1u] = (uint8_t)(crc >> 8);
            len = (int)bytes + 2;
        }
        plat_store_save(OBJ_SETTINGS, &set2, (uint32_t)len);
        return 1;
    }
    if (!strcmp(cmd, "instrtest")) {     /* 10.5: instrtest HOW: a test instrument in the flash (instr.c: 0 good, 1-4
                                          * damaged ways) */
        in_test_image(atoi(a));
        return 1;
    }
    if (!strcmp(cmd, "factorytest")) {   /* 9.H8: factorytest N: as a release that retuned a factory patch would be
                                          * (N 1: the bass's STEPPERS gets another CUTOFF, the content version one up) */
        pl_factory_test(atoi(a));
        return 1;
    }
    if (!strcmp(cmd, "xrun")) {          /* xrun N: N late blocks, as the device's platform would count (9.21) */
        dub_xr_test((uint32_t)atoi(a));
        return 1;
    }
    if (!strcmp(cmd, "perfref")) {       /* 9.5: this moment's cost the reference for perf_ratio (the same run) */
        perf_ref = eng_prof_mean();      /* (the mean since the last perf reset) */
        return 1;
    }
    if (!strcmp(cmd, "oldscenes2")) {    /* the scenes as saved before 8.1 (SCN2: no EQ) */
        pst_oldscenes2();
        return 1;
    }
    if (!strcmp(cmd, "oldslot4")) {      /* oldslot4 N: slot N (1..4) as saved before 8.1 (DSL4: scenes without EQ) */
        int n = 1;
        sscanf(plat_host_line, "%*s %d", &n);
        slot_old4((uint32_t)(n - 1) % NSLOTS);
        return 1;
    }
    if (!strcmp(cmd, "slotcut")) {       /* slotcut N: a put's copy into its slot stops after N bytes, as a power cut (0: no) */
        sscanf(plat_host_line, "%*s %u", &slot_cut);
        return 1;
    }
    if (!strcmp(cmd, "nodesk")) {        /* a save from before 8.1: no desk object */
        plat_store_save(OBJ_DESK, &dsk, 0);
        return 1;
    }
    if (!strcmp(cmd, "oldsteps2")) {     /* the steps as saved before 6.7 (PST2), stray top bits on the kick's */
        pst_oldsteps2();
        return 1;
    }
    if (!strcmp(cmd, "oldsound")) {      /* sounds saved before 5.3, and no patch library (patches.c) */
        pl_oldsound();
        return 1;
    }
    if (!strcmp(cmd, "foreignpatch")) {  /* a newer firmware's patch library (a downgrade; patches.c) */
        pl_foreign_obj();
        return 1;
    }
    if (!strcmp(cmd, "clearpat")) {      /* clearpat CH PAT: every step off */
        uint32_t ch = (uint32_t)(atoi(a) - 1) % NCH, pt = (uint32_t)(b[0] - 'A') % NPAT, i;
        for (i = 0; i < NSTEPS; i++) {
            step_t st = {LVL_OFF, default_note(ch), 0, 0};
            ctl_step_at(ch, pt, i, st);
        }
        return 1;
    }
    if (strcmp(cmd, "param") && strcmp(cmd, "flood") && strcmp(cmd, "cue"))
        return 0;
    if (!strcmp(cmd, "param") && pmeta_name(a, &id) >= 0) {   /* chN.len / grid / swing: the pattern playing's */
        uint32_t ch = (uint32_t)id / 3u;
        pmeta_t m = ctl_meta_now(ch);
        if (id % 3 == 0)
            m.len = (uint8_t)atoi(b);
        else if (id % 3 == 1)
            m.grid = (uint8_t)atoi(b);
        else
            m.swing = (uint8_t)atoi(b);
        ctl_meta_set(ch, (uint32_t)ctl_get(P_CH(ch, CHF_PAT)), m);
        return 1;
    }
    {                                    /* a name with spaces ("v6.5 1/3'", "v6.perc fast"): "_" for each */
        static char sp[32];
        uint32_t k;
        for (k = 0; a[k] && k + 1u < sizeof sp; k++)
            sp[k] = a[k] == '_' ? ' ' : a[k];
        sp[k] = 0;
        a = sp;
    }
    if ((id = param_find(a)) < 0) {
        printf("FAIL: no parameter %s\n", a);
        host_fails++;
        return 1;
    }
    if (!strcmp(cmd, "param"))
        ctl_set((uint32_t)id, atoi(b));
    else if (!strcmp(cmd, "cue"))
        ctl_cue((uint32_t)id, atoi(b), (uint32_t)atoi(c));
    else {
        int v, from = atoi(b), to = atoi(c);
        for (v = from; v <= to; v++)
            ctl_set((uint32_t)id, v);
    }
    return 1;
}
int app_host_fails(void) { return host_fails; }

static int pmeta_name(const char *a, int *id)    /* "chN.len" / ".grid" / ".swing": (N-1) x 3 + field, else -1 */
{
    int f;
    if (strncmp(a, "ch", 2) || a[2] < '1' || a[2] > '8' || a[3] != '.')
        return -1;
    f = !strcmp(a + 4, "len") ? 0 : !strcmp(a + 4, "grid") ? 1 : !strcmp(a + 4, "swing") ? 2 : -1;
    if (f < 0)
        return -1;
    *id = (a[2] - '1') * 3 + f;
    return *id;
}

static int cap_ev_cmp(const void *x, const void *y)
{
    const cap_ev_t *a = (const cap_ev_t *)x, *b = (const cap_ev_t *)y;
    if (a->t != b->t)
        return a->t < b->t ? -1 : 1;
    if (a->kind != b->kind)
        return a->kind < b->kind ? -1 : 1;
    if (a->id != b->id)
        return a->id < b->id ? -1 : 1;
    return a->v < b->v ? -1 : a->v > b->v;
}

static int cap_expect(const char *what, int *got)   /* cap_*: A against B (printing the first differences) */
{
    if (!strcmp(what, "cap_ev_a") || !strcmp(what, "cap_ev_b"))
        *got = (int)cap[what[7] == 'b'].nev;
    else if (!strcmp(what, "cap_len_a") || !strcmp(what, "cap_len_b"))   /* frames */
        *got = (int)(cap[what[8] == 'b'].nsmp / 2u);
    else if (!strcmp(what, "cap_ev_diff")) {   /* events in one and not the other (as multisets, by time and value),
                                                * within the shorter capture */
        uint32_t i = 0, j = 0, d = 0, shown = 0, span;
        if (!cap[0].ev || !cap[1].ev)
            return 0;
        span = (cap[0].nsmp < cap[1].nsmp ? cap[0].nsmp : cap[1].nsmp) / 2u;   /* frames: the shorter capture's */
        qsort(cap[0].ev, cap[0].nev, sizeof(cap_ev_t), cap_ev_cmp);
        qsort(cap[1].ev, cap[1].nev, sizeof(cap_ev_t), cap_ev_cmp);
        while (i < cap[0].nev || j < cap[1].nev) {
            int c = i == cap[0].nev ? 1 : j == cap[1].nev ? -1 : cap_ev_cmp(&cap[0].ev[i], &cap[1].ev[j]);
            if (c == 0) {
                i++, j++;
                continue;
            }
            if ((c < 0 ? cap[0].ev[i].t : cap[1].ev[j].t) >= span) {   /* (past the shorter capture: not compared) */
                if (c < 0)
                    i++;
                else
                    j++;
                continue;
            }
            d++;
            if (shown++ < 400u) {
                const cap_ev_t *e = c < 0 ? &cap[0].ev[i] : &cap[1].ev[j];
                printf("  cap: only in %c: sample %u kind %u id 0x%03X value %d\n", c < 0 ? 'A' : 'B', e->t, e->kind,
                       e->id, e->v);
            }
            if (c < 0)
                i++;
            else
                j++;
        }
        *got = (int)d;
    } else if (!strcmp(what, "cap_wav_diff") || !strcmp(what, "cap_wav_first") || !strcmp(what, "cap_wav_max")) {
        uint32_t n = cap[0].nsmp < cap[1].nsmp ? cap[0].nsmp : cap[1].nsmp, i, d = 0, first = 0xFFFFFFFFu;
        int32_t mx = 0;
        if (!cap[0].pcm || !cap[1].pcm)
            return 0;
        for (i = 0; i < n; i++) {
            int32_t x = cap[0].pcm[i] - cap[1].pcm[i];
            if (x) {
                d++;
                if (first == 0xFFFFFFFFu)
                    first = i / 2u;
                if (x < 0)
                    x = -x;
                if (x > mx)
                    mx = x;
            }
        }
        if (!strcmp(what, "cap_wav_diff")) {     /* samples (both sides) that differ over the shorter span */
            if (d)
                printf("  cap: %u of %u samples differ, first at frame %u, the largest by %d (of 2^23)\n", d, n,
                       first, mx);
            *got = (int)d;
        } else
            *got = !strcmp(what, "cap_wav_first") ? (first == 0xFFFFFFFFu ? -1 : (int)first) : mx;
    } else
        return 0;
    return 1;
}

int app_expect(const char *what, int *got)
{
    if (cap_expect(what, got))
        return 1;
    if (!strncmp(what, "src", 3) && what[3] >= '1' && what[3] <= '8' && !strcmp(what + 4, "_db")) {
        *got = peak_db(eng_src_peak((uint32_t)(what[3] - '1')));   /* srcN_db: voice N's own level, before its strip */
        return 1;
    }
    if (pst_expect(what, got))
        return 1;
    if (!strcmp(what, "note"))
        *got = eng_note();
    else if (!strcmp(what, "rotor_horn") || !strcmp(what, "rotor_drum"))   /* the B-3's rotors, Hz x 100 (5.15) */
        *got = (int)(chordv_rotor(what[6] == 'd') * 100.0f + 0.5f);
    else if (!strcmp(what, "perc_n"))     /* the B-3's percussion strikes so far (5.15) */
        *got = (int)chordv_perc_n();
    else if (!strcmp(what, "dirty"))
        *got = set_dirty;
    else if (!strcmp(what, "midi_in"))
        *got = (int)midi_count;
    else if ((!strncmp(what, "eng.", 4) || !strncmp(what, "ui.", 3))
             && pmeta_name(what + (what[0] == 'e' ? 4 : 3), got) >= 0) {   /* a pattern's setting, playing / asked */
        uint32_t ch = (uint32_t)*got / 3u, f = (uint32_t)*got % 3u;
        pmeta_t m = what[0] == 'e' ? eng_pmeta(ch, eng_pat(ch)) : ctl_meta_now(ch);
        *got = f == 0u ? m.len : f == 1u ? m.grid : m.swing;
    } else if (!strncmp(what, "eng.", 4) || !strncmp(what, "ui.", 3)) {   /* a parameter, as applied / as asked */
        char sp[32];                     /* (a name with spaces: "_" for each, as param's) */
        uint32_t k;
        int id;
        for (k = 0; what[k] && k + 1u < sizeof sp; k++)
            sp[k] = what[k] == '_' ? ' ' : what[k];
        sp[k] = 0;
        id = param_find(sp + (sp[0] == 'e' ? 4 : 3));
        if (id < 0)
            return 0;
        *got = what[0] == 'e' ? eng_param((uint32_t)id) : ctl_get((uint32_t)id);
    } else if (!strncmp(what, "ch", 2) && what[2] >= '1' && what[2] <= '8' && !strcmp(what + 3, "_db"))
        *got = peak_db(eng_ch_peak((uint32_t)(what[2] - '1')));   /* post-fader, dBFS (-120: silent) */
    else if (!strncmp(what, "stem", 4) && what[4] >= '1' && what[4] <= '8' && !strcmp(what + 5, "_db")) {
        float pk = stem_pk[what[4] - '1'] / 32767.0f;   /* stemN_db: USB channel N + 2's peak since the last look */
        stem_pk[what[4] - '1'] = 0.0f;
        *got = peak_db(pk);
    } else if (!strcmp(what, "out_db"))        /* the mix, before MASTER */
        *got = peak_db(eng_out_peak());
    else if (!strcmp(what, "echo_idle"))    /* 9.1: the echo idle (its tape empty, nothing in) */
        *got = echo_idle();
    else if (!strcmp(what, "echo_db"))
        *got = peak_db(eng_echo_peak());
    else if (!strcmp(what, "echo_ret_db"))   /* the echo's return, after its level */
        *got = peak_db(eng_echo_ret_peak());
    else if (!strcmp(what, "spring_ret_db"))   /* the spring's return, after its level */
        *got = peak_db(eng_spring_ret_peak());
    else if (!strcmp(what, "clk_out"))       /* MIDI clocks sent (SETUP: MIDI CLOCK OUT) */
        *got = (int)eng_clocks_sent();
    else if (!strcmp(what, "crashes"))
        *got = (int)eng_crashes();
    else if (!strcmp(what, "siren_beat_err")) {   /* 11.5: SYNC 1/4: the sirens' wobble against the beat, thousandths
                                                * of a turn apart (a block's lead or lag at most) */
        float b = (float)(eng_fine() % (int32_t)PPQ) / (float)PPQ, d = fxv_lfo() - b;
        d -= (float)(int32_t)d;
        if (d < 0.0f)
            d += 1.0f;
        *got = (int)(1000.0f * (d > 0.5f ? 1.0f - d : d) + 0.5f);
    }
    else if (!strcmp(what, "shot_starts"))   /* one-shots started since the boot (the triple: three) */
        *got = (int)fxv_shot_starts();
    else if (!strncmp(what, "sec_note", 8))  /* 8.4: sec_note1 / sec_note2: the section's under-voices' notes (-1: none) */
        *got = voice_sec_note((uint32_t)(atoi(what + 8) - 1));
    else if (!strcmp(what, "phaser_beat_err")) {   /* the phaser's SYNC 1/4: its sweep against the beat, thousandths of
                                                 * a turn apart (as siren_beat_err) */
        float b = (float)(eng_fine() % (int32_t)PPQ) / (float)PPQ, d = phaser_lfo() - b;
        d -= (float)(int32_t)d;
        if (d < 0.0f)
            d += 1.0f;
        *got = (int)(1000.0f * (d > 0.5f ? 1.0f - d : d) + 0.5f);
    }
    else if (!strcmp(what, "cpu2"))           /* 9.H2: 1 the second core takes jobs */
        *got = dw_cpu2_on();
    else if (!strcmp(what, "c2_pct"))         /* 9.H2: the second core's job, average, tenths of a % of the device's
                                             * block (x80 rule) */
        *got = (int)(eng_c2_pct10() * 80u);
    else if (!strcmp(what, "echo_speed"))    /* 10.4: the tape's speed now, x100 (100: full; 200: half) */
        *got = (int)(echo_speed_now() * 100.0f + 0.5f);
    else if (!strcmp(what, "echo_t"))        /* the echo's time now, line samples (11,025 a second) */
        *got = (int)(eng_echo_t() + 0.5f);
    else if (!strcmp(what, "echo_div"))
        *got = eng_echo_div();
    else if (!strcmp(what, "echo_gr"))       /* the return limiter's gain, % */
        *got = (int)(eng_echo_gr() * 100.0f + 0.5f);
    else if (!strcmp(what, "echo_g"))        /* the loop gain, x 1000 */
        *got = (int)(eng_echo_g() * 1000.0f + 0.5f);
    else if (!strcmp(what, "spring_db"))
        *got = peak_db(eng_spring_peak());
    else if (!strcmp(what, "q_sent"))        /* the command queue (engine/control.c) */
        *got = (int)ctl_stats.sent;
    else if (!strcmp(what, "q_refused"))
        *got = (int)ctl_stats.refused;
    else if (!strcmp(what, "q_resent"))
        *got = (int)ctl_stats.resent;
    else if (!strcmp(what, "q_pending"))
        *got = (int)ctl_stats.pending;
    else if (!strcmp(what, "q_applied"))
        *got = (int)eng_cmds();
    else if (!strcmp(what, "t_fire"))        /* the transport: the sample the last cue landed on (since the start) */
        *got = (int)eng_fire_at();
    else if (!strcmp(what, "t_fires"))
        *got = (int)eng_fires();
    else if (!strcmp(what, "t_cues"))
        *got = (int)eng_cues();
    else if (!strcmp(what, "t_beat"))
        *got = (int)eng_beat();
    else if (!strcmp(what, "t_playing"))
        *got = eng_playing();
    else if (!strncmp(what, "hit", 3) && what[3] >= '1' && what[3] <= '8' && !what[4])
        *got = (int)eng_seq_hit_at((uint32_t)(what[3] - '1'));   /* hitN: channel N's last hit, samples since PLAY */
    else if (!strcmp(what, "settings_ver")) {   /* 9.H4: the saved record: 2 DST2, 1 the old DUB@, 0 none or other */
        int len = plat_store_load(OBJ_SETTINGS, &pbuf, sizeof pbuf);
        *got = len >= 8 && set2.magic == SET2_MAGIC ? 2 : len >= 4 && set1.magic == SET_MAGIC ? 1 : 0;
    } else if (!strcmp(what, "settings_n")) {   /* (its entries) */
        int len = plat_store_load(OBJ_SETTINGS, &pbuf, sizeof pbuf);
        *got = len >= 8 && set2.magic == SET2_MAGIC ? set2.n : -1;
    } else if (!strcmp(what, "set_newer"))
        *got = set_newer;
    else if (!strcmp(what, "snd_followed"))  /* 9.H8: channels the last load took from the factory's patches */
        *got = snd_followed;
    else if (!strcmp(what, "snd_ver")) { /* the saved sound record: 2 SND2, 1 SND1, 0 none */
        static sound_t tmp;
        int len = plat_store_load(OBJ_SOUND, &tmp, sizeof tmp);
        *got = len == (int)sizeof tmp && tmp.magic == SOUND2_MAGIC ? 2 : len == (int)SOUND1_SIZE && tmp.magic == SOUND_MAGIC ? 1 : 0;
    } else if (!strncmp(what, "snd_src", 7)) {   /* snd_srcN: 1 if the save marks channel N as a factory patch */
        static sound_t tmp;
        int len = plat_store_load(OBJ_SOUND, &tmp, sizeof tmp);
        *got = len == (int)sizeof tmp && tmp.magic == SOUND2_MAGIC ? tmp.src[(uint32_t)(atoi(what + 7) - 1) % NCH] != 0 : -1;
    } else if (!strcmp(what, "shed"))          /* 9.H6: 1 while the guard sheds */
        *got = eng_shed();
    else if (!strcmp(what, "tier"))          /* the guard tier: 0 Studio, 1 Four-track, 2 Seven-inch */
        *got = eng_tier();
    else if (!strcmp(what, "load"))          /* the load, % of the block (the host's ticks) */
        *got = (int)eng_load_pct();
    else if (!strcmp(what, "ticks"))         /* the runway's audible ticks */
        *got = (int)eng_ticks();
    else if (!strncmp(what, "chord_ch", 8))  /* chord_chN: the chord channel N last played */
        *got = (int)eng_chord_last((uint32_t)(atoi(what + 8) - 1) % NCH);
    else if (!strcmp(what, "seq_hits"))
        *got = (int)eng_seq_hits();
    else if (!strcmp(what, "hits"))         /* steps played since the last hitsmark (6.7) */
        *got = (int)(eng_seq_hits() - hits_mark);
    else if (!strncmp(what, "perf_ch", 7))  /* perf_chN: channel N's average cost, tenths of a % of the device's block:
                                             * the mean over the window since "perf reset" (it read the 16-block running
                                             * average, ~93 ms, so one busy moment on the host decided a bound) */
        *got = (int)(eng_prof_part_mean((uint32_t)atoi(what + 7)) * 80.0 * 1000.0 / ENG_BLOCK_TICKS + 0.5);
    else if (!strncmp(what, "perf_rch", 8))  /* perf_rchN: channel N's mean since the last perf reset against perfref's
                                             * whole engine, tenths of a %: a share of the same run's reference, so a
                                             * slow host (CI's shared machines) moves both alike */
        *got = perf_ref ? (int)((uint64_t)eng_prof_part_mean((uint32_t)atoi(what + 8)) * 1000u / perf_ref) : -1;
    else if (!strcmp(what, "perf_ratio"))   /* 9.5: the mean cost since the last perf reset against perfref's, %: the same
                                             * on any machine */
        *got = perf_ref ? (int)((uint64_t)eng_prof_mean() * 100u / perf_ref) : -1;
    else if (!strcmp(what, "blk_peak"))     /* v0.4.3: the costliest block since the last look, % of the device's block (x80
                                             * rule); then from 0. A change's own cost: look, change, wait, look */
        *got = (int)((uint64_t)eng_block_peak_take() * 80u * 100u / ENG_BLOCK_TICKS);
    else if (!strcmp(what, "perf_pct"))     /* the engine's average cost, as a % of the device's block (x80 rule): the
                                             * mean over the window since "perf reset" (it read the 16-block running
                                             * average, ~93 ms, so one busy moment on the host decided a bound) */
        *got = (int)(eng_prof_mean() * 80.0 * 100.0 / ENG_BLOCK_TICKS + 0.5);
    else
        return dub_expect(what, got);        /* the page's own (dub.c) */
    return 1;
}
#endif
