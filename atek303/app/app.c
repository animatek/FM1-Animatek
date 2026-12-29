/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Javier (Animatek)
 * Built on fm1-base's template (MPL-2.0, Charles Vestal).
 *
 * ATEK303 on the FM-1: the ATEK303 voice and the ATEK303 SEQ's acid pattern generator.
 *
 *   PLAY            the sequencer runs / stops (internal clock, or MIDI clock when it comes in)
 * The panel's buttons each have one job: a page's button opens its pages, again the next one, and nothing else goes there.
 *   HOME            VCF: CUTOFF, RESO, ENV MOD, DECAY; VOICE: ACCENT, TUNE, GATE (the sequencer's gate length)
 *   FX              DRIVE (TYPE, DRIVE, TONE, LEVEL), LOW CUT, CHORUS (TYPE, RATE, DEPTH, MIX), DELAY (TIME, FEEDBACK, TONE, MIX),
 *                   REVERB (DECAY, DAMP, SIZE, MIX), as the sound goes. FX and LFO open the page they were left on
 *   LFO             LFO 1, LFO 2: DEPTH (0: off), WAVE, RATE, DEST, the wave in the ride's place
 *   EDIT            the step editor (a piano roll with UP, DOWN, GATE, ACC and SLIDE rows): SELECT moves the cursor over the
 *                     whole pattern, a key sets the step's note and moves on; K1 its note a semitone, K2 its octave, K3 ACC /
 *                     SLIDE (none, ACC, SLIDE, both), K4 its gate (REST, NOTE, TIE); OCT- held + K4 the pattern's STEPS.
 *                     A note outside the scale turns the scale CHROMATIC (nothing is lost);
 *                   EUCLID: HITS, STEPS, ROTATE, ACCENTS, the steps as a ring; TURING: LOCK, NOTES, RANGE, ACCENTS (tur's notes);
 *                   PATTERN: DENSITY, RANGE, ACCENTS, SLIDES; SEQ: STEPS, TEMPO, RATE, SWING
 *   SEL             the PATTERNS (pt's notes): the sixteen white keys load, SELECT (or the first black keys) the sixteen on
 *                   view, PRESETS the bank, A or B; SEL held + keys, a chain; ENV twice deletes; again, back
 *   ENV             the scales, 46 of them, over an octave with what sounds and what is held: SELECT or K1 the scale,
 *                   K2 the ROOT; again, back. Stopped, and in the editor, a key plays the scale's nearest note
 *   REC             the step sequencer: the editor, or EUCLID's ring, with the sixteen white keys as its steps; ARP: they are the steps to lock
 *                   the page's knobs on (stp's notes). Again, notes
 *   SEQ             a tap (as it is let go), a new line (on EUCLID's page a Euclidean one); running, at the next bar (16 steps;
 *                   NEXT until then). Let go after half a second, the line mutated: its rhythm, its notes, its accents and slides;
 *                   running, at the pattern's end. Held + a white key, the last step; + two, a loop between them (one ends it)
 *   OCT- + REC      undo the last of those, or an edit
 *   SELECT          the TEMPO, but where there is a list or a cursor to move. It changes no page
 *   ALGO            the WAVE (SAW, the extra layer's combinations, SQUARE), from any page
 *   GLO             OPTIONS (colour, MIDI, fine tuning); any button but OCT- closes them (OCT- + HOME opens them too)
 *   keys            stopped: play the voice (mono; legato slides; a hard press is an accent).
 *                   Running: transpose the pattern (the key is the new root, as on a 303)
 *   OCT- / OCT+     the octave
 *   SAVE            the PATTERNS, to save: the white key says where, and over one in use the same key again is yes; then its
 *                   name (SELECT gives another, SAVE ends). A PRESET is everything (pattern, voice, effects, tempo, scale, root)
 *   PRESETS         the encoder opens the PRESET LIST (the 128 slots) and moves through it; a saved preset
 *                   loads as the cursor reaches it (running: at the end of the pattern, as on a 303; NEXT
 *                   until then). A fresh FM-1 comes with Javier's in slots 1..15 and 34 acid classics
 *                   (classics.h) in BANK B. Only where nothing was saved yet.
 *                   In the list (SEL lit): SEL loads the one selected at once (running too); the white keys are
 *                   the presets of the cursor's sixteen (the one loaded lit, the saved ones dim) and load
 *                   at once; ENV twice deletes the one selected, SAVE opens the PATTERNS there, to save, HOME closes it (it closes by itself after 6 s untouched)
 *   MIDI in         stopped: notes play the voice; running: notes transpose. Clock, start, stop and
 *                   continue drive the sequencer. CC 74 cutoff, 75 reso, 76 env mod, 77 decay,
 *                   78 accent, 79 tune, 80 wave (the numbers K1..K4 send on the VCF page)
 *   MIDI out (USB)  on OPTIONS' channel: the sequencer's notes, the clock, and with OPTIONS > KNOB CC OUT, K1..K4 on
 *                   the main page as CC 74..77 (the value of the parameter the knob moves there, 0..127, as it changes)
 *   SMK-37          K1..K5 the 303's knobs (CUTOFF RESO ENVMOD DECAY ACCENT, CC 74..78 out), K6..K8 DENSITY, ACCENTS,
 *                   SLIDES (OCT- held: TUNE, WAVE, CC 79 80, and VOLUME); a pad held + a key is its step's note, + a
 *                   knob its lock (smk_controls' notes);
 *                   the faders the page's four knobs (from their value; CC 16..19 out as they are); the pads the 16 steps on
 *                   view; < > the page; KBANK / FBANK the patterns. Running, the 37 keys transpose the pattern
 *                   (C4 as written, C3 -12 .. C6 +24, until the next key). MIDI out goes to the TRS jack too
 *
 * Threads: the voice and the sequencer live in the audio interrupt. The main loop posts the keys,
 * the knobs and the buttons to a queue the render drains at the start of each block; MIDI in is
 * read there too. The screen reads the render's state as it is (a step drawn one frame late is
 * harmless). Part of fm1-base's unity build, after the platform: gfx.c and announce.c are in scope. */
#include "fastmath.h"
#include "atek_voice.h"
#include "acid_pattern.h"
#include "fx.h"

/* the Animatek palette, as on the VCV Rack modules (UZZ-VCV-RACK src/ui/CommonWidgets.hpp, AcidEditor.hpp):
 * the screens are slate, the values in the displays' blue, the selection in the logo's blue */
#undef C_BLACK
/* OPTIONS > CONTRAST, over any COLOR: black, white and that colour (each 7 to 1 or more on the black; the least, the
 * lines' grey, 5 to 1), and nothing told by its colour alone: an accent is taller, a slide pointed, a tie thin, what is
 * chosen filled */
static uint8_t hc;
static uint16_t hc_col, hc_lock;               /* its colour, and the step locks' */
#define TC(theme, contrast) (hc ? (contrast) : (theme))
#define HC_LINE RGB(0x80, 0x80, 0x80)
#define C_BLACK TC(RGB(0x16, 0x18, 0x1C), RGB(0, 0, 0))   /* the panels' slate */
#define AK_AMBER TC(RGB(0xFD, 0x9A, 0x00), hc_col)   /* the Animatek amber: what waits (NEXT), OVERWRITE */
#define C_CYAN TC(RGB(0x22, 0xD3, 0xEE), hc_col)   /* a loop, a chain, a slide */
#define C_LOCK TC(RGB(0xC0, 0x84, 0xFC), hc_lock)   /* a step's locks */
#define C_ROW TC(RGB(0x22, 0x25, 0x2B), hc_col)   /* a list's row chosen, the text on it, its value */
#define C_ROW_T TC(C_WHITE, C_BLACK)
#define C_ROW_V TC(C_HI, C_BLACK)
#define C_ON_LOGO TC(C_WHITE, C_BLACK)         /* the text on what is filled with the colour */
/* the colour (OPTIONS > COLOR): the Animatek palette of the UZZ modules for VCV Rack (UZZ-VCV-RACK src/ui/Palette.hpp,
 * 27/11), in its order. As on the modules (CommonWidgets.hpp tintBlue / displayBlue), each blue of the screens becomes
 * the colour at the same depth: the logo's blue is the colour, a darker blue a darker one, the displays' light blue
 * the colour a third of the way to white. The greys stay */
static const struct {
    const char *name;
    uint8_t r, g, b;
} PALETTE[] = {{"BLUE", 0x2C, 0x7F, 0xFF},   {"ORANGE", 0xFD, 0x9A, 0x00}, {"GREEN", 0x24, 0xB9, 0x79},
               {"PURPLE", 0xC0, 0x84, 0xFC}, {"CYAN", 0x22, 0xD3, 0xEE},   {"ROSE", 0xFB, 0x71, 0x85},
               {"YELLOW", 0xFF, 0xE6, 0x00}};
#define THEME_PURPLE 3                         /* (by their places above) */
#define THEME_ROSE 5
#define THEME_YELLOW 6
#define NTHEMES (int)(sizeof PALETTE / sizeof PALETTE[0])
static uint16_t c_logo, c_tie, c_accent, c_slide, c_octave;
#define C_LOGO c_logo                          /* the dials, bars, the page selected, the cursor */
#define AK_NOTE c_logo                         /* the acid editor's colours */
#define AK_TIE c_tie
#define AK_ACCENT c_accent
#define AK_SLIDE c_slide
#define AK_OCTAVE c_octave
static uint16_t theme_depth(int i, uint32_t depth)   /* the colour at a blue's depth (its blue channel, 0..255) */
{
    return RGB(PALETTE[i].r * depth / 255u, PALETTE[i].g * depth / 255u, PALETTE[i].b * depth / 255u);
}
static uint16_t theme_lift(int i, uint32_t n, uint32_t d)   /* the colour n/d of the way to white */
{
    return RGB(PALETTE[i].r + (255u - PALETTE[i].r) * n / d, PALETTE[i].g + (255u - PALETTE[i].g) * n / d,
               PALETTE[i].b + (255u - PALETTE[i].b) * n / d);
}
static void theme_apply(int i, int contrast)   /* over fm1-base's palette (gfx.c pal[]: C_LINE, C_DIM, C_GRAY, C_AMB, C_HI) */
{
    i = i >= 0 && i < NTHEMES ? i : 0;
    pal[0] = RGB(0x2C, 0x2C, 0x2C);            /* rules, empty bars, the dials' track (grey) */
    pal[1] = RGB(0x5A, 0x5A, 0x5A);            /* inactive (grey) */
    pal[2] = RGB(0x9A, 0xA2, 0xB5);            /* labels: the panels' separator grey */
    pal[3] = theme_depth(i, 0xC4);             /* secondary: was 7F9CC4 */
    pal[4] = theme_lift(i, 1, 3);              /* values: the displays' colour */
    c_logo = theme_depth(i, 0xFF);             /* the colour itself */
    c_tie = theme_depth(i, 0x9C);              /* a tie: was 1E4E9C */
    c_accent = theme_lift(i, 3, 4);            /* an accent: pale (was CFE6FF) */
    c_slide = theme_lift(i, 1, 3);             /* a slide: lighter than a note */
    c_octave = pal[3];
    hc = (uint8_t)contrast;
    hc_col = i ? theme_depth(i, 0xFF) : theme_lift(0, 1, 5);   /* (the blue alone is too deep to read) */
    hc_lock = i == THEME_PURPLE || i == THEME_ROSE ? RGB(0x22, 0xD3, 0xEE) : RGB(0xE0, 0x7C, 0xFF);
    if (hc) {
        pal[0] = HC_LINE;
        pal[1] = RGB(0xC8, 0xC8, 0xC8);
        pal[2] = pal[3] = C_WHITE;
        pal[4] = c_logo = c_accent = hc_col;
        c_tie = HC_LINE;
        c_slide = c_octave = C_WHITE;
    }
}

#define SET_MAGIC 0x41543634u                  /* "AT64" (64 steps): another magic loads the defaults */
#define ACCENT_VEL 100u
#define SR 44100.0f
#define CHUNK 32u                              /* the sequencer's resolution: 0.7 ms */

/* the sequencer's knobs, beside the voice's (0..1 like them, or a count) */
enum { SQ_DENSITY, SQ_RANGE, SQ_ACCENT, SQ_SLIDE, SQ_GATE, SQ_NKNOBS };

typedef struct {
    uint32_t magic;
    float param[AT_NPARAMS];
    float seqk[SQ_NKNOBS];
    int8_t octave;                             /* -2 .. +2 */
    uint8_t page;
    uint8_t steps;                             /* 1..64 */
    uint8_t scale;
    uint8_t root;                              /* 0..11 */
    uint8_t locked;                            /* SET_LOCK, SET_EUCLID */
    uint16_t tempo;                            /* BPM */
    uint8_t mutation_counter;                  /* (up to 1.7's first builds the four bytes were the counter) */
    uint8_t lfo[3];                            /* two LFOs, 12 bits each (lfo_get); theirs only with SET_LFO */
    acid_pattern_t pattern;
    float fx[FX_NPARAMS];                      /* the effects: knobs 0..1, types and TIME as indices */
} settings_t;
#define SET_LOCK 1u                            /* set.locked bit 0: the web editor's GENERATE mutates instead of a new seed */
#define SET_EUCLID 2u                          /* bit 1: of before the 1.7, SEQ made Euclidean lines: off as it comes in.
                                                  A bit of the old byte, so the presets keep their size and layout */
#define SET_CUT 0x38u                          /* bits 3..5: LOW CUT, 0 off .. 7 (FX_LOWCUT_HZ): the presets of before have it off */
#define CUT_OF(t) (((t)->locked & SET_CUT) >> 3)
static settings_t set;
#define SET_LFO 0x40u                          /* set.locked bit 6: lfo[] is the LFOs', not the end of an old counter */
static uint8_t set_dirty;
static volatile uint8_t backup_hold;           /* a backup streams over USB: SAVE waits */

/* ------------------------------------------------------------------ presets --- */
/* 32 presets, 8 to a store object (4 objects; with 64 steps a preset is about 470 bytes, of the 480 an eighth
 * of an object leaves: checked below). A preset is the
 * whole settings record and a name; the page it was saved on is not restored. */
/* Two LFOs (the SMK-37's ARP; pages 10 and 11 of the FM-1), in time with the sequencer: a wave, a rate, a destination and a depth, and at DEPTH 0 it
 * does nothing. The bits are kept so that all zeros is DEPTH 0, SINE, 1 BAR and CUTOFF (the second: RESO): the wave's are
 * its number + 1, and 0, which was OFF, says DEPTH 0 whatever the depth's say */
enum { LFO_WAVE, LFO_RATE, LFO_DEST, LFO_DEPTH };
#define LFO_WAVES 3
#define LFO_RATES 8
#define LFO_DESTS 8                            /* the voice's five and, from LFO_FX, the effects' (FX_M_DRIVE ..). 5 was PITCH */
#define LFO_FX 5
#define LFO_DEPTHS 16
static const uint8_t LFO_N[4] = {LFO_WAVES, LFO_RATES, LFO_DESTS, LFO_DEPTHS};
static const char *const LFO_WAVE_NAME[LFO_WAVES] = {"SINE", "TRI", "RANDOM"};
static const char *const LFO_RATE_NAME[LFO_RATES] = {"8 BARS", "4 BARS", "2 BARS", "1 BAR", "1/2", "1/4", "1/8", "1/16"};
static const char *const LFO_DEST_NAME[LFO_DESTS] = {"CUTOFF", "RESO", "ENV MOD", "DECAY", "ACCENT", "DRIVE", "DLY MIX", "REV MIX"};
static const uint8_t LFO_AT[4] = {0, 2, 5, 8}, LFO_MASK[4] = {3, 7, 7, 15};
static uint32_t lfo_bits(const settings_t *t)
{
    return t->locked & SET_LFO ? t->lfo[0] | (uint32_t)t->lfo[1] << 8 | (uint32_t)t->lfo[2] << 16 : 0u;
}
static uint32_t lfo_zero(int l, int f) { return f == LFO_RATE ? 3u : f == LFO_DEPTH ? 8u : f == LFO_DEST ? (uint32_t)l : 0u; }
static int lfo_raw(int l, int f) { return (int)((lfo_bits(&set) >> (12 * l + LFO_AT[f]) & LFO_MASK[f]) ^ lfo_zero(l, f)); }
static int lfo_get(int l, int f)
{
    int v = lfo_raw(l, f), w = lfo_raw(l, LFO_WAVE);
    if (f == LFO_WAVE)
        return w ? w - 1 : 0;
    if (f == LFO_DEPTH && !w)
        return 0;
    return v < LFO_N[f] ? v : 0;
}
static void lfo_bits_put(settings_t *t, uint32_t b)
{
    t->lfo[0] = (uint8_t)b;
    t->lfo[1] = (uint8_t)(b >> 8);
    t->lfo[2] = (uint8_t)(b >> 16);
    t->locked = (uint8_t)(b ? t->locked | SET_LFO : t->locked & ~SET_LFO);
}
static void lfo_put(int l, int f, int v)
{
    int x[4], i;
    uint32_t b = lfo_bits(&set) & ~(0xFFFu << (12 * l)), q;
    for (i = 0; i < 4; i++)
        x[i] = i == f ? v : lfo_get(l, i);
    if (!x[LFO_DEPTH] && !x[LFO_WAVE])
        x[LFO_DEPTH] = 8;                      /* (as it comes: zeros) */
    else
        x[LFO_WAVE]++;
    for (i = 0; i < 4; i++)
        b |= ((uint32_t)x[i] ^ lfo_zero(l, i)) << (12 * l + LFO_AT[i]);
    q = plat_lock();                           /* (four bytes the render reads, and a pattern coming in writes) */
    lfo_bits_put(&set, b);
    plat_unlock(q);
}
#define NPRESETS 64                            /* four groups of sixteen pads, as a TB-303's pattern groups: BANK A */
#define NSLOTS 128                             /* ... and BANK B, 64 more, read in place from the flash (bank B, below) */
#define PRESETS_PER_OBJ 8
typedef struct {
    char name[15];
    uint8_t used;
    settings_t s;
} preset_t;
static preset_t presets[NPRESETS];
typedef char preset_fits[sizeof(preset_t) * PRESETS_PER_OBJ <= PLAT_STORE_MAX ? 1 : -1];
#define PRESET_OBJ(b) ((uint32_t)((b) < 4 ? OBJ_PRESETS_A + (b) : OBJ_PRESETS_E + (b) - 4))   /* (added after OPTIONS) */
/* plat_data_write, and in the simulator its one rule that the simulator does not have: what is written must be in RAM. A
 * constant is in the flash on the keyboard, and the write is refused (BANK B and the tunings did not save, 27 and 28/12) */
static int data_put(uint32_t off, const void *src, uint32_t n)
{
#if defined(PLAT_HOST) && defined(__linux__)
    extern char __executable_start[], __data_start[];
    if ((const char *)src >= __executable_start && (const char *)src < __data_start)
        return -4;
#endif
    return plat_data_write(off, src, n);
}
/* BANK B (slots 64..127) is not in RAM: each eight presets have a pair of sectors in PLAT_XDATA1, one of them current, and
 * are read where they are (the render too: a write only masks it a page at a time, and never touches the current one). A
 * sector: the header, written last, and the eight presets, up to 0xF00 (plat.h: from there on these sectors stay erased).
 * The slot being changed is in b_ed until it is written */
#define B_AT(g, c) (0xA1000u + ((uint32_t)(g) * 2u + (uint32_t)(c)) * 0x1000u + ((g) > 6 ? 0x1000u : 0u))   /* (over the owner's) */
#define B_MAGIC 0x42333033u                    /* "303B" */
#define B_GROUPS ((NSLOTS - NPRESETS) / PRESETS_PER_OBJ)
typedef struct { uint32_t magic, size, seq, hash, rsv[12]; } b_hdr_t;
typedef char b_fits[sizeof(b_hdr_t) + sizeof(preset_t) * PRESETS_PER_OBJ <= 0xF00u ? 1 : -1];
static int8_t b_cur[B_GROUPS] = {-1, -1, -1, -1, -1, -1, -1, -1};   /* the current sector of each, -1 none */
static preset_t b_ed, b_tmp;
static volatile int8_t b_ed_slot = -1;
static const preset_t *pre_at(int slot)
{
    static const preset_t NONE;
    int g = (slot - NPRESETS) / PRESETS_PER_OBJ;
    if (slot < NPRESETS)
        return &presets[slot];
    if (slot == b_ed_slot)
        return &b_ed;
    return b_cur[g] < 0 ? &NONE : (const preset_t *)(const void *)(plat_data(B_AT(g, b_cur[g])) + sizeof(b_hdr_t)) + slot % PRESETS_PER_OBJ;
}
static preset_t *pre_edit(int slot)            /* to change it; preset_flash keeps it */
{
    if (slot < NPRESETS)
        return &presets[slot];
    if (slot != b_ed_slot) {
        b_tmp = *pre_at(slot);
        b_ed_slot = -1;
        b_ed = b_tmp;
        b_ed_slot = (int8_t)slot;
    }
    return &b_ed;
}
static int preset_flash(int slot);             /* its eight into the flash; 1 = done */
static int8_t cur_preset = -1;                 /* the one loaded (or saved) last, -1 none */

/* the OPTIONS menu (OCT- + HOME): the unit's own choices, apart from the settings so no preset carries them (OBJ_OPTIONS,
 * saved as the menu closes). Each an index into its choices */
#define OPT_MAGIC 0x4F505434u                  /* "OPT4": CUTOFF MIN added, the last fine tuning (OPT3 and OPT2 records move
                                                  over; older: the defaults) */
#undef OPT_MAGIC
#define OPT4_MAGIC 0x4F505434u
#define OPT_MAGIC 0x4F505435u                  /* "OPT5": SOUND MODEL the last (on the SMK-37 after PATTERN LOADS), and SLIDE TIME's
                                                  AUTO and 23 MS (an OPT4 record is the same size: the magic tells them apart) */
#if PLAT_SMK37
#define OPT5_MAGIC 0x4F505435u
#undef OPT_MAGIC
#define OPT7_MAGIC 0x4F505436u                 /* "OPT6", the SMK-37's: FADER CC OUT added, after KNOB CC OUT */
#else
#define OPT5_MAGIC 0x4F505435u
#undef OPT_MAGIC
#define OPT7_MAGIC 0x4F505437u                 /* "OPT7", the FM-1's: PATTERN LOADS added, before SOUND MODEL */
#endif
#define OPT8_MAGIC 0x4F505438u                 /* "OPT8": CONTRAST and SCENE, after COLOR (OPT7_MAGIC: the one before, by its board) */
#undef OPT_MAGIC
#define OPT_MAGIC 0x4F505439u                  /* "OPT9": SEQUENCER, the last */
#define OPT3_MAGIC 0x4F505433u                 /* "OPT3": KNOB CC OUT added, before CUTOFF MIN */
#define OPT2_MAGIC 0x4F505432u                 /* "OPT2": CLK OFFSET added, before KNOB CC OUT */
enum { OP_COLOR,
       OP_CONTRAST,                            /* the screen in high contrast (hc) */
       OP_SCENE,                               /* over the dials: 0 the ride, 1 the notes */
       OP_MIDI_IN, OP_MIDI_OUT, OP_SEQ_OUT, OP_CLOCK_OUT, OP_CLK_OFS, OP_KNOB_CC,
#if PLAT_SMK37
       OP_FADER_CC,                            /* F1..F4 as CC 16..19 out */
#endif
       OP_FINE,
       OP_FINE_END = OP_FINE + AT_NOPTS,
       OP_PATT = OP_FINE_END,                  /* what a pattern changes: 0 the sequence alone, 1 the sound too */
       OP_MODEL,                               /* the voice's sound model: 0 A, 1 B (at_model) */
       OP_SEQ,                                 /* the sequencer: 0 off (a sound module, seq_off), 1 on */
       OP_N };
#define CLK_OFS_MAX 40                         /* OPTIONS > CLK OFFSET: -40 .. +40 ms, stored + 40 */
typedef struct {
    uint32_t magic;
    uint8_t v[OP_N];
#if PLAT_SMK37
    uint8_t volume;                            /* the SMK-37's K8, 0..100 (it has no MASTER pot): the FM-1's record unchanged */
#endif
} options_t;
static options_t opt;
static void options_defaults(void)
{
    int i;
    opt.magic = OPT_MAGIC;
    opt.v[OP_COLOR] = 0;                       /* ANIMATEK */
    opt.v[OP_CONTRAST] = opt.v[OP_SCENE] = 0;
    opt.v[OP_MIDI_IN] = 0;                     /* every channel */
    opt.v[OP_MIDI_OUT] = 0;                    /* channel 1 */
    opt.v[OP_SEQ_OUT] = 1;                     /* the sequencer's notes out */
    opt.v[OP_CLOCK_OUT] = 0;
    opt.v[OP_CLK_OFS] = CLK_OFS_MAX - 16;      /* -16 ms: a Digitakt on the TRS jack, by ear in fm1-dock (14/11) */
    opt.v[OP_KNOB_CC] = 0;                     /* K1..K4 as CC 74..77 out: off until asked for */
#if PLAT_SMK37
    opt.v[OP_FADER_CC] = 0;
#endif
    for (i = 0; i < AT_NOPTS; i++)
        opt.v[OP_FINE + i] = AT_OPT_DEFAULT[i];
#if PLAT_SMK37
    opt.volume = 80;
#endif
    opt.v[OP_PATT] = !PLAT_SMK37;              /* (the SMK-37 has a bank of buttons for each; on the FM-1 a pattern was always its sound too) */
    opt.v[OP_MODEL] = 0;
    opt.v[OP_SEQ] = 1;
}
static int opt_count(int i)                    /* how many choices item i has */
{
    static const uint8_t N[OP_FINE] = {0, 2, 2, 17, 16, 2, 2, 2 * CLK_OFS_MAX + 1, 2,
#if PLAT_SMK37
                                       2,
#endif
    };
    if (i == OP_PATT || i == OP_SEQ)
        return 2;
    if (i == OP_MODEL)
        return AT_NMODELS;
    return i == OP_COLOR ? NTHEMES : i < OP_FINE ? N[i] : AT_OPT_N[i - OP_FINE];
}
/* the record of up to 1.7.1: without CONTRAST and SCENE, which are after COLOR now. Its COLOR 6 was CONTRAST: the yellow, with
 * both on. Returns 1 when opt has it */
#define OLD_N (OP_SEQ - 2)
#define OLD(i) ((i) - 2)
static int options_old(int n)
{
    struct {
        uint32_t magic;
        uint8_t v[OLD_N];
#if PLAT_SMK37
        uint8_t volume;
#endif
    } old;
    int i, ok = n == (int)sizeof old && opt.magic == OPT7_MAGIC;
    memcpy(&old, &opt, sizeof old);
#if PLAT_SMK37
    if (n > 0 && (old.magic == OPT4_MAGIC || old.magic == OPT5_MAGIC)) {   /* before FADER CC OUT: it goes in, off, the rest one on */
        for (i = OLD_N; i > OLD(OP_FADER_CC); i--)
            *(i == OLD_N ? &old.volume : &old.v[i]) = old.v[i - 1];
        old.v[OLD(OP_FADER_CC)] = 0;
        if (old.magic == OPT5_MAGIC) {
            old.magic = OPT7_MAGIC;
            ok = n == (int)((4u + OLD_N + 3u) & ~3u);
        }
    }
    if (n > 0 && old.magic == OPT4_MAGIC) {
        if (n == (int)((4u + OLD(OP_FINE_END) - 1u + 1u + 3u) & ~3u)) {   /* before PATTERN LOADS: VOLUME was in its place */
            old.volume = old.v[OLD(OP_PATT)];
            old.v[OLD(OP_PATT)] = 0;
            ok = 1;
        } else if (n == (int)((4u + OLD(OP_FINE_END) - 1u + 2u + 3u) & ~3u)) {   /* before SOUND MODEL: VOLUME was in its place */
            old.volume = old.v[OLD(OP_MODEL)];
            ok = 1;
        }
        if (ok) {                              /* SLIDE TIME was 60, 120, 220 MS: 120, the default, is AUTO (the same in A) */
            static const uint8_t SLIDE[3] = {2, 0, 4};
            uint8_t *s = &old.v[OLD(OP_FINE) + AT_OPT_SLIDE];
            ok = *s < 3;
            *s = ok ? SLIDE[*s] : 0;
            old.v[OLD(OP_MODEL)] = 0;
            old.magic = OPT7_MAGIC;
        }
    }
#endif
#if !PLAT_SMK37
    if (n > 0 && old.magic == OPT2_MAGIC) {    /* an OPT2 record: KNOB CC OUT goes in before the fine tuning, the rest stays */
        for (i = OLD(OP_FINE_END) - 2; i > OLD(OP_KNOB_CC); i--)
            old.v[i] = old.v[i - 1];
        old.v[OLD(OP_KNOB_CC)] = 0;
        old.magic = OPT3_MAGIC;
    }
    if (n > 0 && old.magic == OPT3_MAGIC) {    /* an OPT3 record (1.5, 1.6): CUTOFF MIN at the end, as the 303's */
        old.v[OLD(OP_FINE_END) - 1] = AT_OPT_DEFAULT[AT_OPT_CUT_MIN];
        old.magic = OPT4_MAGIC;
    }
    if (n > 0 && old.magic == OPT4_MAGIC) {    /* an OPT4 record (1.6.1): SLIDE TIME was 60, 120, 220 MS: 120, the default, is AUTO
                                                  (the same in A); SOUND MODEL at the end, A */
        static const uint8_t SLIDE[3] = {2, 0, 4};
        uint8_t *s = &old.v[OLD(OP_FINE) + AT_OPT_SLIDE];
        ok = *s < 3;
        *s = ok ? SLIDE[*s] : 0;
        old.v[OLD(OP_PATT)] = 1;
        old.v[OLD(OP_MODEL)] = 0;
        old.magic = OPT7_MAGIC;
    } else if (n == (int)((4u + OLD_N - 1u + 3u) & ~3u) && old.magic == OPT5_MAGIC) {   /* before PATTERN LOADS: SOUND MODEL was in its place */
        old.v[OLD(OP_MODEL)] = old.v[OLD(OP_PATT)];
        old.v[OLD(OP_PATT)] = 1;
        old.magic = OPT7_MAGIC;
        ok = 1;
    }
#endif
    if (!ok)
        return 0;
    opt.magic = OPT_MAGIC;
    opt.v[OP_COLOR] = old.v[OP_COLOR];
    opt.v[OP_CONTRAST] = opt.v[OP_SCENE] = old.v[OP_COLOR] == THEME_YELLOW;
    for (i = OP_SCENE + 1; i < OP_SEQ; i++)
        opt.v[i] = old.v[OLD(i)];
    opt.v[OP_SEQ] = 1;
#if PLAT_SMK37
    opt.volume = old.volume;
#endif
    return 1;
}
static void options_load(void)
{
    int i, n = plat_store_load(OBJ_OPTIONS, &opt, sizeof opt),
        ok = opt.magic == OPT_MAGIC ? n == (int)sizeof opt : n > 0 && opt.magic != OPT8_MAGIC && options_old(n);
    if (n == (int)((4u + OP_SEQ + PLAT_SMK37 + 3u) & ~3u) && opt.magic == OPT8_MAGIC) {   /* 1.7.2's: before SEQUENCER */
#if PLAT_SMK37
        opt.volume = opt.v[OP_SEQ];            /* (VOLUME was in its place) */
#endif
        opt.v[OP_SEQ] = 1;
        opt.magic = OPT_MAGIC;
        ok = 1;
    }
    for (i = 0; ok && i < OP_N; i++)
        ok = opt.v[i] < opt_count(i);
#if PLAT_SMK37
    ok = ok && opt.volume <= 100u;
#endif
    if (!ok)
        options_defaults();
#if PLAT_SMK37
    plat_master_set((uint32_t)opt.volume * 4096u / 100u);
#endif
}
static uint32_t midi_out_ch(void) { return opt.v[OP_MIDI_OUT] & 15u; }
#if PLAT_SMK37
/* What the render sends (the sequencer's notes, its clock, the locks' and the LFOs' CCs) goes out when it is due, not when
 * its block is computed: 256 samples come at once, and all in them left together (up to 5.8 ms early, a tempo that
 * trembled). One ring, the render in and the 10 kHz tick out, to USB and to the MIDI OUT jack (TO_USB is both) */
#define MO_N 64u
static struct { uint32_t t, pkt; } due_q[MO_N];
static volatile uint32_t due_w, due_r, due_j;   /* in; out to USB, to the jack. (Not mo_w, mo_r: the firmware is one unit with
                                                * the base's usb.c, and those are its own; the compiler says nothing.
                                                * tests/names.py looks) */
static uint32_t mo_t0, mo_off;                 /* the block's time, the chunk in it (samples) */
static uint8_t mo_on;                          /* in the render, its time known */
#ifdef PLAT_HOST
static uint32_t mo_now(void) { return plat_ms() * 1000u * PLAT_TICKS_PER_US; }
#else
static uint32_t mo_now(void) { return plat_ticks24(); }
#endif
#define MO_BLOCK 139320u                       /* APP_BLOCK samples in ticks */
static void mo_block(void)                     /* a block starts: a steady line through when they come */
{
    uint32_t now = mo_now();
    int32_t d = (int32_t)(now - (mo_t0 + MO_BLOCK));
    mo_t0 = d > (int32_t)MO_BLOCK || d < -(int32_t)MO_BLOCK ? now : mo_t0 + MO_BLOCK + (uint32_t)(d / 16);
    mo_off = 0;
    mo_on = 1;
}
static int mo_due(uint32_t r)
{
    int32_t d = (int32_t)(due_q[r % MO_N].t - mo_now());
    return r != due_w && (d <= 0 || d >= 3 * (int32_t)MO_BLOCK);
}
/* CLOCK OUT with the clock from the computer: it is passed on to the MIDI OUT jack, so what hangs from it follows too. Never
 * back to USB (it would go round). The render reads the messages a block at a time, up to 5.8 ms late: each clock goes out
 * a block after it came in, at the pace it had. A start goes at once, and before it what was waiting: the first step's note
 * is right behind, and a clock from before it would count as its first */
static struct { uint32_t t, pkt; } thru_q[MO_N];
static volatile uint32_t thru_w, thru_r;
static void clk_thru(uint32_t st, uint32_t t)  /* render */
{
    uint32_t w = thru_w, i;
    if (st != 0xF8u && st != 0xFAu && st != 0xFBu && st != 0xFCu)
        return;
    t += MO_BLOCK;
    if (st == 0xFAu || st == 0xFBu) {
        t = mo_now();
        for (i = thru_r; i != w; i++)
            thru_q[i % MO_N].t = t;
    }
    if (w - thru_r >= MO_N)
        return;
    thru_q[w % MO_N].t = t;
    thru_q[w % MO_N].pkt = 0x0Fu | st << 8;
    __asm volatile("" ::: "memory");
    thru_w = w + 1u;
}
static void thru_tick(void)
{
    while (thru_r != thru_w) {
        int32_t d = (int32_t)(thru_q[thru_r % MO_N].t - mo_now());
        if (d > 0 && d < 3 * (int32_t)MO_BLOCK)
            break;
        plat_midi_send(thru_q[thru_r % MO_N].pkt, TO_TRS);
        thru_r = thru_r + 1u;
    }
}
void app_tick_fast(void)                       /* the jack and the computer each at its pace: one that does not read holds nobody */
{
    thru_tick();                               /* (first: a start, then its note) */
#ifndef PLAT_HOST
    while (mo_due(due_j)) {
        plat_midi_send(due_q[due_j % MO_N].pkt, TO_TRS);
        due_j = due_j + 1u;
    }
#else
    due_j = due_w;
#endif
    while (mo_due(due_r)) {                     /* (not taken yet: the next tick, for 0.1 s) */
        if (!plat_midi_rt(due_q[due_r % MO_N].pkt) && mo_now() - due_q[due_r % MO_N].t < 100000u * PLAT_TICKS_PER_US)
            break;
        due_r = due_r + 1u;
    }
}
#endif
static void midi_put(uint32_t pkt)             /* main loop: at once; render: when it is due */
{
#if PLAT_SMK37
    if (mo_on && (pkt & 15u) == 0x0Bu && (due_w - due_r > MO_N - 16u || due_w - due_j > MO_N - 16u))
        return;                                /* nearly full: the last places are the notes' and the clock's */
    if (mo_on && due_w - due_r < MO_N && due_w - due_j < MO_N) {
        uint32_t w = due_w;
        due_q[w % MO_N].t = mo_t0 + mo_off * 5442u / 10u;
        due_q[w % MO_N].pkt = pkt;
        __asm volatile("" ::: "memory");
        due_w = w + 1u;
        return;
    }
#endif
    plat_midi_send(pkt, TO_USB);
}
static void midi_note_ch(uint32_t ch, int note, uint32_t vel)
{
    if (vel)
        midi_put(0x09u | (0x90u | ch) << 8 | (uint32_t)note << 16 | vel << 24);
    else
        midi_put(0x08u | (0x80u | ch) << 8 | (uint32_t)note << 16);
}
#if !PLAT_SMK37
static void midi_note_out(int note, uint32_t vel) { midi_note_ch(midi_out_ch(), note, vel); }   /* (vel 0: off) */
#endif
static uint8_t seq_ch;                         /* the channel the sequencer's note went out on: it ends there */
static void seq_note_out(int note, uint32_t vel)
{
    if (vel)
        seq_ch = (uint8_t)midi_out_ch();
    midi_note_ch(seq_ch, note, vel);
}
static void midi_rt_out(uint32_t st) { midi_put(0x0Fu | st << 8); }   /* clock, start, stop */
#ifdef PLAT_HOST
static uint32_t knob_cc_count;                 /* (the simulator's tests: how many the knobs sent) */
#endif
static void midi_cc_out(uint32_t cc, uint32_t v)   /* a control change to USB on the OPTIONS channel; main loop */
{
    midi_put(0x0Bu | (0xB0u | midi_out_ch()) << 8 | (cc & 127u) << 16 | (v & 127u) << 24);
}

/* random acid names: two words, at most 14 characters */
static const char *const NAME_A[] = {"ACID", "RUBBER", "TOXIC", "HYPER", "SQUELCH", "LASER", "MELTED", "ELECTRIC",
                                     "BUBBLE", "WOBBLY", "SILVER", "CHROME", "PLASTIC", "LIQUID", "NEON", "RAW",
                                     "TWISTED", "FUZZY", "BENT", "WARPED", "SNAKE", "JACKIN", "DIRTY", "COSMIC"};
static const char *const NAME_B[] = {"WORM", "LINE", "BASS", "JACK", "RAVE", "PULSE", "MELT", "DROP", "TRIP", "BLOB",
                                     "SNAKE", "SQUID", "LOOP", "TRAX", "BOX", "WAVE", "ZAP", "FROG", "GOO", "BUZZ",
                                     "SLIDE", "SMILE", "FIZZ", "CRAWL"};
static uint32_t name_rng = 0x303A303Au;
static void acid_name(char *out)
{
    uint32_t a, b, i, n = 0;
    const char *p;
    name_rng ^= name_rng << 13;
    name_rng ^= name_rng >> 17;
    name_rng ^= name_rng << 5;
    a = (name_rng >> 4) % (sizeof NAME_A / sizeof NAME_A[0]);
    b = (name_rng >> 12) % (sizeof NAME_B / sizeof NAME_B[0]);
    if (NAME_A[a][0] == NAME_B[b][0] && NAME_A[a][1] == NAME_B[b][1])
        b = (b + 1u) % (sizeof NAME_B / sizeof NAME_B[0]);   /* no "SNAKE SNAKE" */
    for (p = NAME_A[a]; *p && n < 14u; p++)
        out[n++] = *p;
    if (n < 13u)
        out[n++] = ' ';
    for (p = NAME_B[b]; *p && n < 14u; p++)
        out[n++] = *p;
    for (i = n; i < 15u; i++)
        out[i] = 0;
}

static at_voice_t voice;

/* ---------------------------------------------- main loop -> render queue --- */
enum { EV_NOTE_ON, EV_NOTE_OFF, EV_PARAM, EV_PANIC, EV_PLAY, EV_GENERATE, EV_MUTATE, EV_UNDO, EV_REGROW,
       EV_ROOT, EV_FX, EV_EDIT, EV_LOAD, EV_APPLY, EV_OPTION, EV_LOCK, EV_CHORD, EV_EUCLID, EV_CHAIN, EV_CLEAR, EV_SAVED, EV_DROP, EV_UNSAVED,
       EV_RUN, EV_LIVE, EV_SCALE, EV_LOOP };                       /* (the SMK-37's LIVE REC) */
/* the editor's operations (EV_EDIT: a = step, b = op | value << 8). ED_SETGATE and ED_SETART set a step as given (the
 * web editor's STEP_SET); ED_KEEP on op: the same edit as the one before it, so UNDO goes back past both */
enum { ED_NOTE, ED_GATE, ED_ACC, ED_SLIDE, ED_OCT, ED_SEMI, ED_ARTIC, ED_SETGATE, ED_SETART,
       ED_SETACC, ED_SETSLD };                 /* (the SMK-37's pad + K7 / K8: the accent or the slide alone) */
#define ED_KEEP 0x80u
#define ED_TAKE 0x40u                          /* played in SEQ REC or LIVE REC: its pitch is the player's, but DENSITY can thin it and
                                                  its accent and slide are still ACCENTS' and SLIDES' */
#define QN 64u
static uint32_t q[QN];
static volatile uint32_t q_w, q_r;
static void post(uint32_t kind, uint32_t a, uint32_t b)
{
    uint32_t w = q_w;
    if (w - q_r >= QN)
        return;
    q[w % QN] = kind | (a & 0xFFu) << 8 | (b & 0xFFFFu) << 16;
    q_w = w + 1u;
}

/* ------------------------------------------------- the held notes (render) --- */
#define NHELD 16
static int8_t held[NHELD];
static uint8_t nheld;
static volatile int32_t ui_note = -1;
static volatile uint8_t ui_accent, ui_slide;

static volatile int8_t sq_xpose;               /* the SMK-37's keys while it runs: semitones over the pattern, -12..+24
                                                  (C4 none); not saved, as a 303's transpose is not part of the pattern */
#if PLAT_SMK37
/* the owner's tunings, USER 1..8 of the scales: a pitch a key, made by the web editor from a file of theirs (.scl, .tun). The
 * eight are in one sector of PLAT_XDATA1, with a pair to write the next in, and are read where they are, as BANK B's presets */
typedef struct { char name[15]; uint8_t used; uint16_t c[128]; } tune_t;   /* c: fifths of a cent over MIDI note 0 */
#define TUNES (ACID_SCALES_LEN - ACID_USER)
static volatile int8_t tune_cur = -1;          /* the current sector, -1 none */
static const tune_t *tune_at(int i)            /* 0: empty */
{
    const tune_t *t;
    int c = tune_cur;
    if (c < 0 || i < 0 || i >= TUNES)
        return 0;
    t = (const tune_t *)(const void *)(plat_data(0xB2000u + (uint32_t)c * 0x1000u) + 64) + i;
    return t->used ? t : 0;
}
#endif
static float scale_cents(int note)             /* in semitones: the scale's own tuning, by the note's place over the root */
{
    const acid_scale_t *sc = &ACID_SCALES[set.scale];
#if PLAT_SMK37
    const tune_t *tu = tune_at(set.scale - ACID_USER);
    if (tu && note >= 0 && note < 128)         /* a pitch a key: ROOT and the transpose move along its keys */
        return (float)tu->c[note] * 0.002f - (float)note;
#endif
    int pc = ((note - set.root - sq_xpose) % 12 + 12) % 12, i;
    for (i = 0; i < sc->n; i++)
        if (sc->s[i] == pc)
            return (float)sc->c[i] * 0.01f;
    return 0.0f;
}
static void voice_follow(int accent)
{
    if (nheld) {
        int note = held[nheld - 1];
        ui_slide = (uint8_t)voice.gate;
        voice.detune = scale_cents(note);
        at_gate(&voice, 1, note, accent, 0);
        ui_note = note;
        ui_accent = (uint8_t)accent;
    } else {
        at_gate(&voice, 0, voice.held_note < 0 ? 36 : voice.held_note, 0, 0);
        ui_note = -1;
        ui_accent = ui_slide = 0;
    }
}
static void held_on(int note, uint32_t vel)
{
    uint32_t i, j;
    for (i = j = 0; i < nheld; i++)
        if (held[i] != note)
            held[j++] = held[i];
    nheld = (uint8_t)j;
    if (nheld == NHELD) {
        for (i = 1; i < NHELD; i++)
            held[i - 1] = held[i];
        nheld--;
    }
    held[nheld++] = (int8_t)note;
    voice_follow(vel >= ACCENT_VEL);
}
static void held_off(int note)
{
    uint32_t i, j, top = nheld && held[nheld - 1] == note;
    for (i = j = 0; i < nheld; i++)
        if (held[i] != note)
            held[j++] = held[i];
    nheld = (uint8_t)j;
    if (top || !nheld)
        voice_follow(0);
}

/* ----------------------------------------------------- the sequencer (render) --- */
/* Atek303Seq::process, step by step: the clock, then gate, tie and slide from the grid. */
static struct {
    acid_grid_t grid;
    acid_pattern_t undo;
    uint32_t undo_counter;
    uint8_t has_undo;
    volatile uint8_t running;
    volatile uint8_t step;
    uint8_t started;                           /* the first step is under way */
    uint8_t ext;                               /* following MIDI clock */
    uint8_t ticks;                             /* MIDI clock ticks into this step (clk_len a step) */
    uint32_t ext_last;                         /* render samples at the last sixteenth from MIDI clock */
    float ext_p;                               /* MIDI clock: a sixteenth's length, smoothed (samples; 0: not yet) */
    uint32_t clk_steps, fired;                 /* MIDI clock: the steps it asked for since the start, the steps played */
    uint32_t due;                              /* MIDI clock: when the step held for CLK OFFSET plays (samples) */
    uint8_t due_on;
    uint32_t now;                              /* samples since boot (render) */
    float step_time, period;                   /* seconds: into the step, and its length */
    float sw, sn;                              /* SWING: how late this step and the next start, in ticks */
    float t16;                                 /* ... a sixteenth's: the tempo, whatever RATE a step has */
    uint32_t tick0;                            /* where the step began, in ticks (24 a quarter) since PLAY */
    uint8_t len;                               /* ... and its ticks: RATE's, or fewer to be back on its grid */
    uint32_t clk_t0;                           /* the same two on the MIDI clock's side (CLK OFFSET plays before or after it) */
    uint8_t clk_len;
    uint8_t m_ticks, m_n;                      /* MIDI clock: the sixteenth being measured */
    uint8_t was_gate;
    uint8_t out_note;                          /* the sequencer's note sounding on MIDI out, + 1 (0: none) */
    uint8_t out_ticks;                         /* MIDI clock out: the ticks sent into this step (len a step) */
} sq;
static volatile uint32_t midi_count;

/* DENSITY, RANGE, ACCENTS and SLIDES change only what they are for, on the pattern there is (smk_regrow), on both boards; the
 * FM-1 has no step locks and no empty pattern. Its EUCLID grows again from the seed, as it is made there */
#define SEQ_KEEPS 1
/* the scales: a menu of its own (SCALE; SEL on the FM-1), 46 of them and, on the SMK-37, the owner's eight. Some are tuned away from the
 * semitones: scale_cents gives the voice how far, for the line and for the keys alike (MIDI out has the nearest semitone) */
#if PLAT_SMK37
#define SCALES_N ACID_SCALES_LEN
#else
#define SCALES_N ACID_USER
#endif
#define SCALE_CROM(v) ((v) == ACID_CROM || (v) >= ACID_USER)
static const char *const SCALE_NAME[ACID_USER] = {
    "ACID PENTATONIC", "MINOR", "PHRYGIAN", "HARMONIC MINOR", "DORIAN", "BLUES", "MAJOR", "CHROMATIC", "LYDIAN",
    "MIXOLYDIAN", "LOCRIAN", "MAJOR PENTATONIC", "MAJOR BLUES", "MELODIC MINOR", "PHRYGIAN DOMINANT",
    "DOUBLE HARMONIC", "HUNGARIAN MINOR", "NEAPOLITAN MINOR", "UKRAINIAN DORIAN", "LYDIAN DOMINANT", "ALTERED",
    "HARMONIC MAJOR", "WHOLE TONE", "DIMINISHED H-W", "DIMINISHED W-H", "AUGMENTED", "HIRAJOSHI", "IN SEN", "IWATO",
    "KUMOI", "EGYPTIAN", "PROMETHEUS", "TRITONE", "ENIGMATIC", "MINOR TRIAD", "MINOR 7TH", "RAST", "BAYATI", "SABA",
    "JUST MAJOR", "JUST MINOR", "PYTHAGOREAN", "HARMONICS 8-15", "SEPTIMAL BLUES", "5 EQUAL", "7 EQUAL"};
static const uint8_t SCALE_ORDER[ACID_SCALES_LEN] = {   /* the menu's */
    7, 0, 5, 34, 35, 1, 4, 2, 10, 6, 8, 9, 3, 13, 16, 17, 18, 21, 11, 12, 19, 14, 15, 30, 26, 27, 28, 29, 20, 22, 23,
    24, 25, 32, 31, 33, 36, 37, 38, 39, 40, 41, 43, 42, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53};
static const struct { uint8_t at; const char *name; } SCALE_GROUP[] = {
    {0, "ALL"}, {1, "ACID"}, {5, "MODES"}, {12, "MINOR"}, {17, "MAJOR"}, {21, "EAST"}, {28, "TENSE"}, {36, "MICRO"}, {46, "USER"}};
static int scale_pos(int v)                    /* its place in the menu */
{
    int i = 0;
    while (i < SCALES_N - 1 && SCALE_ORDER[i] != v)
        i++;
    return i;
}
static volatile int8_t scale_want = -1;        /* chosen, on its way to the render */
static int scale_now(void) { int w = scale_want; return w >= 0 ? w : set.scale; }
/* RATE: how long a step lasts (the SMK-37's F4 in the sequencer, SEQ + < >; the FM-1's SEQ page). It is the
 * pattern's and is kept with it. The tempo is the same: the delay, the LFOs and the MIDI clock out do not follow it. A
 * step always ends on its RATE's grid from PLAY, so turned while it plays the line comes back in time by itself: a
 * shorter step cuts the one there is, a longer one begins with the next */
#define RATES 8
#define RATE_16 5
static const char *const RATE_NAME[RATES] = {"1 BAR", "1/2", "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32"};
static const uint8_t RATE_TICKS[RATES] = {96, 48, 24, 12, 8, 6, 4, 3};
static int rate_get(void) { int v = (set.pattern.rate & 7u) ^ RATE_16; return v < RATES ? v : RATE_16; }   /* (kept so that 0 is 1/16) */
static uint32_t rate_ticks(void) { return RATE_TICKS[rate_get()]; }
/* SWING (SEQ + K1; the FM-1's SEQ page): of each two steps from PLAY, how much of their time the first has: 50 % straight .. 75, 66 a triplet's. The
 * second one starts late and is that much shorter; steps of 1/8, 1/16 and 1/32 only. It is the pattern's, in RATE's byte.
 * The grid (tick0, len) stays straight, and the MIDI clock out and the LFOs with it: only the notes move */
#define SWING_N 25
static int swing_get(void) { int v = set.pattern.rate >> 3; return v > SWING_N ? SWING_N : v; }   /* over 50 */
static float swing_ticks(uint32_t t0)          /* how late the step on tick t0 starts */
{
    uint32_t k = rate_ticks();
    if (k > 12u || k == 8u || k == 4u || t0 % k || !(t0 / k & 1u))
        return 0.0f;
    return (float)(k * (uint32_t)swing_get()) * (1.0f / 50.0f);
}
static uint8_t step_ticks(uint32_t t0) { uint32_t k = rate_ticks(); return (uint8_t)(k - t0 % k); }
static uint8_t step_cut(uint32_t t0, uint32_t len, uint32_t at)   /* `at` ticks into it: its end, sooner if RATE is shorter now */
{
    uint32_t k = rate_ticks(), e = (t0 + at) / k * k + k - t0;
    return (uint8_t)(e < len ? e : len);
}
static void step_len(uint8_t len)
{
    sq.len = len;
    sq.sn = swing_ticks(sq.tick0 + len);
    sq.period = sq.t16 * (((float)len + sq.sn - sq.sw) / 6.0f);
}
static void step_t16(float t, int keep)        /* the tempo is another: the step goes on from the same place in it */
{
    if (keep && sq.t16 > 0.0f && t != sq.t16)
        sq.step_time *= t / sq.t16;
    sq.t16 = t;
    step_len(sq.len);
}
#if SEQ_KEEPS
/* the steps, beside the pattern (render): what the hand set, which DENSITY / ACCENTS / SLIDES then leave be,
 * and the SMK-37's step locks: a value of a voice knob for that step alone (0..200, LOCK_NONE: the knob's). In RAM only, a trial:
 * no preset carries them; a new pattern or a preset clears them, UNDO brings them back with the step */
#define LOCK_NONE 255u
#define LOCK_ABS 0x80u                         /* EV_LOCK, b = param | value << 8: the value itself, not detents + 64 */
#define LOCK_CLEAR 0x3Fu                       /* EV_LOCK's param: every lock of the step goes */
#define LOCK_ALL 0xFFu                         /* EV_LOCK's step: that param's lock goes from every step */
/* what can be locked: the voice's knobs, then the effects', LOW CUT and the two LFOs' */
#define LK_FX AT_NPARAMS
#define LK_CUT (LK_FX + FX_NPARAMS)
#define LK_LFO (LK_CUT + 1)
#define NLOCKS (LK_LFO + 8)
typedef char locks_fit[NLOCKS <= 32 ? 1 : -1];   /* (a bit each in smk.c6_done; LOCK_CLEAR is over them) */
#define LOCK_KEEP 0x40u                        /* the same edit as the one before (as ED_KEEP) */
enum { HAND_NOTE = 1, HAND_ACC = 2, HAND_SLIDE = 4,
       WAIT_ACC = 8, WAIT_SLIDE = 16, WAIT_HAND = 32,
       WAIT_TIE = 64,        /* what waits on a rest: a hit's accent and slide, the step's note by hand, a tie (DENSITY) */
       WAS_REST = 128 };                       /* a rest DENSITY went down over: coming back it is one */
typedef struct {
    uint8_t hand[ACID_MAX_STEPS];
    uint8_t lock[ACID_MAX_STEPS][NLOCKS];
    uint8_t wait[ACID_MAX_STEPS];              /* the note of a step EUCLID or DENSITY made a rest, semitones + 25 (0: none), for when it has one again */
    uint16_t gone[ACID_MAX_STEPS];             /* DENSITY took it: from what value, per mille + 1 (0: it did not) */
    uint8_t scale;                             /* (in the undo copy: the scale its pattern was in, */
    uint32_t take[2];                          /* a bit a step: ED_TAKE's */
    uint8_t blank, rot, len;                   /* SET_BLANK, EUCLID's rotation, and STEPS if the change moved them) */
} smk_steps_t;
/* EUCLID is a way to write the steps, not another pattern: HITS, STEPS and ROTATE lay the gates there and
 * then, and the ring on screen is the sequencer's own steps, whoever wrote them (EUCLID, CHORD, a pad, a mutation) */
static uint8_t euc_rot;                        /* EUCLID's rotation */
static uint8_t euc_k = 5;                      /* the hits asked for (STEPS may leave room for fewer) */
#define SET_BLANK 4u                           /* set.locked bit 2: no notes at all (a pattern always keeps one) */
static smk_steps_t steps, steps_undo;
static uint8_t tur_at, tur_has, tur_on;
#define TUR_MAX 16
#define TUR_ALL (TUR_MAX + 1)
enum { TUR_LOCK, TUR_NOTES, TUR_RANGE, TUR_N };
static volatile uint8_t tur[TUR_N] = {100, TUR_ALL, 50};
static int8_t gen_scale = -1;                  /* a note out of the scale made the pattern CROM: the scale it had, which
                                                  the generator goes on using; -1 none */
static uint32_t lfo_n;                         /* sixteenths since PLAY, for the LFOs */
static float lfo_at;                           /* ... and into this one, 0..1 */
static int16_t lock_step = -1;                 /* the step whose locks sound: the last note's, until the next */
static void locks_note(int st);
static void steps_clear(void)
{
    int i, k;
    for (i = 0; i < ACID_MAX_STEPS; i++) {
        steps.hand[i] = steps.wait[i] = 0;
        steps.gone[i] = 0;
        for (k = 0; k < NLOCKS; k++)
            steps.lock[i][k] = LOCK_NONE;
    }
    steps.take[0] = steps.take[1] = 0;
    lock_step = -1;
}
static int step_locked(int st)
{
    int k;
    for (k = 0; k < NLOCKS; k++)
        if (steps.lock[st][k] != LOCK_NONE)
            return 1;
    return 0;
}
static void steps_mark(void)                   /* with every sq.undo = ... */
{
    steps_undo = steps;
    steps_undo.scale = set.scale;
    steps_undo.blank = set.locked & SET_BLANK;
    steps_undo.rot = euc_rot;
    steps_undo.len = 0;
}
static int undo_mark(const acid_pattern_t *p, uint32_t counter)   /* REC comes back to p (render); 0: it goes on to where it did */
{
    if (tur_on && sq.has_undo && (tur[TUR_LOCK] < 100 || tur[TUR_NOTES] != TUR_ALL))
        return 0;                              /* TURING is changing the line: what REC brings back is the one before it */
    tur_on = 0;
    sq.undo = *p;
    sq.undo_counter = counter;
    steps_mark();
    sq.has_undo = 1;
    return 1;
}
/* the loop (SEQ held + two pads, or two white keys): the line goes round between two of its steps. STEPS and the pattern are as they were, and
 * the line goes on underneath: let go of, it is where it would be, and what waits for the pattern's end waits for its own.
 * Not kept with the pattern; another one coming in ends it */
static volatile uint8_t loop_a, loop_e;        /* its first step, and the one after its last; 0: none */
static uint8_t loop_in, line_step;             /* the step playing is the loop's; the line's own, meanwhile */
static uint8_t step_jump;                      /* it did not follow the one before (into the loop, round it, out of it) */
static int seq_top(void) { return set.steps < 1 ? 1 : set.steps > ACID_MAX_STEPS ? ACID_MAX_STEPS : set.steps; }
static int loop_on(void) { return loop_e && loop_a < seq_top(); }
static int loop_last(void) { return loop_e > seq_top() ? seq_top() - 1 : loop_e - 1; }
static int seq_after(int n)                    /* the step that plays after this one */
{
    if (loop_on())
        return sq.step < loop_a || sq.step >= loop_last() ? loop_a : sq.step + 1;
    return ((loop_in ? line_step : sq.step) + 1) % n;
}
static int euc_count(void)                     /* the notes struck in the loop */
{
    int i, k = 0;
    for (i = 0; i < seq_top(); i++)
        k += sq.grid.gate[i] && !sq.grid.tie[i];
    return k;
}
static int euc_hit(int i, int k, int n, int rot)   /* k hits in n steps, as even as can be, turned rot: step i, one? */
{
    int s = ((i - rot) % n + n) % n;
    return (s * k) % n < k;
}
static void euc_find(void)                     /* a pattern loaded: if it is EUCLID's, its rotation (else 0) */
{
    int i, rot, n = seq_top(), k = euc_count();
    euc_k = (uint8_t)k;
    for (rot = 0; rot < n; rot++) {
        for (i = 0; i < n && euc_hit(i, k, n, rot) == (sq.grid.gate[i] && !sq.grid.tie[i]); i++)
            ;
        if (i == n)
            break;
    }
    euc_rot = (uint8_t)(rot < n ? rot : 0);
}
#endif

static acid_params_t gen_params(void)
{
    acid_params_t p;
    acid_params_default(&p);
    p.steps = ACID_MAX_STEPS;
    p.scale = set.scale;
    p.density = fm_maxf(0.05f, set.seqk[SQ_DENSITY]);
    p.accent = set.seqk[SQ_ACCENT];
    p.slide = set.seqk[SQ_SLIDE];
    p.range = set.seqk[SQ_RANGE];
    p.tie = 0.4f;
    return p;
}
static volatile uint32_t grid_version;
#ifdef PLAT_HOST
static acid_grid_t sq_before, mark_grid;       /* the tests: the grid before the last change; "mark"'s */
#endif
static void seq_render_grid(void)
{
#ifdef PLAT_HOST
    sq_before = sq.grid;
#endif
    acid_render(&set.pattern, &sq.grid);
    if (set.locked & SET_BLANK) {
        int st;
        for (st = 0; st < ACID_MAX_STEPS; st++)
            sq.grid.gate[st] = sq.grid.tie[st] = sq.grid.accent[st] = sq.grid.slide[st] = 0;
    }
    grid_version++;
}
/* the two generators: the acid one of the ATEK303 SEQ and the riffs, by turns; a pattern stays with its own */
static void gen_line(acid_pattern_t *pat, const acid_params_t *p, uint32_t seed, int version)
{
    if (version >= 6)
        acid_generate_riff(pat, p, seed, version);
    else
        acid_generate(pat, p, seed);
}
static uint32_t seed_entropy;
static volatile uint8_t pend_gen;              /* SEQ while running: the new pattern waits for the next bar (2: a new
                                                  seed even with LOCK, the generator having changed) */
static uint8_t pend_mut, pend_lo;              /* mutations waiting: a bit a layer (0: them all); the page the last was for */
static void pend_off(void) { pend_gen = pend_mut = 0; }
static void seq_generate(int new_seed)
{
    static uint32_t last_chars;                /* the characters of the last riffs, + 1, four bits each */
    static uint8_t riff_next = 1;
    acid_params_t p = gen_params();
    uint32_t seed = set.pattern.seed;
    int version = set.pattern.algorithm_version, i, c = 0;
    tur_has = tur_on = 0;                      /* (TURING goes on, with the new line's notes) */
    if (new_seed) {
        version = riff_next ? 7 : 5;
        riff_next ^= 1u;
        for (i = 0; i < 40; i++) {
            seed_entropy = seed_entropy * 1664525u + 1013904223u + sq.now;
            seed = seed_entropy ? seed_entropy : 1u;
            c = acid_riff_character(seed) + 1;
            if (version == 5 || (c != (int)(last_chars & 15u) && c != (int)(last_chars >> 4 & 15u) && c != (int)(last_chars >> 8 & 15u)
                                 && c != (int)(last_chars >> 12 & 15u)))
                break;                         /* (a riff: not of the character of any of the four before it) */
        }
        if (version != 5)
            last_chars = last_chars << 4 | (uint32_t)c;
    }
#if SEQ_KEEPS
    if (gen_scale >= 0 && set.scale == ACID_CROM) {   /* the scale back, for the new pattern */
        set.scale = (uint8_t)gen_scale;
        p.scale = set.scale;
    }
    gen_scale = -1;
    steps_clear();
#endif
    gen_line(&set.pattern, &p, seed, version);
    set.locked &= (uint8_t)~(SET_EUCLID | SET_BLANK);
    euc_rot = 0;
    set.mutation_counter = 0;
    sq.has_undo = 0;
    seq_render_grid();
}
#if SEQ_KEEPS
static uint32_t step_hash(uint32_t seed, uint32_t st)   /* a step's own chance, 0..255: the same for a seed */
{
    uint32_t h = (seed ^ st * 0x9E3779B9u) * 0x85EBCA6Bu;
    h ^= h >> 13;
    h *= 0xC2B2AE35u;
    return h >> 24;
}
/* the steps as they are to be, into the pattern */
static void seq_from_grid(const acid_grid_t *g)
{
    int st, any = 0;
    for (st = 0; st < set.pattern.time_length; st++)
        any |= g->gate[st];
    acid_import(&set.pattern, g, set.pattern.time_length, set.pattern.seed, set.pattern.algorithm_version >= 6 ? set.pattern.algorithm_version : 3);
    acid_sanitize_ex(&set.pattern, set.scale, 1);   /* the player's slides stay, valid or not */
    set.locked = (uint8_t)((set.locked & ~SET_BLANK) | (any ? 0u : SET_BLANK));
    seq_render_grid();
}
/* the seed's tune: a note for every step, with its accent and slide. gate: the steps the generator itself plays (tie as
 * it holds them); the others' notes come from the same seed at full density */
static acid_grid_t tune;
static void tune_make(void)
{
    static acid_pattern_t t;
    static acid_grid_t full;
    acid_params_t p = gen_params();
    int st, crom = set.scale == ACID_CROM && gen_scale >= 0;
    if (crom)
        p.scale = gen_scale;
    gen_line(&t, &p, set.pattern.seed, set.pattern.algorithm_version);
    acid_render(&t, &tune);
    p.density = 1.0f;
    p.tie = 0.0f;
    gen_line(&t, &p, set.pattern.seed, set.pattern.algorithm_version);
    acid_render(&t, &full);
    for (st = 0; st < ACID_MAX_STEPS; st++) {
        if (!tune.gate[st] || tune.tie[st]) {
            tune.deg[st] = full.deg[st];
            tune.oct[st] = full.oct[st];
            tune.accent[st] = (float)step_hash(set.pattern.seed, (uint32_t)st) < 230.0f * set.seqk[SQ_ACCENT];
            tune.slide[st] = (float)step_hash(set.pattern.seed, (uint32_t)st + 64u) < 200.0f * set.seqk[SQ_SLIDE];
        }
        if (crom) {
            int semi = acid_semi_of(tune.deg[st], tune.oct[st], p.scale), pc = ((semi % 12) + 12) % 12;
            tune.deg[st] = (int8_t)pc;
            tune.oct[st] = (int8_t)((semi - pc) / 12);
        }
    }
}
/* DENSITY never writes over a note: from was to now (per mille), the steps the seed has only over now go, and wait on their
 * rest with their note, accent, slide and tie (their locks stay); back up, they return as they went, and those that were
 * rests are rests: at the same value, the same steps. Past it, the seed's notes come in. The loop keeps one, always */
static int degree_of(int semi, int *d, int *o);
static int density_now(void) { return (int)(set.seqk[SQ_DENSITY] * 1000.0f + 0.5f); }
static void density_less(acid_grid_t *g, const uint8_t *had, int was)
{
    int st, n = seq_top(), first = -1, left = 0;
    for (st = 0; st < ACID_MAX_STEPS; st++) {
        int hand = steps.hand[st];
        if (!g->gate[st]) {
            if (had[st] && !tune.gate[st] && !steps.gone[st])
                steps.hand[st] |= WAS_REST;
            continue;
        }
        if (((hand & HAND_NOTE) && !(steps.take[st >> 5] >> (st & 31) & 1u)) || (tune.gate[st] && !(g->tie[st] && (!st || !g->gate[st - 1])))) {
            left |= st < n;
            continue;
        }
        if (first < 0 && st < n && !g->tie[st])
            first = st;
        steps.wait[st] = (uint8_t)(acid_semi_of(g->deg[st], g->oct[st], set.scale) + 25);
        steps.gone[st] = (uint16_t)(was + 1);
        steps.hand[st] = (uint8_t)((hand & (HAND_ACC | HAND_SLIDE)) | (hand & HAND_NOTE ? WAIT_HAND : 0) | (g->accent[st] ? WAIT_ACC : 0)
                                   | (g->slide[st] ? WAIT_SLIDE : 0) | (g->tie[st] ? WAIT_TIE : 0));
        g->gate[st] = g->tie[st] = g->accent[st] = g->slide[st] = 0;
    }
    if (!left && first >= 0) {                 /* (its note is still in g) */
        int hand = steps.hand[first];
        g->gate[first] = 1;
        g->accent[first] = (hand & WAIT_ACC) != 0;
        g->slide[first] = (hand & WAIT_SLIDE) != 0;
        steps.hand[first] = (uint8_t)((hand & (HAND_ACC | HAND_SLIDE)) | (hand & WAIT_HAND ? HAND_NOTE : 0));
        steps.wait[first] = 0;
        steps.gone[first] = 0;
    }
}
static void density_more(acid_grid_t *g, const uint8_t *had, int now)
{
    int st, d, o;
    for (st = 0; st < ACID_MAX_STEPS; st++) {
        int hand = steps.hand[st], held = st && g->gate[st - 1], gone = steps.gone[st];
        if (g->gate[st] || (hand & HAND_NOTE))
            continue;
        if (gone ? !tune.gate[st] && now + 1 < gone : !tune.gate[st] || had[st])
            continue;
        if (!gone && (hand & WAS_REST)) {
            steps.hand[st] = (uint8_t)(hand & ~WAS_REST);
            continue;
        }
        if (steps.wait[st] && degree_of((int)steps.wait[st] - 25, &d, &o)) {
            if ((hand & WAIT_TIE) && !held)
                continue;                      /* (the note it held is not there) */
            g->deg[st] = (int8_t)d;
            g->oct[st] = (int8_t)o;
            g->tie[st] = (hand & WAIT_TIE) != 0;
            g->accent[st] = (hand & WAIT_ACC) != 0;
            g->slide[st] = (hand & WAIT_SLIDE) != 0;
        } else {
            g->deg[st] = tune.deg[st];
            g->oct[st] = tune.oct[st];
            g->tie[st] = tune.tie[st] && held;
            g->accent[st] = tune.accent[st] && !g->tie[st];
            g->slide[st] = tune.slide[st] && !g->tie[st];
        }
        g->gate[st] = 1;
        steps.wait[st] = 0;
        steps.gone[st] = 0;
        steps.hand[st] = (uint8_t)((hand & (HAND_ACC | HAND_SLIDE)) | (hand & WAIT_HAND ? HAND_NOTE : 0));
    }
}
/* a pattern knob rested: DENSITY (1, from was) takes steps out or puts them back; ACCENTS (2), SLIDES (4) and RANGE (8: the
 * notes' pitch) change only that, on the notes there are and those that wait, whoever wrote them. What the hand set stays */
static void smk_regrow(int what, int was)
{
    static acid_grid_t g;
    static uint8_t had[ACID_MAX_STEPS];        /* the seed's steps at was */
    int st, now = density_now(), moved = (what & 1) && now != was;
    if (moved) {
        static acid_pattern_t t;
        acid_params_t p = gen_params();
        p.density = fm_maxf(0.05f, (float)was / 1000.0f);
        if (set.scale == ACID_CROM && gen_scale >= 0)   /* as tune_make: the seed's steps are its own scale's */
            p.scale = gen_scale;
        gen_line(&t, &p, set.pattern.seed, set.pattern.algorithm_version);
        for (st = 0; st < ACID_MAX_STEPS; st++)
            had[st] = t.time[st] != ACID_REST;
    }
    tune_make();
    g = sq.grid;
    undo_mark(&set.pattern, set.mutation_counter);
    for (st = 0; st < ACID_MAX_STEPS; st++) {
        int hand = steps.hand[st];
        if (!g.gate[st] && steps.wait[st]) {
            if ((what & 8) && !(hand & WAIT_HAND))
                steps.wait[st] = (uint8_t)(acid_semi_of(tune.deg[st], tune.oct[st], set.scale) + 25);
            if ((what & 2) && !(hand & (HAND_ACC | WAIT_TIE)))
                hand = (hand & ~WAIT_ACC) | (tune.accent[st] ? WAIT_ACC : 0);
            if ((what & 4) && !(hand & (HAND_SLIDE | WAIT_TIE)))
                hand = (hand & ~WAIT_SLIDE) | (tune.slide[st] ? WAIT_SLIDE : 0);
            steps.hand[st] = (uint8_t)hand;
            continue;
        }
        if ((what & 8) && !(hand & HAND_NOTE)) {
            g.deg[st] = tune.deg[st];
            g.oct[st] = tune.oct[st];
        }
        if (!g.gate[st] || g.tie[st]) {
            g.accent[st] = g.slide[st] = 0;
            continue;
        }
        if ((what & 2) && !(hand & HAND_ACC))
            g.accent[st] = tune.accent[st];
        if ((what & 4) && !(hand & HAND_SLIDE))
            g.slide[st] = tune.slide[st];
    }
    if (moved && now < was)
        density_less(&g, had, was);
    else if (moved)
        density_more(&g, had, now);
    seq_from_grid(&g);
}
/* EUCLID's three (EV_EUCLID): HITS and STEPS lay the loop's gates again and deal the same hits to them, each with its
 * note, accent, slide and locks (euc_deal); ROTATE turns the loop as it is */
enum { EUC_HITS, EUC_STEPS, EUC_ROTATE };
static void euc_lay(acid_grid_t *g, int k, int n)   /* (after tune_make) */
{
    int st;
    for (st = 0; st < n; st++) {
        if (!euc_hit(st, k, n, euc_rot))
            g->gate[st] = g->tie[st] = g->accent[st] = g->slide[st] = 0;
        else if (!g->gate[st] || g->tie[st]) {
            g->gate[st] = 1;
            g->tie[st] = 0;
            g->deg[st] = tune.deg[st];
            g->oct[st] = tune.oct[st];
            g->accent[st] = tune.accent[st];   /* (CHORD's; HITS and STEPS put their own: euc_deal) */
            g->slide[st] = tune.slide[st];
        }
    }
}
#if PLAT_SMK37
static void seq_clear(int keep)                /* SEQ + RESET: every step a rest, its note, lock and marks gone; the length stays */
{
    static acid_grid_t g;
    int st;
    if (!keep) {
        undo_mark(&set.pattern, set.mutation_counter);
    }
    g = sq.grid;
    for (st = 0; st < ACID_MAX_STEPS; st++) {
        g.gate[st] = g.tie[st] = g.accent[st] = g.slide[st] = 0;
        g.deg[st] = 0;
        g.oct[st] = 0;
    }
    steps_clear();
    euc_k = 0;
    seq_from_grid(&g);
}
#endif
/* the steps in the order their locks are dealt: the loop's hits first, then the others. HITS and STEPS deal the same hand
 * to the new ring, so the first hit's locks stay the first hit's, and those with no hit wait and come back with one */
static void euc_order(const acid_grid_t *g, int n, uint8_t *o)
{
    int st, k = 0, pass;
    for (pass = 0; pass < 2; pass++)
        for (st = 0; st < ACID_MAX_STEPS; st++)
            if ((st < n && g->gate[st] && !g->tie[st]) == !pass)
                o[k++] = (uint8_t)st;
}
static int degree_of(int semi, int *d, int *o);
/* the hits of g, as they are in n0 steps, dealt to k hits in n: a hit keeps its place in the order, and with it its accent,
 * slide, locks and what the hand set of them. Those with no hit left wait on the rests, and come back in the same order; a
 * hit that never was has no accent and no slide (ACCENTS and SLIDES, or the hand, put them). The notes are the steps':
 * a step that goes on keeps its note, one that comes back has the one it had, a new one the seed's */
static void euc_deal(acid_grid_t *g, int k, int n0, int n)
{
    static PLAT_POOL struct { uint8_t hit, hand, acc, slide, lock[NLOCKS]; } h[ACID_MAX_STEPS];
    static uint8_t from[ACID_MAX_STEPS], to[ACID_MAX_STEPS];
    static acid_grid_t was;
    int i, j, d, o;
    was = *g;
    euc_order(g, n0, from);
    for (i = 0; i < ACID_MAX_STEPS; i++) {
        int st = from[i], hand = steps.hand[st], hit = g->gate[st] && !g->tie[st];
        /* (past the loop's end: the generator's accents are not hits' of this ring; the hand's are) */
        h[i].acc = hit ? g->accent[st] && (st < n0 || (hand & HAND_ACC)) : (hand & WAIT_ACC) != 0;
        h[i].slide = hit ? g->slide[st] && (st < n0 || (hand & HAND_SLIDE)) : (hand & WAIT_SLIDE) != 0;
        h[i].hand = (uint8_t)(hand & (HAND_ACC | HAND_SLIDE));
        for (j = 0; j < NLOCKS; j++)
            h[i].lock[j] = steps.lock[st][j];
    }
    tune_make();
    euc_lay(g, k, n);
    euc_order(g, n, to);
    for (i = 0; i < ACID_MAX_STEPS; i++) {
        int st = to[i], hit = was.gate[st] && !was.tie[st], own = steps.hand[st];
        for (j = 0; j < NLOCKS; j++)
            steps.lock[st][j] = h[i].lock[j];
        if (i < k) {
            g->accent[st] = h[i].acc;
            g->slide[st] = h[i].slide;
            steps.hand[st] = (uint8_t)(h[i].hand | (hit ? own & HAND_NOTE : own & WAIT_HAND ? HAND_NOTE : 0));
            if (!hit && steps.wait[st] && degree_of((int)steps.wait[st] - 25, &d, &o)) {
                g->deg[st] = (int8_t)d;        /* (not in the scale there is now: the seed's) */
                g->oct[st] = (int8_t)o;
            }
            steps.wait[st] = 0;
            steps.gone[st] = 0;
        } else if (st >= n && st >= n0 && from[i] == st && was.gate[st])
            ;                                  /* past the loop, before and after: the pattern's own, as it was */
        else {
            if (hit) {
                steps.wait[st] = (uint8_t)(acid_semi_of(was.deg[st], was.oct[st], set.scale) + 25);
                steps.gone[st] = 0;
            }
            g->gate[st] = g->tie[st] = g->accent[st] = g->slide[st] = 0;
            steps.hand[st] = (uint8_t)(h[i].hand | ((hit ? own & HAND_NOTE : own & WAIT_HAND) ? WAIT_HAND : 0)
                                       | (h[i].acc ? WAIT_ACC : 0) | (h[i].slide ? WAIT_SLIDE : 0));
        }
    }
}
static void euc_op(int op, int v)
{
    static uint32_t last;
    static acid_grid_t g, was;
    static PLAT_POOL smk_steps_t sw;
    int st, k, n = seq_top(), n0 = n, c = euc_count();
    if (!sq.has_undo || !last || (int32_t)(sq.now - last) > (int32_t)SR) {   /* a fader's whole sweep is one change for REC */
        if (undo_mark(&set.pattern, set.mutation_counter))
            steps_undo.len = set.steps;
    }
    last = sq.now | 1u;
    g = sq.grid;
    if (op == EUC_ROTATE) {
        int d = ((v - euc_rot) % n + n) % n;
        was = g;
        sw = steps;
        for (st = 0; st < n; st++) {
            int to = (st + d) % n;
            g.gate[to] = was.gate[st];
            g.tie[to] = was.tie[st];
            g.accent[to] = was.accent[st];
            g.slide[to] = was.slide[st];
            g.deg[to] = was.deg[st];
            g.oct[to] = was.oct[st];
            steps.hand[to] = sw.hand[st];
            steps.wait[to] = sw.wait[st];
            steps.gone[to] = sw.gone[st];
            for (k = 0; k < NLOCKS; k++)
                steps.lock[to][k] = sw.lock[st][k];
        }
        for (st = 0; st < n && g.tie[st]; st++)
            g.gate[st] = g.tie[st] = 0;        /* (a note cut by the loop's start: its tail goes) */
        euc_rot = (uint8_t)(((v % n) + n) % n);
    } else {
        if (op == EUC_HITS)
            euc_k = (uint8_t)(v < 0 ? 0 : v > n ? n : v);
        else {
            if (c != (euc_k < n ? euc_k : n))
                euc_k = (uint8_t)c;            /* (the steps changed by other means: their number of notes) */
            n = v < 1 ? 1 : v > ACID_MAX_STEPS ? ACID_MAX_STEPS : v;
            set.steps = (uint8_t)n;
            euc_rot = (uint8_t)(euc_rot % n);
        }
        euc_deal(&g, euc_k < n ? euc_k : n, n0, n);
    }
    seq_from_grid(&g);
}
/* CHORD: another sequence, always: ACID, or on EUCLID's screen EUCLID, with hits, rotation and notes by chance. As even hits
 * are few rhythms, none of the last three numbers of hits comes back, the straight ones (4, 8 of 16) seldom come, and of
 * the rotations it is one that leaves three different notes or more, if there is */
static void smk_new(int euclid)
{
    static acid_grid_t g;
    int n = seq_top(), lo = n / 4 < 1 ? 1 : n / 4, hi = n * 11 / 16 < lo ? lo : n * 11 / 16, k = euc_count(), was = k, i, rot, most = 0;
    static uint8_t last[3];
    uint32_t h;
#ifdef PLAT_HOST
    static acid_grid_t before;
    before = sq.grid;
#endif
    pend_gen = 0;
    seq_generate(1);
    if (!euclid)
        return;
    h = step_hash(set.pattern.seed, 128u) << 8 | step_hash(set.pattern.seed, 129u);
    k = lo + (int)(h % (uint32_t)(hi - lo + 1));
    for (i = 0; i < 2 * (hi - lo + 1); i++) {  /* (from there on, the first that will do; if none, a straight one) */
        int even = i <= hi - lo && n % k == 0 && step_hash(set.pattern.seed, 131u) >= 64u;
        if (!even && k != was && k != last[0] && k != last[1] && k != last[2])
            break;
        k = k < hi ? k + 1 : lo;
    }
    if (k == was && hi > lo)                   /* (few steps: at least not the same number twice running) */
        k = k < hi ? k + 1 : lo;
    last[2] = last[1];
    last[1] = last[0];
    last[0] = (uint8_t)k;
    euc_k = (uint8_t)k;
    tune_make();
    rot = (int)(step_hash(set.pattern.seed, 130u) % (uint32_t)n);
    for (i = 0; i < n; i++, rot = (rot + 1) % n) {
        uint32_t pc = 0;
        int st, m = 0;
        if (!euc_hit(0, k, n, rot))            /* the loop starts on a hit */
            continue;
        for (st = 0; st < n; st++)
            if (euc_hit(st, k, n, rot)) {
                int own = sq.grid.gate[st] && !sq.grid.tie[st];
                pc |= 1u << ((acid_semi_of(own ? sq.grid.deg[st] : tune.deg[st], 0, set.scale) % 12 + 12) % 12);
            }
        for (; pc; pc &= pc - 1u)
            m++;
        if (m > most) {
            most = m;
            euc_rot = (uint8_t)rot;
        }
        if (m >= 3)
            break;
    }
    g = sq.grid;
    euc_lay(&g, k, n);
    seq_from_grid(&g);
#ifdef PLAT_HOST
    sq_before = before;
#endif
}
#endif
static int seq_mutate(int layer, int lo)          /* on the page of 16 from lo, as the SEQ module's pages */
{
    acid_pattern_t before = set.pattern;
    uint32_t last = set.mutation_counter;
    if (acid_mutate_burst_range(&set.pattern, layer, set.mutation_counter + 1u, layer == ACID_MUT_ARTICULATION ? 3 : 2,
                                set.scale, &last, lo, lo + 16)) {
        undo_mark(&before, set.mutation_counter);
        set.mutation_counter = last;
        set.locked &= (uint8_t)~SET_BLANK;
        seq_render_grid();
        return 1;
    }
    return 0;
}
static int seq_mutate_all(void)
{
    acid_pattern_t before = set.pattern;
    uint32_t before_counter = set.mutation_counter, cursor = before_counter;
    int layer;
    for (layer = ACID_MUT_TIME; layer <= ACID_MUT_ARTICULATION; layer++) {
        uint32_t last = cursor;
        if (!acid_mutate_burst(&set.pattern, layer, cursor + 1u, layer == ACID_MUT_ARTICULATION ? 3 : 2, set.scale,
                               &last)) {
            set.pattern = before;
            return 0;
        }
        cursor = last;
    }
    undo_mark(&before, before_counter);
    set.mutation_counter = cursor;
    set.locked &= (uint8_t)~SET_BLANK;
    seq_render_grid();
    return 1;
}
static void tur_reset(void);
static void scale_own(void)                    /* what comes in, as this board has it: on the FM-1 a pattern of the SMK-37's
                                                  in a USER tuning is chromatic, as it is to the pattern, and LOCK is no more */
{
#if !PLAT_SMK37
    set.locked &= (uint8_t)~SET_LOCK;
#endif
    if (set.scale >= SCALES_N)
        set.scale = ACID_CROM;
}
static int seq_undo(void)
{
    if (pend_gen) {                            /* (what waits, off: the line stays) */
        pend_off();
        return 1;
    }
    if (!sq.has_undo)
        return 0;
    tur_reset();
    sq.undo.rate = set.pattern.rate;           /* (RATE is no edit of the line) */
    set.pattern = sq.undo;
    set.mutation_counter = sq.undo_counter;
    sq.has_undo = 0;
#if SEQ_KEEPS
    steps = steps_undo;
    set.locked = (uint8_t)((set.locked & ~SET_BLANK) | steps_undo.blank);
    euc_rot = steps_undo.rot;
    if (steps_undo.len)
        set.steps = steps_undo.len;
    if (gen_scale >= 0 && set.scale == ACID_CROM && steps_undo.scale != set.scale) {
        set.scale = steps_undo.scale;          /* before the note out of the scale: its degrees are in the old one */
        gen_scale = -1;
    }
#endif
    seq_render_grid();
    return 1;
}
/* TURING (after Music Thing's Turing Machine): the line's notes as a loop that changes while it plays. At each note struck
 * LOCK says whether it stays (100 %: always) or another takes its place, in the scale and within RANGE. NOTES is the
 * loop's length in notes, whatever the rhythm's: 5 notes over 8 hits come round in another place each time; ALL, each
 * step its own. The rhythm, the accents, the slides and the step locks are the steps' own, EUCLID's too. LOCK 100 % and ALL
 * are the line as it is: there is no other off. A pattern comes in so, and REC goes back to the line there was */
static int8_t tur_deg[TUR_MAX], tur_oct[TUR_MAX];   /* the loop (NOTES) */
/* tur_at, tur_has, tur_on (above): the next of them; they are there; it has changed the line (REC's point is set) */
static uint32_t tur_rnd = 0x1D872B41u;
static uint16_t tur_new[ACID_MAX_STEPS];       /* when each step (with NOTES, each of the loop's) got another note (ms, for the screen; 0 not) */
static void tur_reset(void)
{
    tur[TUR_LOCK] = 100;
    tur[TUR_NOTES] = TUR_ALL;
    tur_has = tur_on = 0;
    memset(tur_new, 0, sizeof tur_new);
}
static uint32_t tur_random(uint32_t n)         /* 0 .. n - 1 */
{
    tur_rnd = (tur_rnd ^ sq.now) * 1664525u + 1013904223u;
    return (tur_rnd >> 16) * n >> 16;
}
static void tur_note(int8_t *deg, int8_t *oct)   /* another note: the root one time in four, else any within RANGE from it up */
{
    int crom = set.scale == ACID_CROM, sc = crom && gen_scale >= 0 ? gen_scale : set.scale, n = ACID_SCALES[sc].n;
    int span = 1 + (2 * n * tur[TUR_RANGE] + 50) / 100, d = tur_random(4u) ? (int)tur_random((uint32_t)span) : 0, i, v[2];
    for (i = 0; i < 2; i++, d = (d + 1) % span) {   /* (the same one: the next) */
        v[0] = d % n;
        v[1] = d / n;
        if (sc != set.scale)                   /* (CROM by a note out of the scale: the line's own scale goes on) */
            v[0] = ACID_SCALES[sc].s[v[0]];
        if (v[0] != *deg || v[1] != *oct)
            break;
    }
    *deg = (int8_t)v[0];
    *oct = (int8_t)v[1];
}
static void tur_first(int8_t *deg, int8_t *oct)   /* the loop is the line's first notes, round again if there are fewer; it has one */
{
    const acid_grid_t *g = &sq.grid;
    int i, k, n = seq_top(), left = 2 * TUR_MAX * ACID_MAX_STEPS;
    for (i = k = 0; k < TUR_MAX && left--; i = (i + 1) % n)
        if (g->gate[i] && !g->tie[i]) {
            deg[k] = g->deg[i];
            oct[k++] = g->oct[i];
        }
    for (; k < TUR_MAX; k++)
        deg[k] = oct[k] = 0;
}
static void tur_step(int st)                   /* render: a step starts */
{
    acid_grid_t *g = &sq.grid;
    int n = seq_top(), len = tur[TUR_NOTES], keep = tur[TUR_LOCK], i, k;
    int8_t deg, oct;
    if (len == TUR_ALL)
        tur_has = 0;
    if ((keep >= 100 && len == TUR_ALL) || !g->gate[st] || g->tie[st])
        return;
    if (len != TUR_ALL && !tur_has) {
        tur_first(tur_deg, tur_oct);
        tur_has = 1;
        tur_at = 0;
    }
    if (len == TUR_ALL) {
        deg = g->deg[st];
        oct = g->oct[st];
    } else {
        tur_at = (uint8_t)(tur_at % len);
        deg = tur_deg[tur_at];
        oct = tur_oct[tur_at];
    }
    k = 100 - keep;                            /* the chance, its square: from half way up it is a note now and then */
    if ((int)tur_random(10000u) < k * k) {
        tur_note(&deg, &oct);
        tur_new[len == TUR_ALL ? st : tur_at] = (uint16_t)(plat_ms() | 1u);
    }
    if (len != TUR_ALL) {
        tur_deg[tur_at] = deg;
        tur_oct[tur_at] = oct;
        tur_at = (uint8_t)((tur_at + 1) % len);
    }
    if (g->deg[st] == deg && g->oct[st] == oct)
        return;
    if (!tur_on) {
        undo_mark(&set.pattern, set.mutation_counter);
        steps_undo.len = set.steps;
        tur_on = 1;
    }
    for (i = st, k = 0; k < n && (!k || (g->gate[i] && g->tie[i])); k++, i = i + 1 < n ? i + 1 : 0) {   /* and its tail */
        g->deg[i] = deg;
        g->oct[i] = oct;
    }
    steps.hand[st] |= HAND_NOTE;               /* RANGE and the rest leave it be, as one by hand */
    seq_from_grid(g);
}
/* a preset chosen while the sequencer runs waits for the end of the pattern, as on a 303 (render) */
static volatile int8_t pend_preset = -1;
static volatile uint8_t pend_keep;             /* ... and leaves the tempo as it is */
/* the chain of patterns (KNOB BANK + pads): one after the other, each at the end of the one before, round and round */
#define CHAIN_MAX 32
static struct {
    volatile uint8_t n;                        /* 0: none */
    volatile int8_t pos;                       /* the one playing, -1: it starts at the end of the pattern there is */
    uint8_t slot[CHAIN_MAX];
} chain;
static uint8_t chain_new[CHAIN_MAX];           /* as it is being tapped (main loop; EV_CHAIN copies it) */
static volatile uint8_t ui_event, ui_event_ok; /* the outcome of a button, for the screen (the render sets it) */
static void seq_generate_now(int fresh)
{
    ui_event_ok = (uint8_t)((set.locked & SET_LOCK) && !fresh ? seq_mutate_all() : (seq_generate(1), 1));
    ui_event = (uint8_t)(EV_GENERATE + 1);
}
/* playing, a new sequence (CHORD; the FM-1's SEQ, at the bar's end: 16 steps) or a mutation waits for the pattern's end, the header saying NEXT; stopped it is at once. The
 * last one asked for counts, and a mutation of what is about to go is nothing. In a chain they are at once: at its end
 * comes another pattern. REC's UNDO, a take, a pattern loaded or the steps cleared: what waits is off */
#define PEND_NEW 3u                            /* pend_gen: smk_new's, ACID; + 1: EUCLID; PEND_MUT: pend_mut's layers */
#define PEND_MUT 5u
static int seq_waits(void) { return sq.running && sq.started && chain.n < 2; }
static void smk_mutate(int layer, int lo)
{
    ui_event_ok = (uint8_t)(layer ? seq_mutate(layer, lo) : seq_mutate_all());
    ui_event = (uint8_t)(EV_MUTATE + 1);
}
static void smk_chord_now(int euclid)
{
    smk_new(euclid);
    ui_event_ok = (uint8_t)(1 + euclid);
    ui_event = (uint8_t)(EV_GENERATE + 1);
}
static void pend_now(void)
{
    int what = pend_gen, mut = pend_mut, k;
    pend_off();
    if (what == (int)PEND_NEW || what == (int)PEND_NEW + 1)
        smk_chord_now(what - (int)PEND_NEW);
    else if (what != (int)PEND_MUT)
        seq_generate_now(what == 2);
    else
        for (k = 0; k <= ACID_MUT_ARTICULATION; k++)
            if (mut >> k & 1)
                smk_mutate(k, pend_lo);
}
static volatile int8_t loaded_preset = -1;     /* the last one the render loaded, and a count the screen follows */
static volatile uint8_t loaded_n;
/* drafts: a pattern left with changes not saved keeps them here, step locks too, and comes back with them; in RAM, so
 * until power-off. FADER BANK + pad (or BT) saves them; BT twice loads the pattern as it was saved, the draft gone.
 * With PATTERN LOADS at SEQ ONLY the sound is not the pattern's: its draft has the one it was saved with */
#define NDRAFTS 16
#define PATT_SOUND opt.v[OP_PATT]
typedef struct {
    uint8_t slot;                              /* + 1; 0 free */
    uint32_t age;
    settings_t s;
    smk_steps_t st;
} draft_t;
static PLAT_POOL draft_t draft[NDRAFTS];
static uint32_t draft_age, base_seq, base_snd;   /* what the pattern was when it came in: its sequence, its sound */
static uint8_t base_draft;                     /* ... and it was a draft */
static volatile uint8_t draft_said;            /* for the screen: 1 + the slot whose draft made room, 255 all in use */
static uint32_t hash_of(uint32_t h, const void *p, uint32_t n)
{
    const uint8_t *b = p;
    while (n--)
        h = (h ^ *b++) * 16777619u;
    return h;
}
static uint32_t hash_seq(const settings_t *t, int locks)
{
    static const uint8_t NONE = LOCK_NONE;
    uint8_t v[5] = {(uint8_t)t->octave, t->steps, t->scale, t->root, (uint8_t)(t->locked & ~(SET_EUCLID | SET_CUT | SET_LFO | (PLAT_SMK37 ? 0 : SET_LOCK)))};
    uint32_t i, h = hash_of(2166136261u, v, sizeof v);
    h = hash_of(h, t->seqk, sizeof t->seqk);
    h = hash_of(h, &t->pattern, sizeof t->pattern);
    for (i = 0; i < ACID_MAX_STEPS * NLOCKS; i++)
        h = hash_of(h, locks ? (const uint8_t *)&steps.lock[0][0] + i : &NONE, 1);
    return h;
}
static uint32_t hash_snd(const settings_t *t)
{
    uint8_t cut = (uint8_t)CUT_OF(t);
    uint32_t lfo = lfo_bits(t);
    return hash_of(hash_of(hash_of(hash_of(2166136261u, t->param, sizeof t->param), t->fx, sizeof t->fx), &cut, 1), &lfo, 4);
}
static draft_t *draft_of(int slot)
{
    int i;
    for (i = 0; i < NDRAFTS; i++)
        if (draft[i].slot == slot + 1)
            return &draft[i];
    return 0;
}
static int draft_dirty(void)                   /* the pattern there is has changes not saved */
{
    return loaded_preset >= 0 && (base_draft || hash_seq(&set, 1) != base_seq || (PATT_SOUND && hash_snd(&set) != base_snd));
}
static void draft_drop(int slot)               /* (255: all) */
{
    int i;
    for (i = 0; i < NDRAFTS; i++)
        if (slot == 255 || draft[i].slot == slot + 1)
            draft[i].slot = 0;
}
static void draft_keep(int next)               /* the pattern there is, before `next` comes in */
{
    static settings_t was;
    int i, k, n = 0, slot = loaded_preset;
    draft_t *d;
    if (slot < 0 || slot == next || !pre_at(slot)->used || !draft_dirty())
        return;
    d = draft_of(slot);
    was = d ? d->s : pre_at(slot)->s;
    for (i = 0; i < NDRAFTS && !d; i++)
        if (!draft[i].slot)
            d = &draft[i];
    if (!d) {                                  /* none free: the oldest's */
        for (i = 0; i < NDRAFTS; i++)
            if (draft[i].slot != next + 1 && (!d || draft[i].age < d->age))
                d = &draft[i];
        draft_said = d->slot;
    }
    d->slot = (uint8_t)(slot + 1);
    d->age = ++draft_age;
    d->s = set;
    d->st = steps;
    d->s.tempo = was.tempo;
    if (!PATT_SOUND) {
        for (k = 0; k < AT_NPARAMS; k++)
            d->s.param[k] = was.param[k];
        for (k = 0; k < FX_NPARAMS; k++)
            d->s.fx[k] = was.fx[k];
        d->s.locked = (uint8_t)((d->s.locked & ~SET_CUT) | (was.locked & SET_CUT));
        lfo_bits_put(&d->s, lfo_bits(&was));
    }
    for (i = 0; i < NDRAFTS; i++)
        n += draft[i].slot != 0;
    if (n == NDRAFTS && !draft_said)
        draft_said = 255;
}
static void draft_base(int slot, int locks)    /* from here on, changes are changes to this */
{
    base_draft = 0;
    base_seq = hash_seq(&set, locks);
    base_snd = hash_snd(&set);
    loaded_preset = (int8_t)slot;
}
static void draft_boot(void)                   /* the state at power-on is a preset's, nearly always: it is that one */
{
    int i;
    loaded_preset = -1;
    for (i = 0; i < NSLOTS; i++)
        if (pre_at(i)->used && hash_seq(&pre_at(i)->s, 0) == hash_seq(&set, 0) && hash_snd(&pre_at(i)->s) == hash_snd(&set)) {
            draft_base(i, 0);
            cur_preset = (int8_t)i;
            return;
        }
}
static void preset_apply(int a, int keep)      /* a preset, whole, but the page (keep & 1, a pattern: nor the tempo, nor the
                                                  sound, unless OPTIONS > PATTERN LOADS is ALL; & 2: as saved, no draft) */
{
    const draft_t *d;
    float param[AT_NPARAMS], fx[FX_NPARAMS];
    uint32_t lfo;
    uint8_t cut;
    uint8_t page = set.page;
    uint16_t tempo = set.tempo;
    int k;
    if (a < 0 || a >= NSLOTS || !pre_at(a)->used)
        return;
    for (k = 0; k < AT_NPARAMS; k++)
        param[k] = set.param[k];
    for (k = 0; k < FX_NPARAMS; k++)
        fx[k] = set.fx[k];
    cut = set.locked & SET_CUT;
    lfo = lfo_bits(&set);
    if (a == loaded_preset && !(keep & 2))     /* the one there is: as it is, with what was done to it */
        return;
    loop_e = 0;
    draft_keep(a);
    if (keep & 2)
        draft_drop(a);
    d = draft_of(a);
    keep &= 1;
    set = d ? d->s : pre_at(a)->s;
    set.page = page;
    scale_own();
    if (keep)
        set.tempo = tempo;
    if (keep && !PATT_SOUND) {
        for (k = 0; k < AT_NPARAMS; k++)
            set.param[k] = param[k];
        for (k = 0; k < FX_NPARAMS; k++)
            set.fx[k] = fx[k];
        set.locked = (uint8_t)((set.locked & ~SET_CUT) | cut);
        lfo_bits_put(&set, lfo);
    }
    for (k = 0; k < AT_NPARAMS; k++)
        at_set(&voice, k, set.param[k]);
    for (k = 0; k < FX_NPARAMS; k++)
        fx_set(k, set.fx[k]);
    fx_low_cut(CUT_OF(&set));
    acid_sanitize_ex(&set.pattern, set.scale, 1);
    sq.has_undo = 0;
    steps_clear();
    gen_scale = -1;
    set.locked &= (uint8_t)~SET_EUCLID;
    if (d)
        steps = d->st;
    pend_off();
    tur_reset();                               /* (a pattern kept comes in as it is) */
    seq_render_grid();
    euc_find();
    draft_base(a, 1);
    base_draft = d != 0;
    loaded_preset = (int8_t)a;
    loaded_n++;
}
static void chain_to(int pos)                  /* (the same pattern again: as it is, with what was done to it meanwhile) */
{
    chain.pos = (int8_t)pos;
    if (chain.slot[pos] != loaded_preset && pre_at(chain.slot[pos])->used)   /* (deleted meanwhile: it goes on as it is) */
        preset_apply(chain.slot[pos], 1);
}
#ifdef PLAT_HOST
static uint32_t clk_out;                       /* ... and the clocks sent */
static uint32_t out_legato;                    /* the tests: the notes sent out before the last one's end */
#endif
#if PLAT_SMK37
/* LIVE REC (render): the keys play over the pattern and stay in it, each on the step nearest to where it was struck, and
 * as long as it was held, to the step. The line is quiet from a key's note until its next own note, so a key struck a
 * little early is not heard twice */
static struct {
    int16_t note;                              /* the key that sounds, -1 none */
    int16_t tgt;                               /* the step it was written on, still to come; -1 come */
    int16_t at;                                /* the last step written, -1 no more of this note */
    uint8_t gap, mute;                         /* a new attack; the line's own notes wait */
    uint8_t kept;                              /* UNDO's point is set for this take */
} lv = {-1, -1, -1, 0, 0, 0};
static volatile int8_t lv_last = -1;           /* the last note's step, for CHORD and NOTE REPEAT */
static void seq_edit(int step, int op, int val);
static void live_cut(int st, int n)            /* what was held on after step st has another note before it now: rests */
{
    for (st++; st < n && sq.grid.gate[st] && sq.grid.tie[st]; st++)
        seq_edit(st, ED_SETGATE | (int)ED_KEEP, 0);
}
static void live_on(int note)
{
    int n = set.steps < 1 ? 1 : set.steps > ACID_MAX_STEPS ? ACID_MAX_STEPS : set.steps, st = sq.step % n;
    int semi = note - (36 + 12 * (set.octave + 1) + set.root + sq_xpose);
    if (!sq.running)
        return;
    lv.tgt = -1;
    if (sq.step_time >= 0.5f * sq.period)      /* nearer the next one */
        lv.tgt = (int16_t)(st = seq_after(n));
    while (semi < -24)
        semi += 12;
    while (semi > 35)
        semi -= 12;
    seq_edit(st, ED_NOTE | (int)ED_TAKE | (lv.kept && sq.has_undo ? (int)ED_KEEP : 0), semi + 64);
    seq_edit(st, ED_SETART | (int)(ED_KEEP | ED_TAKE), 0);
    live_cut(st, n);
    lv.kept = 1;
    lv.note = (int16_t)note;
    lv.at = (int16_t)st;
    lv.gap = lv.mute = 1;
    lv_last = (int8_t)st;
}
static void live_step(int st)                  /* a step begins */
{
    if (st == lv.tgt)
        lv.tgt = -1;
    else {
        if (st == 0 || step_jump)
            lv.at = -1;                        /* (a held note does not go round) */
        if (lv.note < 0 && !sq.grid.tie[st])
            lv.mute = 0;
    }
}
static void live_hold(int n)                   /* the key is down past the middle of the step after: that one too */
{
    if (lv.note < 0 || lv.at < 0 || lv.tgt >= 0 || sq.step != lv.at + 1 || sq.step >= n || sq.step_time < 0.5f * sq.period)
        return;
    seq_edit(sq.step, ED_SETGATE | (int)(ED_KEEP | ED_TAKE), 2);
    live_cut(sq.step, n);
    lv.at++;
}
#endif
static uint8_t clk_sent;                       /* a start went out: its stop goes too, CLOCK OUT off meanwhile or not */
/* OPTIONS > SEQUENCER OFF: a sound module for another sequencer. Nothing starts it (PLAY, a MIDI start, the editor), so the
 * notes that come in always play; the MIDI clock is only measured, for the delay's sync and the LFOs, which a start puts back
 * at their beginning. Two seconds with no clock and they go by TEMPO again */
static int seq_off(void) { return !opt.v[OP_SEQ]; }
static struct { uint32_t t0, last; uint8_t n; float t16; } mclk;   /* render: the clock measured; t16 0: none */
static void mclk_in(uint32_t st)
{
    uint32_t gap = sq.now - mclk.last;
    if (st == 0xFAu) {
        lfo_n = 0;
        lfo_at = 0.0f;
        mclk.n = 0;
    }
    if (st != 0xF8u)
        return;
    sq.ext = 1;
    if (!mclk.n || gap > (uint32_t)SR / 4u) {  /* the first one (or after a stop; 30 BPM is one each 83 ms) */
        mclk.t0 = sq.now;
        mclk.n = 0;
    } else if (mclk.n == 24u || (mclk.n == 6u && mclk.t16 == 0.0f)) {   /* over a quarter note: the clocks come at a block's grain */
        float t = (float)(sq.now - mclk.t0) * 6.0f / ((float)mclk.n * SR), d = t - mclk.t16;
        if (t > 0.0f)                          /* (near: eased, or the delay would tremble; another tempo: that one) */
            mclk.t16 = d < 0.03f * t && d > -0.03f * t ? mclk.t16 + 0.25f * d : t;
        if (mclk.n == 24u) {
            mclk.t0 = sq.now;
            mclk.n = 0;
        }
    }
    mclk.n++;
    mclk.last = sq.now;
}
static float free_t16(void)                    /* a sixteenth with the sequencer stopped, seconds */
{
    return seq_off() && mclk.t16 > 0.0f ? mclk.t16 : 15.0f / (float)(set.tempo < 30u ? 30u : set.tempo);
}
static void seq_play(int on)
{
    if (on && seq_off())
        return;
    if (on && !sq.running) {
        lfo_n = 0;                             /* the LFOs from their start */
        if (chain.n)                           /* from its first */
            chain_to(0);
        nheld = 0;
        sq.step = 0;
        sq.step_time = 0.0f;
        sq.started = 1;
        lock_step = -1;
        tur_at = 0;
        line_step = 0;
        loop_in = (uint8_t)loop_on();
        if (loop_in)
            sq.step = loop_a;
        step_jump = sq.step != 0;
        tur_step(sq.step);
        sq.ticks = 0;
        sq.out_ticks = 0;
        sq.tick0 = sq.clk_t0 = 0;
        sq.sw = 0.0f;
        step_len(step_ticks(0));
        sq.clk_len = sq.len;
        if (opt.v[OP_CLOCK_OUT] && !sq.ext) {
            midi_rt_out(0xFAu);                /* start: the clock follows from the first step */
            clk_sent = 1;
        }
    }
    if (!on && sq.running && !sq.ext && (opt.v[OP_CLOCK_OUT] || clk_sent)) {
        midi_rt_out(0xFCu);
        clk_sent = 0;
    }
    sq.running = (uint8_t)on;
#if PLAT_SMK37
    lv.note = lv.tgt = lv.at = -1;
    lv.mute = 0;
#endif
    if (!on) {
        if (sq.out_note) {                     /* the note out ends */
            seq_note_out(sq.out_note - 1, 0);
            sq.out_note = 0;
        }
        if (pend_gen)                          /* stopped: what waited, now */
            pend_now();
        if (pend_preset >= 0) {                /* stopped: the one waiting loads now */
            int a = pend_preset;
            pend_preset = -1;
            preset_apply(a, pend_keep);
        }
        sq.started = 0;
        at_gate(&voice, 0, voice.held_note < 0 ? 36 : voice.held_note, 0, 0);
        ui_note = -1;
        ui_accent = ui_slide = 0;
        sq.was_gate = 0;
    }
}
static int seq_len(void)
{
    return set.steps < 1 ? 1 : set.steps > ACID_MAX_STEPS ? ACID_MAX_STEPS : set.steps;
}
static void seq_next_step(uint32_t t0)         /* the next step, from tick t0 */
{
    int len = seq_len();
    float late = sq.sn;                        /* (SWING: as late as it does start) */
    int from = loop_in ? line_step : sq.step, end, on = (sq.step + 1) % len;
    sq.step = (uint8_t)seq_after(len);
    step_jump = sq.step != on;
    line_step = (uint8_t)((from + 1) % len);
    loop_in = (uint8_t)loop_on();
    end = line_step == 0;                      /* (the line's own end, in a loop too) */
    sq.step_time -= sq.period;                 /* what the step ran over (up to a chunk) is the next one's: else the tempo drags */
    if (!sq.ext && sq.step_time > (float)CHUNK / SR)   /* SWING turned down past it: the step after is on its time all the same */
        late += 6.0f * sq.step_time / sq.t16;
    if (sq.ext || sq.step_time < 0.0f || sq.step_time > (float)CHUNK / SR)
        sq.step_time = 0.0f;
    sq.out_ticks = sq.out_ticks > sq.len ? (uint8_t)(sq.out_ticks - sq.len) : 0;   /* (a late step's first ticks went out already) */
#if PLAT_SMK37
    if (end && pend_gen && pend_preset < 0)   /* the pattern ended */
        pend_now();
#else
    if (pend_gen && (pend_gen == PEND_MUT ? end : line_step % 16 == 0))   /* a bar ended: the new pattern from here; the pattern: a mutation */
        pend_now();
#endif
    if (end && pend_preset >= 0) {    /* the pattern ended: the one waiting starts on its first step */
        int a = pend_preset;
        pend_preset = -1;
        preset_apply(a, pend_keep);
    }
    else if (end && chain.n)
        chain_to((chain.pos + 1) % chain.n);
    if (loop_in && !loop_on()) {               /* (another pattern came in: from its start) */
        sq.step = line_step;
        loop_in = step_jump = 0;
    }
    tur_step(sq.step);
#if PLAT_SMK37
    live_step(sq.step);
#endif
    sq.tick0 = t0;
    sq.sw = sq.ext ? swing_ticks(t0) : late;
    step_len(step_ticks(t0));                  /* (a pattern that came in brings its own RATE) */
}
#ifdef PLAT_HOST
static uint32_t note_attacks;
#endif
/* the gate, tie and slide of the step under way (Atek303Seq::process), into the voice */
static void seq_apply(void)
{
    int len = seq_len(), step = sq.step >= len ? 0 : sq.step, si = set.scale;
    /* a step the line jumps to in the middle of a held note is that note's: struck there, with its accent, slide and locks */
    int next = seq_after(len), next_cut = next != (sq.step + 1) % len, cut = step_jump, head = step;
    const acid_grid_t *g = &sq.grid;
    int active = sq.started && g->gate[step], next_active = sq.started && g->gate[next];
    int next_tie = g->tie[next] && !next_cut;
    int tie_in = active && g->tie[step] && !cut, tie_out = active && next_active && next_tie;
    int step_semi = acid_semi_of(g->deg[step], g->oct[step], si);
    /* a slide into another note glides; into the same note it is legato (held, no new attack), as on a 303;
     * into a rest or a tie it does nothing. (Generated patterns never slide to the same note.) */
    int slide;
    while (active && (PLAT_SMK37 || cut) && head > 0 && g->tie[head])   /* the end of a held note: its slide, from where it was struck */
        head--;
    slide = active && g->slide[head] && next_active && !next_tie && (PLAT_SMK37 || !tie_in);
    if (tie_in || step_locked(step))
        head = step;
    float period = sq.period;
    float gap = fm_maxf(0.0015f, 0.03f * period);
    float normal_hold = fm_minf(set.seqk[SQ_GATE] * period, period - gap);
    float tied_hold = period - gap;
    int gate = active && (tie_out || sq.step_time < (tie_in ? tied_hold : normal_hold))
               && !(sq.ext && sq.step_time > 1.0f + period + sq.t16);   /* (the MIDI clock gone without a stop: no note for ever) */
    int note = 36 + 12 * (set.octave + 1) + set.root + sq_xpose + step_semi;
    int accent = active && g->accent[head];
    if (active && (!tie_in || step_locked(step)))   /* a note brings its locks (or none); a rest or a tie keeps the last */
    {
        if (lock_step != (int16_t)head) {
            lock_step = (int16_t)head;
            locks_note(head);
        }
    }
#if PLAT_SMK37
    if (lv.note >= 0) {                        /* LIVE REC: the key over the line */
        gate = !lv.gap;
        lv.gap = 0;
        note = lv.note;
        accent = slide = 0;
    } else if (lv.mute)
        gate = slide = 0;
#endif
    if (note < 0)
        note = 0;
    if (note > 127)
        note = 127;
    voice.detune = scale_cents(note);
    at_gate(&voice, gate, note, accent, slide);
    /* MIDI out: a new note before the last one's end (legato); a step that slides holds its note to the next, as the voice does */
    if ((uint32_t)(gate ? note + 1 : 0) != sq.out_note && (gate || !slide)) {
        uint8_t last = sq.out_note, last_ch = seq_ch;
        sq.out_note = 0;
        if (gate && opt.v[OP_SEQ_OUT]) {
#ifdef PLAT_HOST
            out_legato += last != 0;
#endif
            seq_note_out(note, accent ? 127u : 80u);
            sq.out_note = (uint8_t)(note + 1);
        }
        if (last)
            midi_note_ch(last_ch, last - 1, 0);
    }
    if (gate) {
        ui_note = note;
        ui_accent = (uint8_t)accent;
        ui_slide = (uint8_t)slide;
    } else if (sq.was_gate)
        ui_note = -1;
#ifdef PLAT_HOST
    note_attacks += gate && !sq.was_gate;
#endif
    sq.was_gate = (uint8_t)gate;
}
static void seq_fire(void);
static void seq_chunk(uint32_t n)              /* the internal clock, n samples on */
{
    float dt = (float)n / SR;
    if (!sq.running)
        return;
    if (!sq.ext) {
        step_t16(15.0f / (float)(set.tempo < 30u ? 30u : set.tempo), 1);
        if (sq.step_time < sq.period)
            step_len(step_cut(sq.tick0, sq.len, (uint32_t)(6.0f * sq.step_time / sq.t16 + sq.sw)));
        if (sq.step_time >= sq.period)
            seq_next_step(sq.tick0 + sq.len);
    } else if (sq.due_on && (int32_t)(sq.now - sq.due) >= 0) {   /* CLK OFFSET: the step held or guessed, now */
        sq.due_on = 0;
        if (sq.fired <= sq.clk_steps)          /* (never more than one ahead of the clock) */
            seq_fire();
    }
#if PLAT_SMK37
    live_hold(seq_len());
#endif
    seq_apply();
    if (!sq.ext && opt.v[OP_CLOCK_OUT])         /* MIDI clock out, 24 a quarter: a tick each sixth of a sixteenth */
        while ((float)sq.out_ticks < (float)sq.len + sq.sn && sq.step_time >= ((float)sq.out_ticks - sq.sw) * sq.t16 * (1.0f / 6.0f)) {
            midi_rt_out(0xF8u);
#ifdef PLAT_HOST
            clk_out++;
#endif
            sq.out_ticks++;
        }
    sq.step_time += dt;
}
static void seq_fire(void)                     /* MIDI clock: a step plays (CLK OFFSET's count) */
{
    sq.fired++;
    seq_next_step(sq.fired > sq.clk_steps ? sq.clk_t0 + sq.clk_len : sq.clk_t0);
    if (sq.fired == sq.clk_steps)
        sq.clk_len = sq.len;
}
static void seq_clock(uint32_t st)             /* render: MIDI realtime messages */
{
    if (seq_off()) {
        mclk_in(st);
        return;
    }
    if (st == 0xFAu) {                         /* start */
        sq.ext = 1;
        sq.running = 0;
        seq_play(1);
        sq.clk_steps = sq.fired = 0;
        sq.due_on = 0;
        sq.ext_p = 0.0f;
        sq.ticks = 255;                        /* the clock after a start is the first step's own: the next
                                                * step comes on the 7th, as a DAW counts (it wraps to 0 here) */
        sq.m_ticks = 255;
        sq.m_n = 0;
        sq.ext_last = sq.now;
    } else if (st == 0xFBu) {                  /* continue */
        sq.ext = 1;
        sq.running = 1;
        sq.started = 1;
        sq.fired = sq.clk_steps;
        sq.clk_t0 = sq.tick0;
        sq.clk_len = sq.len;
        sq.due_on = 0;
    } else if (st == 0xFCu) {                  /* stop */
        seq_play(0);
    } else if (st == 0xF8u) {
        sq.ext = 1;
        if (!sq.running)
            return;
        {
            float ofs = (float)((int32_t)opt.v[OP_CLK_OFS] - CLK_OFS_MAX) * (SR / 1000.0f), at, tick;   /* samples */
            if (++sq.m_ticks >= 6u) {          /* a sixteenth went by: the tempo, whatever RATE is */
                uint32_t span = sq.now - sq.ext_last;
                sq.m_ticks = 0;
                if (span > 0u) {
                    step_t16(fm_clampf((float)span / SR, 0.002f, 4.0f), sq.len > 6u || sq.sw > 0.0f || sq.sn > 0.0f);   /* (a sixteenth goes by
                                                * inside those: a note let go does not open again) */
                    if (sq.m_n)                /* (the first span runs from the start) */
                        sq.ext_p = sq.ext_p > 0.0f ? sq.ext_p + 0.25f * ((float)span - sq.ext_p) : (float)span;
                }
                sq.ext_last = sq.now;
                sq.m_n = 1;
            }
            tick = (sq.ext_p > 0.0f ? sq.ext_p : sq.t16 * SR) * (1.0f / 6.0f);
            sq.ticks++;
            if (sq.fired <= sq.clk_steps && sq.ticks < sq.clk_len) {   /* RATE turned shorter: this step ends sooner */
                uint8_t cut = step_cut(sq.clk_t0, sq.clk_len, sq.ticks);
                if (cut < sq.clk_len) {
                    sq.clk_len = cut;
                    if (sq.fired == sq.clk_steps)
                        step_len(cut);
                }
            }
            /* CLK OFFSET: + holds each step that many ms; - plays the next one that much before the clock asks for it, by
             * the tempo (smoothed: the clock comes at a render block's grain) from its last sixteenth. A step the clock
             * asks for and not yet played plays now (the first after a start, or a tempo change faster than the guess).
             * SWING is more of the same: a late step's own delay, with the offset */
            if (sq.ticks >= sq.clk_len) {
                sq.ticks = 0;
                sq.clk_t0 += sq.clk_len;
                sq.clk_steps++;
                at = ofs + swing_ticks(sq.clk_t0) * tick;
                if (at >= 1.0f) {
                    if (sq.due_on && sq.fired + 1u < sq.clk_steps)
                        seq_fire();
                    sq.due_on = sq.fired < sq.clk_steps;
                    sq.due = sq.now + (uint32_t)at;
                } else {
                    while (sq.fired < sq.clk_steps)
                        seq_fire();
                    sq.due_on = 0;
                }
                sq.clk_len = sq.fired == sq.clk_steps ? sq.len : step_ticks(sq.clk_t0);
            }
            at = ofs + swing_ticks(sq.clk_t0 + sq.clk_len) * tick;
            if (at < 0.0f && !sq.due_on && sq.fired <= sq.clk_steps && sq.ext_p > 0.0f && sq.clk_len - sq.ticks <= 6) {
                float ahead = sq.ext_p * ((float)(sq.clk_len - sq.ticks) / 6.0f) + at;
                sq.due = sq.now + (uint32_t)(ahead > 0.0f ? ahead : 0.0f);
                sq.due_on = 1;
            }
        }
    }
}

/* the editor (render): change one step of the rendered grid and bring it back into the pattern */
/* render: another scale. The degrees stay and take its notes; a chromatic line has none, so each note goes to the nearest one
 * there is (a classic is one, and in five notes its degrees would be all over the place), and to and fro in the menu it
 * always comes from the line as it was, which CHROMATIC brings back */
static void scale_set(int v)
{
    static int8_t from[ACID_MAX_STEPS];
    static acid_pattern_t left;
    static uint8_t has;
    static acid_grid_t g;
    const acid_scale_t *sc = &ACID_SCALES[v];
    int st, i;
    if (v == (int)set.scale)
        return;
    g = sq.grid;
    if (has) {                                 /* the line still as it was left? */
        const uint8_t *a = (const uint8_t *)&left, *b = (const uint8_t *)&set.pattern;
        left.rate = set.pattern.rate;
        for (i = 0; i < (int)sizeof left && a[i] == b[i]; i++)
            ;
        has = i == (int)sizeof left;
    }
    if (!has && SCALE_CROM(set.scale)) {
        for (st = 0; st < ACID_MAX_STEPS; st++)
            from[st] = (int8_t)acid_semi_of(g.deg[st], g.oct[st], set.scale);
        has = 1;
    } else if (!has && SCALE_CROM(v)) {
        for (st = 0; st < ACID_MAX_STEPS; st++)
            from[st] = (int8_t)acid_semi_of(g.deg[st], g.oct[st], set.scale);
    } else if (!has) {
        set.scale = (uint8_t)v;
        goto done;
    }
    for (st = 0; st < ACID_MAX_STEPS; st++) {
        int semi = from[st], pc = ((semi % 12) + 12) % 12, o = (semi - pc) / 12, best = 0, far = 99;
        for (i = 0; i <= sc->n; i++) {         /* (the root above, too) */
            int d = (i < sc->n ? sc->s[i] : 12) - pc;
            d = d < 0 ? -d : d;
            if (d < far) {
                far = d;
                best = i;
            }
        }
        if (best == sc->n) {
            best = 0;
            o++;
        }
        g.deg[st] = (int8_t)best;
        g.oct[st] = (int8_t)(o < -2 ? -2 : o > 2 ? 2 : o);
    }
    set.scale = (uint8_t)v;
    sq.has_undo = 0;                           /* (its degrees were the other scale's) */
    seq_from_grid(&g);
    left = set.pattern;
    has = !SCALE_CROM(v);
done:
    gen_scale = -1;
    tur_has = 0;
}
static int degree_of(int semi, int *d, int *o)      /* semitones from the root -> degree, octave; 0: not in the scale */
{
    const acid_scale_t *sc = &ACID_SCALES[set.scale];
    int pc = ((semi % 12) + 12) % 12, i;
    for (i = 0; i < sc->n; i++)
        if (sc->s[i] == pc) {
            *d = i;
            *o = (semi - pc) / 12;
            return 1;
        }
    return 0;
}
static void grid_to_chromatic(acid_grid_t *g)       /* every step's degree as a semitone: CROM keeps every pitch */
{
    int s2;
    for (s2 = 0; s2 < ACID_MAX_STEPS; s2++) {
        int semi = acid_semi_of(g->deg[s2], g->oct[s2], set.scale), pc = ((semi % 12) + 12) % 12;
        g->deg[s2] = (int8_t)pc;
        g->oct[s2] = (int8_t)((semi - pc) / 12);
    }
    set.scale = ACID_CROM;
}
static void seq_edit(int step, int op, int val)
{
    acid_grid_t g = sq.grid;
    int d = 0, o = 0, semi, keep = op & (int)ED_KEEP, take = op & (int)ED_TAKE;
    op &= ~(int)(ED_KEEP | ED_TAKE);
    if (step < 0 || step >= ACID_MAX_STEPS)
        return;
    if (!keep) {
        undo_mark(&set.pattern, set.mutation_counter);
    }
#if SEQ_KEEPS
    if (op == ED_NOTE || op == ED_SETGATE)
        steps.take[step >> 5] = (steps.take[step >> 5] & ~(1u << (step & 31))) | (take ? 1u << (step & 31) : 0u);
    if (!take || op == ED_NOTE || op == ED_SETGATE)
        steps.hand[step] |= op == ED_ACC || op == ED_SETACC ? HAND_ACC : op == ED_SLIDE || op == ED_SETSLD ? HAND_SLIDE
                      : op == ED_ARTIC || op == ED_SETART ? HAND_ACC | HAND_SLIDE : HAND_NOTE;
    if (op == ED_SETGATE && !val) {            /* a rest: nothing of the note stays */
        int k;
        for (k = 0; k < NLOCKS; k++)
            steps.lock[step][k] = LOCK_NONE;
        steps.hand[step] = HAND_NOTE;
        steps.wait[step] = 0;
        steps.gone[step] = 0;
    }
#endif
    if (op == ED_NOTE || op == ED_SEMI) {
        semi = op == ED_NOTE ? val - 64 : acid_semi_of(g.deg[step], g.oct[step], set.scale) + (val ? 1 : -1);
        while (op == ED_NOTE && semi > 35)     /* (a key past the pattern's range: the same note, lower) */
            semi -= 12;
        if (semi < -24)
            semi = -24;
        if (semi > 35)
            semi = 35;
        if (!degree_of(semi, &d, &o)) {
#if SEQ_KEEPS
            gen_scale = (int8_t)set.scale;
#endif
            tur_has = 0;                       /* (its degrees were the old scale's: again from the line) */
            grid_to_chromatic(&g);
            degree_of(semi, &d, &o);
        }
        g.deg[step] = (int8_t)d;
        g.oct[step] = (int8_t)(o < -2 ? -2 : o > 2 ? 2 : o);
        if (op == ED_NOTE) {
            g.gate[step] = 1;
            g.tie[step] = 0;
        }
    } else if (op == ED_GATE) {                    /* REST -> NOTE -> TIE -> REST (a tie needs a note before) */
        int state = !g.gate[step] ? 0 : g.tie[step] ? 2 : 1, prev = step > 0 && g.gate[step - 1];
        state = (state + (val ? 1 : 2)) % 3;
        if (state == 2 && !prev)
            state = val ? 0 : 1;
        g.gate[step] = (uint8_t)(state != 0);
        g.tie[step] = (uint8_t)(state == 2);
        if (state == 2) {
            g.deg[step] = g.deg[step - 1];
            g.oct[step] = g.oct[step - 1];
        }
    } else if (op == ED_ACC) {
        if (g.gate[step] && !g.tie[step])
            g.accent[step] = (uint8_t)!g.accent[step];
    } else if (op == ED_SLIDE) {
        if (g.gate[step] && !g.tie[step])
            g.slide[step] = (uint8_t)!g.slide[step];
    } else if (op == ED_ARTIC) {                   /* K3: none -> ACC -> SLIDE -> ACC + SLIDE (no wrap) */
        int a = (g.accent[step] ? 1 : 0) | (g.slide[step] ? 2 : 0);
        if (!g.gate[step] || g.tie[step])
            return;
        a += val ? 1 : -1;
        if (a < 0 || a > 3)
            return;
        g.accent[step] = (uint8_t)(a & 1);
        g.slide[step] = (uint8_t)(a >> 1);
    } else if (op == ED_OCT) {
        o = g.oct[step] + (val ? 1 : -1);
        g.oct[step] = (int8_t)(o < -2 ? -2 : o > 2 ? 2 : o);
    } else if (op == ED_SETGATE) {                 /* 0 rest, 1 note, 2 tie (a tie needs a note before: else a note) */
        int state = val > 2 ? 1 : val;
        if (state == 2 && !(step > 0 && g.gate[step - 1]))
            state = 1;
        g.gate[step] = (uint8_t)(state != 0);
        g.tie[step] = (uint8_t)(state == 2);
        if (state == 2) {
            g.deg[step] = g.deg[step - 1];
            g.oct[step] = g.oct[step - 1];
        }
        if (state != 1)
            g.accent[step] = g.slide[step] = 0;
    } else if (op == ED_SETART) {                  /* accent | slide << 1, on a note */
        if (!g.gate[step] || g.tie[step])
            return;
        g.accent[step] = (uint8_t)(val & 1);
        g.slide[step] = (uint8_t)(val >> 1 & 1);
    } else if (op == ED_SETACC || op == ED_SETSLD) {
        if (!g.gate[step] || g.tie[step])
            return;
        *(op == ED_SETACC ? &g.accent[step] : &g.slide[step]) = (uint8_t)(val != 0);
    }
#if SEQ_KEEPS
    seq_from_grid(&g);
#else
    acid_import(&set.pattern, &g, set.pattern.time_length, set.pattern.seed, set.pattern.algorithm_version >= 6 ? set.pattern.algorithm_version : 3);
    acid_sanitize_ex(&set.pattern, set.scale, 1);   /* the player's slides stay, valid or not */
    seq_render_grid();
#endif
}

static volatile uint8_t lock_n;                /* a lock changed: the dials follow (app_frame) */
static void lock_edit(int st, int what, int val)   /* render: a step lock turned (detents + 64), set, or all cleared */
{
    int k = what & 0x3F, clear = k == (int)LOCK_CLEAR;
    if (st < 0 || (st >= ACID_MAX_STEPS && st != (int)LOCK_ALL))
        return;
    if (!(what & (int)LOCK_KEEP)) {
        undo_mark(&set.pattern, set.mutation_counter);
    }
    if (st == (int)LOCK_ALL) {
        for (st = 0; k < NLOCKS && st < ACID_MAX_STEPS; st++)
            steps.lock[st][k] = LOCK_NONE;
    } else if (clear) {
        for (k = 0; k < NLOCKS; k++)
            steps.lock[st][k] = LOCK_NONE;
    } else if (k < NLOCKS && (k < AT_NPARAMS || (what & (int)LOCK_ABS))) {
        uint8_t was = steps.lock[st][k];
        float x = was != LOCK_NONE ? (float)was / 200.0f : k < AT_NPARAMS ? set.param[k] : 0.0f;
        if (what & (int)LOCK_ABS)
            x = (float)val / 200.0f;
        else if (k == AT_WAVE)
            x = (float)(at_osc_index(x) + (val > 64 ? 1 : -1)) / (float)(AT_NOSC - 1);
        else
            x += (float)(val - 64) * (val > 65 || val < 63 ? 0.02f : 0.01f);
        steps.lock[st][k] = (uint8_t)(200.0f * fm_clampf(x, 0.0f, 1.0f) + 0.5f);
    }
    lock_n++;
}
static int lock_pick(uint8_t l, int n) { return (int)((float)l * (float)(n - 1) / 200.0f + 0.5f); }   /* a lock of a list of n: which */
static int lfo_eff(int l, int f)               /* what the LFO goes by now: the step's lock, or its knob */
{
    uint8_t v = sq.running && lock_step >= 0 ? steps.lock[lock_step][LK_LFO + 4 * l + f] : LOCK_NONE;
    return v == LOCK_NONE ? lfo_get(l, f) : lock_pick(v, LFO_N[f]);
}
static volatile float whl_mod, whl_bend;   /* the wheels (main loop): 0..1, and semitones, -2..+2 */
static float lfo_rand(uint32_t n, uint32_t l)  /* -1..1, the same for the same cycle */
{
    uint32_t h = (n * 2u + l + 1u) * 2654435761u;
    h = (h ^ h >> 15) * 2246822519u;
    h ^= h >> 13;
    return (float)(h >> 8 & 0xFFFFu) * (2.0f / 65535.0f) - 1.0f;
}
static float lfo_when(int l, uint32_t n, float at, int wave, int rate)   /* -1..1: at sixteenth n since PLAY, and `at` of the next */
{
    uint32_t len = 128u >> rate, cyc = n / len;
    float p = ((float)(n % len) + at) / (float)len, a;
    switch (wave) {
    case 0:
        return fm_sinf(6.2831853f * p);
    case 1:
        return p < 0.25f ? 4.0f * p : p < 0.75f ? 2.0f - 4.0f * p : 4.0f * p - 4.0f;
    case 2:                                    /* a new value each cycle, eased into */
        a = lfo_rand(cyc, (uint32_t)l);
        return a + (lfo_rand(cyc + 1u, (uint32_t)l) - a) * p * p * (3.0f - 2.0f * p);
    }
    return 0.0f;
}
static volatile int lfo_said[2];               /* (the tests': each one's value, -100..100) */
static void lfo_where(void)                    /* where the step is, in sixteenths since PLAY: RATE does not change them */
{
        float x = (float)(sq.tick0 % 6u) / 6.0f + (sq.sw > 0.0f || sq.sn > 0.0f
                      ? fm_clampf(sq.step_time / sq.t16 + sq.sw / 6.0f, 0.0f, ((float)sq.len + sq.sn) / 6.0f)
                      : (float)sq.len / 6.0f * fm_clampf(sq.step_time / sq.period, 0.0f, 1.0f));
        lfo_n = sq.tick0 / 6u + (uint32_t)x;
        lfo_at = x - (float)(uint32_t)x;
}
static uint32_t lfo_sum(float *mod)            /* what they add to each destination, there; a bit each: one is on it */
{
    uint32_t fxs = 0;
    int l;
    for (l = 0; l < LFO_DESTS; l++)
        mod[l] = 0.0f;
    for (l = 0; l < 2; l++) {
        float v, d = (float)lfo_eff(l, LFO_DEPTH) / (float)(LFO_DEPTHS - 1);
        int to = lfo_eff(l, LFO_DEST);
        lfo_said[l] = 0;
        if (d == 0.0f)                         /* DEPTH 0: off, nothing to work out */
            continue;
        v = lfo_when(l, lfo_n, lfo_at, lfo_eff(l, LFO_WAVE), lfo_eff(l, LFO_RATE));
        lfo_said[l] = (int)(v * 100.0f);
        mod[to] += v * 0.5f * d;               /* half the knob's way, up and down */
        fxs |= 1u << to;
    }
    return fxs;
}
static void lfo_apply(float *mod, uint32_t n)  /* render, each chunk */
{
    uint32_t fxs;
    int l;
    if (sq.running)
        lfo_where();
    else if ((lfo_at += (float)n / (SR * free_t16())) >= 1.0f) {   /* stopped: on, at TEMPO (SEQUENCER OFF: the MIDI clock) */
        lfo_at -= 1.0f;
        lfo_n++;
    }
    fxs = lfo_sum(mod);
    {                                          /* each one as a CC, 64 at rest: LFO 1 on 20, LFO 2 on 21, every 12 ms */
        static uint32_t since;
        static int8_t out[2] = {64, 64};
        since += n;
        if (since >= 529u) {
            since = 0;
            for (l = 0; l < 2; l++) {
                int v = 64;
                if (opt.v[OP_KNOB_CC] && lfo_eff(l, LFO_DEPTH))
                    v = (int)(64.5f + 63.0f * lfo_when(l, lfo_n, lfo_at, lfo_eff(l, LFO_WAVE), lfo_eff(l, LFO_RATE)) * (float)lfo_eff(l, LFO_DEPTH) / (float)(LFO_DEPTHS - 1));
                if (v != out[l]) {
                    out[l] = (int8_t)v;
                    midi_cc_out(20u + (uint32_t)l, (uint32_t)v);
                }
            }
        }
    }
    for (l = LFO_FX; l < LFO_DESTS; l++)
        fx_mod(l - LFO_FX, mod[l], (int)(fxs >> l & 1u));
}
static float lk_mod, lk_add[AT_NPARAMS];       /* MOD's, and the LFOs' on each */
static int locks_set(int st)                   /* the step's values, or the knobs', into the voice; 1: some changed */
{
    int k, moved = 0;
    for (k = 0; k < AT_NPARAMS; k++) {
        uint8_t l = st < 0 ? LOCK_NONE : steps.lock[st][k];
        float x = l == LOCK_NONE ? set.param[k] : (float)l / 200.0f;
        if (lk_add[k] != 0.0f)
            x = fm_clampf(x + lk_add[k], 0.0f, 1.0f);
        if (k == AT_CUTOFF)                    /* MOD opens the filter from there to the top */
            x += lk_mod * (1.0f - x);
        if (voice.param[k] != x) {
            at_set(&voice, k, x);
            moved = 1;
        }
    }
    return moved;
}
/* the effects' locks: from the block the note starts in to the next note, as the voice's. A MIX that has one on some step is a
 * send (fx_send): the echoes of that step go on when it is over */
static void locks_fx(int st)
{
    static uint32_t held;                      /* a bit each: a lock's value is in, the knob's goes back */
    static const uint8_t MIX[2] = {FX_DLY_MIX, FX_REV_MIX};
    int k, i, n = seq_top();
    for (k = 0; k <= FX_NPARAMS; k++) {        /* (the last: LOW CUT) */
        uint8_t l = st < 0 ? LOCK_NONE : steps.lock[st][LK_FX + k];
        int top = k == FX_DRIVE_TYPE ? FX_DRIVE_TYPES : k == FX_MOD_TYPE ? FX_MOD_TYPES : k == FX_DLY_TIME ? FX_DLY_TIMES : 0;
        if (l == LOCK_NONE && !(held >> k & 1u))
            continue;
        if (k == FX_NPARAMS)
            fx_low_cut(l == LOCK_NONE ? (int)CUT_OF(&set) : lock_pick(l, FX_LOWCUTS));
        else
            fx_lock(k, l == LOCK_NONE ? set.fx[k] : top ? (float)lock_pick(l, top) : (float)l / 200.0f);
        held = l == LOCK_NONE ? held & ~(1u << k) : held | 1u << k;
    }
    for (k = 0; k < 2; k++) {
        for (i = 0; i < n && steps.lock[i][LK_FX + MIX[k]] == LOCK_NONE; i++)
            ;
        fx_send(k ? FX_M_REV : FX_M_DLY, i < n);
    }
}
static uint8_t lk_out[7];                      /* what a lock left at each CC + 1; 0 the knob's; 255 the knob moved since */
static void locks_out(int st)                  /* a step's locks as their knobs' CCs, ahead of its note; then the knobs' again */
{
    static const uint8_t KN[7] = {AT_CUTOFF, AT_RESONANCE, AT_ENVMOD, AT_DECAY, AT_ACCENT, AT_TUNING, AT_WAVE};
    uint8_t *out = lk_out;
    int i;
    for (i = 0; i < 7; i++) {
        uint8_t l = st < 0 || !opt.v[OP_KNOB_CC] ? LOCK_NONE : steps.lock[st][KN[i]];
        uint32_t v;
        if (l == LOCK_NONE && !out[i])
            continue;
        v = l == LOCK_NONE ? (uint32_t)(set.param[KN[i]] * 127.0f + 0.5f) : ((uint32_t)l * 127u + 100u) / 200u;
        if (l == LOCK_NONE || out[i] != v + 1u)
            midi_cc_out(74u + (uint32_t)i, v);
        out[i] = l == LOCK_NONE ? 0 : (uint8_t)(v + 1u);
    }
}
static const uint8_t LFO_TO[5] = {AT_CUTOFF, AT_RESONANCE, AT_ENVMOD, AT_DECAY, AT_ACCENT};
static void locks_note(int st)                 /* before a note starts: its own DECAY and ACCENT are read there and then, the LFOs' too */
{
    float by[LFO_DESTS];
    int k;
    if (sq.running) {
        lfo_where();
        lfo_sum(by);
        for (k = 0; k < 5; k++)
            lk_add[LFO_TO[k]] = by[k];
    }
    locks_out(st);
    if (locks_set(st))
        at_now(&voice);
}
static void locks_apply(uint32_t n)                  /* render, each chunk: the step's values, or the knobs', and the wheels */
{
    static float bend;                         /* smoothed, as MOD: about 7 ms */
    float d = whl_bend - bend, by[LFO_DESTS];
    int k;
    lfo_apply(by, n);
    for (k = 0; k < 5; k++)
        lk_add[LFO_TO[k]] = by[k];
    lk_mod += (whl_mod - lk_mod) * 0.1f;
    if (lk_mod < 0.001f && whl_mod == 0.0f)
        lk_mod = 0.0f;
    bend = d < 0.002f && d > -0.002f ? whl_bend : bend + d * 0.1f;
    voice.bend = bend;
    locks_set(sq.running ? lock_step : -1);
    locks_fx(sq.running ? lock_step : -1);
    if (!sq.running)
        locks_out(-1);
}

static void midi_in(void)                      /* render: the packets that came in */
{
    /* the same numbers as K1..K4 send on the VCF page (74..77), then accent, tune and wave */
    static const uint8_t CC_PARAM[7][2] = {{74, AT_CUTOFF}, {75, AT_RESONANCE}, {76, AT_ENVMOD}, {77, AT_DECAY},
                                           {78, AT_ACCENT}, {79, AT_TUNING}, {80, AT_WAVE}};
    uint32_t pkt, i;
    int port;
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = (pkt >> 8) & 0xFFu, d1 = (pkt >> 16) & 0x7Fu, d2 = pkt >> 24;
        if (st >= 0xF8u) {
#if PLAT_SMK37
            if (opt.v[OP_CLOCK_OUT] && port == PORT_USB)
                clk_thru(st, plat_midi_in_t24());
#endif
            if (st != 0xFEu)
                seq_clock(st);
            continue;
        }
        if (opt.v[OP_MIDI_IN] && st < 0xF0u && (st & 15u) != opt.v[OP_MIDI_IN] - 1u)
            continue;                          /* OPTIONS: another channel */
        midi_count++;
        if ((st & 0xF0u) == 0x90u && d2) {
            if (sq.running)
                set.root = (uint8_t)(d1 % 12u);
            else
                held_on((int)d1, d2);
        } else if ((st & 0xF0u) == 0x80u || (st & 0xF0u) == 0x90u) {
            if (!sq.running)
                held_off((int)d1);
        } else if ((st & 0xF0u) == 0xB0u) {
            if (d1 == 123u && !sq.running) {
                nheld = 0;
                voice_follow(0);
            }
            for (i = 0; i < 7u; i++)
                if (d1 == CC_PARAM[i][0]) {
                    at_set(&voice, CC_PARAM[i][1], (float)d2 / 127.0f);
                    set.param[CC_PARAM[i][1]] = (float)d2 / 127.0f;
                }
        }
    }
}


static float mono[APP_BLOCK], fxl[APP_BLOCK], fxr[APP_BLOCK];

/* the output stage, before MASTER: +6 dB, a limiter (both sides together: 1 ms attack, 80 ms release, to 0.8) and a
 * soft clip from 0.8 for what the attack lets through, so the peaks are rounded to just under full scale instead of
 * cut. A 303 is one voice with resonant peaks, 12-18 dB over its average: without it the level is low and the loud
 * presets clip hard */
#define LIM_MAKEUP 2.0f
#define LIM_THR 0.8f
#define LIM_ATT 0.0224f                        /* 1 - exp(-1 / (1 ms at 44.1 kHz)) */
#define LIM_REL 0.99972f                       /* exp(-1 / (80 ms at 44.1 kHz)) */
static float lim_env;
static float soft_clip(float x)                /* linear to LIM_THR, then a tanh knee up to 1.0 */
{
    float a = fm_fabsf(x);
    if (a <= LIM_THR)
        return x;
    a = LIM_THR + (1.0f - LIM_THR) * fm_tanhf((a - LIM_THR) * (1.0f / (1.0f - LIM_THR)));
    return x < 0.0f ? -a : a;
}
static void limit(float *l, float *r)
{
    float p = fm_maxf(fm_fabsf(*l *= LIM_MAKEUP), fm_fabsf(*r *= LIM_MAKEUP)), g;
    if (p > lim_env)
        lim_env += (p - lim_env) * LIM_ATT;
    else
        lim_env = p + (lim_env - p) * LIM_REL;
    g = lim_env > LIM_THR ? LIM_THR / lim_env : 1.0f;
    *l = soft_clip(*l * g);
    *r = soft_clip(*r * g);
}

/* The render in three steps, so that a build with a second core (fm1-dock's module) can run the effects of one block
 * there while this core makes the voice of the next: app_render_events (what the main loop posted, MIDI in: all that
 * changes the voice's, the sequencer's and the effects' settings), app_render_fx (the effects, the limiter and the
 * gain: a mono block into the output; it touches nothing the other two do) and app_render_voice (the sequencer and
 * the voice: a mono block). app_render, the platform's, is the three in turn. */
static void app_render_events(void)
{
    while (q_r != q_w) {
        uint32_t e = q[q_r % QN], kind = e & 0xFFu, a = (e >> 8) & 0xFFu, b = e >> 16;
        if (kind == EV_NOTE_ON)
            held_on((int)a, b);
        else if (kind == EV_NOTE_OFF)
            held_off((int)a);
        else if (kind == EV_PARAM)
            at_set(&voice, (int)a, (float)b / 1000.0f);
        else if (kind == EV_PANIC) {
            nheld = 0;
            if (!sq.running) {
                at_panic(&voice);
                ui_note = -1;
            }
        } else if (kind == EV_PLAY) {
            if (!seq_off()) {
                sq.ext = 0;
                seq_play(!sq.running);
            }
        }
        else if (kind == EV_SCALE) {
            scale_set((int)a);
            if (scale_want == (int8_t)a)
                scale_want = -1;
        }
        else if (kind == EV_CHORD) {
            if (seq_waits()) {
                pend_mut = 0;
                pend_gen = (uint8_t)(PEND_NEW + (a != 0));
            } else
                smk_chord_now(a != 0);
        } else if (kind == EV_EUCLID)
            euc_op((int)a, (int)b);
        else if (kind == EV_SAVED) {           /* (the locks are not in a preset: with some, it has a draft yet) */
            draft_drop((int)a);
            if (b)                             /* kept elsewhere: the one it came from is as it was saved */
                draft_drop((int)b - 1);
            draft_base((int)a, 0);
        } else if (kind == EV_DROP)
            draft_drop((int)a);
        else if (kind == EV_UNSAVED) {         /* the flash did not take it: still changes to save */
            if (loaded_preset == (int8_t)a)
                base_draft = 1;
        }
        else if (kind == EV_LOOP) {
            loop_e = 0;
            loop_a = (uint8_t)a;
            loop_e = (uint8_t)b;
        }
#if PLAT_SMK37
        else if (kind == EV_CLEAR) {
            pend_off();
            seq_clear(a == 2u ? lv.kept && sq.has_undo : (int)a);   /* (2: in a LIVE REC take) */
            lv.kept = 1;
            lv.at = -1;
        } else if (kind == EV_RUN) {             /* LIVE REC: on, and nothing if it is already; a take of its own */
            pend_off();
            lv.kept = 0;
            lv_last = -1;
            if (!sq.running && !seq_off()) {
                sq.ext = 0;
                seq_play(1);
            }
        } else if (kind == EV_LIVE) {          /* a key down, with b, or up */
            if (b)
                live_on((int)a);
            else if (lv.note == (int)a)
                lv.note = -1;
        }
#endif
        else if (kind == EV_GENERATE) {
            if (sq.running && sq.started)
                pend_gen = (uint8_t)(a || pend_gen == 2u ? 2u : 1u);   /* on at the next bar (16 steps) */
            else
                seq_generate_now((int)a);
        } else if (kind == EV_MUTATE) {        /* (0: every layer, the whole pattern) */
            if (!seq_waits())
                smk_mutate((int)a, (int)b);
            else if (!pend_gen || pend_gen == PEND_MUT) {
                pend_gen = PEND_MUT;
                pend_mut |= (uint8_t)(1u << a);
                pend_lo = (uint8_t)b;
            }
        } else if (kind == EV_UNDO) {
            ui_event_ok = (uint8_t)seq_undo();
#if PLAT_SMK37
            lv.kept = 0;                       /* (LIVE REC goes on: another take) */
#endif
            ui_event = (uint8_t)(EV_UNDO + 1);
        } else if (kind == EV_LOCK)
            lock_edit((int)a, (int)(b & 0xFFu), (int)(b >> 8));
        else if (kind == EV_REGROW)
            smk_regrow((int)a, (int)b);
        else if (kind == EV_FX)
            fx_set((int)a, (float)b / 1000.0f);
        else if (kind == EV_EDIT)
            seq_edit((int)a, (int)(b & 0xFFu), (int)(b >> 8));
        else if (kind == EV_APPLY) {           /* a restore: the settings as they are now, into the sound */
            int k;
            for (k = 0; k < AT_NPARAMS; k++)
                at_set(&voice, k, set.param[k]);
            for (k = 0; k < FX_NPARAMS; k++)
                fx_set(k, set.fx[k]);
            fx_low_cut(CUT_OF(&set));
            acid_sanitize_ex(&set.pattern, set.scale, 1);
            sq.has_undo = 0;
            tur_reset();
            loop_e = 0;
            steps_clear();
            gen_scale = -1;
            scale_own();
            set.locked &= (uint8_t)~SET_EUCLID;
            seq_render_grid();
            euc_find();
        } else if (kind == EV_OPTION)            /* OPTIONS: a fine-tuning choice into the voice */
            at_option(&voice, (int)a, (int)b);
        else if (kind == EV_LOAD && a < NSLOTS && pre_at(a)->used) {
            if (b & 1u)                        /* SEL or a key in the list: at once, running or not */
                pend_preset = -1;
            pend_keep = (uint8_t)(b >> 1 & 1u);
            chain.n = 0;
            if (sq.running && sq.started && !(b & 1u))
                pend_preset = (int8_t)a;       /* on at the end of the pattern */
            else
                preset_apply((int)a, (int)((b >> 1 & 1u) | (b & 1u) << 1));
        }
        else if (kind == EV_CHAIN && !a) {     /* none: the pattern there is stays */
            pend_off();
            chain.n = 0;
            pend_preset = -1;
        } else if (kind == EV_CHAIN && a <= CHAIN_MAX) {
            uint32_t k;
            for (k = 0; k < a; k++)
                chain.slot[k] = chain_new[k];
            pend_preset = -1;
            chain.pos = -1;
            chain.n = (uint8_t)a;
            if (!(sq.running && sq.started))
                chain_to(0);
        }
        q_r++;
    }
    if (loop_e && loop_a >= seq_top())         /* (STEPS went under it: it is no more) */
        loop_e = 0;
    if (seq_off()) {
        if (sq.running)                        /* turned off while it played */
            seq_play(0);
        if (mclk.t16 > 0.0f && sq.now - mclk.last > 2u * (uint32_t)SR) {   /* the clock is gone */
            mclk.t16 = 0.0f;
            mclk.n = 0;
            sq.ext = 0;
        }
    } else if (mclk.t16 > 0.0f || mclk.n) {
        mclk.t16 = 0.0f;
        mclk.n = 0;
    }
    midi_in();
    fx_tempo(sq.running && sq.ext ? sq.t16 : free_t16());
}
static void app_render_voice(float *out, uint32_t n)
{
    uint32_t off;
    for (off = 0; off < n; off += CHUNK) {     /* the sequencer at 0.7 ms, the voice between */
        uint32_t c = n - off < CHUNK ? n - off : CHUNK;
#if PLAT_SMK37
        mo_off = off;
#endif
        seq_chunk(c);
        locks_apply(c);
        at_render(&voice, out + off, c);
        sq.now += c;
    }
}
static void app_render_fx(const float *in, int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i;
    float gain = (float)master_q12 / 4096.0f * 8300000.0f;
    static float gain_now;
    fx_process(in, fxl, fxr, n);
    for (i = 0; i < n; i++) {
        gain_now += (gain - gain_now) * 0.004f;
        limit(&fxl[i], &fxr[i]);
        lr[2 * i] = (int32_t)fm_clampf(fxl[i] * gain_now, -8388000.0f, 8388000.0f);
        lr[2 * i + 1] = (int32_t)fm_clampf(fxr[i] * gain_now, -8388000.0f, 8388000.0f);
    }
}
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    if (n > APP_BLOCK)
        n = APP_BLOCK;
#if PLAT_SMK37
    mo_block();
#endif
    app_render_events();
    app_render_voice(mono, n);
#if PLAT_SMK37
    mo_on = 0;
#endif
    app_render_fx(mono, lr, n, master_q12);
}

void app_panic(void)
{
    nheld = 0;
    if (sq.out_note) {                         /* the note out does not stay on */
#if PLAT_SMK37
        due_r = due_j = due_w;
#endif
        seq_note_out(sq.out_note - 1, 0);
        sq.out_note = 0;
    }
    sq.running = 0;
    sq.started = 0;
    at_panic(&voice);
    ui_note = -1;
}

/* --------------------------------------------------------------- settings --- */
static void settings_defaults(void)
{
    int i;
    static at_voice_t d;
    acid_params_t p;
    at_init(&d, SR);
    set.magic = SET_MAGIC;
    for (i = 0; i < AT_NPARAMS; i++)
        set.param[i] = d.param[i];
    set.param[AT_CUTOFF] = 0.08f;              /* Javier's start (2026-11-07): 369 Hz, reso 80 %, env mod 4 %, */
    set.param[AT_RESONANCE] = 0.80f;           /* decay 707 ms; density 100 %, range 80 %, accents 51 %, slides 44 % */
    set.param[AT_ENVMOD] = 0.34f;
    set.param[AT_DECAY] = 0.50f;
    acid_params_default(&p);
    set.seqk[SQ_DENSITY] = 1.0f;
    set.seqk[SQ_RANGE] = 0.80f;
    set.seqk[SQ_ACCENT] = 0.51f;
    set.seqk[SQ_SLIDE] = 0.44f;
    set.seqk[SQ_GATE] = 0.85f;
    set.octave = -1;
    set.page = 0;
    set.steps = 16;
    set.scale = 0;
    set.root = 0;
    set.locked = 0;
    set.tempo = 125;
    set.mutation_counter = 0;
    set.lfo[0] = set.lfo[1] = set.lfo[2] = 0;
    set.pattern.rate = 0;                      /* 1/16 */
    p.scale = 0;
    p.density = set.seqk[SQ_DENSITY];          /* the first pattern grows from those knobs */
    p.range = set.seqk[SQ_RANGE];
    p.accent = set.seqk[SQ_ACCENT];
    p.slide = set.seqk[SQ_SLIDE];
    acid_generate(&set.pattern, &p, 0x41544B33u);
    set.fx[FX_DRIVE_TYPE] = 0.0f;              /* the effects: every one off (its mix at 0) */
    set.fx[FX_DRIVE] = 0.5f;
    set.fx[FX_TONE] = 0.6f;
    set.fx[FX_LEVEL] = 0.6f;
    set.fx[FX_MOD_TYPE] = 0.0f;
    set.fx[FX_MOD_RATE] = 0.3f;
    set.fx[FX_MOD_DEPTH] = 0.5f;
    set.fx[FX_MOD_MIX] = 0.0f;
    set.fx[FX_DLY_TIME] = 3.0f;                /* 1/8 dotted, the acid classic */
    set.fx[FX_DLY_FEEDBACK] = 0.45f;
    set.fx[FX_DLY_TONE] = 0.5f;
    set.fx[FX_DLY_MIX] = 0.0f;
    set.fx[FX_REV_DECAY] = 0.6f;
    set.fx[FX_REV_DAMP] = 0.4f;
    set.fx[FX_REV_PRE] = 0.2f;
    set.fx[FX_REV_MIX] = 0.0f;   /* "ATK3": the same first pattern on every FM-1 */
}

#if __has_include("factory_presets.h") && !(defined(PLAT_HOST) && !defined(PLAT_WEB))
#include "factory_presets.h"                   /* FACTORY_BANKS: Javier's presets, from a backup (the FM-1 and the web
                                                * emulator; the host simulator keeps the table below: its tests count on it) */
#endif
/* the factory presets: what an empty bank starts with (slots 1..8). The pattern grows from the seed with the
 * preset's own pattern knobs, so it is the same on every FM-1; delete one and it stays deleted */
typedef struct {
    const char *name;
    float v[AT_NPARAMS];                       /* TUNE, CUTOFF, RESO, ENV MOD, DECAY, ACCENT, WAVE (0 saw, 1 square) */
    float sk[SQ_NKNOBS];                       /* DENSITY, RANGE, ACCENTS, SLIDES, GATE */
    uint8_t steps, scale, root;
    uint16_t tempo;
    uint32_t seed;
    float fx[FX_NPARAMS];                      /* drive (type, drive, tone, level), chorus (type, rate, depth, mix),
                                                  delay (time, feedback, tone, mix), reverb (decay, damp, pre, mix) */
} factory_t;
static const factory_t FACTORY[] = {
    {"ACID CLASSIC", {.5f, .30f, .78f, .62f, .38f, .70f, 0}, {.65f, .45f, .60f, .50f, .85f}, 16, 0, 0, 125, 0x303A0001u,
     {0, .5f, .6f, .6f, 0, .3f, .5f, 0, 3, .40f, .5f, .18f, .6f, .4f, .2f, .08f}},
    {"SQUARE SQUELCH", {.5f, .24f, .86f, .70f, .30f, .75f, 1}, {.70f, .50f, .65f, .55f, .80f}, 16, 0, 2, 130, 0x303A0002u,
     {1, .45f, .55f, .6f, 0, .3f, .5f, 0, 2, .35f, .5f, .12f, .6f, .4f, .2f, 0}},
    {"RUBBER BASS", {.5f, .18f, .45f, .40f, .55f, .55f, 0}, {.80f, .25f, .40f, .35f, .90f}, 16, 1, 9, 120, 0x303A0003u,
     {0, .5f, .6f, .6f, 0, .3f, .5f, 0, 3, .45f, .5f, 0, .6f, .4f, .2f, .05f}},
    {"PHRYGIAN RAT", {.5f, .28f, .82f, .66f, .34f, .72f, 0}, {.65f, .50f, .60f, .45f, .80f}, 16, 2, 4, 135, 0x303A0004u,
     {2, .55f, .5f, .55f, 0, .3f, .5f, 0, 3, .30f, .45f, .10f, .6f, .4f, .2f, 0}},
    {"DUB ACID", {.5f, .32f, .72f, .55f, .50f, .60f, 0}, {.45f, .40f, .50f, .40f, .75f}, 16, 4, 7, 118, 0x303A0005u,
     {0, .5f, .6f, .6f, 0, .25f, .5f, .15f, 5, .62f, .35f, .32f, .75f, .5f, .3f, .18f}},
    {"HYPER ACID", {.5f, .35f, .90f, .80f, .28f, .85f, 0}, {.90f, .60f, .70f, .65f, .70f}, 16, 0, 0, 145, 0x303A0006u,
     {3, .40f, .6f, .5f, 0, .3f, .5f, 0, 0, .30f, .6f, .10f, .6f, .4f, .2f, 0}},
    {"FLANGE WORM", {.5f, .30f, .80f, .60f, .40f, .65f, 1}, {.60f, .45f, .55f, .60f, .85f}, 16, 5, 5, 128, 0x303A0007u,
     {0, .5f, .6f, .6f, 1, .20f, .6f, .45f, 3, .35f, .5f, .10f, .6f, .4f, .2f, 0}},
    {"SPACE MELT", {.5f, .26f, .70f, .50f, .70f, .50f, 1}, {.40f, .55f, .40f, .60f, .90f}, 16, 3, 11, 100, 0x303A0008u,
     {0, .5f, .6f, .6f, 0, .25f, .6f, .35f, 4, .55f, .4f, .30f, .85f, .35f, .4f, .35f}},
};
#define NFACTORY ((int)(sizeof FACTORY / sizeof FACTORY[0]))
static void factory_presets(void)              /* into slots 0.. of an empty bank A, through the settings record */
{
    settings_t keep = set;
    int i, k;
    for (i = 0; i < NFACTORY; i++) {
        const factory_t *f = &FACTORY[i];
        acid_params_t p;
        settings_defaults();
        for (k = 0; k < AT_NPARAMS; k++)
            set.param[k] = f->v[k];
        for (k = 0; k < SQ_NKNOBS; k++)
            set.seqk[k] = f->sk[k];
        for (k = 0; k < FX_NPARAMS; k++)
            set.fx[k] = f->fx[k];
        set.steps = f->steps;
        set.scale = f->scale;
        set.root = f->root;
        set.tempo = f->tempo;
        p = gen_params();
        acid_generate(&set.pattern, &p, f->seed);
        for (k = 0; k < 15 && f->name[k]; k++)
            presets[i].name[k] = f->name[k];
        for (; k < 15; k++)
            presets[i].name[k] = 0;
        presets[i].s = set;
        presets[i].used = 1;
    }
    set = keep;
}

static void bytes_copy(void *d, const void *s, uint32_t n)
{
    uint8_t *a = (uint8_t *)d;
    const uint8_t *b = (const uint8_t *)s;
    while (n--)
        *a++ = *b++;
}
/* the acid classics, into their own slots (not in the FM-1's host simulator: its tests count the presets) */
#if PLAT_SMK37 || !defined(PLAT_HOST) || defined(PLAT_WEB) || defined(ATEK_CLASSICS)
#define CLASSICS_IN 1
#include "classics.h"
#endif
static int settings_ok(const settings_t *t)
{
    int i, ok = t->magic == SET_MAGIC && t->octave >= -2 && t->octave <= 2 && t->page < 8u && t->steps >= 1u
                && t->steps <= ACID_MAX_STEPS && t->scale < ACID_SCALES_LEN && t->root < 12u && t->tempo >= 30u
                && t->tempo <= 300u;
    for (i = 0; ok && i < AT_NPARAMS; i++)
        ok = t->param[i] >= 0.0f && t->param[i] <= 1.0f;
    for (i = 0; ok && i < SQ_NKNOBS; i++)
        ok = t->seqk[i] >= 0.0f && t->seqk[i] <= 1.0f;
    for (i = 0; ok && i < FX_NPARAMS; i++)
        ok = t->fx[i] >= 0.0f && t->fx[i] <= 6.0f;
    return ok;
}
static void bytes_zero(void *d, uint32_t n)
{
    uint8_t *b = d;
    while (n--)
        *b++ = 0;
}
static uint32_t b_hash(const uint8_t *d) { return hash_of(2166136261u, d + sizeof(b_hdr_t), sizeof(preset_t) * PRESETS_PER_OBJ); }
static int b_seen(int g, int c)                /* that sector is whole */
{
    const uint8_t *d = plat_data(B_AT(g, c));
    const b_hdr_t *h = (const b_hdr_t *)(const void *)d;
    return d && h->magic == B_MAGIC && h->size == sizeof(preset_t) && h->hash == b_hash(d);
}
static int b_write(int g, int classics)        /* the eight as they are (or the classics) into the other sector, then that one is current */
{
    int i, to = b_cur[g] == 0, first = NPRESETS + g * PRESETS_PER_OBJ;
    uint32_t NOT = 0;                          /* (not const: the flash takes nothing written from the flash) */
    uint32_t at = B_AT(g, to);
    const uint8_t *d = plat_data(at), *old = b_cur[g] < 0 ? 0 : plat_data(B_AT(g, !to));
    b_hdr_t h;
    if (!d || data_put(at, &NOT, sizeof NOT) || plat_data_erase(at))   /* (not valid any more first: an erase cut short leaves no doubt) */
        return 0;
    for (i = 0; i < PRESETS_PER_OBJ; i++) {
        if (!classics)
            b_tmp = *pre_at(first + i);
        else
#ifdef CLASSICS_IN
        if (!classic_make(g * PRESETS_PER_OBJ + i, &b_tmp))
#endif
            bytes_zero(&b_tmp, sizeof b_tmp);
        if (data_put(at + sizeof h + (uint32_t)i * sizeof b_tmp, &b_tmp, sizeof b_tmp))
            return 0;
        if (hash_of(1u, d + sizeof h + (uint32_t)i * sizeof b_tmp, sizeof b_tmp) != hash_of(1u, &b_tmp, sizeof b_tmp))
            return 0;                          /* read back: not what was written */
    }
    bytes_zero(&h, sizeof h);
    h.magic = B_MAGIC;
    h.size = sizeof(preset_t);
    h.seq = old ? ((const b_hdr_t *)(const void *)old)->seq + 1u : 1u;
    h.hash = b_hash(d);
    if (data_put(at, &h, sizeof h) || !b_seen(g, to))
        return 0;
    b_cur[g] = (int8_t)to;
    if (b_ed_slot >= first && b_ed_slot < first + PRESETS_PER_OBJ)
        b_ed_slot = -1;
    return 1;
}
#if PLAT_SMK37
#define T_AT(c) (0xB2000u + (uint32_t)(c) * 0x1000u)
#define T_MAGIC 0x54333033u                    /* "303T" */
typedef char t_fits[sizeof(b_hdr_t) == 64 && 64u + sizeof(tune_t) * TUNES <= 0xF00u && sizeof(tune_t) <= sizeof(preset_t) ? 1 : -1];
static int t_seen(int c)
{
    const uint8_t *d = plat_data(T_AT(c));
    const b_hdr_t *h = (const b_hdr_t *)(const void *)d;
    return d && h->magic == T_MAGIC && h->size == sizeof(tune_t) && h->hash == hash_of(2166136261u, d + 64, sizeof(tune_t) * TUNES);
}
static int tune_write(int slot, const tune_t *t)   /* that one (0: emptied) and the other seven into the other sector; 1 = done */
{
    int i, to = tune_cur == 0;
    uint32_t j, at = T_AT(to);
    uint32_t NOT = 0;                          /* (not const: the flash takes nothing written from the flash) */
    const uint8_t *d = plat_data(at);
    b_hdr_t h;
    if (!d || data_put(at, &NOT, sizeof NOT) || plat_data_erase(at))
        return 0;
    for (i = 0; i < TUNES; i++) {
        const uint8_t *s = (const uint8_t *)(i == slot ? t : tune_at(i));
        bytes_zero(&b_tmp, sizeof b_tmp);
        for (j = 0; s && j < sizeof(tune_t); j++)
            ((uint8_t *)&b_tmp)[j] = s[j];
        if (data_put(at + 64u + (uint32_t)i * sizeof(tune_t), &b_tmp, sizeof(tune_t))
            || hash_of(1u, d + 64u + (uint32_t)i * sizeof(tune_t), sizeof(tune_t)) != hash_of(1u, (const uint8_t *)&b_tmp, sizeof(tune_t)))
            return 0;
    }
    bytes_zero(&h, sizeof h);
    h.magic = T_MAGIC;
    h.size = sizeof(tune_t);
    h.seq = tune_cur < 0 ? 1u : ((const b_hdr_t *)(const void *)plat_data(T_AT(!to)))->seq + 1u;
    h.hash = hash_of(2166136261u, d + 64, sizeof(tune_t) * TUNES);
    if (data_put(at, &h, sizeof h) || !t_seen(to))
        return 0;
    tune_cur = (int8_t)to;
    return 1;
}
static void tune_load(void)
{
    int a = t_seen(0), b = t_seen(1);
    tune_cur = (int8_t)(a && b ? (int32_t)(((const b_hdr_t *)(const void *)plat_data(T_AT(1)))->seq
                                          - ((const b_hdr_t *)(const void *)plat_data(T_AT(0)))->seq) > 0 : a ? 0 : b ? 1 : -1);
}
#endif
static void b_load(void)                       /* at power-on; a group never written gets its classics, once */
{
    int g, c;
    for (g = 0; g < B_GROUPS; g++) {
        for (c = 0; c < 2; c++)
            if (b_seen(g, c) && (b_cur[g] < 0 || (int32_t)(((const b_hdr_t *)(const void *)plat_data(B_AT(g, c)))->seq
                                                          - ((const b_hdr_t *)(const void *)plat_data(B_AT(g, 0)))->seq) > 0))
                b_cur[g] = (int8_t)c;
#ifdef CLASSICS_IN
        if (b_cur[g] < 0 && g * PRESETS_PER_OBJ < NCLASSICS)
            (void)b_write(g, 1);
#endif
    }
}
static int preset_flash(int slot)
{
    int b = slot / PRESETS_PER_OBJ;
    if (slot >= NPRESETS)
        return b_write((slot - NPRESETS) / PRESETS_PER_OBJ, 0);
    return plat_store_save(PRESET_OBJ(b), &presets[b * PRESETS_PER_OBJ], sizeof(preset_t) * PRESETS_PER_OBJ) == 0;
}
/* the settings and the presets from the store. What is missing (a fresh FM-1) comes from the factory: Javier's own
 * (factory_presets.h, made from a backup by tools/factory_from_backup.py) or, without it, the table above */
static void store_load(void)
{
    int i, b;
    int ok = plat_store_load(OBJ_SETTINGS, &set, sizeof set) == (int)sizeof set && settings_ok(&set);
    for (b = 0; b < NPRESETS / PRESETS_PER_OBJ; b++) {
        preset_t *bank = &presets[b * PRESETS_PER_OBJ];
        if (plat_store_load(PRESET_OBJ(b), bank, sizeof(preset_t) * PRESETS_PER_OBJ)
            != (int)(sizeof(preset_t) * PRESETS_PER_OBJ)) {
            int k;
            for (k = 0; k < PRESETS_PER_OBJ; k++)
                bank[k].used = 0;
#ifdef FACTORY_BANKS
            if (b < 4 && FACTORY_BANK_LEN[b] == sizeof(preset_t) * PRESETS_PER_OBJ)
                bytes_copy(bank, FACTORY_BANK[b], sizeof(preset_t) * PRESETS_PER_OBJ);
#else
            if (b == 0)
                factory_presets();
#endif
        }
    }
    for (i = 0; i < NPRESETS; i++)              /* a preset from another layout is not loaded */
        if (presets[i].used && (presets[i].used != 1u || !settings_ok(&presets[i].s)))
            presets[i].used = 0;
    b_load();
#if PLAT_SMK37
    tune_load();
#endif
    if (!ok) {
        settings_defaults();
#ifdef FACTORY_BANKS
        if (presets[0].used) {                 /* a fresh FM-1 starts on preset 01 (its name in the header) */
            set = presets[0].s;
            set.page = 0;
            cur_preset = 0;
        } else if (sizeof FACTORY_SETTINGS == sizeof set) {   /* else the state Javier's FM-1 was in */
            settings_t t;
            bytes_copy(&t, FACTORY_SETTINGS, sizeof t);
            if (settings_ok(&t))
                set = t;
        }
#endif
    }
}

void app_init(void)
{
    int i;
    at_init(&voice, SR);
    options_load();
    for (i = 0; i < AT_NOPTS; i++)
        at_option(&voice, i, opt.v[OP_FINE + i]);
    at_model(&voice, opt.v[OP_MODEL]);
    store_load();
    draft_boot();
    acid_sanitize_ex(&set.pattern, set.scale, 1);   /* (as preset_apply: a slide at the end of a held note stays) */
    for (i = 0; i < AT_NPARAMS; i++)
        at_set(&voice, i, set.param[i]);
    fx_init(SR);
    for (i = 0; i < FX_NPARAMS; i++)
        fx_set(i, set.fx[i]);
    fx_low_cut(CUT_OF(&set));
    steps_clear();
    scale_own();
    set.locked &= (uint8_t)~SET_EUCLID;
    seq_render_grid();
    euc_find();
    if (loaded_preset >= 0)
        draft_base(loaded_preset, 0);
    sq.t16 = 15.0f / (float)set.tempo;
    step_len(step_ticks(0));
    sq.clk_len = sq.len;
    name_rng ^= set.pattern.seed;
    seed_entropy = set.pattern.seed;
}

/* --------------------------------------------------------------------- UI --- */
/* a knob of a page: a voice parameter (0..), or a sequencer control */
enum { K_NONE = -1, K_SQ = 100, K_STEPS = 200, K_SCALE, K_TEMPO, K_ROOT, K_FX = 300, K_CUT = 380,
       K_LFO = 381,                            /* the SMK-37's LFOs: 381..384 the first's four, 385..388 the second's */
       K_LEN = 389,                            /* its F2 in the sequencer: the steps (EUCLID's is its own) */
       K_CUR = 390,                            /* the SMK-37's F3 where there is a step to choose: the cursor */
       K_RATE = 391,                           /* and F4: a step's length (the FM-1's SEQ page) */
       K_SWING = 392,                          /* SEQ + K1 (the FM-1's SEQ page) */
       K_EUC = 400,                            /* EUCLID's HITS, STEPS, ROTATE (EUC_HITS ..) */
       K_TUR = 410 };                          /* and TURING's: LOCK, NOTES, RANGE (F4: ACCENTS) */
#if PLAT_SMK37
#define NPAGES 11                              /* (the last two ARP's: the LFOs) */
#define PG_LFO 9
#else
#define NPAGES 13                              /* (the LFOs' two, TURING and EUCLID) */
#define PG_LFO 9
#define PG_TUR 11
#define PG_EUC 12
#endif
#define PG_CUT 8
static const char *const PAGE_NAME[NPAGES][4] = {{"CUTOFF", "RESO", "ENV MOD", "DECAY"},
#if PLAT_SMK37
                                            {"ACCENT", "TUNE", "WAVE", "GATE"},
#else
                                            {"ACCENT", "TUNE", "GATE", ""},
#endif
                                            {"DENSITY", "RANGE", "ACCENTS", "SLIDES"},
#if PLAT_SMK37
                                            {"STEPS", "SCALE", "TEMPO", "ROOT"},
#else
                                            {"STEPS", "TEMPO", "RATE", "SWING"},
#endif
                                            {"TIME", "FEEDBACK", "TONE", "MIX"},
                                            {"TYPE", "RATE", "DEPTH", "MIX"},
                                            {"TYPE", "DRIVE", "TONE", "LEVEL"},
                                            {"DECAY", "DAMP", "SIZE", "MIX"},
                                            {"LOW CUT", "", "", ""},
                                            {"DEPTH", "WAVE", "RATE", "DEST"},
                                            {"DEPTH", "WAVE", "RATE", "DEST"},
#if !PLAT_SMK37
                                            {"LOCK", "NOTES", "RANGE", "ACCENTS"},
                                            {"HITS", "STEPS", "ROTATE", "ACCENTS"}
#endif
};
static const int PAGE_KNOB[NPAGES][4] = {{AT_CUTOFF, AT_RESONANCE, AT_ENVMOD, AT_DECAY},
#if PLAT_SMK37
                                    {AT_ACCENT, AT_TUNING, AT_WAVE, K_SQ + SQ_GATE},
#else                                          /* (WAVE is ALGO's; SCALE and ROOT are SEL's) */
                                    {AT_ACCENT, AT_TUNING, K_SQ + SQ_GATE, K_NONE},
#endif
                                    {K_SQ + SQ_DENSITY, K_SQ + SQ_RANGE, K_SQ + SQ_ACCENT, K_SQ + SQ_SLIDE},
#if PLAT_SMK37
                                    {K_STEPS, K_SCALE, K_TEMPO, K_ROOT},
#else
                                    {K_STEPS, K_TEMPO, K_RATE, K_SWING},
#endif
                                    {K_FX + FX_DLY_TIME, K_FX + FX_DLY_FEEDBACK, K_FX + FX_DLY_TONE, K_FX + FX_DLY_MIX},
                                    {K_FX + FX_MOD_TYPE, K_FX + FX_MOD_RATE, K_FX + FX_MOD_DEPTH, K_FX + FX_MOD_MIX},
                                    {K_FX + FX_DRIVE_TYPE, K_FX + FX_DRIVE, K_FX + FX_TONE, K_FX + FX_LEVEL},
                                    {K_FX + FX_REV_DECAY, K_FX + FX_REV_DAMP, K_FX + FX_REV_PRE, K_FX + FX_REV_MIX},
                                    {K_CUT, K_NONE, K_NONE, K_NONE},
                                    {K_LFO + LFO_DEPTH, K_LFO + LFO_WAVE, K_LFO + LFO_RATE, K_LFO + LFO_DEST},
                                    {K_LFO + 4 + LFO_DEPTH, K_LFO + 4 + LFO_WAVE, K_LFO + 4 + LFO_RATE, K_LFO + 4 + LFO_DEST},
#if !PLAT_SMK37
                                    {K_TUR + TUR_LOCK, K_TUR + TUR_NOTES, K_TUR + TUR_RANGE, K_SQ + SQ_ACCENT},
                                    {K_EUC + EUC_HITS, K_EUC + EUC_STEPS, K_EUC + EUC_ROTATE, K_SQ + SQ_ACCENT}
#endif
};
#if !PLAT_SMK37
/* the FM-1's pages by the button that opens them; again, its next one. No other button goes there, and SELECT to none */
#define TAB_EDIT NPAGES                        /* (the step editor, the first of EDIT's) */
enum { GRP_HOME, GRP_FX, GRP_LFO, GRP_EDIT, NGROUPS };
static const uint8_t GROUP[NGROUPS][5] = {{0, 1}, {6, PG_CUT, 5, 4, 7}, {PG_LFO, PG_LFO + 1}, {TAB_EDIT, PG_EUC, PG_TUR, 2, 3}};
static const uint8_t GROUP_N[NGROUPS] = {2, 5, 2, 5};
#endif

enum { VIEW_NONE, VIEW_EUCLID, VIEW_ROLL, VIEW_PATT, VIEW_TURING, VIEW_SCALE };   /* (the SMK-37's) */
static struct {
    char msg[2][24];
    uint32_t msg_until;
    uint32_t keys, btn;
    uint32_t regrow_at;                        /* a pattern knob turned: regrow when it rests */
    uint32_t seq_tap;                          /* SEQ's last press (ms | 1), for the second: EUCLID / ACID */
    uint8_t view;                              /* the SMK-37's SEQ screens: 0 none, VIEW_EUCLID, VIEW_ROLL, VIEW_TURING */
    uint8_t edit, cursor;                      /* the step editor, and the step it points at */
    uint8_t save;                              /* the SAVE screen: 0 none, 1 slot and name, 2 OVERWRITE? */
    int8_t save_slot;                          /* where it goes */
    uint8_t save_yes;                          /* the confirmation's choice (NO by default) */
    uint8_t save_named;                        /* SELECT gave it a new name: the slot's name no longer follows */
    char save_name[15];
    uint8_t list;                              /* the preset list is up */
    int8_t list_cur;                           /* its cursor: a slot, 0..31 */
    uint32_t list_until;                       /* it closes by itself then */
    uint32_t del_t;                            /* ENV pressed once in the list: a second press deletes */
    uint8_t redraw;
    uint8_t loaded_seen;
    uint8_t oct_hold, oct_used;                /* OCT- held, and used in a combination meanwhile (+ HOME, + K4) */
    uint8_t opts, opt_cur, opt_dirty;          /* the OPTIONS menu: up, its item, changed (saved as it closes) */
} ui;

static void text_cat(char *d, const char *s)
{
    while (*d)
        d++;
    while (*s)
        *d++ = *s++;
    *d = 0;
}
static void int_text(int32_t v, char *b)
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do
        t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 11);
    if (v < 0)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
}
static void pct_text(float x, char *b)
{
    int_text((int32_t)(100.0f * x + 0.5f), b);
    text_cat(b, " %");
}

static float tur_norm(int k) { return k == TUR_NOTES ? (float)(tur[k] - 1) / (float)TUR_MAX : (float)tur[k] / 100.0f; }
static void tur_put(int k, int v)
{
    if (k == TUR_NOTES && (v == TUR_ALL) != (tur[k] == TUR_ALL))
        memset(tur_new, 0, sizeof tur_new);    /* (steps' or the loop's: not the same places) */
    tur[k] = (uint8_t)v;
    if (k == TUR_NOTES && v == TUR_ALL)
        tur_has = 0;                           /* (stopped, too: the loop is the line's at that moment) */
}
static int euc_now(int k);
static void euc_put(int k, int v);
static void rate_put(int v);
static void swing_text(char *t);
static void swing_turn(int32_t e);
static float knob_value(int k)                 /* 0..1, for the bar */
{
    if (k == K_RATE)
        return (float)rate_get() / (float)(RATES - 1);
    if (k == K_SWING)
        return (float)swing_get() / (float)SWING_N;
    if (k >= K_EUC && k < K_EUC + 3) {
        int v = euc_now(k - K_EUC), n = euc_now(EUC_STEPS);
        return k == K_EUC + EUC_STEPS ? (float)v / (float)ACID_MAX_STEPS : k == K_EUC + EUC_HITS ? (float)v / (float)n
             : n > 1 ? (float)v / (float)(n - 1) : 0.0f;
    }
    if (k >= 0 && k < AT_NPARAMS)
        return set.param[k];
    if (k >= K_SQ && k < K_SQ + SQ_NKNOBS)
        return set.seqk[k - K_SQ];
    if (k == K_STEPS)
        return (float)set.steps / (float)ACID_MAX_STEPS;
    if (k == K_SCALE)
        return (float)scale_pos(scale_now()) / (float)(SCALES_N - 1);
    if (k == K_TEMPO)
        return (float)(set.tempo - 30) / 270.0f;
    if (k == K_ROOT)
        return (float)set.root / 11.0f;
    if (k == K_CUT)
        return (float)CUT_OF(&set) / (float)(FX_LOWCUTS - 1);
    if (k >= K_TUR && k < K_TUR + TUR_N)
        return tur_norm(k - K_TUR);
    if (k >= K_LFO && k < K_LFO + 8)
        return (float)lfo_get((k - K_LFO) / 4, (k - K_LFO) % 4) / (float)(LFO_N[(k - K_LFO) % 4] - 1);
    if (k == K_FX + FX_DRIVE_TYPE)
        return set.fx[FX_DRIVE_TYPE] / (float)(FX_DRIVE_TYPES - 1);
    if (k == K_FX + FX_MOD_TYPE)
        return set.fx[FX_MOD_TYPE] / (float)(FX_MOD_TYPES - 1);
    if (k == K_FX + FX_DLY_TIME)
        return set.fx[FX_DLY_TIME] / (float)(FX_DLY_TIMES - 1);
    if (k >= K_FX && k < K_FX + FX_NPARAMS)
        return set.fx[k - K_FX];
    return 0.0f;
}
static void knob_text_of(int k, float x, char *b)   /* as knob k says it, at x */
{
    char t[12];
    b[0] = 0;
    if (k == AT_CUTOFF) {
        float lo = AT_CUT_MIN_HZ[opt.v[OP_FINE + AT_OPT_CUT_MIN] % 3u];   /* (OPTIONS > CUTOFF MIN) */
        int_text((int32_t)(lo * fm_powf(2394.0f / lo, x) + 0.5f), t);
        text_cat(b, t);
        text_cat(b, " HZ");
    } else if (k == AT_DECAY) {
        int_text((int32_t)(200.0f * fm_powf(12.5f, x) + 0.5f), t);
        text_cat(b, t);
        text_cat(b, " MS");
    } else if (k == AT_TUNING) {
        int_text((int32_t)(400.0f + 80.0f * x + 0.5f), t);
        text_cat(b, t);
        text_cat(b, " HZ");
    } else if (k == AT_WAVE)                   /* the oscillator list: SAW, the combinations, SQUARE */
        text_cat(b, AT_OSC_NAME[at_osc_index(x)]);
    else if (k == AT_ENVMOD)
        pct_text(x * x * x, b);
    else if (k == K_STEPS)
        int_text(set.steps, b);
    else if (k == K_SCALE)
        text_cat(b, ACID_SCALES[scale_now()].short_name);
    else if (k == K_TEMPO) {
        int_text(set.tempo, t);
        text_cat(b, t);
        text_cat(b, sq.ext ? " EXT" : " BPM");
    } else if (k == K_CUT) {                   /* (at x: the web's table of values) */
        int i = (int)(x * (float)(FX_LOWCUTS - 1) + 0.5f);
        if (i) {
            int_text(FX_LOWCUT_HZ[i], b);
            text_cat(b, " HZ");
        } else
            text_cat(b, "OFF");
    }
    else if (k == K_TUR + TUR_NOTES) {
        int n = 1 + (int)(x * (float)TUR_MAX + 0.5f);
        if (n == TUR_ALL)
            text_cat(b, "ALL");
        else
            int_text(n, b);
    } else if (k >= K_LFO && k < K_LFO + 8) {
        int f = (k - K_LFO) % 4, v = (int)(x * (float)(LFO_N[f] - 1) + 0.5f);
        if (f == LFO_DEPTH)
            pct_text((float)v / (float)(LFO_DEPTHS - 1), b);
        else
            text_cat(b, f == LFO_WAVE ? LFO_WAVE_NAME[v] : f == LFO_RATE ? LFO_RATE_NAME[v] : LFO_DEST_NAME[v]);
    }
    else if (k == K_ROOT)
        text_cat(b, ACID_NOTE_NAMES[set.root]);
    else if (k == K_RATE)
        text_cat(b, RATE_NAME[rate_get()]);
    else if (k == K_SWING)
        swing_text(b);
    else if (k >= K_EUC && k < K_EUC + 3)
        int_text(euc_now(k - K_EUC), b);
    else if (k == K_FX + FX_DRIVE_TYPE)
        text_cat(b, FX_DRIVE_NAME[(int)(x * (float)(FX_DRIVE_TYPES - 1) + 0.5f)]);
    else if (k == K_FX + FX_MOD_TYPE)
        text_cat(b, FX_MOD_NAME[(int)(x * (float)(FX_MOD_TYPES - 1) + 0.5f)]);
    else if (k == K_FX + FX_DLY_TIME)
        text_cat(b, FX_DLY_NAME[(int)(x * (float)(FX_DLY_TIMES - 1) + 0.5f)]);
    else if (k == K_FX + FX_MOD_RATE) {        /* tenths of a hertz: "0.3 HZ", "6.4 HZ" */
        int32_t d = (int32_t)(0.5f * fm_powf(2.0f, 7.0f * x) + 0.5f);
        int_text(d / 10, t);
        text_cat(b, t);
        text_cat(b, ".");
        int_text(d % 10, t);
        text_cat(b, t);
        text_cat(b, " HZ");
    } else
        pct_text(x, b);
}
static void knob_text(int k, char *b) { knob_text_of(k, knob_value(k), b); }
#if SEQ_KEEPS
static uint8_t regrow_n;                       /* loaded_n then: another pattern came in since, it is not for it */
static uint8_t regrow_what;                    /* the pattern knobs turned since the last regrow (smk_regrow's bits) */
static float regrow_from;                      /* DENSITY as it was at the first of its turns */
static void regrow_note(int k, float was)
{
    if (k == K_SQ + SQ_GATE)                   /* (the notes' length: nothing to grow) */
        return;
    if (k == K_SQ + SQ_DENSITY && !(regrow_what & 1u))
        regrow_from = was;
    regrow_n = loaded_n;
    regrow_what |= k == K_SQ + SQ_ACCENT ? 2u : k == K_SQ + SQ_SLIDE ? 4u : k == K_SQ + SQ_RANGE ? 8u : 1u;
}
static void regrow_post(void)
{
    post(EV_REGROW, regrow_what ? regrow_what : 6u, (uint32_t)(((regrow_what & 1u) ? regrow_from : set.seqk[SQ_DENSITY]) * 1000.0f + 0.5f));
    regrow_what = 0;
}
#endif

/* the screen reader (fm1-reader, speak() below): a message went to it this frame, so speak() leaves be what it changed */
static uint8_t sp_said;
/* a message for a moment in the header, and to a screen reader: flags ANN_NOW, or ANN_NOW | ANN_KEEP when something did
 * not happen (said whole: what follows does not cut it off) */
static void say_as(const char *a, const char *b, uint32_t flags)
{
    uint32_t i;
    char t[48];
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1300u;
    ui.redraw = 1;
    if (ann_on()) {
        t[0] = 0;
        text_cat(t, ui.msg[0]);
        if (ui.msg[1][0]) {
            text_cat(t, " ");
            text_cat(t, ui.msg[1]);
        }
        ann_say(t, 0, flags);
        sp_said = 1;
    }
}
void app_say(const char *a, const char *b) { say_as(a, b, ANN_NOW); }
void app_redraw(void) { ui.redraw = 1; }
static void app_warn(const char *a, const char *b) { say_as(a, b, ANN_NOW | ANN_KEEP); }

static uint8_t redraw_head, redraw_low;        /* the main page's header alone (the note, PLAY), its dials alone */
static void scale_put(int pos)                 /* by its place in the menu */
{
    int v = SCALE_ORDER[pos < 0 ? 0 : pos >= SCALES_N ? SCALES_N - 1 : pos];
    if (v == scale_now())
        return;
    scale_want = (int8_t)v;
    post(EV_SCALE, (uint32_t)v, 0);
    set_dirty = 1;
    ui.redraw = 1;
}
static void scale_step(int d) { scale_put(scale_pos(scale_now()) + d); }
static void knob_turn(int k, int32_t det)
{
    int32_t v;
    float step = det > 1 || det < -1 ? 0.02f : 0.01f;
    if (k >= 0 && k < AT_NPARAMS) {
        float x = set.param[k];
        if (k == AT_WAVE) {                    /* one entry of the list a detent */
            int i = at_osc_index(x) + (det > 0 ? 1 : -1);
            if (i < 0 || i >= AT_NOSC)
                return;
            x = (float)i / (float)(AT_NOSC - 1);
        } else
            x = fm_clampf(x + (float)det * step, 0.0f, 1.0f);
        if (x == set.param[k])
            return;
        set.param[k] = x;
        post(EV_PARAM, (uint32_t)k, (uint32_t)(x * 1000.0f + 0.5f));
    } else if (k >= K_SQ && k < K_SQ + SQ_NKNOBS) {
        float *x = &set.seqk[k - K_SQ];
        float y = fm_clampf(*x + (float)det * step, k == K_SQ + SQ_GATE ? 0.05f : 0.0f, 1.0f);
        if (y == *x)
            return;
#if SEQ_KEEPS
        regrow_note(k, *x);
#endif
        *x = y;
        if (k != K_SQ + SQ_GATE)
            ui.regrow_at = plat_ms() + 120u;   /* regrow from the same seed once the knob rests */
    } else if (k == K_STEPS) {
        v = set.steps + det;
        set.steps = (uint8_t)(v < 1 ? 1 : v > ACID_MAX_STEPS ? ACID_MAX_STEPS : v);
    } else if (k == K_SCALE) {
        scale_step(det > 0 ? 1 : -1);
    } else if (k == K_TEMPO) {
        v = set.tempo + det;
        set.tempo = (uint16_t)(v < 30 ? 30 : v > 300 ? 300 : v);
    } else if (k == K_ROOT) {
        v = (set.root + det % 12 + 12) % 12;
        set.root = (uint8_t)v;
    } else if (k == K_CUT) {
        v = (int32_t)CUT_OF(&set) + (det > 0 ? 1 : -1);
        if (v < 0 || v >= FX_LOWCUTS)
            return;
        set.locked = (uint8_t)((set.locked & ~SET_CUT) | (uint32_t)v << 3);
        fx_low_cut((int)v);
    }
    else if (k >= K_TUR && k < K_TUR + TUR_N) {
        int f = k - K_TUR, lo = f == TUR_NOTES, hi = f == TUR_NOTES ? TUR_ALL : 100;
        v = tur[f] + (f == TUR_NOTES ? (det > 0 ? 1 : -1) : det * (det > 1 || det < -1 ? 4 : 2));
        v = v < lo ? lo : v > hi ? hi : v;
        if (v == tur[f])
            return;
        tur_put(f, (int)v);
    } else if (k == K_RATE)
        rate_put(rate_get() + (det > 0 ? 1 : -1));
    else if (k == K_SWING)
        swing_turn(det);
    else if (k >= K_EUC && k < K_EUC + 3)
        euc_put(k - K_EUC, euc_now(k - K_EUC) + (int)det);
    else if (k >= K_LFO && k < K_LFO + 8) {
        int f = (k - K_LFO) % 4;
        v = lfo_get((k - K_LFO) / 4, f) + (det > 0 ? 1 : -1);
        if (v < 0 || v >= LFO_N[f])
            return;
        lfo_put((k - K_LFO) / 4, f, (int)v);
    }
    else if (k == K_FX + FX_DRIVE_TYPE || k == K_FX + FX_MOD_TYPE || k == K_FX + FX_DLY_TIME) {
        int p = k - K_FX;
        int top = p == FX_DRIVE_TYPE ? FX_DRIVE_TYPES - 1 : p == FX_MOD_TYPE ? FX_MOD_TYPES - 1 : FX_DLY_TIMES - 1;
        v = (int32_t)set.fx[p] + (det > 0 ? 1 : -1);
        v = v < 0 ? 0 : v > top ? top : v;
        if ((float)v == set.fx[p])
            return;
        set.fx[p] = (float)v;
        post(EV_FX, (uint32_t)p, (uint32_t)(v * 1000));
    } else if (k >= K_FX && k < K_FX + FX_NPARAMS) {
        int p = k - K_FX;
        float y = fm_clampf(set.fx[p] + (float)det * step, 0.0f, 1.0f);
        if (y == set.fx[p])
            return;
        set.fx[p] = y;
        post(EV_FX, (uint32_t)p, (uint32_t)(y * 1000.0f + 0.5f));
    }
    if (k < K_TUR)                             /* (TURING's are not kept) */
        set_dirty = 1;
    if (ui.opts || ui.save || ui.list || ui.edit || ui.view)
        ui.redraw = 1;
    else
        redraw_low = 1;                        /* the main page: the dials alone */
}

static void octave_step(int32_t d)
{
    int32_t o = set.octave + d;
    char t[4];
    if (o < -2 || o > 2)
        return;
    post(EV_PANIC, 0, 0);
    set.octave = (int8_t)o;
    set_dirty = 1;
    t[0] = o < 0 ? '-' : '+';
    t[1] = (char)('0' + (o < 0 ? -o : o));
    t[2] = 0;
    app_say("OCTAVE", t);
}

static void slot_text(int i, char *t)          /* with its bank: "A07", "B34" */
{
    *t++ = i < NPRESETS ? 'A' : 'B';
    i %= NPRESETS;
    t[0] = (char)('0' + (i + 1) / 10);
    t[1] = (char)('0' + (i + 1) % 10);
    t[2] = 0;
}
static void preset_say(int i, const char *what)
{
    char t[24];
    slot_text(i, t);
    text_cat(t, " ");
    text_cat(t, pre_at(i)->name);
    app_say(what, t);
}
/* the state at power-on. The ninth page is saved as the first: the firmwares of before take a state on it for a broken one */
static int state_save(void)
{
    uint8_t page = set.page;
    int ok;
    if (page > 7u)
        set.page = 0;
    ok = plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0;
    set.page = page;
    return ok;
}
/* the preset, whole, into a slot under a name */
static void preset_save(int slot, const char *name)
{
    int i, ok;
    uint32_t q;
    for (i = 0; i < 15; i++)
        pre_edit(slot)->name[i] = name[i];
    q = plat_lock();                           /* (whole: a pattern may be coming in) */
    pre_edit(slot)->s = set;
    if (set.page > 7u)
        pre_edit(slot)->s.page = 0;            /* (as state_save) */
    pre_edit(slot)->used = 1;
    plat_unlock(q);
    ok = preset_flash(slot);
    ok = ok && state_save();   /* and the state at power-on */
    if (!ok) {
        app_warn("SAVE", "FAILED");
        return;
    }
    i = loaded_preset;
    cur_preset = loaded_preset = (int8_t)slot;
    set_dirty = 0;
    post(EV_SAVED, (uint32_t)slot, (uint32_t)(i + 1));
    preset_say(slot, "SAVED");
}
static uint8_t name_typed;                     /* the name on screen comes from the keys (the first one clears the one there was) */
static void save_new_name(void)
{
    name_rng ^= plat_ms() * 2654435761u;       /* when it was asked for: a different name each time */
    if (!name_rng)
        name_rng = 1u;
    acid_name(ui.save_name);
}
static void save_slot_to(int slot)             /* the slot's own name follows, unless SELECT gave a new one */
{
    int i;
    ui.save_slot = (int8_t)slot;
    if (ui.save_named)
        return;
    if (pre_at(slot)->used)
        for (i = 0; i < 15; i++)
            ui.save_name[i] = pre_at(slot)->name[i];
    else
        save_new_name();
}
#if PLAT_SMK37                                 /* (the FM-1's SAVE is the patterns' screen) */
/* SAVE: the screen opens on the preset loaded (or the list's cursor, or the first empty slot) */
static void save_open(void)
{
    int i, slot = ui.list ? ui.list_cur : cur_preset;
    if (slot < 0) {
        for (i = 0; i < NSLOTS && pre_at(i)->used; i++)
            ;
        slot = i < NSLOTS ? i : 0;
    }
    ui.save = 1;
    ui.save_yes = 0;
    ui.save_named = 0;
    name_typed = 0;
    ui.list = 0;
    ui.edit = 0;
    save_slot_to(slot);
}
#endif
/* the PRESETS encoder: the first turn opens the list on the preset loaded; then each detent moves the cursor
 * over the slots, and a saved preset under it loads at once */
static void preset_step(int32_t d)
{
    if (!ui.list) {
        ui.list = 1;
        ui.list_cur = (int8_t)(cur_preset >= 0 ? cur_preset : 0);
    } else {
        int c = ((ui.list_cur + d) % NSLOTS + NSLOTS) % NSLOTS;
        ui.list_cur = (int8_t)c;
        if (pre_at(c)->used)
            post(EV_LOAD, (uint32_t)c, 0);     /* running: it waits for the end of the pattern (NEXT) */
    }
    ui.del_t = 0;
    ui.list_until = plat_ms() + 6000u;
    ui.redraw = 1;
}
/* in the list, SEL or a white key: the preset loads at once (running too, without waiting for the pattern's end) */
static const uint8_t WHITE_KEY[16] = PLAT_WHITE_KEYS;
static int list_half(void) { return ui.list_cur / 16 * 16; }   /* the white keys: the sixteen the cursor is in */
static void preset_load_now(int c)
{
    ui.list_cur = (int8_t)c;
    ui.list_until = plat_ms() + 6000u;
    ui.del_t = 0;
    if (pre_at(c)->used)
        post(EV_LOAD, (uint32_t)c, 1);
    else
        app_warn("EMPTY", "NOT LOADED");
    ui.redraw = 1;
}
static void preset_delete(int slot)
{
    preset_t *p = pre_edit(slot);
    uint32_t i;
    p->used = 0;
    for (i = 0; i < sizeof p->name; i++)
        p->name[i] = 0;
    if (!preset_flash(slot)) {
        b_ed_slot = -1;                        /* (B: it is still there) */
        app_warn("DELETE", "FAILED");
        return;
    }
    if (cur_preset == slot)
        cur_preset = -1;
    post(EV_DROP, (uint32_t)slot, 0);
    app_say("DELETED", "");
}

/* ------------------------------------------------------------ the pattern mode --- */
/* KNOB BANK: the sixteen pads are the patterns (the presets) of a bank, OCT -/+ (and < >) its
 * sixteens, 1..64; KNOB BANK or FADER BANK held + OCT -/+: BANK A (the user's) or BANK B (the classics'). A pad: that pattern at
 * the end of the one playing. KNOB BANK held + pads: a chain, in the order they are tapped, round and round. FADER BANK
 * held + a pad: the pattern there is kept in it; in use, the same pad again writes over it. A new one gets a name by
 * chance: MOD (the FM-1: SELECT) walks through others, or the SMK-37's 37 keys write it (C3 A .. C#5 Z, D5 0 .. B5 9, C6 a space; < deletes). The
 * Held, either one's screen goes as it is let go, back to the one there was; tapped, it stays (KNOB BANK until its next tap,
 * FADER BANK until a pad is kept). The tempo is never a pattern's here. It is written to the flash when its name is settled */
/* On the FM-1 SEL is KNOB BANK and SAVE is FADER BANK; the sixteen white keys are the pads, the first four black ones and
 * SELECT the sixteens of the bank, PRESET its letter, ENV twice deletes the pattern there is (or the one waiting) */
#define PATT_TAP 400u                          /* ms: down for less, with no pad, is a tap */
static struct {
    uint8_t bank, patt_back;                   /* the pattern mode: the sixteen on the pads; the view it was entered from */
    uint8_t kb_hold, kb_used, kb_in;           /* KNOB BANK down; with pads meanwhile; the mode was already on */
    uint8_t letter;                            /* ... with OCT: A / B was chosen, and the screen stays */
    uint8_t chain_n;                           /* the chain being tapped */
    uint8_t fb_hold, fb_used, fb_in;           /* FADER BANK down: a pad keeps the pattern there; as KNOB BANK's */
    uint8_t fb_latch;                          /* ... tapped: the next pad does */
    uint32_t kb_t, fb_t;                       /* since when they are down */
    uint8_t cur_dirty;                         /* the pattern playing has changes not saved (looked at now and then) */
    uint32_t dirty_t;
    uint8_t patt_edit, patt_leave;             /* the editor was open; back to where it was once nothing is asked */
    int8_t over;                               /* the slot in use that asks for its pad again, -1 none */
    uint8_t naming, name_c;                    /* a pattern just kept: its name may change (slot naming - 1); MOD's place */
    uint32_t over_t, name_t, name_seed;        /* since when; */
} pt = {.over = -1};
#if PLAT_SMK37
#define PATT_LOAD B_KBANK
#define PATT_SAVE B_FBANK
#else
#define PATT_LOAD B_SEL
#define PATT_SAVE B_SAVE
#endif
static const char *const PATT_16[4] = {"1-16", "17-32", "33-48", "49-64"};
static int patt_saving(void) { return pt.fb_hold || pt.fb_latch; }
static int patt_on(void) { return ui.view == VIEW_PATT && !ui.edit && !ui.list && !ui.opts && !ui.save; }
#if PLAT_SMK37
static void smk_let_go(void);
#endif
static void patt_enter(void)
{
    if (ui.view != VIEW_PATT) {
        pt.patt_back = ui.view;
        pt.patt_edit = ui.edit;
        pt.bank = (uint8_t)(cur_preset >= 0 ? cur_preset / 16 : 0);
    }
    ui.view = VIEW_PATT;
    ui.edit = ui.list = 0;
#if PLAT_SMK37
    smk_let_go();
#endif
    pt.patt_leave = 0;
    ui.redraw = 1;
}
static void patt_bank(int32_t d)
{
    int b = pt.bank % 4 + (d > 0 ? 1 : -1);
    if (b < 0 || b > 3)
        return;
    pt.bank = (uint8_t)(pt.bank / 4 * 4 + b);
#if !PLAT_SMK37
    app_say("PATTERNS", PATT_16[b]);
#endif
    ui.redraw = 1;
}
static void patt_ab(int b)                     /* BANK A / B */
{
    pt.bank = (uint8_t)(pt.bank % 4 + 4 * b);
    pt.over = -1;
    app_say("BANK", b ? "B" : "A");
    ui.redraw = 1;
}
#if PLAT_SMK37
static int patt_letter(int b)                  /* KNOB BANK or FADER BANK held + OCT -/+; 1: it was that */
{
    if (!patt_on() || !(pt.kb_hold || pt.fb_hold))
        return 0;
    pt.letter = 1;
    patt_ab(b);
    return 1;
}
#endif
static void patt_name(int c)                   /* the c-th name by chance: the same place, the same name */
{
    name_rng = (pt.name_seed ^ (uint32_t)(c + 1) * 0x9E3779B9u) | 1u;
    acid_name(ui.save_name);
    acid_name(ui.save_name);
    pt.name_c = (uint8_t)c;
    name_typed = 0;
    pt.name_t = plat_ms();
    ui.redraw = 1;
}
#if !PLAT_SMK37
static uint8_t state_due;                      /* kept while it played: the state at power-on, once it stops */
#endif
static void patt_flash(int slot)
{
    int ok = preset_flash(slot);
    if (ok && !sq.running)                     /* (playing: one write, not two: each silences the sound a moment) */
        ok = state_save();
#if !PLAT_SMK37
    else
        state_due = (uint8_t)ok;
#endif
    if (ok)
        preset_say(slot, "SAVED");
    else {
        app_warn("SAVE", "FAILED");
        post(EV_UNSAVED, (uint32_t)slot, 0);
        set_dirty = 1;
    }
    ui.redraw = 1;
}
static void patt_named(void)                   /* the name is settled: kept */
{
    int i, slot = pt.naming - 1;
    if (!pt.naming)
        return;
    pt.naming = 0;
    for (i = 0; i < 15 && ui.save_name[i] == ' '; i++)
        ;
    if (i == 15 || !ui.save_name[i])
        patt_name(pt.name_c);
    for (i = 0; i < 15; i++)
        pre_edit(slot)->name[i] = ui.save_name[i];
    patt_flash(slot);
}
static void patt_store(int slot)
{
    int i, was = pre_at(slot)->used, was_at;
    uint32_t q;
    pt.over = -1;
    if (backup_hold) {
        app_warn("SAVE", "BACKUP RUNNING");
        return;
    }
    if (!was) {
        pt.name_seed = plat_ms() * 2654435761u ^ set.pattern.seed;
        patt_name(0);
        for (i = 0; i < 15; i++)
            pre_edit(slot)->name[i] = ui.save_name[i];
    }
    q = plat_lock();                           /* (whole: a pattern may be coming in) */
    pre_edit(slot)->s = set;
    if (set.page > 7u)
        pre_edit(slot)->s.page = 0;            /* (as state_save) */
    pre_edit(slot)->used = 1;
    plat_unlock(q);
    was_at = loaded_preset;
    cur_preset = loaded_preset = (int8_t)slot;
    set_dirty = 0;
    post(EV_SAVED, (uint32_t)slot, (uint32_t)(was_at + 1));
    if (was)
        patt_flash(slot);
    else
        pt.naming = (uint8_t)(slot + 1);
}
static int patt_plain(void) { return !ui.list && !ui.opts && !ui.save; }
static void patt_unlatch(void)                 /* FADER BANK's tap has had its pad */
{
    if (pt.fb_latch)
        pt.patt_leave = !pt.fb_in;
    pt.fb_latch = 0;
}
static void patt_pad(int i)
{
    int slot = pt.bank * 16 + i;
    char t[4];
    patt_named();
    ui.redraw = 1;
    slot_text(slot, t);
    if (patt_saving() || pt.over >= 0) {
        pt.fb_used = 1;
        if (slot == pt.over || (patt_saving() && !pre_at(slot)->used)) {
            patt_store(slot);
            patt_unlatch();
        } else if (pt.fb_hold || (pt.fb_latch && pt.over < 0)) {
            pt.over = (int8_t)slot;
            pt.over_t = plat_ms();
        } else {
            pt.over = -1;
            app_warn("CANCELLED", "NOT SAVED");
            patt_unlatch();
        }
        return;
    }
    pt.kb_used = pt.kb_hold;
    if (!pre_at(slot)->used) {
        app_warn(t, "EMPTY");
        return;
    }
    if (pt.kb_hold) {
        if (pt.chain_n < CHAIN_MAX)
            chain_new[pt.chain_n++] = (uint8_t)slot;
        app_say("CHAIN", t);
        return;
    }
    post(EV_LOAD, (uint32_t)slot, 2);          /* running: at the end of the pattern; the tempo stays */
    preset_say(slot, sq.running ? "NEXT" : "PATTERN");
}
static void patt_frame(uint32_t btn)           /* each frame: the banks let go, the waits */
{
    uint32_t now = plat_ms();
    if (pt.kb_hold && !(btn >> PATT_LOAD & 1u)) {
        pt.kb_hold = 0;
        if (pt.chain_n == 1)
            post(EV_LOAD, chain_new[0], 2);
        else if (pt.chain_n)
            post(EV_CHAIN, pt.chain_n, 0);
        pt.chain_n = 0;
        pt.patt_leave = pt.letter && !pt.kb_used ? 0 : pt.kb_in ? !pt.kb_used : pt.kb_used || now - pt.kb_t >= PATT_TAP;
        ui.redraw = 1;
    }
    if (pt.fb_hold && !(btn >> PATT_SAVE & 1u)) {
        pt.fb_hold = 0;
        if (!pt.fb_used && (pt.letter || now - pt.fb_t < PATT_TAP))
            pt.fb_latch = 1;
        else
            pt.patt_leave = !pt.fb_in;
        ui.redraw = 1;
    }
    if (!patt_on())
        pt.fb_latch = 0;
    else if (now - pt.dirty_t >= 200u) {
        uint8_t was = pt.cur_dirty;
        pt.dirty_t = now;
        pt.cur_dirty = (uint8_t)(cur_preset >= 0 && cur_preset == loaded_preset && draft_dirty());
        if (pt.cur_dirty != was)
            ui.redraw = 1;
    }
    if (pt.over >= 0 && (now - pt.over_t > 6000u || !patt_on())) {
        pt.over = -1;
        patt_unlatch();
        ui.redraw = 1;
    }
    if (pt.naming && ((int32_t)(now - pt.name_t) > 6000 || !patt_on()))
        patt_named();
    if (ui.view != VIEW_PATT)
        pt.patt_leave = 0;
    else if (pt.patt_leave && !pt.naming && pt.over < 0 && !pt.kb_hold && !pt.fb_hold) {
        pt.patt_leave = 0;
        ui.view = pt.patt_back;
        ui.edit = (uint8_t)(pt.patt_edit && patt_plain());
        ui.redraw = 1;
    }
}
static void patt_load_down(void)               /* KNOB BANK, SEL: the patterns; let go with nothing done, out of them if they were on */
{
    pt.kb_in = ui.view == VIEW_PATT && !ui.edit && !ui.list;
    pt.kb_hold = 1;
    pt.kb_t = plat_ms();
    pt.kb_used = pt.chain_n = pt.fb_latch = pt.letter = 0;
    patt_enter();
}
static void patt_save_down(void)               /* FADER BANK, SAVE */
{
    if (pt.fb_latch) {                         /* again: no */
        patt_unlatch();
        return;
    }
    if (pt.over < 0 && !pt.patt_leave)
        pt.fb_in = ui.view == VIEW_PATT && !ui.edit && !ui.list;
    pt.fb_hold = 1;
    pt.fb_t = plat_ms();
    pt.fb_used = pt.letter = 0;
    patt_enter();
}
#if !PLAT_SMK37
static int patt_key(int k, int down, int was)  /* the patterns on the keys, k 0..26; 1: it was theirs */
{
    int w, b = 0;
    if (!down || was || !patt_on())
        return 0;
    for (w = 0; w < 16 && WHITE_KEY[w] != k; w++)
        b += WHITE_KEY[w] < k;
    if (w < 16)
        patt_pad(w);
    else if (k - b < 4) {
        pt.bank = (uint8_t)(pt.bank / 4 * 4 + k - b);
        app_say("PATTERNS", PATT_16[k - b]);
        pt.over = -1;
        ui.redraw = 1;
    }
    return 1;
}
static void patt_delete(void)                  /* ENV: the one waiting, or the one there is; twice within two seconds */
{
    static int8_t which = -1;
    int c = pend_preset >= 0 ? pend_preset : cur_preset;
    if (backup_hold)
        app_warn("DELETE", "BACKUP RUNNING");
    else if (c < 0 || !pre_at(c)->used)
        app_warn("EMPTY", "NOT DELETED");
    else if (ui.del_t && which == c && plat_ms() - ui.del_t < 2000u) {
        ui.del_t = 0;
        if (pend_preset == c)
            pend_preset = -1;
        preset_delete(c);
    } else {
        char t[4];
        slot_text(c, t);
        pt.bank = (uint8_t)(c / 16);
        ui.del_t = plat_ms() | 1u;
        which = (int8_t)c;
        app_say("ENV AGAIN: DELETE", t);
    }
    ui.redraw = 1;
}
static uint32_t patt_lights(uint32_t *mid)     /* the keys: the patterns kept dim, the one there is bright, the one waiting (and the one asked over) blinking */
{
    uint32_t kl = 0, now = plat_ms();
    int w, k, b, n = pt.chain_n ? pt.chain_n : chain.n;
    const uint8_t *c = pt.chain_n ? chain_new : chain.slot;
    for (w = 0; w < 16; w++) {
        int slot = pt.bank * 16 + w, in = 0;
        uint32_t bit = 1u << WHITE_KEY[w];
        for (k = 0; k < n; k++)
            in |= c[k] == slot;
        if (slot == pt.over || slot == pend_preset ? now % 300u < 150u : slot == cur_preset || (in && now % 1000u < 700u))
            kl |= bit;
        else if (pre_at(slot)->used)
            *mid |= bit;
    }
    for (k = b = 0; k < NKEYS && b < 4; k++) {   /* the four sixteens */
        for (w = 0; w < 16 && WHITE_KEY[w] != k; w++)
            ;
        if (w < 16)
            continue;
        if (b++ == pt.bank % 4)
            kl |= 1u << k;
        else
            *mid |= 1u << k;
    }
    return kl;
}
#endif
#if PLAT_SMK37
static int rec_on(void);
#define EDITING (ui.edit || rec_on())          /* the cursor is on view: the editor, or EUCLID's SEQ REC */
#else
static int stp_seq(void);
#define EDITING (ui.edit || stp_seq())         /* the cursor is on view: the editor, or EUCLID's REC */
#endif
static int32_t view_base(void);
/* the editor: SELECT moves the cursor over the whole pattern (wrapping at its end); the page on view follows it */
static void edit_move(int32_t d)
{
    int32_t len = seq_len(), c = ((int32_t)ui.cursor + d) % len;
    ui.cursor = (uint8_t)(c < 0 ? c + len : c);
}
/* ------------------------------------------------------------ OPTIONS --- */
static const char *const OPT_LABEL[OP_N] = {"COLOR", "CONTRAST", "SCENE", "MIDI IN CH", "MIDI OUT CH", "SEQ NOTES OUT", "CLOCK OUT",
    "CLK OFFSET", "KNOB CC OUT",
#if PLAT_SMK37
    "FADER CC OUT",
#endif
    "PULSE WIDTH", "SQUARE DROOP", "SAW RESET", "SAW DROOP", "FILTER DRIVE", "SLIDE TIME", "AUTO LEGATO",
    "OTA SATURATION", "OUT SATURATION", "ANALOG DRIFT", "UNIT", "CUTOFF MIN",
    "PATTERN LOADS",
    "SOUND MODEL",
    "SEQUENCER",
};
static const char *const OPT_SECTION[OP_N] = {"DISPLAY", 0, 0, "MIDI", 0, 0, 0, 0, 0,
#if PLAT_SMK37
    0,
#endif
    "FINE TUNING", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    "PATTERNS",
    "SOUND",
    "SEQUENCER",
};
static void opt_value_text(int i, char *t)
{
    static const char *const FINE[AT_NOPTS][5] = {
        {"44 %", "47 %", "50 %", "53 %", "56 %"}, {"NONE", "8 HZ", "15 HZ", "30 HZ", "60 HZ"},
        {"1 US", "3 US", "8 US", "20 US"}, {"0.7 HZ", "3 HZ", "8 HZ", "15 HZ"}, {"0 DB", "+6 DB", "+12 DB"},
        {"AUTO 120 MS", "23 MS", "60 MS", "120 MS", "220 MS"},
        {"OFF", "ON"}, {"NONE", "SOFT", "HARD"}, {"NONE", "SOFT", "HARD"},
        {"NONE", "SUBTLE", "MARKED", "HEAVY"}, {"1", "2", "3", "4"}, {"314 HZ", "60 HZ", "30 HZ"}};
    int v = opt.v[i];
    t[0] = 0;
    if (i == OP_PATT) {
        text_cat(t, v ? "ALL" : "SEQ ONLY");
        return;
    }
    if (i == OP_MODEL) {
        text_cat(t, v ? "B CIRCUIT" : "A CLASSIC");
        return;
    }
    if (i == OP_FINE + AT_OPT_SLIDE && v == 0 && opt.v[OP_MODEL]) {
        text_cat(t, "AUTO 23 MS");
        return;
    }
    if (i == OP_COLOR)
        text_cat(t, PALETTE[v].name);
    else if (i == OP_SCENE)
        text_cat(t, v ? "NOTES" : "RIDE");
    else if (i == OP_MIDI_IN && v == 0)
        text_cat(t, "ALL");
    else if (i == OP_MIDI_IN || i == OP_MIDI_OUT)
        int_text(i == OP_MIDI_IN ? v : v + 1, t);
    else if (i == OP_CLK_OFS) {                /* "+12 MS", "0 MS", "-5 MS" */
        if (v > CLK_OFS_MAX)
            text_cat(t, "+");
        int_text(v - CLK_OFS_MAX, t + (v > CLK_OFS_MAX));
        text_cat(t, " MS");
    }
    else if (i < OP_FINE || i == OP_SEQ)
        text_cat(t, v ? "ON" : "OFF");
    else
        text_cat(t, FINE[i - OP_FINE][v]);
}
static void opt_change(int i, int32_t e)       /* a step through item i's choices (no wrap) */
{
    int32_t v = opt.v[i] + (e > 0 ? 1 : -1), n = opt_count(i);
    if (v < 0 || v >= n)
        return;
    opt.v[i] = (uint8_t)v;
    ui.opt_dirty = 1;
    if (i == OP_COLOR || i == OP_CONTRAST) {
        theme_apply(opt.v[OP_COLOR], opt.v[OP_CONTRAST]);
        lcd_fill(0, 0, 240, 240, C_BLACK);
    } else if (i >= OP_FINE && i < OP_FINE_END)
        post(EV_OPTION, (uint32_t)(i - OP_FINE), (uint32_t)v);
    else if (i == OP_MODEL)
        post(EV_OPTION, AT_OPT_MODEL, (uint32_t)v);
}
static void opt_close(void)
{
    ui.opts = 0;
    if (ui.opt_dirty && !backup_hold) {
        ui.opt_dirty = 0;
        if (plat_store_save(OBJ_OPTIONS, &opt, sizeof opt) == 0)
            app_say("OPTIONS", "SAVED");
        else
            app_warn("OPTIONS", "NOT SAVED");
    }
    ui.redraw = 1;
}
#if PLAT_SMK37
static void home_pages(void)                   /* PATCH: VCF, VOICE; from anywhere else, straight to VCF */
{
    set.page = (uint8_t)(ui.edit || ui.list || ui.view || set.page >= 1u ? 0u : set.page + 1u);
    ui.view = 0;
    ui.edit = 0;
    ui.list = 0;
    set_dirty = 1;
    ui.redraw = 1;
}
#else
static int tab_now(void) { return ui.edit ? TAB_EDIT : set.page; }
static int group_now(void)                     /* the group of the page there is */
{
    int g, i;
    for (g = 0; g < NGROUPS; g++)
        for (i = 0; i < GROUP_N[g]; i++)
            if (GROUP[g][i] == tab_now())
                return g;
    return 0;
}
static uint8_t tab_last[NGROUPS];              /* where each was left */
static uint8_t lock_page;                      /* the last page with knobs to lock (HOME's, FX's, LFO's): on EDIT's pages, ARP's are its */
static void tabs_note(void)                    /* each frame */
{
    int g = group_now(), i;
    if (ui.view || ui.list)
        return;
    for (i = 0; GROUP[g][i] != tab_now(); i++)
        ;
    tab_last[g] = (uint8_t)i;
    if (g != GRP_EDIT)
        lock_page = set.page;
}
static void group_open(int g)                  /* its button: there already, the next one; from elsewhere the one it was left on (HOME: VCF; EDIT: the editor) */
{
    int i = g == GRP_HOME || g == GRP_EDIT ? 0 : tab_last[g];
    if (group_now() == g && !ui.view && !ui.list) {
        for (i = 0; GROUP[g][i] != tab_now(); i++)
            ;
        i = (i + 1) % GROUP_N[g];
    }
    ui.view = ui.list = 0;
    ui.edit = GROUP[g][i] == TAB_EDIT;
    if (!ui.edit)
        set.page = GROUP[g][i];
    else if (ui.cursor >= seq_len())
        ui.cursor = 0;
    set_dirty = 1;
    ui.redraw = 1;
}
#endif

static float smk_absf(float x) { return x < 0.0f ? -x : x; }
static uint8_t euc_want[3];                    /* EUCLID's values just asked for, until the render has them (euc_t) */
static uint32_t euc_t;
static uint8_t rec_free;                       /* the SMK-37's SEQ REC on EUCLID, from an empty ring: step after step, as there are no hits to go by */
static int euc_now(int k)                      /* EUCLID's hits, steps or rotation */
{
    if (euc_t && (int32_t)(plat_ms() - euc_t) < 150)
        return euc_want[k];
    euc_t = 0;
    return k == EUC_HITS ? euc_count() : k == EUC_STEPS ? seq_top() : euc_rot;
}
static void euc_put(int k, int v)              /* one of them to v: the steps are laid at once */
{
    int i, n, was[3];
    rec_free = 0;
    for (i = 0; i < 3; i++)
        was[i] = euc_now(i);
    n = was[EUC_STEPS];
    v = k == EUC_HITS ? (v < 0 ? 0 : v > n ? n : v) : k == EUC_STEPS ? (v < 1 ? 1 : v > ACID_MAX_STEPS ? ACID_MAX_STEPS : v)
                                                    : ((v % n) + n) % n;
    if (v == was[k])
        return;
    was[k] = v;
    if (k == EUC_STEPS) {
        was[EUC_HITS] = was[EUC_HITS] > v ? v : was[EUC_HITS];
        was[EUC_ROTATE] %= v;
    }
    for (i = 0; i < 3; i++)
        euc_want[i] = (uint8_t)was[i];
    euc_t = plat_ms() | 1u;
    if (ui.regrow_at) {                        /* a pattern knob still resting: first that */
        ui.regrow_at = 0;
        if (regrow_n == loaded_n)
            regrow_post();
        regrow_what = 0;
    }
    post(EV_EUCLID, (uint32_t)k, (uint32_t)v);
#if PLAT_SMK37                                 /* (the FM-1 has it on the screen, over the knob) */
    static const char *const NAME[3] = {"HITS", "STEPS", "ROTATE"};
    char t[12], d[4];
    int_text(v, t);
    if (k == EUC_HITS) {
        text_cat(t, "/");
        int_text(n, d);
        text_cat(t, d);
    }
    app_say(NAME[k], t);
#endif
    set_dirty = 1;
    ui.redraw = 1;
}
static void rate_put(int v)                    /* RATE_NAME's */
{
    v = v < 0 ? 0 : v >= RATES ? RATES - 1 : v;
    if (v != rate_get()) {
        set.pattern.rate = (uint8_t)((set.pattern.rate & ~7u) | (uint32_t)(v ^ RATE_16));
        set_dirty = 1;
    }
#if PLAT_SMK37
    app_say("RATE", RATE_NAME[v]);
#endif
}
static void swing_text(char *t)                /* "62%" */
{
    int_text(50 + swing_get(), t);
    text_cat(t, "%");
}
static void swing_turn(int32_t e)              /* SEQ + K1, 1 % a detent */
{
    int v = swing_get() + (int)e;
    set.pattern.rate = (uint8_t)((set.pattern.rate & 7u) | (uint32_t)(v < 0 ? 0 : v > SWING_N ? SWING_N : v) << 3);
    set_dirty = 1;
#if PLAT_SMK37
    char t[8];
    swing_text(t);
    app_say("SWING", t);
#endif
    ui.redraw = 1;
}
static int lock_of(int kn)                     /* a page's knob -> its lock, -1: it has none */
{
    return kn >= 0 && kn < AT_NPARAMS ? kn : kn >= K_FX && kn < K_FX + FX_NPARAMS ? LK_FX + kn - K_FX : kn == K_CUT ? LK_CUT
         : kn >= K_LFO && kn < K_LFO + 8 ? LK_LFO + kn - K_LFO : -1;
}
static int lock_knob(int k)                    /* ... and back */
{
    return k < AT_NPARAMS ? k : k < LK_CUT ? K_FX + k - LK_FX : k == LK_CUT ? K_CUT : K_LFO + k - LK_LFO;
}
static const char *lock_name(int k)
{
    int p, i, kn = lock_knob(k);
    if (kn == AT_WAVE)
        return "WAVE";                         /* (ALGO's, on the FM-1: on no page) */
    for (p = 0; p < NPAGES; p++)
        for (i = 0; i < 4; i++)
            if (PAGE_KNOB[p][i] == kn)
                return PAGE_NAME[p][i];
    return "";
}
#if !PLAT_SMK37
#define NKEYS37 37                             /* counted as the SMK-37's: the FM-1's key k is its k + 5 */
static uint64_t plat_keys37(void) { return (uint64_t)plat_keys() << 5; }
#endif
static uint8_t key_snd[NKEYS37];               /* the note each key plays here + 1: it ends that one */
/* the scale there is: a key out of it plays the nearest note in it (as near above as below: the one below), for all that is
 * played or written with the keys. CHROMATIC and the owner's tunings have every key */
#if !PLAT_SMK37
static uint8_t key_note[NKEYS];                /* the note each key sent out + 1 */
#endif
static int smk_fit(int i)                      /* key 0..36 -> the one that sounds */
{
    const acid_scale_t *sc = &ACID_SCALES[scale_now()];
    int d, k, pc = i - set.root - sq_xpose + 60;
    for (d = 0; d < 14; d++) {                 /* 0, -1, +1, -2, +2 ... */
        int at = d & 1 ? -(d + 1) / 2 : d / 2;
        for (k = 0; k < sc->n; k++)
            if (sc->s[k] == (pc + at) % 12)
                return i + at;
    }
    return i;
}
static int smk_snd_off(int i)                  /* key i up: its note, to end; -1: none, or another key down has it */
{
    int k, n = key_snd[i];
    key_snd[i] = 0;
    for (k = 0; n && k < NKEYS37; k++)
        if (key_snd[k] == n)
            return -1;
    return n - 1;
}
#if PLAT_SMK37
#define EUC_VIEW (ui.view == VIEW_EUCLID)
#else
#define EUC_VIEW (set.page == PG_EUC && !ui.edit && !ui.view)
#endif
static void smk_len(int n)                     /* the sequencer's steps */
{
    char t[4];
    if (n == seq_len())
        return;
    set.steps = (uint8_t)n;
    if (ui.cursor >= n)
        ui.cursor = (uint8_t)(n - 1);
    int_text(n, t);
    app_say("STEPS", t);
    set_dirty = 1;
    ui.redraw = 1;
}
static void smk_steps_to(int n)                /* the last step's pad, and 16 more each time; on the EUCLID screen its hits are laid again in them */
{
    int was = EUC_VIEW ? euc_now(EUC_STEPS) : seq_len();
    if ((was - 1) % 16 + 1 != n)               /* another pad: in the sixteen the last step is in */
        n += (was - 1) / 16 * 16;
    else if (was + 16 <= ACID_MAX_STEPS)       /* the same pad again: 16 more, and round */
        n = was + 16;
    if (EUC_VIEW) {
        euc_put(EUC_STEPS, n);
        return;
    }
    smk_len(n);
}
/* SEQ held + two pads (the FM-1's white keys): the loop from one to the other, on the page there is; the first one still down, another pad moves its
 * other end. One pad alone ends it, and STEPS stay as they were; with no loop it is the last step */
static void smk_loop(int base, int a, int b)
{
    int lo = base + (a < b ? a : b), hi = base + (a < b ? b : a), n = seq_len();
    char t[12];
    if (lo >= n) {
        app_warn("LOOP", "PAST THE END");
        return;
    }
    hi = hi < n ? hi : n - 1;
    post(EV_LOOP, (uint32_t)lo, (uint32_t)hi + 1u);
    int_text(lo + 1, t);
    text_cat(t, "-");
    int_text(hi + 1, t + (lo + 1 > 9 ? 3 : 2));
    app_say("LOOP", t);
    ui.redraw = 1;
}
static void loop_one(int p)                    /* one pad alone, the p-th from 1 */
{
    if (loop_e) {
        post(EV_LOOP, 0, 0);
        app_say("LOOP", "OFF");
        ui.redraw = 1;
    } else
        smk_steps_to(p);
}
#if !PLAT_SMK37
/* ------------------------------------------------ the FM-1's keys as steps --- */
/* The sixteen white keys are the steps of a page, lit as they are; the first four black ones the pages (1-16 .. 49-64):
 *   REC   the step sequencer, in the editor (from any other page it opens it) or on EUCLID's ring: a key is a step: a tap puts its note
 *         (hard: accented), or takes away the one there; a longer hold only goes to it. Held, K1..K4 are its NOTE, OCTAVE, ACC / SLIDE and GATE; in the
 *         editor held or not. SELECT the next step. On another page, over
 *   ARP   step locks, on any page: a key held (several: all) + K1..K4 is that knob's value for its step alone (ALGO: the WAVE); on EDIT's
 *         pages the knobs are those of the last page of HOME's, FX's or LFO's, on the screen while a key is held. + ARP, its locks go.
 *         The keys change no notes. The locks are not kept with the preset
 * The same button again: notes as ever, they play, or transpose what runs */
enum { STP_SEQ = 1, STP_LOCK };
#define STP_TAP_MS 400u                        /* a key on a note, held longer: only its step chosen */
static struct {
    uint8_t on, page;                          /* STP_SEQ, STP_LOCK, 0; STP_LOCK's sixteen (STP_SEQ's: the cursor's) */
    uint8_t back;                              /* REC came from the editor: back to it */
    uint8_t marked;                            /* UNDO's point is set for this hold */
    uint32_t mine;                             /* the keys that went down as steps (or pages): their release is no note's */
    uint32_t held;                             /* a bit a white key down */
    uint32_t arm;                              /* STP_SEQ: of those, the ones on a note: let go of soon, no knob turned, it goes */
    uint32_t at[16];                           /* ... down then */
    uint8_t step[16];                          /* the step each of them holds */
    int8_t lk;                                 /* the lock being turned (-1 none) and its value, 0..200 */
    uint8_t lk_v, lk_st;
    uint32_t lk_at;                            /* turned then (ms | 1), still to be said; 0 no */
} stp = {.lk = -1};
static int stp_on(void) { return stp.on == STP_LOCK && !ui.view && !ui.list && !ui.opts && !ui.save; }
static int stp_seq(void) { return stp.on == STP_SEQ && (ui.edit || (set.page == PG_EUC && !ui.view)) && !ui.list && !ui.opts && !ui.save; }
static int stp_base(void) { return stp.on == STP_SEQ ? ui.cursor / 16 * 16 : stp.page * 16; }
static void stp_say(int st)                    /* "STEP 5" */
{
    char a[12];
    a[0] = 0;
    text_cat(a, "STEP ");
    int_text(st + 1, a + 5);
    app_say(a, sq.grid.gate[st] ? "" : "REST");
}
static void stp_rec(void)                      /* REC */
{
    if (stp_seq()) {
        stp.on = 0;
        ui.edit = ui.edit && stp.back;
    } else {
        int ring = set.page == PG_EUC && !ui.edit && !ui.view && !ui.list;
        stp.back = ring || (ui.edit && !ui.list);
        stp.on = STP_SEQ;
        ui.edit = !ring;
        if (ui.cursor >= seq_len())
            ui.cursor = 0;
    }
    stp.held = 0;
    ui.list = ui.view = 0;
    ui.redraw = 1;
    app_say("KEYS", stp.on ? "STEPS" : "NOTES");
}
static void stp_locks(void)                    /* ARP: the page stays */
{
    if (stp_on())
        stp.on = 0;
    else {
        stp.page = (uint8_t)((ui.edit || stp_seq() ? ui.cursor : sq.running ? sq.step : 0) / 16);
        stp.on = STP_LOCK;
        ui.list = ui.view = 0;
    }
    stp.held = 0;
    ui.redraw = 1;
    app_say("KEYS", stp.on ? "STEP LOCKS" : "NOTES");
}
static int stp_page(void) { return ((stp_on() && stp.held) || patt_on()) && group_now() == GRP_EDIT ? lock_page : set.page; }   /* whose K1..K4 are now */
static int stp_key(int k, int down, int was)   /* key k, 0..26; 1: it was the steps' */
{
    uint32_t bit = 1u << k;
    int w, b = 0, st, seq = stp_seq();
    if (!down) {
        if (!was || !(stp.mine & bit))
            return 0;
        stp.mine &= ~bit;
        for (w = 0; w < 16; w++)
            if (WHITE_KEY[w] == k && (stp.held >> w & 1u)) {
                stp.held &= ~(1u << w);
                st = stp.step[w];
                if (seq && (stp.arm >> w & 1u) && plat_ms() - stp.at[w] < STP_TAP_MS) {
                    post(EV_EDIT, (uint32_t)st, ED_SETGATE | (stp.marked ? ED_KEEP : 0u));
                    stp.marked = 1;
                    set_dirty = 1;
                }
                stp.arm &= ~(1u << w);
                ui.redraw = 1;
            }
        return 1;
    }
    if (was)
        return (stp.mine & bit) != 0;
    if (!seq && !stp_on())
        return 0;
    stp.mine |= bit;
    for (w = 0; w < 16 && WHITE_KEY[w] != k; w++)
        b += WHITE_KEY[w] < k;
    if (w == 16) {                             /* a black key: the b-th page of steps */
        char t[8];
        b = k - b;
        if (b < 4 && b * 16 < seq_len()) {
            if (seq) {
                st = b * 16 + ui.cursor % 16;
                ui.cursor = (uint8_t)(st < seq_len() ? st : seq_len() - 1);
            } else {
                stp.page = (uint8_t)b;
                if (EDITING)
                    ui.cursor = (uint8_t)(b * 16);
            }
            int_text(b * 16 + 1, t);
            text_cat(t, "-");
            int_text(b * 16 + 16, t + (b ? 3 : 2));
            app_say("STEPS", t);
        } else if (b < 4)
            app_warn("NO MORE", "STEPS");
        return 1;
    }
    st = stp_base() + w;
    if (st >= seq_len()) {
        app_warn("NO MORE", "STEPS");
        return 1;
    }
    if (!stp.held)
        stp.marked = 0;
    stp.held |= 1u << w;
    stp.step[w] = (uint8_t)st;
    ui.redraw = 1;
    if (seq) {
        ui.cursor = (uint8_t)st;               /* (the header says which it is, and its note) */
        stp.at[w] = plat_ms();
        stp.arm &= ~(1u << w);
        if (sq.grid.gate[st])
            stp.arm |= 1u << w;
        else {                                 /* a rest: its note at once */
            post(EV_EDIT, (uint32_t)st, ED_SETGATE | (stp.marked ? ED_KEEP : 0u) | 1u << 8);
            if (touch_vel((uint32_t)k) >= ACCENT_VEL)
                post(EV_EDIT, (uint32_t)st, ED_SETACC | ED_KEEP | 1u << 8);
            stp.marked = 1;
            set_dirty = 1;
        }
        if (!ui.edit && ann_on())
            stp_say(st);
        return 1;
    }
    stp.lk = -1;
    if (ui.edit)
        ui.cursor = (uint8_t)st;
    stp_say(st);
    return 1;
}
/* SEQ held, on any page but a list's: the white keys are the steps of the page on view: one, the last step; two, the loop. SEQ
 * let go after that is nothing else */
static uint32_t seq_down;                      /* SEQ down since (ms | 1), 0 up */
static uint8_t seq_used, seq_said;             /* a key meanwhile; held long enough, and said */
static struct { uint8_t key, used, base; } lp; /* the first key held (the w-th white one, from 1), a second one with it, its page */
static int32_t view_base(void);
static int seq_keys(void) { return !ui.opts && !ui.save && !ui.list && !patt_on(); }
static int seq_base(void) { return stp_seq() ? stp_base() : view_base(); }
static int seq_key(int k, uint32_t keys, int was)   /* key k; 1: it was SEQ's */
{
    uint32_t bit = 1u << k;
    int w, p;
    for (w = 0; w < 16 && WHITE_KEY[w] != k; w++)
        ;
    if (!(keys & bit)) {
        if (!was || w == 16 || lp.key != w + 1)
            return 0;
        p = lp.key;
        lp.key = 0;
        stp.mine &= ~bit;
        if (!lp.used)
            loop_one(p);
        return 1;
    }
    if (was || !(plat_buttons() >> B_SEQ & 1u) || ui.oct_hold || !seq_keys())
        return 0;
    seq_used = 1;
    if (w == 16 && (stp_on() || stp_seq()))    /* (their pages) */
        return 0;
    stp.mine |= bit;
    if (w == 16)
        return 1;
    if (lp.key && (keys >> WHITE_KEY[lp.key - 1] & 1u)) {
        lp.used = 1;
        smk_loop(lp.base, lp.key - 1, w);
    } else {
        lp.key = (uint8_t)(w + 1);
        lp.used = 0;
        lp.base = (uint8_t)seq_base();
    }
    return 1;
}
static uint32_t seq_lights(uint32_t *mid)      /* the keys then: the loop, or the last step, bright; the others there are dim */
{
    uint32_t kl = 0;
    int w, n = seq_len();
    for (w = 0; w < 16; w++) {
        int st = seq_base() + w;
        if (st < n && (loop_on() ? st >= loop_a && st <= loop_last() : st == n - 1))
            kl |= 1u << WHITE_KEY[w];
        else if (st < n)
            *mid |= 1u << WHITE_KEY[w];
    }
    return kl;
}
static int stp_edit(int e_no, int32_t e)       /* REC, a key held + K1..K4: its step's note, octave, ACC / SLIDE, gate; 1: it was that */
{
    static const uint8_t OP[4] = {ED_SEMI, ED_OCT, ED_ARTIC, ED_GATE};
    int i;
    if (e_no < EN_K1 || e_no > EN_K4 || ui.oct_hold)
        return 0;
    for (i = 0; i < 16; i++)
        if (stp.held >> i & 1u) {
            post(EV_EDIT, stp.step[i], (uint32_t)OP[e_no - EN_K1] | (stp.marked ? ED_KEEP : 0u) | (e > 0 ? 1u : 0u) << 8);
            stp.marked = 1;
        }
    stp.arm = 0;
    set_dirty = 1;
    ui.redraw = 1;
    return 1;
}
static int lock_list(int k)                    /* a lock that is a list's: its choices; 0: a value */
{
    return k == AT_WAVE ? AT_NOSC : k == LK_FX + FX_DRIVE_TYPE ? FX_DRIVE_TYPES : k == LK_FX + FX_MOD_TYPE ? FX_MOD_TYPES
         : k == LK_FX + FX_DLY_TIME ? FX_DLY_TIMES : k == LK_CUT ? FX_LOWCUTS : k >= LK_LFO ? LFO_N[(k - LK_LFO) % 4] : 0;
}
static int stp_turn(int e_no, int32_t e)       /* an encoder with steps held; 1: it was theirs */
{
    int i, k, n, v, kn;
    if (e_no == EN_SELECT)                     /* (the tempo, as ever) */
        return 0;
    kn = e_no == EN_ALGO ? AT_WAVE : e_no >= EN_K1 && e_no <= EN_K4 ? PAGE_KNOB[stp_page()][e_no - EN_K1] : K_NONE;
    if (kn == K_NONE)
        return 1;
    if ((k = lock_of(kn)) < 0) {
        app_warn("NO STEP LOCK", "HERE");
        return 1;
    }
    if (stp.lk != k) {
        for (i = 0; !(stp.held >> i & 1u); i++)
            ;
        stp.lk = (int8_t)k;
        stp.lk_st = stp.step[i];
        stp.lk_v = steps.lock[stp.lk_st][k];
        if (stp.lk_v == LOCK_NONE)
            stp.lk_v = (uint8_t)(200.0f * fm_clampf(knob_value(kn), 0.0f, 1.0f) + 0.5f);
    }
    v = stp.lk_v;
    if ((n = lock_list(k)) != 0) {
        v = lock_pick((uint8_t)v, n) + (e > 0 ? 1 : -1);
        v = v < 0 ? 0 : v >= n ? n - 1 : v;
        v = (v * 200 + (n - 1) / 2) / (n - 1);
    } else
        v += (int)e * (e > 1 || e < -1 ? 4 : 2);
    stp.lk_v = (uint8_t)(v < 0 ? 0 : v > 200 ? 200 : v);
    for (i = 0; i < 16; i++)
        if (stp.held >> i & 1u) {
            post(EV_LOCK, stp.step[i], (uint32_t)k | LOCK_ABS | (stp.marked ? LOCK_KEEP : 0u) | (uint32_t)stp.lk_v << 8);
            stp.marked = 1;
        }
    stp.lk_at = plat_ms() | 1u;
    return 1;
}
static int stp_button(uint32_t k)              /* a button with steps held; 1: it was theirs */
{
    int i;
    if (k != B_ARP)
        return 0;
    for (i = 0; i < 16; i++)
        if (stp.held >> i & 1u) {
            post(EV_LOCK, stp.step[i], LOCK_CLEAR | (stp.marked ? LOCK_KEEP : 0u));
            stp.marked = 1;
        }
    stp.lk = -1;
    stp.lk_at = 0;
    app_say("NO LOCKS", "");
    return 1;
}
static void stp_frame(void)                    /* the lock turned, said: "5 CUTOFF", its value */
{
    char a[16], t[24];
    tabs_note();
    if (stp.on == STP_SEQ && !ui.edit && !ui.view && set.page != PG_EUC)   /* the editor left: the keys are notes */
        stp.on = 0;
    if (stp.page && stp.page * 16 >= seq_len())
        stp.page = (uint8_t)((seq_len() - 1) / 16);
    if (!stp.lk_at || plat_ms() - stp.lk_at < 40u)
        return;
    stp.lk_at = 0;
    int_text(stp.lk_st + 1, a);
    text_cat(a, " ");
    text_cat(a, lock_name(stp.lk));
    knob_text_of(lock_knob(stp.lk), (float)stp.lk_v / 200.0f, t);
    app_say(a, t);
}
static uint32_t stp_lights(uint32_t *mid)      /* the keys: a note bright, held on dim, the one playing the other way; a lock blinks, and REC's step */
{
    uint32_t kl = 0, now = plat_ms();
    const acid_grid_t *g = &sq.grid;
    int w, k, b, n = seq_len();
    for (w = 0; w < 16; w++) {
        int st = stp_base() + w, lit, half;
        uint32_t bit = 1u << WHITE_KEY[w];
        if (st >= n)
            break;
        lit = g->gate[st] && !g->tie[st];
        half = g->gate[st] && g->tie[st];
        if (lit && stp.on == STP_LOCK && step_locked(st) && now % 1000u < 250u)
            lit = 0, half = 1;
        if (sq.running && st == sq.step)
            lit = !lit, half = 0;
        if (stp.held >> w & 1u)
            lit = 1;
        if (stp.on == STP_SEQ && st == ui.cursor)
            lit = now % 300u < 150u, half = 0;
        if (lit)
            kl |= bit;
        else if (half)
            *mid |= bit;
    }
    for (k = b = 0; k < NKEYS && b < 4; k++) {   /* the pages there are, the one on the keys bright */
        for (w = 0; w < 16 && WHITE_KEY[w] != k; w++)
            ;
        if (w < 16)
            continue;
        if (b == stp_base() / 16)
            kl |= 1u << k;
        else if (b * 16 < n)
            *mid |= 1u << k;
        b++;
    }
    return kl;
}
static int lock_seen(int kn)                   /* a step held and it has a lock of this knob: it, 0..200; else -1 */
{
    int k = lock_of(kn), i;
    for (i = 0; i < 16 && k >= 0 && stp_on(); i++)
        if (stp.held >> i & 1u) {
            uint8_t l = steps.lock[stp.step[i]][k];
            return l == LOCK_NONE ? -1 : l;
        }
    return -1;
}
#endif

#if PLAT_SMK37
/* ------------------------------------------------------------ the SMK-37 --- */
/* The SMK-37 Pro's own controls (fm1-base's smk37 board, APP_SMK_8ENC). Everything of the FM-1's panel works as on the
 * FM-1 (the 27 middle keys, the 14 buttons); on top of it:
 *   K1..K8   always, whatever the page: CUTOFF, RESO, ENV MOD, DECAY / ACCENT, and the pattern's DENSITY, ACCENTS,
 *            SLIDES; with OCT- held K6..K8 are TUNE, WAVE, VOLUME. The same in EUCLID, the editor and SEQ REC: there
 *            the faders, the pads and the keys do the sequence (only a menu's list has K6 walk it)
 *   PATCH    VCF, VOICE;  PARA  SEQ, PATTERN (OCT- + PARA: the step editor)
 *   BT       the presets; again, the one under the cursor at once (OCT- + BT: save this one)
 *   SCALE    the scales: < >, F1 or MOD walk them (K6 stays DENSITY), F2 the ROOT; the keys down show on its octave, a chord with its name
 *   F1..F4   the four knobs of the page on screen: a fader moves its value from where it is, by the share of the way left
 *            to it, so it answers at once and nothing jumps; at its stops, and from there on, the value is its place
 *   pads     the 16 steps on view (the top row 1..8, the bottom 9..16), lit as the road draws them: a note grey, an
 *            accent amber, a slide cyan, a tie dim, a rest dark, the step playing white. A hit turns a rest into a
 *            note (hard: an accented one) and a note, let go within half a second, into a rest; in the editor it
 *            moves the cursor there. Held, a pad is its step, for what is played or turned meanwhile (several: all):
 *              + a key      the step's note, as that key sounds now; the pattern does not transpose
 *              + K1..K5     a step lock: that knob's value for this step alone (OCT- + K6 / K7: TUNE, WAVE; a fader too, on
 *                           the pages of the voice, the effects, LOW CUT and the LFOs); its pad blinks violet, and while
 *                           it is held its dial is violet, with a dot where the knob is
 *              + K6 K7 K8   note / rest, accent, slide: right on, left off
 *              + OCT- OCT+  the step's octave
 *              + REC        its locks go
 *            The last C (C6) held + a voice knob: that knob's locks go from every step (alone it transposes, on release)
 *   wheels   PITCH bends the voice two semitones each way; MOD opens the filter from CUTOFF (or the step's lock) up,
 *            and in a menu (OPTIONS, SAVE, OVERWRITE?, the presets) is the place in the list, up the first and down the last
 *   < >      the page (SELECT on the FM-1); in the editor, a page of 16 steps
 *   SEQ      the sequence on screen: EUCLID (the steps as a ring), again the sequencer (the roll), then TURING, and so on, as < >;
 *            PATCH leaves. It changes nothing. The pads, the keys and K1..K8 go on as they are; in the roll the faders are
 *            DENSITY, STEPS, the step, RATE; in EUCLID HITS, STEPS, ROTATE, ACCENTS: they write the
 *            sequencer's own steps, and the ring shows those
 *            Held + a pad: STEPS, 1..16 (the pads show the length; set as the pad is let go); + two pads: a loop from one
 *            to the other (smk_loop), and then one pad ends it; + < >: RATE, half or twice as fast
 *   SEQ REC + SEQ PLAY   LIVE REC: live_start's notes
 *   CHORD    a new sequence, always: ACID, or on EUCLID's screen EUCLID (hits, rotation and notes by
 *            chance); held half a second, a mutation of the one there is (REC undoes it). Playing, they wait for the
 *            pattern's end (NEXT; REC's UNDO calls them off). In the editor, ACC; in the
 *            list, delete
 *   SCALE    the list of presets; there, the one under the cursor at once
 *   KNOB BANK, FADER BANK   the pattern mode: patt_on's notes */
#if !defined(APP_SMK_8ENC)
#error "ATEK303 on the SMK-37 wants app_smk_8enc = true (fm1.toml)"
#endif
static void note_name(int32_t note, char *b);
static const int SMK_KNOB[8] = {AT_CUTOFF, AT_RESONANCE, AT_ENVMOD, AT_DECAY, AT_ACCENT, AT_TUNING, AT_WAVE, -1};
static const uint8_t SMK_KNOB_CC[11] = {74, 75, 76, 77, 78, 79, 80,   /* as MIDI in reads them */
                                        85, 81, 82, 83};   /* VOLUME (not 7: turned down here, what it plays is still heard), DENSITY, ACCENTS, SLIDES */
static void smk_knob_cc(int i, float x)        /* knob i (as smk.said) at x, out if OPTIONS says so and it changed */
{
    static int16_t sent[11] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
    int32_t v = (int32_t)(fm_clampf(x, 0.0f, 1.0f) * 127.0f + 0.5f);
    if (!opt.v[OP_KNOB_CC] || v == sent[i])
        return;
    sent[i] = (int16_t)v;
    if (i < 7 && lk_out[i])
        lk_out[i] = 255u;
    midi_cc_out(SMK_KNOB_CC[i], (uint32_t)v);
#ifdef PLAT_HOST
    knob_cc_count++;
#endif
}
static uint8_t key_note[NKEYS37], key_ch[NKEYS37];   /* the note each key sent + 1, and its channel: it ends that one */
static void smk_key_out(int i, int note, uint32_t vel)   /* key i's note out (vel 0: its end) */
{
    int k;
    if (key_note[i]) {                         /* (struck again before a full lift, too) */
        for (k = 0; k < NKEYS37; k++)
            if (k != i && key_note[k] == key_note[i] && key_ch[k] == key_ch[i])
                break;                         /* (two keys on one note of the scale: the last one up ends it) */
        if (k == NKEYS37)
            midi_note_ch(key_ch[i], key_note[i] - 1, 0);
        key_note[i] = 0;
    }
    if (vel) {
        if (sq.running && opt.v[OP_SEQ_OUT])   /* the sequencer plays out: the key transposes it, it is no note */
            return;
        key_ch[i] = (uint8_t)midi_out_ch();
        for (k = 0; k < NKEYS37; k++)
            if (key_note[k] == note + 1 && key_ch[k] == key_ch[i]) {   /* (already on: struck again) */
                midi_note_ch(key_ch[i], note, 0);
                break;
            }
        key_note[i] = (uint8_t)(note + 1);
        midi_note_ch(key_ch[i], note, vel);
    }
}
static void smk_wheels_out(void)               /* PITCH as pitch bend, MOD as CC 1 */
{
    static int16_t bend_sent, mod_sent;
    int32_t b = plat_wheel(PLAT_WHEEL_PITCH), d, m;
    float x;
    if (!opt.v[OP_KNOB_CC])
        return;
    b = b < 128 && b > -128 ? 0 : b < -8192 ? -8192 : b > 8191 ? 8191 : b;
    d = b - bend_sent;
    if (d && (d > 63 || d < -63 || b == 0 || b == 8191 || b == -8192)) {
        bend_sent = (int16_t)b;
        b += 8192;
        midi_put(0x0Eu | (0xE0u | midi_out_ch()) << 8 | ((uint32_t)b & 127u) << 16 | (uint32_t)b >> 7 << 24);
    }
    x = 127.0f * fm_clampf((whl_mod - 0.04f) / 0.84f, 0.0f, 1.0f);
    m = (int32_t)(x + 0.5f);
    if (m != mod_sent && (smk_absf(x - (float)mod_sent) > 0.8f || m == 0 || m == 127)) {
        mod_sent = (int16_t)m;
        midi_cc_out(1u, (uint32_t)m);
    }
}
static const int SMK_SEQ_KNOB[3] = {K_SQ + SQ_DENSITY, K_SQ + SQ_ACCENT, K_SQ + SQ_SLIDE};
/* (the pattern's three after them: smk.said 8..10) */
static const char *const SMK_KNOB_NAME[11] = {"CUTOFF", "RESO", "ENV MOD", "DECAY", "ACCENT", "TUNE", "WAVE", "VOLUME",
                                              "DENSITY", "ACCENTS", "SLIDES"};
static struct {
    int8_t fader_raw[4];                       /* the last reading, -1 none yet */
    uint8_t page;                              /* the page the faders were armed on */
    int8_t said;                               /* the knob whose value waits to be shown (0..10), -1 none */
    uint32_t said_at, vol_at;                  /* when it was last shown; when VOLUME last moved (saved 2 s later) */
    uint32_t pad_rgb[NPADS];                   /* the lights as set, so only a change is sent */
    uint32_t held, used, pad_t[NPADS];         /* the pads down as steps; the ones that did something; since when */
    uint8_t pad_step[NPADS];                   /* their steps, whatever page is on view now */
    uint8_t marked;                            /* UNDO's point is set for this hold */
    int8_t lock_said;                          /* the lock to show (a voice knob), -1 none; its step, when turned */
    uint8_t lock_said_step;
    uint32_t lock_at;
    uint8_t c6, c6_used;                       /* the last C held (it transposes on release), and used to clear locks */
    uint32_t c6_done;                          /* the knobs cleared in this hold (a bit each) */
    uint32_t oct_pads;                         /* the pads held when OCT- went down: the octave it lowers is theirs */
    int16_t mod_min;                           /* the MOD wheel's lowest reading: its rest */
    uint8_t menu, menu_cur;                    /* the menu MOD walks (0 none), and where it left its cursor */
    int8_t menu_dir;                           /* NO / YES: the way MOD went last */
    uint8_t mod_wait;                          /* a menu is past: the filter waits for MOD to come back to its value */
    uint8_t seq_hold, seq_used;                /* SEQ down; with a pad meanwhile (STEPS) */
    uint8_t len_pad, len_used, len_base;       /* SEQ held + pads: the first one down (+ 1), a second one came (a loop), its page */
    int8_t rec_oct;                            /* SEQ REC, LIVE REC: the keys' octave; the line's stays */
    uint64_t outer;                            /* the keys outside the FM-1's 27 that sound */
    uint8_t back;                              /* the SEQ screen the editor was opened from */
    float fader_v[4], fader_q[4];              /* where each fader has its value, 0..1, and the value as it was set */
    uint8_t fader_moving[4], fader_new[4];     /* a hand on it (a rest's tremble is none); its value to be read again */
    uint32_t fader_t[4];                       /* its last movement */
    uint32_t chord_t;                          /* CHORD down since (ms | 1), 0 up or done */
    float mod_x, menu_x;                       /* MOD's last place: for the filter, for the menu */
    uint32_t list_load_at;                     /* the preset under the cursor loads then (MOD at rest), 0 none */
    uint8_t rec, rec_kept;                     /* SEQ REC: on (2: from the editor, 3: EUCLID's); UNDO's point is set for this take */
    uint8_t live;                              /* LIVE REC: 1 asked for, 2 on */
    uint64_t live_keys;                        /* its keys down, and the note each one plays */
    uint8_t live_note[NKEYS37];
    int8_t rec_last;                           /* the step recorded last, -1 none */
    uint8_t look;                              /* the sequencer's screen shows ui.cursor's page (F3), since when */
    uint32_t look_t;
    uint8_t scale_back;                        /* the screen SCALE was pressed on */
} smk = {.fader_raw = {-1, -1, -1, -1}, .page = 255, .said = -1, .lock_said = -1, .mod_min = -1};
static void smk_let_go(void) { smk.held = 0; }   /* no pad is a step's any more */

/* a page knob set to x (0..1) at once: the continuous ones directly, the stepped ones (wave, steps, scale, tempo,
 * root, the effect types) a detent at a time to the nearest choice */
static void knob_set(int k, float x)
{
    int i;
    x = fm_clampf(x, 0.0f, 1.0f);
    if ((k >= 0 && k < AT_NPARAMS && k != AT_WAVE)) {
        if (x == set.param[k])
            return;
        set.param[k] = x;
        post(EV_PARAM, (uint32_t)k, (uint32_t)(x * 1000.0f + 0.5f));
    } else if (k >= K_SQ && k < K_SQ + SQ_NKNOBS) {
        float y = k == K_SQ + SQ_GATE && x < 0.05f ? 0.05f : x;
        if (y == set.seqk[k - K_SQ])
            return;
        regrow_note(k, set.seqk[k - K_SQ]);
        set.seqk[k - K_SQ] = y;
        if (k != K_SQ + SQ_GATE)
            ui.regrow_at = plat_ms() + 120u;
    } else if (k >= K_FX && k < K_FX + FX_NPARAMS && k != K_FX + FX_DRIVE_TYPE && k != K_FX + FX_MOD_TYPE
               && k != K_FX + FX_DLY_TIME) {
        if (x == set.fx[k - K_FX])
            return;
        set.fx[k - K_FX] = x;
        post(EV_FX, (uint32_t)(k - K_FX), (uint32_t)(x * 1000.0f + 0.5f));
    }
#if PLAT_SMK37
    else if (k == K_SCALE)
        scale_put((int)(x * (float)(SCALES_N - 1) + 0.5f));
#endif
    else {
        for (i = 0; i < 300; i++) {            /* stepped: toward x while it gets closer */
            float now = knob_value(k), d = x - now, then;
            if (d < 0.0015f && d > -0.0015f)   /* (TEMPO's step is 1/270) */
                break;
            knob_turn(k, d > 0.0f ? 1 : -1);
            then = knob_value(k);
            if (then == now)
                break;
            if (smk_absf(x - then) > smk_absf(d)) {   /* past it: one back, and done */
                knob_turn(k, d > 0.0f ? -1 : 1);
                break;
            }
        }
        return;                                /* (knob_turn did the rest) */
    }
    set_dirty = 1;
    if (ui.opts || ui.save || ui.list || ui.edit || ui.view)
        ui.redraw = 1;
    else
        redraw_low = 1;
}

/* the pads held are steps: the edit, for each. The first of a hold is the one UNDO goes back to */
static int note_head(int st)                   /* where the note under a step was struck: a tie is of the one before */
{
    while (st > 0 && sq.grid.gate[st] && sq.grid.tie[st])
        st--;
    return st;
}
static void smk_steps_edit(uint32_t pads, int op, int val)
{
    uint32_t done[2] = {0, 0};
    int i;
    for (i = 0; i < NPADS; i++)
        if (pads >> i & 1u) {
            int st = smk.pad_step[i];
            if (op == ED_OCT || op == ED_ACC || op == ED_SLIDE || op == ED_SETACC || op == ED_SETSLD)
                st = note_head(st);            /* (held on from a step before: they are that note's) */
            if (done[st >> 5] >> (st & 31) & 1u)   /* (and once, with both pads down) */
                continue;
            done[st >> 5] |= 1u << (st & 31);
            post(EV_EDIT, (uint32_t)st, (uint32_t)op | (smk.marked ? ED_KEEP : 0u) | (uint32_t)val << 8);
            smk.marked = 1;
        }
    if (rec_on())
        smk.rec_kept = 1;                      /* (in the take, for UNDO) */
    smk.used |= pads;
    set_dirty = 1;
}
static void smk_step_edit(int op, int val) { smk_steps_edit(smk.held, op, val); }
/* SEQ REC: a key is the step's note and on to the next; > a rest, < a step back; a pad goes to that step, with a note if it
 * had none, and again on it takes the note away; CHORD / NOTE REPEAT the last one's accent / slide. The pattern stays the one there is: the chain ends. OCT- +
 * SEQ REC undoes: the whole take. OCT - / + are the keys' octave, not the line's. On EUCLID's screen it is EUCLID's own: it stays there, and the keys go from hit to hit
 * (< > too), the ring as it is; an empty one is filled step after step */
static int rec_euc(void) { return smk.rec == 3 && ui.view == VIEW_EUCLID && !ui.edit && !ui.list && !ui.opts && !ui.save; }
static int rec_on(void) { return rec_euc() || (smk.rec && smk.rec < 3 && ui.edit); }
static int rec_hit(int st) { return sq.grid.gate[st] && !sq.grid.tie[st]; }
static void rec_move(int d)                    /* the next step; EUCLID's, the next hit */
{
    int k, n = seq_len();
    if (ui.cursor >= n)
        ui.cursor = 0;
    edit_move(d);
    if (rec_free && ui.cursor == 0)        /* (round: the ring there is now) */
        rec_free = 0;
    for (k = 1; rec_euc() && !rec_free && k < n && !rec_hit(ui.cursor); k++)
        edit_move(d);
}
static void rec_op(int step, int op, int val)
{
    post(EV_EDIT, (uint32_t)step, (uint32_t)op | (smk.rec_kept ? ED_KEEP : 0u) | (uint32_t)val << 8);
    smk.rec_kept = 1;
    smk.rec_last = (int8_t)step;
    set_dirty = 1;
    ui.redraw = 1;
}
/* recording, OCT - / + move the keys, not the line: the octave the next step is written in. It is the take's: another one
 * starts from 0. What is heard is what is written, inside the pattern's five octaves */
static int rec_keys(void) { return rec_on() || smk.live; }
static void rec_octave(int d)
{
    char t[4];
    if (smk.rec_oct + d >= -2 && smk.rec_oct + d <= 2)
        smk.rec_oct = (int8_t)(smk.rec_oct + d);
    t[0] = smk.rec_oct < 0 ? '-' : '+';
    t[1] = (char)('0' + (smk.rec_oct < 0 ? -smk.rec_oct : smk.rec_oct));
    t[2] = 0;
    app_say("KEYS OCTAVE", t);
}
static int rec_fit(int i)                      /* key 0..36 as it sounds, in semitones from C3 (the line's octave apart) */
{
    int fit = smk_fit(i), of = set.root + sq_xpose;
    if (!rec_keys())
        return fit;
    fit += 12 * smk.rec_oct;
    while (fit - of < -24 || 48 + fit + 12 * set.octave < 0)
        fit += 12;
    while (fit - of > 35 || 48 + fit + 12 * set.octave > 127)
        fit -= 12;
    return fit;
}
static int euc_now(int k);
static void rec_note(int key)                  /* key 0..36, C3 = 0, in the scale (smk_fit) */
{
    int semi = key - set.root - sq_xpose;      /* (it plays with the transpose, running or not) */
    while (semi < -24)
        semi += 12;
    while (semi > 35)
        semi -= 12;
    if (rec_euc() && !euc_now(EUC_HITS))       /* emptied meanwhile, or STEPS moved: step after step, as an empty one */
        rec_free = 1;
    if (rec_euc() && !rec_free) {
        if (ui.cursor >= seq_len() || !rec_hit(ui.cursor))   /* (HITS or ROTATE moved them) */
            rec_move(1);
        if (!rec_hit(ui.cursor)) {
            app_warn("NO HITS", "F1 ADDS THEM");
            return;
        }
    }
    rec_op(ui.cursor, ED_NOTE | (int)ED_TAKE, semi + 64);
    rec_op(ui.cursor, ED_SETACC | (int)ED_TAKE, 0);          /* (CHORD puts it: played, nearly every key is a hard one) */
    rec_op(ui.cursor, ED_SETSLD | (int)ED_TAKE, 0);
    rec_move(1);
}
/* LIVE REC: SEQ REC and SEQ PLAY together. It plays, and the keys go into the pattern; the knobs do not. REC ends it, and it
 * plays on; PLAY stops both. The keys do not transpose meanwhile */
static int live_keys_on(void)                  /* the keys are the take's (not in a menu, the editor, or with a pad held) */
{
    return smk.live && sq.running && !ui.edit && !ui.list && !ui.opts && !ui.save && ui.view != VIEW_PATT && !smk.held;
}
static void live_start(void)
{
    if (seq_off()) {
        app_say("SEQUENCER", "OFF");
        return;
    }
    smk.rec = 0;                               /* (REC went down first: its step recording is not what was asked) */
    ui.edit = ui.list = 0;
    ui.view = VIEW_ROLL;
    smk.look = 0;
    smk.live = 1;
    smk.rec_oct = 0;
    post(EV_CHAIN, 0, 0);
    post(EV_RUN, 0, 0);
    app_say("LIVE REC", "ON");
    ui.redraw = 1;
}
static void live_frame(uint64_t kp)            /* each frame: the keys, and the end if it stopped */
{
    uint64_t now = plat_keys37(), up = smk.live_keys & ~now;
    int i, on;
    if (smk.live == 1 && sq.running)
        smk.live = 2;
    else if (smk.live == 2 && !sq.running) {
        smk.live = 0;
        ui.redraw = 1;
    }
    on = live_keys_on();
    for (i = 0; i < NKEYS37; i++) {
        uint32_t note = (uint32_t)(48 + rec_fit(i) + 12 * set.octave);
        if (up >> i & 1u) {
            int k;
            for (k = 0; k < NKEYS37; k++)
                if (k != i && (smk.live_keys & ~up) >> k & 1u && smk.live_note[k] == smk.live_note[i])
                    break;                     /* (another key down is on it) */
            if (k == NKEYS37)
                post(EV_LIVE, smk.live_note[i], 0);
        }
        if (on && (kp >> i & 1u)) {
            smk.live_note[i] = (uint8_t)note;
            smk.live_keys |= (uint64_t)1 << i;
            post(EV_LIVE, note, 1);
            set_dirty = 1;
            ui.redraw = 1;
        }
    }
    smk.live_keys &= ~up;
}
static void rec_toggle(void)
{
    if (rec_on()) {
        if (smk.rec == 1) {
            ui.edit = 0;
            ui.view = smk.back;
        }
        smk.rec = 0;
        app_say("REC", "OFF");
    } else {
        ui.list = 0;
        smk.held = 0;
        smk.rec = ui.edit ? 2 : ui.view == VIEW_EUCLID ? 3 : 1;
        if (!ui.edit) {
            smk.back = ui.view;
            if (!smk.look || smk.rec == 3 || ui.cursor >= seq_len())   /* (from the step F3 chose, or the first) */
                ui.cursor = 0;
        }
        rec_free = smk.rec == 3 && euc_count() == 0;
        if (smk.rec == 3) {
            if (!rec_hit(0) && !rec_free)
                rec_move(1);
        } else {
            ui.edit = 1;
            ui.view = 0;
        }
        smk.rec_kept = 0;
        smk.rec_oct = 0;
        smk.rec_last = -1;
        post(EV_CHAIN, 0, 0);
        app_say("REC", smk.rec == 3 ? "PLAY THE HITS" : "PLAY THE STEPS");
    }
    ui.redraw = 1;
}
static int lock_seen(int kn)                   /* a pad held and its step has a lock of this knob: it, 0..200; else -1 */
{
    int k = lock_of(kn), i;
    for (i = 0; i < NPADS && k >= 0; i++)
        if (smk.held >> i & 1u) {
            uint8_t l = steps.lock[smk.pad_step[i]][k];
            return l == LOCK_NONE ? -1 : l;
        }
    return -1;
}
static void smk_step_lock(int k, int val, int abs)
{
    int i;
    for (i = 0; i < NPADS; i++)
        if (smk.held >> i & 1u) {
            post(EV_LOCK, smk.pad_step[i], (uint32_t)k | (abs ? LOCK_ABS : 0u) | (smk.marked ? LOCK_KEEP : 0u) | (uint32_t)val << 8);
            smk.marked = 1;
            smk.lock_said_step = smk.pad_step[i];
        }
    if (rec_on())
        smk.rec_kept = 1;
    smk.used |= smk.held;
    smk.lock_said = (int8_t)k;                 /* shown once the render has it */
    smk.lock_at = plat_ms();
}
/* the last C held + a voice knob: its locks go from every step (once a hold, so REC brings them back) */
static int smk_c6_down(void) { return !smk.held && !ui.edit && (plat_keys37() >> (NKEYS37 - 1) & 1u); }
static void smk_unlock_all(int k)
{
    smk.c6_used = 1;
    if (smk.c6_done >> k & 1u)
        return;
    post(EV_LOCK, LOCK_ALL, (uint32_t)k | (smk.c6_done ? LOCK_KEEP : 0u));   /* (one UNDO for all of the hold) */
    smk.c6_done |= 1u << k;
    app_say(lock_name(k), "LOCKS OFF");
}
static void smk_transpose(int i)
{
    char t[16];
    sq_xpose = (int8_t)(i - 12);
    t[0] = sq_xpose < 0 ? '-' : '+';
    int_text(sq_xpose < 0 ? -sq_xpose : sq_xpose, t + 1);
    text_cat(t, " ");
    text_cat(t, ACID_NOTE_NAMES[i % 12]);
    app_say("TRANSPOSE", t);
    ui.redraw = 1;
}
static void view_next(int d)                   /* the next SEQ screen: EUCLID, the sequencer, TURING, round */
{
    static const uint8_t NEXT[2][6] = {{VIEW_TURING, VIEW_TURING, VIEW_EUCLID, VIEW_EUCLID, VIEW_ROLL, VIEW_EUCLID},
                                       {VIEW_EUCLID, VIEW_ROLL, VIEW_TURING, VIEW_EUCLID, VIEW_EUCLID, VIEW_EUCLID}};
    ui.view = NEXT[d > 0][ui.view];
}
static void tur_set(int k, float x)            /* a fader */
{
    static const char *const NAME[TUR_N] = {"LOCK", "NOTES", "RANGE"};
    int v = k == TUR_NOTES ? 1 + (int)(x * (float)TUR_MAX + 0.5f) : (int)(x * 100.0f + 0.5f);
    char t[8];
    if (v == tur[k])
        return;
    tur_put(k, v);
    if (k != TUR_NOTES)
        pct_text(x, t);
    else if (v == TUR_ALL)
        t[0] = 0, text_cat(t, "ALL");
    else
        int_text(v, t);
    app_say(NAME[k], t);
    ui.redraw = 1;
}
static float euc_norm(int k, int v)            /* 0..1, as a fader */
{
    int n = euc_now(EUC_STEPS);
    if (k == EUC_HITS)
        return fm_clampf((float)v / (float)n, 0.0f, 1.0f);
    if (k == EUC_STEPS)
        return (float)((v - 1) % 16) / 15.0f;  /* (its place in its sixteen) */
    return n > 1 ? fm_clampf((float)v / (float)(n - 1), 0.0f, 1.0f) : 0.0f;
}
static void rate_double(int d)                 /* SEQ + >: twice as fast; <: half (from a triplet, the straight one next to it) */
{
    int v = rate_get() + d;
    while (v > 0 && v < RATES && RATE_TICKS[v] % 3u)
        v += d;
    rate_put(v);
}
/* F2: the last step, among the sixteen it is in; more, or fewer, only by SEQ and the pads (smk_steps_to) */
static int steps_by_fader(int n, float x) { return (n - 1) / 16 * 16 + 1 + (int)(x * 15.0f + 0.5f); }
static void euc_set(int k, float x)            /* a fader */
{
    int n = euc_now(EUC_STEPS);
    euc_put(k, k == EUC_HITS ? (int)(x * (float)n + 0.5f) : k == EUC_STEPS ? steps_by_fader(n, x)
                                                                            : (int)(x * (float)(n - 1) + 0.5f));
}
static void smk_chord(uint32_t btn)            /* each frame: CHORD let go (a new sequence) or held (a mutation) */
{
    if (!smk.chord_t)
        return;
    if (btn >> B_ENV & 1u) {
        if ((int32_t)(plat_ms() - smk.chord_t) < 500)   /* (signed: | 1 can be a millisecond ahead) */
            return;
        post(EV_MUTATE, 0, 0);
    } else {
        euc_t = 0;
        ui.regrow_at = regrow_what = 0;
        post(EV_CHORD, ui.view == VIEW_EUCLID && !ui.edit && !ui.list, 0);   /* (its screen only: ACID on any other) */
    }
    smk.chord_t = 0;
    set_dirty = 1;
}
static uint32_t smk_held_step(void)            /* the first of the pads held: its step */
{
    int i;
    for (i = 0; i < NPADS - 1 && !(smk.held >> i & 1u); i++)
        ;
    return smk.pad_step[i];
}
static void smk_step_say(const char *what)     /* "STEP 5", what */
{
    char t[12];
    int i;
    for (i = 0; i < NPADS - 1 && !(smk.held >> i & 1u); i++)
        ;
    t[0] = 0;
    text_cat(t, "STEP ");
    int_text(smk.pad_step[i] + 1, t + 5);
    app_say(t, what);
}
static int smk_typing(void) { return pt.naming || ui.save == 1; }
static void smk_type(uint64_t kp)              /* the 37 keys write the name: 26 letters, 10 digits and the space */
{
    int i, n;
    for (i = 0; i < NKEYS37; i++) {
        if (!(kp >> i & 1u))
            continue;
        if (!name_typed)
            ui.save_name[0] = 0;
        name_typed = 1;
        for (n = 0; n < 14 && ui.save_name[n]; n++)
            ;
        if (n < 14) {
            ui.save_name[n] = (char)(i < 26 ? 'A' + i : i < 36 ? '0' + i - 26 : ' ');
            for (n++; n < 15; n++)
                ui.save_name[n] = 0;
        }
        ui.save_named = 1;
        pt.name_t = plat_ms();
        ui.redraw = 1;
    }
}
static void smk_untype(void)                   /* < : the last letter goes */
{
    int n;
    for (n = 0; n < 14 && ui.save_name[n]; n++)
        ;
    if (n)
        ui.save_name[n - 1] = 0;
    name_typed = 1;
    ui.save_named = 1;
    pt.name_t = plat_ms();
    ui.redraw = 1;
}
static uint32_t patt_light(int i, uint32_t now)
{
    int k, slot = pt.bank * 16 + i, n = pt.chain_n ? pt.chain_n : chain.n;
    const uint8_t *c = pt.chain_n ? chain_new : chain.slot;
    if (slot == pt.over)
        return now % 300u < 150u ? 0xFF2020u : 0u;
    if (slot == pend_preset)
        return now % 400u < 200u ? 0xFD9A00u : 0x201000u;
    if (slot == cur_preset)
        return pt.cur_dirty && now % 1000u < 500u ? 0x9333EAu : 0xFFFFFFu;
    for (k = 0; k < n; k++)
        if (c[k] == slot)
            return 0x22D3EEu;
    if (draft_of(slot))
        return 0x5A1F90u;
    return pre_at(slot)->used ? 0x10306Cu : patt_saving() ? 0x101216u : 0u;
}
static void smk_len_pad_up(void)
{
    int p = smk.len_pad;
    smk.len_pad = 0;
    if (smk.len_used)
        return;
    loop_one(p);
}
/* before the keys and the knobs: the pads hit, held and let go */
static void smk_pads(void)
{
    uint32_t hit = plat_pads_pressed(), down = plat_pads(), now = plat_ms();
    static uint8_t of;                         /* loaded_n of the pads held */
    int i;
    if (of != loaded_n) {                      /* another pattern came in under them: they are not its steps */
        of = loaded_n;
        smk.held = 0;
        smk.len_pad = 0;
    }
    if (smk.len_pad && (!(down >> (smk.len_pad - 1) & 1u) || (hit >> (smk.len_pad - 1) & 1u)))
        smk_len_pad_up();
    for (i = 0; i < NPADS; i++) {
        uint32_t bit = 1u << i;
        int st = view_base() + i;
        if ((smk.held & bit) && (!(down & bit) || (hit & bit))) {   /* let go (or struck again) */
            if (!(smk.used & bit) && now - smk.pad_t[i] < 500u) {
                if (rec_on())
                    rec_op(smk.pad_step[i], ED_SETGATE, 0);
                else
                    post(EV_EDIT, smk.pad_step[i], (uint32_t)ED_SETGATE);
                set_dirty = 1;
            }
            smk.held &= ~bit;
            if (hit & bit)
                continue;
        }
        if ((hit & bit) && (plat_buttons() >> B_SEQ & 1u) && !ui.oct_hold && !ui.opts && !ui.save) {
            smk.seq_used = 1;                  /* SEQ held: the pad is the pattern's length (as it is let go); two, a loop */
            if (smk.len_pad && smk.len_pad != i + 1 && (down >> (smk.len_pad - 1) & 1u)) {
                smk.len_used = 1;
                smk_loop(smk.len_base, smk.len_pad - 1, i);
            } else {
                smk.len_pad = (uint8_t)(i + 1);
                smk.len_used = 0;
                smk.len_base = (uint8_t)view_base();
            }
            if (!(down & bit) && smk.len_pad == i + 1)
                smk_len_pad_up();              /* (down and up between two frames) */
            continue;
        }
        if (patt_on()) {
            if (hit & bit)
                patt_pad(i);
            continue;
        }
        if (!(hit & bit) || st >= seq_len())
            continue;
        if (ui.edit || rec_on()) {             /* the cursor there. SEQ REC: with a note; the one it was on already, out as the
                                                * pad is let go. Held it is that step's, as on the other screens */
            int here = st == ui.cursor;
            ui.cursor = (uint8_t)st;
            ui.redraw = 1;
            smk.pad_step[i] = (uint8_t)st;
            smk.pad_t[i] = now;
            smk.held |= bit;
            smk.used |= bit;
            if (rec_on()) {
                if (!sq.grid.gate[st])
                    rec_op(st, ED_SETGATE, 1);
                else if (here)
                    smk.used &= ~bit;
                rec_free = 0;
            }
            smk.marked = rec_on() && smk.rec_kept;
            if (!(down & bit)) {               /* down and up between two frames */
                if (!(smk.used & bit))
                    rec_op(st, ED_SETGATE, 0);
                smk.held &= ~bit;
            }
            continue;
        }
        smk.pad_step[i] = (uint8_t)st;
        smk.pad_t[i] = now;
        smk.held |= bit;
        smk.used &= ~bit;
        smk.marked = 0;
        if (!sq.grid.gate[st]) {               /* a rest: the note now; a note waits to see what the pad is for */
            post(EV_EDIT, (uint32_t)st, (uint32_t)ED_SETGATE | 1u << 8);
            if (plat_pad_vel(i) >= 110)
                post(EV_EDIT, (uint32_t)st, (uint32_t)(ED_SETACC | ED_KEEP) | 1u << 8);
            smk.used |= bit;
            smk.marked = 1;
            set_dirty = 1;
        }
        if (!(down & bit)) {                   /* down and up between two frames */
            if (!(smk.used & bit)) {
                post(EV_EDIT, (uint32_t)st, (uint32_t)ED_SETGATE);
                set_dirty = 1;
            }
            smk.held &= ~bit;
        }
    }
}

/* K1..K8 on the main screens: the 303's knobs (their CC out with OPTIONS > KNOB CC OUT) and the pattern's; with OCT-
 * TUNE, WAVE and the volume; with a pad held, its step's */
static void smk_knob(int i, int32_t e)
{
    if (ui.list && i == 5) {                   /* the preset list: K6 walks it, as it does OPTIONS */
        preset_step(e);
        return;
    }
    if (smk.seq_hold && i == 0 && !ui.opts && !ui.save) {
        smk.seq_used = 1;
        swing_turn(e);
        return;
    }
    if (ui.oct_hold && i >= 5)
        ui.oct_used = 1;
    if (smk_c6_down() && (i < 5 || (ui.oct_hold && i < 7))) {
        smk_unlock_all(SMK_KNOB[i]);
        return;
    }
    if (smk.held && (i < 5 || (ui.oct_hold && i < 7))) {
        smk_step_lock(SMK_KNOB[i], (int)(e < -60 ? -60 : e > 60 ? 60 : e) + 64, 0);
        return;
    }
    if (smk.held && !ui.oct_hold) {
        static const char *const SAY[3][2] = {{"REST", "NOTE"}, {"ACCENT OFF", "ACCENT ON"}, {"SLIDE OFF", "SLIDE ON"}};
        smk_step_edit(i == 5 ? ED_SETGATE : i == 6 ? ED_SETACC : ED_SETSLD, e > 0);
        smk_step_say(SAY[i - 5][e > 0]);
        return;
    }
    if (i >= 5 && !ui.oct_hold) {
        knob_turn(SMK_SEQ_KNOB[i - 5], e);
        smk_knob_cc(i + 3, knob_value(SMK_SEQ_KNOB[i - 5]));
        smk.said = (int8_t)(i + 3);
        return;
    }
    if (i == 7) {
        int32_t v = (int32_t)opt.volume + e;
        v = v < 0 ? 0 : v > 100 ? 100 : v;
        if ((uint8_t)v == opt.volume)
            return;
        opt.volume = (uint8_t)v;
        plat_master_set((uint32_t)v * 4096u / 100u);
        smk.vol_at = plat_ms() | 1u;
        smk_knob_cc(7, (float)v / 100.0f);
    } else {
        int kn = SMK_KNOB[i];
        knob_turn(kn, e);
        smk_knob_cc(i, knob_value(kn));
    }
    smk.said = (int8_t)i;                      /* shown (and said) from smk_controls, a few times a second at most */
}

/* < > and the banks; 1: the button was the SMK's */
static int smk_button(uint32_t k)
{
    if (k == B_LEFT || k == B_RIGHT) {
        int32_t d = k == B_RIGHT ? 1 : -1;
        if (smk.seq_hold && !ui.opts && !ui.save && !ui.list) {
            smk.seq_used = 1;
            rate_double(d);
            return 1;
        }
        if (patt_on()) {
            patt_bank(d);
            return 1;
        }
        if (rec_on()) {
            if (d > 0 && (!rec_euc() || rec_free))
                rec_op(ui.cursor, ED_SETGATE, 0);
            rec_move(d);
        } else if (ui.edit)
            edit_move(16 * d);
        else {
            if (ui.view == VIEW_SCALE)
                scale_step(d);
            else if (ui.view) {                /* (on a SEQ screen, the other one: PATCH goes back to the pages) */
                view_next(d);
            } else
                set.page = (uint8_t)((set.page + (d > 0 ? 1u : NPAGES - 1u)) % NPAGES);
            set_dirty = 1;
        }
        ui.redraw = 1;
        return 1;
    }
    if (k == B_KBANK) {                        /* the pattern mode; let go with nothing done, out of it if it was on */
        patt_load_down();
        return 1;
    }
    if (k == B_FBANK) {
        patt_save_down();
        return 1;
    }
    if (k == B_SEL) {                          /* SCALE: the scales; again, back to where it was */
        if (ui.view == VIEW_SCALE && !ui.edit && !ui.list)
            ui.view = smk.scale_back;
        else {
            smk.scale_back = ui.view == VIEW_PATT || ui.view == VIEW_SCALE ? VIEW_NONE : ui.view;
            ui.edit = ui.list = 0;
            ui.view = VIEW_SCALE;
        }
        ui.redraw = 1;
        return 1;
    }
    if (k == B_SAVE && !ui.oct_hold) {         /* BT: the list of presets; there, the one under the cursor at once */
        if (ui.list)
            preset_load_now(ui.list_cur);
        else
            preset_step(0);
        return 1;
    }
    if (k == B_EDIT && !ui.edit) {             /* PARA: the SEQ page, then PATTERN; OCT- + PARA: the step editor */
        if (ui.oct_hold) {
            ui.oct_used = 1;
            smk.back = ui.view == VIEW_SCALE ? VIEW_NONE : ui.view;
            ui.edit = 1;
            if (ui.cursor >= seq_len())
                ui.cursor = 0;
        } else {
            set.page = !ui.list && !ui.view && set.page == 3u ? 2u : 3u;
            set_dirty = 1;
        }
        ui.list = ui.view = 0;
        ui.redraw = 1;
        return 1;
    }
    return 0;
}

/* the menus: which is up (OPTIONS, SAVE's slots, OVERWRITE?, the presets), how long it is, its cursor there and set */
enum { MENU_NONE, MENU_OPTS, MENU_SLOT, MENU_YES, MENU_LIST, MENU_NAME, MENU_SCALE };
static int menu_up(void) { return ui.opts ? MENU_OPTS : ui.save == 2 ? MENU_YES : ui.save ? MENU_SLOT : ui.list ? MENU_LIST : pt.naming ? MENU_NAME : ui.view == VIEW_SCALE && !ui.edit ? MENU_SCALE : MENU_NONE; }
static int menu_at(int m) { return m == MENU_OPTS ? ui.opt_cur : m == MENU_YES ? ui.save_yes : m == MENU_SLOT ? ui.save_slot % NPRESETS : m == MENU_NAME ? pt.name_c : m == MENU_SCALE ? scale_pos(scale_now()) : ui.list_cur % NPRESETS; }   /* (MOD: over the bank the cursor is in) */
static void menu_go(int m, int c, uint32_t now)
{
    if (m == MENU_OPTS)
        ui.opt_cur = (uint8_t)c;
    else if (m == MENU_YES)
        ui.save_yes = (uint8_t)c;
    else if (m == MENU_SLOT)
        save_slot_to(ui.save_slot / NPRESETS * NPRESETS + c);
    else if (m == MENU_NAME)
        patt_name(c);
    else if (m == MENU_SCALE)
        scale_put(c);
    else {
        ui.list_cur = (int8_t)(ui.list_cur / NPRESETS * NPRESETS + c);
        ui.del_t = 0;
        ui.list_until = now + 6000u;
        smk.list_load_at = (now + 250u) | 1u;  /* (not every preset on the way) */
    }
    ui.redraw = 1;
}
/* the MOD wheel, 0..127: in a menu its place is the place in the list, up the first and down the last, once it moves.
 * Elsewhere it opens the filter; after a menu, only once it is back at the value it had (pick-up), so nothing jumps */
static void smk_mod_wheel(int32_t raw, uint32_t now)
{
    static const uint8_t LEN[] = {0, OP_N, NPRESETS, 2, NPRESETS, 32, SCALES_N};
    int m = menu_up(), c;
    float x, y, was = smk.mod_x;
    if (smk.mod_min < 0 || raw < smk.mod_min)
        smk.mod_min = (int16_t)raw;            /* its rest is the lowest reading */
    raw -= smk.mod_min;
    x = (float)raw / (float)(smk.mod_min < 100 ? 127 - smk.mod_min : 27);
    y = fm_clampf((x - 0.04f) / 0.84f, 0.0f, 1.0f);   /* (the ends are reached a little before the stops) */
    smk.mod_x = x;
    if (m) {
        smk.mod_wait = 1;
        if (m != smk.menu || menu_at(m) != smk.menu_cur) {   /* just up, or moved by a knob: from here */
            smk.menu = (uint8_t)m;
            smk.menu_cur = (uint8_t)menu_at(m);
            smk.menu_x = y;
            smk.menu_dir = 0;
        }
        if (m == MENU_YES) {                   /* NO / YES: a quarter of the travel changes it, whichever way; back, back */
            float d = y - smk.menu_x;
            if (d * (float)smk.menu_dir > 0.0f)
                smk.menu_x = y;                /* (on the same way: nothing more) */
            else if (smk_absf(d) >= 0.25f) {
                smk.menu_dir = d > 0.0f ? 1 : -1;
                smk.menu_x = y;
                smk.menu_cur ^= 1u;
                menu_go(m, smk.menu_cur, now);
            }
        } else if (smk_absf(y - smk.menu_x) >= 0.015f || ((y == 0.0f || y == 1.0f) && y != smk.menu_x)) {
            float p = (1.0f - y) * (float)(LEN[m] - 1);   /* the wheel up the first, down the last */
            smk.menu_x = y;
            if (smk_absf(p - (float)smk.menu_cur) > 0.6f || y == 0.0f || y == 1.0f) {   /* (past the edge: no flicker) */
                c = (int)(p + 0.5f);
                if (c != smk.menu_cur) {
                    smk.menu_cur = (uint8_t)c;
                    menu_go(m, c, now);
                }
            }
        }
    } else {
        smk.menu = MENU_NONE;
        if (smk.mod_wait && (smk_absf(x - whl_mod) <= 0.04f || (was - whl_mod) * (x - whl_mod) < 0.0f))
            smk.mod_wait = 0;
        if (!smk.mod_wait)
            whl_mod = x;
    }
    if (m != MENU_LIST)
        smk.list_load_at = 0;
    else if (smk.list_load_at && (int32_t)(now - smk.list_load_at) >= 0) {
        smk.list_load_at = 0;
        if (pre_at(ui.list_cur)->used && ui.list_cur != cur_preset)
            post(EV_LOAD, (uint32_t)ui.list_cur, 0);   /* running: at the end of the pattern, as the encoder's */
    }
}

/* each frame, after the FM-1's controls: the faders, the pads and their lights, the knob shown, the volume saved */
/* the faders by screen: 16 EUCLID, 17 the sequencer, 18 its editor and SEQ REC, 19 EUCLID's SEQ REC, 20 TURING; else a page's knobs */
static int smk_fader_page(void)
{
    return ui.edit ? 18 : ui.view == VIEW_EUCLID ? (rec_euc() ? 19 : 16) : ui.view == VIEW_ROLL ? 17 : ui.view == VIEW_TURING ? 20 : ui.view == VIEW_SCALE ? 21 : set.page;
}
static int smk_fader_knob(int page, int i)
{
    if (page < 16)
        return PAGE_KNOB[page][i];
    if (page == 21)                            /* the scales: F1 through them all, F2 the root */
        return i == 0 ? K_SCALE : i == 1 ? K_ROOT : K_NONE;
    if (page == 20)
        return i < TUR_N ? K_TUR + i : K_SQ + SQ_ACCENT;
    if (i == 1)
        return page == 17 || page == 18 ? K_LEN : K_EUC + EUC_STEPS;
    if (i == 2)
        return page == 16 ? K_EUC + EUC_ROTATE : K_CUR;
    if (i == 3 && page < 19 && page != 16)
        return K_RATE;
    if (page == 17)
        return K_SQ + SQ_DENSITY;
    return page == 18 ? K_NONE : i ? K_SQ + SQ_ACCENT : K_EUC + EUC_HITS;
}
static float smk_fader_value(int kn)           /* 0..1 */
{
    return kn >= K_TUR ? tur_norm(kn - K_TUR) : kn >= K_EUC ? euc_norm(kn - K_EUC, euc_now(kn - K_EUC)) : kn == K_LEN ? euc_norm(EUC_STEPS, seq_len())
         : kn == K_RATE ? (float)rate_get() / (float)(RATES - 1) : knob_value(kn);
}
static void smk_cursor_to(float x)             /* F3: the step where the fader is (EUCLID's SEQ REC: among the hits) */
{
    int st, n = seq_len(), h = euc_count(), j;
    char t[4];
    if (rec_euc() && !rec_free) {
        if (!h)
            return;
        j = (int)(x * (float)(h - 1) + 0.5f);
        for (st = 0; st < n - 1; st++)
            if (rec_hit(st) && j-- == 0)
                break;
    } else
        st = (int)(x * (float)(n - 1) + 0.5f);
    if (ui.view == VIEW_ROLL) {
        smk.look = 1;
        smk.look_t = plat_ms();
    }
    if (st == ui.cursor)
        return;
    ui.cursor = (uint8_t)st;
    int_text(st + 1, t);
    app_say("STEP", t);
    ui.redraw = 1;
}
static void smk_controls(void)
{
    uint32_t now = plat_ms();
    uint64_t kp = plat_keys37_pressed();
    int32_t page = smk_fader_page();
    int32_t i, base = view_base(), len = seq_len(), play = sq.running ? sq.step : -1;
    const acid_grid_t *g = &sq.grid;
    if (smk_typing()) {
        smk_type(kp);
        kp = 0;
    }
    if (smk.seq_hold)
        live_frame(kp & ~((uint64_t)1 << (NKEYS37 - 1)));   /* (SEQ + the last C clears) */
    else
        live_frame(kp);
    if (smk.seq_hold && (kp >> (NKEYS37 - 1) & 1u) && !ui.opts && !ui.save && !ui.list) {   /* SEQ + RESET, the last C */
        kp &= ~((uint64_t)1 << (NKEYS37 - 1));
        smk.seq_used = 1;
        ui.regrow_at = regrow_what = 0;        /* (a knob just turned: not over the empty steps) */
        post(EV_CLEAR, smk.live ? 2u : rec_on() && smk.rec_kept, 0);
        smk.rec_kept = 1;
        smk.rec_last = -1;
        rec_free = (uint8_t)rec_euc();
        ui.cursor = 0;
        set_dirty = 1;
        ui.redraw = 1;
        app_say("SEQUENCE", "CLEARED");
    }
    for (i = 0; i < NKEYS37; i = i == 4 ? 32 : i + 1) {   /* the five keys at each end, as input() plays the FM-1's 27 */
        uint64_t bit = (uint64_t)1 << i;
        int32_t fit = rec_fit((int)i), note = 48 + fit + 12 * set.octave;
        if ((kp & bit) && !ui.list) {
            uint32_t v = (uint32_t)plat_key_vel((int)i);
            if (!sq.running) {
                post(EV_NOTE_ON, (uint32_t)note, v);
                key_snd[i] = (uint8_t)(note + 1);
                smk.outer |= bit;
            }
            if (ui.edit || rec_on()) {
                int32_t semi = fit - set.root - sq_xpose;
                if (rec_on())
                    rec_note((int)fit);
                else {
                    post(EV_EDIT, ui.cursor, (uint32_t)ED_NOTE | (uint32_t)(semi + 64) << 8);
                    edit_move(1);
                }
                set_dirty = 1;
                ui.redraw = 1;
            }
            if (!sq.running || !smk.held || ui.edit || rec_on()) {
                smk_key_out((int)i, (int)note, v ? v : 1u);
                smk.outer |= bit;
            }
        }
        if ((smk.outer & bit) && !(plat_keys37() & bit)) {
            smk.outer &= ~bit;
            note = smk_snd_off((int)i);
            if (!sq.running && note >= 0)
                post(EV_NOTE_OFF, (uint32_t)note, 0);
            smk_key_out((int)i, 0, 0);
        }
    }
    if (kp && smk.held && !ui.edit && !rec_on()) {          /* a pad held: the key is its step's note, as the key sounds */
        char t[8];
        int semi;
        for (i = NKEYS37 - 1; i >= 0; i--)
            if (kp >> i & 1u)
                break;
        i = smk_fit(i);
        for (semi = i - set.root - sq_xpose; semi < -24; semi += 12)
            ;
        while (semi > 35)
            semi -= 12;
        smk_step_edit(ED_NOTE, semi + 64);
        note_name(48 + 12 * set.octave + i, t);
        smk_step_say(t);
        ui.redraw = 1;
    } else if (kp && sq.running && !live_keys_on() && !ui.edit && !rec_on() && !ui.list && !ui.save && !ui.opts) {
        /* running: a key transposes the pattern, all 37: C4 as written, C3 an octave down, C6 two up. It stays until
         * the next key, as on a 303 (the FM-1's keys set the ROOT instead) */
        for (i = NKEYS37 - 1; i >= 0; i--)
            if (kp >> i & 1u)
                break;                         /* (two at once: the highest) */
        if (i == NKEYS37 - 1) {                /* C6 waits for its release: held, + a knob clears locks */
            smk.c6 = 1;
            smk.c6_used = smk.c6_done = 0;
        } else
            smk_transpose(i);
    } else if (kp >> (NKEYS37 - 1) & 1u) {
        smk.c6 = 0;
        smk.c6_used = smk.c6_done = 0;
    }
    if (smk.c6 && !(plat_keys37() >> (NKEYS37 - 1) & 1u)) {
        smk.c6 = 0;
        if (!smk.c6_used && sq.running)
            smk_transpose(NKEYS37 - 1);
    }
    whl_bend = (float)plat_wheel(PLAT_WHEEL_PITCH) * (2.0f / 8192.0f);
    if (now > 1500u)                           /* (the wheels' readings have settled) */
    {
        smk_mod_wheel(plat_wheel(PLAT_WHEEL_MOD), now);
        smk_wheels_out();
    }
    if (smk.page != page) {                    /* a new page: the faders take its values as they are */
        smk.page = (uint8_t)page;
        for (i = 0; i < 4; i++)
            smk.fader_new[i] = 1;
    }
    for (i = 0; i < 4; i++) {
        int32_t raw = plat_fader((int)i), kn = smk_fader_knob((int)page, (int)i), was = smk.fader_raw[i];
        float x, xw, v;
        int down = page == 21 && kn == K_SCALE;   /* the scales: up the list, as the MOD wheel */
        if (smk.fader_moving[i] && now - smk.fader_t[i] > 400u)
            smk.fader_moving[i] = 0;
        if (raw == was)
            continue;
        if (was < 0) {                         /* the first reading */
            smk.fader_raw[i] = (int8_t)raw;
            smk.fader_new[i] = 1;
            continue;
        }
        if (!smk.fader_moving[i] && raw - was < 3 && was - raw < 3 && raw > 0 && raw < 127)
            continue;                          /* at rest: a tremble */
        smk.fader_moving[i] = 1;
        smk.fader_t[i] = now;
        smk.fader_raw[i] = (int8_t)raw;
        if (smk_c6_down()) {                   /* the last C held: that knob's locks go */
            smk.fader_new[i] = 1;
            if (lock_of(kn) >= 0)
                smk_unlock_all(lock_of(kn));
            continue;
        }
        if (smk.held) {                        /* a pad held: that knob's lock (the voice's, an effect's, an LFO's) */
            smk.fader_new[i] = 1;
            if (lock_of(kn) >= 0)
                smk_step_lock(lock_of(kn), (int)(200 * raw + 63) / 127, 1);
            continue;
        }
        if (opt.v[OP_FADER_CC])                /* OPTIONS > FADER CC OUT: the faders as they are, CC 16..19 */
            midi_cc_out(16u + (uint32_t)i, (uint32_t)raw);
        if (kn == K_NONE || ui.opts || ui.save)
            continue;
        if (kn == K_CUR) {
            smk_cursor_to((float)raw / 127.0f);
            continue;
        }
        /* the value goes from where it is, at once, by the share of the way left to the fader: no dead travel and no
         * jump, both meet at the stops, and from there the value is the fader's place */
        x = (float)raw / 127.0f;
        xw = (float)was / 127.0f;
        if (kn >= K_LEN) {                     /* (0 and the top a little before the stops) */
            x = fm_clampf((x - 0.03f) / 0.94f, 0.0f, 1.0f);
            xw = fm_clampf((xw - 0.03f) / 0.94f, 0.0f, 1.0f);
        }
        v = down ? 1.0f - smk_fader_value(kn) : smk_fader_value(kn);
        if (smk.fader_new[i] || smk_absf(v - smk.fader_q[i]) > 0.004f)
            smk.fader_v[i] = v;                /* CHORD, a preset, a knob moved it since: from there */
        smk.fader_new[i] = 0;
        v = smk.fader_v[i];
        if (x >= 1.0f || x <= 0.0f || smk_absf(v - xw) < 0.004f)
            v = x;
        else if (x > xw)
            v += (1.0f - v) * (x - xw) / (1.0f - xw);
        else if (x < xw)
            v -= v * (xw - x) / xw;
        smk.fader_v[i] = v = fm_clampf(v, 0.0f, 1.0f);
        if (kn >= K_TUR)
            tur_set(kn - K_TUR, v);
        else if (kn >= K_EUC)
            euc_set(kn - K_EUC, v);
        else if (kn == K_LEN)
            smk_len(steps_by_fader(seq_len(), v));
        else if (kn == K_RATE)
            rate_put((int)(v * (float)(RATES - 1) + 0.5f));
        else
            knob_set(kn, down ? 1.0f - v : v);
        smk.fader_q[i] = down ? 1.0f - smk_fader_value(kn) : smk_fader_value(kn);
    }
    for (i = 0; i < NPADS; i++) {              /* the lights: the road's colours */
        int32_t st = smk.seq_hold ? i : base + i;
        uint32_t c = 0x000000u;
        if (st < len || smk.seq_hold) {
            if (smk.seq_hold) {                /* SEQ held: the steps there are, the last one bright */
                static const uint32_t LAST[4] = {0xFFFFFFu, 0xFD9A00u, 0x22E060u, 0xFF30A0u};   /* by the sixteen it is in */
                c = i == (len - 1) % 16 ? LAST[(len - 1) / 16 & 3] : i < len ? 0x2C7FFFu : 0u;
                if (loop_on())                 /* ... or the loop, cyan among them */
                    c = i >= loop_a % 16 && i <= loop_a % 16 + loop_last() - loop_a ? 0x22D3EEu : i < len ? 0x081838u : 0u;
            }
            else if (smk.held >> i & 1u)
                c = 0x2C7FFFu;
            else if (st == play)
                c = 0xFFFFFFu;
            else if (EDITING && st == ui.cursor)
                c = 0x2C7FFFu;
            else if (now % 1000u < 250u && g->gate[st] && step_locked(st))
                c = 0x9333EAu;                 /* locked: a violet blink over its colour */
            else if (!g->gate[st])
                c = 0x060708u;
            else if (g->tie[st])
                c = 0x141416u;
            else if (g->slide[st])
                c = 0x22D3EEu;
            else if (g->accent[st])
                c = 0xFD9A00u;
            else
                c = 0x505258u;
            if (loop_on() && !smk.seq_hold && (st < loop_a || st > loop_last()) && !(smk.held >> i & 1u))
                c = c >> 2 & 0x3F3F3Fu;        /* (out of the loop: dim) */
        }
        if (patt_on() && !smk.seq_hold)
            c = patt_light((int)i, now);
        if (c != smk.pad_rgb[i]) {
            smk.pad_rgb[i] = c;
            plat_pad_rgb((int)i, c);
        }
    }
    if (smk.said >= 0 && now - smk.said_at >= 120u) {   /* the knob turned, on screen (and to a screen reader) */
        char t[24];
        int s = smk.said;
        smk.said = -1;
        smk.said_at = now;
        if (s == 7) {
            int_text(opt.volume, t);
            text_cat(t, " %");
        } else
            knob_text(s < 7 ? SMK_KNOB[s] : SMK_SEQ_KNOB[s - 8], t);
        app_say(SMK_KNOB_NAME[s], t);
    }
    if (smk.lock_said >= 0 && now - smk.lock_at >= 20u && now - smk.said_at >= 120u) {   /* "5 CUTOFF", its value */
        char a[16], t[24];
        int k = smk.lock_said, st = smk.lock_said_step;
        smk.lock_said = -1;
        smk.said_at = now;
        int_text(st + 1, a);
        text_cat(a, " ");
        text_cat(a, lock_name(k));
        knob_text_of(lock_knob(k), steps.lock[st][k] == LOCK_NONE ? knob_value(lock_knob(k)) : (float)steps.lock[st][k] / 200.0f, t);
        app_say(a, t);
    }
    if (smk.vol_at && (int32_t)(now - smk.vol_at) >= 2000 && !backup_hold) {   /* VOLUME rested: kept, as OPTIONS are */
        smk.vol_at = 0;
        plat_store_save(OBJ_OPTIONS, &opt, sizeof opt);
    }
}
#endif

#if PLAT_SMK37
#define KNOBS_OF set.page
#else
#define KNOBS_OF stp_page()                    /* (the patterns: the last page of HOME's, FX's or LFO's) */
#endif
#if !PLAT_SMK37
static void seq_button(uint32_t btn)           /* each frame: SEQ let go: a new line (on EUCLID's page on a Euclidean rhythm); after half a second, a mutation; with a key meanwhile, nothing */
{
    int held;
    if (!seq_down)
        return;
    held = (int32_t)(plat_ms() - seq_down) >= 500;   /* (signed: | 1 can be a millisecond ahead) */
    if (btn >> B_SEQ & 1u) {
        if (held && !seq_used && !seq_said) {
            seq_said = 1;
            app_say("SEQ", "MUTATE");
        }
        return;
    }
    seq_down = 0;
    if (seq_used)
        return;
    if (held)
        post(EV_MUTATE, 0, 0);
    else {
        euc_t = 0;
        ui.regrow_at = regrow_what = 0;
        post(EV_CHORD, set.page == PG_EUC && !ui.edit && !ui.list && !ui.view, 0);
    }
    set_dirty = 1;
}
#endif
static void input(void)
{
    uint32_t keys, btn = plat_buttons(), k;
    int32_t e;
    if (ui.loaded_seen != loaded_n) {          /* a preset went in (now, or at the end of the pattern) */
        ui.loaded_seen = loaded_n;
#if !PLAT_SMK37
        lp.key = 0;                            /* (a key held for STEPS: not this one's) */
#endif
        cur_preset = loaded_preset;
        set_dirty = 0;
        set_dirty = cur_preset >= 0 && draft_of(cur_preset) != 0;
        ui.redraw = 1;
    }
    if (draft_said) {
        char t[4];
        int_text(draft_said, t);
        if (draft_said == 255)
            app_warn("16 UNSAVED", "SAVE SOME");
        else
            app_warn("CHANGES LOST", t);
        draft_said = 0;
    }
    touch_poll();
    keys = touch_keys();
#if PLAT_SMK37
    smk_pads();
#endif
    for (k = 0; k < NKEYS; k++) {
        uint32_t bit = 1u << k;
        int32_t note;
#if PLAT_SMK37
        int fit = rec_fit((int)k + 5);
#else
        int fit = !sq.running || ui.edit ? smk_fit((int)k + 5) : (int)k + 5;   /* (running, a key is the ROOT: any of the twelve) */
#endif
        note = 48 + fit + 12 * set.octave;
        if (ui.list && (keys & bit) && !(ui.keys & bit)) {   /* the list: a white key is a preset (1..16 or 17..32) */
            int w;
            for (w = 0; w < 16; w++)
                if (WHITE_KEY[w] == k)
                    preset_load_now(list_half() + w);
            continue;                          /* (its release: a note off for nothing, harmless) */
        }
#if !PLAT_SMK37
        if (patt_key((int)k, (keys & bit) != 0, (ui.keys & bit) != 0) || seq_key((int)k, keys, (ui.keys & bit) != 0) || stp_key((int)k, (keys & bit) != 0, (ui.keys & bit) != 0))
            continue;
#endif
#if PLAT_SMK37
        if ((keys & bit) && !(ui.keys & bit) && smk_typing())
            continue;                          /* (a letter: smk_type) */
#endif
        if ((keys & bit) && !(ui.keys & bit)) {
            uint32_t v = touch_vel(k);
            if (EDITING) {                     /* the editor: the key is the step's note; on to the next step */
                int32_t base = 36 + 12 * (set.octave + 1) + set.root;
#if PLAT_SMK37
                base += sq_xpose;              /* (it plays with it) */
                if (rec_on())
                    rec_note(fit);
                else
#endif
                {
                    post(EV_EDIT, ui.cursor, (uint32_t)ED_NOTE | (uint32_t)(note - base + 64) << 8);
                    edit_move(1);
                }
                if (!sq.running) {
                    post(EV_NOTE_ON, (uint32_t)note, v);   /* and hear it */
                    key_snd[k + 5] = (uint8_t)(note + 1);
                }
                set_dirty = 1;
                ui.redraw = 1;
            } else if (sq.running) {           /* transpose: the key is the new root (the SMK-37: smk_keys, all 37) */
#if !PLAT_SMK37
                set.root = (uint8_t)(note % 12);
                set_dirty = 1;
                app_say("ROOT", ACID_NOTE_NAMES[set.root]);
#endif
            } else {
                post(EV_NOTE_ON, (uint32_t)note, v);
                key_snd[k + 5] = (uint8_t)(note + 1);
            }
#if PLAT_SMK37
            if (!sq.running || !smk.held)      /* (a step's note is not played) */
                smk_key_out((int)k + 5, (int)note, v ? v : 1u);
#else
            key_note[k] = (uint8_t)(note + 1);
            midi_note_out(note, v ? v : 1u);
#endif
        } else if (!(keys & bit) && (ui.keys & bit)) {
            note = smk_snd_off((int)k + 5);
            if (note >= 0 && !sq.running)
                post(EV_NOTE_OFF, (uint32_t)note, 0);   /* (in the editor too: the note heard ends) */
#if PLAT_SMK37
            smk_key_out((int)k + 5, 0, 0);
#else
            if (key_note[k]) {                 /* the note it sent, unless another key down has it */
                uint32_t i;
                for (i = 0; i < NKEYS && (i == k || key_note[i] != key_note[k]); i++)
                    ;
                if (i == NKEYS)
                    midi_note_out(key_note[k] - 1, 0);
                key_note[k] = 0;
            }
#endif
        }
    }
    for (k = 0; k < NB; k++) {
        uint32_t bit = 1u << k;
        if (!(btn & bit) || (ui.btn & bit))
            continue;
        if (k == B_SAVE && backup_hold) {      /* a backup is streaming: nothing is written meanwhile */
            app_warn("SAVE", "BACKUP RUNNING");
            continue;
        }
#if PLAT_SMK37
        if (smk_typing() && k == B_LEFT) {
            smk_untype();
            continue;
        }
#endif
        if (pt.naming) {                      /* the name is settled; SAVE does just that */
            patt_named();
            if (k == B_SAVE)
                continue;
        }
        if (ui.save) {                         /* the SAVE screen: SAVE goes on, any other button cancels */
            if (k == B_SAVE && (ui.save == 1 && pre_at(ui.save_slot)->used)) {
                ui.save = 2;                   /* a slot in use: OVERWRITE? NO / YES */
                ui.save_yes = 0;
            } else if (k == B_SAVE && (ui.save == 1 || ui.save_yes)) {
                ui.save = 0;
                preset_save(ui.save_slot, ui.save_name);
            } else if (k == B_SAVE)
                ui.save = 1;                   /* NO: back to choosing */
            else {
                ui.save = 0;
                app_warn("SAVE CANCELLED", "NOT SAVED");
            }
            ui.redraw = 1;
            continue;
        }
        if (ui.opts) {                         /* OPTIONS: HOME (or any button but OCT-) closes it, saved */
            if (k == B_OCTDN) {                /* (OCT- + HOME again: closes; its release changes nothing) */
                ui.oct_hold = 1;
                ui.oct_used = 1;
            } else
                opt_close();
            continue;
        }
#if PLAT_SMK37
        if (smk_button(k))
            continue;
#else
        if (stp_on() && stp.held && stp_button(k))
            continue;
        if (k == B_SAVE || (k == B_SEL && !ui.list)) {   /* the patterns: to load, to keep */
            int at = ui.list ? ui.list_cur : -1;   /* (from the list: where its cursor is) */
            ui.oct_used = 1;
            if (k == B_SAVE)
                patt_save_down();
            else
                patt_load_down();
            if (at >= 0)
                pt.bank = (uint8_t)(at / 16);
            continue;
        }
        if (k == B_ENV && patt_on()) {
            patt_delete();
            continue;
        }
#endif
        if (ui.list && k == B_SEL) {           /* SEL: the one under the cursor, at once */
            preset_load_now(ui.list_cur);
            continue;
        }
        if (ui.list && k == B_ENV) {           /* delete: twice, within two seconds */
            int c = ui.list_cur;
            ui.list_until = plat_ms() + 6000u;
            if (!pre_at(c)->used)
                app_warn("EMPTY", "NOT DELETED");
            else if (ui.del_t && plat_ms() - ui.del_t < 2000u) {
                ui.del_t = 0;
                preset_delete(c);
            } else {
                ui.del_t = plat_ms() | 1u;
                app_say("ENV AGAIN", "TO DELETE");
            }
            ui.redraw = 1;
        } else if (k == B_OCTDN) {
            ui.oct_hold = 1;                   /* on release, unless held for a combination meanwhile: + HOME
                                                  OPTIONS, + K4 in the editor STEPS */
            ui.oct_used = 0;
#if PLAT_SMK37
            smk.oct_pads = smk.held;
            if (patt_letter(0)) {
                smk.oct_pads = 0;
                ui.oct_used = 1;
            }
            smk.used |= smk.oct_pads;
#endif
        }
#if PLAT_SMK37
        else if (k == B_OCTUP && patt_letter(1))
            ;
        else if (k == B_OCTUP && smk.held) {   /* a pad held: its step an octave up */
            smk_step_edit(ED_OCT, 1);
            app_say("STEP OCTAVE", "+1");
        }
#endif
#if PLAT_SMK37
        else if (k == B_OCTUP && patt_on())
            patt_bank(1);
        else if (k == B_OCTUP && rec_keys())
            rec_octave(1);
#endif
        else if (k == B_OCTUP)
            octave_step(1);
#if PLAT_SMK37
        else if ((k == B_PLAY && (btn >> B_REC & 1u) && !ui.oct_hold) || (k == B_REC && (btn >> B_PLAY & 1u) && !ui.oct_hold))
            live_start();
#endif
        else if (k == B_PLAY && seq_off())
            app_say("SEQUENCER", "OFF");
        else if (k == B_PLAY)
            post(EV_PLAY, 0, 0);
#if PLAT_SMK37
        else if (k == B_FX) {                  /* the effect pages: in, then the next one */
            ui.view = 0;
            set.page = (uint8_t)(set.page < 4u || set.page >= PG_CUT ? 4u : set.page + 1u);
            set_dirty = 1;
            ui.redraw = 1;
        }
        else if (k == B_ARP && ui.oct_hold) {  /* OCT- + ARP: mutate the articulation (ARP's own, on the FM-1) */
            ui.oct_used = 1;
            post(EV_MUTATE, ACID_MUT_ARTICULATION, (uint32_t)view_base());
            set_dirty = 1;
        } else if (k == B_ARP) {               /* the LFOs: the first, then the other */
            set.page = !ui.edit && !ui.list && !ui.view && set.page == PG_LFO ? PG_LFO + 1u : PG_LFO;
            ui.edit = ui.list = ui.view = 0;
            set_dirty = 1;
            ui.redraw = 1;
        } else if (k == B_SEQ && !ui.oct_hold) { /* the sequence on screen: EUCLID, then the sequencer */
            smk.seq_hold = 1;                  /* (on release, unless a pad set STEPS meanwhile) */
            smk.seq_used = smk.len_pad != 0;   /* (a pad in the same frame: smk_pads had it first) */
        } else if ((k == B_ENV || k == B_LFO) && smk.held && !ui.edit && !rec_on()) {
            const int st = note_head((int)smk_held_step());   /* a pad held + CHORD / NOTE REPEAT: its accent / slide, as in SEQ REC */
            const int on = !(k == B_ENV ? sq.grid.accent[st] : sq.grid.slide[st]);
            smk_step_edit(k == B_ENV ? ED_SETACC : ED_SETSLD, on);
            smk_step_say(k == B_ENV ? (on ? "ACCENT ON" : "ACCENT OFF") : on ? "SLIDE ON" : "SLIDE OFF");
        } else if (smk.live && !ui.edit && (k == B_ENV || k == B_LFO)) {   /* LIVE REC: the last note's accent / slide */
            if (lv_last >= 0) {
                post(EV_EDIT, (uint32_t)lv_last, (uint32_t)(k == B_ENV ? ED_ACC : ED_SLIDE) | ED_KEEP);
                set_dirty = 1;
            }
        } else if (k == B_ENV && !ui.edit && !rec_on())
            smk.chord_t = plat_ms() | 1u;
#endif
#if !PLAT_SMK37
        else if (k == B_REC && !ui.oct_hold)   /* REC: the step sequencer (OCT- + REC: undo) */
            stp_rec();
        else if (k == B_ARP)                   /* ARP: the step locks */
            stp_locks();
        else if (k == B_FX || k == B_LFO || k == B_EDIT)
            group_open(k == B_FX ? GRP_FX : k == B_LFO ? GRP_LFO : GRP_EDIT);
        else if (k == B_SEQ) {                 /* let go: a new line; held: the line, mutated (seq_button); + keys: seq_key */
            seq_down = plat_ms() | 1u;
            seq_used = lp.key && (keys >> WHITE_KEY[lp.key - 1] & 1u);   /* (a key in the same frame had it first) */
            seq_said = 0;
        }
        else if (k == B_ENV) {                 /* the scales; again, back to the page */
            static uint8_t from;               /* (the editor, and REC's keys: back to them) */
            if (ui.view == VIEW_SCALE && !ui.edit) {
                ui.view = VIEW_NONE;
                ui.edit = from != 0;
                stp.on = from == 2 ? STP_SEQ : stp.on;
            } else {
                from = (uint8_t)(ui.edit ? 1 + stp_seq() : 0);
                ui.view = VIEW_SCALE;
                ui.edit = 0;
            }
            ui.redraw = 1;
        }
#endif
#if PLAT_SMK37
        else if (k == B_SEQ && ui.oct_hold) {  /* OCT- + SEQ: LOCK (GENERATE mutates instead of a new seed) */
            ui.oct_used = 1;
            set.locked ^= SET_LOCK;
            set_dirty = 1;
            app_say("LOCK", set.locked & SET_LOCK ? "ON: MUTATE" : "OFF: NEW SEED");
        } else if (k == B_SEQ) {               /* GENERATE; twice in a row (450 ms) the other generator: ACID <-> EUCLID */
            uint32_t now = plat_ms();
            if (ui.seq_tap && now - ui.seq_tap < 450u) {
                ui.seq_tap = 0;
                set.locked ^= SET_EUCLID;
                post(EV_GENERATE, 1, 0);       /* a new pattern of the new kind, LOCK or not */
                app_say("SEQ", set.locked & SET_EUCLID ? "EUCLID" : "ACID");
            } else {
                ui.seq_tap = now | 1u;
                post(EV_GENERATE, 0, 0);
            }
            set_dirty = 1;
        } else if (k == B_EDIT) {              /* the sequence's three: the editor -> SEQ -> PATT -> the editor */
            if (ui.edit && smk.back) {         /* opened from a SEQ screen: back to it */
                ui.edit = 0;
                ui.view = smk.back;
            } else
            if (ui.edit) {
                ui.edit = 0;
                set.page = 3u;
                set_dirty = 1;
            } else if (set.page == 3u && !ui.list && !ui.view) {
                set.page = 2u;
                set_dirty = 1;
            } else {
                smk.back = ui.view;
                ui.edit = 1;
                ui.list = 0;
                ui.view = 0;
                if (ui.cursor >= seq_len())
                    ui.cursor = 0;
            }
            ui.redraw = 1;
        } else if (rec_on() && (k == B_ENV || k == B_LFO))
            rec_op(smk.rec_last >= 0 ? smk.rec_last : ui.cursor, k == B_ENV ? ED_ACC : ED_SLIDE, 0);
        else if (ui.edit && (k == B_ENV || k == B_LFO)) {
            post(EV_EDIT, ui.cursor, k == B_ENV ? ED_ACC : ED_SLIDE);
            set_dirty = 1;
        } else if (k == B_ENV || k == B_LFO || k == B_ARP) {
            post(EV_MUTATE, k == B_ENV ? ACID_MUT_TIME : k == B_LFO ? ACID_MUT_PITCH : ACID_MUT_ARTICULATION,
                 (uint32_t)view_base());       /* the page on view */
            set_dirty = 1;
        }
#endif
        else if (k == B_GLO || (k == B_HOME && ui.oct_hold)) {   /* GLOBAL (or OCT- + HOME): OPTIONS */
            ui.oct_used = 1;
            ui.opts = 1;
            ui.edit = ui.list = 0;
            ui.redraw = 1;
        } else if (k == B_HOME)
#if !PLAT_SMK37
            group_open(GRP_HOME);
#else
            home_pages();
        else if (k == B_REC && smk.held) {     /* a pad held + REC: its locks go */
            smk_step_lock(LOCK_CLEAR, 0, 0);
            smk.lock_said = -1;
            smk_step_say("NO LOCKS");
        } else if (k == B_REC && !ui.oct_hold && smk.live) {
            smk.live = 0;                      /* (a key still down plays until it is let go) */
            app_say("LIVE REC", "OFF");
        } else if (k == B_REC && !ui.oct_hold)
            rec_toggle();
#endif
        else if (k == B_REC) {
            ui.oct_used = 1;
#if PLAT_SMK37
            smk.rec_kept = 0;
#endif
            post(EV_UNDO, 0, 0);
        }
#if PLAT_SMK37
        else if (k == B_SAVE) {                /* OCT- + BT */
            ui.oct_used = 1;
            save_open();
            ui.redraw = 1;
        }
#endif
    }
    if (ui.oct_hold && !(btn >> B_OCTDN & 1u)) {   /* OCT- let go: the octave, unless a combination used it */
        ui.oct_hold = 0;
#if PLAT_SMK37
        if (!ui.oct_used && smk.oct_pads) {    /* (with a pad held: its step's octave) */
            smk_steps_edit(smk.oct_pads, ED_OCT, 0);
            app_say("STEP OCTAVE", "-1");
        } else if (!ui.oct_used && patt_on())
            patt_bank(-1);
        else if (!ui.oct_used && rec_keys())
            rec_octave(-1);
        else
#endif
        if (!ui.oct_used)
            octave_step(-1);
    }
    for (k = 0; k < NE; k++) {
        if ((e = plat_enc((int)k)) == 0)
            continue;
        if (ui.save) {                         /* PRESETS: the slot; SELECT: a new name; in OVERWRITE? any: NO / YES */
            if (ui.save == 2)
                ui.save_yes = (uint8_t)(e > 0);
            else if (k == EN_PRESET)
                save_slot_to(((ui.save_slot + e) % NSLOTS + NSLOTS) % NSLOTS);
            else if (k == EN_SELECT || k == EN_K1) {
                ui.save_named = 1;
                save_new_name();
            }
            ui.redraw = 1;
            continue;
        }
        if (ui.opts) {                         /* OPTIONS: SELECT the item, any other its value */
            if (k == EN_SELECT) {
                int32_t c = ui.opt_cur + (e > 0 ? 1 : -1);
                if (c >= 0 && c < OP_N)
                    ui.opt_cur = (uint8_t)c;
            } else
                opt_change(ui.opt_cur, e);
            ui.redraw = 1;
            continue;
        }
#if PLAT_SMK37
        smk_knob((int)(k - EN_K1), e);         /* K1..K8: the same on every screen, the editor and SEQ REC too */
        continue;
#endif
#if !PLAT_SMK37
        if (stp_on() && stp.held && stp_turn((int)k, e))
            continue;
        if (stp_seq() && stp.held && stp_edit((int)k, e))
            continue;
#endif
        if (patt_on() && (k == EN_SELECT || k == EN_PRESET)) {   /* the patterns: the sixteens of a bank; its letter */
            if (pt.naming)                     /* (the one just kept: SELECT, other names) */
                patt_name((pt.name_c + (e > 0 ? 1 : 63)) % 64);
            else if (k == EN_SELECT) {
                pt.over = -1;
                patt_bank(e);
            } else if ((e > 0) != pt.bank / 4)
                patt_ab(e > 0);
            continue;
        }
        if (k == EN_PRESET) {                  /* through the saved presets, loading each */
            preset_step(e);
            continue;
        }
        if (ui.edit && k == EN_K4 && ui.oct_hold) {   /* OCT- held + K4: the pattern's length */
            int32_t v = set.steps + e;
            char t[8];
            set.steps = (uint8_t)(v < 1 ? 1 : v > ACID_MAX_STEPS ? ACID_MAX_STEPS : v);
            if (ui.cursor >= set.steps)
                ui.cursor = (uint8_t)(set.steps - 1);
            ui.oct_used = 1;
            set_dirty = 1;
            int_text(set.steps, t);
            app_say("STEPS", t);
        } else if (EDITING && k == EN_SELECT) {
            edit_move(e);
            ui.redraw = 1;
        } else if (ui.edit && k >= EN_K1 && k <= EN_K4) {   /* K1 a semitone, K2 octave, K3 ACC / SLIDE, K4 gate */
            static const uint8_t OP[4] = {ED_SEMI, ED_OCT, ED_ARTIC, ED_GATE};
            post(EV_EDIT, ui.cursor, (uint32_t)OP[k - EN_K1] | (e > 0 ? 1u : 0u) << 8);
            set_dirty = 1;
        } else if (k == EN_ALGO) {             /* ALGO: the wave, wherever you are (the VOICE page's WAVE) */
            char t[24];
            int before = at_osc_index(set.param[AT_WAVE]);
            knob_turn(AT_WAVE, e > 0 ? 1 : -1);
            t[0] = 0;
            text_cat(t, AT_OSC_NAME[at_osc_index(set.param[AT_WAVE])]);
            if (at_osc_index(set.param[AT_WAVE]) == before)   /* at an end of the list: say so */
                text_cat(t, e > 0 ? ", LAST" : ", FIRST");
            app_say("WAVE", t);
        }
#if !PLAT_SMK37
        else if (ui.view == VIEW_SCALE && (k == EN_SELECT || (k >= EN_K1 && k <= EN_K4))) {   /* the scales: SELECT or K1 the list, K2 the ROOT */
            if (k == EN_K2)
                knob_turn(K_ROOT, e);
            else if (k == EN_SELECT || k == EN_K1) {
                scale_step(e > 0 ? 1 : -1);
                app_say("SCALE", SCALE_NAME[scale_now()]);
            }
            ui.redraw = 1;
        }
#endif
        else if (k == EN_SELECT) {             /* the tempo, on every page */
            char t[16];
            knob_turn(K_TEMPO, e);
            knob_text(K_TEMPO, t);
            app_say("TEMPO", t);
        } else if (k >= EN_K1 && k <= EN_K4) {   /* the page's knob, and its CC out: K1..K4 = CC 74..77 */
            static int16_t cc_sent[4] = {-1, -1, -1, -1};
            int i = k - EN_K1, kn = PAGE_KNOB[KNOBS_OF][i];
            if (kn != K_NONE) {
                int32_t v;
                knob_turn(kn, e);
#if !PLAT_SMK37
                if (patt_on()) {               /* (not on the screen: said) */
                    char s[24];
                    knob_text(kn, s);
                    app_say(PAGE_NAME[KNOBS_OF][i], s);
                }
#endif
                v = (int32_t)(knob_value(kn) * 127.0f + 0.5f);
                v = v < 0 ? 0 : v > 127 ? 127 : v;
                if (opt.v[OP_KNOB_CC] && v != cc_sent[i]) {   /* (OPTIONS > KNOB CC OUT) */
                    cc_sent[i] = (int16_t)v;
#if !PLAT_SMK37
                    if (lk_out[i])
                        lk_out[i] = 255u;      /* (a lock sent this CC: the knob's goes again after it) */
#endif
                    midi_cc_out(74u + (uint32_t)i, (uint32_t)v);
#ifdef PLAT_HOST
                    knob_cc_count++;
#endif
                }
            }
        }
    }
    if (ui.regrow_at && plat_ms() >= ui.regrow_at) {
        ui.regrow_at = 0;
#if SEQ_KEEPS
        if (regrow_n == loaded_n)
            regrow_post();
        regrow_what = 0;
#else
        post(EV_REGROW, 0, 0);
#endif
    }
    if (ui_event) {                            /* what a pattern button did */
        static const char *const NAME[] = {"", "", "", "", "", "GENERATE", "MUTATE", "UNDO"};
        uint8_t ev = ui_event - 1u;
        ui_event = 0;
        if (ev < 8u)
            say_as(NAME[ev], ui_event_ok ? ev == EV_GENERATE && ((set.locked & SET_EUCLID) || ui_event_ok == 2u) ? "EUCLID" : "OK" : "NO CHANGE",
                   ui_event_ok ? ANN_NOW : ANN_NOW | ANN_KEEP);
    }
    if (keys != ui.keys || btn != ui.btn)
        ui.redraw = 1;
    ui.keys = keys;
    ui.btn = btn;
    {
        /* lit: SAVE with changes, PLAY, SEQ with LOCK on, EDIT in the editor, GLOBAL in OPTIONS, SEL in the list.
         * In the list the white keys are its presets: the one loaded lit, the saved ones at the mid level */
#if !PLAT_SMK37
        static const uint8_t GROUP_B[NGROUPS] = {B_HOME, B_FX, B_LFO, B_EDIT};
#endif
        uint32_t b = btn | (set_dirty ? 1u << B_SAVE : 0u) | (sq.running ? 1u << B_PLAY : 0u)
#if PLAT_SMK37
                     | (set.locked & SET_LOCK || (ui.view && ui.view != VIEW_PATT && ui.view != VIEW_SCALE) ? 1u << B_SEQ : 0u)
                     | (ui.view == VIEW_PATT ? 1u << B_KBANK : 0u) | (ui.view == VIEW_PATT && patt_saving() ? 1u << B_FBANK : 0u) | (smk.live ? (plat_ms() % 500u < 250u ? 1u << B_REC : 0u) : rec_on() ? 1u << B_REC : 0u)
#endif
#if PLAT_SMK37
                     | (ui.edit ? 1u << B_EDIT : 0u)
#else                                          /* (the button of the page there is, and what the keys are) */
                     | (ui.view || ui.list || ui.opts || ui.save ? 0u : 1u << GROUP_B[group_now()])
                     | (patt_on() ? 1u << (patt_saving() ? B_SAVE : B_SEL) : 0u)
                     | (stp_seq() ? 1u << B_REC : 0u) | (stp_on() ? 1u << B_ARP : 0u)
#endif
                     | (ui.opts ? 1u << B_GLO : 0u) | (ui.list ? 1u << (PLAT_SMK37 ? B_SAVE : B_SEL) : 0u) | (ui.view == VIEW_SCALE && !ui.edit && !ui.list ? 1u << (PLAT_SMK37 ? B_SEL : B_ENV) : 0u),
                 kl = keys, km = 0;
        if (ui.list) {
            int w, half = list_half();
            for (w = 0; w < 16; w++) {
                uint32_t bit = 1u << WHITE_KEY[w];
                if (half + w == cur_preset)
                    kl |= bit;
                else if (pre_at(half + w)->used)
                    km |= bit;
            }
        }
#if !PLAT_SMK37
        if (patt_on())
            kl = patt_lights(&km);
        else if (seq_down && seq_keys())
            kl = seq_lights(&km);
        else if (stp_on() || stp_seq())
            kl = stp_lights(&km);
#endif
        plat_glow(1);
        plat_leds(b, kl);
        plat_lights_mid(0, km);
    }
#if PLAT_SMK37
    if (smk.seq_hold && !(btn >> B_SEQ & 1u)) {
        smk.seq_hold = 0;
        if (!smk.seq_used) {
            if (ui.list || ui.edit)            /* (closed: the SEQ screen there was) */
                ui.view = ui.view ? ui.view : ui.edit && smk.back ? smk.back : VIEW_EUCLID;
            else
                view_next(1);
            ui.edit = ui.list = 0;
            ui.redraw = 1;
        }
    }
    smk_chord(btn);
    if (!rec_on())
        smk.rec = 0;
    if (ui.view != VIEW_ROLL || ui.edit)
        smk.look = 0;
    patt_frame(btn);
    smk_controls();
#else
    patt_frame(btn);
    seq_button(btn);
    stp_frame();
    if (state_due && !sq.running && !backup_hold) {
        state_due = 0;
        if (!set_dirty)
            (void)state_save();
    }
    if (tur_on && !set_dirty)                  /* TURING changed the line: there is something to save */
        set_dirty = 1;
#endif
}

void app_input_only(void) { input(); }

static void note_name(int32_t note, char *b)
{
    char o[12];
    b[0] = 0;
    text_cat(b, ACID_NOTE_NAMES[note % 12]);
    int_text(note / 12 - 1, o);
    text_cat(b, o);
}

/* the 16 steps on view (a page of the 64, as the ATEK303 SEQ's 1:4 .. 4:4): running, the one that plays; the
 * editor's, the cursor's; stopped, the first */
#if PLAT_SMK37                                 /* F3 on the sequencer's screen: the page stays there (playing, 4 s) */
#define LOOKING (smk.look && ui.cursor < seq_len() && (!sq.running || plat_ms() - smk.look_t < 4000u))
#else
#define LOOKING 0
#endif
static int32_t view_base(void)
{
    int32_t s = EDITING || LOOKING ? ui.cursor : sq.running ? sq.step : 0;
    if (!sq.running && !EDITING && !LOOKING && loop_on())
        s = loop_a;
#if PLAT_SMK37
    if (smk.held && !EDITING) {                /* a pad held: its page, though it plays another */
        int32_t i = 0;
        while (!(smk.held >> i & 1u))
            i++;
        s = smk.pad_step[i];
    }
#else
    if (stp_on())
        s = stp_base();
#endif
    return s / 16 * 16;
}

/* the page navigator at the foot: no lines, the tabs around the page with dots between them, the page in the theme's
 * colour, the others grey, and the page's number on the right ("2/8") */
static const char *const PAGE_TAB[NPAGES] = {"VCF", "VOICE", "PATT", "SEQ", "DELAY", "CHOR", "DRIVE", "REVRB", "CUT",
#if PLAT_SMK37
                                             "LFO1", "LFO2"
#else
                                             "LFO1", "LFO2", "TURING", "EUCLID"
#endif
};
static void draw_nav(int32_t y)
{
    const int32_t X0 = 10, GAP = 13, ty = y + 4;   /* GAP: a tab's end to the next one's start, its dot in the middle */
    int32_t first, last, k, x, room, nw;
#if PLAT_SMK37
    const int32_t cur = set.page, n = NPAGES;
#define NAV_TAB(i) PAGE_TAB[i]
#else                                          /* the pages of the button they are under, the editor one of EDIT's */
    const int g = group_now();
    const int32_t n = GROUP_N[g];
    int32_t cur = 0;
#define NAV_TAB(i) (GROUP[g][i] == TAB_EDIT ? "STEPS" : PAGE_TAB[GROUP[g][i]])
    while (GROUP[g][cur] != tab_now())
        cur++;
#endif
    char num[8], d[4];
    num[0] = 0;
    int_text(cur + 1, d);
    text_cat(num, d);
    text_cat(num, "/");
    int_text(n, d);
    text_cat(num, d);
    nw = text_w(&FONT_XS, num);
    room = 240 - X0 - nw - 16;                  /* the tabs' width, the number's kept clear */
    first = last = cur;                    /* as many tabs as fit, from the page outwards (the next one first) */
    for (;;) {
        int32_t w = 0, grown = 0;
        for (k = first; k <= last; k++)
            w += text_w(&FONT_XS, NAV_TAB(k)) + (k > first ? GAP : 0);
        if (last + 1 < n && w + GAP + text_w(&FONT_XS, NAV_TAB(last + 1)) <= room) {
            last++;
            w += GAP + text_w(&FONT_XS, NAV_TAB(last));
            grown = 1;
        }
        if (first > 0 && w + GAP + text_w(&FONT_XS, NAV_TAB(first - 1)) <= room) {
            first--;
            grown = 1;
        }
        if (!grown)
            break;
    }
    for (k = first, x = X0; k <= last; k++) {
        if (k > first) {
            cv_rect(x + GAP / 2 - 1, ty + 7, 2, 2, C_DIM);   /* the dot between two tabs */
            x += GAP;
        }
        x = cv_text(x, ty, &FONT_XS, NAV_TAB(k), k == cur ? C_LOGO : C_GRAY);
        if (hc && k == cur)
            cv_rect(x - text_w(&FONT_XS, NAV_TAB(k)), ty + 15, text_w(&FONT_XS, NAV_TAB(k)), 2, C_LOGO);
    }
    cv_text(240 - X0 - nw, ty, &FONT_XS, num, C_GRAY);
}

/* the step editor: a piano roll of one octave (the pitch class, root included), the octave in the UP and
 * DOWN rows below, then GATE, ACC and SLIDE, as on a 303's own pattern sheet */
#define ED_X 30                                /* the grid's left edge; 16 columns of 13 */
#define ED_W 13
static int32_t step_pc(const acid_grid_t *g, int st)
{
    int semi = acid_semi_of(g->deg[st], g->oct[st], set.scale) + set.root;
    return ((semi % 12) + 12) % 12;
}
static int32_t step_oct(const acid_grid_t *g, int st)
{
    int semi = acid_semi_of(g->deg[st], g->oct[st], set.scale) + set.root;
    return (semi - (((semi % 12) + 12) % 12)) / 12;
}
#if !PLAT_SMK37
static const char *const STEP_KNOB[4] = {"NOTE", "OCTAVE", "ACC/SLIDE", "GATE"};
static void draw_values(int32_t y, int two);
#endif
static int32_t roll_cursor(void)               /* the SEQ screen's roll: the pad held is the column lit, -1 none */
{
#if PLAT_SMK37
    int i;
    for (i = 0; i < NPADS; i++)
        if (smk.held >> i & 1u)
            return smk.pad_step[i];
    if (LOOKING)
        return ui.cursor;
#endif
    return -1;
}
static void dial_label(int32_t cx, int32_t y, const char *s, uint16_t c, const felucca_font_t *f, int32_t wmax);
static void px_blend(int32_t x, int32_t y, uint16_t c, uint32_t a);
static void draw_editor(void)
{
    static const uint8_t BLACK[12] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0};
    static const char *const ROW[5] = {"UP", "DOWN", "GATE", "ACC", "SLIDE"};
    const acid_grid_t *g = &sq.grid;
    int32_t n, i, r, len = seq_len(), cur = ui.edit ? ui.cursor : roll_cursor(), base = view_base(), play = sq.running ? sq.step - base : -1;
    const uint16_t NOTE = TC(AK_NOTE, C_WHITE), ACC = AK_ACCENT, TIE = AK_TIE;
    const uint16_t SLIDE = AK_SLIDE, ROWA = C_BLACK, ROWB = TC(RGB(0x22, 0x25, 0x2B), RGB(0x30, 0x30, 0x30));
    /* the roll: 12 rows of 8 px, B at the top */
    cv_begin(240, 100, C_BLACK);
    for (r = 0; r < 12; r++) {
        int32_t y = 2 + (11 - r) * 8;
        cv_rect(2, y, 26, 7, BLACK[r] ? RGB(20, 20, 24) : RGB(200, 200, 206));
        if (r == 0)
            cv_text(17, y - 3, &FONT_T, "C", C_BLACK);
        cv_rect(ED_X, y, 16 * ED_W, 7, BLACK[r] ? ROWA : ROWB);
    }
    for (i = 4; i < 16; i += 4)
        cv_rect(ED_X + i * ED_W - 1, 2, 1, 96, C_DIM);
    for (n = 0; n < 16; n++) {
        int32_t x = ED_X + n * ED_W, y;
        i = base + n;
        if (i >= len) {
            cv_rect(x, 2, ED_W, 96, C_BLACK);
            continue;
        }
        if (i == cur) {                        /* the cursor's column, lit */
            for (r = 0; r < 12; r++)
                cv_rect(x, 2 + (11 - r) * 8, ED_W, 7, BLACK[r] ? TC(RGB(44, 50, 72), RGB(0x40, 0x40, 0x40)) : TC(RGB(58, 66, 92), RGB(0x58, 0x58, 0x58)));
            cv_rect(x, 0, ED_W, 1, C_WHITE);
            cv_rect(x, 99, ED_W, 1, C_WHITE);
        }
        if (!g->gate[i])
            continue;
        y = 2 + (11 - step_pc(g, i)) * 8;
        if (hc && g->tie[i])
            cv_rect(x + 1, y + 3, ED_W - 2, 2, NOTE);
        else if (hc && g->accent[i])
            cv_rect(x + 1, y - 1, ED_W - 2, 9, ACC);
        else
            cv_rect(x + 1, y + 1, ED_W - 2, 5, g->tie[i] ? TIE : g->accent[i] ? ACC : NOTE);
#if !PLAT_SMK37
        if (stp_on() && step_locked(i))
            cv_rect(x + 1, 98, ED_W - 2, 2, C_LOCK);
#endif
        if (g->slide[i] && i + 1 < len && g->gate[i + 1] && n < 15) {   /* the slide: a line to the next note */
            int32_t y2 = 2 + (11 - step_pc(g, i + 1)) * 8;
            cv_line(x + ED_W - 2, y + 3, x + ED_W + ED_W / 2, y2 + 3, SLIDE);
        }
    }
    if (loop_on() && loop_a >= base && loop_a < base + 16) {   /* the loop: a line under its steps, and the rest darker */
        int32_t a = ED_X + (loop_a - base) * ED_W, b = ED_X + (loop_last() - base + 1) * ED_W, x, y;
        for (y = 2; y < 98; y++)
            for (x = ED_X; x < ED_X + 16 * ED_W; x++)
                if (x < a || x >= b)
                    px_blend(x, y, C_BLACK, 150u);
        cv_rect(a, PLAT_SMK37 ? 98 : 97, b - a, PLAT_SMK37 ? 2 : 1, C_CYAN);   /* (the locks are under it) */
    }
    if (play >= 0 && play < 16)
        cv_rect(ED_X + play * ED_W, 1, ED_W, 1, C_HI);
    cv_blit(0, 32);
    /* the five rows, and what the controls do */
    cv_begin(240, 108, C_BLACK);
    for (r = 0; r < 5; r++) {
        const int32_t H = PLAT_SMK37 ? 13 : 10;   /* (the FM-1's leave room for the pages at the foot) */
        int32_t y = PLAT_SMK37 ? 4 + r * 16 : 2 + r * 13;
        cv_text(2, y + (PLAT_SMK37 ? 1 : -1), &FONT_T, ROW[r], C_GRAY);
        for (n = 0; n < 16; n++) {
            int32_t x = ED_X + n * ED_W, i = base + n, oc = step_oct(g, i);
            const uint16_t OFF = TC(RGB(28, 30, 40), HC_LINE);
            uint16_t c = OFF;
            int on = i < len && g->gate[i];
            if (i >= len)
                c = C_BLACK;
            else if (r == 0 && on && oc > 0)
                c = oc > 1 ? ACC : AK_OCTAVE;
            else if (r == 1 && on && oc < 0)
                c = oc < -1 ? ACC : AK_OCTAVE;
            else if (r == 2 && on)
                c = g->tie[i] ? TIE : NOTE;
            else if (r == 3 && on && g->accent[i])
                c = ACC;
            else if (r == 4 && on && g->slide[i]) {   /* dim: set, but into a rest or a tie it does nothing */
                int nx = (i + 1) % len;
                c = g->gate[nx] && !g->tie[nx] ? SLIDE : TC(RGB(0, 70, 100), HC_LINE);
            }
            cv_rect(x + 1, y, ED_W - 2, H, c);
            if (hc && c == OFF)                /* (off: its outline) */
                cv_rect(x + 2, y + 1, ED_W - 4, H - 2, C_BLACK);
            if (i == cur)
                cv_rect(x, y + H + 1, ED_W, 1, C_WHITE);
        }
    }
    if (ui.view) {
        cv_text(2, 86, &FONT_T, "PAD + KEY NOTE  + KNOB LOCK  + OCT  F4 RATE", C_DIM);
#if PLAT_SMK37
        if (smk.live)
            cv_text(2, 97, &FONT_T, "CHORD ACC  REPEAT SLD  REC END  OCT-+REC UNDO", C_GRAY);
        else
#endif
        cv_text(2, 97, &FONT_T, "CHORD NEW   HOLD MUTATE   OCT-+REC UNDO", C_DIM);
        cv_blit(0, 132);
        return;
    }
#if PLAT_SMK37
    if (rec_on()) {
        cv_text(2, 86, &FONT_T, "KEY NOTE    > REST    < BACK    PAD ON/OFF", C_GRAY);
        cv_text(2, 97, &FONT_T, "CHORD ACC  REPEAT SLD  F2 STEPS  F3 MOVE", C_GRAY);
        cv_blit(0, 132);
        return;
    }
#endif
#if PLAT_SMK37
    cv_text(2, 86, &FONT_T, "KEY NOTE  PAD STEP  F2 STEPS  F3 MOVE  F4 RATE", C_DIM);
    cv_text(2, 97, &FONT_T, "CHORD ACC    REPEAT SLD    SEQ REC RECORD", C_DIM);
#else
    {                                          /* what K1..K4 do, each over its own */
        if (stp_on() && stp.held)
            draw_values(69, 0);
        else
            for (r = 0; r < 4 && !stp_on(); r++)
                dial_label(30 + 60 * r, 69, STEP_KNOB[r], C_GRAY, &FONT_T, 58);
    }
    draw_nav(84);
#endif
    cv_blit(0, 132);
}

/* the preset list: 8 rows of the 32 slots around the cursor; the one loaded in colour, the cursor lit */
static void draw_list(void)
{
    int32_t top = ui.list_cur - 3, r, band;
    char t[24];
    if (top < 0)
        top = 0;
    if (top > NSLOTS - 8)
        top = NSLOTS - 8;
    for (band = 0; band < 2; band++) {
        cv_begin(240, band ? 124 : 84, C_BLACK);   /* the whole area: 32 .. 240 */
        for (r = band ? 4 : 0; r < (band ? 8 : 4); r++) {
            int32_t i = top + r, y = (r - (band ? 4 : 0)) * 20 + (band ? 0 : 4);
            int cur = i == ui.list_cur;
            if (cur)
                cv_rect(4, y, 232, 19, C_ROW);
            slot_text(i, t);
            cv_text(8, y + 2, &FONT_B, t, cur ? C_ROW_T : C_DIM);
            if (hc && i == cur_preset)         /* (the one loaded: a bar before it) */
                cv_rect(0, y, 3, 19, C_WHITE);
            if (pre_at(i)->used) {
                cv_text(46, y + 2, &FONT_B, pre_at(i)->name, i == cur_preset ? (cur ? C_ROW_V : C_HI) : cur ? C_ROW_T : C_GRAY);
                if (i == pend_preset)          /* chosen, on at the end of the pattern */
                    cv_text(196, y + 3, &FONT_XS, "NEXT", TC(AK_AMBER, cur ? C_BLACK : hc_col));
            } else
                cv_text(46, y + 3, &FONT_XS, "- EMPTY -", TC(C_DIM, cur ? C_BLACK : C_DIM));
        }
        if (band) {
            cv_text(4, 84, &FONT_T, PLAT_SMK37 ? "K6 MOVE   BT / WHITE KEYS LOAD NOW" : "PRESETS MOVE  SEL / WHITE KEYS LOAD NOW", C_DIM);
            cv_text(4, 94, &FONT_T, PLAT_SMK37 ? "CHORD x2 DELETE   PATCH CLOSE" : "ENV x2 DELETE  SAVE HERE  HOME CLOSE", C_DIM);
        }
        cv_blit(0, band ? 116 : 32);
    }
}

/* OPTIONS: the items, 8 on view, the section's name over the first of each */
static void draw_options(void)
{
    int32_t top = ui.opt_cur - 3, r, band;
    char t[24];
    if (top < 0)
        top = 0;
    if (top > OP_N - 8)
        top = OP_N - 8;
    for (band = 0; band < 2; band++) {
        cv_begin(240, band ? 124 : 84, C_BLACK);
        for (r = band ? 4 : 0; r < (band ? 8 : 4); r++) {
            int32_t i = top + r, y = (r - (band ? 4 : 0)) * 20 + (band ? 0 : 4);
            int cur = i == ui.opt_cur;
            if (cur)
                cv_rect(4, y, 232, 19, C_ROW);
            if (OPT_SECTION[i])
                cv_rect(4, y, 232, 1, C_LINE);
            cv_text(10, y + 4, &FONT_XS, OPT_LABEL[i], cur ? C_ROW_T : C_GRAY);
            opt_value_text(i, t);
            cv_text(230 - text_w(&FONT_XS, t), y + 4, &FONT_XS, t, cur ? C_ROW_V : C_AMB);
        }
        if (band) {
            const char *sec = 0;
            int32_t i;
            for (i = ui.opt_cur; i >= 0 && !sec; i--)
                sec = OPT_SECTION[i];
            cv_text(4, 84, &FONT_T, sec, C_LOGO);
            cv_text(4, 96, &FONT_T, PLAT_SMK37 ? "K6 ITEM  K1-K5 VALUE  PATCH CLOSE" : "SEL ITEM  K1-K4 VALUE  HOME CLOSE", C_DIM);
        }
        cv_blit(0, band ? 116 : 32);
    }
}

/* the SAVE screen (as on the FMini-1): slot, OVERWRITE or EMPTY, the name; then OVERWRITE? NO / YES */
static void draw_save(void)
{
    char t[24];
    int32_t band, x;
    int used = pre_at(ui.save_slot)->used;
    for (band = 0; band < 2; band++) {
        cv_begin(240, band ? 124 : 84, C_BLACK);
        cv_rect(4, 0, 2, band ? 120 : 84, C_LOGO);   /* a frame down the sides */
        cv_rect(234, 0, 2, band ? 120 : 84, C_LOGO);
        if (band)
            cv_rect(4, 118, 232, 2, C_LOGO);
        else
            cv_rect(4, 0, 232, 2, C_LOGO);
        if (ui.save == 1 && !band) {
#if PLAT_SMK37
            slot_text(ui.save_slot, t);
#else
            t[0] = (char)('0' + (ui.save_slot + 1) / 100);
            t[1] = (char)('0' + (ui.save_slot + 1) / 10 % 10);
            t[2] = (char)('0' + (ui.save_slot + 1) % 10);
#endif
            t[3] = 0;
            cv_text(120 - text_w(&FONT_B, "SAVE PRESET") / 2, 8, &FONT_B, "SAVE PRESET", C_WHITE);
            x = cv_text(18, 40, &FONT_B, t, C_WHITE);
            cv_text(x + 12, 44, &FONT_XS, used ? "OVERWRITE" : "EMPTY", used ? AK_AMBER : C_GRAY);
        } else if (ui.save == 1) {
            cv_text(120 - text_w(&FONT_B, ui.save_name) / 2, 0, &FONT_B, ui.save_name, C_HI);
            cv_text(16, 40, &FONT_T, "PRESETS  SLOT", C_GRAY);
#if PLAT_SMK37
            cv_text(130, 40, &FONT_T, "KEYS  NAME", C_GRAY);
#else
            cv_text(130, 40, &FONT_T, "SELECT  NAME", C_GRAY);
#endif
            cv_text(16, 60, &FONT_T, PLAT_SMK37 ? "BT = NEXT" : "SAVE = NEXT", C_GRAY);
            cv_text(130, 60, &FONT_T, "OTHER = CANCEL", C_GRAY);
        } else if (!band) {
#if PLAT_SMK37
            slot_text(ui.save_slot, t);
#else
            t[0] = (char)('0' + (ui.save_slot + 1) / 100);
            t[1] = (char)('0' + (ui.save_slot + 1) / 10 % 10);
            t[2] = (char)('0' + (ui.save_slot + 1) % 10);
#endif
            t[3] = ' ';
            t[4] = 0;
            text_cat(t, pre_at(ui.save_slot)->name);
            cv_text(120 - text_w(&FONT_B, "OVERWRITE?") / 2, 12, &FONT_B, "OVERWRITE?", C_WHITE);
            cv_text(120 - text_w(&FONT_XS, t) / 2, 50, &FONT_XS, t, C_GRAY);
        } else {
            int32_t i;
            for (i = 0; i < 2; i++) {          /* NO / YES: the chosen one filled */
                int on = i == ui.save_yes;
                int32_t bx = 22 + i * 104;
                const char *w = i ? "YES" : "NO";
                cv_rect(bx, 0, 92, 44, on ? C_LOGO : C_LINE);
                if (!on)
                    cv_rect(bx + 2, 2, 88, 40, C_BLACK);
                cv_text(bx + 46 - text_w(&FONT_B, w) / 2, 12, &FONT_B, w, on ? C_ON_LOGO : C_WHITE);
            }
            cv_text(16, 60, &FONT_T, "TURN  NO / YES", C_GRAY);
            cv_text(130, 60, &FONT_T, PLAT_SMK37 ? "BT = OK" : "SAVE = OK", C_GRAY);
        }
        cv_blit(0, band ? 116 : 32);
    }
}

/* the battery, top right of the header: 3 bars (amber when empty), blue when USB powers the FM-1, none when not
 * read yet (or the web emulator's). Returns where the header's right-aligned text ends, left of it */
static int32_t draw_battery(int b)
{
    int32_t i;
    uint16_t c = b == 4 ? C_LOGO : b == 0 ? AK_AMBER : C_HI;
    if (b < 0)
        return 232;
    cv_rect(213, 10, 20, 12, c);
    cv_rect(214, 11, 18, 10, C_BLACK);
    cv_rect(233, 13, 2, 6, c);
    for (i = 0; i < (b == 4 ? 3 : b); i++)
        cv_rect(216 + 5 * i, 13, 4, 6, c);       /* 2 px of black around them, as above and below */
    return 206;
}

/* ------------------------------------------------------------------ dials --- */
/* a pixel of colour c over what is on the canvas, a (0..255) of it */
static void px_blend(int32_t x, int32_t y, uint16_t c, uint32_t a)
{
    uint16_t *p;
    uint32_t bg, r, g, b;
    y += cv_oy;
    if (a == 0u || (uint32_t)x >= cv_w || y < cv_y0 || y >= cv_y1)
        return;
    p = &cv_px[(uint32_t)y * cv_w + (uint32_t)x];
    if (a >= 255u) {
        *p = swap16(c);
        return;
    }
    bg = swap16(*p);
    r = ((c >> 11) * a + (bg >> 11) * (255u - a)) / 255u;
    g = (((c >> 5) & 63u) * a + ((bg >> 5) & 63u) * (255u - a)) / 255u;
    b = ((c & 31u) * a + (bg & 31u) * (255u - a)) / 255u;
    *p = swap16((uint16_t)(r << 11 | g << 5 | b));
}
static float clamp01(float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }
static float fast_atan2(float y, float x)      /* |error| < 0.002 rad: enough for a pixel */
{
    float ax = x < 0.0f ? -x : x, ay = y < 0.0f ? -y : y, mx = ax > ay ? ax : ay, a, s, r;
    if (mx == 0.0f)
        return 0.0f;
    a = (ax < ay ? ax : ay) / mx;
    s = a * a;
    r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;
    if (ay > ax)
        r = 1.57079637f - r;
    if (x < 0.0f)
        r = 3.14159274f - r;
    return y < 0.0f ? -r : r;
}
/* a dial as on a hardware panel: a 270-degree track with the value lit in col, the cap and its pointer.
 * (cx, cy) the centre, R the track's outer radius; anti-aliased pixel by pixel */
#define DIAL_SWEEP 4.71238898f                 /* 270 degrees, the gap at the bottom */
static void draw_dial(float cx, float cy, float R, float v, uint16_t col)
{
    const float RIN = R - 4.0f, RB = R - 8.0f, HALF = DIAL_SWEEP * 0.5f;
    const uint16_t CAP = TC(RGB(0x2A, 0x2E, 0x36), C_BLACK), RIM = TC(RGB(0x3C, 0x42, 0x4C), C_WHITE), PTR = TC(RGB(0xF2, 0xF4, 0xF8), C_WHITE);
    float tv = clamp01(v) * DIAL_SWEEP, pa = tv - HALF;
    float ux = fm_sinf(pa), uy = -fm_cosf(pa), p0 = RB * 0.30f, p1 = RB - 2.0f;
    int32_t x, y, y0 = (int32_t)(cy - R - 1.0f), y1 = (int32_t)(cy + R + 2.0f);
    /* row by row: the work a pixel only on the edges and the track; the cap's inside filled in one run */
    for (y = y0; y < y1; y++) {
        float dy = (float)y + 0.5f - cy, dy2 = dy * dy, ho2 = (R + 1.0f) * (R + 1.0f) - dy2, ho, hi, hc;
        int32_t xo0, xo1, xi0, xi1;
        if (ho2 <= 0.0f)
            continue;
        ho = fm_sqrtf(ho2);
        xo0 = (int32_t)(cx - ho);
        xo1 = (int32_t)(cx + ho) + 1;
        hi = (RIN - 1.0f) * (RIN - 1.0f) - dy2 > 0.0f ? fm_sqrtf((RIN - 1.0f) * (RIN - 1.0f) - dy2) : -1.0f;
        xi0 = hi >= 0.0f ? (int32_t)(cx - hi) + 1 : xo1;   /* inside the track: none of it on this row */
        xi1 = hi >= 0.0f ? (int32_t)(cx + hi) : xo1;
        for (x = xo0; x < xo1; x++) {          /* the track: its two runs on this row */
            float dx, d, cov, o;
            if (x == xi0 && xi1 > xi0) {
                x = xi1 - 1;
                continue;
            }
            dx = (float)x + 0.5f - cx;
            d = fm_sqrtf(dx * dx + dy2);
            cov = clamp01(d - (RIN - 0.5f));
            o = clamp01(R + 0.5f - d);
            cov = cov < o ? cov : o;
            if (cov > 0.0f) {
                float a = fast_atan2(dx, -dy), t = a + HALF, ends = clamp01((HALF - (a < 0.0f ? -a : a)) * d + 0.5f),
                      lit = clamp01((tv - t) * d + 0.5f);
                cov *= ends;
                if (cov > 0.0f) {
                    px_blend(x, y, C_LINE, (uint32_t)(cov * 255.0f));
                    px_blend(x, y, col, (uint32_t)(cov * lit * 255.0f));
                }
            }
        }
        if (RB + 1.0f > (dy < 0.0f ? -dy : dy)) {   /* the cap: its edge pixels blended, the rest one run */
            int32_t c0, c1;
            hc = fm_sqrtf((RB + 1.0f) * (RB + 1.0f) - dy2);
            c0 = (int32_t)(cx - hc);
            c1 = (int32_t)(cx + hc) + 1;
            hi = (RB - 1.5f) * (RB - 1.5f) - dy2 > 0.0f ? fm_sqrtf((RB - 1.5f) * (RB - 1.5f) - dy2) : -1.0f;
            for (x = c0; x < c1; x++) {
                float dx, d;
                if (hi >= 0.0f && x == (int32_t)(cx - hi) + 1) {
                    int32_t e = (int32_t)(cx + hi);
                    cv_rect(x, y, e - x, 1, CAP);
                    x = e - 1;
                    continue;
                }
                dx = (float)x + 0.5f - cx;
                d = fm_sqrtf(dx * dx + dy2);
                px_blend(x, y, RIM, (uint32_t)(clamp01(RB + 0.5f - d) * 255.0f));
                px_blend(x, y, CAP, (uint32_t)(clamp01(RB - 0.5f - d) * 255.0f));
            }
        }
    }
    {                                          /* the pointer: anti-aliased, over its own small box */
        float ax = cx + ux * p0, ay = cy + uy * p0, bx = cx + ux * p1, by = cy + uy * p1;
        int32_t xa = (int32_t)((ax < bx ? ax : bx) - 2.0f), xb = (int32_t)((ax > bx ? ax : bx) + 2.0f),
                ya = (int32_t)((ay < by ? ay : by) - 2.0f), yb = (int32_t)((ay > by ? ay : by) + 2.0f);
        for (y = ya; y <= yb; y++)
            for (x = xa; x <= xb; x++) {
                float dx = (float)x + 0.5f - cx, dy = (float)y + 0.5f - cy, t = dx * ux + dy * uy, ex, ey;
                t = t < p0 ? p0 : t > p1 ? p1 : t;
                ex = dx - t * ux;
                ey = dy - t * uy;
                px_blend(x, y, PTR, (uint32_t)(clamp01(1.8f - fm_sqrtf(ex * ex + ey * ey)) * 255.0f));
            }
    }
}
/* the value under a dial: the body face if it fits the column, the small one if not */
static void dial_label(int32_t cx, int32_t y, const char *s, uint16_t c, const felucca_font_t *f, int32_t wmax)
{
    int32_t w = text_w(f, s);
    if (w > wmax && f != &FONT_XS) {
        f = &FONT_XS;
        w = text_w(f, s);
    }
    cv_text(cx - w / 2, y, f, s, c);
}

/* ------------------------------------------------------------- the ride --- */
/* the band over the dials: a ride in the mountains for the acid days (our own drawing, after the idea of Bicycle Day,
 * 1943). The road scrolls and the rider pedals at the sequencer's tempo (half a turn of the cranks a beat); stopped,
 * all stands. Drawn whole each frame into a 240 x ANIM_H canvas */
#define ANIM_Y 32
#define ANIM_H 80
#define PG_BAND_MOVES PG_LFO                   /* from this page on the band moves when stopped too */
#define BAND_FIX 45u                           /* what the band is drawn from, the slow part (band_fix) */
#define ANIM_MS 100u                           /* 10 frames a second while it moves */
static float anim_beats;                       /* the ride so far, in beats */
static float fracf(float v) { return v - (float)(int32_t)v - (v < 0.0f && v != (float)(int32_t)v ? -1.0f : 0.0f); }
static uint16_t mix565(uint16_t a, uint16_t b, float t)   /* a .. b, t 0..1 */
{
    uint32_t k = (uint32_t)(clamp01(t) * 255.0f);
    uint32_t r = ((a >> 11) * (255u - k) + (b >> 11) * k) / 255u, g = (((a >> 5) & 63u) * (255u - k) + ((b >> 5) & 63u) * k) / 255u,
             bl = ((a & 31u) * (255u - k) + (b & 31u) * k) / 255u;
    return (uint16_t)(r << 11 | g << 5 | bl);
}
/* the ride's shapes, cheap: whole pixels in horizontal runs, a square root a row at most (no blending): the FM-1 draws
 * the band 15 times a second with the sound running */
static int32_t rd_round(float v) { return (int32_t)(v < 0.0f ? v - 0.5f : v + 0.5f); }
static void rd_disc(float cx, float cy, float r, uint16_t c)   /* filled */
{
    int32_t y, y0 = rd_round(cy - r), y1 = rd_round(cy + r);
    if (r < 1.0f) {
        cv_pset(rd_round(cx - 0.5f), rd_round(cy - 0.5f), c);
        return;
    }
    for (y = y0; y < y1; y++) {
        float dy = (float)y + 0.5f - cy, h2 = r * r - dy * dy, hw;
        int32_t xa, xb;
        if (h2 <= 0.0f)
            continue;
        hw = fm_sqrtf(h2);
        xa = rd_round(cx - hw);
        xb = rd_round(cx + hw);
        cv_rect(xa, y, xb - xa, 1, c);
    }
}
static void rd_ring(float cx, float cy, float r, float w, uint16_t c)   /* a ring w wide around radius r */
{
    float ro = r + w * 0.5f, ri = r - w * 0.5f;
    int32_t y, y0 = rd_round(cy - ro), y1 = rd_round(cy + ro);
    for (y = y0; y < y1; y++) {
        float dy = (float)y + 0.5f - cy, o2 = ro * ro - dy * dy, i2 = ri * ri - dy * dy, ho, hi;
        if (o2 <= 0.0f)
            continue;
        ho = fm_sqrtf(o2);
        if (i2 <= 0.0f) {                      /* the top and bottom: one run */
            cv_rect(rd_round(cx - ho), y, rd_round(cx + ho) - rd_round(cx - ho), 1, c);
            continue;
        }
        hi = fm_sqrtf(i2);
        cv_rect(rd_round(cx - ho), y, rd_round(cx - hi) - rd_round(cx - ho), 1, c);
        cv_rect(rd_round(cx + hi), y, rd_round(cx + ho) - rd_round(cx + hi), 1, c);
    }
}
static void rd_stroke(float x0, float y0, float x1, float y1, float w, uint16_t c)   /* a line w wide */
{
    int32_t ax = rd_round(x0), ay = rd_round(y0), bx = rd_round(x1), by = rd_round(y1), t = rd_round(w), o;
    int32_t dx = bx > ax ? bx - ax : ax - bx, dy = by > ay ? ay - by : by - ay, sx = ax < bx ? 1 : -1, sy = ay < by ? 1 : -1,
            err = dx + dy, guard = 600;
    if (t < 1)
        t = 1;
    o = t / 2;
    while (guard--) {                          /* Bresenham, a t x t square a step */
        int32_t e2 = 2 * err;
        if (t == 1)
            cv_pset(ax, ay, c);
        else
            cv_rect(ax - o, ay - o, t, t, c);
        if (ax == bx && ay == by)
            break;
        if (e2 >= dy) {
            err += dy;
            ax += sx;
        }
        if (e2 <= dx) {
            err += dx;
            ay += sy;
        }
    }
}
/* the biomes, one after another as the ride goes on: mountains, desert, beach, city. Each layer takes its biome from
 * its own world position (BIOME_LEN px of the far layer, longer for the nearer ones in step with their speed), so a
 * seam crosses the screen as one edge in depth; a biome lasts about 16 bars */
enum { BI_MOUNTAIN, BI_TAIGA, BI_TUNDRA, BI_FOREST, BI_PRAIRIE, BI_MEDIT, BI_DESERT, BI_SAVANNA, BI_JUNGLE, BI_RIVER,
       BI_BEACH, BI_CITY, NBIOMES };
#define BIOME_LEN 400.0f                       /* the far layer's world px a biome */
#define BIOME_ROUND ((float)NBIOMES * BIOME_LEN / (0.2f * 32.0f))   /* beats: one round of the biomes */
#define RIDE_CYCLE (4.0f * BIOME_ROUND)        /* where the ride wraps */
static uint32_t rd_hash(int32_t n)
{
    uint32_t h = (uint32_t)n * 2654435761u;
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    return h;
}
static int biome_at(float u, float len)
{
    float f = u / len;
    int32_t i = (int32_t)f - (f < 0.0f ? 1 : 0);
    return (int)(((i % NBIOMES) + NBIOMES) % NBIOMES);
}
/* a leg from the hip to the foot on its pedal: the knee where two links of l meet, ahead of the rider */
static void rd_leg_thin(float hx, float hy, float fx, float fy, float l, float w, uint16_t c)
{
    float dx = fx - hx, dy = fy - hy, d = fm_sqrtf(dx * dx + dy * dy), a, kx, ky;
    if (d > 2.0f * l - 0.01f)
        d = 2.0f * l - 0.01f;
    a = fm_sqrtf(l * l - d * d * 0.25f) / (d > 0.0f ? d : 1.0f);
    kx = hx + dx * 0.5f + dy * a;              /* the perpendicular that points forward (+x) */
    ky = hy + dy * 0.5f - dx * a;
    if (kx < hx + dx * 0.5f) {
        kx = hx + dx * 0.5f - dy * a;
        ky = hy + dy * 0.5f + dx * a;
    }
    rd_stroke(hx, hy, kx, ky, w, c);
    rd_stroke(kx, ky, fx, fy, w, c);
}
static float rd_hill(float u, float p1, float p2)  /* jagged peaks: two triangle waves, 0..1 */
{
    float a = fracf(u / p1), b = fracf(u / p2);
    a = a < 0.5f ? a * 2.0f : 2.0f - a * 2.0f;
    b = b < 0.5f ? b * 2.0f : 2.0f - b * 2.0f;
    return a * 0.65f + b * 0.35f;
}
static uint16_t ride_sl, ride_sr;           /* the sky's two colours in the last frame drawn */
static void draw_dot(float cx, float cy, float R, uint16_t c);
static void draw_hills(float sf, float sn)     /* CONTRAST's scenery: two ridges, their lines alone, the near one's firs */
{
    int32_t x, l, c, k;
    for (l = 0; l < 2; l++) {
        int32_t was = 0;
        for (x = 0; x < 240; x++) {
            int32_t top = l ? (int32_t)(66.0f - 14.0f * rd_hill((float)x + sn, 83.0f, 37.0f)) : (int32_t)(54.0f - 40.0f * rd_hill((float)x + sf, 97.0f, 41.0f)),
                    from = x && was < top ? was : top, to = x && was > top ? was : top;
            cv_rect(x, top, 1, ANIM_H - top, C_BLACK);
            cv_rect(x, from, 1, to - from + 2, l ? C_WHITE : HC_LINE);
            was = top;
        }
    }
    for (c = (int32_t)(sn / 64.0f) - 1, k = 0; k < 6; k++, c++) {
        uint32_t h = rd_hash(c * 7 + 3);
        float px = (float)c * 64.0f + (float)(h % 40u) - sn;
        int32_t j;
        if ((h & 0x300u) == 0u)
            continue;
        for (j = 0; j < 20; j++)
            cv_rect((int32_t)px - j / 3, 44 + j, j / 3 * 2 + 1, 1, HC_LINE);
        cv_rect((int32_t)px - 1, 64, 2, 6, HC_LINE);
    }
}
static void draw_ride_at(int32_t at_y, float bike_x, int with_oct)
{
    /* the sky of each biome, left and right, and whether it is night (moon and stars) */
    static const uint16_t SKY_L[NBIOMES] = {RGB(0x1C, 0x3A, 0xA8), RGB(0x4A, 0x78, 0xA8), RGB(0x0C, 0x18, 0x38), RGB(0x6A, 0xA8, 0xD8),
                                            RGB(0x58, 0xB0, 0xF0), RGB(0x2E, 0x8C, 0xE0), RGB(0xE8, 0x7A, 0x34), RGB(0xF0, 0x6A, 0x28),
                                            RGB(0x3A, 0x9A, 0xA0), RGB(0x6C, 0xC0, 0xF0), RGB(0x34, 0xA8, 0xE6), RGB(0x24, 0x0E, 0x48)},
                          SKY_R[NBIOMES] = {RGB(0xC8, 0x24, 0x3A), RGB(0xB8, 0xD0, 0xE0), RGB(0x1E, 0x40, 0x60), RGB(0xF0, 0xC0, 0x80),
                                            RGB(0xC8, 0xE8, 0xFF), RGB(0xFF, 0xE6, 0xA0), RGB(0xFF, 0xD2, 0x6E), RGB(0xFF, 0xC0, 0x40),
                                            RGB(0xB4, 0xE0, 0xA0), RGB(0xD8, 0xF0, 0xFF), RGB(0xA4, 0xE4, 0xFF), RGB(0xC8, 0x2A, 0x8C)};
    static const uint8_t NIGHT[NBIOMES] = {1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1};
    const uint16_t YEL = TC(RGB(0xFF, 0xD8, 0x2A), hc_col), SNOW = RGB(0xF0, 0xF4, 0xFF), ROAD = TC(RGB(0x26, 0x28, 0x2E), C_BLACK),
                   INK = RGB(0x10, 0x10, 0x14),
                   BIKE = TC(RGB(0x10, 0x10, 0x14), C_WHITE);
    const float GY = 70.0f;
    float s = anim_beats * 32.0f, crank = anim_beats * 3.14159274f;
    float sf = s * 0.2f, sn = s * 0.5f, lenn = BIOME_LEN * 2.5f;   /* the far and near layers' scroll; near's biome length */
    int32_t x, y, k, sky_b;
    uint16_t sl, sr;
    char t[16];
    cv_begin(240, ANIM_H, C_BLACK);
    {                                          /* the sky: the biome at the centre, blended into it as it arrives */
        float f = (120.0f + sf) / BIOME_LEN, fr = fracf(f), bl = clamp01(fr / 0.15f);
        int b = biome_at(120.0f + sf, BIOME_LEN), pb = (b + NBIOMES - 1) % NBIOMES;
        sl = mix565(SKY_L[pb], SKY_L[b], bl);
        sr = mix565(SKY_R[pb], SKY_R[b], bl);
        if (hc)
            sl = sr = C_BLACK;
        ride_sl = sl;                          /* (for the intro's sky above the band) */
        ride_sr = sr;
        sky_b = bl < 0.5f ? pb : b;
    }
    for (x = 0; x < 240; x++)
        cv_rect(x, 0, 1, ANIM_H, mix565(sl, sr, ((float)x - 95.0f) / 50.0f));
    if (NIGHT[sky_b] && !hc) {
        for (k = 0; k < 7; k++) {              /* stars that blink, the moon */
            static const uint8_t SX[7] = {48, 70, 12, 88, 60, 34, 100}, SY[7] = {8, 20, 30, 10, 34, 24, 28};
            if (fracf(anim_beats * 0.25f + (float)k * 0.37f) < 0.8f)
                rd_disc((float)SX[k], (float)SY[k], 0.9f, SNOW);
        }
        rd_disc(22.0f, 15.0f, 9.0f, YEL);
        rd_disc(26.5f, 12.5f, 8.0f, sl);
    }
    if (sky_b == BI_TUNDRA && !hc)                    /* the northern lights: a green curtain rippling */
        for (x = 40; x < 190; x++) {
            float c = 12.0f + 5.0f * fm_sinf((float)x * 0.05f + anim_beats * 0.4f) + 2.0f * fm_sinf((float)x * 0.13f - anim_beats * 0.7f),
                  e = clamp01(((float)x - 40.0f) / 30.0f) * clamp01((190.0f - (float)x) / 30.0f);
            for (y = 0; y < 16; y++)
                px_blend(x, (int32_t)c + y, y < 4 ? RGB(0x9A, 0xFF, 0xC8) : RGB(0x3C, 0xE0, 0x8A),
                         (uint32_t)(e * (1.0f - (float)y / 16.0f) * 170.0f));
        }
    for (k = 0; k < 10; k++) {                 /* the sun: an acid smiley, its rays turning */
        float a = (float)k * 0.62831853f + anim_beats * 0.2f;
        rd_stroke(212.0f + 12.0f * fm_cosf(a), 17.0f + 12.0f * fm_sinf(a), 212.0f + 16.0f * fm_cosf(a), 17.0f + 16.0f * fm_sinf(a), 1.6f, YEL);
    }
    rd_disc(212.0f, 17.0f, 9.5f, YEL);
    rd_disc(209.0f, 14.5f, 1.2f, INK);
    rd_disc(215.0f, 14.5f, 1.2f, INK);
    for (k = 0; k <= 8; k++) {
        float a = 0.45f + (float)k * 0.28f;
        rd_disc(212.0f + 5.5f * fm_cosf(a), 17.0f + 5.5f * fm_sinf(a), 0.8f, INK);
    }
    if (hc)
        draw_hills(sf, sn);
    for (x = 0; x < 240 && !hc; x++) {         /* the far layer (a fifth of the road's speed) */
        float u = (float)x + sf;
        int32_t top, ux = (int32_t)u, cell;
        uint32_t h;
        switch (biome_at(u, BIOME_LEN)) {
        case BI_MOUNTAIN:                      /* peaks, snow on their tops */
            top = (int32_t)(54.0f - 40.0f * rd_hill(u, 97.0f, 41.0f));
            cv_rect(x, top, 1, ANIM_H - top, RGB(0x3A, 0x8C, 0x52));
            if (top < 30)
                cv_rect(x, top, 1, (30 - top) / 2 + 2, SNOW);
            break;
        case BI_TAIGA:                         /* a ridge of firs: teeth on a long swell */
            top = (int32_t)(40.0f + 6.0f * fm_sinf(u * 0.02f) + 9.0f * rd_hill(u, 9.0f, 13.0f));
            cv_rect(x, top, 1, ANIM_H - top, RGB(0x1E, 0x4A, 0x3E));
            break;
        case BI_TUNDRA:                        /* low snowfields */
            top = (int32_t)(50.0f + 3.0f * fm_sinf(u * 0.03f) + 2.0f * fm_sinf(u * 0.07f));
            cv_rect(x, top, 1, ANIM_H - top, RGB(0xB8, 0xC8, 0xDC));
            break;
        case BI_FOREST: {                      /* autumn crowns, a colour each */
            static const uint16_t AUT[4] = {RGB(0xE0, 0x6A, 0x1E), RGB(0xC8, 0x34, 0x22), RGB(0xF0, 0xB0, 0x2A), RGB(0x9A, 0x5A, 0x1E)};
            float f;
            cell = ux / 11 - (u < 0.0f ? 1 : 0);
            h = rd_hash(cell);
            f = fracf(u / 11.0f) - 0.5f;
            top = 38 + (int32_t)(h % 7u) + (int32_t)(28.0f * f * f);
            cv_rect(x, top, 1, ANIM_H - top, AUT[h >> 8 & 3u]);
            break;
        }
        case BI_PRAIRIE:                       /* rolling grass to the horizon */
            top = (int32_t)(50.0f + 4.0f * fm_sinf(u * 0.02f));
            cv_rect(x, top, 1, ANIM_H - top, RGB(0x8C, 0xC0, 0x60));
            break;
        case BI_MEDIT:                         /* olive hills, a white village here and there */
            top = (int32_t)(52.0f - 14.0f * rd_hill(u, 151.0f, 67.0f));
            cv_rect(x, top, 1, ANIM_H - top, RGB(0x7A, 0x96, 0x4E));
            cell = ux / 30 - (u < 0.0f ? 1 : 0);
            h = rd_hash(cell * 5 + 1);
            if ((h & 3u) == 0u) {
                int32_t cx = ux - cell * 30;
                if (cx >= 10 && cx < 18) {
                    cv_rect(x, top - 6, 1, 6, RGB(0xF4, 0xF0, 0xE6));
                    cv_rect(x, top - 8, 1, 2, RGB(0xC0, 0x5A, 0x34));
                }
            }
            break;
        case BI_DESERT: {                      /* mesas: flat tops, a darker band under them */
            float hh = rd_hill(u, 131.0f, 57.0f);
            top = (int32_t)(56.0f - 26.0f * (hh > 0.6f ? 1.0f : hh / 0.6f));
            cv_rect(x, top, 1, ANIM_H - top, RGB(0xB8, 0x5C, 0x3A));
            cv_rect(x, top + 5, 1, 3, RGB(0x94, 0x44, 0x2C));
            break;
        }
        case BI_SAVANNA:                       /* a far plain, a lone hill */
            top = (int32_t)(52.0f - 8.0f * clamp01(1.0f - fracf(u / 190.0f) * 4.0f) * fm_sinf(fracf(u / 190.0f) * 12.566f));
            cv_rect(x, top, 1, ANIM_H - top, RGB(0xA8, 0x88, 0x48));
            break;
        case BI_JUNGLE: {                      /* a high wall of canopy */
            float f;
            cell = ux / 13 - (u < 0.0f ? 1 : 0);
            h = rd_hash(cell);
            f = fracf(u / 13.0f) - 0.5f;
            top = 26 + (int32_t)(h % 10u) + (int32_t)(32.0f * f * f);
            cv_rect(x, top, 1, ANIM_H - top, (h & 256u) ? RGB(0x1E, 0x6A, 0x3A) : RGB(0x16, 0x56, 0x30));
            break;
        }
        case BI_RIVER:                         /* the far bank's woods */
            top = (int32_t)(46.0f + 2.0f * fm_sinf(u * 0.05f) + 3.0f * rd_hill(u, 7.0f, 11.0f));
            cv_rect(x, top, 1, ANIM_H - top, RGB(0x3A, 0x8A, 0x4A));
            break;
        case BI_BEACH:                         /* the sea to the horizon, glints drifting */
            top = 46;
            cv_rect(x, top, 1, ANIM_H - top, RGB(0x1E, 0x6E, 0xC8));
            for (y = top + 3; y < 60; y += 4)
                if ((rd_hash(ux / 6 * 31 + y + (int32_t)(anim_beats * 2.0f)) & 7u) == 0u)
                    cv_pset(x, y, RGB(0xC8, 0xEC, 0xFF));
            break;
        default: {                             /* the city: towers by the cell, lit windows */
            int32_t cx;
            cell = ux / 14 - (u < 0.0f ? 1 : 0);
            cx = ux - cell * 14;
            h = rd_hash(cell);
            top = 16 + (int32_t)(h % 30u);
            if (cx < 12) {
                cv_rect(x, top, 1, ANIM_H - top, RGB(0x2A, 0x1C, 0x46));
                if ((cx & 3) == 2)
                    for (y = top + 3; y < 62; y += 4)
                        if ((rd_hash(cell * 97 + y) & 3u) == 0u)
                            cv_rect(x, y, 1, 2, (h & 16u) ? RGB(0xFF, 0xD8, 0x6A) : RGB(0x5D, 0xE8, 0xFF));
            }
            break;
        }
        }
    }
    for (x = 0; x < 240 && !hc; x++) {                /* the near layer (half the road's speed) */
        float u = (float)x + sn;
        int32_t top, ux = (int32_t)u;
        uint32_t h = rd_hash(ux);
        switch (biome_at(u, lenn)) {
        case BI_MOUNTAIN:                      /* green hills, dotted like a sheet of blotter */
            top = (int32_t)(56.0f + 4.0f * fm_sinf(u * 0.045f) + 2.5f * fm_sinf(u * 0.11f));
            cv_rect(x, top, 1, ANIM_H - top, RGB(0x2E, 0xB0, 0x4E));
            if (((ux % 8) + 8) % 8 == 0)
                for (y = top + 3; y < (int32_t)GY; y += 6)
                    cv_pset(x, y, RGB(0x24, 0x90, 0x40));
            break;
        case BI_TAIGA:                         /* snow on the ground */
        case BI_TUNDRA:
            top = (int32_t)(60.0f + 2.0f * fm_sinf(u * 0.04f));
            cv_rect(x, top, 1, ANIM_H - top, RGB(0xEC, 0xF2, 0xFA));
            if ((h & 15u) == 0u)               /* moss and stones showing */
                cv_rect(x, top + 3 + (int32_t)(h >> 8 & 3u), 2, 1, RGB(0x8A, 0x98, 0x88));
            break;
        case BI_FOREST:                        /* leaf litter */
            top = (int32_t)(60.0f + 1.5f * fm_sinf(u * 0.06f));
            cv_rect(x, top, 1, ANIM_H - top, RGB(0x6A, 0x5A, 0x2E));
            if ((h & 3u) == 0u)
                cv_pset(x, top + 2 + (int32_t)(h >> 4 & 7u), (h & 64u) ? RGB(0xE0, 0x6A, 0x1E) : RGB(0xF0, 0xB0, 0x2A));
            break;
        case BI_PRAIRIE:                       /* tall grass, a few flowers */
            top = 60;
            cv_rect(x, top, 1, ANIM_H - top, RGB(0x6C, 0xB0, 0x40));
            cv_rect(x, top - 1 - (int32_t)(h & 3u), 1, 1 + (int32_t)(h & 3u), RGB(0x6C, 0xB0, 0x40));
            if ((h & 31u) == 0u)
                cv_pset(x, top - 3, (h & 32u) ? RGB(0xFF, 0xE0, 0x40) : RGB(0xF0, 0x50, 0x60));
            break;
        case BI_MEDIT:                         /* dry ochre ground, scrub */
            top = 61;
            cv_rect(x, top, 1, ANIM_H - top, RGB(0xC8, 0xA8, 0x6C));
            if ((h & 7u) == 0u)
                cv_rect(x, top - 2, 1, 3, RGB(0x6A, 0x7A, 0x3E));
            break;
        case BI_DESERT:                        /* dunes */
            top = (int32_t)(58.0f + 4.0f * fm_sinf(u * 0.03f) + 1.5f * fm_sinf(u * 0.09f));
            cv_rect(x, top, 1, ANIM_H - top, RGB(0xE8, 0xB8, 0x72));
            cv_rect(x, top, 1, 1, RGB(0xF6, 0xD6, 0x9A));
            break;
        case BI_SAVANNA:                       /* golden grass */
            top = 60;
            cv_rect(x, top, 1, ANIM_H - top, RGB(0xD8, 0xA8, 0x48));
            cv_rect(x, top - 1 - (int32_t)(h & 3u), 1, 1 + (int32_t)(h & 3u), RGB(0xC8, 0x94, 0x38));
            break;
        case BI_JUNGLE:                        /* the undergrowth, leaves catching the light */
            top = (int32_t)(57.0f + 2.0f * fm_sinf(u * 0.08f));
            cv_rect(x, top, 1, ANIM_H - top, RGB(0x2A, 0x84, 0x36));
            if ((h & 7u) == 0u)
                cv_rect(x, top + 2 + (int32_t)(h >> 5 & 7u), 2, 1, RGB(0x5A, 0xC0, 0x4E));
            break;
        case BI_RIVER:                         /* the water by the road, ripples drifting; a grass verge */
            cv_rect(x, 58, 1, 10, RGB(0x3C, 0x8C, 0xD0));
            if ((rd_hash(ux / 5 * 13 + (int32_t)(anim_beats * 2.0f)) & 7u) == 0u)
                cv_rect(x, 60 + (int32_t)(h & 3u) * 2, 1, 1, RGB(0xC8, 0xEC, 0xFF));
            cv_rect(x, 68, 1, 2, RGB(0x4A, 0xA0, 0x40));
            break;
        case BI_BEACH:                         /* the sand and the foam's edge */
            top = (int32_t)(61.0f + 1.5f * fm_sinf(u * 0.05f + anim_beats));
            cv_rect(x, top - 1, 1, 1, SNOW);
            cv_rect(x, top, 1, ANIM_H - top, RGB(0xF0, 0xDC, 0xA0));
            break;
        default:                               /* the pavement */
            cv_rect(x, 62, 1, ANIM_H - 62, RGB(0x3A, 0x3C, 0x48));
            if ((ux & 15) == 0)
                cv_rect(x, 62, 1, ANIM_H - 62, RGB(0x2A, 0x2C, 0x36));
            break;
        }
    }
    if (!hc) {                                 /* the near layer's things, a cell of 64 px */
        int32_t c0 = (int32_t)(sn / 64.0f) - 1, c;
        const uint16_t TRUNK = RGB(0x7A, 0x50, 0x2E);
        for (c = c0; c <= c0 + 5; c++) {
            uint32_t h = rd_hash(c * 7 + 3);
            float ox = (float)c * 64.0f + (float)(h % 40u), px = ox - sn, sw = 1.5f * fm_sinf(anim_beats * 1.5707963f);
            if ((h & 0x300u) == 0u)
                continue;                      /* a quarter of the cells empty */
            switch (biome_at(ox, lenn)) {
            case BI_TAIGA:                     /* a fir, snow on its tiers */
                rd_stroke(px, 64.0f, px, 58.0f, 2.0f, TRUNK);
                for (k = 0; k < 3; k++) {
                    float ty = 34.0f + (float)k * 7.0f, hw = 4.0f + (float)k * 2.5f;
                    int32_t yy;
                    for (yy = 0; yy < 10; yy++)
                        cv_rect((int32_t)(px - hw * (float)yy / 10.0f), (int32_t)ty + yy, (int32_t)(2.0f * hw * (float)yy / 10.0f) + 1, 1,
                                yy < 2 ? SNOW : RGB(0x1E, 0x5A, 0x3E));
                }
                break;
            case BI_TUNDRA:                    /* a boulder with a cap of snow */
                rd_disc(px, 61.0f, 4.0f, RGB(0x6A, 0x70, 0x7A));
                rd_disc(px - 0.5f, 58.5f, 2.5f, SNOW);
                break;
            case BI_FOREST: {                  /* a broadleaf in autumn */
                static const uint16_t AUT[3] = {RGB(0xE0, 0x6A, 0x1E), RGB(0xC8, 0x34, 0x22), RGB(0xF0, 0xB0, 0x2A)};
                rd_stroke(px, 63.0f, px, 46.0f, 2.6f, TRUNK);
                rd_disc(px, 42.0f, 8.0f, AUT[h % 3u]);
                rd_disc(px - 5.0f, 46.0f, 5.0f, AUT[(h + 1u) % 3u]);
                rd_disc(px + 5.0f, 45.0f, 5.5f, AUT[h % 3u]);
                break;
            }
            case BI_PRAIRIE:                   /* a windmill of the old farms, its sails turning to the beat */
                if ((h & 0xC00u) == 0u) {
                    float a = anim_beats * 1.5707963f;
                    rd_stroke(px, 63.0f, px, 40.0f, 2.0f, RGB(0x8A, 0x8C, 0x94));
                    for (k = 0; k < 4; k++, a += 1.5707963f)
                        rd_stroke(px, 40.0f, px + 9.0f * fm_cosf(a), 40.0f + 9.0f * fm_sinf(a), 1.4f, RGB(0xD8, 0xDA, 0xE0));
                }
                break;
            case BI_MEDIT:                     /* a cypress, or an olive tree */
                if (h & 0x400u) {
                    rd_stroke(px, 62.0f, px, 36.0f, 5.0f, RGB(0x24, 0x4E, 0x2A));
                } else {
                    rd_stroke(px, 63.0f, px + 1.0f, 52.0f, 2.2f, TRUNK);
                    rd_disc(px, 49.0f, 5.5f, RGB(0x8A, 0xA0, 0x6A));
                    rd_disc(px + 4.0f, 51.0f, 4.0f, RGB(0x7A, 0x90, 0x5A));
                }
                break;
            case BI_DESERT:                    /* a cactus */
                rd_stroke(px, 64.0f, px, 46.0f, 4.0f, RGB(0x2E, 0x8A, 0x3C));
                rd_stroke(px - 5.0f, 52.0f, px - 5.0f, 47.0f, 3.0f, RGB(0x2E, 0x8A, 0x3C));
                rd_stroke(px - 5.0f, 54.0f, px, 54.0f, 3.0f, RGB(0x2E, 0x8A, 0x3C));
                rd_stroke(px + 5.0f, 50.0f, px + 5.0f, 45.0f, 3.0f, RGB(0x2E, 0x8A, 0x3C));
                rd_stroke(px + 5.0f, 51.0f, px, 51.0f, 3.0f, RGB(0x2E, 0x8A, 0x3C));
                break;
            case BI_SAVANNA:                   /* an acacia: a forked trunk, a flat crown */
                rd_stroke(px, 63.0f, px - 1.0f, 48.0f, 2.4f, RGB(0x4A, 0x34, 0x22));
                rd_stroke(px - 1.0f, 50.0f, px - 7.0f, 42.0f, 1.6f, RGB(0x4A, 0x34, 0x22));
                rd_stroke(px - 1.0f, 49.0f, px + 6.0f, 42.0f, 1.6f, RGB(0x4A, 0x34, 0x22));
                rd_stroke(px - 14.0f, 40.0f, px + 13.0f, 40.0f, 5.0f, RGB(0x4E, 0x6A, 0x2A));
                break;
            case BI_JUNGLE: {                  /* a giant fern, its fronds swaying */
                for (k = 0; k < 5; k++) {
                    float a = 3.5f + (float)k * 0.6f + sw * 0.05f;
                    rd_stroke(px, 60.0f, px + 14.0f * fm_cosf(a), 52.0f + 10.0f * fm_sinf(a), 3.0f, RGB(0x3A, 0xA8, 0x44));
                }
                break;
            }
            case BI_RIVER:                     /* reeds at the water's edge */
                for (k = 0; k < 4; k++) {
                    float rx0 = px + (float)k * 3.0f;
                    rd_stroke(rx0, 67.0f, rx0 + sw * 0.6f, 50.0f + (float)(k & 1) * 4.0f, 1.0f, RGB(0x5A, 0x8A, 0x3A));
                    if (k & 1)
                        rd_stroke(rx0 + sw * 0.6f, 50.0f, rx0 + sw * 0.6f, 55.0f, 2.2f, RGB(0x6A, 0x44, 0x24));
                }
                break;
            case BI_BEACH: {                   /* a palm, its fronds swaying to the beat */
                float tx = px + 6.0f + sw, ty = 30.0f;
                rd_stroke(px, 64.0f, px + 3.0f, 46.0f, 3.0f, RGB(0x8A, 0x5A, 0x32));
                rd_stroke(px + 3.0f, 46.0f, tx, ty, 2.6f, RGB(0x8A, 0x5A, 0x32));
                for (k = 0; k < 5; k++) {
                    float a = 3.4f + (float)k * 0.75f;
                    rd_stroke(tx, ty, tx + 13.0f * fm_cosf(a), ty + 4.0f + 9.0f * fm_sinf(a) * 0.6f + 6.0f, 2.2f, RGB(0x2E, 0xA0, 0x44));
                }
                break;
            }
            case BI_CITY:                      /* a street lamp, its glow */
                rd_stroke(px, 63.0f, px, 40.0f, 1.6f, RGB(0x5A, 0x5C, 0x6A));
                rd_stroke(px, 40.0f, px + 5.0f, 40.0f, 1.6f, RGB(0x5A, 0x5C, 0x6A));
                rd_disc(px + 5.0f, 42.0f, 4.0f, RGB(0x6A, 0x50, 0x6A));
                rd_disc(px + 5.0f, 42.0f, 2.0f, RGB(0xFF, 0xE8, 0x9A));
                break;
            default:
                break;
            }
        }
    }
    cv_rect(0, (int32_t)GY, 240, ANIM_H - (int32_t)GY, ROAD);   /* the road */
    if (hc)
        cv_rect(0, (int32_t)GY, 240, 1, C_WHITE);
    {                                          /* its dashes are the pattern: a step each 8 px (the road's 32 px a beat),
                                                * the one playing under the bike, the next ones coming from the right.
                                                * A note grey, a rest a dark dash, an accent yellow, a slide cyan
                                                * reaching to the next note; a tie joins the note before */
        const acid_grid_t *g = &sq.grid;
        const uint16_t REST = TC(RGB(0x34, 0x37, 0x3E), RGB(0x50, 0x50, 0x50)), CYAN = C_CYAN;
        int32_t len = seq_len(), first;
        float phase = sq.running && sq.period > 0.0f ? clamp01(sq.step_time / sq.period) : 0.0f,
              x0 = bike_x - 4.0f - phase * 8.0f;  /* where the step playing begins */
        first = -(int32_t)((x0 + 8.0f) / 8.0f) - 1;
        for (k = first; x0 + (float)k * 8.0f < 240.0f; k++) {
            int32_t i = (((int32_t)sq.step + k) % len + len) % len, nx = (i + 1) % len, dx = (int32_t)(x0 + (float)k * 8.0f), w = 6;
            uint16_t c = REST;
            if (g->gate[i]) {
                c = g->accent[i] && !g->tie[i] ? YEL : C_GRAY;
                if (g->tie[i])
                    dx -= 2, w = 8;            /* no gap: held from the note before */
                if (g->slide[i] && !g->tie[i] && g->gate[nx] && !g->tie[nx]) {
                    cv_rect(dx, (int32_t)GY + 4, 8, 2, CYAN);   /* the slide, on to the next note */
                    continue;
                }
            }
            cv_rect(dx, (int32_t)GY + 4, w, 2, c);
        }
    }
    {                                          /* the bike and its rider */
        const uint16_t SKIN = TC(RGB(0xF4, 0xF0, 0xE8), C_WHITE), SHIRT = YEL;
        const float R1 = 11.0f, BX1 = bike_x;
        float rx = BX1 - 18.0f, fx = BX1 + 18.0f, wy = GY - R1, cx = BX1, cy = GY - 9.0f, sx = BX1 - 6.0f, sy = GY - 28.0f,
              hx = BX1 + 11.0f, hy = GY - 27.0f, wh = s / R1;
        float p1x = cx + 5.0f * fm_cosf(crank), p1y = cy + 5.0f * fm_sinf(crank), p2x = cx - 5.0f * fm_cosf(crank),
              p2y = cy - 5.0f * fm_sinf(crank);
        float bob = 0.6f * fm_sinf(crank * 2.0f), hipx = sx, hipy = sy - 3.0f + bob, shx = BX1 + 3.0f, shy = GY - 46.0f + bob;
        rd_leg_thin(hipx, hipy, p2x, p2y, 12.0f, 3.0f, TC(RGB(0xB4, 0xB0, 0xA8), RGB(0xA0, 0xA0, 0xA0)));   /* the far leg, in shade */
        for (k = 0; k < 2; k++) {              /* the wheels: tyre and three turning spokes */
            float wx = k ? fx : rx;
            int j;
            rd_ring(wx, wy, R1 - 1.0f, 2.2f, BIKE);
            for (j = 0; j < 3; j++) {
                float a = wh + (float)j * 1.04719755f;
                rd_stroke(wx - (R1 - 2.0f) * fm_cosf(a), wy - (R1 - 2.0f) * fm_sinf(a), wx + (R1 - 2.0f) * fm_cosf(a),
                          wy + (R1 - 2.0f) * fm_sinf(a), 0.8f, BIKE);
            }
        }
        rd_stroke(rx, wy, cx, cy, 1.6f, BIKE);    /* the frame */
        rd_stroke(cx, cy, sx, sy, 1.6f, BIKE);
        rd_stroke(sx, sy, rx, wy, 1.6f, BIKE);
        rd_stroke(sx, sy, hx, hy + 2.0f, 1.6f, BIKE);
        rd_stroke(hx, hy + 2.0f, cx, cy, 1.6f, BIKE);
        rd_stroke(hx, hy, fx, wy, 1.6f, BIKE);
        rd_stroke(sx - 3.0f, sy, sx + 3.0f, sy, 1.8f, BIKE);   /* saddle, bar */
        rd_stroke(hx, hy, hx + 3.0f, hy - 2.0f, 1.8f, BIKE);
        rd_stroke(p1x, p1y, p2x, p2y, 1.2f, BIKE);   /* the cranks */
        for (k = 0; k < 6; k++)                /* the body: a yellow shirt */
            rd_stroke(hipx - 2.5f + (float)k, hipy, shx - 2.5f + (float)k, shy, 1.2f, SHIRT);
        rd_stroke(shx, shy + 1.0f, hx + 2.0f, hy - 1.0f, 2.2f, SKIN);   /* the arm */
        rd_disc(shx + 2.0f, shy - 7.5f, 5.6f, SKIN);   /* the head, a smile looking ahead */
        rd_disc(shx + 4.3f, shy - 10.0f, 0.9f, INK);
        for (k = 0; k < 5; k++) {              /* the smile: a curve up to the cheek */
            float a0 = 0.2f + (float)k * 0.36f, a1 = a0 + 0.36f;
            rd_stroke(shx + 3.6f + 2.8f * fm_cosf(a0), shy - 7.6f + 2.8f * fm_sinf(a0), shx + 3.6f + 2.8f * fm_cosf(a1),
                      shy - 7.6f + 2.8f * fm_sinf(a1), 1.1f, INK);
        }
        rd_leg_thin(hipx, hipy, p1x, p1y, 12.0f, 3.0f, SKIN);   /* the near leg */
    }
    if (!with_oct) {
        cv_blit(0, (uint32_t)at_y);
        return;
    }
    t[0] = 0;                                  /* the octave (and LOCK) on the road */
    if (set.locked & SET_EUCLID)
        text_cat(t, "EUCLID  ");
    if (sq_xpose) {                            /* the SMK-37's transpose */
        char x[8];
        x[0] = 'T';
        x[1] = sq_xpose < 0 ? '-' : '+';
        int_text(sq_xpose < 0 ? -sq_xpose : sq_xpose, x + 2);
        text_cat(t, x);
        text_cat(t, "  ");
    }
    text_cat(t, set.locked & SET_LOCK ? "LOCK  OCT " : "OCT ");
    {
        char o[4];
        o[0] = set.octave < 0 ? '-' : '+';
        o[1] = (char)('0' + (set.octave < 0 ? -set.octave : set.octave));
        o[2] = 0;
        text_cat(t, o);
    }
    cv_rect(228 - text_w(&FONT_T, t), (int32_t)GY, text_w(&FONT_T, t) + 12, ANIM_H - (int32_t)GY, ROAD);
    cv_text(234 - text_w(&FONT_T, t), (int32_t)GY - 1, &FONT_T, t, C_HI);
#if PLAT_SMK37
    t[0] = 0;                                  /* and SWING, on the other side */
    text_cat(t, "SWING ");
    swing_text(t + 6);
    cv_rect(0, (int32_t)GY, text_w(&FONT_T, t) + 12, ANIM_H - (int32_t)GY, ROAD);
    cv_text(6, (int32_t)GY - 1, &FONT_T, t, swing_get() ? AK_AMBER : C_HI);
#endif
    cv_blit(0, (uint32_t)at_y);
}
/* the LFOs' pages: the LFO in place of the ride. A window of one bar, or of its whole cycle if it is longer */
#define LFO_MID 40.0f                          /* the band's middle line, and the way from it at DEPTH 100 % */
#define LFO_AMP 32.0f
static float lfo_y(int l, uint32_t n, float at)
{
    return LFO_MID - lfo_when(l, n, at, lfo_get(l, LFO_WAVE), lfo_get(l, LFO_RATE)) * LFO_AMP * (float)lfo_get(l, LFO_DEPTH) / (float)(LFO_DEPTHS - 1);
}
static void draw_lfo_wave(int l, int32_t n0, uint32_t w, float off, uint16_t c, int fill)
{
    float k = (float)w / 240.0f, y0 = 0.0f, y1;
    int32_t x, y, any = 0;
    for (x = 0; x <= 240; x++) {
        float t = (float)x * k + off, lo, hi;
        int32_t i = (int32_t)t;
        if (n0 + i < 0)                        /* (before PLAY) */
            continue;
        y1 = lfo_y(l, (uint32_t)(n0 + i), t - (float)i);
        if (any) {
            lo = fm_minf(y0, y1) - (fill ? 1.2f : 0.7f);
            hi = fm_maxf(y0, y1) + (fill ? 1.2f : 0.7f);
            if (fill)
                for (y = (int32_t)fm_minf(lo, LFO_MID); y < (int32_t)fm_maxf(hi, LFO_MID); y++) {
                    float d = (float)y - LFO_MID;
                    px_blend(x - 1, y, c, 24u + (uint32_t)((d < 0.0f ? -d : d) * 2.6f));
                }
            for (y = (int32_t)lo; y <= (int32_t)hi; y++)
                px_blend(x - 1, y, c, (uint32_t)(clamp01(fm_minf((float)y + 1.0f, hi) - fm_maxf((float)y, lo)) * 255.0f));
        }
        y0 = y1;
        any = 1;
    }
}
static void draw_lfo(void)
{
    int l = set.page - PG_LFO, o = 1 - l;
    uint32_t n = lfo_n, len = 128u >> lfo_get(l, LFO_RATE), w = len < 16u ? 16u : len, i, beat = w > 32u ? 16u : 4u;
    float at = lfo_at, off = 0.0f, x = ((float)(n % w) + at) * 240.0f / (float)w, y;
    int32_t n0 = (int32_t)(n - n % w);
    if (len > 1u) {                            /* it goes by, now in the middle; at 1/16, too fast for the screen's frames, it
                                                * stands and the dot goes along it */
        n0 = (int32_t)n - (int32_t)(w / 2u);
        off = at;
        x = 120.0f;
    }
    cv_begin(240, ANIM_H, TC(RGB(0x08, 0x0B, 0x12), C_BLACK));
    for (i = 0; i <= w; i += 1u) {
        uint32_t q = (uint32_t)(n0 + (int32_t)i + 1024);
        float gx = ((float)i - off) * 240.0f / (float)w;
        if (q % beat == 0u && gx >= 0.0f && gx < 240.0f)
            cv_rect((int32_t)gx, 0, 1, ANIM_H, q % (4u * beat) ? TC(RGB(0x16, 0x1C, 0x28), RGB(0x48, 0x48, 0x48)) : TC(RGB(0x2C, 0x36, 0x48), HC_LINE));
    }
    for (i = 0; i < 240u; i += 6u)
        cv_rect((int32_t)i, (int32_t)LFO_MID, 3, 1, TC(RGB(0x2C, 0x36, 0x48), HC_LINE));
    if (lfo_get(o, LFO_DEPTH))
        draw_lfo_wave(o, n0, w, off, C_DIM, 0);
    draw_lfo_wave(l, n0, w, off, C_LOGO, 1);   /* (at DEPTH 0 a flat line: it grows with it) */
    y = lfo_y(l, n, at);
    for (i = 0; i < ANIM_H; i++)
        px_blend((int32_t)x, (int32_t)i, C_HI, 60u);
    draw_dot(x, y, 6.0f, TC(RGB(0x08, 0x0B, 0x12), C_BLACK));
    draw_dot(x, y, 4.2f, RGB(0xFF, 0xFF, 0xFF));
    cv_rect(0, 0, 240, 1, TC(RGB(0x2C, 0x36, 0x48), HC_LINE));
    cv_rect(0, ANIM_H - 1, 240, 1, TC(RGB(0x2C, 0x36, 0x48), HC_LINE));
    cv_blit(0, ANIM_Y);
}
/* a note, 13 wide: an accent taller, a slide pointed at its right. In CONTRAST white and the accent in colour; else as the pads */
#define NOTES_ON (hc || opt.v[OP_SCENE])       /* the band's notes so, not in columns */
static void hc_note(int32_t x, int32_t y, int accent, int slide)
{
    int32_t j, h = accent ? 7 : 4;
    uint16_t c = hc ? (accent ? hc_col : C_WHITE) : accent ? AK_AMBER : slide ? C_CYAN : C_LOGO;
    for (j = -h; j <= h; j++)
        cv_rect(x, y + j, slide ? 13 - (j < 0 ? -j : j) * 10 / h : 13, 1, c);
}
static void hc_play(int32_t x, int32_t y0, int32_t y1)   /* the step playing: a frame round its column */
{
    cv_rect(x - 1, y0, 15, 3, C_WHITE);
    cv_rect(x - 1, y0, 1, y1 - y0, C_WHITE);
    cv_rect(x + 13, y0, 1, y1 - y0, C_WHITE);
}
#if PLAT_SMK37
static int band_steps(void) { return opt.v[OP_SCENE] && set.page < PG_LFO; }
#define BAND_TUR 0
#define BAND_LOCKS 0
static int band_held(int i, int st) { return (smk.held >> i & 1u) && smk.pad_step[i] == st; }
#else
#define BAND_TUR (set.page == PG_TUR)
#define BAND_LOCKS stp_on()
static int band_held(int i, int st) { return (stp.held >> i & 1u) && stp.step[i] == st; }
/* the FM-1's band of steps: TURING's page, and with the step locks every page but the LFOs' (EUCLID's has its ring). The page of sixteen, each
 * note as high as it sounds over its column: blue, accented amber, sliding cyan, a tie a thin line on, a rest a dot. What
 * TURING has just changed lights up white and goes back; the one playing has a light behind; the steps held are violet,
 * and a violet dot at the foot is a step with locks. With NOTES (TURING's page), the loop's notes instead */
static int band_steps(void) { return set.page == PG_TUR || set.page == PG_EUC || ((opt.v[OP_SCENE] || stp_on()) && set.page < PG_LFO); }
#endif
static int32_t band_y(int semi)
{
    int32_t y = 43 - semi * 5 / 4;
    return y < 12 ? 12 : y > 70 ? 70 : y;
}
static void draw_steps(void)
{
    const uint16_t OFF = TC(RGB(0x33, 0x41, 0x55), RGB(0xC8, 0xC8, 0xC8)), LINE = TC(RGB(0x1E, 0x29, 0x37), HC_LINE), CYAN = C_CYAN, VIOLET = C_LOCK;
    const acid_grid_t *g = &sq.grid;
    int32_t i, k, x, y, j, n = seq_len(), base = view_base(), play = sq.running ? sq.step : -1;
    int32_t loop = !BAND_TUR || tur[TUR_NOTES] == TUR_ALL ? 0 : tur[TUR_NOTES];
    int8_t deg[TUR_MAX], oct[TUR_MAX];
    uint32_t now = plat_ms();
    char t[8], a[4];
    if (loop && !tur_has)                      /* (not started: as it will) */
        tur_first(deg, oct);
    else
        for (i = 0; i < TUR_MAX; i++) {
            deg[i] = tur_deg[i];
            oct[i] = tur_oct[i];
        }
    for (i = 0; i < ACID_MAX_STEPS; i++)       /* (those that lit up, on view or not) */
        if (tur_new[i] && (uint16_t)((uint16_t)now - tur_new[i] - 500u) < 60000u)
            tur_new[i] = 0;
    cv_begin(240, ANIM_H, C_BLACK);
    for (i = -1; i < 3; i++)                   /* the octaves */
        for (k = 0; k < 240; k += 6)
            px_blend(k, band_y(12 * i), LINE, 255u);
    if (!loop)
        for (i = 4; i < 16; i += 4)            /* the beats */
            cv_rect(i * 15 - 1, 74, 1, 6, OFF);
    for (i = 0; i < (loop ? loop : 16); i++) {
        int32_t st = loop ? i : base + i;
        uint32_t age = (uint16_t)((uint16_t)now - tur_new[st]);
        int held = !loop && band_held((int)i, (int)st), semi;
        uint16_t c;
        x = (loop ? 120 - 15 * loop / 2 : 0) + i * 15 + 1;
        if (!loop && st >= n)
            break;
        if (loop ? play >= 0 && tur_has && i == (tur_at + loop - 1) % loop : st == play)
            for (y = 10; y < 74 && !NOTES_ON; y++)
                for (k = 0; k < 13; k++)
                    px_blend(x + k, y, C_WHITE, 40u);
        if (NOTES_ON && (loop ? play >= 0 && tur_has && i == (tur_at + loop - 1) % loop : st == play))
            hc_play(x, 10, 74);
        if (held)
            cv_rect(x, 77, 13, 3, VIOLET);
        else if (!loop && step_locked(st))
            draw_dot((float)x + 6.5f, 76.5f, NOTES_ON ? 3.0f : 1.8f, VIOLET);
        if (!loop && !g->gate[st]) {
            draw_dot((float)x + 6.5f, (float)band_y(0), NOTES_ON ? 2.4f : 1.6f, held ? VIOLET : OFF);
            continue;
        }
        semi = loop ? acid_semi_of(deg[i], oct[i], set.scale) : acid_semi_of(g->deg[st], g->oct[st], set.scale);
        y = band_y(semi);
        if (!loop && g->tie[st]) {             /* held: a thin line on from its note */
            for (k = -2; k < 13; k++)
                px_blend(x + k, y, held ? VIOLET : TC(C_LOGO, C_WHITE), NOTES_ON ? 255u : 160u);
            if (NOTES_ON)
                cv_rect(x - 2, y + 1, 15, 1, C_WHITE);
            continue;
        }
        if (NOTES_ON) {
            hc_note(x, y, !loop && g->accent[st], !loop && g->slide[st]);
            continue;
        }
        c = held ? VIOLET : loop ? C_LOGO : g->slide[st] ? CYAN : g->accent[st] ? AK_AMBER : C_LOGO;
        for (k = 0; k < 13; k++) {
            for (j = y + 3; j < 74; j++)       /* the column under it */
                px_blend(x + k, j, c, 44u);
            for (j = -3; j < 4; j++) {
                px_blend(x + k, y + j, c, 255u);
                if (tur_new[st] && age < 500u)
                    px_blend(x + k, y + j, C_WHITE, 255u - age * 255u / 500u);
            }
        }
    }
    if (!loop && loop_on() && loop_a >= base && loop_a < base + 16) {   /* the loop: a line under its steps, and the rest darker */
        for (y = 10; y < 79; y++)
            for (x = 0; x < 240; x++)
                if (x < (loop_a - base) * 15 || x >= (loop_last() - base + 1) * 15)
                    px_blend(x, y, C_BLACK, 150u);
        cv_rect((loop_a - base) * 15, 75, (loop_last() - loop_a + 1) * 15 - 1, 1, CYAN);
    }
    t[0] = 0;                                  /* which sixteen, where there are more */
    if (!loop && n > 16) {
        int_text(base + 1, t);
        text_cat(t, "-");
        int_text(base + 16, a);
        text_cat(t, a);
    }
    cv_text(236 - text_w(&FONT_T, t), 0, &FONT_T, t, C_GRAY);
    cv_text(4, 0, &FONT_T, !BAND_TUR ? (BAND_LOCKS ? "STEP LOCKS" : "") : tur[TUR_LOCK] >= 100 ? "LOCKED" : "CHANGING", BAND_TUR && tur[TUR_LOCK] < 100 ? AK_AMBER : C_GRAY);
    cv_blit(0, ANIM_Y);
}
#if !PLAT_SMK37
static void draw_euclid(void);
static uint32_t ring_sig;                      /* what the ring on the screen was drawn from */
static uint32_t ring_now(void)
{
    return (grid_version & 255u) << 24 | (uint32_t)sq.step << 18 | (uint32_t)seq_len() << 11 | (uint32_t)(sq.running != 0) << 10 | (uint32_t)stp.on << 8 | ui.cursor;
}
#endif
static void draw_band(void)
{
#if !PLAT_SMK37
    if (set.page == PG_EUC) {                  /* the ring: only as something of it changes */
        if (ring_sig != ring_now())
            draw_euclid();
        return;
    }
#endif
    if (band_steps()) {
        draw_steps();
        return;
    }
    if (set.page >= PG_LFO) {
        draw_lfo();
        return;
    }
    draw_ride_at(ANIM_Y, 112.0f, 1);
}
/* the band on a computer (SysEx 44 to 46, tools/banda): of a mirrored screen (fm1-base's device/mirror.c) this band is
 * nearly all the bytes, more than USB carries at its pace, and the dials wait behind it. A viewer that has this drawing
 * asks for what it is drawn from instead: then the band's pixels stay here, and everything else is mirrored as ever */
static void band_ask(int on);
static struct {
    uint8_t on, flags;                         /* a viewer draws it; what it was last told: 1 on view, 2 running */
    uint32_t heard, session, at, fix_at;       /* its last request; when it was last told each */
    uint8_t fix[BAND_FIX];
} band;
static void draw_ride(void)
{
#if FM1B_MIRROR
    if (band.on && mirror_on && !band_steps() && !hc) {
        uint8_t was = mirror_on;
        uint32_t y;
        mirror_on = 0;
        draw_band();
        mirror_on = was;
        for (y = ANIM_Y; y < ANIM_Y + ANIM_H; y++)
            mr_set(mr.dirty, y, 0);            /* (not waited for: another screen there is sent whole, never "known") */
        return;
    }
#endif
    draw_band();
}

/* the intro, after the splash: the rider comes in from the left while the four biomes rush past, slowing to a stop
 * in the mountains (a whole round: the ride then starts where it ends), and the name appears. Any key skips it */
#define INTRO_RIDE_MS 2600u                    /* the biomes rush past, slowing to a stop */
#define INTRO_SHRINK_AT 3000u                  /* then sky and ground draw back into the band */
#define INTRO_END_MS 3500u
static uint32_t intro_t0;
static uint8_t intro_on;
#if PLAT_SMK37
#define EDIT_NAME (rec_on() ? "REC" : "EDIT")
#else
#define EDIT_NAME (stp.on == STP_SEQ ? "STEP SEQ" : stp.on == STP_LOCK ? "LOCKS" : "EDIT")
#endif
static void draw_header(void);
static void draw_lower(void);
static float ease3(float p) { float q = 1.0f - clamp01(p); return 1.0f - q * q * q; }
/* the intro, over the whole screen: the band where the ride stays after (ANIM_Y), the sky going on above it and a
 * foreground below the road (its biome's ground, faster than the road), the name on it. At the end sky and ground
 * draw back into the band and the screen is the ride's; any key skips it */
static void draw_intro(uint32_t ms)
{
    /* the foreground's ground in each biome */
    static const uint16_t GROUND[NBIOMES] = {RGB(0x2E, 0xB0, 0x4E), RGB(0xEC, 0xF2, 0xFA), RGB(0xEC, 0xF2, 0xFA), RGB(0x6A, 0x5A, 0x2E),
                                             RGB(0x6C, 0xB0, 0x40), RGB(0xC8, 0xA8, 0x6C), RGB(0xE8, 0xB8, 0x72), RGB(0xD8, 0xA8, 0x48),
                                             RGB(0x2A, 0x84, 0x36), RGB(0x4A, 0xA0, 0x40), RGB(0xF0, 0xDC, 0xA0), RGB(0x3A, 0x3C, 0x48)};
    const int32_t TOP = ANIM_Y, BOT = 240 - (ANIM_Y + ANIM_H);
    float e = ease3((float)ms / (float)INTRO_RIDE_MS), eb = ease3((float)ms / (float)(INTRO_RIDE_MS * 7u / 10u)),
          c = ease3(((float)ms - (float)INTRO_SHRINK_AT) / (float)(INTRO_END_MS - INTRO_SHRINK_AT)),
          k = clamp01(((float)ms - 1300.0f) / 700.0f) * (1.0f - clamp01(((float)ms - (float)INTRO_SHRINK_AT) / 150.0f)),
          sg = e * BIOME_ROUND * 32.0f * 1.5f;   /* the foreground's scroll */
    int32_t x, y, top_h = (int32_t)((float)TOP * (1.0f - c) + 0.5f), bot_h = (int32_t)((float)BOT * (1.0f - c) + 0.5f), w;
    anim_beats = e * BIOME_ROUND;              /* one round of the biomes, ending where the ride starts */
    draw_ride_at(ANIM_Y, -30.0f + 142.0f * eb, 0);
    cv_begin(240, (uint32_t)TOP, C_BLACK);     /* the sky above, drawing back down into the band, the header under it */
    if (ms >= INTRO_SHRINK_AT)
        draw_header();
    for (x = 0; x < 240; x++)
        cv_rect(x, TOP - top_h, 1, top_h, mix565(ride_sl, ride_sr, ((float)x - 95.0f) / 50.0f));
    cv_blit(0, 0);
    cv_begin(240, (uint32_t)BOT, C_BLACK);     /* the ground below, drawing back up under the road: the dials under it */
    if (ms >= INTRO_SHRINK_AT)
        draw_lower();
    for (x = 0; x < 240; x++) {
        float u = (float)x + sg;
        int32_t ux = (int32_t)u;
        uint16_t g = TC(GROUND[biome_at(u, BIOME_LEN * 7.5f)], C_BLACK);
        cv_rect(x, 0, 1, bot_h, g);
        if (hc) {                              /* (CONTRAST: dashes going by, clear of the name) */
            uint32_t h = rd_hash(ux / 10);
            if ((h & 3u) == 0u && ux % 10 < 7 && (y = (h & 8u ? 6 : 96) + (int32_t)(h >> 4 & 15u)) < bot_h)
                cv_rect(x, y, 1, 2, HC_LINE);
        } else if ((rd_hash(ux / 2) & 7u) == 0u)       /* tufts and stones going by */
            for (y = 4 + (int32_t)(rd_hash(ux) & 7u); y < bot_h; y += 11)
                cv_rect(x, y, 1, 2, mix565(g, RGB(0x10, 0x10, 0x14), 0.25f));
    }
    if (k > 0.0f) {                            /* the name, a shadow under it to read on any ground */
        uint16_t gc = TC(GROUND[biome_at(120.0f + sg, BIOME_LEN * 7.5f)], C_BLACK);   /* (faded in from the ground under it) */
        w = text_w(&FONT_L, APP_NAME);
        cv_text((240 - w) / 2 + 2, 30, &FONT_L, APP_NAME, mix565(gc, RGB(0x10, 0x10, 0x14), k));
        cv_text((240 - w) / 2, 28, &FONT_L, APP_NAME, mix565(gc, C_WHITE, k));
        w = text_w(&FONT_B, "ANIMATEK");
        cv_text((240 - w) / 2 + 1, 71, &FONT_B, "ANIMATEK", mix565(gc, RGB(0x10, 0x10, 0x14), k));
        cv_text((240 - w) / 2, 70, &FONT_B, "ANIMATEK", mix565(gc, C_LOGO, k));
    }
    cv_blit(0, ANIM_Y + ANIM_H);
}

/* the header, into the canvas begun (240 x 32): the name or what is going on, the battery */
/* where one is, always beside the battery: the screen's name in black on the theme's colour. Its left edge back */
static const char *place_name(void)
{
    static const char *const PAGE[NPAGES] = {"VCF", "VOICE", "PATTERN", "SEQ", "DELAY", "CHORUS", "DRIVE", "REVERB", "LOW CUT",
#if PLAT_SMK37
                                             "LFO 1", "LFO 2"
#else
                                             "LFO 1", "LFO 2", "TURING", "EUCLID"
#endif
    };
    return ui.opts ? "OPTIONS" : ui.save ? "SAVE" : ui.list ? "PRESETS" : EDITING ? EDIT_NAME : ui.view == VIEW_EUCLID ? "EUCLID"
         : ui.view == VIEW_PATT ? "PATTERNS" : ui.view == VIEW_TURING ? "TURING"
#if !PLAT_SMK37
         : ui.view == VIEW_SCALE ? "SCALES"
#else
         : ui.view == VIEW_SCALE && !smk.live ? "SCALES"
         : ui.view && smk.live ? "LIVE REC"
#endif
         : ui.view ? "SEQUENCER" : PAGE[set.page];
}
static int32_t draw_place(int32_t right, const char *name)
{
    int32_t w = text_w(&FONT_XS, name) + 10;
    uint16_t c = C_LOGO;
#if PLAT_SMK37
    if (smk.live)                              /* LIVE REC, wherever one is: red, blinking */
        c = plat_ms() % 500u < 250u ? TC(RGB(0xFF, 0x40, 0x40), C_WHITE) : TC(RGB(0x80, 0x20, 0x20), hc_col);
#endif
    cv_rect(right - w, 7, w, 18, c);
    cv_text(right - w + 5, 8, &FONT_XS, name, C_BLACK);
    return right - w - 6;
}
static void draw_header(void)
{
    char t[24];
    int32_t right, room;
    uint32_t now = plat_ms();
    const char *place = place_name();
    right = draw_battery(plat_battery());
    room = right - text_w(&FONT_XS, place) - 16;   /* what is left of its box */
    if (now < ui.msg_until && !ui.save) {      /* a message: smaller if it has to be, and over the place only if it does not fit */
        const felucca_font_t *f = 18 + text_w(&FONT_B, ui.msg[0]) + text_w(&FONT_B, ui.msg[1]) <= room ? &FONT_B : &FONT_XS;
        int fits = 18 + text_w(f, ui.msg[0]) + text_w(f, ui.msg[1]) <= room;
        int32_t x, y;
        if (fits)
            draw_place(right, place);
        else
            f = &FONT_B;
        y = f == &FONT_B ? 6 : 8;
        x = cv_text(10, y, f, ui.msg[0], C_WHITE);
        cv_text(x + 8, y, f, ui.msg[1], C_HI);
    } else {
        int32_t x = 2;
        right = draw_place(right, place);
        if (EDITING) {                         /* the step under the cursor: number, note, accent, slide */
            const acid_grid_t *gg = &sq.grid;
            int st = ui.cursor;
            t[0] = 0;
            text_cat(t, "STEP ");
            {
                char nn[4];
                int_text(st + 1, nn);
                text_cat(t, nn);
                if (seq_len() > 16) {          /* the page, as the SEQ module's 1:4 .. 4:4 */
                    text_cat(t, "  ");
                    int_text(st / 16 + 1, nn);
                    text_cat(t, nn);
                    text_cat(t, ":");
                    int_text((seq_len() + 15) / 16, nn);
                    text_cat(t, nn);
                }
            }
            x = cv_text(x + 8, 8, &FONT_XS, t, C_GRAY);
            t[0] = 0;
            if (gg->gate[st]) {
                note_name(36 + 12 * (set.octave + 1) + set.root + sq_xpose + acid_semi_of(gg->deg[st], gg->oct[st], set.scale), t);
                if (gg->tie[st])
                    text_cat(t, " TIE");
                if (gg->accent[st])
                    text_cat(t, " ACC");
                if (gg->slide[st])
                    text_cat(t, " SLD");
            } else
                text_cat(t, "REST");
            cv_text(right - text_w(&FONT_XS, t), 8, &FONT_XS, t, C_HI);
        } else {                               /* the pattern there is, and PLAY (on the SEQ screens, RATE) */
            const char *name = cur_preset >= 0 ? pre_at(cur_preset)->name : APP_NAME;
            const char *say = pend_preset >= 0 || pend_gen ? "NEXT" : sq.running ? "PLAY" : "";
            uint16_t c = pend_preset >= 0 || pend_gen ? AK_AMBER : C_HI;
            int32_t w = text_w(&FONT_XS, "NEXT");
            const felucca_font_t *f;
            if (ui.view == VIEW_PATT && !ui.opts && !ui.save && !ui.list && patt_saving())
                name = PLAT_SMK37 ? "SAVE TO PAD" : "SAVE TO KEY";
#if PLAT_SMK37
            else if (ui.view && ui.view != VIEW_PATT && ui.view != VIEW_SCALE && !ui.opts && !ui.save && !ui.list && !pend_gen && pend_preset < 0) {
                say = RATE_NAME[rate_get()];
                c = rate_get() == RATE_16 ? C_GRAY : AK_AMBER;
                w = text_w(&FONT_XS, "1/16T");
            }
#endif
            if (loop_on() && !pend_gen && pend_preset < 0 && ui.view != VIEW_PATT) {
                say = "LOOP";
                c = C_CYAN;
            }
            f = 18 + text_w(&FONT_B, name) + w <= right ? &FONT_B : &FONT_XS;   /* (the same font, playing or not) */
            x = cv_text(10, f == &FONT_B ? 6 : 8, f, name, C_WHITE);
            if (x + 8 + text_w(&FONT_XS, say) <= right)
                cv_text(x + 8, 8, &FONT_XS, say, c);
        }
    }
}

#if PLAT_SMK37
#define LOWER_PAGE set.page
#else
#define LOWER_PAGE stp_page()                  /* (a step held for its locks: whose they are) */
#endif
/* under the ride, into the canvas begun (240 x 128): the dials, then the pages at the foot */
static void dial_value(int32_t cx, char *t, uint16_t c)   /* all the values the same size: the one that is too long, shorter */
{
    if (t[0] == 'O' && t[1] == 'V' && t[4] == 'D' && t[8])   /* OVERDRIVE */
        t[6] = 'V', t[7] = 0;
    dial_label(cx, 76, t, c, &FONT_B, 58);
}
static void draw_lower(void)
{
    char t[24];
    int i, big = hc;                           /* CONTRAST: the names larger, if the four fit (all the same size) */
    for (i = 0; i < 4 && big; i++)
        big = PAGE_KNOB[LOWER_PAGE][i] == K_NONE || text_w(&FONT_B, PAGE_NAME[LOWER_PAGE][i]) <= 58;
    for (i = 0; i < 4; i++) {                  /* K1 .. K4 in a row, as the knobs under the screen */
        const int pg = LOWER_PAGE;
        int kn = PAGE_KNOB[pg][i];
        int32_t cx = i * 60 + 30;
        if (kn == K_NONE)
            continue;
        dial_label(cx, 4, PAGE_NAME[pg][i], C_GRAY, big ? &FONT_B : &FONT_XS, 58);
        if (lock_seen(kn) >= 0) {              /* a pad held: its step's lock, in violet; a white dot where the knob is */
            float x = (float)lock_seen(kn) / 200.0f, a = (clamp01(knob_value(kn)) - 0.5f) * DIAL_SWEEP;
            const uint16_t LOCKED = C_LOCK;
            draw_dial((float)cx, 46.0f, 24.0f, x, LOCKED);
            draw_dot((float)cx + 22.0f * fm_sinf(a), 46.0f - 22.0f * fm_cosf(a), 3.2f, C_BLACK);
            draw_dot((float)cx + 22.0f * fm_sinf(a), 46.0f - 22.0f * fm_cosf(a), 2.2f, C_WHITE);
            knob_text_of(kn, x, t);
            if (hc)                            /* (its value on a filled box) */
                cv_rect(cx - 29, 74, 58, 20, LOCKED);
            dial_value(cx, t, TC(LOCKED, C_BLACK));
            continue;
        }
        draw_dial((float)cx, 46.0f, 24.0f, knob_value(kn), C_LOGO);
        knob_text(kn, t);
        dial_value(cx, t, C_HI);
    }
    draw_nav(104);
}

static void draw_dot(float cx, float cy, float R, uint16_t c)
{
    int32_t x, y;
    for (y = (int32_t)(cy - R - 1.0f); y <= (int32_t)(cy + R + 1.0f); y++)
        for (x = (int32_t)(cx - R - 1.0f); x <= (int32_t)(cx + R + 1.0f); x++) {
            float dx = (float)x + 0.5f - cx, dy = (float)y + 0.5f - cy;
            if (x >= 0 && y >= 0 && y < 104)
                px_blend(x, y, c, (uint32_t)(clamp01(R + 0.5f - fm_sqrtf(dx * dx + dy * dy)) * 255.0f));
        }
}
/* SCALE: the list, and under it an octave as the SMK-37's own firmware draws it: a pill a key, the black ones over the
 * white. Blue the scale's, dark the rest, a dot on the root, lilac what is held (a chord, all of it, whichever octave) with
 * its name under them, white the note the sequence plays */
static void draw_pill(int x, int y, int w, int h, uint16_t c)
{
    float r = (float)w * 0.5f;
    draw_dot((float)x + r, (float)y + r, r, c);
    draw_dot((float)x + r, (float)(y + h) - r, r, c);
    cv_rect(x, y + w / 2, w, h - w, c);
}
static void chord_text(uint32_t down, int low, int named, char *t)   /* the keys down (a bit a note) over the lowest: "F# MAJ"; no chord: the notes */
{
    static const struct { uint16_t mask; char name[6]; } CHORD[] = {   /* bit n: n semitones over the root */
        {0x091, "MAJ"}, {0x089, "MIN"}, {0x049, "DIM"}, {0x111, "AUG"}, {0x0A1, "SUS4"}, {0x085, "SUS2"}, {0x081, "5"},
        {0x491, "7"}, {0x891, "MAJ7"}, {0x489, "MIN7"}, {0x889, "MMAJ7"}, {0x449, "M7B5"}, {0x249, "DIM7"}, {0x4A1, "7SUS4"},
        {0x291, "6"}, {0x289, "MIN6"}, {0x095, "ADD9"}, {0x08D, "MADD9"}, {0x495, "9"}, {0x895, "MAJ9"}, {0x48D, "MIN9"},
        {0x411, "7"}, {0x811, "MAJ7"}, {0x409, "MIN7"}};
    int i, k;
    t[0] = 0;
    for (i = 0; named && i < 12; i++) {        /* the lowest key's first: C E G A is C 6, A C E G A MIN7 */
        int r = (low + i) % 12;
        uint32_t m = (down >> r | down << (12 - r)) & 0xFFFu;
        if (!(m & 1u))
            continue;
        for (k = 0; k < (int)(sizeof CHORD / sizeof CHORD[0]); k++)
            if (CHORD[k].mask == m) {
                text_cat(t, ACID_NOTE_NAMES[r]);
                text_cat(t, " ");
                text_cat(t, CHORD[k].name);
                if (r != low) {
                    text_cat(t, "/");
                    text_cat(t, ACID_NOTE_NAMES[low]);
                }
                return;
            }
    }
    for (i = k = 0; i < 12 && k < 6; i++)
        if (down >> ((low + i) % 12) & 1u) {
            text_cat(t, k++ ? " " : "");
            text_cat(t, ACID_NOTE_NAMES[(low + i) % 12]);
        }
}
static void draw_scales(void)
{
    /* half a key each: C 0, C# 1, D 2 ... E 4, F 6 ... B 12 */
    static const uint8_t PLACE[12] = {0, 1, 2, 3, 4, 6, 7, 8, 9, 10, 11, 12};
    const uint16_t ROW = C_ROW, OUT = TC(RGB(0x1E, 0x29, 0x3B), HC_LINE), LILAC = TC(RGB(0xC4, 0xB5, 0xFD), hc_col), INK = RGB(0x0B, 0x12, 0x20);
    int v = scale_now(), cur = scale_pos(v), top = cur - 1, i, k, x, y, low = -99, root = set.root + sq_xpose;
    const acid_scale_t *sc = &ACID_SCALES[v];
#if PLAT_SMK37
    const tune_t *mine = tune_at(v - ACID_USER);
#else
    const int mine = 0;                        /* (no tunings of the owner's here) */
#endif
    uint32_t down = 0, on = 0;
    int8_t deg[12];
    char t[32];
    top = top < 0 ? 0 : top > SCALES_N - 3 ? SCALES_N - 3 : top;
    cv_begin(240, 64, C_BLACK);
    for (i = 0; i < 3; i++) {
        int p = top + i, c = p == cur;
        const char *group = "", *name;
#if PLAT_SMK37
        char us[8] = "USER 1";
        const tune_t *tu = tune_at(SCALE_ORDER[p] - ACID_USER);
#endif
        for (k = 0; k < (int)(sizeof SCALE_GROUP / sizeof SCALE_GROUP[0]); k++)
            if (SCALE_GROUP[k].at <= p && (SCALE_GROUP[k].at == p || c))
                group = SCALE_GROUP[k].name;
        y = 2 + i * 20;
        if (c)
            cv_rect(4, y, 232, 19, ROW);
#if PLAT_SMK37
        if (SCALE_ORDER[p] >= ACID_USER) {     /* the owner's: its name, and which it is */
            us[5] = (char)('1' + SCALE_ORDER[p] - ACID_USER);
            group = us;
            name = tu ? tu->name : "EMPTY";
        } else
#endif
            name = SCALE_NAME[SCALE_ORDER[p]];
        cv_text(10, y + 1, &FONT_B, name, c ? C_ROW_V : C_GRAY);
        cv_text(232 - text_w(&FONT_XS, group), y + 2, &FONT_XS, group, c ? C_ROW_T : C_DIM);
    }
    cv_blit(0, 32);
    for (i = 0; i < 12; i++)
        deg[i] = -1;
    for (i = 0; i < sc->n; i++)
        deg[((sc->s[i] + root) % 12 + 12) % 12] = (int8_t)i;
    if (sq.running && ui_note >= 0)
        on = 1u << ((int)ui_note % 12);
    for (i = 0; i < NKEYS37; i++)
        if (plat_keys37() >> i & 1u) {
            int n = smk_fit(i);                /* as it sounds: in the scale */
            low = low < -12 ? n : low;
            down |= 1u << ((n + 12) % 12);
        }
    cv_begin(240, 98, C_BLACK);
    for (i = 0; i < 12; i++) {
        int in = deg[i] >= 0, c = in ? sc->c[deg[i]] : 0, held_now = down >> i & 1u, play = on >> i & 1u;
        uint16_t ink = in || held_now || play ? INK : C_GRAY;
        x = 7 + PLACE[i] * 33 / 2;
        y = 0x54A >> i & 1 ? 0 : 49;           /* the black ones' row */
        draw_pill(x, y, 28, 47, held_now ? LILAC : play ? C_WHITE : in ? C_LOGO : OUT);
        if (hc && (held_now || play || !in)) {   /* (out of the scale: a thin outline; sounding: a thick one, open) */
            int32_t e = held_now || play ? 4 : 1;
            draw_pill(x + e, y + e, 28 - 2 * e, 47 - 2 * e, C_BLACK);
            ink = C_WHITE;
        }
        if (in && deg[i] == 0)
            draw_dot((float)x + 14.0f, (float)y + 8.0f, 3.5f, TC(INK, held_now || play ? C_WHITE : C_BLACK));
        cv_text(x + (28 - text_w(&FONT_XS, ACID_NOTE_NAMES[i])) / 2, y + 14, &FONT_XS, ACID_NOTE_NAMES[i], ink);
        if (c) {                               /* tuned away from the semitone: its cents */
            t[0] = c < 0 ? '-' : '+';
            int_text(c < 0 ? -c : c, t + 1);
            cv_text(x + (28 - text_w(&FONT_T, t)) / 2, y + 31, &FONT_T, t, ink);
        }
    }
    cv_blit(0, 96);
    cv_begin(240, 46, C_BLACK);
    if (!down) {
        t[0] = 0;
        text_cat(t, "ROOT ");
        text_cat(t, ACID_NOTE_NAMES[(root % 12 + 12) % 12]);
    } else if (!(down & (down - 1u))) {        /* one: which, with its octave */
        int note = 48 + 12 * set.octave + low;
#if PLAT_SMK37
        char u[12];
#endif
        note_name(note, t);
#if PLAT_SMK37
        if (mine && note >= 0 && note < 128) {   /* and what it sounds as: "C3 = A2 +43" */
            int c = (mine->c[note] + 2) / 5, n = (c + 50) / 100;
            c -= n * 100;
            text_cat(t, " = ");
            note_name(n, u);
            text_cat(t, u);
            text_cat(t, c < 0 ? " -" : " +");
            int_text(c < 0 ? -c : c, u);
            text_cat(t, u);
        }
#endif
    } else
        chord_text(down, (low + 12) % 12, !mine, t);
    cv_text(120 - text_w(&FONT_B, t) / 2, 6, &FONT_B, t, down ? LILAC : C_WHITE);
#if PLAT_SMK37
#define SCALE_HELP "< > SCALE   F2 ROOT   SCALE: BACK"
#else
#define SCALE_HELP "K1 SCALE    K2 ROOT    ENV: BACK"
#endif
    cv_text(120 - text_w(&FONT_T, SCALE_HELP) / 2, 32, &FONT_T, SCALE_HELP, C_GRAY);
    cv_blit(0, 194);
}
static void draw_orbit(float cx, float cy, float R, float w, uint16_t c)   /* a circle's line, w wide */
{
    int32_t x, y;
    for (y = 0; y < 104; y++) {
        float dy = (float)y + 0.5f - cy, o2 = (R + 2.0f) * (R + 2.0f) - dy * dy, i2 = (R - 2.0f) * (R - 2.0f) - dy * dy, o, in;
        if (o2 <= 0.0f)
            continue;
        o = fm_sqrtf(o2);
        in = i2 > 0.0f ? fm_sqrtf(i2) : 0.0f;
        for (x = (int32_t)(cx - o); x <= (int32_t)(cx + o); x++) {
            float dx = (float)x + 0.5f - cx;
            if (in > 0.0f && x > (int32_t)(cx - in) && x < (int32_t)(cx + in)) {
                x = (int32_t)(cx + in) - 1;    /* the inside, in one go */
                continue;
            }
            px_blend(x, y, c, (uint32_t)(clamp01(w * 0.5f + 0.5f - smk_absf(fm_sqrtf(dx * dx + dy * dy) - R)) * 255.0f));
        }
    }
}
#if !PLAT_SMK37
/* what K1..K4 are now, in a row, the values under the names (two) or, where there is no room, instead of them: the page's; with a
 * step held, for REC its note, for the locks theirs, those there are in violet */
static void draw_values(int32_t y, int two)
{
    const acid_grid_t *g = &sq.grid;
    int i, st = ui.cursor, rec = stp_seq() && stp.held;
    char t[24];
    for (i = 0; i < 4; i++) {
        int kn = PAGE_KNOB[stp_page()][i], l = lock_seen(kn);
        const char *name = rec ? STEP_KNOB[i] : PAGE_NAME[stp_page()][i];
        uint16_t c = l >= 0 ? C_LOCK : C_HI;
        t[0] = 0;
        if (rec) {
            if (!g->gate[st])
                text_cat(t, i == 3 ? "REST" : "-");
            else if (i == 0)
                note_name(36 + 12 * (set.octave + 1) + set.root + sq_xpose + acid_semi_of(g->deg[st], g->oct[st], set.scale), t);
            else if (i == 1) {
                int o = step_oct(g, st);
                text_cat(t, o > 0 ? "+" : o < 0 ? "-" : "");
                int_text(o < 0 ? -o : o, t + (o != 0));
            } else if (i == 2)
                text_cat(t, g->accent[st] ? g->slide[st] ? "BOTH" : "ACC" : g->slide[st] ? "SLIDE" : "-");
            else
                text_cat(t, g->tie[st] ? "TIE" : "NOTE");
        } else if (kn == K_NONE)
            continue;
        else
            knob_text_of(kn, l >= 0 ? (float)l / 200.0f : knob_value(kn), t);
        if (two) {
            dial_label(30 + 60 * i, y, name, C_GRAY, &FONT_XS, 58);
            dial_label(30 + 60 * i, y + 15, t, c, &FONT_B, 58);
        } else
            dial_label(30 + 60 * i, y, name, c, &FONT_T, 58);
    }
}
#endif
/* the EUCLID screen (as KNOBtek's): the loop as a ring of dots, the first step on top. They are the sequencer's own steps,
 * in the pads' colours: a note blue, accented amber, sliding cyan, held dim blue, a rest small and grey; the one playing
 * ringed in white. The faders' values in the corners; on the FM-1 the knobs' in a row over them, and the pages */
static void draw_euclid(void)
{
    const uint16_t OFF = TC(RGB(0x33, 0x41, 0x55), RGB(0xC8, 0xC8, 0xC8)), LINE = TC(RGB(0x1E, 0x29, 0x37), HC_LINE), HELD = TC(RGB(0x1D, 0x3F, 0x7A), C_WHITE), CYAN = C_CYAN;
    const float R = PLAT_SMK37 ? 82.0f : 62.0f, CY = PLAT_SMK37 ? 104.0f : 74.0f;
    int32_t i, band, n = seq_top(), hits = euc_count(), play = sq.running ? sq.step : -1;
    float fit = 6.2831853f * R / (float)n * 0.42f, on = fit < 10.5f ? fit : 10.5f, off = fit < 4.5f ? fit * 0.7f : 4.5f;
    const acid_grid_t *g = &sq.grid;
    char t[16], d[4];
#if !PLAT_SMK37
    ring_sig = ring_now();
#endif
#if !PLAT_SMK37
    const uint16_t VIOLET = C_LOCK;
#endif
    for (band = 0; band < 2; band++) {
        float cy = CY - (float)(band * 104);
        cv_begin(240, 104, C_BLACK);
        draw_orbit(120.0f, cy, R, 1.6f, LINE);
        for (i = 0; i < n; i++) {
            float a = 6.2831853f * (float)i / (float)n, x = 120.0f + R * fm_sinf(a), y = cy - R * fm_cosf(a);
            int note = g->gate[i];
            uint16_t c = !note ? OFF : g->tie[i] ? HELD : hc ? (g->accent[i] ? hc_col : C_WHITE) : g->slide[i] ? CYAN : g->accent[i] ? AK_AMBER : C_LOGO;
            if (y < -15.0f || y > 119.0f)
                continue;                      /* (the other half's) */
#if PLAT_SMK37
            if (rec_on() && i == ui.cursor) {  /* SEQ REC: the hit the next key writes */
                draw_dot(x, y, on + 6.0f, RGB(0xE0, 0x30, 0x30));
                draw_dot(x, y, on + 3.0f, C_BLACK);
            }
#else
            {                                  /* REC: the step the keys are on; the locks: those held */
                int k, mine = stp_seq() && i == ui.cursor;
                for (k = 0; k < 16 && stp_on(); k++)
                    mine |= (stp.held >> k & 1u) && stp.step[k] == i;
                if (mine) {
                    draw_dot(x, y, on + 6.0f, stp_on() ? VIOLET : RGB(0xE0, 0x30, 0x30));
                    draw_dot(x, y, on + 3.0f, C_BLACK);
                }
            }
#endif
            if (i == play)
                draw_dot(x, y, (note ? on : off) + TC(3.0f, 5.0f), C_WHITE);
            if (hc && i == play)               /* (a ring apart from the step) */
                draw_dot(x, y, (note ? on : off) + 2.5f, C_BLACK);
            draw_dot(x, y, note ? on : off, c);
            if (hc && note) {                  /* a tie open, an accent with a ring in it, a slide pointed */
                if (g->tie[i])
                    draw_dot(x, y, on - 2.0f, C_BLACK);
                else if (g->accent[i]) {
                    draw_dot(x, y, on * 0.66f, C_BLACK);
                    draw_dot(x, y, on * 0.36f, c);
                }
                if (g->slide[i] && !g->tie[i])
                    cv_rect((int32_t)x, (int32_t)y - 1, (int32_t)on + 5, 3, c), cv_rect((int32_t)(x + on) + 4, (int32_t)y - 4, 2, 9, c);
            }
#if !PLAT_SMK37
            if (stp_on() && step_locked(i))
                draw_dot(x, y, on * 0.45f, VIOLET);
#endif
        }
        int_text(hits, t);                     /* the middle, across both halves */
        text_cat(t, "/");
        int_text(n, d);
        text_cat(t, d);
        cv_text(120 - text_w(&FONT_M, t) / 2, (int32_t)cy - 12, &FONT_M, t, C_WHITE);
#if PLAT_SMK37
        if (!band) {                           /* the corners: F1 F2 above, F3 F4 below */
            cv_text(3, 2, &FONT_T, "HITS", C_GRAY);
            cv_text(237 - text_w(&FONT_T, "STEPS"), 2, &FONT_T, "STEPS", C_GRAY);
            int_text(hits, t);
            cv_text(3, 14, &FONT_B, t, C_WHITE);
            cv_text(237 - text_w(&FONT_B, d), 14, &FONT_B, d, C_WHITE);
        } else {
            cv_text(3, 76, &FONT_T, "ROTATE", C_GRAY);
            cv_text(237 - text_w(&FONT_T, "ACCENTS"), 76, &FONT_T, "ACCENTS", C_GRAY);
            int_text(euc_rot, t);
            cv_text(3, 87, &FONT_B, t, C_WHITE);
            pct_text(set.seqk[SQ_ACCENT], t);
            cv_text(237 - text_w(&FONT_B, t), 87, &FONT_B, t, AK_AMBER);
        }
#else
        if (band) {                            /* the knobs' values, over them, and the pages */
            draw_values(41, 1);
            draw_nav(80);
        }
#endif
        cv_blit(0, 32 + band * 104);
    }
}
#if PLAT_SMK37
/* the TURING screen: the sixteen steps on the pads, each note as high as it sounds, in the pads' colours; with NOTES, the
 * loop's notes instead. One that has just changed lights up white and goes back. The faders' values in the corners */
static void draw_turing(void)
{
    const uint16_t OFF = TC(RGB(0x33, 0x41, 0x55), RGB(0xC8, 0xC8, 0xC8)), LINE = TC(RGB(0x1E, 0x29, 0x37), HC_LINE), CYAN = C_CYAN;
    int32_t i, k, band, n = seq_len(), base = view_base(), play = sq.running ? sq.step : -1;
    const acid_grid_t *g = &sq.grid;
    uint32_t now = plat_ms();
    char t[16];
    int32_t loop = tur[TUR_NOTES] == TUR_ALL ? 0 : tur[TUR_NOTES];
    int8_t deg[TUR_MAX], oct[TUR_MAX];
    if (loop && !tur_has)                      /* (not started: as it will) */
        tur_first(deg, oct);
    else
        for (i = 0; i < TUR_MAX; i++) {
            deg[i] = tur_deg[i];
            oct[i] = tur_oct[i];
        }
    for (i = 0; i < ACID_MAX_STEPS; i++)       /* (those that lit up, on view or not) */
        if (tur_new[i] && (uint16_t)((uint16_t)now - tur_new[i] - 500u) < 60000u)
            tur_new[i] = 0;
    for (band = 0; band < 2; band++) {
        int32_t oy = -104 * band;
        cv_begin(240, 104, C_BLACK);
        for (i = 0; i < 4; i++)                /* the octaves: C-1 .. C2 of the pattern */
            for (k = 0; k < 240; k += 6)
                px_blend(k, oy + 164 - 36 * i, LINE, 255u);
        if (loop) {                            /* NOTES: the loop itself, each of its notes in its place, and where it is.
                                                * (On the steps they go by, and with LOCK at 100 % they seemed to change) */
            int32_t x0 = 120 - 15 * loop / 2, at = play >= 0 && tur_has ? (tur_at + loop - 1) % loop : -1, y, j;
            for (i = 0; i < loop; i++) {
                int32_t x = x0 + i * 15 + 1;
                uint32_t age = (uint16_t)((uint16_t)now - tur_new[i]);
                if (i == at && hc)
                    hc_play(x, oy + 34, oy + 172);
                else if (i == at)
                    for (y = 34; y < 172; y++)
                        for (k = 0; k < 13; k++)
                            px_blend(x + k, oy + y, C_WHITE, 34u);
                y = 128 - 3 * acid_semi_of(deg[i], oct[i], set.scale);
                y = oy + (y < 38 ? 38 : y > 166 ? 166 : y);
                if (hc)
                    hc_note(x, y, 0, 0);
                for (k = hc ? 13 : 0; k < 13; k++)
                    for (j = -4; j < 5; j++) {
                        px_blend(x + k, y + j, C_LOGO, 255u);
                        if (tur_new[i] && age < 500u)   /* (one from after `now` is none yet) */
                            px_blend(x + k, y + j, C_WHITE, 255u - age * 255u / 500u);
                    }
            }
        }
        for (i = loop ? 16 : 0; i < 16; i++) {
            int32_t st = base + i, x = i * 15 + 1, y;
            uint16_t c;
            if (st >= n)
                break;
            if (st == play && hc)
                hc_play(x, oy + 34, oy + 172);
            else if (st == play)
                for (y = 34; y < 172; y++)
                    for (k = 0; k < 13; k++)
                        px_blend(x + k, oy + y, C_WHITE, 34u);
            if (!g->gate[st]) {
                draw_dot((float)x + 6.5f, (float)(oy + 128), TC(1.6f, 2.4f), OFF);
                continue;
            }
            y = 128 - 3 * acid_semi_of(g->deg[st], g->oct[st], set.scale);
            y = oy + (y < 38 ? 38 : y > 166 ? 166 : y);
            c = g->slide[st] ? CYAN : g->accent[st] ? AK_AMBER : C_LOGO;
            if (g->tie[st]) {                  /* held: a thin line on from its note */
                for (k = -2; k < 13; k++)
                    px_blend(x + k, y, TC(C_LOGO, C_WHITE), TC(160u, 255u));
                if (hc)
                    cv_rect(x - 2, y + 1, 15, 1, C_WHITE);
                continue;
            }
            if (hc) {
                hc_note(x, y, g->accent[st], g->slide[st]);
                continue;
            }
            for (k = 0; k < 13; k++) {
                int32_t j;
                uint32_t age = (uint16_t)((uint16_t)now - tur_new[st]);
                for (j = -4; j < 5; j++) {
                    px_blend(x + k, y + j, c, 255u);
                    if (tur_new[st] && age < 500u)
                        px_blend(x + k, y + j, C_WHITE, 255u - age * 255u / 500u);
                }
            }
        }
        if (!band) {                           /* the corners: F1 F2 above, F3 F4 below */
            cv_text(3, 2, &FONT_T, "LOCK", C_GRAY);
            cv_text(237 - text_w(&FONT_T, "NOTES"), 2, &FONT_T, "NOTES", C_GRAY);
            pct_text((float)tur[TUR_LOCK] / 100.0f, t);
            cv_text(3, 14, &FONT_B, t, tur[TUR_LOCK] < 100 ? AK_AMBER : C_HI);
            if (tur[TUR_NOTES] == TUR_ALL)
                t[0] = 0, text_cat(t, "ALL");
            else
                int_text(tur[TUR_NOTES], t);
            cv_text(237 - text_w(&FONT_B, t), 14, &FONT_B, t, C_WHITE);
        } else {
            cv_text(3, 76, &FONT_T, "RANGE", C_GRAY);
            cv_text(237 - text_w(&FONT_T, "ACCENTS"), 76, &FONT_T, "ACCENTS", C_GRAY);
            pct_text((float)tur[TUR_RANGE] / 100.0f, t);
            cv_text(3, 87, &FONT_B, t, C_WHITE);
            pct_text(set.seqk[SQ_ACCENT], t);
            cv_text(237 - text_w(&FONT_B, t), 87, &FONT_B, t, AK_AMBER);
        }
        cv_blit(0, 32 + band * 104);
    }
}
#endif
/* the pattern mode: the bank's sixteen as the pads are, the pattern playing by its name, the one waiting or the chain;
 * or the question over a slot in use, or the name of the one just kept */
static void draw_patterns(void)
{
    static const char *const PATT_YES = PLAT_SMK37 ? "SAME PAD = YES    ANOTHER = NO" : "SAME KEY = YES    ANOTHER = NO";
    const uint16_t USED = TC(RGB(0x1D, 0x3F, 0x7A), RGB(0x50, 0x50, 0x50)), CYAN = C_CYAN, RED = TC(RGB(0xE0, 0x30, 0x30), hc_col),
                   VIOLET = TC(RGB(0x7E, 0x22, 0xCE), RGB(0x50, 0x58, 0x50));
    int32_t i, k, x, n = pt.chain_n ? pt.chain_n : chain.n, pend = pend_preset;
    const uint8_t *c = pt.chain_n ? chain_new : chain.slot;
    char t[24];
    cv_begin(240, 104, C_BLACK);
    for (i = 0; i < 2; i++) {                  /* BANK A / B, the one on the pads filled */
        t[0] = (char)('A' + i);
        t[1] = 0;
        if (i == pt.bank / 4)
            cv_rect(4 + i * 20, 0, 18, 20, C_LOGO);
        cv_text(13 + i * 20 - text_w(&FONT_B, t) / 2, 2, &FONT_B, t, i == pt.bank / 4 ? C_ON_LOGO : C_DIM);
    }
    for (i = 0; i < 4; i++) {
        x = 71 + i * 48;
        cv_text(x - text_w(&FONT_XS, PATT_16[i]) / 2, 2, &FONT_XS, PATT_16[i], i == pt.bank % 4 ? C_WHITE : C_DIM);
        if (i == pt.bank % 4)
            cv_rect(x - 21, 18, 42, 2, C_LOGO);
    }
    for (i = 0; i < 16; i++) {
        int32_t slot = pt.bank * 16 + i, y = 27 + i / 8 * 38;
        int in = 0;
        uint16_t f, w = C_WHITE;
        x = 5 + i % 8 * 29;
        for (k = 0; k < n; k++)
            in |= c[k] == slot;
        f = slot == pt.over ? RED : slot == pend ? AK_AMBER : slot == cur_preset ? C_WHITE : in ? CYAN : draft_of(slot) ? VIOLET : pre_at(slot)->used ? USED : C_DIM;
        cv_rect(x, y, 27, 34, f);
        if (f == C_DIM) {                      /* empty: an outline */
            cv_rect(x + 1, y + 1, 25, 32, C_BLACK);
            w = C_GRAY;
        } else if (f != USED && (hc || f != RED) && f != VIOLET)
            w = C_BLACK;
        if (pre_at(slot)->used && f != VIOLET && (slot == cur_preset ? pt.cur_dirty : draft_of(slot) != 0))
            cv_rect(x, y + TC(29, 27), 27, 5, TC(VIOLET, C_BLACK)), cv_rect(x, y + 29, 27, TC(5, 3), TC(VIOLET, C_WHITE));
        if (hc && f != C_WHITE && in) {        /* (in the chain: outlined, not filled) */
            cv_rect(x + 3, y + 3, 21, 28, C_BLACK);
            w = C_WHITE;
        }
        int_text(slot % NPRESETS + 1, t);
        cv_text(x + 14 - text_w(&FONT_XS, t) / 2, y + 9, &FONT_XS, t, w);
    }
    cv_blit(0, 32);
    cv_begin(240, 104, C_BLACK);
    if (pt.over >= 0) {
        cv_text(120 - text_w(&FONT_B, "OVERWRITE?") / 2, 6, &FONT_B, "OVERWRITE?", C_WHITE);
        cv_text(120 - text_w(&FONT_B, pre_at(pt.over)->name) / 2, 32, &FONT_B, pre_at(pt.over)->name, AK_AMBER);
        cv_text(120 - text_w(&FONT_T, PATT_YES) / 2, 66, &FONT_T, PATT_YES, C_GRAY);
    } else if (pt.naming) {
        x = 120 - text_w(&FONT_B, ui.save_name) / 2;
        x = cv_text(x, 14, &FONT_B, ui.save_name, C_HI);
        if (name_typed)
            cv_rect(x + 2, 16, 2, 14, C_WHITE);
        slot_text(pt.naming - 1, t);
        cv_text(6, 0, &FONT_T, "NAME OF", C_GRAY);
        cv_text(48, 0, &FONT_T, t, C_WHITE);
        cv_text(6, 48, &FONT_T, PLAT_SMK37 ? "MOD  OTHER NAMES     < DELETES" : "SELECT = ANOTHER NAME", C_GRAY);
        cv_text(6, 64, &FONT_T, PLAT_SMK37 ? "KEYS  A-L  M-X  YZ 0-9   LAST C SPACE" : "", C_GRAY);
        cv_text(6, 80, &FONT_T, PLAT_SMK37 ? "BT = DONE" : "SAVE = DONE", C_GRAY);
    } else {
        cv_text(6, 4, &FONT_T, sq.running ? "PLAYING" : "PATTERN", C_GRAY);
        cv_text(66, 0, &FONT_B, cur_preset >= 0 ? pre_at(cur_preset)->name : "-", C_WHITE);
        if (pt.cur_dirty)
            cv_text(66, 46, &FONT_T, "NOT SAVED", C_LOCK);
        if (pend >= 0) {
            cv_text(6, 28, &FONT_T, "NEXT", C_GRAY);
            cv_text(66, 24, &FONT_B, pre_at(pend)->name, AK_AMBER);
        } else if (n) {                        /* the chain: as many as fit, from the one playing */
            int32_t from = !pt.chain_n && chain.pos > 3 ? chain.pos - 3 : pt.chain_n > 4 ? pt.chain_n - 4 : 0;
            cv_text(6, 28, &FONT_T, "CHAIN", C_GRAY);
            for (x = 66, i = from; i < n && x < 214; i++) {
                slot_text(c[i], t);
                x = cv_text(x, 24, &FONT_B, t, !pt.chain_n && i == chain.pos ? C_WHITE : CYAN) + 9;
            }
        }
        cv_text(6, 60, &FONT_T, PLAT_SMK37 ? "KNOB BANK + PADS  CHAIN" : "HOLD SEL + KEYS  CHAIN", C_GRAY);
        cv_text(6, 74, &FONT_T, PLAT_SMK37 ? "FADER BANK + PAD  SAVE" : "SAVE + KEY  SAVE      ENV x2  DELETE", C_GRAY);
        cv_text(6, 88, &FONT_T, PLAT_SMK37 ? "OCT-+  1-64      EITHER BANK + OCT-+  A / B" : "SELECT  1-64      PRESET  A / B", C_GRAY);
    }
    cv_blit(0, 136);
}

static void draw(void)
{
    cv_begin(240, 32, C_BLACK);
    draw_header();
    cv_blit(0, 0);
    if (ui.opts) {
        draw_options();
        return;
    }
    if (ui.save) {
        draw_save();
        return;
    }
    if (ui.list) {
        draw_list();
        return;
    }
#if PLAT_SMK37
    if (ui.view == VIEW_EUCLID && !ui.edit) {
        draw_euclid();
        return;
    }
    if (ui.view == VIEW_TURING && !ui.edit) {
        draw_turing();
        return;
    }
#endif
    if (ui.view == VIEW_PATT && !ui.edit) {
        draw_patterns();
        return;
    }
#if !PLAT_SMK37
    if (set.page == PG_EUC && !ui.edit && !ui.view) {
        draw_euclid();
        return;
    }
#endif
    if (ui.view == VIEW_SCALE && !ui.edit) {
        draw_scales();
        return;
    }
    if (ui.edit || ui.view) {
        draw_editor();
        return;
    }
    draw_ride();                               /* 32 .. 112: the ride */
    cv_begin(240, 240 - (ANIM_Y + ANIM_H), C_BLACK);   /* 112 .. 240: the dials and the pages */
    draw_lower();
    cv_blit(0, ANIM_Y + ANIM_H);
}

/* the first screen: the intro's first frame (the scene, no rider yet); app_frame carries it on */
void app_splash(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    draw_intro(0);
}

/* ------------------------------------------------------- screen reader --- */
/* What changed on the screen, for a screen reader on the computer (fm1-reader: base/device/announce.c sends it, and
 * words.tsv says how to read it). Once a frame: everything when the reader asks (WHERE) or starts; the screen when
 * the page, the list, the editor, OPTIONS or SAVE comes up; then each knob, step, row or choice as it changes. */
static char sp_buf[241];                       /* the text being built: in the pool, not on the 8 KiB system stack */
static uint32_t sp_n;
static struct {
    uint8_t started, running, save, save_yes, opt_cur, opt_v, edit_cursor;
    int8_t list_cur, save_slot, preset, pend, scale, root, bank;
    uint32_t ctx, step_sig, name_sig;
    uint32_t ctx_t, last_sig;                  /* when the screen changed; the last readout said */
    char val[4][16];
} sp;
static void sp_cat(const char *s)
{
    while (s && *s && sp_n < sizeof sp_buf - 1u)
        sp_buf[sp_n++] = *s++;
    sp_buf[sp_n] = 0;
}
static void sp_int(int32_t v)
{
    char t[12];
    int_text(v, t);
    sp_cat(t);
}
static uint32_t sp_hash(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }
static int sp_same(const char *a, const char *b)   /* the device has no libc: strcmp */
{
    while (*a && *a == *b)
        a++, b++;
    return *a == *b;
}
static int sp_starts(const char *s, const char *p)  /* s begins with p */
{
    while (*p && *s == *p)
        s++, p++;
    return !*p;
}
static uint32_t sp_text_sig(const char *s)
{
    uint32_t h = 2166136261u;
    while (s && *s)
        h = sp_hash(h, (uint8_t)*s++);
    return h;
}
static uint32_t sp_context(void)               /* which screen is up: a new one is said whole */
{
    return ui.save ? 100u + ui.save : ui.opts ? 200u : ui.list ? 300u : ui.edit ? 400u
         : patt_on() && pt.over >= 0 ? 1000u + (uint32_t)pt.over : patt_on() && pt.naming ? 2000u + pt.naming   /* (what it asks) */
         : patt_on() && patt_saving() ? 480u : ui.view ? 450u + ui.view : 500u + set.page;
}
static int sp_is_page(uint32_t c) { return c >= 500u && c < 1000u; }
static void sp_scale(void)                     /* "HUNGARIAN MINOR", "USER 1 MY TUNING", "USER 2 EMPTY" */
{
    int v = scale_now();
#if PLAT_SMK37
    if (v >= ACID_USER) {
        const tune_t *u = tune_at(v - ACID_USER);
        sp_cat("USER ");
        sp_int(v - ACID_USER + 1);
        sp_cat(" ");
        sp_cat(u ? u->name : "EMPTY");
        return;
    }
#endif
    sp_cat(SCALE_NAME[v]);
}
#if PLAT_SMK37
static void sp_seq_screen(void)                /* EUCLID, the sequencer, TURING: what their faders are at */
{
    static const char *const NAME[3][4] = {{"HITS", "STEPS", "ROTATE", "ACCENTS"}, {"DENSITY", "STEPS", "STEP", "RATE"},
                                           {"LOCK", "NOTES", "RANGE", "ACCENTS"}};
    int page = smk_fader_page(), w = ui.view == VIEW_EUCLID ? 0 : ui.view == VIEW_ROLL ? 1 : 2, i;
    char t[16];
    sp_cat(w == 0 ? "EUCLID. " : w == 1 ? "SEQUENCER. " : "TURING. ");
    for (i = 0; i < 4; i++) {
        int kn = smk_fader_knob(page, i);
        sp_cat(NAME[w][i]);
        sp_cat(" ");
        if (kn == K_LEN || kn == K_CUR)
            sp_int(kn == K_LEN ? seq_len() : ui.cursor + 1);
        else {
            knob_text(kn, t);
            sp_cat(t);
        }
        sp_cat(i < 3 ? ". " : "");
    }
}
#endif
static void sp_knob(int i)                     /* "CUTOFF 1200 HZ" */
{
    char t[16];
    if (PAGE_KNOB[set.page][i] == K_NONE)
        return;
    sp_cat(PAGE_NAME[set.page][i]);
    sp_cat(" ");
    knob_text(PAGE_KNOB[set.page][i], t);
    sp_cat(t);
}
static uint32_t sp_step_sig(int st)
{
    const acid_grid_t *g = &sq.grid;
    uint32_t h = 2166136261u;
    h = sp_hash(h, (uint32_t)st);
    h = sp_hash(h, (uint32_t)seq_len());
    h = sp_hash(h, g->gate[st] | g->tie[st] << 1 | g->accent[st] << 2 | g->slide[st] << 3);
    return sp_hash(h, (uint32_t)(step_pc(g, st) + 12 * step_oct(g, st) + 64));
}
static void sp_step(int st)                    /* "STEP 5 OF 16, C3 ACC SLD", "STEP 6 OF 16, REST" */
{
    const acid_grid_t *g = &sq.grid;
    char t[12];
    sp_cat("STEP ");
    sp_int(st + 1);
    sp_cat(" OF ");
    sp_int(seq_len());
    sp_cat(", ");
    if (!g->gate[st]) {
        sp_cat("REST");
        return;
    }
    note_name(36 + 12 * (set.octave + 1) + set.root + sq_xpose + acid_semi_of(g->deg[st], g->oct[st], set.scale), t);
    sp_cat(t);
    if (g->tie[st])
        sp_cat(" TIE");
    if (g->accent[st])
        sp_cat(" ACC");
    if (g->slide[st])
        sp_cat(" SLD");
}
static void sp_num(int i)                      /* a slot's number, after its bank on the SMK-37 */
{
#if PLAT_SMK37
    sp_cat(i < NPRESETS ? "A " : "B ");
#endif
    sp_int(i % NPRESETS + 1);
}
static void sp_slot(int i)                     /* "PRESET 3, ACID WORM", "PRESET 4, EMPTY" */
{
    sp_cat("PRESET ");
    sp_num(i);
    sp_cat(", ");
    sp_cat(pre_at(i)->used ? pre_at(i)->name : "EMPTY");
}
static void sp_option(int i, int with_section)   /* "MIDI. MIDI IN CH ALL, 2 OF 17" */
{
    char t[16];
    if (with_section && OPT_SECTION[i] && !sp_starts(OPT_LABEL[i], OPT_SECTION[i])) {
        sp_cat(OPT_SECTION[i]);
        sp_cat(". ");
    }
    sp_cat(OPT_LABEL[i]);
    sp_cat(" ");
    opt_value_text(i, t);
    sp_cat(t);
    sp_cat(", ");
    sp_int(i + 1);
    sp_cat(" OF ");
    sp_int(OP_N);
}
static void sp_save_slot(void)                 /* "SLOT 9, EMPTY. NAME ACID WORM" */
{
    sp_cat("SLOT ");
    sp_num(ui.save_slot);
    sp_cat(pre_at(ui.save_slot)->used ? ", OVERWRITE. NAME " : ", EMPTY. NAME ");
    sp_cat(ui.save_name);
}
/* the screen up now: its name, what is on it, and (whole) what its controls do */
static void sp_screen(int whole)
{
    int i;
    sp_n = 0;
    sp_buf[0] = 0;
    if (ui.save == 2) {
        sp_cat("OVERWRITE? ");
        sp_slot(ui.save_slot);
        sp_cat(ui.save_yes ? ". YES" : ". NO");
        sp_cat(PLAT_SMK37 ? ". MOD WHEEL: NO OR YES. BT: OK" : ". TURN: NO OR YES. SAVE: OK");
    } else if (ui.save) {
        sp_cat("SAVE PRESET. ");
        sp_save_slot();
        if (whole)
            sp_cat(PLAT_SMK37 ? ". MOD WHEEL: SLOT. KEYS: NAME. BT: NEXT. ANY OTHER BUTTON: CANCEL" : ". PRESETS: SLOT. SELECT: NAME. SAVE: NEXT. ANY OTHER BUTTON: CANCEL");
    } else if (ui.opts) {
        const char *sec = 0;
        for (i = ui.opt_cur; i >= 0 && !sec; i--)
            sec = OPT_SECTION[i];
        sp_cat("OPTIONS. ");
        if (!sp_starts(OPT_LABEL[ui.opt_cur], sec)) {   /* "MIDI. MIDI IN CH": the section once */
            sp_cat(sec);
            sp_cat(". ");
        }
        sp_option(ui.opt_cur, 0);
        if (whole)
            sp_cat(PLAT_SMK37 ? ". K6 OR MOD WHEEL: ITEM. K1 TO K5: VALUE. PATCH: CLOSE" : ". SELECT: ITEM. KNOBS: VALUE. HOME: CLOSE");
    } else if (ui.list) {
        sp_cat("PRESETS. ");
        sp_slot(ui.list_cur);
        if (ui.list_cur == cur_preset)
            sp_cat(", LOADED");
        sp_cat(", ");
        sp_int(ui.list_cur + 1);
        sp_cat(" OF ");
        sp_int(NSLOTS);
        if (whole)
            sp_cat(PLAT_SMK37 ? ". K6 OR MOD WHEEL: MOVE. BT: LOAD NOW. CHORD TWICE: DELETE. PATCH: CLOSE" : ". PRESETS: MOVE. SEL OR A WHITE KEY: LOAD. ENV TWICE: DELETE. HOME: CLOSE");
    } else if (patt_on() && pt.over >= 0) {
        sp_cat("OVERWRITE? ");
        sp_num(pt.over);
        sp_cat(", ");
        sp_cat(pre_at(pt.over)->name);
        sp_cat(PLAT_SMK37 ? ". SAME PAD: YES. ANOTHER: NO" : ". SAME KEY: YES. ANOTHER: NO");
    } else if (patt_on() && pt.naming) {
        sp_cat("NAME OF ");
        sp_num(pt.naming - 1);
        sp_cat(", ");
        sp_cat(ui.save_name);
        sp_cat(PLAT_SMK37 ? ". MOD WHEEL: OTHER NAMES. KEYS: LETTERS. BT: DONE" : ". SELECT: OTHER NAMES. SAVE: DONE");
    } else if (patt_on()) {
        sp_cat(patt_saving() ? "SAVE PATTERN. BANK " : "PATTERNS. BANK ");
        sp_cat(pt.bank / 4 ? "B " : "A ");
        sp_cat(PATT_16[pt.bank % 4]);
        if (whole)
            sp_cat(PLAT_SMK37 ? ". PADS: PATTERNS. OCT BUTTONS: SIXTEEN. HOLD KNOB BANK AND PADS: CHAIN. HOLD IT AND OCT: BANK. FADER BANK AND A PAD: SAVE"
                              : ". WHITE KEYS: PATTERNS. SELECT: SIXTEEN. PRESETS: BANK. HOLD SEL AND KEYS: CHAIN. SAVE AND A KEY: SAVE. ENV TWICE: DELETE");
    } else if (ui.edit) {
        sp_cat("EDIT. ");
        sp_step(ui.cursor);
        if (whole)
            sp_cat(PLAT_SMK37 ? ". PADS OR FADER 3: STEP. KEYS: NOTE. CHORD: ACC. NOTE REPEAT: SLD. FADER 2: STEPS. FADER 4: RATE" : ". SELECT: STEP. KEYS: NOTE. K1 NOTE, K2 OCT, K3 ACC OR SLD, K4 GATE. OCT- REC: UNDO");
    }
    else if (ui.view == VIEW_SCALE) {
        sp_cat("SCALES. ");
        sp_scale();
        sp_cat(". ROOT ");
        sp_cat(ACID_NOTE_NAMES[set.root]);
        if (whole)
            sp_cat(PLAT_SMK37 ? ". LEFT AND RIGHT, OR FADER 1: SCALE. FADER 2: ROOT. SCALE BUTTON: BACK" : ". SELECT OR K1: SCALE. K2: ROOT. ENV: BACK");
    }
#if PLAT_SMK37
    else if (ui.view) {
        sp_seq_screen();
        if (whole)
            sp_cat(". PADS: STEPS. CHORD: NEW LINE. SEQ: NEXT SCREEN. PATCH: BACK");
    }
#endif
    else {
        sp_cat(PAGE_TAB[set.page]);
        sp_cat(" PAGE. ");
        for (i = 0; i < 4; i++) {
            sp_knob(i);
            sp_cat(i < 3 && PAGE_KNOB[set.page][i + 1] != K_NONE ? ". " : "");
        }
    }
}
static void sp_snap(void)
{
    int i;
    sp.ctx = sp_context();
    for (i = 0; i < 4; i++)
        knob_text(PAGE_KNOB[set.page][i], sp.val[i]);
    sp.edit_cursor = ui.cursor;
    sp.step_sig = sp_step_sig(ui.cursor);
    sp.list_cur = ui.list_cur;
    sp.opt_cur = ui.opt_cur;
    sp.opt_v = opt.v[ui.opt_cur];
    sp.save = ui.save;
    sp.save_slot = ui.save_slot;
    sp.save_yes = ui.save_yes;
    sp.name_sig = sp_text_sig(ui.save_name);
    sp.preset = cur_preset;
    sp.pend = pend_preset;
    sp.scale = (int8_t)scale_now();
    sp.root = (int8_t)set.root;
    sp.bank = (int8_t)pt.bank;
}
static void speak(void)
{
    uint32_t now = plat_ms();
    int where = ann_where(), i, changed = -1;
    if (!ann_on()) {
        sp.started = 0;
        sp_said = 0;
        return;
    }
    if (!sp.started || where) {                /* everything: the header, then the screen with its controls */
        char o[4];
        sp.started = 1;
        sp.running = sq.running;
        sp_snap();
        sp_n = 0;
        sp_buf[0] = 0;
        sp_cat(APP_NAME);
        if (cur_preset >= 0) {
            sp_cat(". ");
            sp_slot(cur_preset);
        }
        sp_cat(sq.running ? ". PLAYING" : ". STOPPED");
        sp_cat(". OCT ");
        o[0] = set.octave < 0 ? '-' : '+';
        o[1] = (char)('0' + (set.octave < 0 ? -set.octave : set.octave));
        o[2] = 0;
        sp_cat(o);
        if (set.locked & SET_LOCK)
            sp_cat(". LOCK");
        if (set.locked & SET_EUCLID)
            sp_cat(". EUCLID");
        ann_say(sp_buf, 0, ANN_NOW);
        sp_screen(1);
        ann_say(sp_buf, 0, 0);
        sp_said = 0;
        return;
    }
    if (sq.running != sp.running) {            /* PLAY, STOP, or a MIDI start / stop */
        sp.running = sq.running;
        ann_say(sq.running ? "PLAYING" : "STOPPED", 0, ANN_NOW);
    }
    if (sp_said) {                             /* a button said what it did (and what it changed) */
        sp_said = 0;
        sp.last_sig = 0;
        sp_snap();
        return;
    }
    if (pend_preset != sp.pend) {              /* chosen while playing: it waits for the end of the pattern */
        sp.pend = pend_preset;
        if (pend_preset >= 0)
            ann_say("NEXT, AT THE END OF THE PATTERN", 0, 0);
    }
    if (cur_preset != sp.preset && !ui.save) {   /* a preset went in (now, or at the end of the pattern) */
        sp.preset = cur_preset;
        if (pt.naming)
            ;                                  /* (just kept, not loaded: its name is asked next) */
        else if (cur_preset >= 0 && ui.list)   /* the list: its row is being said, so just that it went in */
            ann_say("LOADED", 0, 0);
        else if (cur_preset >= 0) {
            sp_n = 0;
            sp_buf[0] = 0;
            sp_cat("LOADED ");
            sp_slot(cur_preset);
            ann_say(sp_buf, 0, 0);
        }
    }
    if (sp_context() != sp.ctx) {              /* a new screen: said when it settles */
        int first = !sp_is_page(sp.ctx) || !sp_is_page(sp_context());   /* not a page of the same kind */
        sp_snap();
        sp_screen(first);
        sp.ctx_t = now | 1u;
        sp.last_sig = 0;
        ann_later(sp_buf, ANN_NOW, 200u, now);
        return;
    }
    sp_n = 0;
    sp_buf[0] = 0;
    if (ui.save) {
        if (ui.save_yes != sp.save_yes)
            sp_cat(ui.save_yes ? "YES" : "NO");
        else if (ui.save_slot != sp.save_slot || sp_text_sig(ui.save_name) != sp.name_sig) {
            if (ui.save_slot != sp.save_slot)
                sp_save_slot();
            else {
                sp_cat("NAME ");
                sp_cat(ui.save_name);
            }
        }
    } else if (ui.opts) {
        if (ui.opt_cur != sp.opt_cur)
            sp_option(ui.opt_cur, 1);
        else if (opt.v[ui.opt_cur] != sp.opt_v) {
            char t[16];
            opt_value_text(ui.opt_cur, t);
            sp_cat(OPT_LABEL[ui.opt_cur]);
            sp_cat(" ");
            sp_cat(t);
        }
    } else if (ui.list) {
        if (ui.list_cur != sp.list_cur) {
            sp_slot(ui.list_cur);
            sp_cat(", ");
            sp_int(ui.list_cur + 1);
            sp_cat(" OF ");
            sp_int(NSLOTS);
        }
    } else if (ui.edit) {
        if (ui.cursor != sp.edit_cursor || sp_step_sig(ui.cursor) != sp.step_sig)
            sp_step(ui.cursor);
    } else if (patt_on() && pt.naming && sp_text_sig(ui.save_name) != sp.name_sig) {
        sp_cat("NAME ");
        sp_cat(ui.save_name);
    } else if (patt_on() && pt.bank != (uint8_t)sp.bank) {
        sp_cat(pt.bank / 4 ? "BANK B " : "BANK A ");
        sp_cat(PATT_16[pt.bank % 4]);
    } else if (ui.view == VIEW_SCALE && scale_now() != sp.scale) {
        sp_cat("SCALE ");
        sp_scale();
    } else if (ui.view == VIEW_SCALE && set.root != (uint8_t)sp.root) {
        sp_cat("ROOT ");
        sp_cat(ACID_NOTE_NAMES[set.root]);
    } else {
        for (i = 0; i < 4 && changed < 0; i++) {   /* a knob turning */
            char t[16];
            knob_text(PAGE_KNOB[set.page][i], t);
            if (!sp_same(t, sp.val[i]))
                changed = i;
        }
        if (changed >= 0)
            sp_knob(changed);
    }
    sp_snap();
    if (!sp_n)
        return;
    if (sp.ctx_t && now - sp.ctx_t < 600u) {   /* turned just after the screen changed: its name is not said yet,
                                                  so the screen again, with the new value (else "DECAY 53 %" alone) */
        sp_screen(0);
        ann_later(sp_buf, ANN_NOW, 200u, now);
        return;
    }
    sp.ctx_t = 0;
    if (sp_text_sig(sp_buf) == sp.last_sig)    /* the same text as the last readout: nothing new to hear */
        return;
    sp.last_sig = sp_text_sig(sp_buf);
    ann_later(sp_buf, ANN_NOW, 120u, now);
}

#ifdef PLAT_HOST
/* every page, knob value, step, row, option and message as the reader gets them ("speakdump"): KIND <tab> text.
 * fm1-reader's tools/audit.mjs puts them in words with web/words/ and checks them */
static void sp_dump(const char *kind) { printf("%s\t%s\n", kind, sp_buf); }
void app_speak_dump(void)
{
    static const char *const MSG[][2] = {{"SAVE", "FAILED"}, {"DELETE", "FAILED"}, {"OPTIONS", "SAVED"},
        {"OPTIONS", "NOT SAVED"}, {"SAVE", "BACKUP RUNNING"}, {"SAVE CANCELLED", "NOT SAVED"}, {"EMPTY", "NOT LOADED"},
        {"ENV AGAIN", "TO DELETE"}, {"DELETED", ""}, {"LOCK", "ON: MUTATE"}, {"LOCK", "OFF: NEW SEED"},
        {"GENERATE", "OK"}, {"MUTATE", "NO CHANGE"}, {"UNDO", "OK"}, {"OCTAVE", "-2"}, {"OCTAVE", "+1"},
        {"STEPS", "16"}, {"ROOT", "F#"}, {"WAVE", "DETUNE+SUB"}, {"WAVE", "SAW, FIRST"}, {"WAVE", "SQUARE, LAST"}, {"SAVED", "09 ACID WORM"}, {"NEXT, AT THE END OF THE PATTERN", ""}, {"LOADED", ""}};
    settings_t keep = set;
    uint8_t kopt[OP_N];
    int i, j, v;
    for (i = 0; i < OP_N; i++)
        kopt[i] = opt.v[i];
    for (i = 0; i < (int)(sizeof MSG / sizeof MSG[0]); i++) {
        sp_n = 0;
        sp_cat(MSG[i][0]);
        if (MSG[i][1][0]) {
            sp_cat(" ");
            sp_cat(MSG[i][1]);
        }
        sp_dump("MSG");
    }
    ui.save = ui.opts = ui.list = ui.edit = 0;
    for (int pg = 0; pg < NPAGES; pg++) {     /* each page, whole, and each knob over its range */
        set.page = (uint8_t)pg;
        sp_screen(1);
        sp_dump("PAGE");
        for (j = 0; j < 4; j++) {
            int k = PAGE_KNOB[set.page][j];
            for (v = 0; v <= 20; v++) {
                float x = (float)v / 20.0f;
                if (k >= 0 && k < AT_NPARAMS)
                    set.param[k] = x;
                else if (k == K_CUT)
                    set.locked = (uint8_t)((set.locked & ~SET_CUT) | (uint32_t)(v % FX_LOWCUTS) << 3);
                else if (k >= K_TUR && k < K_TUR + TUR_N)
                    tur_put(k - K_TUR, k == K_TUR + TUR_NOTES ? 1 + v % TUR_ALL : v * 5);
                else if (k >= K_LFO && k < K_LFO + 8)
                    lfo_put((k - K_LFO) / 4, (k - K_LFO) % 4, v % LFO_N[(k - K_LFO) % 4]);
                else if (k >= K_FX && k < K_FX + FX_NPARAMS)
                    set.fx[k - K_FX] = k == K_FX + FX_DRIVE_TYPE ? (float)(v % FX_DRIVE_TYPES)
                                     : k == K_FX + FX_MOD_TYPE ? (float)(v % FX_MOD_TYPES)
                                     : k == K_FX + FX_DLY_TIME ? (float)(v % FX_DLY_TIMES) : x;
                else if (k == K_SCALE)
                    set.scale = (uint8_t)(v % SCALES_N);
                else if (k == K_ROOT)
                    set.root = (uint8_t)(v % 12);
                else if (k == K_STEPS)
                    set.steps = (uint8_t)(1 + v * 3);
                else if (k == K_TEMPO)
                    set.tempo = (uint16_t)(60 + v * 6);
                else if (k == K_RATE)
                    set.pattern.rate = (uint8_t)(v % RATES ^ RATE_16);
                else if (k == K_SWING)
                    set.pattern.rate = (uint8_t)(v << 3);
                else if (k >= K_SQ && k < K_SQ + SQ_NKNOBS)
                    set.seqk[k - K_SQ] = x;
                sp_n = 0;
                sp_knob(j);
                sp_dump("KNOB");
            }
            set = keep;
            set.page = (uint8_t)pg;
        }
    }
    set = keep;
    ui.edit = 1;                               /* the editor: its screen and every step */
    for (i = 0; i < seq_len(); i++) {
        ui.cursor = (uint8_t)i;
        sp_screen(i == 0);
        sp_dump("EDIT");
    }
    ui.edit = 0;
    for (v = VIEW_NONE + 1; v <= VIEW_SCALE; v++) {   /* the screens of their own, and every scale */
        if (!PLAT_SMK37 && v != VIEW_PATT && v != VIEW_SCALE)
            continue;
        ui.view = (uint8_t)v;
        sp_screen(1);
        sp_dump("VIEW");
    }
    for (i = 0; i < SCALES_N; i++) {
        set.scale = SCALE_ORDER[i];
        sp_screen(0);
        sp_dump("SCALE");
    }
    set = keep;
    ui.view = VIEW_PATT;
    pt.over = 0;
    sp_screen(1);
    sp_dump("PATT");
    pt.over = -1;
    pt.naming = 1;
    sp_screen(1);
    sp_dump("PATT");
    pt.naming = 0;
    ui.view = VIEW_NONE;
    ui.list = 1;
    for (i = 0; i < NPRESETS; i++) {
        ui.list_cur = (int8_t)i;
        sp_screen(i == 0);
        sp_dump("LIST");
    }
    ui.list = 0;
    ui.opts = 1;
    for (i = 0; i < OP_N; i++) {
        ui.opt_cur = (uint8_t)i;
        for (v = 0; v < opt_count(i); v++) {
            opt.v[i] = (uint8_t)v;
            sp_n = 0;
            sp_option(i, 1);
            sp_dump("OPT");
        }
        sp_screen(1);
        sp_dump("OPTIONS");
    }
    for (i = 0; i < OP_N; i++)
        opt.v[i] = kopt[i];
    ui.opts = 0;
    ui.save = 1;
    ui.save_slot = 8;
    sp_screen(1);
    sp_dump("SAVE");
    ui.save = 2;
    ui.save_slot = 0;
    sp_screen(1);
    sp_dump("SAVE");
    ui.save = 0;
    ui.list_cur = 0;
    ui.cursor = 0;
}
#endif

/* ------------------------------------------------------------ the web editor's SysEx (atek303/EDITOR-PROPUESTA.md) --- */
/* F0 7D 41 54 <cmd> <data> F7 ("AT"; 7D the non-commercial ID; fm1-base takes 7D 4C .. and the screen reader 7D 53 52).
 * One request, one answer with the same cmd; the editor sends one at a time. Asleep until an editor speaks: nothing
 * runs here but for a frame that comes in, and WATCH (the pushes) ends by itself 3 s after the last request.
 * The parameters are the 32 knobs of the 8 pages: id = page * 4 + knob (PAGE_KNOB), a value in 14 bits (two 7-bit
 * bytes, LSB first): 0..16383 for a continuous one, the number itself for a list or a count. Every value goes with its
 * text as the screen shows it. Frames out stay under ~320 bytes (the SysEx ring holds 384): the preset list goes in
 * runs of 16 at most, a preset record in parts of PX_PART bytes.
 *   1 INFO        -> version string, protocol, params (32), presets (32), pages (8), record size (2 bytes), part size
 *   2 DESC id     -> id, kind (0 continuous, 1 list, 2 count), min v14, max v14, page, label, page name, list count,
 *                    the list's names
 *   3 GET id      -> id, v14, text            4 SET id v14 -> id, v14 (as set: clamped), text
 *   5 DUMP        -> preset loaded + 1 (0: none), changes not saved (0/1), page, 32 x v14
 *   6 WATCH 0/1   -> 0/1                       7 PING -> 0
 *   8 CHANGED     (pushed while watching) id, v14, text: a parameter changed on the FM-1 (not the editor's own SET)
 *   9 RELOAD      (pushed) preset + 1: another preset came in (or a restore): read DUMP again
 *  10 PATTERN     -> steps, root, octave + 2, scale, locked, undo (0/1), running, step, version, the scale's notes (12
 *                    bits from the root, 7 + 5: bit n, n semitones up), then the 64 steps as
 *                    two bytes each: rest 0 / note 1 / tie 2 | accent << 2 | slide << 3, and the semitones from the
 *                    root + 24 (0..59)
 *  12 STEP_SET    step, state (0 rest, 1 note, 2 tie), semitones + 24, accent, slide -> step, rc. As the step editor
 *                    sets it (a note out of the scale turns the scale to CHROM, as on the FM-1); one UNDO undoes it
 *  13 STEP        (pushed while watching) step, running, version: the step playing, or the pattern changed (read
 *                    PATTERN again); a pass every 40 ms at most
 *  14 SEQ         op [, arg] -> op, locked: 0 GENERATE (LOCK on: mutates), 1/2/3 MUTATE time / pitch / articulation
 *                    on the page of 16 arg (0..3), 4 UNDO, 5 LOCK arg (0/1)
 *  15 TRANSPORT   0 stop, 1 play, 2 ask -> running, tempo v14
 *  16 PAGE        [page] -> page: the page on the FM-1's screen (0..7; with page, go there, as SELECT would; not
 *                    while SAVE or OPTIONS is open). Pushed too while watching, when the FM-1 turns to another page
 *  20 PRESET_LIST start, count (1..16)   -> start, count, then per slot: used (0/1), name
 *  21 PRESET_GET  slot, part             -> slot, part, record size (2 bytes), pack7 of the record's bytes in that part
 *  22 PRESET_PUT  slot, part, size (2), pack7 data -> slot, part, rc (written when the last part comes in)
 *  23 PRESET_LOAD slot [, now]           -> slot, rc (running: at the end of the pattern, as on the FM-1; now 1: at once)
 *  24 PRESET_SAVE slot, name             -> slot, rc: the sound as it is, into the slot
 *  25 PRESET_ERASE slot                  -> slot, rc
 *  26 PRESET_RENAME slot, name           -> slot, rc: the name only, the sound in the slot stays as it is
 * The rest, for an editor that asks. What is above stays as it was for one that does not (it sees 32 params and 32 presets):
 *  40 MORE                               -> board (0 FM-1, 1 SMK-37), pages, presets / 16, options, preset loaded + 1 (v14),
 *                    page. From then on: ids from 32 are PX_MORE's (DESC, GET, SET, CHANGED; an id without a knob has
 *                    kind 3 in DESC and nothing else), PAGE goes to the pages after the eighth, 20..26 take every slot (on both, asked or not)
 *  42 OPT id                             -> id, how many options, its choices (v14), the one there is (v14), its name, its text
 *  43 OPT_SET id v14                     -> the same; kept in the flash when it rests
 * The owner's tunings (the SMK-37 only; the editor knows by USR1 among SCALE's names), slot 0..7:
 *  30 TUNE_LIST                          -> count, then per slot: used (0/1), name
 *  31 TUNE_GET   slot, part              -> slot, part, record size (2 bytes), pack7: name (15 bytes, ended by a 0), used 1,
 *                    128 x the key's pitch, 16 bits, LSB first, in fifths of a cent over MIDI note 0
 *  32 TUNE_PUT   slot, part, size (2), pack7 data -> slot, part, rc (written when the last part comes in)
 *  33 TUNE_ERASE slot                    -> slot, rc            34 TUNE_USE slot -> slot, rc: the scale is that one
 * rc: 0 done (or more parts to come), 1 bad arguments, 2 the flash failed, 3 empty, 4 not an ATEK303 preset, 5 busy
 * (a USB backup streams) */
#define PX_PROTO 1u
#define PX_PAGES 8                              /* (the editor knows these; LOW CUT, the ninth, is not in its protocol) */
#define PX_NPARAMS (PX_PAGES * 4)
/* What the 1.7 and the SMK-37 have besides, for an editor that asks (cmd 40): more pages of four after those, ids from 32 */
static const int PX_MORE[][4] = {{K_CUT, K_NONE, K_NONE, K_NONE},
    {K_LFO + LFO_DEPTH, K_LFO + LFO_WAVE, K_LFO + LFO_RATE, K_LFO + LFO_DEST},
    {K_LFO + 4 + LFO_DEPTH, K_LFO + 4 + LFO_WAVE, K_LFO + 4 + LFO_RATE, K_LFO + 4 + LFO_DEST},
    {K_RATE, K_SWING, K_NONE, K_NONE},
    {K_EUC + EUC_HITS, K_EUC + EUC_STEPS, K_EUC + EUC_ROTATE, K_NONE},
    {K_TUR + TUR_LOCK, K_TUR + TUR_NOTES, K_TUR + TUR_RANGE, K_NONE},
};
static const char *const PX_MORE_NAME[][5] = {{"LOW CUT", "LOW CUT", "", "", ""},
    {"LFO 1", "DEPTH", "WAVE", "RATE", "DEST"}, {"LFO 2", "DEPTH", "WAVE", "RATE", "DEST"}, {"TIME", "RATE", "SWING", "", ""},
    {"EUCLID", "HITS", "STEPS", "ROTATE", ""}, {"TURING", "LOCK", "NOTES", "RANGE", ""},
};
#define PX_XPAGES (PX_PAGES + (int)(sizeof PX_MORE / sizeof PX_MORE[0]))
#define PX_XPARAMS (PX_XPAGES * 4)
#define PX_PART 240u                           /* the record's bytes a part (pack7: 275 on the wire) */
enum { PX_CONT, PX_LIST, PX_COUNT };
enum { RC_OK, RC_ARGS, RC_FLASH, RC_EMPTY, RC_RECORD, RC_BUSY };
static struct {
    uint8_t on;                                /* WATCH */
    int8_t preset;                             /* the preset the editor was last told of */
    uint32_t last_req, last_scan, session;
    int32_t sent[PX_XPARAMS];                  /* the values the editor has, so a change is pushed once */
    preset_t stage;                            /* a preset coming in by parts (PRESET_PUT) */
    uint32_t stage_got;                        /* its bytes in so far, in order */
    int8_t stage_slot;
    uint8_t step_sent, run_sent, ver_sent;     /* what STEP last told the editor */
    uint8_t page_sent;                         /* the page PAGE last told it */
    uint32_t last_step_push;
    uint8_t more;                              /* the editor asked for the rest (cmd 40) */
    uint32_t opt_at;                           /* an option of the editor's, to be kept when it rests (ms | 1) */
} px;
static uint8_t px_buf[340];
static uint32_t px_n;

/* the first eight pages of the protocol are what they always were; the 1.7 has moved some of those knobs on the FM-1 */
#if PLAT_SMK37
#define PX_KNOB_OF(pg) PAGE_KNOB[pg]
#define PX_NAME_OF(pg) PAGE_NAME[pg]
#else
static const int PX_KNOB_VOICE[4] = {AT_ACCENT, AT_TUNING, AT_WAVE, K_SQ + SQ_GATE}, PX_KNOB_SEQ[4] = {K_STEPS, K_SCALE, K_TEMPO, K_ROOT};
static const char *const PX_NAME_VOICE[4] = {"ACCENT", "TUNE", "WAVE", "GATE"}, *const PX_NAME_SEQ[4] = {"STEPS", "SCALE", "TEMPO", "ROOT"};
#define PX_KNOB_OF(pg) ((pg) == 1 ? PX_KNOB_VOICE : (pg) == 3 ? PX_KNOB_SEQ : PAGE_KNOB[pg])
#define PX_NAME_OF(pg) ((pg) == 1 ? PX_NAME_VOICE : (pg) == 3 ? PX_NAME_SEQ : PAGE_NAME[pg])
#endif
static int px_knob(int id) { return id < 0 || id >= PX_XPARAMS ? K_NONE : id < PX_NPARAMS ? PX_KNOB_OF(id / 4)[id % 4] : PX_MORE[id / 4 - PX_PAGES][id % 4]; }
#define PX_TIME 11                             /* the last pages as the editor counts them: the FM-1's TIME is its SEQ page */
#define PX_EUC 12
#define PX_TUR 13
static int px_page(void)
{
#if !PLAT_SMK37
    if (px.more && set.page >= PG_TUR)
        return set.page == PG_TUR ? PX_TUR : PX_EUC;
#endif
    return set.page < (px.more ? NPAGES : PX_PAGES) ? set.page : PX_PAGES - 1;
}
static int px_kind(int k)
{
    if (k == AT_WAVE || k == K_SCALE || k == K_ROOT || k == K_FX + FX_DRIVE_TYPE || k == K_FX + FX_MOD_TYPE
        || k == K_FX + FX_DLY_TIME)
        return PX_LIST;
    if (k >= K_LFO && k < K_LFO + 8)
        return (k - K_LFO) % 4 != LFO_DEPTH ? PX_LIST : PX_COUNT;
    if (k >= K_TUR && k < K_TUR + TUR_N)
        return PX_COUNT;
    if (k == K_RATE)
        return PX_LIST;
    if (k >= K_LFO && k != K_LEN && k != K_CUR)
        return PX_COUNT;
    return k == K_STEPS || k == K_TEMPO || k == K_CUT ? PX_COUNT : PX_CONT;
}
static void px_range(int k, int32_t *lo, int32_t *hi)
{
    *lo = 0;
    *hi = 16383;
    if (k == AT_WAVE)
        *hi = AT_NOSC - 1;
    else if (k == K_SCALE)
        *hi = SCALES_N - 1;
    else if (k == K_ROOT)
        *hi = 11;
    else if (k == K_FX + FX_DRIVE_TYPE)
        *hi = FX_DRIVE_TYPES - 1;
    else if (k == K_FX + FX_MOD_TYPE)
        *hi = FX_MOD_TYPES - 1;
    else if (k == K_FX + FX_DLY_TIME)
        *hi = FX_DLY_TIMES - 1;
    else if (k == K_STEPS) {
        *lo = 1;
        *hi = ACID_MAX_STEPS;
    } else if (k == K_TEMPO) {
        *lo = 30;
        *hi = 300;
    } else if (k == K_CUT)
        *hi = FX_LOWCUTS - 1;
    else if (k == K_RATE)
        *hi = RATES - 1;
    else if (k == K_SWING)
        *hi = SWING_N;
    else if (k >= K_EUC && k < K_EUC + 3) {
        *lo = k == K_EUC + EUC_STEPS;
        *hi = k == K_EUC + EUC_ROTATE ? ACID_MAX_STEPS - 1 : ACID_MAX_STEPS;
    }
    else if (k >= K_LFO && k < K_LFO + 8)
        *hi = LFO_N[(k - K_LFO) % 4] - 1;
    else if (k >= K_TUR && k < K_TUR + TUR_N) {
        *lo = k == K_TUR + TUR_NOTES;
        *hi = k == K_TUR + TUR_NOTES ? TUR_ALL : 100;
    }
}
static const char *px_list_name(int k, int i)
{
    if (k == AT_WAVE)
        return AT_OSC_NAME[i];
    if (k == K_SCALE)
        return ACID_SCALES[i].short_name;
    if (k == K_ROOT)
        return ACID_NOTE_NAMES[i];
    if (k == K_FX + FX_DRIVE_TYPE)
        return FX_DRIVE_NAME[i];
    if (k == K_RATE)
        return RATE_NAME[i];
    if (k >= K_LFO && k < K_LFO + 8)
        return (k - K_LFO) % 4 == LFO_WAVE ? LFO_WAVE_NAME[i] : (k - K_LFO) % 4 == LFO_RATE ? LFO_RATE_NAME[i] : LFO_DEST_NAME[i];
    if (k == K_FX + FX_MOD_TYPE)
        return FX_MOD_NAME[i];
    return FX_DLY_NAME[i];
}
static int32_t px_q(float x) { return (int32_t)(fm_clampf(x, 0.0f, 1.0f) * 16383.0f + 0.5f); }
static int32_t px_get(int k)
{
    if (k == AT_WAVE)
        return at_osc_index(set.param[AT_WAVE]);
    if (k >= 0 && k < AT_NPARAMS)
        return px_q(set.param[k]);
    if (k >= K_SQ && k < K_SQ + SQ_NKNOBS)
        return px_q(set.seqk[k - K_SQ]);
    if (k == K_STEPS)
        return set.steps;
    if (k == K_SCALE)
        return scale_now();
    if (k == K_TEMPO)
        return set.tempo;
    if (k == K_ROOT)
        return set.root;
    if (k == K_CUT)
        return CUT_OF(&set);
    if (k == K_RATE)
        return rate_get();
    if (k == K_SWING)
        return swing_get();
    if (k >= K_EUC && k < K_EUC + 3)
        return euc_now(k - K_EUC);
    if (k >= K_LFO && k < K_LFO + 8)
        return lfo_get((k - K_LFO) / 4, (k - K_LFO) % 4);
    if (k >= K_TUR && k < K_TUR + TUR_N)
        return tur[k - K_TUR];
    if (px_kind(k) == PX_LIST)
        return (int32_t)set.fx[k - K_FX];
    return px_q(set.fx[k - K_FX]);
}
/* a value from the editor, as a turn of the knob would set it: the same events to the render, the same redraw */
static void px_set(int k, int32_t v)
{
    int32_t lo, hi;
    px_range(k, &lo, &hi);
    v = v < lo ? lo : v > hi ? hi : v;
    if (k >= 0 && k < AT_NPARAMS) {
        float x = k == AT_WAVE ? (float)v / (float)(AT_NOSC - 1) : (float)v / 16383.0f;
        if (x == set.param[k])
            return;
        set.param[k] = x;
        post(EV_PARAM, (uint32_t)k, (uint32_t)(x * 1000.0f + 0.5f));
    } else if (k == K_CUT) {
        set.locked = (uint8_t)((set.locked & ~SET_CUT) | (uint32_t)v << 3);
        fx_low_cut((int)v);
    }
    else if (k == K_RATE)
        rate_put((int)v);
    else if (k == K_SWING)
        swing_turn(v - swing_get());
    else if (k >= K_EUC && k < K_EUC + 3) {
        euc_put(k - K_EUC, (int)v);
        return;
    }
    else if (k >= K_LFO && k < K_LFO + 8)
        lfo_put((k - K_LFO) / 4, (k - K_LFO) % 4, (int)v);
    else if (k >= K_TUR && k < K_TUR + TUR_N) {
#if PLAT_SMK37
        tur_set(k - K_TUR, k == K_TUR + TUR_NOTES ? (float)(v - 1) / (float)TUR_MAX : (float)v / 100.0f);
#else
        if (v == tur[k - K_TUR])
            return;
        tur_put(k - K_TUR, (int)v);
        if (!(ui.opts || ui.save || ui.list || ui.edit || ui.view))
            redraw_low = 1;
#endif
        return;                                /* (not the pattern's: nothing to save) */
    }
    else if (k >= K_SQ && k < K_SQ + SQ_NKNOBS) {
        float y = fm_clampf((float)v / 16383.0f, k == K_SQ + SQ_GATE ? 0.05f : 0.0f, 1.0f);
        if (y == set.seqk[k - K_SQ])
            return;
#if SEQ_KEEPS
        regrow_note(k, set.seqk[k - K_SQ]);
#endif
        set.seqk[k - K_SQ] = y;
        if (k != K_SQ + SQ_GATE)
            ui.regrow_at = plat_ms() + 120u;   /* regrow from the same seed once it rests, as the knob does */
    } else if (k == K_STEPS) {
        set.steps = (uint8_t)v;
        if (ui.cursor >= set.steps)
            ui.cursor = (uint8_t)(set.steps - 1);
    } else if (k == K_SCALE)
        scale_put(scale_pos(v));               /* the line is written again in it, as from the menu */
    else if (k == K_TEMPO)
        set.tempo = (uint16_t)v;
    else if (k == K_ROOT)
        set.root = (uint8_t)v;
    else if (px_kind(k) == PX_LIST) {
        if ((float)v == set.fx[k - K_FX])
            return;
        set.fx[k - K_FX] = (float)v;
        post(EV_FX, (uint32_t)(k - K_FX), (uint32_t)(v * 1000));
    } else {
        float y = (float)v / 16383.0f;
        if (y == set.fx[k - K_FX])
            return;
        set.fx[k - K_FX] = y;
        post(EV_FX, (uint32_t)(k - K_FX), (uint32_t)(y * 1000.0f + 0.5f));
    }
    set_dirty = 1;
    if (ui.opts || ui.save || ui.list || ui.edit || ui.view)
        ui.redraw = 1;
    else
        redraw_low = 1;
}

/* the answer being built */
static void px_begin(uint32_t cmd)
{
    px_buf[0] = 0xF0;
    px_buf[1] = 0x7D;
    px_buf[2] = 0x41;
    px_buf[3] = 0x54;
    px_buf[4] = (uint8_t)cmd;
    px_n = 5;
}
static void px_byte(uint32_t b)
{
    if (px_n < sizeof px_buf - 1u)
        px_buf[px_n++] = (uint8_t)(b & 0x7Fu);
}
#define PX_NPRESETS 32                         /* the web editor's: the first 32 (the SMK-37's others stay on it) */
static void px_v14(int32_t v)
{
    px_byte((uint32_t)v);
    px_byte((uint32_t)v >> 7);
}
static void px_str(const char *s, uint32_t max)   /* ASCII, ended by a 0 */
{
    uint32_t i;
    for (i = 0; s && i < max && s[i]; i++)
        px_byte((uint8_t)s[i] < 0x80u ? (uint8_t)s[i] : (uint8_t)'?');
    px_byte(0);
}
static void px_pack7(const uint8_t *p, uint32_t n)   /* groups of 7, each after a byte of their top bits */
{
    uint32_t i, j;
    for (i = 0; i < n; i += 7) {
        uint32_t g = n - i < 7u ? n - i : 7u, hi = 0;
        for (j = 0; j < g; j++)
            hi |= (uint32_t)(p[i + j] >> 7) << j;
        px_byte(hi);
        for (j = 0; j < g; j++)
            px_byte(p[i + j]);
    }
}
static uint32_t px_unpack7(const uint8_t *p, uint32_t n, uint8_t *out, uint32_t max)   /* bytes out, or max + 1 */
{
    uint32_t i = 0, o = 0, j;
    while (i < n) {
        uint32_t hi = p[i++], g = n - i < 7u ? n - i : 7u;
        for (j = 0; j < g; j++) {
            if (o >= max)
                return max + 1u;
            out[o++] = (uint8_t)(p[i + j] | (((hi >> j) & 1u) << 7));
        }
        i += g;
    }
    return o;
}
static void px_send(void)
{
    px_buf[px_n++] = 0xF7;
    plat_sysex_send(px_buf, px_n);
}
static void px_text(int k, char *t)
{
#if PLAT_SMK37
    if (k == K_RATE) {
        t[0] = 0;
        text_cat(t, RATE_NAME[rate_get()]);
        return;
    }
    if (k == K_SWING) {
        swing_text(t);
        return;
    }
    if (k >= K_EUC) {
        int v = px_get(k);
        t[0] = 0;
        if (k == K_TUR + TUR_NOTES && v == TUR_ALL)
            text_cat(t, "ALL");
        else
            int_text(v, t);
        if (k == K_TUR + TUR_LOCK || k == K_TUR + TUR_RANGE)
            text_cat(t, "%");
        return;
    }
#endif
    knob_text(k, t);
}
static void px_all_sent(void)
{
    int i;
    for (i = 0; i < PX_XPARAMS; i++)
        px.sent[i] = px_get(px_knob(i));
}
static void px_opt(uint32_t cmd, int i)        /* an option of the menu: its choices, the one there is, both names */
{
    char t[16];
    px_begin(cmd);
    px_byte((uint32_t)i);
    px_byte(OP_N);
    px_v14(opt_count(i));
    px_v14(opt.v[i]);
    px_str(OPT_LABEL[i], 20);
    opt_value_text(i, t);
    px_str(t, sizeof t);
    px_send();
}
static void px_value(int id)                   /* id, v14, the text as on the screen */
{
    char t[24];
    int k = px_knob(id);
    px_byte((uint32_t)id);
    px_v14(px_get(k));
    px_text(k, t);
    px_str(t, sizeof t);
}

static int px_store_bank(int slot)
{
    int ok = preset_flash(slot);
    if (!ok)
        b_ed_slot = -1;                        /* (B: what was there still is) */
    return ok;
}
static void px_name(char *dst, const uint8_t *s, uint32_t n)   /* a preset name from the editor: A-Z 0-9 space - */
{
    uint32_t i, o = 0;
    for (i = 0; i < 15u; i++)
        dst[i] = 0;
    for (i = 0; i < n && s[i] && o < 14u; i++) {
        char c = (char)s[i];
        if (c >= 'a' && c <= 'z')
            c = (char)(c - 32);
        if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '-')
            dst[o++] = c;
    }
}

int app_sysex(const uint8_t *p, uint32_t n)
{
    uint32_t cmd, i;
    const uint8_t *a;
    if (n < 3u || p[0] != 0x7Du || p[1] != 0x41u || p[2] != 0x54u)
        return 0;                              /* not ours */
    if (n < 4u)
        return 1;
    cmd = p[3];
    a = p + 4;
    n -= 4u;
    px.last_req = plat_ms();
    switch (cmd) {
    case 1:                                    /* INFO */
        px_begin(1);
        px_str(APP_VERSION, 16);
        px_byte(PX_PROTO);
        px_byte(PX_NPARAMS);
        px_byte(PX_NPRESETS);
        px_byte(PX_PAGES);
        px_v14((int32_t)sizeof(preset_t));
        px_byte(PX_PART);
        px_byte(PX_PART >> 7);
        px_send();
        break;
    case 2: {                                  /* DESC */
        int id, k, pg;
        int32_t lo, hi;
        if (n != 1u)
            break;
        if ((k = px_knob(id = a[0])) == K_NONE) {
            if (id < PX_NPARAMS || id >= PX_XPARAMS)
                break;
            px_begin(2);                       /* no knob there: kind 3, and nothing else */
            px_byte((uint32_t)id);
            px_byte(3);
            px_send();
            break;
        }
        pg = id / 4;
        px_range(k, &lo, &hi);
        px_begin(2);
        px_byte((uint32_t)id);
        px_byte((uint32_t)px_kind(k));
        px_v14(lo);
        px_v14(hi);
        px_byte((uint32_t)pg);
        px_str(pg < PX_PAGES ? PX_NAME_OF(pg)[id % 4] : PX_MORE_NAME[pg - PX_PAGES][1 + id % 4], 16);
        px_str(pg < PX_PAGES ? PAGE_TAB[pg] : PX_MORE_NAME[pg - PX_PAGES][0], 16);
        if (px_kind(k) == PX_LIST) {
            px_byte((uint32_t)(hi + 1));
            for (i = 0; i <= (uint32_t)hi; i++)
                px_str(px_list_name(k, (int)i), 16);
        } else
            px_byte(0);
        px_send();
        break;
    }
    case 3:                                    /* GET */
        if (n != 1u || px_knob(a[0]) == K_NONE)
            break;
        px_begin(3);
        px_value(a[0]);
        px_send();
        break;
    case 4:                                    /* SET */
        if (n != 3u || px_knob(a[0]) == K_NONE)
            break;
        px_set(px_knob(a[0]), (int32_t)(a[1] | (uint32_t)a[2] << 7));
        px.sent[a[0]] = px_get(px_knob(a[0]));   /* the editor knows it: no push of its own change */
        px_begin(4);
        px_value(a[0]);
        px_send();
        break;
    case 5:                                    /* DUMP */
        px_begin(5);
        px_byte((uint32_t)(cur_preset < PX_NPRESETS ? cur_preset + 1 : 0));
        px_byte(set_dirty ? 1u : 0u);
        px_byte((uint32_t)px_page());
        px_all_sent();                         /* (the ones past these too: it asks for them next) */
        for (i = 0; i < PX_NPARAMS; i++)
            px_v14(px.sent[i]);
        px.preset = cur_preset;
        px_send();
        break;
    case 6:                                    /* WATCH */
        if (n != 1u)
            break;
        px.on = a[0] ? 1u : 0u;
        px.session = plat_usb_session();
        if (!px.on)
            px.more = 0;
        px.page_sent = set.page;
        px.preset = cur_preset;
        px_all_sent();
        px_begin(6);
        px_byte(px.on);
        px_send();
        break;
    case 7:                                    /* PING */
        px_begin(7);
        px_byte(0);
        px_send();
        break;
    case 10: {                                 /* PATTERN */
        const acid_grid_t *g = &sq.grid;
        px_begin(10);
        px_byte((uint32_t)seq_len());
        px_byte(set.root);
        px_byte((uint32_t)(set.octave + 2));
        px_byte(set.scale);
        px_byte(set.locked & SET_LOCK ? 1u : 0u);
        px_byte(sq.has_undo ? 1u : 0u);
        px_byte(sq.running ? 1u : 0u);
        px_byte(sq.step);
        px_byte(grid_version);
        {
            uint32_t mask = 0, k;
            for (k = 0; k < (uint32_t)ACID_SCALES[set.scale].n; k++)
                mask |= 1u << (((ACID_SCALES[set.scale].s[k] % 12) + 12) % 12);
            px_byte(mask);
            px_byte(mask >> 7);
        }
        for (i = 0; i < ACID_MAX_STEPS; i++) {
            int semi = acid_semi_of(g->deg[i], g->oct[i], set.scale) + 24;
            uint32_t st = !g->gate[i] ? 0u : g->tie[i] ? 2u : 1u;
            px_byte(st | (g->accent[i] ? 4u : 0u) | (g->slide[i] ? 8u : 0u));
            px_byte((uint32_t)(semi < 0 ? 0 : semi > 59 ? 59 : semi));
        }
        px.ver_sent = (uint8_t)(grid_version & 0x7Fu);
        px_send();
        break;
    }
    case 12: {                                 /* STEP_SET */
        uint32_t st, rc = RC_OK;
        if (n != 5u || a[0] >= ACID_MAX_STEPS)
            break;
        st = a[1];
        if (st > 2u || a[2] > 59u)
            rc = RC_ARGS;
        else if (st == 1u) {                   /* the note, then its accent and slide: one edit for UNDO */
            post(EV_EDIT, a[0], (uint32_t)ED_NOTE | (uint32_t)(a[2] - 24u + 64u) << 8);
            post(EV_EDIT, a[0], (uint32_t)(ED_SETART | ED_KEEP) | (uint32_t)((a[3] ? 1u : 0u) | (a[4] ? 2u : 0u)) << 8);
        } else
            post(EV_EDIT, a[0], (uint32_t)ED_SETGATE | st << 8);
        if (rc == RC_OK) {
            set_dirty = 1;
            ui.redraw = 1;
        }
        px_begin(12);
        px_byte(a[0]);
        px_byte(rc);
        px_send();
        break;
    }
    case 14: {                                 /* SEQ: the pattern's buttons */
        uint32_t op, arg;
        if (n < 1u || (op = a[0]) > 5u)
            break;
        arg = n > 1u ? a[1] : 0u;
        if (op == 0u)
            post(EV_GENERATE, 0, 0);
        else if (op <= 3u)
            post(EV_MUTATE, op == 1u ? ACID_MUT_TIME : op == 2u ? ACID_MUT_PITCH : ACID_MUT_ARTICULATION,
                 (arg & 3u) * 16u);
        else if (op == 4u)
            post(EV_UNDO, 0, 0);
        else
            set.locked = (uint8_t)((set.locked & ~SET_LOCK) | (arg ? SET_LOCK : 0u));
        set_dirty = 1;
        ui.redraw = 1;
        px_begin(14);
        px_byte(op);
        px_byte(set.locked & SET_LOCK ? 1u : 0u);
        px_send();
        break;
    }
    case 15: {                                 /* TRANSPORT */
        uint32_t want;
        if (n != 1u || a[0] > 2u)
            break;
        want = a[0] == 2u ? sq.running : a[0] && !seq_off();
        if (a[0] != 2u && want != sq.running)
            post(EV_PLAY, 0, 0);
        px_begin(15);
        px_byte(want ? 1u : 0u);
        px_v14(set.tempo);
        px_send();
        break;
    }
    case 16: {                                 /* PAGE */
        uint32_t pg = n == 1u ? a[0] : 0u;
#if !PLAT_SMK37
        if (px.more && pg >= PX_TIME)
            pg = pg == PX_TIME ? 3u : pg == PX_EUC ? PG_EUC : pg == PX_TUR ? PG_TUR : 127u;
#endif
        if (n > 1u || (n == 1u && pg >= (px.more ? NPAGES : PX_PAGES)))
            break;
        if (n == 1u && !ui.save && !ui.opts && set.page != pg) {
            set.page = (uint8_t)pg;
            ui.edit = 0;
            ui.list = 0;
            set_dirty = 1;
            ui.redraw = 1;
        }
        px.page_sent = set.page;
        px_begin(16);
        px_byte((uint32_t)px_page());
        px_send();
        break;
    }
    case 26: {                                 /* PRESET_RENAME */
        uint32_t slot, rc = RC_OK;
        char name[15];
        if (n < 1u || (slot = a[0]) >= NSLOTS)
            break;
        px_name(name, a + 1, n - 1u);
        if (!pre_at((int)slot)->used)
            rc = RC_EMPTY;
        else if (!name[0])
            rc = RC_ARGS;
        else if (backup_hold)
            rc = RC_BUSY;
        else {
            for (i = 0; i < 15u; i++)
                pre_edit(slot)->name[i] = name[i];
            rc = px_store_bank((int)slot) ? RC_OK : RC_FLASH;
        }
        px_begin(26);
        px_byte(slot);
        px_byte(rc);
        px_send();
        ui.redraw = 1;
        break;
    }
    case 20: {                                 /* PRESET_LIST */
        uint32_t start, count;
        if (n != 2u || (start = a[0]) >= NSLOTS || (count = a[1]) < 1u || count > 16u)
            break;
        if (start + count > NSLOTS)
            count = NSLOTS - start;
        px_begin(20);
        px_byte(start);
        px_byte(count);
        for (i = start; i < start + count; i++) {
            px_byte(pre_at((int)i)->used);
            px_str(pre_at((int)i)->used ? pre_at((int)i)->name : "", 15);
        }
        px_send();
        break;
    }
    case 21: {                                 /* PRESET_GET */
        uint32_t slot, part, off, len;
        if (n != 2u || (slot = a[0]) >= NSLOTS || (off = (part = a[1]) * PX_PART) >= sizeof(preset_t))
            break;
        len = sizeof(preset_t) - off < PX_PART ? (uint32_t)sizeof(preset_t) - off : PX_PART;
        px_begin(21);
        px_byte(slot);
        px_byte(part);
        px_v14((int32_t)sizeof(preset_t));
        px_pack7((const uint8_t *)pre_at((int)slot) + off, len);
        px_send();
        break;
    }
    case 22: {                                 /* PRESET_PUT */
        uint32_t slot, part, size, got, rc = RC_OK;
        if (n < 5u || (slot = a[0]) >= NSLOTS)
            break;
        part = a[1];
        size = a[2] | (uint32_t)a[3] << 7;
        if (size != sizeof(preset_t))
            rc = RC_RECORD;
        else if (backup_hold)
            rc = RC_BUSY;
        else if (part * PX_PART != (part ? px.stage_got : 0u) || (part && px.stage_slot != (int8_t)slot))
            rc = RC_ARGS;                      /* the parts in order, one preset at a time */
        else {
            if (!part)
                px.stage_got = 0;
            px.stage_slot = (int8_t)slot;
            got = px_unpack7(a + 4, n - 4u, (uint8_t *)&px.stage + px.stage_got, (uint32_t)sizeof(preset_t) - px.stage_got);
            if (got > (uint32_t)sizeof(preset_t) - px.stage_got || (got != PX_PART && px.stage_got + got != sizeof(preset_t)))
                rc = RC_ARGS;
            else if ((px.stage_got += got) == sizeof(preset_t)) {   /* the last part: check it, then keep it */
                if (px.stage.s.magic != SET_MAGIC || !px.stage.used)
                    rc = RC_RECORD;
                else {
                    px_name(pre_edit((int)slot)->name, (const uint8_t *)px.stage.name, 15);
                    pre_edit((int)slot)->s = px.stage.s;
                    pre_edit(slot)->used = 1;
                    post(EV_DROP, (uint32_t)slot, 0);
                    rc = px_store_bank((int)slot) ? RC_OK : RC_FLASH;
                }
                px.stage_got = 0;
            }
        }
        if (rc != RC_OK)
            px.stage_got = 0;
        px_begin(22);
        px_byte(slot);
        px_byte(part);
        px_byte(rc);
        px_send();
        ui.redraw = 1;
        break;
    }
    case 23:                                   /* PRESET_LOAD */
    case 25: {                                 /* PRESET_ERASE */
        uint32_t slot, rc = RC_OK;
        if (n < 1u || (slot = a[0]) >= NSLOTS)
            break;
        if (!pre_at((int)slot)->used)
            rc = RC_EMPTY;
        else if (cmd == 23)
            post(EV_LOAD, slot, n > 1u && a[1] ? 1u : 0u);
        else if (backup_hold)
            rc = RC_BUSY;
        else {
            preset_delete((int)slot);
            rc = pre_at((int)slot)->used ? RC_FLASH : RC_OK;
        }
        px_begin(cmd);
        px_byte(slot);
        px_byte(rc);
        px_send();
        ui.redraw = 1;
        break;
    }
    case 24: {                                 /* PRESET_SAVE */
        uint32_t slot, rc = RC_OK;
        char name[15];
        if (n < 1u || (slot = a[0]) >= NSLOTS)
            break;
        px_name(name, a + 1, n - 1u);
        if (!name[0])
            rc = RC_ARGS;
        else if (backup_hold)
            rc = RC_BUSY;
        else {
            preset_save((int)slot, name);
            rc = cur_preset == (int8_t)slot && !set_dirty ? RC_OK : RC_FLASH;
        }
        px.preset = cur_preset;
        px_begin(24);
        px_byte(slot);
        px_byte(rc);
        px_send();
        ui.redraw = 1;
        break;
    }
#if FM1B_MIRROR
    case 44:                                   /* BAND: a viewer draws it (1, and again within 6 s) or not (0) */
        if (n != 1u)
            break;
        band_ask(a[0]);
        px_begin(44);
        px_byte(1);                            /* the drawing's version (tools/banda) */
        px_byte(band.on);
        px_send();
        break;
#endif
    case 40:                                   /* MORE */
        px.more = 1;
        px_begin(40);
        px_byte(PLAT_SMK37);
        px_byte(PX_XPAGES);
        px_byte(NSLOTS / 16);
        px_byte(OP_N);
        px_v14(cur_preset + 1);
        px_byte((uint32_t)px_page());
        px_send();
        break;
    case 42:                                   /* OPT */
        if (n == 1u && a[0] < OP_N)
            px_opt(42, a[0]);
        break;
    case 43: {                                 /* OPT_SET: step after step, as the menu's knob */
        int v, was;
        if (n != 3u || a[0] >= OP_N)
            break;
        v = a[1] | a[2] << 7;
        if (v < opt_count(a[0]))
            for (was = -1; opt.v[a[0]] != v && opt.v[a[0]] != was; ) {
                was = opt.v[a[0]];
                opt_change(a[0], v > was ? 1 : -1);
                px.opt_at = plat_ms() | 1u;
            }
        ui.redraw = 1;
        px_opt(43, a[0]);
        break;
    }
#if PLAT_SMK37
    case 30:                                   /* TUNE_LIST */
        px_begin(30);
        px_byte(TUNES);
        for (i = 0; i < TUNES; i++) {
            px_byte(tune_at((int)i) ? 1u : 0u);
            px_str(tune_at((int)i) ? tune_at((int)i)->name : "", 15);
        }
        px_send();
        break;
    case 31: {                                 /* TUNE_GET */
        uint32_t off;
        const tune_t *t;
        if (n != 2u || !(t = tune_at(a[0])) || (off = a[1] * PX_PART) >= sizeof(tune_t))
            break;
        px_begin(31);
        px_byte(a[0]);
        px_byte(a[1]);
        px_v14((int32_t)sizeof(tune_t));
        px_pack7((const uint8_t *)t + off, sizeof(tune_t) - off < PX_PART ? (uint32_t)sizeof(tune_t) - off : PX_PART);
        px_send();
        break;
    }
    case 32: {                                 /* TUNE_PUT: by parts, as PRESET_PUT (and in the same room: slots from 64) */
        uint32_t part, got, left, rc = RC_OK;
        tune_t *t = (tune_t *)(void *)&px.stage;
        if (n < 5u || a[0] >= TUNES)
            break;
        part = a[1];
        if (!part) {
            px.stage_got = 0;
            px.stage_slot = (int8_t)(64 + a[0]);
        }
        left = (uint32_t)sizeof(tune_t) - px.stage_got;
        if ((a[2] | (uint32_t)a[3] << 7) != sizeof(tune_t))
            rc = RC_RECORD;
        else if (backup_hold)
            rc = RC_BUSY;
        else if (part * PX_PART != px.stage_got || px.stage_slot != (int8_t)(64 + a[0])
                 || (got = px_unpack7(a + 4, n - 4u, (uint8_t *)t + px.stage_got, left)) > left || (got != PX_PART && got != left))
            rc = RC_ARGS;
        else if ((px.stage_got += got) == sizeof(tune_t)) {
            char name[15];
            px_name(name, (const uint8_t *)t->name, 15);
            for (i = 0; i < 15u; i++)
                t->name[i] = name[i];
            if (!name[0] || t->used != 1u)
                rc = RC_RECORD;
            else
                rc = tune_write(a[0], t) ? RC_OK : RC_FLASH;
            px.stage_got = 0;
        }
        if (rc != RC_OK)
            px.stage_got = 0;
        px_begin(32);
        px_byte(a[0]);
        px_byte(part);
        px_byte(rc);
        px_send();
        ui.redraw = 1;
        break;
    }
    case 33:                                   /* TUNE_ERASE */
    case 34: {                                 /* TUNE_USE */
        uint32_t rc = RC_OK;
        if (n != 1u || a[0] >= TUNES)
            break;
        if (!tune_at(a[0]))
            rc = RC_EMPTY;
        else if (cmd == 34)
            scale_put(scale_pos(ACID_USER + a[0]));
        else if (backup_hold)
            rc = RC_BUSY;
        else
            rc = tune_write(a[0], 0) ? RC_OK : RC_FLASH;
        px_begin(cmd);
        px_byte(a[0]);
        px_byte(rc);
        px_send();
        ui.redraw = 1;
        break;
    }
#endif
    default:
        break;                                 /* unknown: no answer */
    }
    return 1;
}

/* the pushes, from app_frame: nothing to do unless an editor watches */
static void px_tick(uint32_t now)
{
    uint32_t i, pushed = 0;
    if (px.opt_at && now - px.opt_at > 1200u && !ui.opts && !backup_hold) {   /* the editor's options, kept once they rest */
        px.opt_at = 0;
        opt_close();
    }
    if (!px.on)
        return;
    if (now - px.last_req > 3000u || plat_usb_session() != px.session) {
        px.on = 0;                             /* the editor went away: asleep again */
        return;
    }
    if (now - px.last_scan < 20u)
        return;
    px.last_scan = now;
    if (cur_preset != px.preset) {             /* another preset: the editor reads everything again */
        px.preset = cur_preset;
        px_all_sent();
        px_begin(9);
        px_byte((uint32_t)(cur_preset < PX_NPRESETS ? cur_preset + 1 : 0));
        px_send();
        return;
    }
    if (set.page != px.page_sent && plat_sysex_room() >= 16u) {   /* the FM-1 turned to another page: PAGE */
        px.page_sent = set.page;
        px_begin(16);
        px_byte((uint32_t)px_page());
        px_send();
    }
    if (now - px.last_step_push >= 40u && plat_sysex_room() >= 16u
        && (sq.step != px.step_sent || sq.running != px.run_sent || (grid_version & 0x7Fu) != px.ver_sent)) {
        px.last_step_push = now;               /* the step playing, or a new pattern: STEP */
        px.step_sent = sq.step;
        px.run_sent = sq.running;
        px.ver_sent = (uint8_t)(grid_version & 0x7Fu);
        px_begin(13);
        px_byte(px.step_sent);
        px_byte(px.run_sent);
        px_byte(px.ver_sent);
        px_send();
    }
    for (i = 0; i < (px.more ? PX_XPARAMS : PX_NPARAMS) && pushed < 4u; i++) {   /* a few a pass, the latest value of each */
        int32_t v = px_get(px_knob((int)i));
        if (px_knob((int)i) == K_NONE || v == px.sent[i] || plat_sysex_room() < 48u)
            continue;
        px.sent[i] = v;
        px_begin(8);
        px_value((int)i);
        px_send();
        pushed++;
    }
}

/* the band on a computer: 45, where it is (20 times a second while it moves), and 46, the rest (when it changes) */
#if FM1B_MIRROR
static void band_fix(uint8_t *b)
{
    const acid_grid_t *g = &sq.grid;
    int i;
    for (i = 0; i < (int)BAND_FIX; i++)
        b[i] = 0;
    b[0] = set.page;
    b[1] = (uint8_t)seq_len();
    b[2] = opt.v[OP_COLOR];
    b[3] = (uint8_t)set.octave;
    b[4] = (uint8_t)sq_xpose;
    b[5] = set.locked;
    b[6] = set.pattern.rate;
    b[7] = set.lfo[0];
    b[8] = set.lfo[1];
    b[9] = set.lfo[2];
    for (i = 0; i < ACID_MAX_STEPS; i++)
        b[13 + i / 2] |= (uint8_t)(((g->gate[i] ? 1 : 0) | (g->tie[i] ? 2 : 0) | (g->accent[i] ? 4 : 0) | (g->slide[i] ? 8 : 0)) << (i % 2 * 4));
}
static void band_off(void)
{
    if (!band.on)
        return;
    band.on = 0;
    mr_rows_dirty(ANIM_Y, ANIM_H);             /* its pixels again */
}
static void band_ask(int on)
{
    if (!on)
        band_off();
    else if (!band.on || band.session != plat_usb_session()) {
        band.on = 1;
        band.session = plat_usb_session();
        band.flags = 255;
        band.fix_at = plat_ms() - 1000u;
    }
    band.heard = plat_ms();
}
static void band_tick(uint32_t now, uint32_t dt)   /* dt: since anim_beats was moved */
{
    uint8_t f[BAND_FIX], d[18], fl;
    float bar16, beats, ph;
    uint32_t n = 0, i;
    int moves;
    if (!band.on)
        return;
    if (now - band.heard > 6000u || plat_usb_session() != band.session) {
        band_off();
        return;
    }
    if (!mirror_on || plat_sysex_room() < 100u)
        return;
    band_fix(f);
    if (now - band.fix_at >= 1000u || memcmp(f, band.fix, sizeof f)) {
        memcpy(band.fix, f, sizeof f);
        band.fix_at = now;
        px_begin(46);
        px_pack7(f, sizeof f);
        px_send();
    }
    fl = (uint8_t)((ui.opts || ui.save || ui.list || ui.edit || ui.view || band_steps() || hc ? 0 : 1) | (sq.running ? 2 : 0));
    moves = (fl & 1) && ((fl & 2) || set.page >= PG_BAND_MOVES);
    if (fl == band.flags && now - band.at < (moves ? 50u : 500u))
        return;
    band.flags = fl;
    band.at = now;
    bar16 = sq.running && sq.t16 > 0.0f ? 1.0f / sq.t16 : (float)set.tempo * (1.0f / 15.0f);   /* sixteenths a second */
    beats = anim_beats + (sq.running && dt < 500u ? (float)dt * 0.001f * 0.25f * bar16 : 0.0f);
    ph = sq.running && sq.period > 0.0f ? clamp01(sq.step_time / sq.period) : 0.0f;
    d[n++] = fl;
    d[n++] = sq.step;
    d[n++] = (uint8_t)(ph * 255.0f);
    d[n++] = (uint8_t)(sq.period < 0.0f ? 0.0f : sq.period > 2.0f ? 250.0f : sq.period * 125.0f + 0.5f);   /* a step, in 8 ms */
    memcpy(d + n, &beats, 4);
    memcpy(d + n + 4, &bar16, 4);
    n += 8;
    memcpy(d + n, &lfo_n, 4);
    i = (uint32_t)(clamp01(lfo_at) * 65535.0f);
    d[n + 4] = (uint8_t)i;
    d[n + 5] = (uint8_t)(i >> 8);
    px_begin(45);
    px_pack7(d, sizeof d);
    px_send();
}
#endif

void app_ui_init(void)
{
    theme_apply(opt.v[OP_COLOR], opt.v[OP_CONTRAST]);
    touch_on(1);
    lcd_fill(0, 0, 240, 240, C_BLACK);
    intro_on = 1;
    intro_t0 = plat_ms();
    ui.redraw = 1;
}

void app_frame(void)
{
    static int32_t last_note = -2;
    static uint8_t last_acc, last_slide, last_step = 255, last_run;
    static uint32_t last_seed, last_count, last_grid;
    static int last_batt = -2;
    uint32_t now = plat_ms();
    input();
    speak();
    ann_tick(now);
    px_tick(now);
    if (intro_on) {                            /* the intro: its frames until it ends or a key is touched */
        static uint32_t last_intro;
        uint32_t ms = now - intro_t0;
        if (ui.keys || ui.btn || ms >= INTRO_END_MS) {
            intro_on = 0;
            anim_beats = 0.0f;                 /* (the same scene a round on) */
            lcd_fill(0, 0, 240, 240, C_BLACK);
            ui.redraw = 1;
        } else {
            if (now - last_intro >= 30u) {
                last_intro = now;
                draw_intro(ms);
            }
            return;
        }
    }
    if (plat_battery() != last_batt) {         /* the battery's bars (header) */
        last_batt = plat_battery();
        ui.redraw = 1;
    }
#if PLAT_SMK37
    {                                          /* a pad held or let go, a lock changed: the dials (their rings) */
        static uint32_t last_held;
        static uint8_t last_lock;
        if (smk.held != last_held || lock_n != last_lock) {
            last_held = smk.held;
            last_lock = lock_n;
            redraw_low = 1;
        }
        if (redraw_low && (ui.opts || ui.save || ui.list || ui.edit || ui.view))
            redraw_low = 0;                    /* (no dials there) */
    }
#endif
    if (ui.view == VIEW_SCALE) {               /* its octave: the keys down */
        static uint64_t last_keys;
        if (plat_keys37() != last_keys) {
            last_keys = plat_keys37();
            ui.redraw = 1;
        }
    }
#if !PLAT_SMK37
    {                                          /* a step held or let go, a lock changed: the dials */
        static uint32_t last_held;
        static uint8_t last_lock;
        if (stp.held != last_held || lock_n != last_lock) {
            last_held = stp.held;
            last_lock = lock_n;
            if (!(ui.opts || ui.save || ui.list || ui.edit || ui.view))
                redraw_low = 1;
            else if (ui.edit)
                ui.redraw = 1;
        }
    }
#endif
    if (ui_note != last_note || ui_accent != last_acc || ui_slide != last_slide || sq.step != last_step
        || sq.running != last_run || set.pattern.seed != last_seed || set.mutation_counter != last_count || grid_version != last_grid) {
        last_grid = grid_version;
        last_note = ui_note;
        last_acc = ui_accent;
        last_slide = ui_slide;
        last_step = sq.step;
        last_run = sq.running;
        last_seed = set.pattern.seed;
        last_count = set.mutation_counter;
        if (ui.opts || ui.save || ui.list || ui.edit || ui.view)
            ui.redraw = 1;                     /* (the main page: nothing of this shows; its header, below) */
    }
    {                                          /* the main page's header: the preset, PLAY or NEXT */
        static uint32_t last_head = 0xFFFFFFFFu;
        uint32_t hd = (uint32_t)(cur_preset + 1) | (uint32_t)sq.running << 8 | (uint32_t)(pend_preset >= 0 || pend_gen) << 9;
        hd |= (uint32_t)loop_on() << 10;
#if PLAT_SMK37
        static uint8_t blink;
        if (smk.live && blink != (now % 500u < 250u)) {
            blink = !blink;
            if (ui.opts || ui.save || ui.list || ui.edit || ui.view)
                ui.redraw = 1;
            else
                redraw_head = 1;
        }
#endif
        if (hd != last_head) {
#if PLAT_SMK37
            if ((hd & ~last_head) >> 9 & 1u && ui.msg_until) {   /* (NEXT at once, not under the last message) */
                ui.msg_until = 0;
                ui.redraw = 1;
            }
#endif
            last_head = hd;
            redraw_head = 1;
        }
    }
    if (ui.list && now >= ui.list_until) {
        ui.list = 0;
        ui.redraw = 1;
    }
    if (ui.msg_until && now >= ui.msg_until) {
        ui.msg_until = 0;
        ui.redraw = 1;
    }
    {                                          /* the ride moves at the tempo while the sequencer runs */
        static uint32_t last_anim;
        uint32_t dt = now - last_anim;
        if ((set.page >= PG_LFO || band_steps()) && dt >= 60u) { /* the LFOs: they go on when stopped too */
            last_anim = now;
            if (sq.running && dt < 500u) {
                anim_beats += (float)dt * 0.001f / (4.0f * sq.t16);
                if (anim_beats > RIDE_CYCLE)
                    anim_beats -= RIDE_CYCLE;
            }
            if (!ui.redraw && !ui.opts && !ui.save && !ui.list && !ui.edit && !ui.view)
                draw_ride();
        } else
        if (dt >= ANIM_MS) {
            last_anim = now;
            if (sq.running && dt < 500u) {
                anim_beats += (float)dt * 0.001f / (4.0f * sq.t16);
                if (anim_beats > RIDE_CYCLE)   /* (keeps the floats fine: the biomes have come round) */
                    anim_beats -= RIDE_CYCLE;
                if (!ui.redraw && !ui.opts && !ui.save && !ui.list && !ui.edit && !ui.view)
                    draw_ride();
            }
        }
#if FM1B_MIRROR
        band_tick(now, now - last_anim);
#endif
    }
    if (ui.redraw) {
        ui.redraw = 0;
        redraw_head = 0;
        redraw_low = 0;
        draw();
    } else {
        if (redraw_head) {
            redraw_head = 0;
            cv_begin(240, 32, C_BLACK);
            draw_header();
            cv_blit(0, 0);
        }
        if (redraw_low) {
            redraw_low = 0;
#if !PLAT_SMK37
            if (set.page == PG_EUC) {          /* (its values are part of the ring's screen) */
                draw_euclid();
                return;
            }
#endif
            cv_begin(240, 240 - (ANIM_Y + ANIM_H), C_BLACK);
            draw_lower();
            cv_blit(0, ANIM_Y + ANIM_H);
        }
    }
}

/* backup and restore over USB (fm1-base: tools/fm1_backup.py, --magic AT64): the settings and the four preset banks.
 * Saving happens only on SAVE, so there is nothing to flush; while a backup streams, SAVE waits */
int app_backup_playing(void) { return sq.running; }
void app_backup_flush(void) {}
void app_backup_hold(int on) { backup_hold = (uint8_t)on; }
void app_backup_restored(void)
{
    store_load();
    cur_preset = -1;
    pend_preset = -1;
    loaded_preset = -1;
    chain.n = 0;
    pt.naming = 0;
    pt.over = b_ed_slot = -1;
    draft_drop(255);
    pend_gen = 0;
    set_dirty = 0;
    post(EV_APPLY, 0, 0);
    ui.redraw = 1;
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "note"))
        *got = ui_note;
    else if (!strcmp(what, "tempo"))
        *got = set.tempo;
    else if (!strcmp(what, "notedecay"))       /* ms: the time constant the note that sounds started with */
        *got = (int)(-1000.0f / (SR * fm_logf(voice.main_c)) + 0.5f);
    else if (!strcmp(what, "octave"))
        *got = set.octave;
    else if (!strcmp(what, "page"))
        *got = set.page;
    else if (!strcmp(what, "dirty"))
        *got = set_dirty;
    else if (!strcmp(what, "accent"))
        *got = ui_accent;
    else if (!strcmp(what, "slide"))
        *got = ui_slide;
    else if (!strcmp(what, "wave"))           /* the WAVE list's entry, 0 (SAW) .. AT_NOSC - 1 (SQUARE) */
        *got = at_osc_index(set.param[AT_WAVE]);
    else if (!strcmp(what, "cutoff"))
        *got = (int)(set.param[AT_CUTOFF] * 100.0f + 0.5f);
    else if (!strcmp(what, "watching"))       /* the web editor's WATCH: on while it keeps asking */
        *got = px.on;
    else if (!strcmp(what, "knobcc"))         /* the knob CCs sent (K1..K4 as CC 74..77) */
        *got = (int)knob_cc_count;
    else if (!strcmp(what, "reso"))
        *got = (int)(set.param[AT_RESONANCE] * 100.0f + 0.5f);
    else if (!strcmp(what, "decay"))
        *got = (int)(set.param[AT_DECAY] * 100.0f + 0.5f);
    else if (!strcmp(what, "accentk"))         /* the ACCENT knob (accent: the note playing) */
        *got = (int)(set.param[AT_ACCENT] * 100.0f + 0.5f);
    else if (!strcmp(what, "density"))
        *got = (int)(set.seqk[SQ_DENSITY] * 100.0f + 0.5f);
    else if (!strcmp(what, "slides"))
        *got = (int)(set.seqk[SQ_SLIDE] * 100.0f + 0.5f);
#if PLAT_SMK37
    else if (!strcmp(what, "volume"))
        *got = opt.volume;
    else if (!strcmp(what, "saveyes"))
        *got = ui.save_yes;
    else if (!strcmp(what, "bend"))            /* the pitch wheel in the voice, hundredths of a semitone */
        *got = (int)(voice.bend * 100.0f + (voice.bend < 0.0f ? -0.5f : 0.5f));
    else if (!strncmp(what, "padrgb", 6) && what[6])   /* padrgbN: pad N's light, 0xRRGGBB */
        *got = (int)smk.pad_rgb[atoi(what + 6) & 15];
#endif
    else if (!strcmp(what, "envmod"))
        *got = (int)(set.param[AT_ENVMOD] * 100.0f + 0.5f);
    else if (!strcmp(what, "running"))
        *got = sq.running;
#if PLAT_SMK37
    else if (!strcmp(what, "clkthru"))         /* the computer's clock, passed on to the jack: messages */
        *got = (int)thru_r;
    else if (!strcmp(what, "clkthrulast"))     /* ... the last one's status: 248 a clock, 250 start, 251 continue, 252 stop */
        *got = thru_r ? (int)(thru_q[(thru_r - 1u) % MO_N].pkt >> 8 & 0xFFu) : 0;
#endif
    else if (!strcmp(what, "delayms"))         /* the delay's time */
        *got = (int)(fx_delay_seconds() * 1000.0f + 0.5f);
#if PLAT_SMK37
    else if (!strcmp(what, "live"))
        *got = smk.live;
#endif
    else if (!strcmp(what, "cents"))           /* the last note's, off its semitone */
        *got = (int)(voice.detune * 100.0f + (voice.detune < 0.0f ? -0.5f : 0.5f));
    else if (!strcmp(what, "swing"))
        *got = 50 + swing_get();
    else if (!strcmp(what, "rate"))            /* RATE_NAME's index */
        *got = rate_get();
#if PLAT_SMK37
    else if (!strcmp(what, "clkout"))
        *got = (int)clk_out;
#endif
    else if (!strcmp(what, "step"))
        *got = sq.step;
    else if (!strcmp(what, "seed"))
        *got = (int)(set.pattern.seed & 0x7FFFFFFFu);
    else if (!strcmp(what, "mutations"))
        *got = (int)set.mutation_counter;
    else if (!strcmp(what, "root"))
        *got = set.root;
    else if (!strcmp(what, "drive_type"))
        *got = (int)set.fx[FX_DRIVE_TYPE];
    else if (!strcmp(what, "mod_type"))
        *got = (int)set.fx[FX_MOD_TYPE];
    else if (!strcmp(what, "dly_mix"))
        *got = (int)(set.fx[FX_DLY_MIX] * 100.0f + 0.5f);
    else if (!strcmp(what, "cut"))             /* LOW CUT, 0 off .. 7 */
        *got = (int)CUT_OF(&set);
#if PLAT_SMK37
    else if (!strncmp(what, "lfo", 3) && what[3] >= '1' && what[3] <= '2' && what[4]) {   /* lfo1wave .. lfo2depth, lfo1now */
        const char *f = what + 4;
        int l = what[3] - '1';
        *got = !strcmp(f, "now") ? lfo_said[l] : lfo_get(l, !strcmp(f, "wave") ? LFO_WAVE : !strcmp(f, "rate") ? LFO_RATE
                                                         : !strcmp(f, "dest") ? LFO_DEST : LFO_DEPTH);
    }
#endif
    else if (!strcmp(what, "algo"))            /* the generator the pattern came from: 5 acid, 6 riffs */
        *got = set.pattern.algorithm_version;
    else if (!strcmp(what, "rev_mix"))
        *got = (int)(set.fx[FX_REV_MIX] * 100.0f + 0.5f);
    else if (!strcmp(what, "rev_size"))        /* (PRE-DELAY up to 1.6) */
        *got = (int)(set.fx[FX_REV_PRE] * 100.0f + 0.5f);
    else if (!strcmp(what, "edit"))
        *got = ui.edit;
    else if (!strcmp(what, "mutgt0"))
        *got = set.mutation_counter > 0;
    else if (!strcmp(what, "optpatt"))
        *got = opt.v[OP_PATT];
#if PLAT_SMK37
    else if (!strcmp(what, "len"))
        *got = seq_len();
    else if (!strcmp(what, "rec"))
        *got = rec_on();
    else if (!strcmp(what, "cursor37"))
        *got = ui.cursor;
    else if (!strcmp(what, "stepsn"))
        *got = seq_len();
    else if (!strcmp(what, "hitsgt1"))
        *got = euc_count() > 1;
    else if (!strcmp(what, "hitsgt0"))
        *got = euc_count() > 0;
    else if (!strcmp(what, "viewbase"))
        *got = view_base();
    else if (!strcmp(what, "cutmoved"))
        *got = set.param[AT_CUTOFF] > 0.01f;
    else if (!strcmp(what, "chordkind"))       /* the last CHORD's: 1 EUCLID, 0 ACID */
        *got = ui_event_ok == 2u;
#endif
    else if (!strncmp(what, "draftat", 7))
        *got = draft_of(atoi(what + 7)) != 0;
    else if (!strcmp(what, "drafts")) {
        int i;
        for (*got = i = 0; i < NDRAFTS; i++)
            *got += draft[i].slot != 0;
    } else if (!strcmp(what, "unsaved"))
        *got = draft_dirty();
    else if (!strcmp(what, "chain"))
        *got = chain.n;
    else if (!strcmp(what, "chainpos"))
        *got = chain.pos;
    else if (!strcmp(what, "bank"))
        *got = pt.bank;
    else if (!strcmp(what, "naming"))
        *got = pt.naming;
    else if (!strcmp(what, "over"))
        *got = pt.over;
    else if (!strncmp(what, "nam", 3) && what[3] >= '0' && what[3] <= '9')   /* namN: the current one's name, its char N */
        *got = cur_preset >= 0 ? pre_at(cur_preset)->name[atoi(what + 3)] : -1;
    else if (!strcmp(what, "rot"))
        *got = euc_rot;
    else if (!strcmp(what, "hits"))            /* the notes struck in the loop */
        *got = euc_count();
    else if (!strcmp(what, "even")) {          /* they are EUCLID's: as even as can be, at that rotation */
        int st, n = seq_top(), k = euc_count();
        for (*got = 1, st = 0; st < n; st++)
            *got &= euc_hit(st, k, n, euc_rot) == (sq.grid.gate[st] && !sq.grid.tie[st]) && !sq.grid.tie[st];
    }
#if SEQ_KEEPS
    else if (!strcmp(what, "naccents") || !strcmp(what, "nslides")) {   /* in the first 16 steps */
        int st, n = 0;
        for (st = 0; st < 16; st++)
            n += what[1] == 'a' ? sq.grid.accent[st] : sq.grid.slide[st];
        *got = n;
    }
    else if (!strcmp(what, "changed"))       /* the last change changed something in the loop */
        *got = memcmp(&sq.grid, &sq_before, sizeof sq.grid) != 0;
#endif
#if PLAT_SMK37
    else if (!strncmp(what, "tieat", 5))       /* the test's own: step N a tie of the one before */
        *got = sq.grid.tie[atoi(what + 5) & 63];
#endif
    else if (!strcmp(what, "loopa"))           /* the loop's first step, -1 none; its last */
        *got = loop_on() ? loop_a : -1;
    else if (!strcmp(what, "loopb"))
        *got = loop_on() ? loop_last() : -1;
    else if (!strcmp(what, "lineat"))          /* where the line is, under the loop */
        *got = loop_in ? line_step : sq.step;
#if PLAT_SMK37
    else if (!strcmp(what, "recoct"))
        *got = smk.rec_oct;
#endif
    else if (!strncmp(what, "lockcut", 7) && what[7])   /* lockcutN: step N's CUTOFF lock, 0..100, -1 none */
        *got = steps.lock[atoi(what + 7) & 63][AT_CUTOFF] == LOCK_NONE ? -1 : steps.lock[atoi(what + 7) & 63][AT_CUTOFF] / 2;
    else if (!strcmp(what, "voicecut"))        /* the CUTOFF that sounds, lock or knob */
        *got = (int)(voice.param[AT_CUTOFF] * 100.0f + 0.5f);
    else if (!strcmp(what, "locks") || !strcmp(what, "blinks")) {   /* the locks there are; the pads that blink */
        int st, k, n = 0;
        for (st = 0; st < ACID_MAX_STEPS; st++)
            for (k = 0; k < NLOCKS; k++)
                n += what[0] == 'l' ? steps.lock[st][k] != LOCK_NONE : !k && st < 16 && sq.grid.gate[st] && step_locked(st);
        *got = n;
    }
    else if (!strcmp(what, "accents"))
        *got = (int)(set.seqk[SQ_ACCENT] * 100.0f + 0.5f);
    else if (!strcmp(what, "mark")) {          /* keeps the steps as they are, for the next two */
        mark_grid = sq.grid;
        *got = 1;
    }
    else if (!strcmp(what, "asmark") || !strcmp(what, "inmark")) {   /* as then; every step that sounds as it was then */
        int st;
        for (*got = 1, st = 0; st < ACID_MAX_STEPS; st++) {
            const acid_grid_t *a = &sq.grid, *b = &mark_grid;
            if (a->gate[st] ? !b->gate[st] || a->tie[st] != b->tie[st] || a->deg[st] != b->deg[st] || a->oct[st] != b->oct[st]
                                  || a->accent[st] != b->accent[st] || a->slide[st] != b->slide[st]
                            : what[0] == 'a' && b->gate[st])
                *got = 0;
        }
    }
    else if (!strcmp(what, "samerhythm")) {    /* as at "mark" but for the notes */
        int st;
        for (*got = 1, st = 0; st < seq_top(); st++)
            *got &= sq.grid.gate[st] == mark_grid.gate[st] && sq.grid.tie[st] == mark_grid.tie[st]
                    && sq.grid.accent[st] == mark_grid.accent[st] && sq.grid.slide[st] == mark_grid.slide[st];
    }
    else if (!strcmp(what, "notesin")) {     /* how many different notes the loop has */
        int st, b;
        for (*got = 0, st = 0; st < seq_top(); st++) {
            for (b = 0; b < st && !(sq.grid.gate[b] && sq.grid.deg[b] == sq.grid.deg[st] && sq.grid.oct[b] == sq.grid.oct[st]); b++)
                ;
            *got += sq.grid.gate[st] && b == st;
        }
    }
    else if (!strcmp(what, "nnotes") || !strcmp(what, "nties")) {   /* in the pattern's length */
        int i, n = 0;
        for (i = 0; i < seq_len(); i++)
            n += sq.grid.gate[i] && !sq.grid.tie[i] == (what[2] == 'o');
        *got = n;
    }
    else if (!strcmp(what, "attacks")) {       /* notes struck since the last time it was asked */
        static uint32_t last;
        *got = (int)(note_attacks - last);
        last = note_attacks;
    }
    else if (!strncmp(what, "lockat", 6)) {    /* lockatN_K: step N's lock K (LK_FX ..), 0..200, -1 none */
        const char *k = strchr(what, '_');
        uint8_t l = steps.lock[atoi(what + 6) & 63][k ? atoi(k + 1) % NLOCKS : 0];
        *got = l == LOCK_NONE ? -1 : l;
    }
    else if (!strcmp(what, "ring"))          /* the page's first dial: its lock's ring, 0..200, -1 none */
        *got = lock_seen(PAGE_KNOB[set.page][0]);
    else if (!strncmp(what, "fxnow", 5))       /* what the effects go by, in hundredths */
        *got = (int)(fx_get(atoi(what + 5)) * 100.0f + 0.5f);
    else if (!strncmp(what, "lfoeff", 6))      /* lfoeffN: LFO N / 4's N % 4, lock or knob */
        *got = lfo_eff(atoi(what + 6) / 4 & 1, atoi(what + 6) & 3);
    else if (!strcmp(what, "turmark") || !strcmp(what, "turas")) {   /* TURING's loop: kept; still the one kept */
        static int8_t kept[2][TUR_MAX];
        if (what[3] == 'm') {
            memcpy(kept[0], tur_deg, TUR_MAX);
            memcpy(kept[1], tur_oct, TUR_MAX);
        }
        *got = !memcmp(kept[0], tur_deg, TUR_MAX) && !memcmp(kept[1], tur_oct, TUR_MAX);
    }
    else if (!strcmp(what, "turlock"))
        *got = tur[TUR_LOCK];
    else if (!strcmp(what, "turnotes"))        /* 17: ALL */
        *got = tur[TUR_NOTES];
    else if (!strcmp(what, "turrange"))
        *got = tur[TUR_RANGE];
    else if (!strcmp(what, "lfon"))            /* sixteenths since PLAY */
        *got = (int)lfo_n;
    else if (!strcmp(what, "voicereso"))     /* what sounds, in hundredths */
        *got = (int)(voice.param[AT_RESONANCE] * 100.0f + 0.5f);
#if !PLAT_SMK37
    else if (!strcmp(what, "stepkeys"))        /* the keys are the steps: their page + 1 */
        *got = stp_on() || stp_seq() ? stp_base() / 16 + 1 : 0;
    else if (!strcmp(what, "steplocks"))       /* ... and for their locks */
        *got = stp_on();
#endif
    else if (!strcmp(what, "outlegato"))
        *got = (int)out_legato;
    else if (!strcmp(what, "view"))            /* the SMK-37's SEQ screens: 1 EUCLID, 2 the sequencer */
        *got = ui.view;
    else if (!strcmp(what, "cursor"))
        *got = ui.cursor;
    else if (!strncmp(what, "gate", 4) && what[4])   /* gateN: step N rest 0, note 1, tie 2 */
        *got = sq.grid.gate[atoi(what + 4) & 63] ? (sq.grid.tie[atoi(what + 4) & 63] ? 2 : 1) : 0;
    else if (!strncmp(what, "acc", 3) && what[3])
        *got = sq.grid.accent[atoi(what + 3) & 63];
    else if (!strncmp(what, "sld", 3) && what[3])
        *got = sq.grid.slide[atoi(what + 3) & 63];
    else if (!strncmp(what, "semi", 4) && what[4])   /* semiN: step N, semitones from the root */
        *got = acid_semi_of(sq.grid.deg[atoi(what + 4) & 63], sq.grid.oct[atoi(what + 4) & 63], set.scale);
    else if (!strcmp(what, "scale"))
        *got = set.scale;
    else if (!strcmp(what, "list"))
        *got = ui.list;
    else if (!strcmp(what, "listcur"))
        *got = ui.list_cur;
    else if (!strcmp(what, "preset"))
        *got = cur_preset;
    else if (!strcmp(what, "save"))
        *got = ui.save;
    else if (!strcmp(what, "opts"))
        *got = ui.opts;
    else if (!strcmp(what, "optcur"))
        *got = ui.opt_cur;
    else if (!strcmp(what, "optval"))          /* the value of the item under the cursor */
        *got = opt.v[ui.opt_cur];
    else if (!strcmp(what, "color"))
        *got = opt.v[OP_COLOR];
    else if (!strcmp(what, "model"))           /* the voice's sound model, and its slide's time constant (ms) */
        *got = voice.model;
    else if (!strcmp(what, "slidems"))
        *got = (int)(-1000.0f / (voice.sr * fm_logf(voice.slew_coeff)) + 0.5f);
    else if (!strcmp(what, "drift"))
        *got = voice.drift;
    else if (!strcmp(what, "saveslot"))
        *got = ui.save_slot;
    else if (!strcmp(what, "steps"))
        *got = set.steps;
    else if (!strcmp(what, "stepgt15"))
        *got = sq.step > 15;
    else if (!strcmp(what, "samepage1")) {    /* the steps outside the first page as before the last change */
        int k, same = 1;
        for (k = 16; k < ACID_MAX_STEPS; k++)
            same = same && sq.grid.gate[k] == sq_before.gate[k] && sq.grid.deg[k] == sq_before.deg[k]
                   && sq.grid.oct[k] == sq_before.oct[k] && sq.grid.accent[k] == sq_before.accent[k]
                   && sq.grid.slide[k] == sq_before.slide[k] && sq.grid.tie[k] == sq_before.tie[k];
        *got = same;
    } else if (!strcmp(what, "pendgen"))
        *got = pend_gen;
    else if (!strcmp(what, "pending"))
        *got = pend_preset;
    else if (!strcmp(what, "npresets")) {
        int k, n = 0;
        for (k = 0; k < NSLOTS; k++)
            n += pre_at(k)->used;
        *got = n;
    } else if (!strcmp(what, "locked"))
        *got = set.locked & SET_LOCK;
    else if (!strcmp(what, "euclid"))
        *got = set.locked & SET_EUCLID ? 1 : 0;
    else if (!strcmp(what, "xpose"))
        *got = sq_xpose;
    else if (!strcmp(what, "hits16")) {        /* the notes struck in the first 16 steps (EUCLID: DENSITY) */
        int st, n = 0;
        for (st = 0; st < 16; st++)
            n += sq.grid.gate[st] && !sq.grid.tie[st];
        *got = n;
    }
    else if (!strcmp(what, "notes"))
        *got = acid_semi_of(0, 0, 0) + set.pattern.pitch_length;
    else
        return 0;
    return 1;
}
#endif
