/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Javier (Animatek)
 *
 * The acid classics: factory presets with the lines everybody asks a 303 for. Only the steps, set down as a
 * TB-303 pattern chart has them; the sound of each (knobs, effects) is the ATEK303's own.
 *
 * Steps: NOTE[#] then - (octave down) + (up) a (accent) s (slide into the next); "=" holds the note, "." rests.
 * Where the notes come from, and how sure they are, is in docs/clasicos.md. */
typedef struct {
    const char *name, *steps;
    uint8_t root, tempo;                       /* the root (0 C .. 11 B) the scale's degrees count from; BPM */
    uint8_t v[7];                              /* %: TUNE, CUTOFF, RESO, ENV MOD, DECAY, ACCENT, WAVE (0 saw, 100 square) */
    uint8_t drive, amount, dly, rev;           /* DRIVE's type and %, the DELAY's and the REVERB's MIX in % */
} classic_t;
#if PLAT_SMK37
#define NCLASSICS 34                           /* (Hardfloor's eight in 25..32, the last ten in 55..64) */
#else
#define NCLASSICS 16
#endif
static const classic_t CLASSICS[NCLASSICS] = {   /* a winking name each, and whose line it is; "A" and "B" play together */
    /* Emmanuel Top, Turkish Bazar: Javier's own, by ear, on his SMK-37 */
    {"GRAND BAZAR", "F F F F# F F F F#+s F F F F# F F F F#+as", 7, 118, {48, 0, 100, 47, 54, 86, 0}, 0, 50, 36, 10},
    {"FUTURE TRAX", "C#- C#+ C#- A# A+s A C#-a A#a", 1, 120, {50, 22, 88, 50, 45, 75, 0}, 0, 50, 0, 6},          /* Phuture, Acid Tracks */
    {"WINK WINK", "Ga = Ga = = Ga Ba Ga Ba Ga = B Ga = = Ba", 7, 134, {50, 60, 88, 55, 20, 70, 100}, 2, 60, 8, 8},   /* Josh Wink, Higher State Of Consciousness */
    {"DOG AND RADIO", "G- A#+ Gs F+ D#as Ca C-as C+a D#+s D#- F+s G+as A#- G-s C-s Gs", 7, 111,                   /* Daft Punk, Da Funk */
     {50, 38, 60, 40, 25, 65, 0}, 1, 80, 0, 8},
    {"HARD XP A", "G- = B- G = E = B", 7, 127, {50, 25, 90, 55, 40, 60, 0}, 1, 50, 18, 10},                       /* Hardfloor, Acperience 1 */
    {"HARD XP B", "Gs G-s Gs G-s Gs G-s Gs G-s G G+ G+a G+ = G+a . G+a", 7, 127, {50, 34, 92, 60, 35, 75, 0}, 1, 50, 18, 10},
    {"KORA ACID A", "C C+as C . D#+ . . C++a", 0, 128, {50, 28, 90, 58, 38, 70, 0}, 1, 50, 18, 10},               /* Mory Kante, Yeke Yeke (Hardfloor) */
    {"KORA ACID B", "C- = = = . C+s Cs C+ . . . C+as A#s Gs C+s Cs", 0, 128, {50, 35, 92, 55, 45, 75, 0}, 1, 60, 18, 10},
    {"ANALOG FUN", "A-a = = A-s D+ = E+ = E+ G+a = D+ A-s = . A-a = D+ D#+ = E+ G+a = A", 9, 98,                  /* Hardfloor, Funalogue */
     {50, 28, 88, 55, 40, 70, 0}, 1, 50, 15, 10},
    {"YOU NEED A 303", "D#-a = Ca D#-as G#-a D#-a D#a D#-a C#+a D#-a F#a D#-a A#-a C#+a D#a G+a", 3, 122,         /* Fatboy Slim, Everybody Needs A 303 */
     {50, 35, 85, 55, 30, 60, 0}, 1, 60, 10, 8},
    {"PASSWORD 303", "Aa . A A+ . A A . Aa A A+ A . A A .", 9, 134, {50, 50, 95, 60, 33, 45, 100}, 1, 50, 10, 8},   /* DJ Misjah & DJ Tim, Access */
    {"BLOOD RAVE", "G = = G . G- G . A# . A#- = A#- A# . A#-", 7, 134, {50, 55, 70, 60, 60, 30, 100}, 0, 50, 0, 10},   /* New Order, Confusion (the Pump Panel's) */
    {"FREE FALL", "G-s D#+a C++a G-s D#- D#+s C++a B+s B- . F#-as G+s B+s C++ A+ G#+", 7, 130,                    /* Armando, Downfall */
     {50, 30, 80, 50, 40, 65, 0}, 0, 50, 0, 8},
    {"JUMBO JET", "G#-- G# G#a G#-- G# = G#-- G# G# = G# G# G# G#-- G# G#", 8, 138,                               /* Edge Of Motion, Set Up 707 */
     {50, 60, 80, 50, 77, 40, 0}, 0, 50, 8, 8},
    {"ANDROID 88", "D D B- = B- B- = B- D = B- D = B- F =", 2, 126, {50, 30, 85, 60, 35, 65, 0}, 0, 50, 10, 8},   /* Stakker Humanoid */
    {"FAST STORM", "D# = F#a E = = Ga = = C+ = B D = D# =", 3, 122, {50, 25, 82, 55, 45, 65, 0}, 0, 50, 0, 8},    /* Fast Eddie, Acid Thunder */
#if PLAT_SMK37
    {"SILVER CASE A", "E+ E+ G+s Eas E G+ E-s D-s", 4, 130, {50, 28, 90, 58, 40, 70, 0}, 1, 50, 18, 10},          /* Hardfloor, Lost In The Silverbox */
    {"SILVER CASE B", "Ea E A A A Aa A G Bs E Gs E E E E B", 4, 130, {50, 36, 90, 55, 35, 65, 0}, 1, 50, 15, 10},
    {"BOUNCY ROO A", "G#- = = = = = = = G#s G#-s G#s G#-s G#s G#- F#a F#+", 8, 143, {50, 28, 88, 55, 60, 65, 0}, 2, 55, 12, 8},   /* Hardfloor, Kangaroos & Bubbles */
    {"BOUNCY ROO B", ". . D#a . . . D# . Ea = D#a = = = Aa .", 8, 143, {50, 40, 90, 60, 45, 70, 0}, 2, 55, 20, 10},
    {"HIGH TEMP A", "C#+ . C# C#+ . C# C# . C#+ C#+ C# . C#+ . C# .", 1, 125, {50, 28, 85, 55, 30, 55, 0}, 0, 50, 12, 8},   /* Rising High Collective, Fever Called Love (Hardfloor) */
    {"HIGH TEMP B", "Bas B+ = G# = = Ba G#as B- C# = C#+a C#- C#+a = G#a", 1, 125, {50, 35, 92, 60, 40, 75, 0}, 2, 55, 18, 10},
    {"BIG TOP A", "F#- . F#- . . . F#- A#- . . E . . . F# .", 6, 127, {50, 28, 85, 55, 35, 55, 0}, 0, 50, 12, 8},   /* Robert Armani, Circus Bells (Hardfloor) */
    {"BIG TOP B", "F#s F#- F#+ F# F#- F#+s F# = F#- F#+a F#- F#- F#+ . F# =", 6, 127, {50, 34, 92, 60, 38, 75, 0}, 1, 50, 18, 10},
    /* The Prodigy, Weather Experience: the two patterns one after the other, as on the record */
    {"STORM WARNING", "F#a = F# F#a = F#a . B+a B+a C++a C++as = Bas B+a = . F Fs D#+a Fa . Fa . B+a . F . B+a . F B+a A+a", 6, 154,
     {50, 34, 92, 58, 40, 75, 0}, 1, 45, 0, 12},
    {"TIGHT SPACE", "F# F#-s F#+a F#- F#+s F#- F#a Fas", 6, 140, {50, 30, 92, 60, 40, 75, 0}, 1, 50, 10, 8},   /* The Prodigy, Claustrophobic Sting */
    {"DING DONG", "F . G# A . . G# .", 5, 138, {50, 45, 60, 45, 25, 50, 100}, 0, 50, 15, 12},                     /* Jeff Mills, The Bells */
    {"PINK CLOUDS", "G . . D#+ . . G . . D#+ . . G . . D#+ . . G . . D#+ . . G . . D#+ . . G . . D#+ . . G# . . D#+ . . G# . . D#+ . . G# . . D#+ . . G# . . D#+ . . G# . . .",
     3, 126, {50, 40, 55, 45, 45, 40, 0}, 0, 50, 25, 30},                                                        /* Nathan Fake, The Sky Was Pink (Holden) */
    {"RED SIGNAL", "Eas A- Fas C+s F- Gas C A#as A#- Bas C-s F-s C- A#-a C#+a C+a", 5, 140, {50, 32, 88, 60, 40, 70, 0}, 1, 45, 0, 10},   /* Universal Indicator Red (Aphex Twin?) */
    /* Luke Vibert, Spiral Staircase (AFX remix), its two lines */
    {"SPACE STAIRS A", "C+a C+s G+ A#+a G+s B G+s A#+", 0, 118, {50, 38, 60, 62, 55, 60, 0}, 1, 35, 0, 10},
    {"SPACE STAIRS B", "F+a = . G+a Gs G- F+a = . G+a Gs G-", 5, 118, {50, 38, 60, 62, 55, 60, 0}, 1, 35, 0, 10},
    /* Plastikman: Plasticine, Plasticity, Plastique */
    {"MODELLING CLAY", "E+ E+s C++s C++s E+s E+s E+ A+a F+s F+s F+s E+ F+s E+ C++ E++as", 4, 122, {50, 22, 92, 45, 45, 60, 0}, 0, 50, 25, 25},
    {"BENDY PLASTIC", "F#+a Fas Fs F F#++s F#++ C+as D+s D+ F++ F#a F+as F+s D++s G+s G+", 6, 126, {50, 24, 90, 48, 45, 60, 0}, 0, 50, 20, 25},
    {"PLASTIC BOOM", "B+a A+as A+ A+as A+ B+as A+s G#+ B+as B+s G#+s G#+s G#+s A+s A+s A+", 9, 107, {50, 24, 88, 45, 45, 65, 0}, 0, 50, 20, 25},
#endif
};
static int classics_of(int b)                  /* the first of the eight in bank b, -1 none */
{
#if PLAT_SMK37
    static const int8_t AT[8] = {-1, -1, -1, 16, 0, 8, 18, 26};      /* (18: only its last two, 24 and 25, in 55 and 56) */
#else
    static const int8_t AT[4] = {-1, -1, 0, 8};
#endif
    return AT[b];
}
static int classic_steps(const char *t, int root, acid_grid_t *g)   /* the text into a grid of degrees on the chromatic scale: its length */
{
    static const int8_t SEMI[7] = {9, 11, 0, 2, 4, 5, 7};   /* A..G */
    int n = 0;
    while (*t && n < ACID_MAX_STEPS) {
        int v = 0, note = 0;
        g->deg[n] = g->oct[n] = 0;
        g->gate[n] = g->tie[n] = g->accent[n] = g->slide[n] = 0;
        for (; *t && *t != ' '; t++) {
            if (*t >= 'A' && *t <= 'G') {
                v += SEMI[*t - 'A'];
                note = 1;
            } else if (*t == '#')
                v++;
            else if (*t == '-')
                v -= 12;
            else if (*t == '+')
                v += 12;
            else if (*t == 'a')
                g->accent[n] = 1;
            else if (*t == 's')
                g->slide[n] = 1;
            else if (*t == '=')
                note = g->tie[n] = 1;
        }
        if (note) {
            v += 36 - root;                    /* (never negative) */
            g->gate[n] = 1;
            if (!g->tie[n]) {
                g->deg[n] = (int8_t)(v % 12);
                g->oct[n] = (int8_t)(v / 12 - 3);
            }
        }
        n++;
        while (*t == ' ')
            t++;
    }
    return n;
}
static void classics_bank(int b)               /* the eight of an empty bank, where it is one of theirs */
{
    static acid_grid_t g;
    settings_t keep = set;
    int i, k, at = b * PRESETS_PER_OBJ, first = classics_of(b);
    if (first < 0)
        return;
    for (i = first; i < first + PRESETS_PER_OBJ && i < NCLASSICS; i++) {
        const classic_t *c = &CLASSICS[i];
        preset_t *p = &presets[at + i - first];
        if (b == 6 && i < 24)
            continue;                          /* 49..54 stay empty */
        settings_defaults();
        for (k = 0; k < 7; k++)
            set.param[k] = (float)c->v[k] * 0.01f;
        set.seqk[SQ_GATE] = 0.75f;
        set.scale = ACID_SCALES_LEN - 1;       /* chromatic: the notes as they are */
        set.root = c->root;
        set.tempo = c->tempo;
        set.steps = (uint8_t)classic_steps(c->steps, c->root, &g);
        acid_import(&set.pattern, &g, set.steps, 0x303C0000u + (uint32_t)i, set.pattern.algorithm_version);
        set.fx[FX_DRIVE_TYPE] = (float)c->drive;
        set.fx[FX_DRIVE] = (float)c->amount * 0.01f;
        set.fx[FX_LEVEL] = c->drive == 2 ? 0.35f : c->drive ? 0.5f : 0.6f;   /* RAT comes out much louder */
        set.fx[FX_DLY_MIX] = (float)c->dly * 0.01f;
        set.fx[FX_REV_MIX] = (float)c->rev * 0.01f;
        for (k = 0; k < 15; k++)
            p->name[k] = 0;
        for (k = 0; k < 14 && c->name[k]; k++)
            p->name[k] = c->name[k];
        p->s = set;
        p->used = 1;
    }
    set = keep;
}
