/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Dubwise FM contributors */
/* The percussion kit on channel 8 (roadmap 8.2): hand drums, shakers, a cowbell, wood. Synthesised, no samples: the
 * render may not read the flash, and the RAM and pool are at their floors. Played from channel 8's steps (a step's
 * note PERC_NOTE0 + k picks instrument k), sharing the strip with the sirens and one-shots, as percussion shared a
 * track at the Black Ark.
 *   membranes (the nyabinghi bass, funde and repeater, the conga open and slapped, the bongo): three modes at the
 *     ideal membrane's ratios (1, 1.59, 2.14), each a two-pole resonator with its own level and decay, struck by an
 *     impulse and a short noise burst (the hand); the bass drum's pitch falls a little as its skin relaxes;
 *   wood (the block, the clave): one or two short, sharp modes;
 *   shaker and tambourine: noise in a band, shaped by an envelope that swells and falls (the beads thrown, then
 *     settling), the tambourine's jingles three narrow bands that ring on;
 *   cowbell: the 808's way, two squares (540 and 800 Hz) through a band-pass, a fast drop then a slow ring.
 * The ideas are textbook modal synthesis and the 808's published circuit; no code is taken from elsewhere. First
 * settings by the numbers: to be fitted by ear to recordings, as REED and HORN were.
 * Three hits at once (the oldest gives way); mono; 44.1 kHz; floats. RAM: 3 voices of 80 B. Included by fxv.c. */

#define PERC_NOTE0 16                            /* a step's note: 1..3 the one-shots (8.3), 16.. the kit */
enum { PK_MEMBRANE, PK_NOISE, PK_BELL };
typedef struct {
    uint8_t kind;
    float f[3], g[3], t60[3];                    /* the modes (PK_NOISE: the bands; t60 their ring) */
    float hand, hand_t;                          /* the strike's noise: level, length (s). PK_NOISE: the swell's rise
                                                  * (hand_t) and the envelope's fall (hand as its t60) */
    float drop;                                  /* the fundamental starts this much higher (a ratio - 1), falling */
    float gain;
} pinst_t;
#define PERC_N 11u
static const pinst_t PINST[PERC_N] = {
    /* NYA BASS: the thunder drum, struck with a padded stick: low, long, soft */
    {PK_MEMBRANE, {62.0f, 98.6f, 132.7f}, {1.0f, 0.30f, 0.12f}, {0.90f, 0.40f, 0.22f}, 0.10f, 0.020f, 0.25f, 1.4f},
    /* FUNDE: the steady middle drum, damped by the hand */
    {PK_MEMBRANE, {140.0f, 222.6f, 299.6f}, {1.0f, 0.35f, 0.18f}, {0.34f, 0.18f, 0.10f}, 0.20f, 0.012f, 0.06f, 1.2f},
    /* REPEATER: the high, tight lead drum */
    {PK_MEMBRANE, {300.0f, 477.0f, 642.0f}, {1.0f, 0.50f, 0.28f}, {0.22f, 0.12f, 0.07f}, 0.32f, 0.008f, 0.04f, 0.9f},
    /* CONGA: open tone */
    {PK_MEMBRANE, {200.0f, 318.0f, 428.0f}, {1.0f, 0.40f, 0.20f}, {0.50f, 0.24f, 0.14f}, 0.18f, 0.010f, 0.05f, 1.0f},
    /* SLAP: the conga slapped: the skin choked, the hand's crack on top */
    {PK_MEMBRANE, {330.0f, 760.0f, 1280.0f}, {0.6f, 0.70f, 0.55f}, {0.08f, 0.06f, 0.045f}, 0.85f, 0.016f, 0.0f, 1.1f},
    /* BONGO */
    {PK_MEMBRANE, {420.0f, 668.0f, 899.0f}, {1.0f, 0.42f, 0.24f}, {0.24f, 0.12f, 0.07f}, 0.30f, 0.007f, 0.03f, 0.85f},
    /* SHAKER: beads in a band around 6 kHz, swelling over 12 ms */
    {PK_NOISE, {5200.0f, 6800.0f, 8800.0f}, {1.0f, 0.8f, 0.4f}, {0.0012f, 0.0012f, 0.0010f}, 0.075f, 0.012f, 0.0f, 0.4f},
    /* TAMBOURINE: a strike and the jingles ringing on */
    {PK_NOISE, {6200.0f, 8400.0f, 10500.0f}, {1.0f, 0.9f, 0.7f}, {0.006f, 0.006f, 0.005f}, 0.26f, 0.003f, 0.0f, 1.3f},
    /* COWBELL (f: the two squares, then the band-pass) */
    {PK_BELL, {540.0f, 800.0f, 840.0f}, {0.5f, 0.5f, 1.0f}, {0.0f, 0.0f, 0.0018f}, 0.34f, 0.020f, 0.0f, 0.14f},
    /* WOODBLOCK */
    {PK_MEMBRANE, {1100.0f, 1760.0f, 2900.0f}, {1.0f, 0.5f, 0.15f}, {0.055f, 0.04f, 0.02f}, 0.25f, 0.002f, 0.0f, 0.9f},
    /* CLAVE */
    {PK_MEMBRANE, {2500.0f, 5050.0f, 0.0f}, {1.0f, 0.12f, 0.0f}, {0.085f, 0.03f, 0.0f}, 0.15f, 0.001f, 0.0f, 1.4f},
};

typedef struct {
    const pinst_t *in;                           /* 0: free */
    float a1[3], a2[3], sc[3], y1[3], y2[3];
    float vel, env, envk, hand, handk, rise, risek, dropv, r0, ph[2];
    uint32_t left, age;                          /* samples to its end; its order (the oldest gives way) */
} pvoice_t;
#define PERC_NV 3u
static pvoice_t pv[PERC_NV];
static uint32_t perc_age, perc_nv = PERC_NV;
static uint32_t perc_rng = 0x6C8E9CF5u;
static inline float perc_noise(void)
{
    perc_rng ^= perc_rng << 13;
    perc_rng ^= perc_rng >> 17;
    perc_rng ^= perc_rng << 5;
    return (float)(int32_t)perc_rng * (1.0f / 2147483648.0f);
}
static inline float t60k(float s) { return fm_exp2f(-9.966f / (s * 44100.0f)); }   /* a sample's factor: -60 dB in s */

static void perc_mode(pvoice_t *v, uint32_t k, float hz, float t60)   /* mode k: a decaying sine from an impulse */
{
    float r = t60 > 0.0f ? t60k(t60) : 0.0f, w = hz * (1.0f / 44100.0f);
    v->a1[k] = 2.0f * r * fm_sin_turns(w + 0.25f);   /* (2 r cos) */
    v->a2[k] = r * r;
    v->sc[k] = v->in->kind == PK_MEMBRANE ? fm_sin_turns(w)   /* an impulse in: a sine of amplitude 1 */
                                          : 1.0f - r;         /* noise in: the band's level about its input's */
}

static void perc_tier(int seven) { perc_nv = seven ? 1u : PERC_NV; }   /* Seven-inch: one hit at a time */

static void perc_hit(uint32_t k, uint32_t vel)   /* instrument k struck (the render's side) */
{
    uint32_t i, best = 0;
    pvoice_t *v;
    const pinst_t *in;
    float longest = 0.0f;
    if (k >= PERC_N)
        return;
    in = &PINST[k];
    for (i = 0; i < perc_nv; i++) {              /* the same instrument again takes its own voice (a roll); else a
                                                  * free one; else the oldest */
        if (pv[i].in == in) {
            best = i;
            break;
        }
        if (!pv[i].in && pv[best].in)
            best = i;
        else if (pv[i].in && pv[best].in && pv[i].age < pv[best].age)
            best = i;
    }
    v = &pv[best];
    v->in = in;
    v->age = ++perc_age;
    v->vel = (float)(vel > 127u ? 127u : vel) * (1.0f / 127.0f) * in->gain;
    for (i = 0; i < 3u; i++) {
        perc_mode(v, i, in->f[i], in->t60[i]);
        if (in->kind != PK_MEMBRANE)
            v->y1[i] = v->y2[i] = 0.0f;          /* (a membrane struck again rings on under the new strike) */
        if (in->t60[i] > longest)
            longest = in->t60[i];
    }
    v->ph[0] = v->ph[1] = 0.0f;
    v->dropv = in->drop;
    v->r0 = in->t60[0] > 0.0f ? t60k(in->t60[0]) : 0.0f;
    if (in->kind == PK_MEMBRANE) {
        v->env = 1.0f;                           /* (the impulse, next sample) */
        v->hand = in->hand;
        v->handk = t60k(in->hand_t);
        v->left = (uint32_t)(longest * 1.25f * 44100.0f);
    } else {                                     /* the envelope: a rise (hand_t), then the fall (hand: its t60) */
        v->env = 0.0f;
        v->rise = 1.0f;
        v->risek = t60k(in->hand_t);
        v->envk = t60k(in->hand);
        v->left = (uint32_t)((in->hand_t + in->hand * 1.25f) * 44100.0f);
    }
}

static int perc_render(float *o, uint32_t n, int any)   /* adds to o (any: o holds something already); 1: it sounded */
{
    uint32_t vi, i, k;
    int on = 0;
    for (vi = 0; vi < PERC_NV; vi++)
        on |= pv[vi].in != 0;
    if (!on)
        return 0;
    if (!any)
        for (i = 0; i < n; i++)
            o[i] = 0.0f;
    for (vi = 0; vi < PERC_NV; vi++) {
        pvoice_t *v = &pv[vi];
        const pinst_t *in = v->in;
        uint32_t m;
        /* the voice's state in locals for the loop (the compiler can't keep it in registers through v: the output's
         * writes might alias it), written back after */
        float a10 = v->a1[0], a11 = v->a1[1], a12 = v->a1[2], a20 = v->a2[0], a21 = v->a2[1], a22 = v->a2[2];
        float s0 = v->sc[0] * (in ? in->g[0] : 0.0f), s1 = v->sc[1] * (in ? in->g[1] : 0.0f),
              s2 = v->sc[2] * (in ? in->g[2] : 0.0f);
        float y10 = v->y1[0], y11 = v->y1[1], y12 = v->y1[2], y20 = v->y2[0], y21 = v->y2[1], y22 = v->y2[2];
        float lvl = v->vel * 0.5f;
        if (!in)
            continue;
        m = n < v->left ? n : v->left;
        if (in->kind == PK_MEMBRANE) {
            float env = v->env, hand = v->hand * 0.25f, handk = v->handk;
            if (v->dropv > 0.0005f) {            /* the skin relaxing: the fundamental falls to its pitch (a block's
                                                  * step: under a cent each) */
                a10 = 2.0f * v->r0 * fm_sin_turns(in->f[0] * (1.0f + v->dropv) * (1.0f / 44100.0f) + 0.25f);
                v->dropv *= fm_exp2f(-9.966f * (float)m / (0.08f * 44100.0f));
                v->a1[0] = a10;
            }
            for (i = 0; i < m; i++) {
                float x = env + hand * perc_noise(), y0, y1, y2;   /* the impulse, once; the hand's noise dying */
                env = 0.0f;
                hand *= handk;
                y0 = a10 * y10 - a20 * y20 + x;  /* (each mode's own input level and mix level: s0..s2, at the sum) */
                y20 = y10;
                y10 = y0;
                y1 = a11 * y11 - a21 * y21 + x;
                y21 = y11;
                y11 = y1;
                y2 = a12 * y12 - a22 * y22 + x;
                y22 = y12;
                y12 = y2;
                o[i] += (y0 * s0 + y1 * s1 + y2 * s2) * lvl;
            }
            v->env = env;
            v->hand = hand < 1e-9f ? 0.0f : hand * 4.0f;
        } else {
            float env = v->env, rise = v->rise, risek = v->risek, envk = v->envk;
            if (in->kind == PK_NOISE) {
                lvl *= 6.0f;
                for (i = 0; i < m; i++) {
                    float x, y0, y1, y2;
                    if (rise > 0.001f) {         /* up over hand_t (1 - rise), then the fall (and rise left alone:
                                                  * decayed on, it would sit in denormals, slow on any FPU) */
                        rise *= risek;
                        env = 1.0f - rise;
                    } else
                        env *= envk;
                    x = perc_noise() * env;
                    y0 = a10 * y10 - a20 * y20 + x;
                    y20 = y10;
                    y10 = y0;
                    y1 = a11 * y11 - a21 * y21 + x;
                    y21 = y11;
                    y11 = y1;
                    y2 = a12 * y12 - a22 * y22 + x;
                    y22 = y12;
                    y12 = y2;
                    o[i] += (y0 * s0 + y1 * s1 + y2 * s2) * lvl;
                }
            } else {                             /* the cowbell: two squares under the envelope, band-passed */
                float p0 = v->ph[0], p1 = v->ph[1], d0 = in->f[0] * (1.0f / 44100.0f), d1 = in->f[1] * (1.0f / 44100.0f);
                float sc = v->sc[2];
                for (i = 0; i < m; i++) {
                    float x, y;
                    if (rise > 0.001f) {
                        rise *= risek;
                        env = 1.0f - rise;
                    } else
                        env *= envk;
                    p0 += d0;
                    if (p0 >= 1.0f)
                        p0 -= 1.0f;
                    p1 += d1;
                    if (p1 >= 1.0f)
                        p1 -= 1.0f;
                    x = ((p0 < 0.5f ? 1.0f : -1.0f) * in->g[0] + (p1 < 0.5f ? 1.0f : -1.0f) * in->g[1]) * env * sc;
                    y = a12 * y12 - a22 * y22 + x;
                    y22 = y12;
                    y12 = y;
                    o[i] += ((y - 0.6f * x) * 3.0f + x * 0.25f / sc) * lvl;
                }
                v->ph[0] = p0;
                v->ph[1] = p1;
            }
            v->env = env;
            v->rise = rise;
        }
        v->y1[0] = y10, v->y1[1] = y11, v->y1[2] = y12;
        v->y2[0] = y20, v->y2[1] = y21, v->y2[2] = y22;
        v->left -= m;
        if (!v->left) {                          /* done: its state emptied (nothing left ringing down to denormals) */
            for (k = 0; k < 3u; k++)
                v->y1[k] = v->y2[k] = 0.0f;
            v->in = 0;
        }
    }
    return 1;
}
