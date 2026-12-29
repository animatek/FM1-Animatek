#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""The two cheat sheets (cheatsheet/, cheatsheet-smk37/), HTML and PDF: the look of animatek.net, dark, on both sides of
an A4. `X` in a text is a button. Needs chromium for the PDFs.
  python3 tools/make_cheatsheets.py 1.7
"""
import html, math, re, subprocess, sys, tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent.parent
VERSION = sys.argv[1]
BLUE, AMBER, CYAN, WHITE, VIOLET = "#2C7FFF", "#FD9A00", "#22D3EE", "#ffffff", "#A35BFF"
TIE = "#1E4E9C"


# ---- the drawings: the whole device, always
def rect(x, y, w, h, f, rx=0, s=None, sw=0):
    return f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" rx="{rx}" fill="{f}"' + (f' stroke="{s}" stroke-width="{sw}"' if s else "") + "/>"

def circ(x, y, r, f, s=None, sw=0):
    return f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r}" fill="{f}"' + (f' stroke="{s}" stroke-width="{sw}"' if s else "") + "/>"

def knob(x, y, r, deg):
    a = math.radians(deg - 90)
    return (circ(x, y, r, "#0f1012") + circ(x, y, r * .82, "#3a3d44") +
            f'<path d="M{x} {y}L{x + r * .74 * math.cos(a):.1f} {y + r * .74 * math.sin(a):.1f}" stroke="#f4f5f7" stroke-width="{r * .15:.1f}" stroke-linecap="round"/>')

RING = "a.nsnna.nanst.na"
COL = {"n": BLUE, "a": AMBER, "s": CYAN, "t": TIE, ".": "#2e3036", "p": WHITE, "l": VIOLET}

def ring(x, y, r, q):
    return "".join(circ(x + r * math.sin(i * math.pi / 8), y - r * math.cos(i * math.pi / 8), q if c != "." else q * .5, COL[c]) for i, c in enumerate(RING))

def fm1():
    b = rect(12, 18, 800, 400, "#00000055", 44) + rect(0, 0, 800, 400, "#3a3d44", 44) + rect(4, 4, 792, 392, "#232428", 40)
    for x, y, d in ((62, 62, -60), (132, 62, 30), (62, 142, 80), (132, 142, -20)):
        b += knob(x, y, 27, d)
    b += rect(186, 30, 196, 168, "#0b0c0f", 16) + rect(198, 42, 172, 144, "#101818", 6) + ring(284, 114, 54, 8.5)
    for i, d in enumerate((-70, 20, 70, -20)):
        b += knob(444 + i * 88, 62, 27, d)
    for j in range(2):
        for i in range(6):
            b += rect(414 + i * 59, 112 + j * 46, 50, 36, "#0f1012", 9, "#4a4d55", 1.5)
            b += rect(428 + i * 59, 127 + j * 46, 22, 6, {(5, 1): "#e5484d", (4, 1): "#f6b51e"}.get((i, j), "#8d919b"), 3)
    for i in range(16):
        c = COL["n.na.nt.nsn.antn"[i]]
        b += rect(31 + i * 46, 292, 38, 80, "#3a3d44", 17, "#0f1012", 3) + rect(47 + i * 46, 308, 6, 46, c if c != COL["."] else "#5b5f69", 3)
    for i in range(15):
        if i % 7 not in (2, 6):
            b += rect(54 + i * 46, 216, 38, 66, "#0f1012", 17, "#4a4d55", 1.5) + rect(70 + i * 46, 230, 6, 36, "#6ea5ff", 3)
    return f'<svg class="dev" viewBox="-14 -14 840 440" role="img" aria-label="M-VAVE FM-1">{b}</svg>'

def smk37():                       # (measures: a front view of 1600 x 634)
    b = rect(16, 24, 1600, 634, "#00000055", 26) + rect(0, 0, 1600, 634, "#dcdadd", 26)
    for x in (72, 150):
        b += rect(x - 24, 80, 48, 147, "#1d1b1d", 8) + rect(x - 18, 96, 36, 115, "#3a383b", 6) + rect(x - 18, 150, 36, 7, "#f1eff2", 2)
    b += rect(215, 34, 135, 132, "#050506", 15) + rect(226, 45, 113, 110, "#101818", 5) + ring(282.5, 100, 40, 6.5)
    for x in (232, 285):
        for y in (189, 216, 243):
            b += rect(x, y, 47, 21, "#333236", 4) + rect(x + 14, y + 8, 19, 5, "#c9c7cb", 2)
    for i in range(8):
        b += knob(440 + i * 96.1, 71, 29, (-100, -40, 60, 110, 20, -70, 40, -20)[i])
    for i in range(16):
        c = COL["n.na.np.nsn.ln.a"[i]]
        b += rect(404 + i % 8 * 96.1, 121 if i < 8 else 192, 74, 58, "#aeb1b8" if c == COL["."] else c, 6, "#6f7075", 3)
    for i in range(4):
        x = 1227 + i * 97.7; y = (150, 95, 118, 72)[i]
        b += rect(x - 6, 55, 12, 132, "#1d1b1d", 5) + rect(x - 26, y, 52, 22, "#2f2c2e", 5) + rect(x - 21, y + 9, 42, 4, "#c9c7cb", 1)
    for i in range(12):
        x = 1205 + i % 6 * 57.4; y = 214 + i // 6 * 28
        b += rect(x, y, 49, 22, "#333236", 4) + rect(x + 14, y + 8.5, 21, 5, {10: "#f6b51e", 11: "#e5484d"}.get(i, "#c9c7cb"), 2)
    b += rect(47, 338, 1507, 296, "#1d1b1d", 3)
    for i in range(22):
        b += rect(51 + i * 68.3, 344, 66, 287, "#f3f2f5", 5)
    for x in (112, 191, 314, 390, 467, 590, 669, 791, 866, 944, 1067, 1146, 1268, 1345, 1422):
        b += rect(x - 18, 340, 36, 174, "#161517", 5)
    return f'<svg class="dev" viewBox="-20 -20 1660 700" role="img" aria-label="M-VAVE SMK-37 Pro">{b}</svg>'


# ---- the texts
def t(s):
    s = html.escape(s, quote=False)
    s = re.sub(r"`!([^`]+)`", r'<kbd class="on">\1</kbd>', s)
    s = re.sub(r"`([^`]+)`", r"<kbd>\1</kbd>", s)
    return re.sub(r"\*([^*]+)\*", r"<b>\1</b>", s)

def table(rows):
    return "<table>" + "".join(f"<tr><th>{t(a)}</th><td>{t(b)}</td></tr>" for a, b in rows) + "</table>"

def section(title, body, more=""):
    return f'<section{more}><h2>{t(title)}</h2>{body}</section>'

def paras(*ps):
    return "".join(f"<p>{t(p)}</p>" for p in ps)

def pages(rows):
    return '<div class="pages">' + "".join(
        f'<div><h3>{n}<kbd>{b}</kbd></h3><ul>' + "".join(f"<li>{k}</li>" for k in ks.split("|")) + "</ul></div>" for n, b, ks in rows) + "</div>"

def steps(pattern, words):
    return ('<div class="steps" style="--n:%d">' % (8 if words == "pads" else 16) + "".join(f'<i style="background:{COL[c]}"></i>' for c in pattern) + "</div><p class=\"legend\">" +
            "".join(f'<span><i style="background:{COL[c]}"></i>{w}</span>' for c, w in
                    (("n", "note"), ("a", "accent"), ("s", "slide")) + ((("p", "playing"), ("l", "locked")) if words == "pads" else (("t", "tie"),))) + "</p>")

def ccs(rows):
    return '<div class="cc">' + "".join(f"<div><b>{n}</b>{w}</div>" for n, w in rows) + "</div>"

CC = [(74, "cutoff"), (75, "reso"), (76, "env mod"), (77, "decay"), (78, "accent"), (79, "tune"), (80, "wave")]
SITE = "animatek.github.io/FM1-Animatek"
FXPAGES = [("DRIVE", "FX", "TYPE|DRIVE|TONE|LEVEL"), ("CHORUS", "FX", "TYPE|RATE|DEPTH|MIX"),
           ("DELAY", "FX", "TIME|FEEDBACK|TONE|MIX"), ("REVERB", "FX", "DECAY|DAMP|SIZE|MIX")]
TYPES = ("*DRIVE*: overdrive, rat, fuzz, crush. *CHORUS*: chorus, flanger, phaser. *LOW CUT*: a page of its own, one knob. "
         "*TURING* changes the notes as they play; LOCK at 100 % keeps them. ")

FM1 = dict(
    dir="cheatsheet", pdf="atek303-cheatsheet.pdf", device="FM-1", drawing=fm1(),
    what="cheat sheet of the acid firmware for the M-VAVE FM-1: buttons, knobs, steps, patterns and MIDI.",
    quick=["`!PLAY` starts the pattern. `SELECT` is the tempo.",
           "`K1`–`K4`: cutoff, reso, env mod, decay.",
           "`SEQ`: a new acid line. Hold it half a second and let go: mutate this one.",
           "Press a key: the line transposes, like on a 303.",
           "`SEL` and a white key: another pattern.",
           "`SAVE` and a white key: keep yours."],
    buttons=[("`!PLAY`", "run / stop (internal or MIDI clock)"), ("`HOME`", "VCF · VOICE"),
             ("`FX`", "DRIVE · LOW CUT · CHORUS · DELAY · REVERB"), ("`LFO`", "LFO 1 · LFO 2"),
             ("`EDIT`", "step editor · EUCLID · TURING · PATTERN · SEQ"), ("`ENV`", "scales: K1 the scale, K2 the root"),
             ("`REC`", "step sequencer on the white keys"), ("`ARP`", "step locks"), ("`SEL` `SAVE`", "load · save patterns"),
             ("`ALGO`", "wave, from any page (14 oscillators)"), ("`GLO`", "OPTIONS (COLOR, CONTRAST, SCENE, SEQUENCER)"),
             ("`OCT−` + `REC`", "UNDO; calls off what is waiting (NEXT)")],
    pages_title="Pages: K1–K4",
    pages=[("VCF", "HOME", "CUTOFF|RESO|ENV MOD|DECAY"), ("VOICE", "HOME", "ACCENT|TUNE|GATE|–"),
           ("EUCLID", "EDIT", "HITS|STEPS|ROTATE|ACCENTS"), ("TURING", "EDIT", "LOCK|NOTES|RANGE|ACCENTS"),
           ("PATTERN", "EDIT", "DENSITY|RANGE|ACCENTS|SLIDES"), ("SEQ", "EDIT", "STEPS|TEMPO|RATE|SWING")] + FXPAGES +
          [("LFO 1 · 2", "LFO", "DEPTH|WAVE|RATE|DEST"), ("SCALES", "ENV", "SCALE|ROOT|–|–")],
    note=TYPES + "*46 scales* in 7 groups: ACID, MODES, MINOR, MAJOR, EAST, TENSE and MICRO (microtonal).",
    back=[[
        section("Steps on the 16 white keys", steps("n.na.nt.nsn.antn", "keys") + table([
            ("`REC`", "a tap puts a note, another takes it away. Hold the key + `K1`–`K4`: change that step"),
            ("`ARP`", "*step locks*: hold a key + `K1`–`K4`, on any page. `ARP` with the key held clears them"),
            ("`SEQ` + 2 keys", "*loop* those steps. + 1 key: end the loop, or set the last step"),
            ("black keys 1–4", "the page of 16 steps (up to 64)"),
            ("`EDIT`", "the editor: `SELECT` the step, `K1`–`K4` note, octave, acc/slide, gate; a key writes and moves on")])),
        section("Options: GLO", paras("Colour, MIDI channels, notes and clock out, *CLK OFFSET*, *KNOB CC OUT*, fine tuning, *PATTERN LOADS* (all, or the sequence only) and *SOUND MODEL* (A classic, B circuit).",
                                      "`SELECT` the line, `K1`–`K4` the value.")),
    ], [
        section("Patterns: 2 banks of 64", table([
            ("`SEL`, a white key", "load it; while it plays, at the end of this one (*NEXT*)"),
            ("`SELECT` `PRESETS`", "which 16 are on the keys · bank A / B"),
            ("hold `SEL` + keys", "a chain, up to 32, round and round"),
            ("`SAVE`, a white key", "save there. In use: the same key again to confirm"),
            ("`ENV` twice", "delete")]) +
            paras("A pattern keeps its sound, effects, LFOs and scale. Step locks, loops and chains are not saved. Bank B comes with 34 lines after acid classics. Unsaved changes stay until you switch off.")),
        section("MIDI", paras("Notes play (stopped) or transpose (running); clock drives the sequencer. Out by USB: notes (accent 127), clock and knobs, as OPTIONS say. And the sound: it records on the computer. *SEQUENCER OFF*: a sound module; notes always play, the clock drives only the delay and LFOs.") + ccs(CC)),
    ], [
        section("Web editor", paras("The sound, the steps, the patterns and the screen, over USB in Chrome or Edge.", f"*{SITE}/atek303/editor*")),
        section("Install, leave, rescue", paras(f"Install from *thefirmwarehub.com* or *{SITE}* (Chrome or Edge): battery charged, no USB hub.",
                "Any installer can put another firmware or M-VAVE's back.", "If it fails twice at start: safe mode. `PLAY` retries, `REC` updates.")),
    ]])

SMK = dict(
    dir="cheatsheet-smk37", pdf="atek303-smk37-cheatsheet.pdf", device="SMK-37 Pro", drawing=smk37(),
    what="cheat sheet of the acid firmware for the M-VAVE SMK-37 Pro: buttons, knobs, pads, patterns and MIDI.",
    quick=["`!SEQ PLAY` starts the pattern.",
           "`K1`–`K8` are always the same knobs. The faders are the page on screen.",
           "`CHORD`: a new acid line. Hold it: mutate this one.",
           "Tap a pad: a note on or off.",
           "Press a key: the line transposes.",
           "`KNOB BANK` and a pad: another pattern."],
    buttons=[("`PATCH`", "VCF · VOICE"), ("`PARA`", "SEQ · PATTERN (`OCT−` + it: step editor)"),
             ("`SEQ`", "EUCLID · SEQUENCER · TURING"), ("`FX`", "the effects"), ("`ARP`", "LFO 1 · LFO 2"),
             ("`SCALE`", "scales: F1 the scale, F2 the root"), ("`<` `>`", "page before / after"),
             ("`NOTE REPEAT`", "mutate the notes"), ("`OCT−` + `ARP`", "mutate slides and accents"),
             ("`OCT−` + `SEQ REC`", "UNDO; calls off what is waiting (NEXT)"),
             ("`BT`", "list of patterns; again: load it now"), ("`GLOBE`", "OPTIONS (COLOR, CONTRAST, SCENE, SEQUENCER)")],
    pages_title="Pages: faders F1–F4",
    pages=[("VCF", "PATCH", "CUTOFF|RESO|ENV MOD|DECAY"), ("VOICE", "PATCH", "ACCENT|TUNE|WAVE|GATE"),
           ("SEQ", "PARA", "STEPS|SCALE|TEMPO|ROOT"), ("PATTERN", "PARA", "DENSITY|RANGE|ACCENTS|SLIDES"),
           ("EUCLID", "SEQ", "HITS|STEPS|ROTATE|ACCENTS"), ("SEQUENCER", "SEQ", "DENSITY|STEPS|STEP|RATE"),
           ("TURING", "SEQ", "LOCK|NOTES|RANGE|ACCENTS"), ("LFO 1 · 2", "ARP", "DEPTH|WAVE|RATE|DEST")] + FXPAGES,
    note=TYPES + "*46 scales* in 7 groups: ACID, MODES, MINOR, MAJOR, EAST, TENSE and MICRO, and 8 slots for your own .scl and .tun files (web editor).",
    back=[[
        section("The 16 pads are the steps", steps("n.na.np.nsn.ln.a", "pads") + table([
            ("hold a pad +", "a key: its note · `OCT−` `OCT+`: its octave"),
            ("hold a pad +", "`K6` `K7` `K8`: note, accent, slide on / off"),
            ("hold a pad +", "`K1`–`K5` or a fader: a *step lock*, on the sound, the effects and the LFOs. + `SEQ REC`: clear its locks"),
            ("`SEQ` + 2 pads", "*loop* those steps. + 1 pad: end the loop, or set the last step"),
            ("`SEQ` + `<` `>`", "RATE: half or twice as fast (1 bar to 1/32)")])),
        section("K1–K8, on every page", ccs([("K1", "cutoff"), ("K2", "reso"), ("K3", "env mod"), ("K4", "decay"), ("K5", "accent"), ("K6", "density"), ("K7", "accents"), ("K8", "slides")]) +
                paras("With `OCT−` held: K6 tune · K7 wave · K8 volume. With `SEQ` held: K1 swing.")),
    ], [
        section("Record", table([
            ("`SEQ REC`", "step by step: a key writes the note and moves on · `>` a rest · `<` back · a pad goes to its step"),
            ("`SEQ REC` + `SEQ PLAY`", "*live*: what you play goes in, on the grid. `SEQ REC` ends it"),
            ("`CHORD` `NOTE REPEAT`", "accent · slide of the last note")])),
        section("Patterns: 2 banks of 64", table([
            ("`KNOB BANK`, a pad", "load it; while it plays, at the end of this one (*NEXT*)"),
            ("hold it + pads", "a chain, up to 32, round and round"),
            ("`FADER BANK`, a pad", "save there. In use: the same pad again to confirm"),
            ("hold either + `OCT−` `OCT+`", "bank A · bank B"),
            ("`OCT−` `OCT+`", "which 16 are on the pads")]) +
            paras("Bank B comes with 34 lines after acid classics. Step locks, loops and chains are not saved.")),
    ], [
        section("Wheels and MIDI", paras("*PITCH* bends two semitones. *MOD* opens the filter, and walks the lists.",
                "Notes, clock, knobs, LFOs: out by USB and *MIDI OUT* (OPTIONS). CLOCK OUT also passes on the computer's.") + ccs(CC + [(1, "mod")])),
        section("Web editor", paras("The sound, the steps, the patterns, your tunings and the screen, over USB in Chrome or Edge.", f"*{SITE}/atek303/editor*")),
        section("Install, rescue", paras("*SMK-37 Pro only*, not the Elite or the MKE-P37. Copy the whole memory with M-Flasher first: it holds your keyboard's calibration.",
                f"Then install from *{SITE}* (Chrome or Edge).", "If it fails twice at start: safe mode. `SEQ PLAY` retries, `SEQ REC` updates.")),
    ]])

CSS = """
@import url('https://fonts.googleapis.com/css2?family=Inter:wght@400;600;700;800&display=swap');
:root{--night:#151516;--paper:#fbf9f6;--grey:#b9b8bb;--line:#3b3b3e;--link:#85afff;--blue:#064CF0;--key:#2d2d31}
*{box-sizing:border-box}
@page{size:A4 landscape;margin:0}
html,body{margin:0;background:var(--night);color:var(--paper);font-family:Inter,system-ui,sans-serif;-webkit-print-color-adjust:exact;print-color-adjust:exact}
.side{width:297mm;height:210mm;margin:0 auto;padding:8mm 13mm 7mm;display:flex;flex-direction:column;overflow:hidden;break-after:page}
.side:last-child{break-after:auto}
.top{display:flex;align-items:center;gap:2.2mm;padding-bottom:3mm;border-bottom:.25mm solid var(--grey);font-size:3.4mm;color:var(--grey)}
.top img{width:6.4mm;height:6.4mm}.top b{font-size:5mm;font-weight:800;letter-spacing:-.035em;color:var(--paper)}
.top span{margin-left:auto}
.hero{display:grid;grid-template-columns:1.1fr 1fr;gap:10mm;align-items:center;padding:4.5mm 0 4.5mm}
h1{margin:0 0 3.4mm;font-size:12.5mm;line-height:1;font-weight:800;letter-spacing:-.045em}
h1 em{font-style:normal;color:var(--link)}
.dev{display:block;width:100%;max-height:60mm}
ol{list-style:none;counter-reset:n;margin:0;padding:0;font-size:3.6mm;line-height:1.35}
ol li{counter-increment:n;position:relative;padding:.75mm 0 .75mm 6mm}
ol li::before{content:counter(n);position:absolute;left:0;font-weight:800;color:var(--link)}
section{border-top:.25mm solid var(--line);padding:3mm 0 0}
h2{margin:0 0 2mm;font-size:5.2mm;line-height:1.1;font-weight:800;letter-spacing:-.035em}
table{border-collapse:collapse;width:100%;font-size:3.4mm;line-height:1.35}
th,td{text-align:left;vertical-align:top;padding:.7mm 0;font-weight:400}
th{white-space:nowrap;padding-right:3mm;width:1%}
td{color:#dddcdf}
kbd{display:inline-block;font:700 .86em/1.3 Inter,system-ui,sans-serif;background:var(--key);color:#fff;border-radius:.9mm;padding:.15em .5em;white-space:nowrap}
kbd.on{background:var(--blue)}
p{margin:0 0 1.5mm;font-size:3.4mm;line-height:1.42;color:#dddcdf}
b{font-weight:700;color:var(--paper)}
.two{column-count:2;column-gap:12mm}.two tr{break-inside:avoid}
.buttons{display:grid;grid-template-columns:1fr 1fr;column-gap:12mm}
.front section{padding-bottom:3.4mm}
.pages{display:grid;grid-template-columns:repeat(4,1fr);gap:2.8mm 7mm}
.pages h3{display:flex;justify-content:space-between;align-items:center;margin:0 0 .9mm;font-size:3.7mm;font-weight:800;letter-spacing:-.01em}
.pages h3 kbd{font-size:2.7mm}
.pages ul{display:flex;justify-content:space-between;list-style:none;margin:0;padding:0;font-size:2.75mm;font-weight:600;color:var(--link)}
.note{margin-top:2.6mm}
.back{display:grid;grid-template-columns:1.12fr 1.12fr .9fr;gap:9mm;flex:1;padding-top:4.5mm}
.back section{margin-bottom:4.5mm}.back section:first-child{border-top:0;padding-top:0}
.back th{white-space:normal;width:31%}
.back table,.back p{font-size:3.75mm}.back h2{font-size:5.8mm}.back table+p{margin-top:2mm}.back p.legend{font-size:3.2mm}.back p b{overflow-wrap:anywhere}
.steps{display:grid;grid-template-columns:repeat(var(--n),1fr);gap:1mm;margin:0 0 1.6mm}
.steps i{height:6.5mm;border-radius:1mm}
.legend{display:flex;gap:3.6mm;font-size:3mm;color:var(--grey)}
.legend i{display:inline-block;width:2.6mm;height:2.6mm;border-radius:.6mm;margin-right:1mm;vertical-align:-.25mm}
.cc{display:grid;grid-template-columns:repeat(4,1fr);gap:1.6mm 2mm;margin:2mm 0;font-size:3mm;color:var(--grey)}
.cc b{display:block;font-size:4.2mm;font-weight:800;color:var(--link);letter-spacing:-.02em}
footer{border-top:.25mm solid var(--line);padding-top:2mm;font-size:2.5mm;line-height:1.45;color:#96959a}
@media screen and (max-width:1150px){
.side{width:100%;height:auto;padding:20px 18px 8px;overflow:visible}.top{font-size:14px;gap:10px;padding-bottom:12px}.top img{width:30px;height:30px}.top b{font-size:20px}
.hero,.buttons,.back{grid-template-columns:1fr;gap:0}.hero .dev{margin-top:20px;max-height:none}h1{font-size:44px;margin-bottom:16px}
ol,table,p,.back table,.back p{font-size:16px}ol li{padding:4px 0 4px 26px}th,td{padding:5px 0}th{padding-right:12px}.back th{width:36%}h2,.back h2{font-size:25px;margin-bottom:10px}
section,.back section:first-child{border-top:1px solid var(--line);padding:18px 0!important;margin:0!important}
.pages{grid-template-columns:1fr;gap:16px}.pages h3{font-size:18px}.pages h3 kbd{font-size:13px}.pages ul{font-size:13px}
.steps{gap:4px}.steps i{height:26px;border-radius:4px}.back p.legend{font-size:14px;flex-wrap:wrap;gap:12px}.legend i{width:12px;height:12px}.cc{font-size:14px;gap:12px}.cc b{font-size:20px}footer{font-size:13px;padding:14px 0 24px}
kbd{border-radius:5px}.back .top{display:none}}
"""


def sheet(s):
    top = (f'<div class="top"><img src="../cheatsheet/animatek.png" alt=""><b>Animatek</b>'
           f'<span>ATEK303 {VERSION} for the M-VAVE {s["device"]}</span></div>')
    half = (len(s["buttons"]) + 1) // 2
    cols = "".join(f"<div>{''.join(c)}</div>" for c in s["back"])
    return f"""<!DOCTYPE html>
<!-- tools/make_cheatsheets.py makes this page: change it there -->
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>ATEK303 for M-VAVE {s["device"]} · Cheat sheet</title>
<meta name="description" content="ATEK303 {s["what"]}">
<style>{CSS}</style>
</head>
<body>
<div class="sheet">
<div class="side front">
{top}
<div class="hero"><div><h1>ATEK303 <em>cheat sheet</em></h1><ol>{"".join(f"<li>{t(q)}</li>" for q in s["quick"])}</ol></div>{s["drawing"]}</div>
{section("Buttons: press again for the next page", '<div class="buttons">' + table(s["buttons"][:half]) + table(s["buttons"][half:]) + "</div>")}
{section(s["pages_title"], pages(s["pages"]) + f'<p class="note">{t(s["note"])}</p>')}
</div>
<div class="side">
{top}
<div class="back">{cols}</div>
<footer>ATEK303 is free software (GPL-3.0): github.com/animatek/FM1-Animatek. The voice of the ATEK303 VCV Rack module, on Open303 by Robin Schmidt (MIT). Built on fm1-base (Charles Vestal) and felucca-bsp (Hügelton Instruments). Not affiliated with M-VAVE or Roland; TB-303 is a trademark of Roland Corporation. animatek.net</footer>
</div>
</div>
</body>
</html>
"""


jobs = []
for s in (FM1, SMK):
    d = HERE / s["dir"]
    (d / "index.html").write_text(sheet(s), encoding="utf-8")
    jobs.append(subprocess.Popen(["chromium", "--headless=new", f"--user-data-dir={tempfile.mkdtemp()}", "--no-pdf-header-footer", "--virtual-time-budget=6000",
                                  f"--print-to-pdf={d / s['pdf']}", (d / "index.html").as_uri()], stderr=subprocess.DEVNULL))
sys.exit(max(j.wait() for j in jobs))
