/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Dubwise FM contributors */
/* echo.h. Compiled on its own at -O2 (fm1.toml o2). Floats only. */
#include "echo.h"
#include "fastmath.h"
#include "plat.h"                                /* PLAT_POOL */
#include "dsp.h"

static PLAT_POOL int16_t line[ECHO_LINE];        /* the tape: big, so in the pool */
#define LINE_FS 16384.0f                         /* full scale on the tape: 2x headroom for the saturation */

/* the in-loop all-passes (Schroeder): short and gentle. A Schroeder all-pass delays the lows by D (1+g)/(1-g), so
 * DUB-1's 37/89/151/276/441 at g 0.5 held a bass note's repeat back ~270 ms a pass, and a tempo-synced echo drifted
 * late (measured: 657 ms for 600). These smear each repeat by a few ms; the loop reads the tape AP_TOTAL earlier, so
 * a repeat lands on T on average (the lows ~8 ms a pass late, like tape wow) */
#define NAP 5
static const uint16_t AP_LEN[NAP] = {7, 13, 23, 37, 53};
#define AP_TOTAL (7 + 13 + 23 + 37 + 53)
static PLAT_POOL float ap_buf[AP_TOTAL];
static uint16_t ap_pos[NAP];
#define AP_G 0.3f

static echo_cfg_t cfg;
static uint32_t wpos;                            /* the write head */
static float t_now;                              /* the slewed time */
static float hp_x1, hp_y1, lp_y1;                /* the loop's filters */
/* 7.9: BBD, a bucket brigade as Holters & Parker model one (DAFx 2018) and the Juno's and the DM-2's work: its clock
 * runs slower for a longer delay (4,096 stages: clock = 2 x 4,096 / the delay), and its anti-alias filters sit at about
 * a quarter of the clock, so the longer the echo the darker; each pass through the loop darker again. Two one-poles
 * in the loop at that cutoff (after the tone's), and two on each side of the return. No hiss
 * (it would keep the echo from ever going idle): companding cancels without it, so left out */
static float bbd_l1, bbd_l2, bbd_o1, bbd_o2, bbd_r1, bbd_r2, bbd_k = 1.0f;
static float dec_s1, dec_s2;                     /* the decimator's low-pass (two one-poles at ~4 kHz, 44.1 kHz) */
/* 9.7 (the prerelease assessment's finding 7; an A/B): the input to 11,025 Hz through two half-band FIRs, 44.1 to
 * 22.05 kHz and 22.05 to 11.025 kHz: the spring's taps (P1.2; Kaiser, 39 taps, 80 dB down). What folds back then
 * lies above ~4 kHz and 80 dB down, where the two one-poles let a hat's 9-10 kHz fold to 1-2 kHz 15-17 dB under it.
 * ~30 multiplies a line sample; ~2.7 ms more delay */
#ifdef PLAT_HOST                                 /* (the A/B is the simulator's until the owner chooses: 512 B of RAM
                                                  * the device can't spare at the floor) */
#define ECHO_AA 1
#endif
#if ECHO_AA
#define AA_N 10
static const float AA[AA_N] = {-3.918133401e-05f, 3.435328263e-04f, -1.247887089e-03f, 3.310629063e-03f,
                               -7.346797129e-03f, 1.454619641e-02f, -2.690197254e-02f, 4.891961872e-02f,
                               -9.659875189e-02f, 3.150146130e-01f};
#define AA_R 64u
static float aa_x[AA_R], aa_y[AA_R];             /* the 44.1 kHz input's history; the 22.05 kHz stage's */
static uint32_t aa_xi, aa_yi;
static float aa_out;                             /* the line's input this line sample */
static void aa_rest(void)                         /* (the half-bands empty: a start from silence the same each time) */
{
    uint32_t k;
    for (k = 0; k < AA_R; k++)
        aa_x[k] = aa_y[k] = 0.0f;
    aa_xi = aa_yi = 0;
    aa_out = 0.0f;
}
static inline float aa_hb(const float *h, uint32_t at)   /* a half-band at the newest sample of history h */
{
    uint32_t k;
    float a = 0.5f * h[(at - 19u) & (AA_R - 1u)];
    for (k = 0; k < AA_N; k++)
        a += AA[k] * (h[(at - 2u * k) & (AA_R - 1u)] + h[(at - 38u + 2u * k) & (AA_R - 1u)]);
    return a;
}
#else
static void aa_rest(void) {}
#endif
static float up_prev, up_cur, up_lp;             /* the interpolator's two line-rate outputs, and its smoothing */
static float upr_prev, upr_cur, upr_lp;          /* the right side's */
static hp4_t side_hp;                            /* the right's difference, high-passed at 150 Hz, 24 dB/oct */
#define SIDE_A 0.9182f                           /* exp(-2 pi 150 / 11025) */
static float out_r;                              /* line_step's right side */
static uint32_t phase;                           /* 0..3: where in the line sample this 44.1 kHz sample is */
static float vpos;                               /* 10.4: the same, as a fraction, while the tape runs slower */
static float spd_now = 1.0f;                     /* 10.4: the slewed tape speed (1: full, the integer grid) */
static float lim_env = 0.0f, lim_g = 1.0f;
static uint32_t quiet;                           /* line samples in a row: silent in, both heads read zero */
/* 6.3: wow and flutter (after demake's media_block, GPL-3.0-only: a slow wow whose rate wanders, a faint flutter; and
 * DUB-1's depth, a fraction of T): the read heads move by T x WOW x 0.3 % at most, so each repeat bends a few cents,
 * more on every pass, as tape does. The wow's rate wanders 0.4 .. 1.2 Hz with a slow sine (demake: a random walk), so
 * where it is depends only on the time since PLAY, idle or not: a replay is the same, bit for bit (5.1) */
#define WOW_P1 13781u                            /* 0.8 Hz, in line samples (11,025 Hz) */
#define WOW_P2 157500u                           /* its rate's wander, 0.07 Hz */
#define WOW_P3 1575u                             /* the flutter, 7 Hz */
static uint32_t wow_c1, wow_c2, wow_c3;          /* (counters of line samples since PLAY, each in its period: idle or
                                                  * not, and on the line's own grid, so a replay reads the same) */

static void echo_settle(void);
static void stereo_snap(void);
static void xo_clear(void);
void echo_wow_start(void)                       /* (and the line's samples from PLAY: a replay's fall where the pass's did) */
{
    wow_c1 = wow_c2 = wow_c3 = 0;
    if (lim_env < 1e-6f)                         /* (nothing heard from it, -120 dB: whatever it held settles to
                                                  * exactly 0, the engine doesn't run it while stopped and silent; a
                                                  * tail ringing is left alone) */
        echo_settle();
    if (quiet >= ECHO_LINE || lim_env < 1e-3f)   /* (the line's grid from here, so a replay's line samples fall where
                                                  * the pass's did; no click: nothing heard) */
    {
        phase = 0;
        vpos = 0.0f;
    }
}
static inline void wow_count(uint32_t n)
{
    wow_c1 = (wow_c1 + n) % WOW_P1;
    wow_c2 = (wow_c2 + n) % WOW_P2;
    wow_c3 = (wow_c3 + n) % WOW_P3;
}
static int last_heads_zero;
#define IDLE_AFTER ECHO_LINE                     /* the whole tape read as zero: it is empty */

static void echo_settle(void)                    /* (the tape is empty: what's left in the loop is 1e-20s) */
{
    uint32_t i;
    for (i = 0; i < AP_TOTAL; i++)
        ap_buf[i] = 0.0f;
    hp_x1 = hp_y1 = lp_y1 = dec_s1 = dec_s2 = 0.0f;
    aa_rest();
    up_prev = up_cur = up_lp = upr_prev = upr_cur = upr_lp = out_r = 0.0f;
    lim_env = 0.0f;
    lim_g = 1.0f;
    hp4_clear(&side_hp);
    xo_clear();
}

void echo_clear(void)                            /* the tape and the loop's state emptied; its time and settings kept
                                                  * (roadmap 5.2: tails off) */
{
    uint32_t i;
    for (i = 0; i < ECHO_LINE; i++)
        line[i] = 0;
    for (i = 0; i < AP_TOTAL; i++)
        ap_buf[i] = 0.0f;
    hp_x1 = hp_y1 = lp_y1 = dec_s1 = dec_s2 = up_prev = up_cur = up_lp = 0.0f;
    aa_rest();
    upr_prev = upr_cur = upr_lp = out_r = 0.0f;
    lim_env = 0.0f;
    lim_g = 1.0f;
    hp4_clear(&side_hp);
    xo_clear();
}

void echo_init(void)
{
    uint32_t i;
    for (i = 0; i < ECHO_LINE; i++)
        line[i] = 0;
    for (i = 0; i < AP_TOTAL; i++)
        ap_buf[i] = 0.0f;
    for (i = 0; i < NAP; i++)
        ap_pos[i] = 0;
    wpos = 0;
    t_now = 6615.0f;
    hp_x1 = hp_y1 = lp_y1 = dec_s1 = dec_s2 = up_prev = up_cur = up_lp = 0.0f;
    aa_rest();
    bbd_l1 = bbd_l2 = bbd_o1 = bbd_o2 = bbd_r1 = bbd_r2 = 0.0f;
    phase = 0;
    vpos = 0.0f;
    spd_now = 1.0f;
    lim_env = 0.0f;
    lim_g = 1.0f;
    cfg.t = 6615.0f;
    cfg.speed = 1.0f;
    cfg.g = 0.0f;
    cfg.tone = 0.5f;
    cfg.head2 = 0.0f;
    cfg.head3 = 0.0f;
    cfg.freeze = 0;
    cfg.slew = 0.0005f;
    cfg.width = 0.0f;
    cfg.spread = cfg.rt = 1.0f;
    cfg.pan = 0.0f;
    cfg.pingpong = cfg.pp_rl = 0;
    stereo_snap();
    cfg.diffuse = 1;
    cfg.drive = 1.0f;
    upr_prev = upr_cur = upr_lp = out_r = 0.0f;
    hp4_clear(&side_hp);
    quiet = IDLE_AFTER;
}

void echo_config(const echo_cfg_t *c)
{
    cfg = *c;
    if (cfg.t > ECHO_T_MAX)
        cfg.t = ECHO_T_MAX;
    if (cfg.t < 64.0f)
        cfg.t = 64.0f;
    if (!(cfg.speed >= 1.0f) || cfg.aa)          /* (9.7's A/B runs on the integer grid: full speed) */
        cfg.speed = 1.0f;
    if (cfg.speed > ECHO_SPEED_MAX)
        cfg.speed = ECHO_SPEED_MAX;
}

static inline float tap(float d)                 /* the line d samples behind the write head, interpolated */
{
    /* d's whole and fractional parts first, then the head's place: the fraction doesn't depend on where the head is
     * on the tape (wpos - d in floats near 18,000 keeps only ~0.002 of it: a replay, whose head sits elsewhere, read
     * the wow's in-between differently; 6.3) */
    int32_t di = (int32_t)d, i;
    float fd = d - (float)di;
    uint32_t a, b;
    i = (int32_t)wpos - di;                      /* the sample d's whole part back .. */
    if (i < 0)
        i += (int32_t)ECHO_LINE;
    a = (uint32_t)i;
    b = a == 0u ? ECHO_LINE - 1u : a - 1u;       /* .. and the one before it */
    return ((float)line[a] + fd * (float)(line[b] - line[a])) * (1.0f / LINE_FS);
}

/* 12.15: the return's stereo, each gliding (~30 ms) to its setting: how far apart the sides are (negative: swapped,
 * ping-pong from the right, so the swap goes through the middle, no click), the right's time, the pan */
static float spr_now = 1.0f, rt_now = 1.0f, pan_now;
#define ST_SLEW 0.003f
/* R TIME's and the pan's split: Linkwitz-Riley 24 dB/oct at 150 Hz on the line's rate (as the strips' pan, 8.9). The
 * lows, one signal, go to both sides; the highs apart. (The width and ping-pong take a high-passed difference off
 * instead: cheaper, but 1 kHz of the other side stays only ~5 dB down.) The split turns the phase near 150 Hz, so it
 * fades in and out (xo_now), and with neither in use the return is bit for bit as before */
#define XO_HB 0.941341f
#define XO_LB 0.001722f
#define XO_A1 -1.879239f
#define XO_A2 0.886127f
typedef struct { float z[4]; } lr4_t;
static lr4_t xo_lo, xo_l, xo_r;
static float xo_now;
static inline float lr4_run(lr4_t *p, float x, float b0, float b1)
{
    float h1 = b0 * x + p->z[0], h;
    p->z[0] = undenorm(b1 * x - XO_A1 * h1 + p->z[1]);
    p->z[1] = undenorm(b0 * x - XO_A2 * h1);
    h = b0 * h1 + p->z[2];
    p->z[2] = undenorm(b1 * h1 - XO_A1 * h + p->z[3]);
    p->z[3] = undenorm(b0 * h1 - XO_A2 * h);
    return h;
}
static void xo_clear(void)
{
    uint32_t k;
    for (k = 0; k < 4u; k++)
        xo_lo.z[k] = xo_l.z[k] = xo_r.z[k] = 0.0f;
}
static inline float spr_want(void) { return cfg.pingpong && cfg.pp_rl ? -cfg.spread : cfg.spread; }
#define GLIDE_MIN 1e-6f                          /* (at least this much a line sample: a float near 1 can't take less
                                                  * than 6e-8, and a glide that only slows would stop short) */
static inline float glide(float now, float to, float k)
{
    float d = to - now, s = d * k;
    if (fm_fabsf(d) <= GLIDE_MIN)
        return to;
    return now + (fm_fabsf(s) >= GLIDE_MIN ? s : d > 0.0f ? GLIDE_MIN : -GLIDE_MIN);
}
static void stereo_snap(void)                    /* (silent: nothing to glide) */
{
    spr_now = spr_want();
    rt_now = cfg.rt;
    pan_now = cfg.pan;
    xo_now = rt_now != 1.0f || pan_now != 0.0f ? 1.0f : 0.0f;
    xo_clear();
}

static float line_step(float x)                  /* one line-rate sample: the input in, the return out */
{
    float h1, h2, h3 = 0.0f, hl, y, l, lo, rawl, rawr;   /* (the return's lows; its sides unsplit) */
    uint32_t k;
    int32_t w;
    float tw;
    t_now += (cfg.t - t_now) * cfg.slew;         /* ~180 ms (a dive: its own): the tape's speed changes, not jumps */
    tw = t_now;
    if (cfg.wow > 0.0f) {                        /* 6.3: the wow (0.8 Hz +- 0.4, wandering) and a faint flutter (7 Hz) */
        float c2 = (float)wow_c2 * (1.0f / (float)WOW_P2), ph;   /* (0.9095: the wander's 0.4 Hz / (2 pi 0.07 Hz)) */
        ph = (float)wow_c1 * (1.0f / (float)WOW_P1) - 0.9095f * fm_sin_turns(c2 + 0.25f);   /* (the rate's integral) */
        ph -= (float)(int32_t)ph;
        if (ph < 0.0f)
            ph += 1.0f;
        tw = t_now * (1.0f + cfg.wow * 0.003f * (0.95f * fm_sin_turns(ph)
                                                  + 0.05f * fm_sin_turns((float)wow_c3 * (1.0f / (float)WOW_P3))));
    }
    h1 = tap(tw);
    h2 = tap(2.0f * tw);
    if (cfg.head3 > 0.0f)                        /* 7.1: 3T, or as far as the tape goes (T over 0.55 s) */
        h3 = tap(fm_minf(3.0f * tw, (float)(ECHO_LINE - 4u)));
    last_heads_zero = h1 == 0.0f && h2 == 0.0f && h3 == 0.0f;
    hl = tap((cfg.pingpong ? 2.0f : 1.0f) * tw - (float)AP_TOTAL);   /* the loop's own read: the all-passes' delay
                                                                         * taken off (ping-pong: from 2T) */
    if (cfg.freeze) {                            /* held: the tape loops as it is (no filters, no new input) */
        y = cfg.pingpong ? h2 : h1;
        goto write;
    }
    /* the loop: high-pass ~80 Hz, tone low-pass, five all-passes, gain, saturation */
    y = undenorm(0.955f * (hp_y1 + hl - hp_x1));
    hp_x1 = hl;
    hp_y1 = y;
    lp_y1 = undenorm(lp_y1 + cfg.tone * (y - lp_y1));
    y = lp_y1;
    if (cfg.bbd) {                               /* 7.9: then the bucket brigade's filters, at a quarter of its clock:
                                                  * each pass through both (TONE and the chip's) */
        float fc = fm_minf(2048.0f * ECHO_RATE / tw, 4500.0f);
        bbd_k = 1.0f - fm_expf(-6.2831853f * fc / ECHO_RATE);
        bbd_l1 = undenorm(bbd_l1 + bbd_k * (y - bbd_l1));
        bbd_l2 = undenorm(bbd_l2 + bbd_k * (bbd_l1 - bbd_l2));
        y = bbd_l2;
    }
    if (cfg.diffuse) {
        float *bp = ap_buf;
        for (k = 0; k < NAP; k++) {
            float d = bp[ap_pos[k]], v = undenorm(y + AP_G * d);
            bp[ap_pos[k]] = v;
            y = d - AP_G * v;
            if (++ap_pos[k] == AP_LEN[k])
                ap_pos[k] = 0;
            bp += AP_LEN[k];
        }
    }
    {
        float g = cfg.pingpong ? cfg.g * cfg.g : cfg.g;   /* (a lap of 2T: two repeats' worth) */
        y = cfg.drive > 1.0f ? fm_tanhf(cfg.drive * (g * y + x)) / cfg.drive : fm_tanhf(g * y + x);
    }
write:
    w = (int32_t)(y * LINE_FS);
    if (w >= -1 && w <= 1)                       /* (a tape step either side of 0 written as 0, -78 dBFS: with the wow's
                                                  * moving read, the loop can't hold a +-1 limit cycle for ever, so it
                                                  * empties and goes idle as it did; 6.3) */
        w = 0;
    line[wpos] = (int16_t)(w > 32767 ? 32767 : w < -32768 ? -32768 : w);
    if (++wpos == ECHO_LINE)
        wpos = 0;
    /* the return: the raw heads, then the peak limiter (-6 dBFS, instant attack, ~150 ms release), on both sides */
    if (spr_now != spr_want())                   /* 12.15 */
        spr_now = glide(spr_now, spr_want(), ST_SLEW);
    if (rt_now != cfg.rt)                        /* (as the time: the repeats bend, no jump) */
        rt_now = glide(rt_now, cfg.rt, cfg.slew);
    if (cfg.pingpong) {                          /* odd repeats (T) left, even (2T, one g down) right: their mid on
                                                  * both, their difference above ~150 Hz apart (the lows centred) */
        float r = (cfg.g > 1.0f ? 1.0f : cfg.g) * h2, d = hp4_run(&side_hp, SIDE_A, 0.75f * (h1 - r)) * spr_now;
        y = 0.75f * (h1 + r);                    /* (the highs all on their side: 1.5 x; the lows 0.75 x on both) */
        out_r = y - d;
        rawl = y + 0.75f * (h1 - r) * spr_now;
        rawr = y - 0.75f * (h1 - r) * spr_now;
        lo = y;
        y += d;
    } else if ((y = h1 + cfg.head2 * h2 + cfg.head3 * h3), cfg.width > 0.0f || rt_now != 1.0f) {   /* the right reads later (12.15: or at a
                                                  * time of its own); only its difference above ~120 Hz */
        float d = tap(fm_minf(tw * rt_now + cfg.width, (float)(ECHO_LINE - 4u))) + cfg.head2 * h2 + cfg.head3 * h3 - y;
        out_r = y + hp4_run(&side_hp, SIDE_A, d) * spr_now;
        lo = rawl = y;
        rawr = y + d * spr_now;
    } else {
        out_r = lo = rawl = rawr = y;
    }
    if (pan_now != cfg.pan)
        pan_now = glide(pan_now, cfg.pan, ST_SLEW);
    {                                            /* 12.15: R TIME (not in ping-pong) or the pan: the split */
        float want = (rt_now != 1.0f && !cfg.pingpong) || pan_now != 0.0f ? 1.0f : 0.0f;
        if (xo_now != want) {
            xo_now = glide(xo_now, want, ST_SLEW);
            if (xo_now == 0.0f)
                xo_clear();
        }
        if (xo_now > 0.0f) {
            float a = 0.125f * (1.0f + pan_now);   /* turns: constant power, 1 and 1 in the middle */
            float gl = pan_now != 0.0f ? 1.41421356f * fm_sin_turns(0.25f - a) : 1.0f;
            float gr = pan_now != 0.0f ? 1.41421356f * fm_sin_turns(a) : 1.0f, up;
            lo = lr4_run(&xo_lo, lo, XO_LB, 2.0f * XO_LB);
            rawl = lr4_run(&xo_l, rawl, XO_HB, -2.0f * XO_HB);
            rawr = lr4_run(&xo_r, rawr, XO_HB, -2.0f * XO_HB);
            /* the far side's highs are carried over, not lost (ping-pong's other half): what a side gives up, less
             * the 3 dB, so a mono echo keeps its power */
            up = pan_now > 0.0f ? (gr - 1.0f) * rawl : (gl - 1.0f) * rawr;
            if (pan_now > 0.0f)
                rawr += up, rawl *= gl;
            else if (pan_now < 0.0f)
                rawl += up, rawr *= gr;
            y += xo_now * (lo + rawl - y);
            out_r += xo_now * (lo + rawr - out_r);
            if (fm_fabsf(y) < 1e-12f)            /* (the biquads' last 1e-25s are silence: the echo can go idle) */
                y = 0.0f;
            if (fm_fabsf(out_r) < 1e-12f)
                out_r = 0.0f;
        }
    }
    if (cfg.bbd) {                               /* 7.9: the return's own filters (its first repeat too) */
        bbd_o1 = undenorm(bbd_o1 + bbd_k * (y - bbd_o1));
        bbd_o2 = undenorm(bbd_o2 + bbd_k * (bbd_o1 - bbd_o2));
        bbd_r1 = undenorm(bbd_r1 + bbd_k * (out_r - bbd_r1));
        bbd_r2 = undenorm(bbd_r2 + bbd_k * (bbd_r1 - bbd_r2));
        y = bbd_o2;
        out_r = bbd_r2;
    }
    l = fm_maxf(fm_fabsf(y), fm_fabsf(out_r));
    lim_env = l > lim_env ? l : undenorm(lim_env * 0.9994f);
    lim_g = lim_env > 0.5f ? 0.5f / lim_env : 1.0f;
    out_r *= lim_g;
    return y * lim_g;
}

static void echo_run_slow(const float *in, float *out, float *outr, uint32_t n);

void echo_run(const float *in, float *out, float *outr, uint32_t n)
{
    uint32_t i;
    if (quiet >= IDLE_AFTER && !cfg.freeze) {    /* idle: the tape empty, nothing coming in: costs nothing */
        for (i = 0; i < n && fm_fabsf(in[i]) < 1e-15f; i++)   /* (a send's last 1e-25s are silence too) */
            ;
        if (i == n) {
            if (spd_now == 1.0f && cfg.speed == 1.0f) {
                phase += n;                      /* (the grid runs on through the silence) */
                wow_count(phase / 4u);
                phase %= 4u;
                vpos = (float)phase * 0.25f;
            } else {                             /* 10.4: slower, the line samples a fraction a sample */
                uint32_t k;
                vpos += (float)n * (0.25f / cfg.speed);
                k = (uint32_t)vpos;
                vpos -= (float)k;
                wow_count(k);
                spd_now = cfg.speed;             /* (an empty tape has nothing to bend: its speed is there at once) */
                phase = (uint32_t)(vpos * 4.0f);
                if (spd_now == 1.0f)             /* (back to full speed: the integer grid, from its start) */
                    phase = 0, vpos = 0.0f;
            }
            for (i = 0; i < n; i++)
                out[i] = outr[i] = 0.0f;
            stereo_snap();
            t_now = cfg.t;                       /* (an empty tape has nothing to bend: the time is there at once) */
            return;
        }
        quiet = 0;
    }
    if (spd_now != 1.0f || cfg.speed != 1.0f) {  /* 10.4: the tape slower (or on its way back): the fractional grid */
        echo_run_slow(in, out, outr, n);
        return;
    }
    for (i = 0; i < n; i++) {
        float x = fm_fabsf(in[i]) < 1e-15f ? 0.0f : in[i];   /* (-300 dB and under: nothing; a replay then the same) */
#if ECHO_AA
        if (cfg.aa) {                            /* 9.7: the half-bands (the one-poles' state kept at rest) */
            aa_xi = (aa_xi + 1u) & (AA_R - 1u);
            aa_x[aa_xi] = x;
            if (phase & 1u) {                    /* (every other sample: the 22.05 kHz stage) */
                aa_yi = (aa_yi + 1u) & (AA_R - 1u);
                aa_y[aa_yi] = aa_hb(aa_x, aa_xi);
                if (phase == 3u)                 /* (every fourth: the 11,025 Hz one) */
                    aa_out = undenorm(aa_hb(aa_y, aa_yi));
            }
            dec_s2 = aa_out;
        } else
#endif
        {
            dec_s1 = undenorm(dec_s1 + 0.44f * (x - dec_s1));   /* ~4 kHz, twice: images below 5.5 kHz kept out */
            dec_s2 = undenorm(dec_s2 + 0.44f * (dec_s1 - dec_s2));
        }
        if (++phase == 4u) {
            phase = 0;
            wow_count(1u);
            up_prev = up_cur;
            upr_prev = upr_cur;
            up_cur = line_step(dec_s2);
            upr_cur = out_r;
            if (x == 0.0f && fm_fabsf(dec_s2) < 1e-12f && up_cur == 0.0f && last_heads_zero) {   /* (the decimator's
                                                  * last 1e-25s count as silence: it never quite reaches 0) */
                if (++quiet == IDLE_AFTER)       /* idle from here: every part of it back to exactly 0 (a start from
                                                  * silence then the same each time, bit for bit: a replay, 5.1) */
                    echo_settle();
            } else                               /* (9.1: braced. The else went with the inner if, so quiet was reset
                                                  * on every silent sample and the echo never idled) */
                quiet = 0;
        }
        /* back up: linear between the last two line samples (a line sample late), then smoothed */
        up_lp = undenorm(up_lp + 0.5f * ((up_prev + (up_cur - up_prev) * (float)phase * 0.25f) - up_lp));
        out[i] = up_lp;
        upr_lp = undenorm(upr_lp + 0.5f * ((upr_prev + (upr_cur - upr_prev) * (float)phase * 0.25f) - upr_lp));
        outr[i] = upr_lp;
    }
    vpos = (float)phase * 0.25f;
}

/* 10.4: the tape slower than full speed (after KO DUB's divided tape speed, GPL-3.0: the idea, not its code). A line
 * sample every 4 x speed samples, the speed gliding to its setting as the time does (the same slew, a line sample at
 * a time), so a change bends the pitch like a tape motor; the decimator's low-pass follows the line's rate down (its
 * images stay out), and the return is interpolated across the longer line sample. Back at full speed, on the next
 * line sample, it returns to the integer grid above. Costs about as much as full speed, at most: fewer line samples */
static void echo_run_slow(const float *in, float *out, float *outr, uint32_t n)
{
    uint32_t i;
    float k = 1.0f - fm_expf(-0.58f / spd_now);  /* (0.44 at full speed: ~4 kHz; follows the line's rate down) */
    for (i = 0; i < n; i++) {
        float x = fm_fabsf(in[i]) < 1e-15f ? 0.0f : in[i];
        dec_s1 = undenorm(dec_s1 + k * (x - dec_s1));
        dec_s2 = undenorm(dec_s2 + k * (dec_s1 - dec_s2));
        vpos += 0.25f / spd_now;
        if (vpos >= 1.0f) {
            vpos -= 1.0f;
            wow_count(1u);
            spd_now += (cfg.speed - spd_now) * cfg.slew;   /* (the motor: as the time's slew) */
            if (fm_fabsf(spd_now - cfg.speed) < 1e-4f)
                spd_now = cfg.speed;
            up_prev = up_cur;
            upr_prev = upr_cur;
            up_cur = line_step(dec_s2);
            upr_cur = out_r;
            if (x == 0.0f && fm_fabsf(dec_s2) < 1e-12f && up_cur == 0.0f && last_heads_zero) {
                if (++quiet == IDLE_AFTER)
                    echo_settle();
            } else
                quiet = 0;
            if (spd_now == 1.0f) {               /* (full speed again: the integer grid from this line sample) */
                vpos = 0.0f;
                phase = 0;
            }
        }
        up_lp = undenorm(up_lp + 0.5f * ((up_prev + (up_cur - up_prev) * vpos) - up_lp));
        out[i] = up_lp;
        upr_lp = undenorm(upr_lp + 0.5f * ((upr_prev + (upr_cur - upr_prev) * vpos) - upr_lp));
        outr[i] = upr_lp;
        if (spd_now == 1.0f && cfg.speed == 1.0f && vpos == 0.0f && i + 1u < n) {   /* (the rest of the block on it) */
            echo_run(in + i + 1u, out + i + 1u, outr + i + 1u, n - i - 1u);
            return;
        }
    }
}

float echo_gr(void) { return lim_g; }
float echo_t_now(void) { return t_now; }
float echo_speed_now(void) { return spd_now; }

int echo_idle(void) { return quiet >= IDLE_AFTER; }
