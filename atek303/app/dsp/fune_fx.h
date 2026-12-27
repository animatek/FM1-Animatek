/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Changes for ATEK303 (C) 2026 Javier (Animatek)
 *
 * CRUSH and PHASER after Fune's (https://github.com/hugelton/Fune, third_party/pendel-dsp/pd_effects.c, commit b8e8187).
 * This file stays under the MPL-2.0 (LICENSE-room-MPL-2.0.txt). Changed: from integers to single precision (the chip has the
 * FPU for it), CRUSH's bits and rate on one amount and in steps between whole bits, PHASER's coefficients computed instead
 * of read from a table, its feedback fixed at Fune's middle. */
#pragma once
#include <stdint.h>
#include "fastmath.h"

/* fewer bits (rounded to the step) and a held sample; no filter before it: the folding is the sound */
typedef struct { float q, iq, inc, ph, hold; } fune_crush_t;
static inline void fune_crush_set(fune_crush_t *c, float v)       /* 0: 10 bits at the full rate .. 1: 2.5 bits, one sample in 32 */
{
    c->q = fm_exp2f(9.0f - 7.5f * v);
    c->iq = 1.0f / c->q;
    c->inc = fm_exp2f(-5.0f * v);
}
static inline float fune_crush(fune_crush_t *c, float x)
{
    c->ph += c->inc;
    if (c->ph >= 1.0f) {
        float s = x * c->q;
        c->ph -= 1.0f;
        s = s < -1024.0f ? -1024.0f : s > 1024.0f ? 1024.0f : s;
        c->hold = (float)(int32_t)(s < 0.0f ? s - 0.5f : s + 0.5f) * c->iq;
    }
    return c->hold;
}

/* four first-order all-passes in a row, swept together, some of the end fed back; with the dry sound: the notches */
typedef struct { float a[4], z[4], fb; } fune_phaser_t;
static inline void fune_phaser_set(fune_phaser_t *p, float octaves, float pi_over_sr)   /* the centres moved by so many octaves */
{
    static const float HZ[4] = {260.0f, 480.0f, 880.0f, 1600.0f};
    float k = fm_exp2f(octaves) * pi_over_sr;
    int i;
    for (i = 0; i < 4; i++) {
        float w = HZ[i] * k, t = w * (1.0f + w * w * (1.0f / 3.0f));   /* tan w, w < 0.34 */
        p->a[i] = (t - 1.0f) / (t + 1.0f);
    }
}
static inline float fune_phaser(fune_phaser_t *p, float x)
{
    float y = x + 0.34f * p->fb;
    int i;
    for (i = 0; i < 4; i++) {
        float o = p->a[i] * y + p->z[i];
        p->z[i] = y - p->a[i] * o;
        y = o;
    }
    p->fb = y;
    return 0.58f * (x + y);
}
