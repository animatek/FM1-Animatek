/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Changes for ATEK303 (C) 2026 Javier (Animatek)
 *
 * Fune's ROOM reverb, stereo, 16-bit lines (17 KB). See room.c. */
#pragma once
#include <stdint.h>

enum { ROOM_SIZE, ROOM_DECAY, ROOM_TONE };
void room_init(void);
void room_set(int id, int32_t v);              /* 0..32767; between blocks */
uint32_t room_wipe(uint32_t at, uint32_t n);   /* while it is off, a bit each block: its lines to silence */
void room_process(const int32_t *in, int32_t *l, int32_t *r, uint32_t n);   /* the tail alone; +-65535 in */
