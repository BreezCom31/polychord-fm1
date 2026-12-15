/* SPDX-License-Identifier: GPL-3.0-only */
/* CHORD TYPE: the chord-key layout (P_CHORD = TYPE, seq.c). The bottom octave of the keybed (F3 .. E4, keys
 * 0 .. 11) holds chord-type keys, the keys above play chromatic roots. Pure functions, no state: the notes of
 * a chord and its name. Used by seq.c (the keys) and ui_input.c (the name in the top bar); tests/chord_type_test.c.
 *
 *   key  kind       function            intervals
 *   C    chord      major               0 4 7
 *   D    chord      sus2                0 2 7
 *   Eb   chord      diminished          0 3 6
 *   E    chord      minor               0 3 7
 *   F    chord      sus4                0 5 7
 *   F#   chord      augmented           0 4 8
 *   G    shortcut   power chord         0 7 12
 *   Db   shortcut   m7b5 (half-dim)     0 3 6 10
 *   A    extension  6                   +9
 *   Bb   extension  dominant 7          +10
 *   B    extension  major 7             +11
 *   Ab   extension  add9                +14
 *
 * A root alone: one note. Extensions without a chord key: on a major triad. A shortcut ignores every other
 * key. At most 4 notes (what a step keeps): with two extensions the 5th gives way; of three or more
 * extensions the two lowest stay. */
#ifndef CHORD_TYPE_H
#define CHORD_TYPE_H

#define CH_TYPE 6                                    /* P_CHORD's value (params.c N_CHORD) */
enum { CT_NONE, CT_MAJ, CT_SUS2, CT_DIM, CT_MIN, CT_SUS4, CT_AUG, CT_POWER, CT_M7B5 };
enum { CX_6 = 1, CX_7 = 2, CX_MAJ7 = 4, CX_ADD9 = 8 };   /* (lowest first: the order they are dropped from the top) */

/* a type key's function by its pitch class (C = 0): the chord in the low nibble, the extension in the high one */
static const uint8_t CT_KEY[12] = {
    CT_MAJ, CT_M7B5, CT_SUS2, CT_DIM, CT_MIN, CT_SUS4, CT_AUG, CT_POWER,
    CX_ADD9 << 4, CX_6 << 4, CX_7 << 4, CX_MAJ7 << 4,
};

/* the extensions that sound: two at most, the lowest ones */
static uint32_t chord_type_ext(uint32_t ext)
{
    uint32_t b, n = 0, out = 0;
    for (b = 1; b <= 8u; b <<= 1)
        if ((ext & b) && n < 2u) {
            out |= b;
            n++;
        }
    return out;
}

/* the notes of root + chord type (CT_*) + extensions (CX_* bits), lowest first, into c[]; how many (1 .. 4;
 * notes above 127 are left out) */
static uint32_t chord_type_notes(uint32_t root, uint32_t type, uint32_t ext, uint8_t *c)
{
    static const uint8_t IV[9][4] = {
        {0, 4, 7, 0}, {0, 4, 7, 0}, {0, 2, 7, 0}, {0, 3, 6, 0}, {0, 3, 7, 0}, {0, 5, 7, 0}, {0, 4, 8, 0},
        {0, 7, 12, 0}, {0, 3, 6, 10},
    };
    static const uint8_t XI[4] = {9, 10, 11, 14};
    uint8_t iv[4];
    uint32_t n = 0, k = 0, j;
    if (type > CT_M7B5)
        type = CT_NONE;
    if (!type && !ext) {                             /* a root alone: a melody note */
        c[0] = (uint8_t)(root > 127u ? 127u : root);
        return 1;
    }
    if (type == CT_POWER || type == CT_M7B5) {       /* a shortcut: nothing else counts */
        for (j = 0; j < (type == CT_POWER ? 3u : 4u); j++)
            iv[n++] = IV[type][j];
    } else {
        ext = chord_type_ext(ext);
        iv[n++] = 0;
        iv[n++] = IV[type][1];
        if (ext == 0u || !(ext & (ext - 1u)))        /* none or one extension: the 5th stays */
            iv[n++] = IV[type][2];
        for (j = 0; j < 4u; j++)
            if ((ext >> j) & 1u)
                iv[n++] = XI[j];
    }
    for (j = 0; j < n; j++)
        if (root + iv[j] < 128u)
            c[k++] = (uint8_t)(root + iv[j]);
    return k;
}

/* its name into s[16] ("D#m7", "Gsus2", "C7add9"; a root alone: ""); s */
static char *chord_type_name(uint32_t root, uint32_t type, uint32_t ext, char *s)
{
    static const char NN[12][3] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    static const char *const Q[9] = {"", "", "", "dim", "m", "", "aug", "5", "m7b5"};
    const char *part[6];
    uint32_t np = 0, i, o = 0;
    s[0] = 0;
    if (type > CT_M7B5)
        type = CT_NONE;
    if (!type && !ext)
        return s;
    part[np++] = NN[root % 12u];
    part[np++] = Q[type];
    if (type != CT_POWER && type != CT_M7B5) {
        ext = chord_type_ext(ext);
        if (type == CT_DIM && ext == CX_6) {
            part[np++] = "7";                        /* dim + 6: the diminished 7th */
        } else {
            if (ext & CX_6)
                part[np++] = "6";
            if (ext & CX_7)
                part[np++] = "7";
            if (ext & CX_MAJ7)
                part[np++] = type == CT_MIN || type == CT_DIM || type == CT_AUG ? "Maj7" : "maj7";
        }
        if (type == CT_SUS2 || type == CT_SUS4)
            part[np++] = type == CT_SUS2 ? "sus2" : "sus4";
        if (ext & CX_ADD9)
            part[np++] = "add9";
    }
    for (i = 0; i < np; i++) {
        const char *p = part[i];
        while (*p && o < 15u)
            s[o++] = *p++;
    }
    s[o] = 0;
    return s;
}

#endif
