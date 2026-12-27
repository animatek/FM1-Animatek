#!/usr/bin/env python3
"""app/dsp/riff_corpus.h, de las líneas de app/classics.h: cuentas sumadas de todas (ritmo, notas, octavas, acentos), no la
música de ninguna. Uso, desde atek303/: python3 tools/riff_corpus.py
(--lines: las líneas para tests/pattern_riff.c, por la salida)"""
import re
import sys
N = dict(C=0, D=2, E=4, F=5, G=7, A=9, B=11)
src = open('app/classics.h', encoding='utf-8').read()
lines = re.findall(r'\{"[A-Z0-9 ]+",\s*"([^"]+)",\s*(\d+), \d+', src)
if '--lines' in sys.argv:
    print('static const struct { const char *name; int n; signed char s[16]; } LINES[] = {')
    for name, text in re.findall(r'\{"([A-Z0-9 ]+)",\s*"([^"]+)"', src):
        v = [99 if t == '.' else 98 if t == '=' else N[t[0]] + ('#' in t) + 12 * (t.count('+') - t.count('-')) for t in text.split()]
        for h in range(0, max(1, len(v) - 15), 16):
            print('    {"%s", %d, {%s}},' % (name, min(16, len(v) - h), ', '.join(map(str, v[h:h + 16]))))
    print('};\n#define NLINES (int)(sizeof LINES / sizeof LINES[0])')
    sys.exit()
rhy = [[[0.0] * 3 for _ in range(4)] for _ in range(3)]    # [before][place in the beat][rest, note, tie]
pc, tr, oc = [0.0] * 12, [[0.0] * 12 for _ in range(12)], [[0.0] * 3 for _ in range(3)]
size, acc = [0.0] * 5, [[0.0, 0.0] for _ in range(4)]
for text, root in lines:
    st = []
    for t in text.split():
        q = re.fullmatch(r'([A-G])(#?)([+-]*)(a?)(s?)', t)
        st.append(t if t in '.=' else (N[q[1]] + len(q[2]) + 12 * (q[3].count('+') - q[3].count('-')), bool(q[4])))
    notes = [x for x in st if isinstance(x, tuple)]
    count = {p: sum(x[0] % 12 == p for x in notes) for p in {x[0] % 12 for x in notes}}
    low = min(x[0] for x in notes)
    root = int(root)
    if root not in count:                                  # the note it leans on
        root = max(count, key=lambda p: count[p] + 1.5 * (notes[0][0] % 12 == p) + (low % 12 == p))
    w, k = 1 / len(st), len(st)                            # (every line weighs the same)
    kind = [1 if isinstance(x, tuple) else 2 if x == '=' else 0 for x in st]
    for i in range(k):
        rhy[kind[i - 1]][i % 4][kind[i]] += w
    size[min(len(count), 5) - 1] += 1
    rel = [(x[0] - root) for x in notes]
    for i, r in enumerate(rel):
        a, b = rel[i - 1], r
        pc[b % 12] += 1 / len(rel)
        tr[a % 12][b % 12] += 1 / len(rel)
        oc[max(0, min(2, a // 12 + 1))][max(0, min(2, b // 12 + 1))] += 1 / len(rel)
    for i, x in enumerate(st):
        if isinstance(x, tuple):
            acc[i % 4][0] += w * x[1]
            acc[i % 4][1] += w
norm = lambda r, s=1.0: [round(s * (x + 1e-9) / (sum(r) + 1e-9 * len(r)), 3) for x in r]
f = lambda r: '{' + ', '.join(f'{x:.3f}f' for x in r) + '}'
mean = sum(a for a, _ in acc) / sum(b for _, b in acc)
out = f'''/* SPDX-License-Identifier: GPL-3.0-or-later
 * Made by tools/riff_corpus.py from the {len(lines)} lines of app/classics.h: sums over all of them, each weighing the same, not the
 * music of any. Notes count from the root. */
#pragma once
/* what a step is (rest, note, tie), by the one before it and its place in the beat */
static const float RIFF_RHYTHM[3][4][3] = {{
'''
for a in rhy:
    out += '    {' + ', '.join(f(norm([x + 0.02 for x in b])) for b in a) + '},\n'
out += f'''}};
static const float RIFF_NCLASS[5] = {f(norm(size))};   /* how many different notes, octaves apart: 1 .. 5 */
static const float RIFF_NOTE[12] = {f(norm(pc))};
static const float RIFF_NEXT[12][12] = {{               /* the note after a note */
'''
for r in tr:
    out += '    ' + f(norm(r) if sum(r) else [0.0] * 12) + ',\n'
out += '''};
static const float RIFF_OCTAVE[3][3] = {''' + ', '.join(f(norm(r)) for r in oc) + '''};   /* -1, 0, +1 after -1, 0, +1 */
static const float RIFF_ACCENT[4] = ''' + f([round(a / b / mean, 3) for a, b in acc]) + ''';   /* by the place in the beat, 1 the mean */
'''
open('app/dsp/riff_corpus.h', 'w', encoding='utf-8').write(out)
