/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Dubwise FM contributors */
/* The core voices (roadmap P0.5; mastery guide D3): kick, rim/snare, hats, bass, on channels 1-4. Mono, 44.1 kHz,
 * floats. Each has its own state and its own parameters (P_VOICE(ch, ...)); the coefficients are worked out once a
 * block (control rate) from the applied values. A voice that has died away writes nothing (0: silent), so a quiet
 * channel costs nothing.
 *   kick   a sine swept from SWEEP down to TUNE Hz over PTIME, a 1:1 FM burst for the beater (CLICK)
 *   rim    inharmonic FM (1:1.41, plus 1:3.5) with a fast index decay, a 5 ms noise burst, high-passed at 300 Hz
 *   hats   four squares at 1, 1.48, 2.27, 3.6 x TONE and noise, high-passed at 7 kHz; closed (note 42, 44) or open
 *          (46): a closed hit chokes an open one
 *   bass   2-op FM (1:1 or 2:1) with a fast index decay to a near-pure sine, an optional sub an octave down, a
 *          plucky decay to SUSTAIN while held, two one-pole low-passes at CUTOFF */
#pragma once
#include <stdint.h>

void voices_init(void);
void voices_start(void);                         /* the transport's start: the noise from its seed (replays the same) */
void voices_config(const int16_t *ev, int tier); /* once a block: the parameters applied (Seven-inch: no sub) */
void voice_trig(uint32_t ch, int32_t note, uint32_t vel);   /* a hit / a note on (vel 1..127) */
void voice_locks(uint32_t ch, int32_t tune, int32_t decay);   /* the next hit's step locks (5.8; drums; -8..+7, 0 none) */
void voice_release(uint32_t ch, int32_t note);   /* a note off (the bass; the drums ring out) */
int voice_render(uint32_t ch, float *o, uint32_t n);   /* 1: wrote n samples; 0: silent, nothing written */
/* 10.5: your own sampled instrument on the lead (docs/plan-10.5-sampled-instrument.md): up to 8 zones of 8-bit mu-law
 * at 22,050 Hz, 16 KB in all, in the pool (the render never reads the flash). The main loop fills the memory between
 * hold and use (app/instr.c); VL_SAMPLED plays it in place of the built-in voice */
#define VOICE_INSTR_MAX 16384u
#define VOICE_INSTR_ZONES 8u
typedef struct {
    uint8_t root, lo, hi, trim;                  /* its note; the notes it covers; its level (64: as recorded) */
    uint16_t off, len, lstart, llen;             /* in the data; the loop (llen 0: none, it plays once) */
    int8_t fine;                                 /* cents */
    uint8_t rsv[3];
} voice_zone_t;
uint8_t *voice_instr_ram(void);                  /* VOICE_INSTR_MAX bytes: written only between hold and use */
void voice_instr_hold(void);                     /* none plays (the built-in voice does) */
void voice_instr_use(const voice_zone_t *z, uint32_t n, const char *name);   /* n 0: none */
const char *voice_instr_name(void);              /* "" none */
int32_t voice_sec_note(uint32_t k);              /* (tests, 8.4) the section's under-voice k's note, -1 none */
int32_t voice_note(uint32_t ch);                 /* the bass's note held, -1 none */
void voices_panic(void);
