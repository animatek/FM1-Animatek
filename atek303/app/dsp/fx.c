/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Javier (Animatek)
 *
 * ATEK303's effects: drive, chorus / flanger, ping-pong delay, reverb (a plate; on the SMK-37 Fune's ROOM, room.c). See fx.h. */
#include "fx.h"
#include "fastmath.h"
#ifdef FX_SMK
#include "room.h"
#include "fune_fx.h"
#endif

#if defined PLAT_HOST || defined FX_HOST
#define FX_POOL
#else
#define FX_POOL __attribute__((section(".pool")))
#endif

const char *const FX_DRIVE_NAME[FX_DRIVE_TYPES] = {"OFF", "OVERDRIVE", "RAT", "FUZZ",
#ifdef FX_SMK
                                                   "CRUSH",
#endif
};
const char *const FX_MOD_NAME[FX_MOD_TYPES] = {"CHORUS", "FLANGER",
#ifdef FX_SMK
                                               "PHASER",
#endif
};
const char *const FX_DLY_NAME[FX_DLY_TIMES] = {"1/16", "1/8T", "1/8", "1/8.", "1/4", "1/4."};
static const float DLY_STEPS[FX_DLY_TIMES] = {1.0f, 4.0f / 3.0f, 2.0f, 3.0f, 4.0f, 6.0f};   /* in sixteenths */

static float sr = 44100.0f;
static float par[FX_NPARAMS];
static float sixteenth = 0.12f;

static inline float clampf(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }
static inline float flush(float x) { return fm_fabsf(x) < 1e-15f ? 0.0f : x; }
static inline float onepole_c(float hz) { return 1.0f - fm_expf(-FM_TWO_PI * hz / sr); }

/* ------------------------------------------------------------------ drive --- */
/* The clippers and their antiderivatives (ADAA, first order: y = (F(x) - F(x1)) / (x - x1)). */
static inline float soft_f(float x) { return x / fm_sqrtf(1.0f + x * x); }        /* algebraic sigmoid */
static inline float soft_F(float x) { return fm_sqrtf(1.0f + x * x); }
static inline float hard_f(float x) { return clampf(x, -1.0f, 1.0f); }
static inline float hard_F(float x)
{
    float a = fm_fabsf(x);
    return a <= 1.0f ? 0.5f * x * x : a - 0.5f;
}
static struct {
    float x1, pre_hp, pre_x, tone_y, tone_y2, dc_x, dc_y, gain_s, tone_c, pre_c;
} dr;
static inline float adaa(float x, int hard)
{
    float d = x - dr.x1, y;
    if (fm_fabsf(d) < 1e-4f) {
        float m = 0.5f * (x + dr.x1);
        y = hard ? hard_f(m) : soft_f(m);
    } else
        y = hard ? (hard_F(x) - hard_F(dr.x1)) / d : (soft_F(x) - soft_F(dr.x1)) / d;
    dr.x1 = x;
    return y;
}
#ifdef FX_SMK
static fune_crush_t cr;
#endif
static inline float drive_sample(float x, int type)
{
    float g = dr.gain_s, y, bias;
#ifdef FX_SMK
    if (type == 4) {                           /* CRUSH: no gain and no DC to take out: straight to TONE */
        y = fune_crush(&cr, x);
        dr.tone_y += dr.tone_c * (y - dr.tone_y);
        dr.tone_y2 += dr.tone_c * (dr.tone_y - dr.tone_y2);
        return dr.tone_y2;
    }
#endif
    if (type == 2) {                           /* RAT: the op-amp's pre-emphasis (lows less amplified) */
        dr.pre_hp += dr.pre_c * (x - dr.pre_hp);
        x = 0.35f * dr.pre_hp + (x - dr.pre_hp);
        y = adaa(g * x, 1);
    } else if (type == 3) {                    /* FUZZ: lopsided: one half clips sooner */
        bias = 0.25f;
        y = adaa(g * x + bias, 1) - hard_f(bias);
    } else {                                   /* OVERDRIVE: soft, a little asymmetric */
        bias = 0.12f;
        y = adaa(g * x + bias, 0) - soft_f(bias);
    }
    /* the DC the asymmetry leaves, out (5 Hz) */
    {
        float hp = y - dr.dc_x + 0.9993f * dr.dc_y;
        dr.dc_x = y;
        dr.dc_y = flush(hp);
        y = hp;
    }
    /* TONE: two one-poles, 700 Hz .. 12 kHz */
    dr.tone_y += dr.tone_c * (y - dr.tone_y);
    dr.tone_y2 += dr.tone_c * (dr.tone_y - dr.tone_y2);
    return dr.tone_y2;
}

/* ------------------------------------------------------------ chorus/flanger --- */
#define MOD_N 1024u                            /* 23 ms */
static float mod_buf[2][MOD_N] FX_POOL;
static struct {
    uint32_t w;
    float ph, fb[2];
} md;
#ifdef FX_SMK
static fune_phaser_t phs[2];
#endif
static inline float mod_read(const float *b, float delay)   /* delay in samples, linear */
{
    float pos = (float)md.w - delay;
    int32_t i;
    float f;
    while (pos < 0.0f)
        pos += (float)MOD_N;
    i = (int32_t)pos;
    f = pos - (float)i;
    return b[(uint32_t)i & (MOD_N - 1u)] * (1.0f - f) + b[(uint32_t)(i + 1) & (MOD_N - 1u)] * f;
}

/* -------------------------------------------------------------------- delay --- */
#define DLY_N 26460u                           /* 0.6 s each side, 16-bit */
#ifdef FX_SMK
#define DLY_DECIM 2u                           /* a step of the lines for two samples: 1.2 s in the same memory */
#else
#define DLY_DECIM 1u
#endif
static int16_t dly_buf[2][DLY_N] FX_POOL;
static struct {
    uint32_t w;
    float len, lp[2], hp[2];
} dl;
#ifndef FX_SMK
static inline float dly_read(const int16_t *b, float delay)
{
    float pos = (float)dl.w - delay;
    int32_t i;
    float f;
    if (pos < 0.0f)
        pos += (float)DLY_N;
    i = (int32_t)pos;
    f = pos - (float)i;
    {
        uint32_t a = (uint32_t)i % DLY_N, b2 = (a + 1u) % DLY_N;
        return ((float)b[a] * (1.0f - f) + (float)b[b2] * f) * (1.0f / 16384.0f);
    }
}
#endif
static inline int16_t to16(float x)
{
    x = clampf(x * 16384.0f, -32767.0f, 32767.0f);
    return (int16_t)x;
}
#ifdef FX_SMK
/* the ping-pong at half the rate: the input's every other sample (1 2 1 over it), the echoes back between their steps (a
 * line). The loop as at the full rate; its coefficients are for half of it */
static struct {
    float x0, x1, p[2], c[2];                  /* the pair in hand, the last one's second; the echoes: the step before, the last */
    uint8_t ph;
} dh;
static inline void delay_half(float x, float target, float fb, float dlp, float dhp, float *a, float *b)
{
    if (!dh.ph) {
        dh.ph = 1;
        dh.x0 = x;
        *a = 0.5f * (dh.p[0] + dh.c[0]);
        *b = 0.5f * (dh.p[1] + dh.c[1]);
    } else {
        float in = 0.25f * (dh.x1 + x) + 0.5f * dh.x0, pos, f, e0, e1;
        uint32_t i, j;
        dh.ph = 0;
        dh.x1 = x;
        dl.len += (target - dl.len) * 0.0008f;          /* turning TIME glides, like tape */
        pos = (float)dl.w - dl.len;
        if (pos < 0.0f)
            pos += (float)DLY_N;
        i = (uint32_t)pos;
        f = pos - (float)i;
        if (i >= DLY_N)
            i = 0;
        j = i + 1u >= DLY_N ? 0u : i + 1u;
        e0 = ((float)dly_buf[0][i] * (1.0f - f) + (float)dly_buf[0][j] * f) * (1.0f / 16384.0f);
        e1 = ((float)dly_buf[1][i] * (1.0f - f) + (float)dly_buf[1][j] * f) * (1.0f / 16384.0f);
        dl.lp[0] += dlp * (e1 - dl.lp[0]);
        dl.hp[0] += dhp * (dl.lp[0] - dl.hp[0]);
        dl.lp[1] += dlp * (e0 - dl.lp[1]);
        dl.hp[1] += dhp * (dl.lp[1] - dl.hp[1]);
        dly_buf[0][dl.w] = to16(in + fb * (dl.lp[0] - dl.hp[0]));
        dly_buf[1][dl.w] = to16(fb * (dl.lp[1] - dl.hp[1]));
        if (++dl.w >= DLY_N)
            dl.w = 0;
        *a = dh.p[0] = dh.c[0];
        *b = dh.p[1] = dh.c[1];
        dh.c[0] = e0;
        dh.c[1] = e1;
    }
}
#endif
float fx_delay_seconds(void)
{
    int t = (int)par[FX_DLY_TIME];
    float s = DLY_STEPS[t < 0 ? 0 : t >= FX_DLY_TIMES ? FX_DLY_TIMES - 1 : t] * sixteenth;
    return fm_minf(s, (float)((DLY_N - 4u) * DLY_DECIM) / sr);
}

/* ------------------------------------------------------------------- reverb --- */
#ifdef FX_SMK
/* Fune's ROOM (room.c, MPL-2.0): integers, 17 KB of the pool where the plate takes 142. The four values are the plate's
 * own (what a preset holds stays good): DECAY 0.2 .. 4 s, DAMP, SIZE in PRE's place, MIX. SIZE's range starts at a
 * middling room: the smallest ones ring like a pipe under a 303 */
#define RM_UNIT 24000.0f                       /* 1.0 in its integers: what goes in may pass 2.0 */
#define RM_GAIN 0.77f                          /* MIX's scale: at the plate's MIX, about 4 dB over the plate */
#define RM_CHUNK 32u
static float rm_set[3];                        /* DECAY, DAMP, SIZE as the room has them */
static inline int32_t rm_q15(float v) { return (int32_t)(clampf(v, 0.0f, 1.0f) * 32767.0f); }
static void reverb_params(int all)             /* (divides: a value that moved, once a block) */
{
    if (all || rm_set[0] != par[FX_REV_DECAY])
        room_set(ROOM_DECAY, rm_q15(rm_set[0] = par[FX_REV_DECAY]));
    if (all || rm_set[1] != par[FX_REV_DAMP])
        room_set(ROOM_TONE, rm_q15(1.0f - (rm_set[1] = par[FX_REV_DAMP])));
    if (all || rm_set[2] != par[FX_REV_PRE])
        room_set(ROOM_SIZE, rm_q15(0.5f + 0.5f * (rm_set[2] = par[FX_REV_PRE])));
}
static void reverb_init(void)
{
    room_init();
    reverb_params(1);
}
static void reverb_run(float *l, float *r, uint32_t n, float mix, float step, float in, float instep)   /* the last of the chain: over the whole block */
{
    int32_t x[RM_CHUNK], yl[RM_CHUNK], yr[RM_CHUNK];
    float g = mix * RM_GAIN / RM_UNIT, gs = step * RM_GAIN / RM_UNIT;
    reverb_params(0);
    while (n) {
        uint32_t i, c = n < RM_CHUNK ? n : RM_CHUNK;
        for (i = 0; i < c; i++)
        {
            x[i] = (int32_t)clampf(0.5f * RM_UNIT * (l[i] + r[i]) * in, -65535.0f, 65535.0f);
            in += instep;
        }
        room_process(x, yl, yr, c);
        for (i = 0; i < c; i++) {
            l[i] += g * (float)yl[i];
            r[i] += g * (float)yr[i];
            g += gs;
        }
        l += c;
        r += c;
        n -= c;
    }
}
#else
/* Dattorro's plate, his lengths (at 29761 Hz) scaled to 44.1 kHz */
#define RS(n) ((uint32_t)((float)(n) * 1.48181f + 0.5f))
enum { R_PRE, R_IN1, R_IN2, R_IN3, R_IN4, R_AP1L, R_D1L, R_AP2L, R_D2L, R_AP1R, R_D1R, R_AP2R, R_D2R, R_NLINES };
#define PRE_MAX 2205u                          /* 50 ms */
#define EXC 24u                                /* the tank modulation's excursion, in samples */
static uint32_t r_len[R_NLINES], r_off[R_NLINES], r_pos[R_NLINES];
#define RV_N (PRE_MAX + 33400u)              /* the lines below add up to 35588 */
#ifdef FX_RV_Q                                 /* the plate's lines in 16 bits, FX_RV_Q a unit (a smaller build) */
typedef int16_t rv_t;
static inline float rv_ld(rv_t v) { return (float)v * (1.0f / (float)FX_RV_Q); }
static inline rv_t rv_st(float x)
{
    x *= (float)FX_RV_Q;
    return (rv_t)(x > 32767.0f ? 32767.0f : x < -32767.0f ? -32767.0f : x + (x < 0.0f ? -0.5f : 0.5f));
}
#else                                          /* (our own build: floats, as before) */
typedef float rv_t;
#define rv_ld(v) (v)
#define rv_st(x) (x)
#endif
static rv_t rv_buf[RV_N] FX_POOL;
static uint8_t rv_ok;
static struct {
    float bw, lp_l, lp_r, damp_c, decay, fb_l, fb_r, ph;
} rv;
static inline rv_t *rline(int k) { return &rv_buf[r_off[k]]; }
static inline float rtap(int k, uint32_t d)   /* the sample written d ago */
{
    uint32_t n = r_len[k], p = r_pos[k];
    return rv_ld(rline(k)[(p + n - (d % n)) % n]);
}
static inline void rput(int k, float x)
{
    rline(k)[r_pos[k]] = rv_st(x);
    if (++r_pos[k] >= r_len[k])
        r_pos[k] = 0;
}
static inline float rap(int k, float x, float g)   /* Schroeder allpass on line k, full length */
{
    float d = rv_ld(rline(k)[r_pos[k]]), v = x - g * d;   /* (the oldest sample: written len ago) */
    rput(k, flush(v));
    return d + g * v;
}
static inline float rap_mod(int k, float x, float g, float delay)   /* the tank's modulated allpass */
{
    uint32_t n = r_len[k];
    float pos = (float)r_pos[k] - delay, f, d, v;
    int32_t i;
    while (pos < 0.0f)
        pos += (float)n;
    i = (int32_t)pos;
    f = pos - (float)i;
    d = rv_ld(rline(k)[(uint32_t)i % n]) * (1.0f - f) + rv_ld(rline(k)[(uint32_t)(i + 1) % n]) * f;
    v = x - g * d;
    rput(k, flush(v));
    return d + g * v;
}
static void reverb_init(void)
{
    static const uint32_t L[R_NLINES] = {PRE_MAX, 142, 107, 379, 277, 672, 4453, 1800, 3720, 908, 4217, 2656, 3163};
    uint32_t off = 0;
    int k;
    for (k = 0; k < R_NLINES; k++) {
        r_len[k] = k == R_PRE ? PRE_MAX : RS(L[k]) + (k == R_AP1L || k == R_AP1R ? EXC + 2u : 0u);
        r_off[k] = off;
        r_pos[k] = 0;
        off += r_len[k];
    }
    rv_ok = off <= RV_N;                      /* (never false with these lengths: a guard for edits) */
}

#endif                                         /* FX_SMK */

/* -------------------------------------------------------------------- API --- */
void fx_init(float rate)
{
    int i;
    sr = rate;
    for (i = 0; i < FX_NPARAMS; i++)
        par[i] = 0.0f;
    par[FX_DRIVE] = 0.5f;
    par[FX_TONE] = 0.6f;
    par[FX_LEVEL] = 0.6f;
    par[FX_MOD_RATE] = 0.3f;
    par[FX_MOD_DEPTH] = 0.5f;
    par[FX_DLY_TIME] = 3.0f;                   /* 1/8 dotted: the acid classic */
    par[FX_DLY_FEEDBACK] = 0.45f;
    par[FX_DLY_TONE] = 0.5f;
    par[FX_REV_DECAY] = 0.6f;
    par[FX_REV_DAMP] = 0.4f;
    par[FX_REV_PRE] = 0.2f;
    reverb_init();
    dr.x1 = 0.0f;
    dl.len = fx_delay_seconds() * sr / (float)DLY_DECIM;
#ifndef FX_SMK
    rv.bw = 0.9995f;
#endif
}

void fx_set(int p, float v)
{
    if (p >= 0 && p < FX_NPARAMS)
        par[p] = v;
}

float fx_get(int p) { return p >= 0 && p < FX_NPARAMS ? par[p] : 0.0f; }
/* the LFOs' three: a block goes from the last one's value to its own, in a line (no steps); with none on, the knob as it is */
static const uint8_t FXM_P[FX_NMODS] = {FX_DRIVE, FX_DLY_MIX, FX_REV_MIX};
static struct { float add, last; uint8_t on, was; } fxm[FX_NMODS];
void fx_mod(int m, float add, int on)
{
    fxm[m].add = on ? add : 0.0f;
    fxm[m].on = on != 0;
}
static float fxm_from(int m, float *to)        /* the block's first value, and its last */
{
    float x = par[FXM_P[m]], from;
    if (fxm[m].on)
        x = clampf(x + fxm[m].add, 0.0f, 1.0f);
    from = fxm[m].was ? fxm[m].last : x;
    fxm[m].was = fxm[m].on;
    fxm[m].last = *to = x;
    return from;
}
/* step locks: LEVEL and the MOD's MIX, and the three above, go to a lock's value in a block's line */
static float lk_level, lk_mmix;
static uint8_t lk_ramp;
void fx_lock(int p, float v)
{
    int m;
    if (p < 0 || p >= FX_NPARAMS || par[p] == v)
        return;
    par[p] = v;
    lk_ramp = 1;
    for (m = 0; m < FX_NMODS; m++)
        if (FXM_P[m] == p)
            fxm[m].was = 1;                    /* (.last is the block before's: from there) */
}
/* a MIX with locks on some steps is a send: the step's own sound goes in that much and its echoes, which come when the step is
 * over, are heard whole. With one MIX for all it sounds the same. Going from one way to the other the two gains move
 * together, half a second a tenth of the way or so, and what is in the lines stays as loud as it was */
static struct { float in, ret; uint8_t on, act; } snd[2];
#ifdef FX_SMK
/* the lines of a DELAY or a REVERB that is off empty, some each block: a lock that turns it on whole must not bring back
 * what was in them when it went off */
static uint32_t wiped[2];
static int wipe(int i)                         /* 1: empty */
{
    uint32_t k;
    if (i)
        return (wiped[1] = room_wipe(wiped[1], 512u)) == 0xFFFFFFFFu;
    for (k = 0; k < 256u && wiped[0] < DLY_N; k++, wiped[0]++)
        dly_buf[0][wiped[0]] = dly_buf[1][wiped[0]] = 0;
    if (wiped[0] < DLY_N)
        return 0;
    dl.lp[0] = dl.lp[1] = dl.hp[0] = dl.hp[1] = 0.0f;
    dh.x0 = dh.x1 = dh.p[0] = dh.p[1] = dh.c[0] = dh.c[1] = 0.0f;
    return 1;
}
#endif
void fx_send(int m, int on) { snd[m == FX_M_REV].on = on != 0; }
static void send_block(int i, float m0, float m1, float blk, int empty, float g[4])   /* g: the way in from .. to, the way out from .. to */
{
    float to, ret;
    g[0] = g[1] = 1.0f;
    g[2] = m0;
    g[3] = m1;
    if (!snd[i].act) {
        if (!snd[i].on)
            return;
        snd[i].act = 1;
        snd[i].ret = m0 > 0.0f || !empty ? m0 : 1.0f;   /* (nothing in them: whole at once; else from as loud as it is) */
        snd[i].in = m0 > 0.0f ? 1.0f : 0.0f;
    }
    to = (snd[i].on ? 1.0f : m1) - snd[i].ret;
    ret = snd[i].ret + clampf(to, -0.5f * blk, 0.5f * blk);
    if (to <= 0.5f * blk && to >= -0.5f * blk)
        ret = snd[i].on ? 1.0f : m1;
    g[0] = snd[i].in;
    g[1] = ret > 0.001f ? fm_minf(m1 / ret, 1.0f) : 0.0f;
    g[2] = snd[i].ret;
    g[3] = ret;
    snd[i].in = g[1];
    snd[i].ret = ret;
    if (!snd[i].on && ret == m1)
        snd[i].act = 0;
}
static inline float drive_gain(int type, float x) { return 1.0f + (type == 3 ? 120.0f : type == 2 ? 60.0f : 12.0f) * x * x; }

void fx_tempo(float s) { sixteenth = clampf(s, 0.02f, 2.0f); }

/* LOW CUT: a two-pole high-pass (a state variable filter, trapezoidal), right after DRIVE: what the pedal adds below goes too,
 * and the delay and the reverb get the line without it. Off, the sound passes as it is */
const uint16_t FX_LOWCUT_HZ[FX_LOWCUTS] = {0, 60, 90, 130, 190, 280, 400, 600};
static struct { float g, a, s1, s2, mix; int now; volatile int want; } lc;   /* mix: 0 the sound as it is .. 1 cut */
#define LC_K 1.41421356f
void fx_low_cut(int i) { lc.want = i > 0 && i < FX_LOWCUTS ? i : 0; }
static void low_cut_set(void)
{
    if (!lc.want) {                            /* off: it fades out first (5 ms), a step would click */
        lc.mix -= 1.0f / 220.0f;
        if (lc.mix <= 0.0f)
            lc.mix = 0.0f, lc.now = 0;
        return;
    }
    if (!lc.now)                               /* on: from rest, and fading in */
        lc.s1 = lc.s2 = lc.mix = 0.0f;
    lc.now = lc.want;
    lc.g = 3.14159265f * (float)FX_LOWCUT_HZ[lc.now] / sr;   /* (tan: under 600 Hz the same) */
    lc.a = 1.0f / (1.0f + lc.g * (lc.g + LC_K));
}
static inline float low_cut(float x)
{
    float h = (x - (lc.g + LC_K) * lc.s1 - lc.s2) * lc.a, v = lc.g * h, b = v + lc.s1;
    lc.s1 = flush(b + v);
    v = lc.g * b;
    lc.s2 = flush(lc.s2 + 2.0f * v);
    if (lc.mix < 1.0f) {
        if (lc.want && (lc.mix += 1.0f / 220.0f) > 1.0f)
            lc.mix = 1.0f;
        h = x + lc.mix * (h - x);
    }
    return h;
}

void fx_process(const float *in, float *outl, float *outr, uint32_t n)
{
    uint32_t i;
    int dtype = (int)par[FX_DRIVE_TYPE], mtype = (int)par[FX_MOD_TYPE];
    float level = 1.2f * par[FX_LEVEL] * par[FX_LEVEL];      /* 0.6: about the dry level */
    float mmix = par[FX_MOD_MIX], drv, dto, rto, k = 1.0f / (float)(n ? n : 1u);
    float drv0 = fxm_from(FX_M_DRIVE, &drv), dmix = fxm_from(FX_M_DLY, &dto), rmix = fxm_from(FX_M_REV, &rto);
    float dstep, rstep, gstep, dg[4], rg[4], din, dins, lstep, mstep;
    int dly = dmix > 0.0f || dto > 0.0f || fxm[FX_M_DLY].on || snd[0].on || snd[0].act;
    int rev = rmix > 0.0f || rto > 0.0f || fxm[FX_M_REV].on || snd[1].on || snd[1].act;
    float fb = 0.95f * par[FX_DLY_FEEDBACK];
    float dlp = onepole_c((float)DLY_DECIM * 800.0f * fm_exp2f(4.0f * par[FX_DLY_TONE]));   /* 800 Hz .. 12.8 kHz */
    float dhp = onepole_c((float)DLY_DECIM * 120.0f);
    float target = fx_delay_seconds() * sr / (float)DLY_DECIM;
    float rate = 0.05f * fm_exp2f(7.0f * par[FX_MOD_RATE]);              /* 0.05 .. 6.4 Hz */
    float inc = rate / sr;
    float base = mtype ? 0.0006f * sr : 0.007f * sr;
    float depth = (mtype ? 0.004f : 0.004f) * sr * par[FX_MOD_DEPTH];
    float mfb = mtype ? 0.6f : 0.0f;
#ifndef FX_SMK
    float decay = 0.25f + 0.65f * par[FX_REV_DECAY];         /* up to 0.9: long, never endless */
    float damp = onepole_c(1500.0f * fm_exp2f(3.5f * (1.0f - par[FX_REV_DAMP])));   /* 1.5 .. 17 kHz */
    uint32_t pre = (uint32_t)(par[FX_REV_PRE] * (float)(PRE_MAX - 1u));
#endif
#ifdef FX_SMK
    {
        static uint8_t empty[2];
        send_block(0, dmix, dto, (float)n / sr, empty[0], dg);
        send_block(1, rmix, rto, (float)n / sr, empty[1], rg);
        if (dly)
            wiped[0] = 0;
        if (rev)
            wiped[1] = 0;
        empty[0] = !dly && wipe(0);
        empty[1] = !rev && wipe(1);
    }
#else
    send_block(0, dmix, dto, (float)n / sr, 0, dg);
    send_block(1, rmix, rto, (float)n / sr, 0, rg);
#endif
    din = dg[0];
    dins = (dg[1] - dg[0]) * k;
    dmix = dg[2];
    dstep = (dg[3] - dg[2]) * k;
    rmix = rg[2];
    rstep = (rg[3] - rg[2]) * k;
    dr.gain_s = drive_gain(dtype, drv0);
    gstep = (drive_gain(dtype, drv) - dr.gain_s) * k;
    dr.tone_c = onepole_c(700.0f * fm_exp2f(4.1f * par[FX_TONE]));
    dr.pre_c = onepole_c(300.0f);
    if (dtype < 0 || dtype >= FX_DRIVE_TYPES)
        dtype = 0;

#ifdef FX_SMK
    if (dtype == 4) {
        fune_crush_set(&cr, drv);
        level *= 1.0f / 0.432f;                /* (no gain of its own: LEVEL at 0.6 is the dry level here too) */
    }
#endif
    lstep = lk_ramp ? (level - lk_level) * k : 0.0f;
    mstep = lk_ramp ? (mmix - lk_mmix) * k : 0.0f;
    {
        float a = level, b = mmix;
        if (lk_ramp) {
            level = lk_level;
            mmix = lk_mmix;
        }
        lk_level = a;
        lk_mmix = b;
        lk_ramp = 0;
    }
    for (i = 0; i < n; i++) {
        float x = in[i], l, r;
        /* DRIVE */
        if (dtype)
            x = drive_sample(x, dtype) * level;
        level += lstep;
        dr.gain_s += gstep;
        if (lc.want != lc.now)
            low_cut_set();
        if (lc.now)
            x = low_cut(x);
        l = r = x;
        /* MOD */
#ifdef FX_SMK
        if (mtype == 2) {
            if (mmix > 0.0f) {                 /* PHASER */
                if (!(i & 31u)) {              /* (the sweep in steps of 0.7 ms) */
                    float oct = 0.2f + 1.35f * par[FX_MOD_DEPTH];
                    fune_phaser_set(&phs[0], oct * fm_sin_turns(md.ph), 3.14159265f / sr);
                    fune_phaser_set(&phs[1], oct * fm_sin_turns(md.ph + 0.25f), 3.14159265f / sr);
                    md.ph += 32.0f * inc;
                    if (md.ph >= 1.0f)
                        md.ph -= 1.0f;
                }
                l = x + mmix * (fune_phaser(&phs[0], x) - x);
                r = x + mmix * (fune_phaser(&phs[1], x) - x);
            }
        } else
#endif
        if (mmix > 0.0f) {
            float s = fm_sin_turns(md.ph), c = fm_sin_turns(md.ph + 0.25f);
            float wl = mod_read(mod_buf[0], base + depth * (0.5f + 0.5f * s));
            float wr = mod_read(mod_buf[1], base + depth * (0.5f + 0.5f * c));
            mod_buf[0][md.w] = flush(x + mfb * wl);
            mod_buf[1][md.w] = flush(x + mfb * wr);
            md.w = (md.w + 1u) & (MOD_N - 1u);
            md.ph += inc;
            if (md.ph >= 1.0f)
                md.ph -= 1.0f;
            l = x + mmix * (wl - x * (mtype ? 0.0f : 0.5f));
            r = x + mmix * (wr - x * (mtype ? 0.0f : 0.5f));
        }
        mmix += mstep;
        /* DELAY: ping-pong; the left line feeds the right and back; the input enters on the left */
        if (dly) {
            float a, b, mono = 0.5f * (l + r) * din;
            din += dins;
#ifdef FX_SMK
            delay_half(mono, target, fb, dlp, dhp, &a, &b);
#else
            dl.len += (target - dl.len) * 0.0004f;          /* turning TIME glides, like tape */
            a = dly_read(dly_buf[0], dl.len);
            b = dly_read(dly_buf[1], dl.len);
            /* the loop's tone: darker every pass, no mud */
            dl.lp[0] += dlp * (b - dl.lp[0]);
            dl.hp[0] += dhp * (dl.lp[0] - dl.hp[0]);
            dl.lp[1] += dlp * (a - dl.lp[1]);
            dl.hp[1] += dhp * (dl.lp[1] - dl.hp[1]);
            dly_buf[0][dl.w] = to16(mono + fb * (dl.lp[0] - dl.hp[0]));
            dly_buf[1][dl.w] = to16(fb * (dl.lp[1] - dl.hp[1]));
            if (++dl.w >= DLY_N)
                dl.w = 0;
#endif
            l += dmix * a;
            r += dmix * b;
            dmix += dstep;
        }
#ifndef FX_SMK
        /* REVERB */
        if (rev && rv_ok) {
            float t, xl, xr, ex, yl = 0.0f, yr = 0.0f;
            rput(R_PRE, 0.5f * (l + r));
            t = rtap(R_PRE, pre + 1u);
            rv.lp_l += rv.bw * (t - rv.lp_l);          /* bandwidth */
            t = rv.lp_l;
            t = rap(R_IN1, t, 0.75f);
            t = rap(R_IN2, t, 0.75f);
            t = rap(R_IN3, t, 0.625f);
            t = rap(R_IN4, t, 0.625f);
            ex = (float)EXC * 0.5f * (1.0f + fm_sin_turns(rv.ph));
            rv.ph += 1.0f / sr;                        /* 1 Hz */
            if (rv.ph >= 1.0f)
                rv.ph -= 1.0f;
            /* left half of the tank */
            xl = rap_mod(R_AP1L, t + decay * rv.fb_r, -0.70f, (float)RS(672) + ex);
            rput(R_D1L, xl);
            xl = rtap(R_D1L, r_len[R_D1L]);
            rv.lp_r += damp * (xl - rv.lp_r);          /* damping */
            xl = flush(rv.lp_r) * decay;
            xl = rap(R_AP2L, xl, 0.50f);
            rput(R_D2L, xl);
            /* right half */
            xr = rap_mod(R_AP1R, t + decay * rv.fb_l, -0.70f, (float)RS(908) + ((float)EXC - ex));
            rput(R_D1R, xr);
            xr = rtap(R_D1R, r_len[R_D1R]);
            rv.damp_c += damp * (xr - rv.damp_c);
            xr = flush(rv.damp_c) * decay;
            xr = rap(R_AP2R, xr, 0.50f);
            rput(R_D2R, xr);
            rv.fb_l = rtap(R_D2L, r_len[R_D2L]);
            rv.fb_r = rtap(R_D2R, r_len[R_D2R]);
            /* the output taps (Dattorro's table) */
            yl = rtap(R_D1R, RS(266)) + rtap(R_D1R, RS(2974)) - rtap(R_AP2R, RS(1913)) + rtap(R_D2R, RS(1996))
                 - rtap(R_D1L, RS(1990)) - rtap(R_AP2L, RS(187)) - rtap(R_D2L, RS(1066));
            yr = rtap(R_D1L, RS(353)) + rtap(R_D1L, RS(3627)) - rtap(R_AP2L, RS(1228)) + rtap(R_D2L, RS(2673))
                 - rtap(R_D1R, RS(2111)) - rtap(R_AP2R, RS(335)) - rtap(R_D2R, RS(121));
            l += rmix * 0.5f * yl;
            r += rmix * 0.5f * yr;
            rmix += rstep;
        }
#endif
        outl[i] = l;
        outr[i] = r;
    }
#ifdef FX_SMK
    if (rev)
        reverb_run(outl, outr, n, rmix, rstep, rg[0], (rg[1] - rg[0]) * k);
#endif
}
