/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Dubwise FM contributors */
/* 9.H2: the second core, through one switch. With fm1.toml's cpu2 (FM1B_CPU2) these are fm1-base's plat_cpu2_*; without
 * it the platform has none, so these say "one core" and the render does the spring itself. Turning cpu2 off in fm1.toml
 * (or FM1B_CPU2=0 when building) gives its RAM back: docs/review-2026-11.md, "The second core's RAM". */
#pragma once
#include <stdint.h>
#include "plat.h"

#if defined(FM1B_CPU2) && FM1B_CPU2
static inline int dw_cpu2_set(int on) { return plat_cpu2_set(on); }
static inline int dw_cpu2_on(void) { return plat_cpu2_on(); }
static inline int dw_cpu2_run(void (*fn)(uint32_t), uint32_t arg) { return plat_cpu2_run(fn, arg); }
static inline int dw_cpu2_wait(void) { return plat_cpu2_wait(); }
static inline uint32_t dw_cpu2_stack(void) { return plat_cpu2_stack(); }
#else
static inline int dw_cpu2_set(int on) { (void)on; return -1; }
static inline int dw_cpu2_on(void) { return 0; }
static inline int dw_cpu2_run(void (*fn)(uint32_t), uint32_t arg) { (void)fn; (void)arg; return 0; }
static inline int dw_cpu2_wait(void) { return 0; }
static inline uint32_t dw_cpu2_stack(void) { return 0; }
#endif
