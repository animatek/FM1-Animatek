/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Changes for ATEK303 (C) 2026 Javier (Animatek)
 *
 * The ROOM reverb of Fune (https://github.com/hugelton/Fune, third_party/pendel-dsp/pd_effects.c, commit b8e8187), its
 * full version (four combs, two all-passes a side, 44.1 kHz). This file stays under the MPL-2.0 (LICENSE-room-MPL-2.0.txt).
 * Changed: cut out of the effects' rack into a file of its own, its half-rate and three-comb builds left out, its memory
 * static, the tail alone (no direct sound), blocks of any length, the combs' delays rounded to whole samples.
 *
 * Four combs in parallel, each with a low-pass in its loop (TONE), their feedback set so the tail falls 60 dB in the time
 * DECAY asks (0.2 .. 4 s, whatever the size), then two all-passes a side. The sides take the combs through all-passes of
 * different lengths (the sum of all four, and 3/4 of an orthogonal sum one way and the other: wide, yet whole in mono).
 * SIZE scales the combs (0.4 .. 1.3 x the base), gliding there. Integers; every loop rounds toward zero, so the tail falls
 * to exact zeros. */
#include "room.h"

#if defined PLAT_HOST || defined FX_HOST
#define ROOM_POOL
#else
#define ROOM_POOL __attribute__((section(".pool")))
#endif
#ifndef FX_PLATE                               /* (the plate of 1.6 and before: fx.c) */

#define ROOM_BLOCK 32
#define ROOM_COMBS 4
#define ROOM_APS 4               /* L1 L2 R1 R2 */
#define ROOM_OUT 5500
#define ROOM_S_LO 102            /* the size's scale, Q8: 0.4 .. 1.3 */
#define ROOM_S_HI 333
static const uint16_t ROOM_COMB[ROOM_COMBS] = { 1116, 1188, 1277, 1356 };   /* samples at 44.1 kHz, x the scale (Freeverb's) */
static const uint16_t ROOM_AP[ROOM_APS] = { 556, 441, 579, 464 };
#define ROOM_LINE(base) ((base) * ROOM_S_HI / 256 + 3)   /* a comb's ring: its longest + room to read */
#define ROOM_MEM (ROOM_LINE(1116) + ROOM_LINE(1188) + ROOM_LINE(1277) + ROOM_LINE(1356) + 556 + 441 + 579 + 464)

static inline int32_t clamp32(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
static inline int32_t sat16(int32_t v) { return clamp32(v, -32768, 32767); }
static inline int32_t lim(int32_t x) { return clamp32(x, -65535, 65535); }

typedef struct {
    int16_t *line[ROOM_COMBS], *ap[ROOM_APS];
    uint16_t len[ROOM_COMBS], aplen[ROOM_APS], w[ROOM_COMBS], apw[ROOM_APS];
    uint32_t cur[ROOM_COMBS], tgt[ROOM_COMBS];   /* the combs' delays, Q8 at the line's rate */
    int32_t lp[ROOM_COMBS], g[ROOM_COMBS];       /* the loops' low-passes; their feedback, Q15 */
    int32_t damp;                                /* the low-pass's hold (Q15): 0 open .. 26000 dark */
    int32_t size, rt;                            /* SIZE's scale (Q8), DCY's time (ms) */
    uint8_t ran;
} room_t;

/* a * b >> 15 rounded toward zero (|a| < 2^16, |b| < 2^15): a value it scales down never sticks above zero */
static inline int32_t mulz(int32_t a, int32_t b)
{
    const int32_t p = a * b;
    return (p + ((p >> 31) & 32767)) >> 15;   /* (no branch: a negative product's floor moved up to its ceiling) */
}

/* 2^-x, x in Q16 (0 .. 16), Q15: the feedback for a fall of x octaves of level a pass */
static int32_t exp2_neg(uint32_t x)
{
    static const uint16_t F[17] = { 32768, 31379, 30048, 28774, 27554, 26386, 25268, 24196, 23170, 22188, 21247, 20347,
                                    19484, 18658, 17867, 17110, 16384 };   /* 2^(-k/16), Q15 */
    uint32_t i = x >> 16, f = x & 0xFFFFu, k = f >> 12, r = f & 4095u;
    int32_t v;
    if (i > 15) return 0;
    v = F[k] - (int32_t)(((uint32_t)(F[k] - F[k + 1]) * r) >> 12);
    return v >> i;
}

/* each comb's feedback for the time asked: a pass of L samples falls by 60 dB L / (fs RT), 2^-(L 9.966 / (fs RT)) */
static void room_gains(room_t *r)
{
    for (unsigned i = 0; i < ROOM_COMBS; i++) {
        const uint32_t ls = (uint32_t)ROOM_COMB[i] * (uint32_t)r->size >> 8;   /* samples at 44.1 kHz */
        /* x = 9.966 ls / (44.1 rt) octaves, Q16: ls * 14810 / rt (14810 = 9.966 * 65536 / 44.1) */
        const uint32_t x = ls * 14810u / (uint32_t)r->rt;
        int32_t g = exp2_neg(x);
        r->g[i] = g > 32112 ? 32112 : g;   /* (0.98 at most) */
    }
}

static void room_param(room_t *r, int id, int32_t v)
{
    v = clamp32(v, 0, 32767);
    if (id == ROOM_SIZE) {
        r->size = ROOM_S_LO + ((v * (ROOM_S_HI - ROOM_S_LO)) >> 15);
        for (unsigned i = 0; i < ROOM_COMBS; i++) {
            r->tgt[i] = ((uint32_t)ROOM_COMB[i] * (uint32_t)r->size + 128u) & ~255u;   /* Q8, a whole delay: the fast loop below, no interpolation once there */
            if (!r->ran) r->cur[i] = r->tgt[i];
        }
    } else if (id == ROOM_DECAY) {   /* 0.2 .. 4 s, exponential: 200 ms x 20^v (0.9 s at the middle) */
        static const uint16_t RT[17] = { 200, 241, 290, 349, 420, 505, 608, 732, 894, 1060, 1276, 1536, 1849, 2226, 2680,
                                         3227, 4000 };
        const int32_t i = v >> 11, f = v & 2047;
        r->rt = RT[i] + (((RT[i + 1 > 16 ? 16 : i + 1] - RT[i]) * f) >> 11);
    } else if (id == ROOM_TONE) {   /* the loop's low-pass: dark below the middle, open above */
        r->damp = v < 16384 ? 26000 - ((v * 13000) >> 14) : 13000 - (((v - 16384) * 12000) >> 14);
        return;
    } else
        return;
    if (r->rt && r->size) room_gains(r);
}

static void room_silence(room_t *r)
{
    for (unsigned i = 0; i < ROOM_COMBS; i++) {
        for (unsigned k = 0; k < r->len[i]; k++) r->line[i][k] = 0;
        r->lp[i] = 0;
        r->cur[i] = r->tgt[i];
    }
    for (unsigned i = 0; i < ROOM_APS; i++)
        for (unsigned k = 0; k < r->aplen[i]; k++) r->ap[i][k] = 0;
}

/* n steps of the network at its rate: x[] in (the send, +-65535), the two sides' tails out. Comb by comb over the steps (each
 * comb's state held while it runs: the same arithmetic as a step at a time, half the cost) */
static void room_net(room_t *r, const int32_t *x, unsigned n, int32_t *ol, int32_t *orr)
{
    int32_t E[ROOM_BLOCK], O[ROOM_BLOCK], q[ROOM_BLOCK];   /* the even combs' sum and the odd ones' */
    const int32_t dk = r->damp;
    unsigned k;
    for (k = 0; k < n; k++) { E[k] = 0; O[k] = 0; q[k] = lim(x[k]) >> 2; }   /* (the input a quarter: the lines rarely reach the rail) */
    for (unsigned i = 0; i < ROOM_COMBS; i++) {
        int16_t *b = r->line[i];
        const uint32_t len = r->len[i], tg = r->tgt[i];
        const int32_t g = r->g[i];
        int32_t *const sum = (i & 1u) ? O : E;
        uint32_t w = r->w[i], cur = r->cur[i];
        int32_t lp = r->lp[i];
        if (cur == tg && !(cur & 255u)) {   /* (still, a whole delay: the read place a ring index of its own; in runs that
                                              * reach neither end of the ring, no wrap tested inside) */
            uint32_t at = w >= (cur >> 8) ? w - (cur >> 8) : w + len - (cur >> 8);
            for (k = 0; k < n;) {
                const uint32_t ra = len - at, rw = len - w, left = n - k;
                uint32_t run = ra < rw ? ra : rw, j;
                const int16_t *pr = b + at;
                int16_t *pw = b + w;
                int32_t *ps = sum + k;
                if (run > left) run = left;
                for (j = 0; j < run; j++) {
                    const int32_t y = pr[j];
                    lp = y + mulz(lp - y, dk);   /* (toward y: never stuck off it) */
                    pw[j] = (int16_t)sat16(q[k + j] + mulz(lp, g));
                    ps[j] += y;
                }
                k += run;
                at += run; if (at == len) at = 0;
                w += run; if (w == len) w = 0;
            }
        } else
            for (k = 0; k < n; k++) {
                uint32_t d, at;
                int32_t y;
                if (cur != tg) {   /* SIZE moved: the delay glides (1/1024 of the way a step, at most 1/8 sample), read between */
                    int32_t dd = (int32_t)(tg - cur), sp = dd >> 10;
                    if (!sp) sp = dd > 0 ? 1 : -1;
                    else if (sp > 32) sp = 32;
                    else if (sp < -32) sp = -32;
                    cur = (uint32_t)((int32_t)cur + sp);
                }
                d = cur >> 8;
                at = w >= d ? w - d : w + len - d;
                y = b[at];
                if (cur & 255u)
                    y += ((b[at ? at - 1u : len - 1u] - y) * (int32_t)(cur & 255u)) >> 8;
                lp = y + mulz(lp - y, dk);
                b[w] = (int16_t)sat16(q[k] + mulz(lp, g));
                w = w + 1u == len ? 0u : w + 1u;
                sum[k] += y;
            }
        r->w[i] = (uint16_t)w; r->cur[i] = cur; r->lp[i] = lp;
    }
    for (k = 0; k < n; k++) {
        /* the sides: all four combs (S) and, for the width, 3/4 of an orthogonal sum (D) one way and the other. Their mono sum is
         * 2 S, every comb in phase: a held chord's tail cannot cancel in mono (two orthogonal sums, tried first, put a C3 saw's
         * tail at -0.87 between the sides). 0.34: about the old room's tail and direct sound together on a held note */
        const int32_t S = E[k] + O[k], W = ((E[k] - O[k]) * 3) >> 2;   /* |S| < 2^17 */
        ol[k] = ((S + W) * ROOM_OUT) >> 14;
        orr[k] = ((S - W) * ROOM_OUT) >> 14;
    }
    for (unsigned a = 0; a < ROOM_APS; a++) {   /* the all-passes, each over the steps (L1 L2 on the left, R1 R2 on the right) */
        int32_t *v = a < ROOM_APS / 2u ? ol : orr;
        int16_t *const bb = r->ap[a];
        const uint32_t alen = r->aplen[a];
        uint32_t aw = r->apw[a];
        for (k = 0; k < n;) {
            uint32_t run = alen - aw, j;
            int16_t *p = bb + aw;
            if (run > n - k) run = n - k;
            for (j = 0; j < run; j++) {
                const int32_t o = p[j], x0 = v[k + j];
                p[j] = (int16_t)sat16(x0 + ((o + (o < 0)) >> 1));
                v[k + j] = o - x0;
            }
            k += run;
            aw += run; if (aw == alen) aw = 0;
        }
        r->apw[a] = (uint16_t)aw;
    }
}

static int16_t room_buf[ROOM_MEM] ROOM_POOL;
static room_t room;

void room_init(void)
{
    int16_t *m = room_buf;
    unsigned i;
    for (i = 0; i < ROOM_COMBS; i++) { room.line[i] = m; room.len[i] = (uint16_t)ROOM_LINE(ROOM_COMB[i]); m += room.len[i]; room.w[i] = 0; }
    for (i = 0; i < ROOM_APS; i++) { room.ap[i] = m; room.aplen[i] = ROOM_AP[i]; m += room.aplen[i]; room.apw[i] = 0; }
    room.ran = 0;
    room_param(&room, ROOM_SIZE, 16384);
    room_param(&room, ROOM_DECAY, 16384);
    room_param(&room, ROOM_TONE, 16384);
    room_silence(&room);
}
void room_set(int id, int32_t v) { room_param(&room, id, v); }
uint32_t room_wipe(uint32_t at, uint32_t n)    /* n more of the lines' samples to silence, from `at`; -> where it is, ~0 done */
{
    unsigned i;
    if (at >= ROOM_MEM)
        return 0xFFFFFFFFu;
    for (; n && at < ROOM_MEM; n--)
        room_buf[at++] = 0;
    if (at < ROOM_MEM)
        return at;
    for (i = 0; i < ROOM_COMBS; i++)
        room.lp[i] = 0;
    return 0xFFFFFFFFu;
}
void room_process(const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    room.ran = 1;
    while (n) {
        uint32_t c = n < ROOM_BLOCK ? n : ROOM_BLOCK;
        room_net(&room, in, c, l, r);
        in += c;
        l += c;
        r += c;
        n -= c;
    }
}
#endif
