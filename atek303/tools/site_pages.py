#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""ATEK303's pages for GitHub Pages (the gh-pages branch, checked out in SITE): fm1-base's installer and backup pages
for a release, with the same bar on top as the rest of the site.

    python3 tools/site_pages.py SITE 1.7          (after ./build.sh --release 1.7, the same with FM1B_BOARD=smk37
                                                   FM1B_MODEL=pro, and ./build.sh --web)

It runs fm1-base's tools/make_site.py on app/ and the release package, and from what it makes takes into
SITE/atek303/:
  install/    the web installer (Chrome or Edge, Web MIDI): the package, back to the stock firmware, the crash report
  install-smk37/   the same for the SMK-37 Pro's package (smk_installer). Each writes its own model only (one_model)
  cheatsheet/, cheatsheet-smk37/   a sheet for each device
  backup/     backup and restore of the presets in the browser (fm1.toml backup = true)
  firmware/   the package the installer writes (atek303-X.Y.fwsc)
  play/       the browser version (app/build/emu)
  editor/     the web editor (editor/index.html): the FM-1's sound, steps and presets over Web MIDI
and puts the bar (Try it, Install, Backup, Cheat sheet, Source) on those pages and the cheat sheet, fm1-base's three in
Animatek's colours; and writes the front page (SITE/index.html), a hero with the cover. m-bootloader's
option on the installer is left out: its own author warns about it on FM-1s with the newer flash (0xB36014). On Linux
the installer writes the classic way (the fast one loses the USB there)."""
import json
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path
from urllib.parse import urlencode

HERE = Path(__file__).resolve().parents[1]           # atek303/
site, version = Path(sys.argv[1]).resolve(), sys.argv[2]
out = site / "atek303"
pkg = HERE / "app" / "build" / f"atek303-{version}.fwsc"
smk = HERE / "app" / "build" / f"atek303-smk37-{version}.fwsc"
SMK_PKG = f"atek303-{version}-smk37-pro.fwsc"        # (as the release names it)
SMK_MODEL = "SMK-37 Pro"
# the SMK-37 Pro in the browser: Joakim Eriksson's fm1-emu runs our own package, from our site, unchanged. At 240 MHz:
# at 120 it has no time for the ATEK303 and the sound breaks up
SMK_PLAY = "https://joakimeriksson.github.io/fm1-emu/smk37/?" + urlencode({
    "package": f"https://animatek.github.io/FM1-Animatek/atek303/firmware/{SMK_PKG}", "name": f"ATEK303 {version}", "mhz": 240})
for f in (pkg, smk):
    if not f.exists():
        sys.exit(f"no {f}: ./build.sh --release {version} first (the SMK-37's with FM1B_BOARD=smk37 FM1B_MODEL=pro)")

PAGES = [("play", "Try it"), ("editor", "Editor"), ("install", "Install"), ("backup", "Backup"), ("mirror", "Screen"), ("cheatsheet", "Cheat sheet")]
# the bar, on every page; on fm1-base's three (play, install, backup) Animatek's colours over their own (their variables,
# the light and the dark ones alike: the site is dark, slate and blue), the bar full width at the very top (no gap above it)
# and the emulator's own title gone (the bar says it)
BAR_CSS = """@import url('https://fonts.googleapis.com/css2?family=Barlow+Semi+Condensed:wght@600;700&display=swap');
#atek-bar{background:#16181C;border-bottom:1px solid #2a2e35;font:600 15px/1 "Barlow Semi Condensed",system-ui,sans-serif;
 letter-spacing:.02em;display:flex;flex-wrap:wrap;align-items:center;gap:4px 20px;padding:14px max(16px,calc(50vw - 520px));
 position:sticky;top:0;z-index:50;box-sizing:border-box}
#atek-bar a{color:#9aa2b5;text-decoration:none;padding:4px 0}
#atek-bar a:hover,#atek-bar a.on{color:#5DB7FF}
#atek-bar .home{color:#fff;font-weight:700;font-size:17px;margin-right:8px}
#atek-bar .home b{color:#2C7FFF;font-weight:700}
#atek-bar .src{margin-left:auto}
@media (max-width:560px){#atek-bar{gap:4px 14px}#atek-bar .src{display:none}}
@media print{#atek-bar{display:none}}"""
THEME_CSS = """:root,:root[data-theme],:root:not([data-theme="light"]){--bg:#0f1114!important;--ground:#0f1114!important;
 --fg:#e8ecf3!important;--ink:#e8ecf3!important;--dim:#9aa2b5!important;--muted:#9aa2b5!important;--rule:#2a2e35!important;
 --card:#181b20!important;--accent:#2C7FFF!important;--accent-ink:#5DB7FF!important;--on-accent:#fff!important;
 --teal:#5DB7FF!important;--bad:#ff6b6b!important;--focus:#5DB7FF!important;color-scheme:dark!important}
html{background:#0f1114}
body{padding-top:0!important;overflow-x:hidden}
body>#atek-bar{margin:0 calc(50% - 50vw) 28px;width:100vw}
body>header{display:none!important}
a{color:#5DB7FF}
.start button{background:#2C7FFF!important;color:#fff!important}
.held .btnface,.held .keyface{stroke:#FD9A00!important}
.latched .btnface,.latched .keyface{stroke:#5DB7FF!important}
#mbootopt{display:none!important}"""


def style(theme):
    return f'<style id="atek-bar-css">\n{BAR_CSS}\n{THEME_CSS if theme else ""}\n</style>'


def bar(here, up="../"):
    links = "".join(f'<a href="{up}{p}/"{" class=\"on\"" if p == here else ""}>{t}</a>' for p, t in PAGES)
    return (f'<nav id="atek-bar"><a class="home" href="{up}../">ATEK<b>303</b></a>{links}'
            f'<a class="src" href="https://github.com/animatek/FM1-Animatek">Source</a></nav>')


# the fast install loses the USB on Linux (here, from Chrome as from fm1_install.py: "USB LOST" at 2 %): the classic one
# there, and anywhere with ?classic
CLASSIC_OLD = "const up = new Updater(midi, lg);"
CLASSIC_NEW = ("const up = new Updater(midi, lg); if ((/Linux/.test(navigator.userAgent) && !/Android/.test(navigator.userAgent))"
               " || /[?&]classic/.test(location.search)) up.classic = true;")


def classic_on_linux(page):
    html = page.read_text(encoding="utf-8")
    if CLASSIC_NEW not in html:
        if html.count(CLASSIC_OLD) != 1:
            sys.exit(f"{page}: the installer's Updater is not where it was (fm1-base changed): check CLASSIC_OLD")
        page.write_text(html.replace(CLASSIC_OLD, CLASSIC_NEW), encoding="utf-8")


# an installer writes the model of its package and no other. fm1-base's checks the model of a firmware that runs, but not
# that of a device waiting in update mode (Updater.resume), and it would write an FM-1's image on an SMK-37 there, over
# its calibration. Here a device of another model is never found (find is what install, resume and waitFor go through),
# and what was there is told
MODEL_PATCH = [
    ("if (id && (!filter || filter(id))) return { link, id, name: input.name };",
     "const hw = id ? (id.model === \"ota-FM1C\" ? \"FM-1\" : id.model.replace(/^ota-/i, \"\")) : \"\";\n"
     "      if (id && this.model && hw !== this.model) { this.other = id.text; link.close(); continue; }\n"
     "      if (id && (!filter || filter(id))) return { link, id, name: input.name };"),
    ("    const dev = await this.findAny((id) => !IS_OTA(id));\n    if (!dev) throw",
     "    this.other = \"\";\n    const dev = await this.findAny((id) => !IS_OTA(id));\n"
     "    if (!dev && this.other) throw fail(\"model\", `the device is ${this.other}, the package is for ${product}`, ` (${this.other})`);\n"
     "    if (!dev) throw"),
    (CLASSIC_OLD, CLASSIC_OLD + " up.model = meta.product.split(\"_\")[0];"),
]


def patch(page, pairs):
    html = page.read_text(encoding="utf-8")
    for a, b in pairs:
        if html.count(a) != 1:
            sys.exit(f"{page}: {html.count(a)} times, not once (fm1-base changed): {a[:90]}")
        html = html.replace(a, b)
    page.write_text(html, encoding="utf-8")


def one_model(page):
    patch(page, MODEL_PATCH)


# the other device's installer, over the page's title
def devices(page, here, what="install", before="<main>", smk_url=""):
    a = [("FM-1", f"../{what}/"), (SMK_MODEL, smk_url or f"../{what}-smk37/")]
    links = "".join(f'<a href="{u}"{" class=\"on\" aria-current=\"page\"" if n == here else ""}>{n}</a>' for n, u in a)
    css = ("<style>.atek-dev{display:flex;gap:8px;margin:0 0 20px}.atek-dev a{padding:10px 18px;border:1.5px solid #2a2e35;"
           "border-radius:999px;color:#9aa2b5;text-decoration:none;font-weight:600}"
           ".atek-dev a.on{background:#2C7FFF;border-color:#2C7FFF;color:#fff}"
           "body>.atek-dev{justify-content:center;margin:18px 0;font-size:16px}@media print{.atek-dev{display:none}}</style>")
    patch(page, [(before, f'{before if before == "<main>" else ""}\n  <nav class="atek-dev" aria-label="Your device">{links}</nav>{"" if before == "<main>" else before}'), ("</head>", css + "\n</head>")])


# the SMK-37 Pro's installer, from the FM-1's page: its package, its words, its ports' names; without what is the FM-1's
# alone (M-VAVE's FM-1 file, m-bootloader)
def smk_installer(page, product):
    html = page.read_text(encoding="utf-8")
    a = html.index("const meta = ") + len("const meta = ")
    b = html.index(";\n", a)
    meta = json.loads(html[a:b])
    meta.update(product=product, pkg="../firmware/" + SMK_PKG, boot=None)
    html = html[:a] + json.dumps(meta) + html[b:]
    a, b = html.index("const TEXT = {"), html.index("let lang = ")
    head = html[:html.index("<script")]
    html = html[:a] + html[a:b].replace("FM-1", SMK_MODEL) + html[b:]
    html = html.replace(head, head.replace("FM-1", SMK_MODEL), 1)
    page.write_text(html, encoding="utf-8")
    text = page.read_text(encoding="utf-8")
    en = text.index("  en: {")
    def words(key, new):
        nonlocal text
        m = re.compile(r'(?<=\s)' + key + r': "(?:[^"\\]|\\.)*"').search(text, en)
        if not m:
            sys.exit(f"{page}: no text {key} (fm1-base changed)")
        text = text[:m.start()] + f"{key}: {json.dumps(new, ensure_ascii=False)}" + text[m.end():]
    words("direct", "For the SMK-37 Pro only. Not for the SMK-37 Elite or the MKE-P37: this page does not write them.")
    words("back", "To go back to the official firmware, use M-VAVE's own updater, M-UPGRADE (Downloads → PC Software → M-UPGRADE).")
    words("brick", "Before your first install, copy the keyboard's whole memory with M-Flasher (Linux, macOS, Windows). "
                   "It holds the calibration of your own keyboard, which no download can give you back:")
    words("bricklink", "github.com/jvitkauskas/m-flasher")
    words("confirmbak", "Installing can lose what ATEK303 has saved. Save your banks in the web editor, under PRESETS.")
    words("backuplink", "Open the editor")
    words("foreign", "The SMK-37 Pro is in the middle of an update of M-VAVE's own firmware, so nothing was written. Finish it with M-VAVE's updater, M-UPGRADE, and come back. The SMK-37 Pro reports: ")
    text = text.replace("https://github.com/hugelton/felucca-bsp/tree/main/tools", "https://github.com/jvitkauskas/m-flasher")
    text = text.replace('class="baklink" href="../backup/"', 'class="baklink" href="../editor/"')
    text = text.replace('const PORT_NAMES = [', 'const PORT_NAMES = ["smk", ', 1)
    text = text.replace("</head>", '<style>[data-t="stockh"],[data-t="stockwhy"],ol.small,#stockgo,#lang{display:none!important}</style>\n</head>', 1)
    # an update of M-VAVE's own left halfway on an SMK-37 Pro is not ours to finish either (IS_MVAVE_LOADER)
    old = "/^ota-FM-1_0\\d\\d$/i.test(id.text)"
    if text.count(old) != 1:
        sys.exit(f"{page}: IS_MVAVE_LOADER is not where it was (fm1-base changed)")
    text = text.replace(old, "/^ota-SMK-37 Pro_0\\d\\d$/i.test(id.text)")
    page.write_text(text, encoding="utf-8")


def product_of(raw):                                  # (tools/make_site.py's: a byte after each of the first 20 blocks)
    sys.path.insert(0, str(HERE / "base" / "tools"))
    import make_site
    return make_site.product_of(raw)


def put_bar(page, here, theme=True):
    html = page.read_text(encoding="utf-8")
    if 'id="atek-bar"' in html:                     # (again on a page that has it: the bar as it is now)
        a = html.index('<style id="atek-bar-css">')
        html = html[:a] + html[html.index("</style>", a) + 8:]
        a = html.index('<nav id="atek-bar">')
        html = html[:a] + html[html.index("</nav>", a) + 6:]
    html = html.replace("</head>", style(theme) + "\n</head>", 1)
    i = html.index("<body")
    j = html.index(">", i) + 1
    page.write_text(html[:j] + bar(here) + html[j:], encoding="utf-8")


# the front page: a hero, the cover on the left (it carries the name), what it is and the ways in on the right
FRONT = """<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>ATEK303 for M-VAVE FM-1 and SMK-37 Pro · Animatek</title>
<meta name="description" content="ATEK303, an acid firmware for the M-VAVE FM-1 and SMK-37 Pro by Animatek: play it in your browser, install it from the browser, back up your presets, read the cheat sheet.">
<meta property="og:image" content="https://animatek.github.io/FM1-Animatek/atek303/art/cover-1024.jpg">
<link rel="icon" href="atek303/art/splash-smiley.png">
<style>
@import url('https://fonts.googleapis.com/css2?family=Inter:wght@400;600;800&display=swap');
{css}
:root{color-scheme:dark}
html,body{background:#0f1114}
body{margin:0;min-height:100vh;color:#e8ecf3;font-family:Inter,system-ui,sans-serif;display:flex;flex-direction:column}
.hero{flex:1;display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1fr);gap:56px;align-items:center;
 max-width:1040px;width:100%;margin:0 auto;padding:56px 24px;box-sizing:border-box;
 background:radial-gradient(ellipse 60% 55% at 28% 50%,rgba(44,127,255,.14),transparent 70%)}
.hero img{width:100%;height:auto;border-radius:18px;box-shadow:0 24px 70px rgba(0,0,0,.65)}
.kicker{color:#5DB7FF;font-weight:600;font-size:14px;letter-spacing:.14em;text-transform:uppercase;margin:0 0 14px}
.lead{font-size:clamp(20px,2.3vw,26px);line-height:1.35;font-weight:600;margin:0 0 14px}
.sub{color:#9aa2b5;font-size:16px;line-height:1.6;margin:0 0 28px}
.btns{display:flex;flex-wrap:wrap;gap:12px}
a.btn{display:inline-flex;align-items:center;min-height:46px;padding:0 22px;border-radius:999px;font-weight:600;
 text-decoration:none;font-size:15px;box-sizing:border-box}
a.pri{background:#2C7FFF;color:#fff}
a.pri:hover{background:#4a92ff}
a.sec{border:1.5px solid #2a2e35;color:#e8ecf3}
a.sec:hover{border-color:#5DB7FF;color:#5DB7FF}
.ver{margin:22px 0 0;color:#6f7787;font-size:13px}
.ver b{color:#FD9A00;font-weight:600}
.ver a{color:#9aa2b5}
footer{color:#6f7787;font-size:13px;line-height:1.6;text-align:center;padding:24px 16px 36px;border-top:1px solid #1d2026}
footer a{color:#9aa2b5}
@media (max-width:760px){.hero{grid-template-columns:1fr;gap:32px;padding:28px 16px}
 .hero img{max-width:440px;margin:0 auto;display:block}}
</style>
</head>
<body>
{bar}
<main class="hero">
  <img src="atek303/art/cover.jpg" width="1024" height="1024" alt="ATEK303 by Animatek">
  <div>
    <p class="kicker">Firmware for the M-VAVE FM-1 and SMK-37 Pro</p>
    <p class="lead">An acid machine: the ATEK303 voice from VCV Rack with its own pattern generator. Press PLAY and a line plays.</p>
    <p class="sub">14 oscillators and two sound models, a step sequencer with step locks, EUCLID and TURING, 46 scales, two LFOs, drive, chorus, phaser, a synced delay and a reverb. Two banks of 64 patterns, MIDI in, out and clock. A web editor shows the whole sound, the steps and the presets on the big screen, both ways.</p>
    <div class="btns">
      <a class="btn pri" href="atek303/install/">Install on your FM-1</a>
      <a class="btn pri" href="atek303/install-smk37/">Install on your SMK-37 Pro</a>
      <a class="btn sec" href="atek303/play/">Play the FM-1 in your browser</a>
      <a class="btn sec" href="{smk_play}" target="_blank" rel="noopener">Play the SMK-37 Pro in your browser</a>
      <a class="btn sec" href="atek303/editor/">Edit it from your browser</a>
      <a class="btn sec" href="atek303/backup/">Back up an FM-1's presets</a>
      <a class="btn sec" href="atek303/cheatsheet/">FM-1 cheat sheet</a>
      <a class="btn sec" href="atek303/cheatsheet-smk37/">SMK-37 cheat sheet</a>
    </div>
    <p class="ver">Version <b>{version}</b> · Chrome or Edge to install, over USB · Download the .fwsc: <a href="atek303/firmware/{pkg}">FM-1</a>, <a href="atek303/firmware/{smk}">SMK-37 Pro</a></p>
  </div>
</main>
<footer>The FM-1 in the browser runs the firmware's own code, compiled to WebAssembly (fm1-base's emulator). The SMK-37 Pro runs on <a href="https://github.com/joakimeriksson/fm1-emu">fm1-emu</a>, by Joakim Eriksson.<br>
GPL-3.0 · <a href="https://github.com/animatek/FM1-Animatek">source on GitHub</a> · <a href="https://animatek.net">animatek.net</a> · Not affiliated with M-VAVE or Roland.</footer>
</body>
</html>
"""


with tempfile.TemporaryDirectory() as tmp:
    made = Path(tmp) / "site"
    subprocess.run([sys.executable, str(HERE / "base" / "tools" / "make_site.py"), str(HERE / "app"), str(pkg),
                    version, str(made)], check=True)
    for d in ["install", "backup", "mirror", "fonts"]:       # (fonts/: what the others load as ../fonts/fonts.css)
        shutil.rmtree(out / d, ignore_errors=True)
        shutil.copytree(made / d, out / d)
    (out / "firmware").mkdir(parents=True, exist_ok=True)
    shutil.copy(made / "firmware" / pkg.name, out / "firmware" / pkg.name)
shutil.rmtree(out / "play", ignore_errors=True)
shutil.copytree(HERE / "app" / "build" / "emu", out / "play", ignore=shutil.ignore_patterns("o2", "web", "*.o"))
(out / "editor").mkdir(parents=True, exist_ok=True)
shutil.copy(HERE / "editor" / "index.html", out / "editor" / "index.html")
patch(out / "install" / "index.html", [('<p><a href="../" data-t="manual">', '<p><a href="../../" data-t="manual">')])   # (atek303/ has no page)
one_model(out / "install" / "index.html")          # (before classic_on_linux, which rewrites the same line)
shutil.rmtree(out / "install-smk37", ignore_errors=True)
shutil.copytree(out / "install", out / "install-smk37")
product = product_of(smk.read_bytes())
if not product.startswith(SMK_MODEL + "_") or product.split("_")[1] != product_of(pkg.read_bytes()).split("_")[1]:
    sys.exit(f"{smk}: {product}, not the {SMK_MODEL}'s package of {version}")
shutil.copy(smk, out / "firmware" / SMK_PKG)
smk_installer(out / "install-smk37" / "index.html", product)
devices(out / "install" / "index.html", "FM-1")
devices(out / "install-smk37" / "index.html", SMK_MODEL)
classic_on_linux(out / "install" / "index.html")
classic_on_linux(out / "install-smk37" / "index.html")
(out / "cheatsheet-smk37").mkdir(parents=True, exist_ok=True)
for d in ("cheatsheet", "cheatsheet-smk37"):
    for f in (HERE / d).iterdir():
        shutil.copy(f, out / d / f.name)
for d, n in (("cheatsheet", "FM-1"), ("cheatsheet-smk37", SMK_MODEL)):
    devices(out / d / "index.html", n, "cheatsheet", '<div class="sheet">')
for p in ("install-smk37", "cheatsheet-smk37"):
    put_bar(out / p / "index.html", p[:-6], theme=p != "cheatsheet-smk37")
for p, _ in PAGES:
    put_bar(out / p / "index.html", p, theme=p not in ("cheatsheet", "editor"))   # (the cheat sheet keeps its own look: it
                                                                                   # prints; the editor too: its own colours)
devices(out / "play" / "index.html", "FM-1", "play", "<main>", SMK_PLAY.replace("&", "&amp;"))
(site / "index.html").write_text(FRONT.replace("{css}", BAR_CSS).replace("{bar}", bar("", up="atek303/"))
                                 .replace("{pkg}", pkg.name).replace("{smk}", SMK_PKG).replace("{smk_play}", SMK_PLAY.replace("&", "&amp;")).replace("{version}", version), encoding="utf-8")
print(f"{out}: play/, editor/, install/, backup/, mirror/, firmware/{pkg.name}, cheatsheet/ with the bar")
