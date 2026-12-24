/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Dubwise FM contributors */
/* Channel 8, Vox / FX: the sirens (roadmap P2.1; mastery guide C9, D3), held to sound; and three one-shots (P2.6;
 * C9, C10: BIM, HORN, LASER: original, synthesized by tools/make_oneshots.py), 8-bit mu-law at 22,050 Hz, copied
 * from the flash into the pool at boot (the render reads RAM only), played to their end. Siren A: a square LFO, two
 * tones a step apart (DEPTH); siren B: a rising sweep, over and over. PITCH, RATE, DEPTH, WAVE (sine / triangle).
 * The channel sends to the echo by default (the authentic use). Mono, 44.1 kHz, floats. */
#pragma once
#include <stdint.h>

enum { SIREN_A, SIREN_B };
void fxv_init(void);
void fxv_config(const int16_t *ev);
void fxv_on(int32_t which, uint32_t vel);        /* a siren, while held (vel 1..127) */
void fxv_off(int32_t which);
void fxv_shot(uint32_t k, uint32_t vel);         /* one-shot k (0..2), from the top (main loop or render) */
void fxv_shot_dir(uint32_t k, uint32_t vel, int rev);   /* rev: backwards, its end first (P3.3) */
void fxv_shot_fade(uint32_t k);                  /* one-shot k faded out over FXV_SHOT_FADE samples (no click), then off */
#define FXV_SHOT_FADE 1323u                      /* 30 ms */
uint32_t fxv_shot_starts(void);                  /* (tests) one-shots started since the boot */
const char *fxv_shot_name(uint32_t k);
const float *fxv_ulaw(void);                     /* the mu-law table (256: -1..1), filled by fxv_init */
void fxv_perc(uint32_t k, uint32_t vel);         /* 8.2: the percussion kit's instrument k (0..FXV_NPERC-1), struck (the render's side) */
void fxv_tier(int seven);                        /* (Seven-inch: one hit at a time) */
#define FXV_NPERC 11u
#define FXV_PERC_NOTE0 16                        /* a step's note on channel 8: 1..3 the one-shots, 16.. the kit */
uint32_t fxv_shot_len(uint32_t k);               /* its bytes (22,050 a second) */
/* the owner's one-shots (5.14): 1.5 s in all at 22,050 Hz, mu-law, split any way between the three. Main loop */
#define FXV_SHOT_MAX 33075u
#define FXV_NSHOTS 3u
uint8_t *fxv_shots_ram(void);                    /* FXV_SHOT_MAX bytes: written only between hold and use */
void fxv_shots_hold(void);
void fxv_shots_use(const uint32_t off[3], const uint32_t len[3], const char *const name[3]);
void fxv_shots_factory(void);
int fxv_render(float *o, uint32_t n);            /* 1: wrote n samples; 0: silent */
void fxv_clock(float beat, float beats_per_sample, int playing);   /* 11.5: the transport, before fxv_render */
float fxv_lfo(void);                             /* (tests) the sirens' wobble, its phase 0..1 */
