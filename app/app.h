/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The template: the smallest complete fm1-base firmware. Copy this directory to start a firmware.
 * This header is the app's half of the contract with the platform (device/unity.c, host/plat_host.c). */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "DUBWISE"
#define APP_CANVAS_PX (240u * 76u)         /* the canvas: 76 rows (the centre's); full pages and the strips in two halves
                                             * (dub.c, CV_BANDS), the saver in four bands. 144 rows until 2026-11-10 */
#define APP_SPLASH_RGB RGB(242, 120, 72)
#define APP_SPLASH                         /* app_splash (saver.c): the echo rings, drawn at boot */
#define APP_CPU_KHZ                        /* 9.11: plat_cpu_khz, the clock on the PERF page */
#define APP_TICK                           /* app_tick: the MIDI clock's sends, on time */
/* backup and restore over USB (fm1.toml backup = true; base/tools/fm1_backup.py): the saved project and settings */
#define APP_BACKUP_OBJS {OBJ_SETTINGS, OBJ_SOUND, OBJ_PATTERN, OBJ_SCENES, OBJ_SCNPAT0, OBJ_SCNPAT0 + 1, OBJ_SCNPAT0 + 2, \
                         OBJ_SCNPAT0 + 3, OBJ_SCNPAT0 + 4, OBJ_SCNPAT5, OBJ_SONG, OBJ_PATCH0, OBJ_PATCH1}
#define APP_BACKUP_MAGIC 0x31425744u       /* "DWB1" */
#define APP_BACKUP_VERSION 1u
#define APP_BACKUP_WHAT "replaces the saved project"
#define APP_STATS                          /* app_stats: our 7 bytes of fm1-base's debug snapshots (devlog.c; DEV LOG: FLASH) */
#define APP_STATS_LAYOUT "flags 1 drops 2 silent 2 peak 1 total 1"
#define APP_STATS_QUIET                    /* app_stats_quiet: a snapshot waits for the desk stopped and quiet */
#define APP_SYSEX                          /* app_sysex: the song slots to and from a computer (tools/dubwise_slots.py) */
#define APP_REDRAW                         /* app_redraw: the whole screen again (the screen mirror lost a part) */
void app_redraw(void);
#define APP_USB_HOST_NAME                  /* plat_usb_host_name: the keyboard's name, said when it connects */
int app_sysex(const uint8_t *p, uint32_t n);
int app_backup_playing(void);
void app_backup_flush(void);
void app_backup_hold(int on);
void app_backup_restored(void);
#define APP_DIM_LEVELS                     /* plat_dim_ns: SETUP's LIGHTS (12.16) */
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */
#define APP_TOUCH                        /* velocity and pressure from the keys (lib/touch.h) */
/* no radio (fm1.toml ble = false, roadmap P0.0): its RAM goes to the dub bus */

/* the store: the app's objects and the panel calibration (the platform's), and their flash offsets */
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_SOUND, OBJ_PATTERN, OBJ_SCENES, OBJ_SCNPAT0, OBJ_SCNPAT5 = OBJ_SCNPAT0 + 5,
       OBJ_SONG, OBJ_PATCH0, OBJ_PATCH1, OBJ_NOBJ };   /* (the patches: roadmap 5.4) */
#define APP_STORE_MAP {0xFC000u, 0xDC000u, 0xDA000u, 0xD8000u, 0xCA000u, 0xCC000u, 0xCE000u, 0xD0000u, 0xD2000u, \
                       0xD4000u, 0xD6000u, 0xC8000u, 0xC5000u, 0xDE000u}

/* the contract: the platform calls these */
void app_init(void);                     /* boot: the engine, then the saved settings (or defaults) */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);   /* audio interrupt: n stereo frames, 24-bit */
void app_panic(void);                    /* silence now (before an update rewrites the flash) */
void app_ui_init(void);                  /* the first screen, after the splash */
void app_frame(void);                    /* the UI: input and a redraw, about 60 times a second */
void app_input_only(void);               /* between frames: input only */
void app_say(const char *a, const char *b);   /* a short message on the screen and to a screen reader */

/* the host simulator's checks (host/plat_host.c "expect"): octave, wave, note (-1 none), dirty, turnsN */
#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
#define APP_HOST_CMD                             /* param, flood: app.c */
int app_host_cmd(const char *cmd, const char *a, const char *b, const char *c, const char *d);
#define APP_HOST_FAILS
int app_host_fails(void);
