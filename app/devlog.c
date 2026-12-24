/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Dubwise FM contributors */
/* DEV LOG (SETUP; off by default): what the PERF page shows, kept, for developing and testing on a real FM-1.
 *   USB    once a second a small SysEx frame goes to the computer (tools/dubwise_log.py writes them to a CSV): each
 *          part's cost, the total, the costliest block of that second, the dropouts heard and silent, the tier and
 *          the shed, the stacks, the second core. Nothing is written to the flash, so the log itself can't disturb
 *          the sound; main loop only; nothing sent with no computer listening.
 *   FLASH  fm1-base's debug stats on (fm1.toml debug_stats; base/device/dbgstats.c): a 64-byte snapshot every 5
 *          minutes, the last 60 kept, and one with every crash; read with base/tools/fm1_remote.py stats (or
 *          tools/dubwise_log.py stats). It holds what the PERF page can't see: late halves, the longest render, the
 *          longest time with the interrupts off, the longest main-loop pass. Our 7 bytes in each (app_stats): flags,
 *          the dropouts heard, the silent ones, the last ten minutes' costliest block and the total. A snapshot's
 *          write stops the sound for a moment: it waits for the desk stopped and quiet (app_stats_quiet), but after 4
 *          minutes it is written anyway. So: a developer's option.
 * The frame (F0 7D 44 57 70, then 52 bytes 7-bit packed as the slots', F7), little-endian:
 *   0  version (1)      1  flags: bit 0 playing, 1 shedding, 2 the second core on, 4-5 the tier
 *   2  the page         3  parts n (13)
 *   4  uptime, ms (4)   8  tempo x 10 (2)      10 total (2)       12 the second's costliest block (2)
 *   14 dropouts heard (2)   16 silent (2)      18 the second core's job (2)
 *   20 the stacks' least room: main, interrupts, the second core (int16 each; -1 not known)
 *   26 the parts' costs (2 each): cmd, ch1..ch8, mix, echo, spring, out
 * Costs are tenths of a % of the device's block (in the simulator: its own times x 80, as the PERF page's).
 * Part of the unity build: dub.c includes it after perf.c. */

#define DL_VER 1u
static uint32_t pack7(const uint8_t *src, uint32_t n, uint8_t *dst);   /* (slots.c) */
#define DL_BYTES (26u + 2u * NPARTS)
static uint32_t dl_t, dl_sent;
static int8_t dl_stats = -1;                     /* the debug stats' switch as last set (-1: not yet) */
static uint16_t dl_pk[2];                        /* the costliest block: this five minutes and the five before */
static uint32_t dl_pk_n;

static void dl_16(uint8_t *b, uint32_t at, uint32_t v)
{
    v = v > 0xFFFFu ? 0xFFFFu : v;
    b[at] = (uint8_t)v;
    b[at + 1u] = (uint8_t)(v >> 8);
}
static uint32_t dl_stack(int k)
{
    int32_t v = plat_stack_least_ever(k);
    if (v < 0)
        v = plat_stack_left(k);
    return v < 0 ? 0xFFFFu : v > 32767 ? 32767u : (uint32_t)v;
}
static uint32_t dl_flags(void)
{
    return (eng_playing() ? 1u : 0u) | (eng_shed() ? 2u : 0u) | (dw_cpu2_on() ? 4u : 0u) | ((uint32_t)eng_tier() & 3u) << 4;
}

static void devlog_tick(void)                    /* every frame (dub_draw) */
{
    int32_t mode = ctl_get(P_DEV_LOG);
    uint32_t now = plat_ms(), i, tot = 0, pk, k = 0;
    static uint8_t raw[DL_BYTES], out[8 + (DL_BYTES * 8u + 6u) / 7u];
    if ((mode == DEVLOG_FLASH) != dl_stats) {    /* FLASH: the platform's snapshots on; else off */
        dl_stats = mode == DEVLOG_FLASH;
        plat_stats_enable(dl_stats);
    }
    if (mode == DEVLOG_OFF || now - dl_t < 1000u)
        return;
    dl_t = now;
    pk = eng_block_peak_log_take() * PERF_SCALE * 1000u / ENG_BLOCK_TICKS;
    if (pk > dl_pk[0])
        dl_pk[0] = (uint16_t)(pk > 0xFFFFu ? 0xFFFFu : pk);
    if (++dl_pk_n >= 300u) {                     /* (five minutes: the bucket before stays for the next snapshot) */
        dl_pk_n = 0;
        dl_pk[1] = dl_pk[0];
        dl_pk[0] = 0;
    }
    if (mode != DEVLOG_USB || plat_sysex_room() < sizeof out)
        return;
    raw[0] = DL_VER;
    raw[1] = (uint8_t)dl_flags();
    raw[2] = (uint8_t)dub.page;
    raw[3] = NPARTS;
    raw[4] = (uint8_t)now, raw[5] = (uint8_t)(now >> 8), raw[6] = (uint8_t)(now >> 16), raw[7] = (uint8_t)(now >> 24);
    dl_16(raw, 8, (uint32_t)ctl_get(P_TEMPO));
    for (i = 0; i < NPARTS; i++) {
        uint32_t p = part_pct10(i);
        tot += p;
        dl_16(raw, 26u + 2u * i, p);
    }
    dl_16(raw, 10, tot);
    dl_16(raw, 12, pk);
    dl_16(raw, 14, xr_heard);
    dl_16(raw, 16, xr_silent);
    dl_16(raw, 18, eng_c2_pct10() * PERF_SCALE);
    dl_16(raw, 20, dl_stack(PLAT_STK_MAIN));
    dl_16(raw, 22, dl_stack(PLAT_STK_IRQ));
    dl_16(raw, 24, dl_stack(PLAT_STK_C1));
    out[k++] = 0xF0, out[k++] = 0x7D, out[k++] = 0x44, out[k++] = 0x57, out[k++] = 0x70;
    k += pack7(raw, DL_BYTES, out + k);
    out[k++] = 0xF7;
    if (plat_sysex_send(out, k) == 0)
        dl_sent++;
}

/* fm1-base's debug stats (APP_STATS): our 7 bytes of each snapshot, asked once a second */
void app_stats(uint8_t out[PLAT_STATS_APP])
{
    uint32_t pk = (dl_pk[0] > dl_pk[1] ? dl_pk[0] : dl_pk[1]) / 10u, tot, i, t = 0;
    for (i = 0; i < NPARTS; i++)
        t += part_pct10(i);
    tot = t / 10u;
    out[0] = (uint8_t)dl_flags();
    out[1] = (uint8_t)xr_heard, out[2] = (uint8_t)(xr_heard >> 8);
    out[3] = (uint8_t)xr_silent, out[4] = (uint8_t)(xr_silent >> 8);
    out[5] = (uint8_t)(pk > 255u ? 255u : pk);   /* the costliest block of the last 5-10 minutes, % */
    out[6] = (uint8_t)(tot > 255u ? 255u : tot); /* the total now, % */
}
int app_stats_quiet(void) { return !eng_playing() && eng_out_peak() <= 0.001f; }

#ifdef PLAT_HOST
static int dl_expect(const char *what, int *got)
{
    if (!strcmp(what, "devlog_sent"))            /* the USB log's frames sent */
        *got = (int)dl_sent;
    else
        return 0;
    return 1;
}
#endif
