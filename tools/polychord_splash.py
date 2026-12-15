#!/usr/bin/env python3
"""POLYCHORD boot splash for the FM-1 (240x240 screen, 240x188 logo area, <=16 colours).

python3 polychord.py            -> logo PNG, screen PNG, header, animation frames
"""
import math, os, sys
import cairocffi as cairo
import numpy as np
from PIL import Image

W, H = 240, 240
LOGO_H = 188          # SLOOP splash area: drawn at y=10, version text below
LOGO_Y = 10

# four chord notes, four colours (also the four track colours)
WAVES = [  # colour, amp, centre, width, cycles/px, phase
    ((46, 230, 214), 32, 112, 44, 1 / 50, 0.0),   # cyan
    ((139, 92, 255), 24, 130, 46, 1 / 44, 2.2),   # violet
    ((255, 79, 163), 17, 120, 40, 1 / 38, 4.0),   # pink
    ((255, 178, 36), 11, 136, 36, 1 / 33, 5.4),   # amber
]
WHITE = (236, 236, 236)
BLACK = (0, 0, 0)
X0, X1 = 22, 218      # wave span
WY = 74               # wave baseline (logo coords)
LW = 3.4              # wave stroke


def palette():
    pal = [BLACK, WHITE, (150, 150, 150), (70, 70, 70)]
    for c, *_ in WAVES:
        for k in (1.0, 0.58, 0.28):
            pal.append(tuple(int(v * k) for v in c))
    assert len(pal) == 16
    return pal


PAL = palette()
PAL_NP = np.array(PAL, dtype=np.int32)


def quantize(rgb):
    """map every pixel to the nearest of the 16 palette colours; returns index array"""
    a = rgb.astype(np.int32)
    d = ((a[:, :, None, :] - PAL_NP[None, None, :, :]) ** 2).sum(-1)
    return d.argmin(-1).astype(np.uint8)


def wave_y(i, x):
    _, amp, c, w, k, ph = WAVES[i]
    env = math.exp(-((x - c) / w) ** 2)
    return WY - amp * env * math.sin(2 * math.pi * k * (x - c) + ph)


# ---- wordmark: squared condensed letters as stroked centre lines -------------------------------
GH, GW, GS, GAP = 30, 17, 5.6, 3.4   # glyph height, width, stroke, gap


def glyph(ctx, ch, x, y):
    s = GS / 2
    l, r, t, b = x + s, x + GW - s, y + s, y + GH - s
    m = y + GH * 0.5
    rad = 3.0

    def rect(rl=rad, rr=rad):
        ctx.move_to(l + rl, t); ctx.line_to(r - rr, t)
        ctx.arc(r - rr, t + rr, rr, -math.pi / 2, 0)
        ctx.line_to(r, b - rr); ctx.arc(r - rr, b - rr, rr, 0, math.pi / 2)
        ctx.line_to(l + rl, b); ctx.arc(l + rl, b - rl, rl, math.pi / 2, math.pi)
        ctx.line_to(l, t + rl); ctx.arc(l + rl, t + rl, rl, math.pi, 1.5 * math.pi)
        ctx.close_path()

    def bowl(bot):
        ctx.move_to(l, b if bot is None else bot)
        ctx.line_to(l, t); ctx.line_to(r - rad, t); ctx.arc(r - rad, t + rad, rad, -math.pi / 2, 0)
        ctx.line_to(r, m - rad); ctx.arc(r - rad, m - rad, rad, 0, math.pi / 2); ctx.line_to(l, m)

    if ch == 'O':
        rect()
    elif ch == 'D':
        ctx.move_to(l, t); ctx.line_to(r - 6, t); ctx.arc(r - 6, t + 6, 6, -math.pi / 2, 0)
        ctx.line_to(r, b - 6); ctx.arc(r - 6, b - 6, 6, 0, math.pi / 2); ctx.line_to(l, b); ctx.close_path()
    elif ch == 'P':
        bowl(None)
    elif ch == 'R':
        bowl(None); ctx.move_to(r - 2, m); ctx.line_to(r, m + 2); ctx.line_to(r, b)
    elif ch == 'L':
        ctx.move_to(l, t); ctx.line_to(l, b); ctx.line_to(r, b)
    elif ch == 'C':
        ctx.move_to(r, t); ctx.line_to(l + rad, t); ctx.arc_negative(l + rad, t + rad, rad, -math.pi / 2, math.pi)
        ctx.line_to(l, b - rad); ctx.arc_negative(l + rad, b - rad, rad, math.pi, math.pi / 2); ctx.line_to(r, b)
    elif ch == 'H':
        ctx.move_to(l, t); ctx.line_to(l, b); ctx.move_to(r, t); ctx.line_to(r, b)
        ctx.move_to(l, m); ctx.line_to(r, m)
    elif ch == 'Y':
        ctx.move_to(l, t); ctx.line_to(l, m - rad); ctx.arc_negative(l + rad, m - rad, rad, math.pi, math.pi / 2)
        ctx.line_to(r - rad, m); ctx.arc_negative(r - rad, m - rad, rad, math.pi / 2, 0); ctx.line_to(r, t)
        ctx.move_to((l + r) / 2, m); ctx.line_to((l + r) / 2, b)
    ctx.stroke()


WORD = "POLYCHORD"
WORD_W = len(WORD) * GW + (len(WORD) - 1) * GAP
WORD_X = (W - WORD_W) / 2
WORD_Y = 128


def draw(ctx, t=1e9):
    """t in seconds; t large = final state. logo coords (origin = logo top-left)."""
    ctx.set_source_rgb(0, 0, 0); ctx.paint()
    ctx.set_line_cap(cairo.LINE_CAP_ROUND); ctx.set_line_join(cairo.LINE_JOIN_ROUND)
    # waves draw in left to right, staggered (0.0 .. 1.9 s), back to front
    tip = []
    for i in reversed(range(4)):
        p = min(1.0, max(0.0, (t - 0.15 * i) / 1.3))
        p = 1 - (1 - p) ** 2.2                     # ease out
        if p <= 0:
            continue
        xe = X0 + (X1 - X0) * p
        col = WAVES[i][0]
        ctx.set_source_rgb(*[v / 255 for v in col]); ctx.set_line_width(LW)
        x = X0; ctx.move_to(x, wave_y(i, x))
        while x < xe:
            x = min(xe, x + 0.5); ctx.line_to(x, wave_y(i, x))
        ctx.stroke()
        if p < 1:
            tip.append((xe, wave_y(i, xe), col))
    for xe, ye, col in tip:                          # pen tips
        ctx.set_source_rgb(1, 1, 1); ctx.arc(xe, ye, 2.6, 0, 2 * math.pi); ctx.fill()
    # end dots: four notes of the chord, pop in at 1.75 s
    d = min(1.0, max(0.0, (t - 1.75) / 0.25))
    if d > 0:
        for i, (c, *_) in enumerate(WAVES):
            r = 2.4 * (1 + 0.6 * math.sin(math.pi * d)) if d < 1 else 2.4
            for xx in (X0 - 9 - i * 0, X1 + 9):
                pass
            ctx.set_source_rgb(*[v / 255 for v in c])
            ctx.arc(X0 - 10, WY - 6 + i * 4, r * 0.7, 0, 2 * math.pi); ctx.fill()
            ctx.arc(X1 + 10, WY - 6 + i * 4, r * 0.7, 0, 2 * math.pi); ctx.fill()
    # wordmark: wipe in left to right 1.9 .. 2.5 s
    w = min(1.0, max(0.0, (t - 1.9) / 0.6))
    if w > 0:
        ctx.save()
        ctx.rectangle(0, 0, WORD_X + (WORD_W + 4) * w, 240); ctx.clip()
        ctx.set_source_rgb(*[v / 255 for v in WHITE]); ctx.set_line_width(GS)
        ctx.set_line_cap(cairo.LINE_CAP_SQUARE); ctx.set_line_join(cairo.LINE_JOIN_MITER)
        x = WORD_X
        for ch in WORD:
            glyph(ctx, ch, x, WORD_Y); x += GW + GAP
        ctx.restore()
    # a thin underline in the four colours, grows from centre 2.4 .. 2.9 s
    u = min(1.0, max(0.0, (t - 2.4) / 0.5))
    if u > 0:
        seg = WORD_W / 4
        cx = W / 2
        ctx.set_line_width(2.0); ctx.set_line_cap(cairo.LINE_CAP_BUTT)
        for i, (c, *_) in enumerate(WAVES):
            a0 = WORD_X + seg * i; a1 = a0 + seg - 3
            a0 = cx + (a0 - cx) * u; a1 = cx + (a1 - cx) * u
            ctx.set_source_rgb(*[v / 255 for v in c])
            ctx.move_to(a0, WORD_Y + GH + 9); ctx.line_to(a1, WORD_Y + GH + 9); ctx.stroke()


def render(t, h):
    surf = cairo.ImageSurface(cairo.FORMAT_RGB24, W, h)
    ctx = cairo.Context(surf)
    draw(ctx, t)
    a = np.frombuffer(surf.get_data(), np.uint8).reshape(h, surf.get_stride() // 4, 4)[:, :W, :3][:, :, ::-1]
    return quantize(a)


def to_img(idx):
    return Image.fromarray(PAL_NP.astype(np.uint8)[idx])


def version_text(img, alpha=1.0, text="v0.1  ·  FM-1"):
    from PIL import ImageDraw, ImageFont
    f = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf", 10)
    d = ImageDraw.Draw(img)
    tw = d.textlength(text, font=f)
    g = int(150 * alpha)
    d.text(((W - tw) / 2, 212), text, font=f, fill=(g, g, g))


def rle(idx):
    flat = idx.flatten(); out = []; i = 0
    while i < len(flat):
        c = flat[i]; n = 1
        while i + n < len(flat) and flat[i + n] == c and n < 16:
            n += 1
        out.append(((n - 1) << 4) | int(c)); i += n
    return out


def rgb565(c):
    r, g, b = c
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


if __name__ == "__main__":
    os.makedirs("out/frames", exist_ok=True)
    logo = render(1e9, LOGO_H)
    to_img(logo).save("out/polychord-logo-240x188.png")
    to_img(logo).resize((720, 564), Image.NEAREST).save("out/polychord-logo-3x.png")
    scr = Image.new("RGB", (W, H)); scr.paste(to_img(logo), (0, LOGO_Y)); version_text(scr)
    scr.save("out/polychord-screen-240.png"); scr.resize((720, 720), Image.NEAREST).save("out/polychord-screen-3x.png")
    data = rle(logo)
    with open("out/polychord_logo.h", "w") as f:
        f.write("/* generated by polychord.py: the POLYCHORD boot splash (drop-in for sloop_logo.h) */\n#pragma once\n#include <stdint.h>\n")
        f.write(f"#define SLOOP_SPLASH_W {W}\n#define SLOOP_SPLASH_H {LOGO_H}\n")
        f.write("static const uint16_t SLOOP_SPLASH_PAL[16] = {" + ", ".join(f"0x{rgb565(c):04X}" for c in PAL) + "};\n")
        f.write(f"static const uint8_t SLOOP_SPLASH_RLE[{len(data)}] = {{\n")
        for i in range(0, len(data), 24):
            f.write("    " + ", ".join(f"0x{v:02X}" for v in data[i:i + 24]) + ",\n")
        f.write("};\n")
    print("RLE bytes:", len(data))
    # animation frames, 24 fps, 3.8 s
    fps, dur = 24, 3.8
    for n in range(int(fps * dur)):
        t = n / fps
        img = Image.new("RGB", (W, H)); img.paste(to_img(render(t, LOGO_H)), (0, LOGO_Y))
        a = min(1.0, max(0.0, (t - 2.8) / 0.4))
        if a > 0:
            version_text(img, a)
        img.resize((480, 480), Image.NEAREST).save(f"out/frames/{n:03d}.png")
