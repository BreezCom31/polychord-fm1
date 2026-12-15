/* SPDX-License-Identifier: GPL-3.0-only */
/* CHORD TYPE (firmware/src/chord_type.h): the chord-key layout's notes and names, every row of the tables.
 * Exit status: the number of failed checks. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../firmware/src/chord_type.h"

static int fails;
static void check(int ok, const char *what)
{
    printf("chord type: %-66s %s\n", what, ok ? "ok" : "FAIL");
    fails += !ok;
}
/* the type keys named held (pitch classes, -1 ends; the last chord key named wins, a shortcut before them) on root: notes and name */
static int is(uint32_t root, const int *pcs, const char *name, int a, int b, int c, int d)
{
    uint32_t type = 0, ext = 0, n, i;
    int want[4] = {a, b, c, d}, m = 0;
    uint8_t out[8];
    char s[16];
    memset(out, 0xEE, sizeof out);
    for (i = 0; pcs[i] >= 0; i++) {
        if ((CT_KEY[pcs[i]] & 15u) && type < CT_POWER)   /* (a shortcut held goes before any chord key: seq.c) */
            type = CT_KEY[pcs[i]] & 15u;
        ext |= CT_KEY[pcs[i]] >> 4;
    }
    n = chord_type_notes(root, type, ext, out);
    for (i = 0; i < 4u; i++)
        if (want[i] >= 0) {
            if ((uint32_t)m >= n || out[m] != root + (uint32_t)want[i])
                return 0;
            m++;
        }
    if ((uint32_t)m != n || n > 4u || out[4] != 0xEE)
        return 0;
    if (strcmp(chord_type_name(root, type, ext, s), name)) {
        printf("   name: \"%s\", want \"%s\"\n", s, name);
        return 0;
    }
    return 1;
}
#define K(...) (const int[]){__VA_ARGS__, -1}
enum { C, Db, D, Eb, E, F, Gb, G, Ab, A, Bb, B };

int main(void)
{
    uint8_t out[8];
    char s[16];
    uint32_t r, t, x;
    /* the key table */
    check(is(60, K(C), "C", 0, 4, 7, -1), "C: major");
    check(is(60, K(D), "Csus2", 0, 2, 7, -1), "D: sus2");
    check(is(60, K(Eb), "Cdim", 0, 3, 6, -1), "Eb: diminished");
    check(is(60, K(E), "Cm", 0, 3, 7, -1), "E: minor");
    check(is(60, K(F), "Csus4", 0, 5, 7, -1), "F: sus4");
    check(is(60, K(Gb), "Caug", 0, 4, 8, -1), "F#: augmented");
    check(is(60, K(G), "C5", 0, 7, 12, -1), "G: power chord");
    check(is(60, K(Db), "Cm7b5", 0, 3, 6, 10), "Db: m7b5");
    check(is(60, K(Ab), "Cadd9", 0, 4, 7, 14), "Ab alone: add9 on a major triad");
    check(is(60, K(A), "C6", 0, 4, 7, 9), "A alone: 6");
    check(is(60, K(Bb), "C7", 0, 4, 7, 10), "Bb alone: dominant 7");
    check(is(60, K(B), "Cmaj7", 0, 4, 7, 11), "B alone: major 7");
    /* the example combinations */
    check(is(63, K(E, B), "D#mMaj7", 0, 3, 7, 11), "E + B: mMaj7");
    check(is(63, K(E, Bb), "D#m7", 0, 3, 7, 10), "E + Bb: m7");
    check(is(66, K(Eb, A), "F#dim7", 0, 3, 6, 9), "Eb + A: dim7");
    check(is(67, K(D, Bb), "G7sus2", 0, 2, 7, 10), "D + Bb: 7sus2");
    check(is(67, K(F, Bb), "G7sus4", 0, 5, 7, 10), "F + Bb: 7sus4");
    check(is(60, K(C, Ab), "Cadd9", 0, 4, 7, 14), "C + Ab: add9");
    check(is(60, K(E, A), "Cm6", 0, 3, 7, 9), "E + A: m6");
    /* the rules */
    check(chord_type_notes(60, CT_NONE, 0, out) == 1u && out[0] == 60 && !*chord_type_name(60, CT_NONE, 0, s),
          "a root alone: one note, no name");
    check(is(60, K(C, E), "Cm", 0, 3, 7, -1) && is(60, K(E, C), "C", 0, 4, 7, -1), "two chord keys: the last one");
    check(is(60, K(G, E, Bb, Ab), "C5", 0, 7, 12, -1) && is(60, K(Bb, Db), "Cm7b5", 0, 3, 6, 10),
          "a shortcut ignores the chord keys and extensions held");
    check(is(60, K(Bb, Ab), "C7add9", 0, 4, 10, 14), "two extensions: four notes, the 5th gives way (C7add9)");
    check(is(60, K(E, A, Bb, Ab), "Cm67", 0, 3, 9, 10), "three extensions: the 5th, then the highest (add9) go");
    check(is(60, K(A, Bb, B, Ab), "C67", 0, 4, 9, 10), "four extensions: the two lowest stay");
    /* never more than 4 notes, never a note above 127, always lowest first, the root first when it fits */
    {
        int ok = 1;
        for (r = 0; r < 128u; r++)
            for (t = 0; t <= CT_M7B5; t++)
                for (x = 0; x < 16u; x++) {
                    uint32_t n, i;
                    memset(out, 0xEE, sizeof out);
                    n = chord_type_notes(r, t, x, out);
                    ok &= n >= 1u && n <= 4u && out[0] == r && out[4] == 0xEE;
                    for (i = 0; i < n; i++)
                        ok &= out[i] < 128u && (!i || out[i] > out[i - 1u]);
                    ok &= strlen(chord_type_name(r, t, x, s)) < 16u;
                }
        check(ok, "every root x chord x extensions: 1..4 notes, rising, none above 127, name fits");
    }
    check(chord_type_notes(120, CT_MAJ, CX_ADD9, out) == 3u && out[2] == 127, "G9 (120) add9: the 9th above 127 left out");
    check(chord_type_notes(127, CT_MIN, CX_7, out) == 1u && out[0] == 127, "the top note: its root only");
    printf(fails ? "chord type: %d FAILED\n" : "chord type: all checks ok\n", fails);
    return fails;
}
