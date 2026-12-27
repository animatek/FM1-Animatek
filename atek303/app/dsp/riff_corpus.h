/* SPDX-License-Identifier: GPL-3.0-or-later
 * Made by tools/riff_corpus.py from the 34 lines of app/classics.h: sums over all of them, each weighing the same, not the
 * music of any. Notes count from the root. */
#pragma once
/* what a step is (rest, note, tie), by the one before it and its place in the beat */
static const float RIFF_RHYTHM[3][4][3] = {
    {{0.276f, 0.709f, 0.016f}, {0.496f, 0.487f, 0.017f}, {0.212f, 0.774f, 0.014f}, {0.149f, 0.825f, 0.026f}},
    {{0.108f, 0.819f, 0.073f}, {0.119f, 0.712f, 0.169f}, {0.054f, 0.837f, 0.109f}, {0.159f, 0.727f, 0.113f}},
    {{0.165f, 0.568f, 0.268f}, {0.026f, 0.617f, 0.356f}, {0.102f, 0.636f, 0.263f}, {0.050f, 0.748f, 0.202f}},
};
static const float RIFF_NCLASS[5] = {0.147f, 0.206f, 0.324f, 0.088f, 0.235f};   /* how many different notes, octaves apart: 1 .. 5 */
static const float RIFF_NOTE[12] = {0.544f, 0.030f, 0.033f, 0.061f, 0.058f, 0.055f, 0.014f, 0.043f, 0.035f, 0.036f, 0.048f, 0.042f};
static const float RIFF_NEXT[12][12] = {               /* the note after a note */
    {0.647f, 0.028f, 0.024f, 0.064f, 0.062f, 0.037f, 0.014f, 0.025f, 0.014f, 0.043f, 0.026f, 0.017f},
    {0.693f, 0.184f, 0.000f, 0.000f, 0.123f, 0.000f, 0.000f, 0.000f, 0.000f, 0.000f, 0.000f, 0.000f},
    {0.332f, 0.059f, 0.498f, 0.000f, 0.000f, 0.000f, 0.000f, 0.055f, 0.000f, 0.000f, 0.000f, 0.055f},
    {0.577f, 0.060f, 0.000f, 0.213f, 0.120f, 0.000f, 0.000f, 0.030f, 0.000f, 0.000f, 0.000f, 0.000f},
    {0.621f, 0.000f, 0.000f, 0.128f, 0.034f, 0.034f, 0.000f, 0.000f, 0.000f, 0.064f, 0.085f, 0.034f},
    {0.245f, 0.034f, 0.036f, 0.059f, 0.061f, 0.286f, 0.097f, 0.038f, 0.067f, 0.000f, 0.000f, 0.077f},
    {0.407f, 0.000f, 0.000f, 0.000f, 0.000f, 0.097f, 0.097f, 0.272f, 0.127f, 0.000f, 0.000f, 0.000f},
    {0.244f, 0.000f, 0.000f, 0.000f, 0.000f, 0.085f, 0.000f, 0.048f, 0.000f, 0.000f, 0.496f, 0.127f},
    {0.208f, 0.052f, 0.000f, 0.000f, 0.000f, 0.163f, 0.000f, 0.052f, 0.316f, 0.000f, 0.052f, 0.156f},
    {0.302f, 0.000f, 0.000f, 0.074f, 0.162f, 0.000f, 0.000f, 0.000f, 0.202f, 0.221f, 0.000f, 0.039f},
    {0.540f, 0.000f, 0.000f, 0.000f, 0.000f, 0.044f, 0.000f, 0.255f, 0.038f, 0.000f, 0.123f, 0.000f},
    {0.356f, 0.000f, 0.044f, 0.000f, 0.044f, 0.101f, 0.000f, 0.088f, 0.044f, 0.034f, 0.000f, 0.288f},
};
static const float RIFF_OCTAVE[3][3] = {{0.341f, 0.471f, 0.188f}, {0.265f, 0.551f, 0.184f}, {0.134f, 0.382f, 0.484f}};   /* -1, 0, +1 after -1, 0, +1 */
static const float RIFF_ACCENT[4] = {0.766f, 0.929f, 1.057f, 1.249f};   /* by the place in the beat, 1 the mean */
