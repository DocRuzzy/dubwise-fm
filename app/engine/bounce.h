/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Dubwise FM contributors */
/* The bounce (roadmap 8.5; mastery guide, Perry): the Black Ark's density came from bouncing tracks together through
 * tape, a generation at a time. A group of channels (a mask) is summed to one mono track and passed through one to
 * three tape generations before the mix. Each generation: the tape's saturation (quiet sounds at the same level, loud
 * ones pressed together), the head's bump (a low peak near 85 Hz), the highs lost (a one-pole near 11 kHz) and its
 * hiss (only under signal: silence stays silent); then, once, the transport's wow and flutter (a short modulated
 * delay, deeper with more generations). The channels' sends still go to the echo and the spring from the strips.
 * Mono (the low end and all); no feedback, so nothing can grow. Included by engine.c. Floats only. */

#define BNC_GENS 3
#define BNC_LINE 256u                            /* the wow's line: 5.8 ms at 44.1 kHz, int16 (a half of full scale) */
static PLAT_POOL float bnc[ENG_BLOCK];           /* the group's sum this segment */
static PLAT_POOL int16_t bnc_line[BNC_LINE];
static struct {
    float lp[BNC_GENS], z1[BNC_GENS], z2[BNC_GENS];
    float b0, b1, b2, a1, a2;                    /* the head bump */
    float wow, flut, env;
    uint32_t w, rng;
    int set;
} bn;

static void bounce_reset(void)
{
    uint32_t i;
    for (i = 0; i < BNC_GENS; i++)
        bn.lp[i] = bn.z1[i] = bn.z2[i] = 0.0f;
    for (i = 0; i < BNC_LINE; i++)
        bnc_line[i] = 0;
    bn.env = 0.0f;
}

static void bounce_init(void)                    /* the bump: a peak of +2.5 dB at 85 Hz, Q 0.9 (RBJ) */
{
    float w = 85.0f * (1.0f / 44100.0f), A = 1.1548f, sn = fm_sin_turns(w), cs = fm_sin_turns(w + 0.25f);
    float al = sn / (2.0f * 0.9f), a0 = 1.0f + al / A;
    bn.b0 = (1.0f + al * A) / a0;
    bn.b1 = -2.0f * cs / a0;
    bn.b2 = (1.0f - al * A) / a0;
    bn.a1 = bn.b1;
    bn.a2 = (1.0f - al / A) / a0;
    bn.rng = 0x1F3D5B79u;
    bn.set = 1;
    bounce_reset();
}

static int bounce_ringing(void) { return bn.env > 1e-4f; }   /* (its line and filters not yet empty) */

/* x: the group's sum, in place. gens 1..3; amt 0..1 (the drive's amount) */
static void bounce_run(float *x, uint32_t n, int gens, float amt)
{
    uint32_t i;
    int k;
    float g = 1.0f + 1.5f * amt, back = 1.0f / g, pk = 0.0f;   /* (the drive: x1 .. x2.5 into the tape, quiet sounds
                                                              * at the same level) */
    float depth = (float)gens * (1.0f / 3.0f);
    if (!bn.set)
        bounce_init();
    for (i = 0; i < n; i++) {
        float y = x[i], a = fm_fabsf(y), gate, d, fr, s;
        uint32_t di;
        pk = a > pk ? a : pk;
        bn.env += (a - bn.env) * (a > bn.env ? 0.05f : 0.0004f);   /* the signal's level: the hiss sits under it */
        gate = bn.env * 30.0f;
        if (gate > 1.0f)
            gate = 1.0f;
        for (k = 0; k < gens; k++) {
            float h, t;
            bn.rng ^= bn.rng << 13;
            bn.rng ^= bn.rng >> 17;
            bn.rng ^= bn.rng << 5;
            y += (float)(int32_t)bn.rng * (1.0f / 2147483648.0f) * 0.0004f * gate;   /* hiss, about -68 dB */
            t = fm_tanhf(g * y) * back;
            h = bn.b0 * t + bn.z1[k];            /* the head bump */
            bn.z1[k] = bn.b1 * t - bn.a1 * h + bn.z2[k];
            bn.z2[k] = bn.b2 * t - bn.a2 * h;
            bn.lp[k] += 0.80f * (h - bn.lp[k]);  /* the highs lost (a one-pole near 11 kHz a generation) */
            y = bn.lp[k];
        }
        /* the transport: wow (0.6 Hz) and flutter (7 Hz), a few samples of delay coming and going */
        bn.wow += 0.6f * (1.0f / 44100.0f);
        if (bn.wow >= 1.0f)
            bn.wow -= 1.0f;
        bn.flut += 7.0f * (1.0f / 44100.0f);
        if (bn.flut >= 1.0f)
            bn.flut -= 1.0f;
        s = y * 16384.0f;
        bnc_line[bn.w] = (int16_t)(s > 32767.0f ? 32767.0f : s < -32768.0f ? -32768.0f : s);
        d = 64.0f + depth * (40.0f * fm_sin_turns(bn.wow) + 4.0f * fm_sin_turns(bn.flut));
        di = (uint32_t)d;
        fr = d - (float)di;
        {
            float p0 = (float)bnc_line[(bn.w - di) & (BNC_LINE - 1u)], p1 = (float)bnc_line[(bn.w - di - 1u) & (BNC_LINE - 1u)];
            x[i] = (p0 + fr * (p1 - p0)) * (1.0f / 16384.0f);
        }
        bn.w = (bn.w + 1u) & (BNC_LINE - 1u);
    }
    for (k = 0; k < gens; k++) {
        bn.lp[k] = undenorm(bn.lp[k]);
        bn.z1[k] = undenorm(bn.z1[k]);
        bn.z2[k] = undenorm(bn.z2[k]);
    }
    bn.env = undenorm(bn.env);
    (void)pk;
}
