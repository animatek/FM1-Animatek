/* The riff generator (acid_generate_riff): DENSITY, ACCENTS and SLIDES never touch a note's pitch, less DENSITY only takes notes
 * away, the lines come back on themselves, and none is a classic of classics.h. From atek303/:
 *   python3 tools/riff_corpus.py --lines > /tmp/riff_lines.h
 *   cc -O1 -Iapp/dsp -Ibase/include -I/tmp tests/pattern_riff.c app/dsp/acid_pattern.c -o /tmp/riff -lm && /tmp/riff */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "acid_pattern.h"
#include "riff_lines.h"
static int semi(const acid_grid_t *g, int s, int sc) { return acid_semi_of(g->deg[s], g->oct[s], sc); }
int main(void)
{
    uint32_t k;
    int bad = 0, copies = 0, back = 0, total = 0, notes = 0, few = 0, sc, i, s, l, D;
    static acid_grid_t full, g;
    for (k = 1; k <= 8000; k++) {
        acid_params_t p;
        acid_pattern_t a;
        int on = 0, same = 0;
        uint32_t seed = k * 2654435761u;
        acid_params_default(&p);
        sc = p.scale = (int)(k % ACID_SCALES_LEN);
        p.density = 1.0f;
        p.range = 0.8f;
        acid_generate_riff(&a, &p, seed, 7);
        acid_render(&a, &full);
        for (D = 0; D <= 10; D++) {
            p.density = 0.05f + 0.095f * (float)D;
            p.accent = 0.1f * (float)D;
            p.slide = 1.0f - p.accent;
            acid_generate_riff(&a, &p, seed, 7);
            acid_render(&a, &g);
            for (s = 0; s < 64; s++)
                if (g.gate[s] && !g.tie[s] && (!full.gate[s] || semi(&g, s, sc) != semi(&full, s, sc)))
                    bad++;
        }
        for (s = 0; s < 16; s++) {
            on += full.gate[s] != 0;
            same += full.gate[s] == full.gate[(s + 8) % 16] && (!full.gate[s] || semi(&full, s, sc) == semi(&full, (s + 8) % 16, sc));
        }
        notes += on;
        few += on < 4;
        back += same >= 10;
        total++;
        for (l = 0; l < NLINES; l++)           /* a whole classic, at any start and any pitch? */
            for (i = 0; i < 16; i++) {
                int d = 0, first = 1, off = 0;
                for (s = 0; s < LINES[l].n; s++) {
                    int c = LINES[l].s[s], x = (i + s) % 16, y = !full.gate[x] ? 99 : full.tie[x] ? 98 : semi(&full, x, sc);
                    if (c < 90 && y < 90 && first)
                        off = c - y, first = 0;
                    d += c >= 90 || y >= 90 ? c != y : c - y != off;
                }
                if (!d && LINES[l].n >= 16) {
                    copies++;
                    printf("copia de %s, semilla %u\n", LINES[l].name, seed);
                }
            }
    }
    printf("%d semillas: %d notas cambiadas, %d copias, %d%% vuelven, %.1f pasos de 16, %d con menos de 4\n", total, bad, copies, back * 100 / total, (double)notes / total, few);
    return bad || copies;
}
