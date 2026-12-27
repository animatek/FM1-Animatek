/* How alike the lines are that come one after another: the acid generator alone, the riffs of version 6 two in three (the
 * first 1.7) and the two by turns with version 7's characters. From atek303/:
 *   cc -O1 -Iapp/dsp -Ibase/include tests/pattern_variety.c app/dsp/acid_pattern.c -o /tmp/variety -lm && /tmp/variety */
#include <stdio.h>
#include <stdint.h>
#include "acid_pattern.h"
#define N 6000
static int8_t line[N][16];
int main(void)
{
    int how, scale, i, j, s;
    static const char *const NAME[4] = {"solo el de siempre", "v6 dos de tres", "alternos, v7", "solo v7"};
    for (scale = 0; scale < 2; scale++)
        for (how = 0; how < 4; how++) {
            uint32_t e = 12345u, last = 0;
            double notes = 0, kinds = 0, near = 0, alike = 0, var = 0;
            int few = 0, hist[17] = {0};
            for (i = 0; i < N; i++) {
                acid_params_t p;
                acid_pattern_t a;
                acid_grid_t g;
                int v = 5, c, set = 0, on = 0, k = 0, t;
                acid_params_default(&p);
                p.scale = scale;
                p.density = 1.0f, p.range = 0.8f, p.accent = 0.51f, p.slide = 0.44f;
                for (t = 0; t < 40; t++) {
                    e = e * 1664525u + 1013904223u + 777u * (uint32_t)i;
                    v = how == 0 ? 5 : how == 1 ? ((e ^ e >> 13) % 3u ? 6 : 5) : how == 2 ? (i & 1 ? 5 : 7) : 7;
                    c = acid_riff_character(e) + 1;
                    if (v != 7 || (c != (int)(last & 15) && c != (int)(last >> 4 & 15) && c != (int)(last >> 8 & 15) && c != (int)(last >> 12 & 15)))
                        break;
                }
                if (v == 7)
                    last = last << 4 | (uint32_t)c;
                if (v == 5)
                    acid_generate(&a, &p, e);
                else
                    acid_generate_riff(&a, &p, e, v);
                acid_render(&a, &g);
                for (s = 0; s < 16; s++) {
                    int m = acid_semi_of(g.deg[s], g.oct[s], scale);
                    line[i][s] = (int8_t)(!g.gate[s] ? 99 : g.tie[s] ? 98 : m);
                    if (line[i][s] < 90)
                        on++, set |= 1 << ((m + 120) % 12);
                }
                for (; set; set &= set - 1)
                    k++;
                notes += on, kinds += k, few += k <= 2, hist[on]++;
                {
                    double worst = 0;
                    for (j = i > 4 ? i - 4 : 0; j < i; j++) {
                        int same = 0;
                        for (s = 0; s < 16; s++)
                            same += line[i][s] == line[j][s];
                        worst = same > worst ? same : worst;
                        if (j == i - 1)
                            near += same;
                    }
                    alike += worst >= 8;
                }
            }
            notes /= N;
            for (s = 0; s <= 16; s++)
                var += hist[s] * (s - notes) * (s - notes);
            printf("escala %d %-20s notas %.1f (+-%.1f)  distintas %.2f  con 1 o 2: %2d%%  iguales a la anterior %.1f/16  parecida a una de las 4 ultimas %2.0f%%\n",
                   scale, NAME[how], notes, __builtin_sqrt(var / N), kinds / N, few * 100 / N, near / N, alike * 100 / N);
        }
    return 0;
}
