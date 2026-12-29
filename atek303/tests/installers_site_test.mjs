// SPDX-License-Identifier: GPL-3.0-or-later
// The site's two installers (tools/site_pages.py) write their own model only: the code inlined in each page, against
// simulated devices on a fake WebMIDI. fm1-base's own takes any device in update mode, and an FM-1's image on an
// SMK-37 would go over its calibration.
//   node tests/installers_site_test.mjs SITE
import fs from "fs";
import os from "os";
import path from "path";

const site = path.join(process.argv[2], "atek303");
let fails = 0;
const check = (ok, msg) => { console.log(`${ok ? "ok  " : "FAIL"} ${msg}`); if (!ok) fails++; };
const HS = [0xF0, 0x00, 0x32, 0x45, 0x00, 0x00, 0x00, 0x40, 0x7F, 0xF7].join();
const UP = [0xF0, 0x22, 0x24, 0x35, 0x7F, 0xF7].join();

async function pageOf(dir) {
  const html = fs.readFileSync(path.join(site, dir, "index.html"), "utf-8");
  const meta = JSON.parse(/const meta = (\{.*?\});\n/.exec(html)[1]);
  const js = [...html.matchAll(/<script[^>]*>([\s\S]*?)<\/script>/g)].map((m) => m[1]).find((s) => s.includes("class Updater"));
  const lib = js.slice(0, js.indexOf("const $ ="));      // the library, before the page's own code
  const f = path.join(fs.mkdtempSync(path.join(os.tmpdir(), "inst-")), "lib.mjs");
  fs.writeFileSync(f, lib + "\nexport { Updater as U, pack7 as p7, logicalImage as li, checkUfw as cu, productOf as po };");
  const line = html.split("\n").find((l) => l.includes("const updater = ")) ;
  return { html, meta, L: await import(f), line };
}
function port(name) {
  const p = { input: { name, state: "disconnected", open: async () => {}, onmidimessage: null, addEventListener() {}, removeEventListener() {} },
    output: { name, state: "disconnected", open: async () => {}, send: (b) => p.rx && p.rx(Array.from(b)) },
    up(rx) { p.rx = rx; p.input.state = p.output.state = "connected"; }, down() { p.rx = null; p.input.state = p.output.state = "disconnected"; } };
  return p;
}
const midi = (ps) => ({ inputs: new Map(ps.map((p, k) => ["i" + k, p.input])), outputs: new Map(ps.map((p, k) => ["o" + k, p.output])) });
// a device: says who it is; on UPGRADE reads a block and the finish address, and goes on as the next identity of its plan
function device(p, pack7, plan) {
  const d = { updates: 0 };
  const tx = (b) => setTimeout(() => p.input.onmidimessage && p.input.onmidimessage({ data: Uint8Array.from(b) }), 1);
  let q = [], wait = null;
  const req = ([a, n]) => {
    wait = a;
    const u = [0, 0x59, 0x30, 8, 0, 0, 0, a & 255, (a >>> 8) & 255, (a >>> 16) & 255, (a >>> 24) & 255, n & 255, n >> 8, 0];
    tx([0xF0, ...pack7([...u, ~u.slice(6).reduce((x, y) => x + y, 0) & 255]), 0xF7]);
  };
  const rx = (b) => {
    const j = b.join(), id = plan[0];
    if (j === HS) tx([0xF0, ...pack7([0, 0x59, 0x11, 0, 0, 0, ...[...id].map((c) => c.charCodeAt(0)), ...new Array(28 - id.length).fill(0)]), 0xF7]);
    else if (j === UP) { d.updates++; q = [[0, 512], [/^ota-/.test(id) ? 0xF0000000 : 0xE0000000, 8]]; req(q.shift()); }
    else if (wait != null) {
      const a = wait; wait = null;
      if (a >= 0xE0000000) { setTimeout(() => { p.down(); plan.shift(); setTimeout(() => p.up(rx), 200); }, 20); return; }
      req(q.shift());
    }
  };
  p.up(rx);
  return d;
}
const run = async (pg, dev, image, fn) => {
  const up = new pg.L.U(midi(dev));
  up.classic = true; up.pause = 0;
  up.model = pg.meta.product.split("_")[0];             // (as the page's updater(): checked below)
  try { return [await fn(up), null]; } catch (e) { return [null, e]; }
};
const fm = await pageOf("install"), smk = await pageOf("install-smk37");
for (const [n, pg, model] of [["FM-1", fm, "FM-1"], ["SMK-37", smk, "SMK-37 Pro"]]) {
  const raw = new Uint8Array(fs.readFileSync(path.join(site, "install", pg.meta.pkg)));
  check(pg.L.po(raw) === pg.meta.product && pg.meta.product.split("_")[0] === model, `${n}: its page serves ${pg.meta.product}`);
  const image = pg.L.li(raw);
  let bad = null; try { pg.L.cu(image); } catch (e) { bad = e; }
  check(!bad, `${n}: the package checks`);
  check(pg.html.includes('up.model = meta.product.split("_")[0]'), `${n}: the page sets its model`);
  const other = model === "FM-1" ? "SMK-37 Pro" : "FM-1";
  const OK = [`${model}_016`, `ota-${model}_900`, pg.meta.product];
  await Promise.all([
    (async () => {
      const p = port(model), d = device(p, pg.L.p7, [...OK]);
      const [got, err] = await run(pg, [p], image, (u) => u.install(image, pg.meta.product, null));
      check(got === pg.meta.product && d.updates === 2, `${n}: installs over ${OK[0]} (${err ? err.message : got})`);
    })(),
    (async () => {
      const p = port(other), d = device(p, pg.L.p7, [`${other}_016`]);
      const [, err] = await run(pg, [p], image, (u) => u.install(image, pg.meta.product, null));
      check(err && !d.updates && (err.code === "model" || n === "FM-1" && err.code === "notfound"), `${n}: nothing sent to a ${other} (${err && err.code})`);
    })(),
    ...[`ota-${other}_900`, "ota-SMK-37 Elite_900", "ota-MKE-P37_900"].map(async (id) => {
      const p = port("FM-1 Update"), d = device(p, pg.L.p7, [id, "x"]);
      const [got] = await run(pg, [p], image, (u) => u.resume(image, null, pg.meta.product));
      check(got === false && !d.updates, `${n}: nothing written to ${id}`);
    }),
    (async () => {
      const p = port(model + " Update"), d = device(p, pg.L.p7, [`ota-${model}_900`, pg.meta.product]);
      const [got, err] = await run(pg, [p], image, (u) => u.resume(image, null, pg.meta.product));
      check(got === true && d.updates === 1, `${n}: finishes its own update (${err ? err.message : got})`);
    })(),
    (async () => {
      const p = port(model + " Update"), d = device(p, pg.L.p7, [`ota-${model}_016`]);
      const [, err] = await run(pg, [p], image, (u) => u.resume(image, null, pg.meta.product));
      check(err && err.code === "foreign" && !d.updates, `${n}: M-VAVE's own update left alone (${err && err.code})`);
    })(),
    // our own name on USB (app.h): found by its name alone, and by a page that knows only fm1-base's usual names
    ...["ATEK303 " + model.replace(" Pro", ""), "ATEK303 FM-1 SMK-37 MIDI 1"].slice(0, n === "FM-1" ? 1 : 2).map(async (name) => {
      const p = port(name), d = device(p, pg.L.p7, [pg.meta.product, `ota-${model}_900`, pg.meta.product]);
      const [got, err] = await run(pg, [p], image, (u) => u.install(image, pg.meta.product, null));
      check(got === pg.meta.product && d.updates === 2, `${n}: installs over itself as "${name}" (${err ? err.message : got})`);
    }),
    (async () => {
      const a = port("FM-1 other"), b = port(model), da = device(a, pg.L.p7, [`${other}_016`]), db = device(b, pg.L.p7, [...OK]);
      const [got] = await run(pg, [a, b], image, (u) => u.install(image, pg.meta.product, null));
      check(got === pg.meta.product && !da.updates && db.updates === 2, `${n}: with both connected, only its own`);
    })(),
  ]);
}
console.log(fails ? `${fails} FAILED` : "all ok");
process.exit(fails ? 1 : 0);
