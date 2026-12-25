/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Dubwise FM contributors */
/* The SETUP page (GLO; docs/interface-spec.md 4, 5.4), first version: the cycle and its runway, the cue lead,
 * reduced motion and the test tones. KNOB 1 (or SELECT) moves through the list, KNOB 2 (or PRESET) changes the
 * item. Part of the unity build: dub.c includes it. Saved with SAVE (but the test tones). */

enum { SU_CYCLE, SU_RUNWAY, SU_KEYS, SU_NUM, SU_TICK, SU_REDUCED, SU_SAVER, SU_LEAD, SU_LOCK_MIDI, SU_HPF_ON, SU_HPF_RES, SU_THROW_VEL, SU_CLOCK,
       SU_TIER, SU_PERF, SU_AUTOSAVE, SU_REC_QUANT, SU_REC_MODE, SU_REC_OFFSET, SU_REC_CLICK, SU_STEMS, SU_LEARN, SU_USB_PORT, SU_DICE_LINE, SU_HELP, SU_TONES, SU_SHOTS, SU_OUTPUT, SU_DESK, SU_KC0, SU_KC6 = SU_KC0 + KC_N - 1, SU_BKRES, SU_DEVLOG, SU_SIMPLE, SU_SLOT_SAVE, SU_SLOT_LOAD, SU_KIT, SU_DEMO, SU_STEPPERS, SU_NEW, SU_ORDER,
       SU_CTRL, SU_CTRL_CH, SU_CTRL_SEQ, SU_LIGHTS, SU_N };   /* 13.2: controller mode (ctrl.c): three views of P_CTRL */
static const char *const SU_NAME[SU_N] = {"CYCLE", "RUNWAY", "RUNWAY ON KEYS", "COUNTDOWN NUMERALS", "CUE TICK",
                                          "REDUCED MOTION", "SCREEN SAVER", "CUE LEAD", "LOCK MIDI IN", "BIG KNOB ON", "BIG KNOB STEPS",
                                          "THROW VELOCITY", "MIDI CLOCK", "GUARD TIER",
                                          "PERFORMANCE", "AUTOSAVE", "REC QUANTISE", "REC MODE", "REC OFFSET", "CLICK", "USB STEMS", "MIDI LEARN", "USB PORT",
                                          "DICE ON LINE", "HELP", "TEST TONES", "ONE SHOTS", "OUTPUT", "DESK", "COLOUR BIG KNOB", "COLOUR ALGORITHM", "COLOUR PRESET",
                                          "COLOUR KNOB 1", "COLOUR KNOB 2", "COLOUR KNOB 3", "COLOUR KNOB 4", "BIG KNOB RESONANCE", "DEV LOG", "SIMPLE",
                                          "SAVE TO SLOT", "LOAD SLOT", "LOAD KIT", "DEMO SONG", "UK STEPPERS",
                                          "NEW PROJECT", "ORDER", "CONTROLLER", "DESK CHANNEL", "SEQ OUT", "LIGHTS"};
static const uint16_t SU_ID[SU_N] = {P_CYCLE, P_RUNWAY, P_RUNWAY_KEYS, P_RUNWAY_NUM, P_TICK, P_REDUCED, P_SAVER, P_LEAD,
                                     P_LOCK_MIDI, P_HPF_ON, P_HPF_RES, P_THROW_VEL, P_CLOCK, P_TIER_LOCK, 0, P_AUTOSAVE, P_REC_QUANT, P_REC_MODE,
                                     P_REC_OFFSET, P_REC_CLICK, P_USB_STEMS, 0, P_USB_PORT, P_DICE_LINE, 0, P_DEV_TONES, 0, P_SPEAKER, P_DESK, 0, 0, 0, 0, 0, 0, 0, P_BK_RES, P_DEV_LOG, P_SIMPLE, 0, 0, 0, 0, 0, 0, P_SETUP_ORDER, 0, 0, 0, P_LIGHTS};
static int32_t su_cur;                           /* the item (SU_*) the cursor is on */
/* The list's two orders (the owner, 2026-12-24: the text is small, so make a row quick to find). PRIORITY, the default:
 * what is reached for most at the top, set-once things lower, and at the bottom, first when turning backward from the
 * top (the list goes round), the project's loads and saves with PERFORMANCE and DEV LOG just above them. GROUPED: each
 * group together. A row keeps its group's colour in both, lighter and darker on alternate rows. SETUP: ORDER. */
enum { SG_PLAY, SG_SOUND, SG_REC, SG_CONN, SG_SCREEN, SG_SYSTEM, SG_PROJECT, SG_N };
static const uint8_t SU_PRI[SU_N] = {
    SU_CYCLE, SU_RUNWAY, SU_OUTPUT, SU_SIMPLE, SU_LIGHTS, SU_CLOCK, SU_REC_CLICK, SU_REC_QUANT, SU_REC_MODE, SU_AUTOSAVE,
    SU_HPF_ON, SU_HPF_RES, SU_BKRES, SU_DESK, SU_THROW_VEL,
    SU_NUM, SU_KEYS, SU_TICK, SU_LEAD, SU_DICE_LINE, SU_USB_PORT, SU_STEMS, SU_LEARN, SU_LOCK_MIDI, SU_REC_OFFSET,
    SU_CTRL, SU_CTRL_CH, SU_CTRL_SEQ,
    SU_SHOTS,
    SU_SAVER, SU_REDUCED, SU_KC0, SU_KC0 + 1, SU_KC0 + 2, SU_KC0 + 3, SU_KC0 + 4, SU_KC0 + 5, SU_KC6, SU_HELP, SU_ORDER,
    SU_TIER, SU_TONES,
    SU_DEVLOG, SU_PERF,
    SU_SLOT_SAVE, SU_SLOT_LOAD, SU_KIT, SU_DEMO, SU_STEPPERS, SU_NEW};
static const uint8_t SU_GRP[SU_N] = {
    SU_CYCLE, SU_RUNWAY, SU_KEYS, SU_NUM, SU_TICK, SU_LEAD, SU_THROW_VEL, SU_DICE_LINE, SU_SIMPLE,
    SU_OUTPUT, SU_DESK, SU_HPF_ON, SU_HPF_RES, SU_BKRES, SU_SHOTS,
    SU_REC_QUANT, SU_REC_MODE, SU_REC_OFFSET, SU_REC_CLICK,
    SU_CLOCK, SU_USB_PORT, SU_STEMS, SU_LEARN, SU_LOCK_MIDI, SU_CTRL, SU_CTRL_CH, SU_CTRL_SEQ,
    SU_LIGHTS, SU_REDUCED, SU_SAVER, SU_KC0, SU_KC0 + 1, SU_KC0 + 2, SU_KC0 + 3, SU_KC0 + 4, SU_KC0 + 5, SU_KC6, SU_HELP, SU_ORDER,
    SU_AUTOSAVE, SU_TIER, SU_PERF, SU_DEVLOG, SU_TONES,
    SU_SLOT_SAVE, SU_SLOT_LOAD, SU_KIT, SU_DEMO, SU_STEPPERS, SU_NEW};
static uint32_t su_group(uint32_t item)          /* an item's group (its place in SU_GRP: the groups' runs) */
{
    static const uint8_t END[SG_N] = {9, 15, 19, 27, 39, 44, SU_N};   /* where each group ends in SU_GRP */
    uint32_t i, g;
    for (i = 0; i < SU_N && SU_GRP[i] != item; i++)
        ;
    for (g = 0; g < SG_N - 1u && i >= END[g]; g++)
        ;
    return g;
}
static const uint8_t *su_order(void) { return ctl_get(P_SETUP_ORDER) ? SU_GRP : SU_PRI; }
static int32_t su_pos(void)                      /* the cursor's row in the order shown */
{
    const uint8_t *o = su_order();
    int32_t i;
    for (i = 0; i < (int32_t)SU_N; i++)
        if (o[i] == (uint8_t)su_cur)
            return i;
    return 0;
}
static uint8_t sh_user;                          /* (shots.c: 5.14) */
static int sh_factory(void);
static uint8_t slot_fresh;                       /* (slots.c: LOAD SLOT AS NEW, v0.2) */
static void help_index_step(int32_t e);          /* (help.c) */
static uint32_t su_sig;

static void su_value(uint32_t i, char *t)        /* (t: 24 bytes) */
{
    int32_t v = ctl_get(SU_ID[i]);
    char n[12];
    t[0] = 0;
    if (i == SU_CYCLE || i == SU_RUNWAY) {
        int_text((int32_t)(i == SU_CYCLE ? cycle_bars(v) : runway_bars(v)), n);
        text_cat(t, n);
        text_cat(t, v == 0 && i == SU_RUNWAY ? " BAR" : " BARS");
    } else if (i == SU_SLOT_SAVE || i == SU_SLOT_LOAD) {
        slot_value(t, i == SU_SLOT_LOAD);
    } else if (i == SU_OUTPUT) {                 /* 6.2: BASS+ for the FM-1's own speaker */
        text_cat(t, v == OUT_SPEAKER ? "SPEAKER (BASS+)" : v == OUT_AUTO ? (ctl_get(P_JACK) ? "AUTO: SPEAKER NOW"
                                                                                     : "AUTO: LINE NOW") : "LINE");
    } else if (i == SU_ORDER) {                  /* the list's order */
        text_cat(t, v ? "GROUPED" : "PRIORITY");
    } else if (i == SU_CTRL) {                   /* 13.2: controller mode */
        static const char *const C[CTRL_N] = {"OFF", "ON: PLAYS AND SENDS", "MIDI ONLY: SILENT"};
        text_cat(t, C[CTRL_MODE((uint32_t)ctl_get(P_CTRL)) % CTRL_N]);
    } else if (i == SU_CTRL_CH) {
        int_text((int32_t)CTRL_CH((uint32_t)ctl_get(P_CTRL)) + 1, n);
        text_cat(t, n);
    } else if (i == SU_CTRL_SEQ) {
        text_cat(t, CTRL_SEQ((uint32_t)ctl_get(P_CTRL)) ? "ON: RIDDIM NOTES TOO" : "OFF: THE KEYS ONLY");
    } else if (i == SU_LIGHTS) {                 /* 12.16 */
        static const char *const L[LIGHTS_N] = {"FULL", "DIM", "NIGHT"};
        text_cat(t, L[v >= 0 && v < LIGHTS_N ? v : 0]);
    } else if (i == SU_DEVLOG) {                 /* DEV LOG (devlog.c): a developer's option */
        static const char *const D[DEVLOG_N] = {"OFF", "USB: TO A COMPUTER", "FLASH: EVERY 5 MIN"};
        text_cat(t, D[v >= 0 && v < DEVLOG_N ? v : 0]);
    } else if (i == SU_BKRES) {                  /* 8.10: OFF (the Altec's), LOW, HIGH */
        static const char *const R[BKRES_N] = {"OFF", "LOW", "HIGH"};
        text_cat(t, R[v < BKRES_N ? v : 0]);
    } else if (i >= SU_KC0 && i <= SU_KC6) {     /* 8.8: a knob's cap colour */
        text_cat(t, KCOL_NAME[kcol(i - SU_KC0)]);
    } else if (i == SU_DESK) {                   /* 7.4: the desk's colour (Studio only) */
        text_cat(t, v == DESK_MCI ? (eng_tier() ? "MCI (STUDIO ONLY)" : "MCI") : "CLEAN");
    } else if (i == SU_SHOTS) {                  /* your own one-shots (5.14) */
        text_cat(t, sh_user ? "YOURS (K2: FACTORY)" : "FACTORY");
    } else if (i == SU_HELP) {                   /* every help card (5.11) */
        text_cat(t, "K2: READ THEM");
    } else if (i == SU_KIT) {                    /* factory kits (5.5; kits.c) */
        kit_value(t);
    } else if (i == SU_CLOCK) {
        static const char *const C[CLOCK_N] = {"OFF", "IN", "OUT"};
        text_cat(t, C[v >= 0 && v < CLOCK_N ? v : 0]);
    } else if (i == SU_HPF_RES) {
        static const char *const R[HPF_RES_N] = {"10 ALTEC", "20", "40"};
        text_cat(t, R[v >= 0 && v < HPF_RES_N ? v : 0]);
    } else if (i == SU_SAVER) {
        static const char *const S[SAVER_N] = {"OFF", "1 MIN", "5 MIN", "15 MIN"};
        text_cat(t, S[v >= 0 && v < SAVER_N ? v : 0]);
    } else if (i == SU_TIER) {
        text_cat(t, v ? tier_name(v - 1) : "AUTO");
    } else if (i == SU_PERF) {
        text_cat(t, "K2: VIEW");
    } else if (i == SU_DEMO || i == SU_STEPPERS) {
        text_cat(t, "K2: LOAD");
    } else if (i == SU_NEW) {
        text_cat(t, "K2: CLEAR ALL");
    } else if (i == SU_HPF_ON) {
        text_cat(t, v == HPF_ON_ECHO ? "ECHO RETURN" : "MIX");
    } else if (i == SU_REC_QUANT) {              /* live recording (4.8) */
        static const char *const Q[REC_QUANT_N] = {"FEEL", "HALF", "GRID"};
        text_cat(t, Q[v >= 0 && v < REC_QUANT_N ? v : 0]);
    } else if (i == SU_LEARN) {                  /* MIDI learn (midilearn.c) */
        int_text((int32_t)ml_count(), n);
        text_cat(t, n);
        text_cat(t, " LEARNED");
    } else if (i == SU_USB_PORT) {
        text_cat(t, v == USBPORT_KEYBOARD ? "KEYBOARD" : "COMPUTER");
    } else if (i == SU_STEMS) {                  /* the USB recording's channels 3-10 */
        static const char *const M[STEMS_N] = {"CHANNELS", "BUSES", "OFF"};
        text_cat(t, M[v >= 0 && v < STEMS_N ? v : 0]);
    } else if (i == SU_REC_MODE) {
        text_cat(t, v == REC_REPLACE ? "REPLACE" : "OVERDUB");
    } else if (i == SU_REC_CLICK) {
        static const char *const C[CLICK_N] = {"COUNT-IN", "RECORDING", "OFF"};
        text_cat(t, C[v >= 0 && v < CLICK_N ? v : 0]);
    } else if (i == SU_LEAD || i == SU_REC_OFFSET) {
        int_text(v, n);
        text_cat(t, n);
        text_cat(t, " MS");
    } else
        text_cat(t, v ? "ON" : "OFF");
}

static int setup_slot_row(void)          /* the cursor on a slot row: 1 load, 0 save; -1 neither */
{
    return su_cur == SU_SLOT_LOAD ? 1 : su_cur == SU_SLOT_SAVE ? 0 : -1;
}

static void setup_say(void)
{
    char t[24];
    su_value((uint32_t)su_cur, t);
    app_say(SU_NAME[su_cur], t);
}

static void setup_move(int32_t e)                /* along the order shown; round at its ends */
{
    su_cur = su_order()[(su_pos() + e % (int32_t)SU_N + (int32_t)SU_N) % (int32_t)SU_N];
    setup_say();
}

static void setup_change(int32_t e)
{
    uint32_t id = SU_ID[su_cur];
    if (su_cur == SU_CTRL || su_cur == SU_CTRL_CH || su_cur == SU_CTRL_SEQ) {   /* 13.2: P_CTRL's three fields */
        uint32_t cv = (uint32_t)ctl_get(P_CTRL), mode = CTRL_MODE(cv), seq = CTRL_SEQ(cv), ch = CTRL_CH(cv);
        if (su_cur == SU_CTRL) {
            mode = (uint32_t)((int32_t)mode + (e > 0 ? 1 : -1) < 0 ? 0 : (int32_t)mode + (e > 0 ? 1 : -1));
            if (mode >= CTRL_N)
                mode = CTRL_N - 1u;
            if (mode && !CTRL_MODE(cv) && ctl_get(P_CLOCK) == CLOCK_OFF)   /* (the other end follows the tempo:
                                                                           * the clock out with it, if it was off) */
                ctl_set(P_CLOCK, CLOCK_OUT);
        } else if (su_cur == SU_CTRL_CH)
            ch = (uint32_t)((int32_t)ch + (e > 0 ? 1 : -1)) & 15u;
        else
            seq = e > 0;
        ctl_set(P_CTRL, (int32_t)CTRL_PACK(mode, seq, ch));
        set_dirty = 1;
        setup_say();
        return;
    }
    if (su_cur == SU_DEMO) {                     /* the demo song (demo.c), in place of the project */
        if (confirm(CF_DEMO, "LOAD THE DEMO"))
            demo_load();
        return;
    }
    if (su_cur == SU_SHOTS) {                    /* your own one-shots (5.14): any turn offers the factory's back */
        if (!sh_user)
            app_say("ONE SHOTS", "FACTORY ALREADY");
        else if (eng_playing())
            app_say("STOP FIRST", "ONE SHOTS");
        else if (confirm(CF_SHOTS, "FACTORY SHOTS")) {
            sh_factory();
            app_say("ONE SHOTS", "FACTORY");
        }
        return;
    }
    if (su_cur == SU_NEW) {                      /* a new project: the start's desk, riddim, nothing else */
        if (confirm(CF_NEW, "NEW PROJECT"))
            new_project();
        return;
    }
    if (su_cur == SU_SLOT_SAVE || su_cur == SU_SLOT_LOAD) {   /* KNOB 2 picks the slot; SAVE does it */
        slot_pick(e);
        setup_say();
        return;
    }
    if (su_cur == SU_HELP) {                     /* KNOB 2: the help cards, one after another (5.11) */
        help_index_step(e);
        return;
    }
    if (su_cur == SU_KIT) {                      /* KNOB 2 picks the kit (KNOB 3 the bus); SAVE loads it */
        kit_sel = (uint8_t)(((int32_t)kit_sel + e % (int32_t)NKITS + (int32_t)NKITS) % (int32_t)NKITS);
        setup_say();
        return;
    }
    if (su_cur == SU_STEPPERS) {                   /* the UK steppers desk (P3.4; demo.c) */
        if (confirm(CF_STEPPERS, "LOAD STEPPERS"))
            steppers_load();
        return;
    }
    if (su_cur == SU_LEARN) {                    /* up: learn one; down: forget them all (asked twice) */
        if (e > 0)
            ml_learn_start();
        else if (confirm(CF_FORGET, "FORGET ALL CCS"))
            ml_forget_all();
        return;
    }
    if (su_cur >= SU_KC0 && su_cur <= SU_KC6) {  /* 8.8: a knob's cap colour, around the eight */
        uint32_t k = (uint32_t)(su_cur - SU_KC0);
        kcol_set(k, (uint32_t)(((int32_t)kcol(k) + e % (int32_t)KCOL_N + (int32_t)KCOL_N) % (int32_t)KCOL_N));
        dub.dirty_strips = dub.dirty_centre = dub.dirty_foot = dub.dirty_hdr = 1;
        setup_say();
        return;
    }
    if (su_cur == SU_PERF) {                     /* the PERF page */
        dub.page = PAGE_PERF;
        app_say("PERF", tier_name(eng_tier()));
        return;
    }
    ctl_set(id, ctl_get(id) + e);
    if (su_cur != SU_TONES)
        set_dirty = 1;
    dub.dirty_hdr = 1;
    setup_say();
}

#define SU_ROWS 12u                              /* the rows the page shows (the list scrolls) */
static uint32_t su_top(void)                     /* the first row shown: the cursor kept in view, mid-page */
{
    int32_t t = su_pos() - (int32_t)SU_ROWS / 2;
    if (t > (int32_t)SU_N - (int32_t)SU_ROWS)
        t = (int32_t)SU_N - (int32_t)SU_ROWS;
    return t < 0 ? 0u : (uint32_t)t;
}

static uint32_t setup_sig(void)
{
    uint32_t h = (uint32_t)su_cur * 7u + ml_count() * 131u + kit_sel * 1009u + kit_bus * 7919u + sh_user * 104729u + slot_fresh * 15485863u
                 + kc_bits() * 2654435761u, i;
    for (i = 0; i < SU_N; i++)
        h = h * 31u + (uint32_t)ctl_get(SU_ID[i]);
    return h;
}

static void setup_draw(int all)          /* the list in the strips' and centre's place; the footer the knobs */
{
    uint32_t i, sig = setup_sig();
    char t[24];
    if (!all && sig == su_sig)
        return;
    su_sig = sig;
    CV_BANDS(PAGE_H, C_BLACK) {                 /* (in two halves: the canvas holds 76 rows) */
        cv_text(6, 2, &FONT_XS, "SETUP", C_GRAY);
        {                                    /* where in the list: the rows scroll with the cursor */
            char a[8], b[8];
            int_text(su_pos() + 1, a);
            int_text(SU_N, b);
            text_cat(a, "/");
            text_cat(a, b);
            cv_text(234 - text_w(&FONT_XS, a), 2, &FONT_XS, a, C_DIM);
        }
        for (i = su_top(); i < SU_N && i < su_top() + SU_ROWS; i++) {
            /* each group its colour, lighter and darker on alternate rows; a bar of it at the row's left */
            static const uint16_t GC[SG_N][2] = {   /* (the darker about 55 % of the lighter: the owner, 2026-12-24:
                                                      * "the difference between dim and bright ... isn't enough") */
                {RGB(255, 215, 110), RGB(150, 112, 40)}, {RGB(110, 235, 225), RGB(48, 128, 122)},
                {RGB(255, 125, 115), RGB(160, 58, 52)},  {RGB(140, 195, 255), RGB(62, 104, 175)},
                {RGB(215, 165, 255), RGB(118, 78, 165)}, {RGB(215, 215, 215), RGB(110, 110, 110)},
                {RGB(150, 240, 150), RGB(64, 138, 64)}};
            uint32_t item = su_order()[i];
            int32_t y = 16 + (int32_t)(i - su_top()) * 10, cur = (int32_t)item == su_cur;
            uint16_t gc = GC[su_group(item)][i & 1u];
            if (cur)
                cv_rect(0, y - 1, 240, 10, C_LINE);
            cv_rect(2, y, 3, 7, gc);
            cv_text(10, y, &FONT_T, SU_NAME[item], cur ? C_WHITE : gc);
            su_value(item, t);
            cv_text(232 - text_w(&FONT_T, t), y, &FONT_T, t, cur ? C_HI : RGB(205, 205, 205));
        }
        CV_BAND_BLIT(STRIP_Y);
    }
    lcd_fill(0, STRIP_Y + PAGE_H, 240, FOOT_Y - STRIP_Y - PAGE_H, C_BLACK);
    cv_begin(240, FOOT_H, C_BLACK);
    cv_rect(0, 0, 240, 1, C_LINE);
    cv_text(6, 4, &FONT_XS, "ITEM", C_GRAY);
    cv_text(6, 18, &FONT_XS, "K1 / SELECT", C_HI);
    cv_text(124, 4, &FONT_XS, "VALUE", C_GRAY);
    cv_text(124, 18, &FONT_XS, "K2 / PRESET", C_HI);
    cv_blit(0, FOOT_Y);
}

#ifdef PLAT_HOST
static int setup_expect(const char *what, int *got)
{
    if (!strcmp(what, "setup_item"))
        *got = su_cur;
    else if (!strncmp(what, "kcol", 4) && what[4] >= '0' && what[4] <= '6' && !what[5])
        *got = (int)kcol((uint32_t)(what[4] - '0'));   /* 8.8: kcolK, knob K's colour (0 the Big Knob .. 6 KNOB 4) */
    else
        return 0;
    return 1;
}
#endif
