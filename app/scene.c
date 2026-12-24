/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Dubwise FM contributors */
/* 11.2: the screen's modes on the DUB page (LFO: INFO, SPLIT, SHOW). INFO is the page as it was. SPLIT keeps the
 * header, the strips and the knobs' line, and the middle becomes a small live scene of the dub bus. SHOW is the whole
 * screen a Kingston sound system at work: the stacks' cones pumping with the kick, the bass and the chords, the tape
 * echo's reels turning at the tape's own speed (slower on a long echo, a dive), the spring tank shaking with the
 * spring, a siren's beacon, the Big Knob's arc, a lamp a channel (playing, muted, thrown), the runway's count and,
 * for a moment, whatever the FM-1 has just said (a knob's value, a mute), so nothing played is hidden.
 *
 * Only the drawing changes: every key and knob does what it does on the DUB page. It reads only what the engine
 * already measures (the channels' and returns' peaks, the echo's time and speed), in the main loop: no cost to the
 * audio. SHOW draws at most 15 frames a second (a frame ~21 ms on the bus at 44 MHz), SPLIT's middle 20. Part of the
 * unity build: dub.c includes it. */

enum { VIEW_INFO, VIEW_SPLIT, VIEW_SHOW, VIEW_N };
static const char *const VIEW_NAME[VIEW_N] = {"INFO", "SPLIT", "SHOW"};

static struct {
    uint8_t view;
    uint32_t t;                                  /* the last frame */
    float lvl[NCH];                              /* each channel's level, smoothed (fast up, slower down) */
    float ech, spr, crash;                       /* the echo's and the spring's returns; a crash's shake */
    float reel, beacon;                          /* the reels' angle (turns); the beacon's */
    uint32_t ring[NCH];                          /* 11.4: a channel's throw seen until (ms) */
} sc;

/* a quarter-wave sine table (turns) for the spokes and the beacon: no libm in the main loop's drawing */
static float sc_sin(float turns)
{
    static const float Q[17] = {0.0f, 0.0980f, 0.1951f, 0.2903f, 0.3827f, 0.4714f, 0.5556f, 0.6344f, 0.7071f,
                                0.7730f, 0.8315f, 0.8819f, 0.9239f, 0.9569f, 0.9808f, 0.9952f, 1.0f};
    float p = turns - (float)(int32_t)turns, s = 1.0f;
    int32_t i;
    if (p < 0.0f)
        p += 1.0f;
    if (p >= 0.5f) {
        p -= 0.5f;
        s = -1.0f;
    }
    if (p > 0.25f)
        p = 0.5f - p;
    i = (int32_t)(p * 64.0f + 0.5f);
    return s * Q[i > 16 ? 16 : i];
}
static float sc_cos(float turns) { return sc_sin(turns + 0.25f); }

static void sc_disc(int32_t cx, int32_t cy, int32_t r, uint16_t c)   /* a filled circle, a row at a time */
{
    int32_t y, x;
    for (y = -r; y <= r; y++) {
        for (x = r; x > 0 && x * x + y * y > r * r; x--)
            ;
        cv_rect(cx - x, cy + y, 2 * x + 1, 1, c);
    }
}

static void sc_update(uint32_t now)              /* the scene's state from the engine's meters */
{
    float dt = sc.t ? (float)(now - sc.t) * 0.001f : 0.0f, k;
    uint32_t ch;
    if (dt > 0.2f)
        dt = 0.2f;
    sc.t = now;
    for (ch = 0; ch < NCH; ch++) {
        float p = eng_ch_peak(ch);
        sc.lvl[ch] = p > sc.lvl[ch] ? p : sc.lvl[ch] * (1.0f - 6.0f * dt);
        if (ctl_get(P_CH(ch, CHF_THROW)))
            sc.ring[ch] = now + 400u;
    }
    k = eng_echo_ret_peak();
    sc.ech = k > sc.ech ? k : sc.ech * (1.0f - 3.0f * dt);
    k = eng_spring_ret_peak();
    if (k > sc.spr + 0.2f)
        sc.crash = 1.0f;                         /* (a sudden jump: the tank struck) */
    sc.spr = k > sc.spr ? k : sc.spr * (1.0f - 3.0f * dt);
    sc.crash *= 1.0f - 4.0f * dt;
    if (now < dub.spin_until)                    /* 11.4: the rewind: the reels spin back, fast */
        sc.reel -= dt * 4.0f;
    else if (eng_playing() || sc.ech > 0.003f)   /* the reels: a turn a second at full speed, slower slowed */
        sc.reel += dt * 1.0f / echo_speed_now();
    sc.beacon += dt * 1.5f;
}

static uint16_t sc_glow(float v, uint16_t lo, uint16_t hi) { return v > 0.25f ? hi : v > 0.04f ? lo : C_LINE; }

static void sc_cabinet(int32_t x, int32_t y, int32_t w, int32_t h, float lvl, uint16_t col)
{
    int32_t r = h / 2 - 5, cr = r - 4 + (int32_t)(fm_minf(lvl, 1.0f) * 5.0f);   /* the cone pumps out */
    cv_rect(x, y, w, h, RGB(58, 44, 34));        /* the box */
    cv_rect(x + 2, y + 2, w - 4, h - 4, RGB(26, 20, 16));
    sc_disc(x + w / 2, y + h / 2, r, RGB(50, 50, 54));   /* the surround */
    sc_disc(x + w / 2, y + h / 2, cr > 2 ? cr : 2, sc_glow(lvl, RGB(90, 84, 76), col));
    sc_disc(x + w / 2, y + h / 2, 3, C_BLACK);   /* the dust cap */
}

static void sc_reel(int32_t cx, int32_t cy, int32_t r, float turns, uint16_t c)
{
    int32_t i;
    sc_disc(cx, cy, r, RGB(70, 66, 60));
    sc_disc(cx, cy, r - 3, RGB(30, 28, 26));
    for (i = 0; i < 3; i++) {                    /* three spokes */
        float a = turns + (float)i / 3.0f;
        cv_line(cx, cy, cx + (int32_t)((float)(r - 3) * sc_cos(a)), cy + (int32_t)((float)(r - 3) * sc_sin(a)), c);
    }
    sc_disc(cx, cy, 2, c);
}

static void sc_spring(int32_t x, int32_t y, int32_t w, int32_t h, float amt)   /* the tank and its coil */
{
    int32_t i, mid = y + h / 2, a = 2 + (int32_t)(fm_minf(amt, 1.0f) * (float)(h / 2 - 3));
    cv_rect(x, y, w, h, RGB(54, 54, 60));
    cv_rect(x + 2, y + 2, w - 4, h - 4, RGB(20, 20, 24));
    for (i = 0; i + 4 < w - 8; i += 4) {         /* a zigzag, as wide as the spring is loud */
        int32_t s = (i / 4) & 1 ? a : -a;
        cv_line(x + 4 + i, mid - s, x + 8 + i, mid + s, sc_glow(amt + 0.05f, C_GRAY, C_AMB));
    }
}

static void sc_bigknob(int32_t cx, int32_t cy, int32_t r)   /* the Big Knob's arc: its steps, where it is */
{
    int32_t s = hpf_detent(ctl_get(P_HPF_RES)), n = HPF_STEPS, v = ctl_get(P_HPF_STEP), i;
    for (i = 0; i <= n; i += s) {
        float a = 0.375f + 0.75f * (float)i / (float)n;   /* (from lower left, round over the top, to lower right) */
        int32_t x = cx + (int32_t)((float)r * sc_cos(a)), y = cy + (int32_t)((float)r * sc_sin(a));
        cv_rect(x - 1, y - 1, 3, 3, i <= v && v > 0 ? C_RED : C_LINE);
    }
    cv_text(cx - text_w(&FONT_XS, bk_name(v)) / 2, cy - 4, &FONT_XS, bk_name(v), v ? C_RED : C_GRAY);
}

static void sc_lamps(int32_t y, uint32_t now)    /* a lamp a channel: lit with its level, dim muted, white thrown */
{
    uint32_t ch;
    for (ch = 0; ch < NCH; ch++) {
        int32_t x = 6 + (int32_t)ch * 29;
        int muted = ctl_get(P_CH(ch, CHF_MUTE)) != 0;
        uint16_t c = now < sc.ring[ch] || now < dub.flash_until[ch] ? C_WHITE   /* (thrown; 11.4: a mute landing) */
                     : muted ? RGB(40, 40, 44) : sc_glow(sc.lvl[ch], RGB(90, 120, 90), C_GREEN);
        cv_rect(x, y, 24, 8, c);
        cv_text(x + 1, y + 10, &FONT_T, CH_SHORT[ch], muted ? C_DIM : C_GRAY);
    }
}

static void sc_throws(uint32_t now)          /* 11.4: a thrown channel's sound flies from its lamp into the echo, the
                                                  * spring, or both: four dots along the way, moving */
{
    uint32_t ch;
    for (ch = 0; ch < NCH; ch++) {
        int32_t dest = ctl_get(P_CH(ch, CHF_THROW_DEST)), x0 = 18 + (int32_t)ch * 29, y0 = 206, j, w;
        if (now >= sc.ring[ch])
            continue;
        for (w = 0; w < 2; w++) {                /* (0: the echo, 1: the spring) */
            int32_t x1 = 120, y1 = w ? 120 : 84;
            if ((w == 0 && dest == DEST_SPRING) || (w == 1 && dest == DEST_ECHO))
                continue;
            for (j = 0; j < 4; j++) {
                int32_t f = (int32_t)((now / 8u + (uint32_t)j * 18u) % 72u);   /* (0..71: along the way) */
                cv_rect(x0 + (x1 - x0) * f / 72 - 1, y0 + (y1 - y0) * f / 72 - 1, 3, 3, w ? C_AMB : C_WHITE);
            }
        }
    }
}

static void sc_overlay(int32_t y, uint32_t now)  /* what was just said, the runway's count, ONE */
{
    char n[12];
    runway_t r = runway_now();
    if (dub.one_until && now < dub.one_until)
        cv_text(120 - text_w(&FONT_L, "ONE") / 2, y, &FONT_L, "ONE", C_GREEN);
    else if (r.on && ctl_get(P_RUNWAY_NUM)) {
        int_text((int32_t)r.left, n);
        cv_text(120 - text_w(&FONT_L, n) / 2, y, &FONT_L, n, C_AMB);
    }
    if (now < msg.until && msg.text[0][0]) {     /* a knob's value, a mute: as the header shows it, for a moment */
        int32_t w = text_w(&FONT_XS, msg.text[0]), w2 = text_w(&FONT_XS, msg.text[1]);
        int32_t bw = (w > w2 ? w : w2) + 16;
        if (bw < 96)                             /* (wide enough to cover the Big Knob's word under it) */
            bw = 96;
        cv_rect(120 - bw / 2, y + 12, bw, 40, C_BLACK);
        cv_rect(120 - bw / 2, y + 12, bw, 1, C_LINE);
        cv_rect(120 - bw / 2, y + 51, bw, 1, C_LINE);
        cv_text(120 - w / 2, y + 18, &FONT_XS, msg.text[0], C_WHITE);
        cv_text(120 - w2 / 2, y + 32, &FONT_XS, msg.text[1], C_HI);
    }
}

static void sc_show_scene(uint32_t now)          /* the whole screen, drawn in the band set up by the caller */
{
    char t[24], n[8];
    float chords = fm_maxf(sc.lvl[CH_SKANK], fm_maxf(sc.lvl[CH_ORGAN], sc.lvl[CH_HATS]));
    cv_rect(0, 196, 240, 44, RGB(18, 16, 14));   /* the yard */
    /* the two stacks: the tops with the chords, the middles with the kick, the bottoms with the bass */
    sc_cabinet(4, 30, 60, 54, chords, RGB(250, 200, 90));
    sc_cabinet(4, 86, 60, 54, sc.lvl[CH_KICK], RGB(250, 140, 60));
    sc_cabinet(4, 142, 60, 54, sc.lvl[CH_BASS], RGB(240, 90, 60));
    sc_cabinet(176, 30, 60, 54, chords, RGB(250, 200, 90));
    sc_cabinet(176, 86, 60, 54, sc.lvl[CH_KICK], RGB(250, 140, 60));
    sc_cabinet(176, 142, 60, 54, sc.lvl[CH_BASS], RGB(240, 90, 60));
    /* the tape echo: its reels at the tape's speed, its time */
    cv_rect(72, 40, 96, 58, RGB(64, 58, 50));
    cv_rect(74, 42, 92, 54, RGB(36, 32, 28));
    sc_reel(96, 64, 16, sc.reel, sc_glow(sc.ech, C_GRAY, C_AMB));
    sc_reel(144, 64, 16, sc.reel * 0.92f, sc_glow(sc.ech, C_GRAY, C_AMB));
    cv_rect(96, 82, 48, 2, sc_glow(sc.ech, C_DIM, C_AMB));   /* the tape between the heads */
    t[0] = 0;
    text_cat(t, "ECHO ");
    text_cat(t, echo_div_name(echo_div_ui()));
    if (echo_speed_now() > 1.01f)
        text_cat(t, " SLOW");
    cv_text(80, 44, &FONT_T, t, C_GRAY);
    /* the spring tank */
    sc_spring(72, 104, 96, 30, fm_maxf(sc.spr * 1.5f, sc.crash));
    cv_text(80, 106, &FONT_T, "SPRING", C_GRAY);
    /* the siren's beacon, turning while a siren sounds */
    if (sc.lvl[CH_VOX] > 0.02f) {
        float a = sc.beacon;
        sc_disc(120, 16, 6, C_RED);
        cv_line(120, 16, 120 + (int32_t)(40.0f * sc_cos(a)), 16 + (int32_t)(10.0f * sc_sin(a)), C_RED);
        cv_line(120, 16, 120 - (int32_t)(40.0f * sc_cos(a)), 16 - (int32_t)(10.0f * sc_sin(a)), C_AMB);
    } else
        sc_disc(120, 16, 5, RGB(70, 30, 26));
    /* the Big Knob */
    sc_bigknob(120, 168, 22);
    /* the tempo and the bar, small, top left */
    tempo_text(t);
    cv_text(4, 4, &FONT_T, t, C_GRAY);
    if (eng_playing()) {
        runway_t r = runway_now();
        t[0] = 0;
        int_text((int32_t)r.bar + 1, n);
        text_cat(t, n);
        text_cat(t, "/");
        int_text((int32_t)r.cyc, n);
        text_cat(t, n);
        cv_text(236 - text_w(&FONT_T, t), 4, &FONT_T, t, r.on ? C_AMB : C_GRAY);
    }
    sc_lamps(208, now);
    sc_throws(now);
    sc_overlay(140, now);
}

static void scene_show(uint32_t now)             /* SHOW: the whole screen, in four bands of 60 rows */
{
    int32_t b;
    for (b = 0; b < 4; b++) {
        cv_begin(240, 60, C_BLACK);
        cv_oy = -b * 60;
        cv_y0 = 0;
        cv_y1 = 60;
        sc_show_scene(now);
        cv_blit(0, (uint32_t)(b * 60));
    }
}

static void scene_split(uint32_t now)            /* SPLIT: the middle panel: small stacks, the reels, the spring */
{
    float chords = fm_maxf(sc.lvl[CH_SKANK], sc.lvl[CH_ORGAN]);
    char n[12];
    runway_t r = runway_now();
    (void)now;
    cv_begin(240, CENTRE_H, C_BLACK);
    cv_rect(0, 0, 240, 1, C_LINE);
    sc_cabinet(4, 4, 34, 34, chords, RGB(250, 200, 90));
    sc_cabinet(4, 38, 34, 34, fm_maxf(sc.lvl[CH_KICK], sc.lvl[CH_BASS]), RGB(240, 110, 60));
    sc_cabinet(202, 4, 34, 34, chords, RGB(250, 200, 90));
    sc_cabinet(202, 38, 34, 34, fm_maxf(sc.lvl[CH_KICK], sc.lvl[CH_BASS]), RGB(240, 110, 60));
    sc_reel(70, 22, 14, sc.reel, sc_glow(sc.ech, C_GRAY, C_AMB));
    sc_reel(110, 22, 14, sc.reel * 0.92f, sc_glow(sc.ech, C_GRAY, C_AMB));
    sc_spring(50, 44, 80, 26, fm_maxf(sc.spr * 1.5f, sc.crash));
    if (dub.one_until && plat_ms() < dub.one_until)
        cv_text(140, 22, &FONT_L, "ONE", C_GREEN);
    else if (r.on && ctl_get(P_RUNWAY_NUM)) {    /* the runway: its count, as INFO shows it */
        int_text((int32_t)r.left, n);
        cv_text(160 - text_w(&FONT_L, n) / 2, 22, &FONT_L, n, C_AMB);
    } else
        sc_bigknob(166, 40, 24);
    cv_blit(0, CENTRE_Y);
}

static void view_next(void)                      /* LFO on the DUB page: the next mode, the screen drawn again */
{
    sc.view = (uint8_t)((sc.view + 1u) % VIEW_N);
    dub.dirty_hdr = dub.dirty_strips = dub.dirty_centre = dub.dirty_foot = 1;
    dub.page_drawn = 0xFFu;                      /* (all of it: a page change) */
    app_say("SCREEN", VIEW_NAME[sc.view]);
}
