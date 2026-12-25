/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Dubwise FM contributors */
/* Controller mode (roadmap 13.2; the owner, 2026-12-24: the same hands on Dubwise, the MPC and Ableton Live). With
 * SETUP's CONTROLLER on, every desk gesture goes out as MIDI **when it takes effect** (a mute waiting for the bar line
 * is sent on the bar line: the engine's own values are what is compared), so a template in another program does what
 * the desk does. The list is docs/plan-13-controller-mode.md's; in short:
 *   the desk's channel (SETUP: DESK CHANNEL, 16):
 *     CC 12-19 levels, 20-27 mutes (a solo as the mutes it makes), 28-35 throws to the echo, 36-43 to the spring,
 *     44 the Big Knob, 45-48 the echo's TIME, FB, return and the spring's return, 50 hold, 51 push, 52 dive,
 *     53 drop to wet, 54 drum and bass;
 *     notes 0-15 scenes, 16-47 pattern launches (16 + channel x 4 + pattern), 60-61 the sirens, 62-69 the one-shots,
 *     70 the spring's crash, 71 the rewind;
 *   channels 1-8: each Dubwise channel's notes, what the keys play and (SEQ OUT) what the sequencer plays.
 * Two-way: the same CCs coming in on the desk's channel move the desk (a mute clicked in Live), without being sent
 * back. Out over USB (the FM-1 has no MIDI out jack). MIDI ONLY: the engine's output is silent (engine.c).
 * No DSP. Part of the unity build: dub.c includes it. */

enum { CO_LEVEL = 12, CO_MUTE = 20, CO_THROW_E = 28, CO_THROW_S = 36, CO_BIG = 44, CO_E_TIME, CO_E_FB, CO_E_RET, CO_S_RET,
       CO_HOLD = 50, CO_PUSH, CO_DIVE, CO_WET, CO_DNB,
       CO_N_SCENE = 0, CO_N_PAT = 16, CO_N_SIREN = 60, CO_N_SHOT = 62, CO_N_CRASH = 70, CO_N_SPIN = 71 };
#define CO_OFFS 24u
static struct {
    uint8_t mode;                        /* as last seen (a change: everything is told again) */
    uint32_t link;                       /* the USB connection it was told on */
    int16_t cc[128];                     /* the desk's CCs as last sent, -1 never */
    int8_t pat[NCH];
    uint8_t kick, spin;
    struct { uint8_t st, note; uint16_t ms; } off[CO_OFFS];   /* note-offs owed (drums, chords, triggers) */
    /* (tests) */
    uint32_t n;
    int16_t note_last[128], ch_note[NCH];
    uint16_t ch_on[NCH], ch_off[NCH];
} co;

static int co_send(uint32_t st, uint32_t d1, uint32_t d2)   /* 1: sent (0: nobody listening, or no room) */
{
    if (!plat_midi_out_room(TO_USB))
        return 0;
    plat_midi_send(((st >> 4) & 15u) | st << 8 | (d1 & 127u) << 16 | (d2 & 127u) << 24, TO_USB);
    co.n++;
    return 1;
}
static void co_off_later(uint32_t st, uint32_t note, uint32_t ms)
{
    uint32_t i;
    for (i = 0; i < CO_OFFS; i++)
        if (!co.off[i].ms) {
            co.off[i].st = (uint8_t)st;
            co.off[i].note = (uint8_t)note;
            co.off[i].ms = (uint16_t)ms;
            return;
        }
    co_send(st, note, 0);                /* (no slot: off at once, never left hanging) */
}
static void co_note(uint32_t mch, uint32_t note, uint32_t vel, uint32_t off_ms)   /* a note on (and its off owed) */
{
    if (plat_midi_out_room(TO_USB) < 2u)         /* (room for its off too) */
        return;
    co_send(0x90u | mch, note, vel ? vel : 1u);
    if (off_ms)
        co_off_later(0x80u | mch, note, off_ms);
}
static void co_desk_note(uint32_t note, uint32_t vel, uint32_t off_ms)
{
    co.note_last[note & 127u] = (int16_t)vel;
    co_note(CTRL_CH((uint32_t)ctl_get(P_CTRL)), note, vel, off_ms);
}

static void co_tick(void)                /* 1 kHz (app_tick): the engine's strikes, and the offs owed */
{
    uint32_t kind, id, i;
    int32_t v;
    if (!CTRL_MODE((uint32_t)ctl_get(P_CTRL))) {
        while (eng_nout_pop(&kind, &id, &v))
            ;
        return;
    }
    for (i = 0; i < CO_OFFS; i++)
        if (co.off[i].ms && !--co.off[i].ms)
            co_send(co.off[i].st, co.off[i].note, 0);
    while (eng_nout_pop(&kind, &id, &v)) {
        if (kind == 1u && id < NCH) {            /* a note on: channel id + 1 */
            uint32_t note = (uint32_t)v & 127u, vel = ((uint32_t)v >> 8) & 127u;
            if (id == CH_KICK)
                note = 36;
            else if (id == CH_SNARE)
                note = note >= 37u && note <= 40u ? note : 38u;
            else if (id == CH_HATS)
                note = note == 46u ? 46u : 42u;
            co.ch_note[id] = (int16_t)note;
            co.ch_on[id]++;
            co_note(id, note, vel, id == CH_BASS || id == CH_LEAD ? 0u : 60u);   /* (the bass and lead: their own off) */
        } else if (kind == 2u && id < NCH) {
            co.ch_off[id]++;
            co_send(0x80u | id, (uint32_t)v & 127u, 0);
        } else if (kind == 3u && id < NCH) {     /* a chord: its three notes, a stab */
            int32_t notes[3];
            uint32_t k;
            chord_notes(v & 0xFF, (v >> 8) & 0xFF, 60, notes);
            co.ch_note[id] = (int16_t)notes[0];
            co.ch_on[id]++;
            for (k = 0; k < 3u; k++)
                co_note(id, (uint32_t)notes[k], ((uint32_t)v >> 16) & 127u, 150u);
        } else if (kind == 4u)                   /* a siren held */
            co_desk_note(CO_N_SIREN + (id & 1u), (uint32_t)v & 127u, 0);
        else if (kind == 5u) {
            co.note_last[CO_N_SIREN + (id & 1u)] = 0;
            co_send(0x80u | CTRL_CH((uint32_t)ctl_get(P_CTRL)), CO_N_SIREN + (id & 1u), 0);
        } else if (kind == 6u)                   /* a one-shot */
            co_desk_note(CO_N_SHOT + ((id - 16u) & 7u), (uint32_t)v & 127u, 60u);
        else if (kind == 7u && id < 16u)         /* a scene landed */
            co_desk_note(CO_N_SCENE + id, 127u, 60u);
    }
}

static uint32_t co_budget;
static void co_want(uint32_t cc, int32_t v)      /* a desk CC as it is now: sent if it changed */
{
    v = v < 0 ? 0 : v > 127 ? 127 : v;
    if (co.cc[cc] == v || !co_budget)
        return;
    if (co_send(0xB0u | CTRL_CH((uint32_t)ctl_get(P_CTRL)), cc, (uint32_t)v)) {
        co.cc[cc] = (int16_t)v;
        co_budget--;
    }
}
static int32_t co_lean(uint32_t on_id, uint32_t lean_id)   /* a held move: how hard (127 with no pressure) */
{
    int32_t l = eng_param(lean_id);
    return eng_param(on_id) ? (l > 0 ? l : 127) : 0;
}

static void co_frame(void)               /* every frame: the desk as the engine has it now, against what was sent */
{
    uint32_t cv = (uint32_t)ctl_get(P_CTRL), ch, solo = 0;
    int32_t spr = eng_param(P_THROW_SPR), v;
    if (!CTRL_MODE(cv)) {
        co.mode = 0;
        return;
    }
    if (co.mode != CTRL_MODE(cv) || co.link != plat_midi_out_link()) {   /* turned on, or a new connection: all of
                                                                          * it told again (not the pattern launches) */
        uint32_t i;
        for (i = 0; i < 128u; i++)
            co.cc[i] = -1;
        for (i = 0; i < NCH; i++)
            co.pat[i] = (int8_t)eng_pat(i);
        co.kick = (uint8_t)(eng_param(P_SPRING_KICK) != 0);
        co.spin = (uint8_t)(eng_param(P_SPIN) != 0);
        co.mode = (uint8_t)CTRL_MODE(cv);
        co.link = plat_midi_out_link();
    }
    co_budget = 24;                              /* (a frame's share: the first telling takes three frames) */
    for (ch = 0; ch < NCH; ch++)
        solo |= (uint32_t)(eng_param(P_CH(ch, CHF_SOLO)) != 0);
    for (ch = 0; ch < NCH; ch++) {
        int32_t thr = eng_param(P_CH(ch, CHF_THROW)), amt = eng_param(P_CH(ch, CHF_THROW_AMT)),
                dest = eng_param(P_CH(ch, CHF_THROW_DEST)), e, s;
        co_want(CO_MUTE + ch, eng_param(P_CH(ch, CHF_MUTE)) || (solo && !eng_param(P_CH(ch, CHF_SOLO))) ? 127 : 0);
        co_want(CO_LEVEL + ch, eng_param(P_CH(ch, CHF_LEVEL)));
        if (amt <= 0)
            amt = 127;
        e = thr && dest != DEST_SPRING ? amt : 0;
        s = thr && dest != DEST_ECHO ? amt : 0;
        if (thr && (spr >> 7) == (int32_t)ch + 1 && (spr & 127) > s)   /* black 1 leant on with this throw */
            s = spr & 127;
        co_want(CO_THROW_E + ch, e);
        co_want(CO_THROW_S + ch, s);
        v = (int32_t)eng_pat(ch);
        if (v != co.pat[ch]) {                   /* a pattern landed: a clip of the 8 x 4 grid */
            co.pat[ch] = (int8_t)v;
            co_desk_note(CO_N_PAT + ch * 4u + ((uint32_t)v & 3u), 127u, 60u);
        }
    }
    co_want(CO_BIG, eng_param(P_HPF_STEP) * 3);
    co_want(CO_E_TIME, eng_param(P_ECHO_TIME) * 12);
    co_want(CO_E_FB, eng_param(P_ECHO_FB) * 127 / 100);
    co_want(CO_E_RET, eng_param(P_ECHO_RET));
    co_want(CO_S_RET, eng_param(P_SPRING_RET));
    co_want(CO_HOLD, eng_param(P_ECHO_FREEZE) ? 127 : 0);
    co_want(CO_PUSH, co_lean(P_ECHO_PUSH, P_LEAN_PUSH));
    co_want(CO_DIVE, co_lean(P_ECHO_DIVE, P_LEAN_DIVE));
    co_want(CO_WET, co_lean(P_WET, P_LEAN_WET));
    co_want(CO_DNB, eng_param(P_DNB) ? 127 : 0);
    v = eng_param(P_SPRING_KICK) != 0;
    if (v && !co.kick)
        co_desk_note(CO_N_CRASH, 127u, 60u);
    co.kick = (uint8_t)v;
    v = eng_param(P_SPIN) != 0;
    if (v && !co.spin)
        co_desk_note(CO_N_SPIN, 127u, 60u);
    co.spin = (uint8_t)v;
}

/* Two-way: a CC on the desk's channel from the other end. 1: it was the desk's (not for MIDI learn). What it sets is
 * noted as sent, so it does not go back (a value the desk snaps, as the Big Knob's step, does: the other end then
 * shows what the desk took). The mutes land at once: the other end chose its moment. */
static int co_cc_in(uint32_t mch, uint32_t cc, uint32_t v)
{
    uint32_t cv = (uint32_t)ctl_get(P_CTRL), ch;
    if (!CTRL_MODE(cv) || mch != CTRL_CH(cv))
        return 0;
    if (cc >= CO_LEVEL && cc < CO_LEVEL + NCH)
        ctl_set(P_CH(cc - CO_LEVEL, CHF_LEVEL), (int32_t)v);
    else if (cc >= CO_MUTE && cc < CO_MUTE + NCH)
        ctl_set(P_CH(cc - CO_MUTE, CHF_MUTE), v >= 64u);
    else if (cc >= CO_THROW_E && cc < CO_THROW_E + NCH) {
        ch = cc - CO_THROW_E;
        if (v)
            ctl_set(P_CH(ch, CHF_THROW_AMT), (int32_t)v);
        ctl_set(P_CH(ch, CHF_THROW), v != 0u);
    } else if (cc == CO_BIG)
        ctl_set(P_HPF_STEP, (int32_t)((v + 1u) / 3u));
    else if (cc == CO_E_TIME)
        ctl_set(P_ECHO_TIME, (int32_t)((v + 6u) / 12u));
    else if (cc == CO_E_FB)
        ctl_set(P_ECHO_FB, (int32_t)((v * 100u + 63u) / 127u));
    else if (cc == CO_E_RET)
        ctl_set(P_ECHO_RET, (int32_t)v);
    else if (cc == CO_S_RET)
        ctl_set(P_SPRING_RET, (int32_t)v);
    else if (cc == CO_HOLD)
        ctl_set(P_ECHO_FREEZE, v >= 64u);
    else if (cc == CO_WET)
        ctl_set(P_WET, v >= 64u);
    else if (cc == CO_DNB)
        ctl_set(P_DNB, v >= 64u);
    else
        return 0;
    co.cc[cc] = (int16_t)v;
    return 1;
}

static void co_init(void)
{
    uint32_t i;
    for (i = 0; i < 128u; i++)
        co.cc[i] = co.note_last[i] = -1;
    for (i = 0; i < NCH; i++)
        co.ch_note[i] = -1;
}

/* tests: co_n (messages sent), co_ccN (the desk's CC N as last sent, -1 never), co_noteN (the desk's note N: its last
 * velocity, 0 once a siren is let go), co_chC_note / _on / _off (channel C 1..8: its last note, its ons and offs) */
static int co_expect(const char *what, int *got)
{
    if (!strcmp(what, "co_n"))
        *got = (int)co.n;
    else if (!strncmp(what, "co_cc", 5))
        *got = co.cc[atoi(what + 5) & 127];
    else if (!strncmp(what, "co_note", 7))
        *got = co.note_last[atoi(what + 7) & 127];
    else if (!strncmp(what, "co_ch", 5) && what[5] >= '1' && what[5] <= '8' && what[6] == '_') {
        uint32_t ch = (uint32_t)(what[5] - '1');
        *got = !strcmp(what + 7, "note") ? co.ch_note[ch] : !strcmp(what + 7, "on") ? co.ch_on[ch] : co.ch_off[ch];
    } else
        return 0;
    return 1;
}
