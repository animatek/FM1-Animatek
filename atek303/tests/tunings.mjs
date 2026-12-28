// SPDX-License-Identifier: GPL-3.0-or-later
// El lector de escalas del editor web (editor/index.html, entre las marcas <tunings>): node tests/tunings.mjs
// Con --script escribe app/tests/smk37_tune.txt, la prueba del firmware con lo que el editor enviaría.
import { readFileSync, writeFileSync } from 'node:fs';
import assert from 'node:assert/strict';
const here = new URL('.', import.meta.url), html = readFileSync(new URL('../editor/index.html', here), 'utf8');
const code = html.slice(html.indexOf('// <tunings>'), html.indexOf('// </tunings>'));
const pack = html.slice(html.indexOf('function pack7'), html.indexOf('const b64 ='));
export const T = new Function(`${pack}${code}; return { parseScl, parseKbm, parseTun, sclKeys, kbmKeys, fold, cleanName, tuneRecord, recordKeys, tunText, nearOctave, pack7, unpack7 };`)();
const near = (a, b, e = 0.01) => assert.ok(Math.abs(a - b) < e, `${a} != ${b}`);
const edo = (n) => T.parseScl(`! x.scl\n!\n${n} equal\n ${n}\n!\n${Array.from({ length: n }, (_, i) => (1200 * (i + 1) / n).toFixed(6)).join('\n')}\n`);

const just = T.parseScl('! just.scl\r\n!\r\nFive-limit major\r\n 7\r\n!\r\n 9/8\r\n 5/4 a third\r\n 4/3\r\n 3/2\r\n 5/3\r\n 15/8\r\n 2\r\n');
assert.equal(just.name, 'Five-limit major');
near(just.cents[1], 386.3137); near(just.cents[6], 1200);
for (const layout of ['keys', 'near']) T.sclKeys(edo(12).cents, layout, 0).forEach((c, k) => near(c, 100 * k));
let k = T.sclKeys(edo(7).cents, 'keys', 0);
near(k[60], 6000); near(k[67], 7200); near(k[53], 4800);
k = T.sclKeys(just.cents, 'near', 9);            // desde La: la tecla 57 es su 1/1
near(k[57], 5700); near(k[61], 5700 + 386.3137); near(k[69], 6900); near(k[64], 5700 + 701.955);
const bp = T.parseScl('Bohlen-Pierce\n13\n' + Array.from({ length: 13 }, (_, i) => (1901.955 * (i + 1) / 13).toFixed(5)).join('\n'));
near(T.sclKeys(bp.cents, 'keys', 0)[73], 6000 + 1901.955);    // la que no repite a la octava
T.sclKeys(bp.cents, 'near', 0).forEach((c, i) => assert.ok(Math.abs(c - 100 * i) <= 73.2, `tecla ${i}`));
const kbm = '! x.kbm\n12\n0\n127\n60\n69\n440.0\n12\n' + [...Array(12).keys()].join('\n');
T.kbmKeys(edo(12).cents, T.parseKbm(kbm)).forEach((c, i) => near(c, 100 * i));
const white = T.parseKbm('12\n0\n127\n60\n69\n440.0\n7\n0\nx\n1\nx\n2\n3\nx\n4\nx\n5\nx\n6');
k = T.kbmKeys(just.cents, white);
near(k[69], 6900); near(k[60], 6900 - 884.3587); near(k[61], k[60]); near(k[72] - k[60], 1200);
near(T.kbmKeys(edo(7).cents, T.parseKbm('0\n0\n127\n60\n60\n261.6255653\n0'))[67], 7200);
k = T.parseTun('[Tuning]\nnote 0=0\nnote 1=150\n[Exact Tuning]\nbasefreq=16.3515978313\nnote 0=0.0\nnote 1=150.5\n').keys;
near(k[0], 1200, 0.1); near(k[1], 1350.5, 0.1); near(k[2], 200);
k = T.parseTun('[Tuning]\n' + Array.from({ length: 128 }, (_, i) => `note ${i}=${i < 25 ? 13812 : 100 * i + 2400}`).join('\n')).keys;
near(k[0], 0); near(k[24], 2400); near(k[60], 8400); assert.equal(T.nearOctave(k), -2);   // las que faltan, su semitono
assert.throws(() => T.parseScl('x\n128\n' + Array.from({ length: 128 }, (_, i) => (100 * (i + 1)).toFixed(3)).join('\n')), /\.tun/);
assert.equal(T.fold(-50), 1150); assert.ok(T.fold(17500) <= 13107);
near(T.fold(17500) % 1200, 17500 % 1200);
const rec = T.tuneRecord('SIETE', T.sclKeys(edo(7).cents, 'keys', 0));
assert.equal(rec.length, 272); assert.ok(rec.every((x) => Number.isInteger(x) && x >= 0 && x < 256));
assert.deepEqual(T.unpack7(T.pack7(rec)), rec);
const again = T.parseTun(T.tunText('SIETE', T.recordKeys(rec)));
assert.equal(again.name, 'SIETE'); assert.deepEqual(T.tuneRecord('SIETE', again.keys), rec);
assert.equal(T.cleanName('  afx_002 (Árabe).x '), 'AFX 002 RABE X');
for (const bad of ['', 'x\n3\n100.0\n200.0', 'x\n1\nhola', 'x\n0\n', 'x\n1\n1/0', 'x\n1\n0/1', 'x\n2\n100.0\n-5.0']) assert.throws(() => T.parseScl(bad), Error, bad);
for (const bad of ['', '12\n0\n127', '12\n0\n127\n60\n69\n0\n12']) assert.throws(() => T.parseKbm(bad), Error, bad);
assert.throws(() => T.parseTun('hola'));

if (process.argv.includes('--script')) {
  const hex = (a) => a.map((x) => x.toString(16).toUpperCase().padStart(2, '0')).join(' ');
  const f = (...b) => `F0 7D 41 54 ${hex(b)} F7`, put = (s, r, p) => f(32, s, p, 272 & 127, 272 >> 7, ...T.pack7(r.slice(p * 240, (p + 1) * 240)));
  const get = (s, r, p) => f(31, s, p, 272 & 127, 272 >> 7, ...T.pack7(r.slice(p * 240, (p + 1) * 240)));
  const rec2 = T.tuneRecord('JUSTA', T.sclKeys(just.cents, 'near', 0));
  const names = (o) => [30, 8, ...Array.from({ length: 8 }, (_, i) => o[i] ? [1, ...[...o[i]].map((c) => c.charCodeAt(0)), 0] : [0, 0]).flat()];
  const L = ['# Las afinaciones del dueño (placa smk37): las manda el editor web, quedan en USER 1..8. Generada por tests/tunings.mjs --script',
    '#   app/build/host/atek303-smk37_host app/tests/smk37_tune.txt app/build/host', 'wait 1700'];
  const ask = (q, a) => L.push('sysex_out', `sysex ${q}`, 'wait 120', ...(a ? [`expect_sysex ${a}`] : []));
  ask(f(30), f(...names({})));
  ask(f(34, 2), f(34, 2, 3));                                   // vacío: no se puede usar ni borrar
  ask(f(33, 2), f(33, 2, 3));
  L.push('# una parte suelta o de otro hueco no entra');
  ask(put(2, rec, 1), f(32, 2, 1, 1));
  ask(put(2, rec, 0), f(32, 2, 0, 0));
  ask(put(3, rec, 1), f(32, 3, 1, 1));
  ask(put(2, rec, 1), f(32, 2, 1, 1));
  L.push('# entera, y leída de vuelta');
  for (const [s, r] of [[2, rec], [7, rec2]]) for (const p of [0, 1]) ask(put(s, r, p), f(32, s, p, 0));
  ask(f(30), f(...names({ 2: 'SIETE', 7: 'JUSTA' })));
  for (const [s, r] of [[2, rec], [7, rec2]]) for (const p of [0, 1]) ask(get(s, r, p).replace(/(41 54 1F \w\w \w\w).*/, '$1 F7'), get(s, r, p));
  L.push('# sin nombre no entra');
  const bad = [...rec]; bad[0] = 0;
  ask(put(0, bad, 0), f(32, 0, 0, 0)); ask(put(0, bad, 1), f(32, 0, 1, 4));
  L.push('# USE: la escala es esa; siete teclas, una octava');
  ask(f(34, 2), f(34, 2, 0));
  const key = (n, c) => L.push(`key37 ${n} down 100`, 'wait 60', `expect cents ${c}`, `key37 ${n} up`, 'wait 60');
  const off = (r, n) => Math.round((r[16 + 2 * n] | (r[17 + 2 * n] << 8)) / 5 - 100 * n);   // (el simulador da el entero más cercano)
  L.push('wait 200', 'expect scale 48', 'tap SEL', 'wait 60', 'shot smk37_tune.png');
  key(24, off(rec, 60)); key(31, off(rec, 67));
  L.push('key37 31 down 100', 'wait 60', 'shot smk37_tune_key.png', 'key37 31 up', 'wait 60');
  L.push('# se guarda: tras apagar sigue ahí, y otra escritura no toca a las demás', 'reboot', 'wait 1700');
  ask(f(30), f(...names({ 2: 'SIETE', 7: 'JUSTA' })));
  ask(f(34, 7), f(34, 7, 0));
  L.push('wait 200', 'expect scale 53');
  key(28, off(rec2, 64));
  L.push('# borrada: esa escala es la cromática');
  ask(f(33, 7), f(33, 7, 0));
  key(28, 0);
  ask(f(30), f(...names({ 2: 'SIETE' })));
  ask(get(2, rec, 1).replace(/(41 54 1F \w\w \w\w).*/, '$1 F7'), get(2, rec, 1));
  writeFileSync(new URL('../app/tests/smk37_tune.txt', here), L.join('\n') + '\n');
}
console.log('tunings: ok');
