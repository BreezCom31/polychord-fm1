/* SPDX-License-Identifier: GPL-3.0-only */
/* SLOOP boot splash: the logo (tools/gen_logo.py -> sloop_logo.h: 16 colours, RLE runs of
 * (run - 1) << 4 | colour), drawn into the canvas in bands of at most 120 rows. */
#ifndef UI_SMALL                 /* (2.7) compiled for size: not the audio path (gfx.c UI_SMALL); the host tests: nothing */
#define UI_SMALL
#endif
#ifndef FELUCCA_LOGO_TEXT       /* (2.7) 1: the boot logo as text, "S" and "LOOP" in the four track colours (4.6 KB of flash
                                 * less: tools/build.py builds so by itself when the flash is full) */
#define FELUCCA_LOGO_TEXT 0
#endif
#if FELUCCA_LOGO_TEXT
UI_SMALL static void sloop_logo_draw(uint32_t y0)
{
    static const char L[9] = {'P', 'O', 'L', 'Y', 'C', 'H', 'O', 'R', 'D'};
    uint32_t i, w = text_w(&FONT_L, "POLYCHORD"), k = w * 3u <= 232u ? 3u : w * 2u <= 240u ? 2u : 1u, h = 32u, off, y, x;
    int32_t px = 0;
    char c[2] = {0, 0};
    cv_begin(240, h * k, C_BLACK);
    for (i = 0; i < 9u; i++) {                          /* small, at the top left: POLY white, CHORD the tracks' colours */
        c[0] = L[i];
        px = cv_text(px, 0, &FONT_L, c, i >= 4u ? TE_COL_DEF[(i - 4u) % 4u] : C_WHITE);
    }
    off = (240u - w * k) / 2u;
    for (y = h * k; y-- > 0;)                           /* then k times as big, in place (from the end: nothing read is
                                                         * overwritten before) */
        for (x = w * k; x-- > 0;)
            cv_px[y * 240u + off + x] = cv_px[(y / k) * 240u + x / k];
    for (y = 0; y < h * k; y++)                         /* (the small one's left-over columns) */
        for (x = 0; x < off; x++)
            cv_px[y * 240u + x] = swap16(C_BLACK);
    cv_blit(0, y0 + 60u);
}
#else
#include "sloop_logo.h"
UI_SMALL static void sloop_logo_draw(uint32_t y0)
{
    uint32_t r0;
    for (r0 = 0; r0 < SLOOP_SPLASH_H; r0 += 120u) {
        uint32_t rows = SLOOP_SPLASH_H - r0 > 120u ? 120u : SLOOP_SPLASH_H - r0;
        uint32_t lo = r0 * SLOOP_SPLASH_W, hi = (r0 + rows) * SLOOP_SPLASH_W, pos = 0, i;
        cv_begin(SLOOP_SPLASH_W, rows, C_BLACK);
        for (i = 0; i < sizeof SLOOP_SPLASH_RLE && pos < hi; i++) {
            uint32_t run = (SLOOP_SPLASH_RLE[i] >> 4) + 1u, c = SLOOP_SPLASH_RLE[i] & 15u, p;
            if (c && pos + run > lo)
                for (p = pos < lo ? lo : pos; p < pos + run && p < hi; p++)
                    cv_px[p - lo] = swap16(SLOOP_SPLASH_PAL[c]);
            pos += run;
        }
        cv_blit((240u - SLOOP_SPLASH_W) / 2u, y0 + r0);
    }
}
#ifdef SLOOP_SPLASH_ANIM
/* POLYCHORD: the logo drawn in at power-on, from the picture itself (nothing more stored: SLOOP_SPLASH_GRP says which
 * wave a colour is). t ms in: the four waves from the left, one 150 ms after the other (0 .. 1750), their end dots
 * (1750), the wordmark wiped in from the left (1900 .. 2500), its underline from the centre (2400 .. 2900). A fixed
 * number of frames, no waiting on anything: the boot always goes on. band 0: rows 0 .. 119, 1: the rest */
UI_SMALL static void sloop_logo_frame(uint32_t y0, uint32_t band, int32_t t)
{
    uint32_t r0 = band ? 120u : 0u, rows = band ? SLOOP_SPLASH_H - 120u : 120u;
    uint32_t lo = r0 * SLOOP_SPLASH_W, hi = (r0 + rows) * SLOOP_SPLASH_W, pos = 0, i, g;
    int32_t lim[5], uw = (t - 2400) * 92 / 500;
    for (g = 0; g < 5u; g++) {
        int32_t p = (t - 150 * (g ? (int32_t)g - 1 : 0)) * 1024 / 1300;
        p = p < 0 ? 0 : p > 1024 ? 1024 : p;
        lim[g] = 22 + ((1024 - (((1024 - p) * (1024 - p)) >> 10)) * 196 >> 10);   /* (eased: fast, then slow) */
    }
    if (band)
        lim[0] = t < 1900 ? 0 : 30 + (t - 1900) * 184 / 600;                      /* the wordmark's edge */
    cv_begin(SLOOP_SPLASH_W, rows, C_BLACK);
    for (i = 0; i < sizeof SLOOP_SPLASH_RLE && pos < hi; i++) {
        uint32_t run = (SLOOP_SPLASH_RLE[i] >> 4) + 1u, c = SLOOP_SPLASH_RLE[i] & 15u, p;
        if (c && pos + run > lo) {
            g = SLOOP_SPLASH_GRP[c];
            for (p = pos < lo ? lo : pos; p < pos + run && p < hi; p++) {
                int32_t x = (int32_t)(p % SLOOP_SPLASH_W), d = x - 120;
                int on = band ? (g ? (d < 0 ? -d : d) <= uw : x < lim[0])
                              : (x < 18 || x > 222 ? t >= 1750 : x < lim[g]);
                if (on)
                    cv_px[p - lo] = swap16(SLOOP_SPLASH_PAL[c]);
            }
        }
        pos += run;
    }
    cv_blit((240u - SLOOP_SPLASH_W) / 2u, y0 + r0);
}
UI_SMALL static void sloop_logo_anim(uint32_t y0)
{
    int32_t t;
    for (t = 0; t <= 2000; t += 50) {                   /* 41 frames: the waves, the dots */
        sloop_logo_frame(y0, 0, t);
        fm1_delay_ms(8);
    }
    fm1_wdt_feed();                                     /* (2 s of the boot's 8: not counted against it) */
    for (t = 1900; t <= 2900; t += 50) {                /* 21 frames: the wordmark, its underline */
        sloop_logo_frame(y0, 1, t);
        fm1_delay_ms(28);
    }
    fm1_wdt_feed();
}
#endif
#endif

/* the boot screen: the logo, the version, where it comes from */
UI_SMALL static void sloop_splash(void)
{
    uint32_t k;
    lcd_fill(0, 0, 240, 240, C_BLACK);
#ifdef SLOOP_SPLASH_ANIM
    sloop_logo_anim(10);
#endif
    sloop_logo_draw(10);                                /* (whole, whatever was drawn before) */
    const char *v = FELUCCA_VERSION;
    if (v[0] == 'P' && v[1] == 'O' && v[9] == ' ')
        v += 10;                                        /* "POLYCHORD 0.1" -> "0.1" under the wordmark */
    char b[24] = "v";
    str_cpy(b + 1, v, 12);
    str_cpy(b + str_len(b), " - FM-1", 8);              /* "v0.1 - FM-1" */
    for (k = 1; k <= 3u; k++) {                         /* the text fades in: three steps */
        cv_begin(240, 36, C_BLACK);
        cv_text(120 - text_w(&FONT_S, b) / 2, 0, &FONT_S, b, RGB(196 * k / 3, 196 * k / 3, 204 * k / 3));
        cv_text(120 - text_w(&FONT_S, "based on sloop + felucca") / 2, 18, &FONT_S, "based on sloop + felucca",
                RGB(96 * k / 3, 96 * k / 3, 104 * k / 3));
        cv_blit(0, 202);
#ifdef SLOOP_SPLASH_ANIM
        fm1_delay_ms(90);
#endif
    }
}
