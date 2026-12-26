/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Dubwise FM contributors */
/* Your own sampled instrument (roadmap 10.5; docs/plan-10.5-sampled-instrument.md): recordings made on a computer
 * (tools/make_instrument.py from WAV files; tools/dubwise_slots.py instrument put sends them), played on the lead in
 * place of its built-in voice when its SAMPLED is on. Up to 8 zones, 16,384 bytes of 8-bit mu-law at 22,050 Hz in all
 * (0.74 s). The image lives in the flash's PLAT_XDATA1 window after the one-shots' nine sectors (five sectors, 20
 * KiB), outside the store: it stays over a reboot, an update and NEW PROJECT. At boot it is copied into the pool (the
 * render never reads the flash). Data, not code: a damaged image is ignored and the built-in voice plays.
 *
 * The image (logical bytes; each sector's bytes 0xF00..0xF07 left erased, as the one-shots': plat.h):
 *   0    "INS1"
 *   4    the data's length (<= 16,384)
 *   8    FNV-1a over the data
 *   12   version (1), kind (0: lead), zones n (1..8), flags (0)
 *   16   a name (8, for the screen)
 *   24   8 zones of 16 (voices.h voice_zone_t): root, lowest, highest note, level trim (64: as recorded), offset,
 *        length, loop start, loop length (0: none), fine tune (cents), 3 spare
 *   152  the data
 * The header goes in last.
 *
 * SysEx (4.3's framing, F0 7D 44 57 ..):
 *   55              dump: the FM-1 answers 67 IDX(2) DATA (256-byte pieces) .. then 68 LEN(3), or 69 (none loaded)
 *   56 IDX(2) DATA  a piece (IDX from 0, in order; the instrument there plays on: 12.16)
 *   57 LEN(3)       whole: checked, then put in place, its header last, and used at once; the FM-1 answers 66 (kept)
 *                   or 65 (refused: playing, out of order, damaged; the instrument as it was)
 *   58              removed (the header erased): 66, or 65 while playing
 * Main loop only. Part of the unity build: dub.c includes it, after shots.c (its sector stepping and replies). */

#define IN_MAGIC 0x31534E49u                     /* "INS1" */
#define IN_VER 1u
#define IN_AT (SH_AT + SH_SECTORS * 4096u)
#define IN_SECTORS 5u
typedef struct {
    uint32_t magic, len, sum;
    uint8_t ver, kind, nz, flags;
    char name[8];
    voice_zone_t z[VOICE_INSTR_ZONES];
} in_head_t;
typedef char in_head_is_152[sizeof(in_head_t) == 152u ? 1 : -1];
typedef char in_zone_is_16[sizeof(voice_zone_t) == 16u ? 1 : -1];
typedef char in_fits[sizeof(in_head_t) + VOICE_INSTR_MAX <= IN_SECTORS * SH_USE ? 1 : -1];
typedef char in_before_stage[IN_AT + IN_SECTORS * 4096u <= STAGE_AT ? 1 : -1];   /* (slots.c: the staging) */
typedef char in_in_xdata1[IN_AT + IN_SECTORS * 4096u <= PLAT_XDATA1_HI ? 1 : -1];

static uint8_t in_loaded;                        /* 1: an instrument of the owner's is in the pool */
static struct {
    int8_t on;
    uint32_t off, len;
} ind;                                           /* a dump going out */

/* (the one-shots' stepping round each sector's 0xF00..0xF07, from this area's start) */
static uint32_t in_phys(uint32_t l) { return sh_phys(l) - SH_AT + IN_AT; }
#ifdef PLAT_HOST
static void in_write(uint32_t l, const uint8_t *src, uint32_t n)   /* (the test images below) */
{
    while (n) {
        uint32_t k = sh_run(l) < n ? sh_run(l) : n;
        plat_data_write(in_phys(l), src, k);
        l += k, src += k, n -= k;
    }
}
#endif
static void in_read(uint32_t l, uint8_t *dst, uint32_t n)
{
    while (n) {
        uint32_t k = sh_run(l) < n ? sh_run(l) : n, i;
        const uint8_t *p = plat_data(in_phys(l));
        for (i = 0; i < k; i++)
            dst[i] = p ? p[i] : 0xFFu;
        l += k, dst += k, n -= k;
    }
}
static uint32_t in_sum(uint32_t l, uint32_t n)
{
    uint32_t h = 2166136261u;
    while (n) {
        uint32_t k = sh_run(l) < n ? sh_run(l) : n;
        const uint8_t *p = plat_data(in_phys(l));
        if (!p)
            return 0;
        h = slot_sum(h, p, k);
        l += k, n -= k;
    }
    return h;
}

static int in_head_ok(const in_head_t *h)        /* the header alone: nothing in it can lead a read outside the data */
{
    uint32_t k;
    if (h->magic != IN_MAGIC || h->ver != IN_VER || h->kind != 0u || h->len > VOICE_INSTR_MAX || h->nz < 1u
        || h->nz > VOICE_INSTR_ZONES)
        return 0;
    for (k = 0; k < h->nz; k++) {
        const voice_zone_t *z = &h->z[k];
        if (z->len < 2u || (uint32_t)z->off + z->len > h->len || z->root > 127u || z->lo > z->hi)
            return 0;
        if (z->llen && (z->llen < 2u || (uint32_t)z->lstart + z->llen > z->len))
            return 0;
    }
    return 1;
}
static int in_image_ok(uint32_t len)          /* (slots.c) the staged image is one of ours, whole */
{
    in_head_t h;
    stage_read(0, (uint8_t *)&h, sizeof h);
    return h.len + sizeof h == len && in_head_ok(&h) && stage_sum(sizeof h, h.len) == h.sum;
}
static const in_head_t *in_head(void)            /* the flash's header, if whole and its data's sum right; 0 none */
{
    static in_head_t h;
    in_read(0, (uint8_t *)&h, sizeof h);
    return in_head_ok(&h) && in_sum(sizeof h, h.len) == h.sum ? &h : 0;
}

typedef char stage_fits_shots[sizeof(sh_head_t) + FXV_SHOT_MAX <= STAGE_REC ? 1 : -1];
static uint32_t stage_max(uint32_t what)         /* (slots.c) the longest image of each kind */
{
    return what < NSLOTS ? SLOT_BYTES : what == STAGE_SHOTS ? (uint32_t)sizeof(sh_head_t) + FXV_SHOT_MAX
                                                            : (uint32_t)sizeof(in_head_t) + VOICE_INSTR_MAX;
}
static uint32_t stage_place(uint32_t what, uint32_t *sectors, uint32_t *head)   /* (slots.c) where it lives */
{
    *sectors = what < NSLOTS ? SLOT_BYTES / 4096u : what == STAGE_SHOTS ? SH_SECTORS : IN_SECTORS;
    *head = what < NSLOTS ? (uint32_t)sizeof(slot_head_t) : what == STAGE_SHOTS ? (uint32_t)sizeof(sh_head_t)
                                                                                : (uint32_t)sizeof(in_head_t);
    return what < NSLOTS ? SLOT_AT[what] : what == STAGE_SHOTS ? SH_AT : IN_AT;
}

static void in_apply(void)                       /* (main loop) the flash's instrument into the pool, or none */
{
    const in_head_t *h = in_head();
    char nm[9];
    uint32_t i;
    voice_instr_hold();
    in_loaded = 0;
    if (!h)
        return;
    in_read(sizeof *h, voice_instr_ram(), h->len);
    for (i = 0; i < 8u; i++) {                   /* (the screen's characters only) */
        char c = h->name[i];
        nm[i] = c >= 'a' && c <= 'z' ? (char)(c - 32) : c >= ' ' && c <= '~' ? c : ' ';
    }
    nm[8] = 0;
    for (i = 8u; i > 0u && nm[i - 1u] == ' '; i--)
        nm[i - 1u] = 0;
    if (!nm[0])
        nm[0] = 'Y', nm[1] = 'O', nm[2] = 'U', nm[3] = 'R', nm[4] = 'S', nm[5] = 0;
    voice_instr_use(h->z, h->nz, nm);
    in_loaded = 1;
}
static void in_load(void) { in_apply(); }        /* (load_saved, at boot) */

static int in_remove(void)                       /* SysEx 58: no instrument; 0 refused (playing) */
{
    if (eng_playing())
        return 0;
    stage_done();                                /* (a put still waiting mustn't bring it back) */
    plat_data_erase(IN_AT);                      /* (the header: the rest is left, unread) */
    voice_instr_hold();
    in_loaded = 0;
    return 1;
}

static void in_sx_tick(void)                     /* every frame: a dump's next pieces, as the ring takes them */
{
    while (ind.on && plat_sysex_room() >= sizeof sx_out) {
        uint32_t n = ind.len - ind.off < SX_PIECE ? ind.len - ind.off : SX_PIECE, k = 0, idx = ind.off / SX_PIECE;
        if (!n) {
            sh_reply(0x68, ind.len, 1);
            ind.on = 0;
            break;
        }
        in_read(ind.off, sx_raw, n);
        sx_out[k++] = 0xF0, sx_out[k++] = 0x7D, sx_out[k++] = 0x44, sx_out[k++] = 0x57, sx_out[k++] = 0x67;
        sx_out[k++] = (uint8_t)(idx & 0x7Fu), sx_out[k++] = (uint8_t)(idx >> 7 & 0x7Fu);
        k += pack7(sx_raw, n, sx_out + k);
        sx_out[k++] = 0xF7;
        if (plat_sysex_send(sx_out, k) != 0) {
            ind.on = 0;
            break;
        }
        ind.off += n;
    }
}

static int in_sysex(const uint8_t *p, uint32_t n)   /* (slot_sysex: commands 55..58) */
{
    uint32_t cmd = p[3];
    if (cmd == 0x55u) {                          /* dump */
        const in_head_t *h = in_head();
        if (!h) {
            sh_reply(0x69, 0, 0);
            return 1;
        }
        ind.on = 1, ind.off = 0, ind.len = (uint32_t)sizeof *h + h->len;
        return 1;
    }
    if (cmd == 0x56u && n >= 6u) {               /* a piece (into the staging area, slots.c) */
        if (!stage_piece(STAGE_INSTR, p[4] | (uint32_t)p[5] << 7, p + 6, n - 6u))
            sh_reply(0x65, 0, 0);
        return 1;
    }
    if (cmd == 0x57u && n >= 7u) {               /* whole: checked, into its place, then used */
        int ok = stage_end(STAGE_INSTR, p[4] | (uint32_t)p[5] << 7 | (uint32_t)p[6] << 14);
        if (ok) {
            in_apply();
            dub.dirty_hdr = 1;
        }
        sh_reply(ok ? 0x66 : 0x65, 0, 0);
        return 1;
    }
    if (cmd == 0x58u) {                          /* removed */
        sh_reply(in_remove() ? 0x66 : 0x65, 0, 0);
        return 1;
    }
    return 1;
}

#ifdef PLAT_HOST
/* (tests) a test image straight into the flash, as a put would leave it: two zones, a sine a zone at its root (A3,
 * 220 Hz, looped over whole cycles, notes up to 63; A4, 440 Hz, the same, from 64). how: 0 good; 1 a wrong sum;
 * 2 a version from the future; 3 a zone reaching past the data; 4 cut short (no header) */
static uint8_t in_mulaw(float x)                 /* the one-shots' mu-law (tools/make_oneshots.py mulaw; fxv.c decodes) */
{
    float a = x < 0.0f ? -x : x, y = fm_log2f(1.0f + 255.0f * (a > 1.0f ? 1.0f : a)) * (1.0f / 8.0f);
    int32_t c = (int32_t)(((x < 0.0f ? -y : y) + 1.0f) * 127.5f + 0.5f);
    return (uint8_t)(c < 0 ? 0 : c > 255 ? 255 : c);
}
static void in_test_image(int how)
{
    static in_head_t h;
    static uint8_t d[2400];
    uint32_t i, k;
    for (i = 0; i < sizeof h; i++)
        ((uint8_t *)&h)[i] = 0;
    for (k = 0; k < 2u; k++) {                   /* 22,050 Hz: 220 Hz is 100.227 samples a cycle; 441 samples hold
                                                  * 4.4 cycles, so the loop is 401 samples (4 cycles to 0.1 sample);
                                                  * 440 Hz: the same lengths hold twice the cycles */
        float f = k ? 440.0f : 220.0f;
        for (i = 0; i < 1200u; i++)
            d[k * 1200u + i] = in_mulaw(0.8f * fm_sin_turns((float)i * f * (1.0f / 22050.0f)
                                                             - (float)(uint32_t)((float)i * f * (1.0f / 22050.0f))));
        h.z[k].root = k ? 69 : 57;
        h.z[k].lo = k ? 64 : 0;
        h.z[k].hi = k ? 127 : 63;
        h.z[k].trim = 64;
        h.z[k].off = (uint16_t)(k * 1200u);
        h.z[k].len = 1200;
        h.z[k].lstart = 100;
        h.z[k].llen = 1002;                      /* (10 cycles of 220 Hz, 20 of 440: 1002.27 samples) */
    }
    h.magic = IN_MAGIC;
    h.ver = how == 2 ? 9 : IN_VER;
    h.nz = 2;
    h.len = sizeof d;
    if (how == 3)
        h.z[1].len = 2000;
    h.name[0] = 'T', h.name[1] = 'E', h.name[2] = 'S', h.name[3] = 'T';
    h.sum = slot_sum(2166136261u, d, sizeof d) + (how == 1 ? 1u : 0u);
    for (i = 0; i < IN_SECTORS; i++)
        plat_data_erase(IN_AT + i * 4096u);
    in_write(sizeof h, d, sizeof d);
    if (how != 4)
        in_write(0, (const uint8_t *)&h, sizeof h);
    in_apply();
}
static int in_expect(const char *what, int *got)
{
    if (!strcmp(what, "instr"))                  /* 1: an instrument of the owner's loaded */
        *got = in_loaded;
    else if (!strcmp(what, "instr_holes")) {     /* 1: bytes 0xF00..0xF07 of its sectors read 0xFF (plat.h) */
        uint32_t s, i;
        *got = 1;
        for (s = 0; s < IN_SECTORS; s++)
            for (i = 0; i < 8u; i++) {
                const uint8_t *q = plat_data(IN_AT + s * 4096u + 0xF00u + i);
                if (!q || *q != 0xFFu)
                    *got = 0;
            }
    } else
        return 0;
    return 1;
}
#endif
