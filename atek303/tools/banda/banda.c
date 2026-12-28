/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Javier (Animatek) */
/* La franja animada del ATEK303 (el ciclista, la onda de los LFO) dibujada en el ordenador: el mismo app.c, compilado
 * como el simulador, sin sonido ni entrada. El teclado manda de que se dibuja (SysEx 45 y 46, app.c band_tick) y quien
 * enseña la pantalla (obs-animatek/pantalla-smk37) se lo da por la entrada:
 *   'F' y BAND_FIX bytes        lo que cambia poco (band_fix)
 *   'D' y 20 bytes              flags, paso, 2 libres; fase (0..1), pulsos, semicorchea (u32), dentro de ella (0..1)
 *                               -> 240 x ANIM_H pixeles RGB565, el byte alto primero
 *   'V'                         -> 4 bytes: version del dibujo, BAND_FIX, ANIM_Y, ANIM_H
 * Se compila con tools/banda/build.py, con las mismas opciones que el simulador. */
#define _GNU_SOURCE
#include <stdint.h>
static void web_audio(const int32_t *blk, uint32_t n) { (void)blk, (void)n; }
#include "plat_host.c"
static void web_said(const uint8_t *p, uint32_t n) { (void)p, (void)n; }

static void fix(const uint8_t *b)
{
    acid_grid_t *g = &sq.grid;
    int i;
    set.page = b[0] < NPAGES ? b[0] : 0;
    set.steps = b[1];
    theme_apply(b[2]);
    set.octave = (int8_t)b[3];
    sq_xpose = (int8_t)b[4];
    set.locked = b[5];
#if PLAT_SMK37
    set.pattern.rate = b[6];
    set.lfo[0] = b[7];
    set.lfo[1] = b[8];
    set.lfo[2] = b[9];
#endif
    for (i = 0; i < ACID_MAX_STEPS; i++) {
        int v = b[13 + i / 2] >> (i % 2 * 4);
        g->gate[i] = v & 1;
        g->tie[i] = v >> 1 & 1;
        g->accent[i] = v >> 2 & 1;
        g->slide[i] = v >> 3 & 1;
    }
}
int main(void)
{
    uint8_t b[64];
    int c;
    while ((c = getchar()) != EOF) {
        if (c == 'V') {
            const uint8_t v[4] = {1, BAND_FIX, ANIM_Y, ANIM_H};
            fwrite(v, 1, 4, stdout);
        } else if (c == 'F') {
            if (fread(b, 1, BAND_FIX, stdin) != BAND_FIX)
                break;
            fix(b);
            continue;
        } else if (c == 'D') {
            float at;
            if (fread(b, 1, 20, stdin) != 20)
                break;
            sq.running = b[0] >> 1 & 1;
            sq.step = b[1] & 63;
            sq.period = 1.0f;
            memcpy(&sq.step_time, b + 4, 4);
            memcpy(&anim_beats, b + 8, 4);
            memcpy(&at, b + 16, 4);
#if PLAT_SMK37
            memcpy(&lfo_n, b + 12, 4);
            lfo_at = at;
#endif
            draw_band();
            fwrite(fb + 240 * ANIM_Y, 2, 240 * ANIM_H, stdout);
        } else
            break;
        fflush(stdout);
    }
    return 0;
}
