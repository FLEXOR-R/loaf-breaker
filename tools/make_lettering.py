#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""LOAF BREAKER's lettering in LOAF LORD's own face (28 Dec 2026, FLEXOR: "de vraies polices et pas celles que tu a
imaginé"; of six he picked "Le 1 comme LOAF LORD"): Violent Brave, by Alit Design (Kana Widana), set as FLEXOR set it in
art/loaf_lord.webp.

  VIOLENT_BRAVE=ViolentBrave-Regular.ttf tools/make_lettering.py       # -> what is under, all at once
      art/loaf_breaker.webp                                the face as it is (its rows 0 to 886), the name under it
      app/site/img/lb_title.png, lb_name.png               the front page's title; the name in every page's header
      docs/img/banner.png, banner-light.png, loaf_breaker_card.png      the README's, the Firmware Hub's card
  then: tools/make_edition_splash.py (KICKER, BREAK), and the FM-1's pictures by tools/make_egg.py (its first lines say how)

THE FONT IS NOT IN THE REPOSITORY and never goes in: free for personal use alone, not to be handed out
(https://www.1001fonts.com/violent-brave-font.html; the full one: https://alitdesign.net). Only pictures of words are.

A word is written letter by letter: "L o a3 f _ B r e a3 k e R": a capital is a tall letter, a small one a low one, a
number after a letter the font's alternate (3: ss03 ..), _ a space. Measured on the original, letter by letter laid on it:
407 px high, each pair 6.3 % of that closer than the font has it, first and last letters tall, a and the second l with
their fangs (ss03); its fill a gradient under dots (a 12 px grid set at 45 degrees), its scratches holes in it.
Needs Pillow (with raqm: the alternates), numpy and scipy.
"""
import argparse
import os
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy import ndimage

ROOT = Path(__file__).resolve().parents[1]
LORD = ROOT / "art" / "loaf_lord.webp"
NAME = "L o a3 f _ B r e a3 k e R"
PX, TRACK, SPACE = 407, -0.063, 0.19      # the original's height, its pairs' closeness, its space (of that height)
SS = 2                                    # (drawn twice as large)
# the original's fill down its letters: the row under its row 1400, the light, the dark, the dark dots' share
FILL = np.array([
    (20, 248, 235, .04), (100, 247, 226, .05), (140, 242, 200, .06), (160, 238, 170, .07), (180, 231, 150, .09), (200, 221, 138, .13),
    (220, 212, 129, .17), (240, 201, 119, .20), (260, 191, 108, .27), (280, 179, 95, .37), (300, 168, 84, .47), (320, 157, 73, .58),
    (340, 146, 63, .69), (360, 134, 52, .78), (380, 123, 43, .84), (400, 111, 36, .90), (420, 95, 29, .93), (500, 92, 27, .955)])
# where each of LOAF LORD's letters lies in the original (from its row 1400, column 360)
LAID = [("L", None, 34, -60), ("o", None, 167, -57), ("a", "ss03", 308, -57), ("f", None, 452, -57), ("l", "ss03", 642, -59),
        ("o", None, 762, -58), ("r", None, 904, -57), ("D", None, 1060, -61)]


def font_file():
    p = os.environ.get("VIOLENT_BRAVE", "")
    if not p or not Path(p).exists():
        raise SystemExit("make_lettering: VIOLENT_BRAVE=the path of ViolentBrave-Regular.ttf (it is not in the repository: see this file's top)")
    return p


def scratches():
    """the original's scratches: the holes in its letters (the font's own laid on it), and round them its patches again"""
    if not hasattr(scratches, "d"):
        a = np.array(Image.open(LORD).convert("RGBA"))[1400:1960, 360:1640, 3] / 255.0
        f, m = ImageFont.truetype(font_file(), PX), Image.new("L", (1280, 560), 0)
        d = ImageDraw.Draw(m)
        for c, alt, x, y in LAID:
            d.text((x, y), c, font=f, fill=255, features=[alt] if alt else None)
        known = ndimage.binary_erosion(np.array(m) > 127, iterations=4)
        hole = np.where(known, 1 - a, 0)
        core, out = known.copy(), hole.copy()
        for dx, dy, flip in [(61, 8, 0), (-83, -12, 0), (171, 20, 1), (-131, 14, 1), (301, 0, 0), (-45, -30, 1)]:
            h, c = [np.roll(np.roll(q[:, ::-1] if flip else q, dx, 1), dy, 0) for q in (hole, core)]
            out = np.where(~known & c, h, out)
            known |= c
        scratches.d = out
    return scratches.d


def compose(word, px, flat=None):
    """the word (its letters px high as the original's are 407), RGBA, cropped; flat: one colour in place of the fill"""
    f, k = ImageFont.truetype(font_file(), px * SS), px / PX
    sp = [(" ", None) if w == "_" else (w[0], "ss%02d" % int(w[1:]) if w[1:] else None) for w in word.split()]
    w, h, top, pen = int(px * SS * (len(sp) * .62 + 2)), int(px * SS * 1.9), int(px * SS * .35), px * SS * .6
    ink = np.zeros((h, w), np.uint8)
    for i, (c, alt) in enumerate(sp):
        if c == " ":
            pen += SPACE * px * SS
            continue
        ft = [alt] if alt else None
        g = Image.new("L", (w, h), 0)
        ImageDraw.Draw(g).text((pen, top), c, font=f, fill=255, features=ft)
        ink = np.maximum(ink, np.array(g))
        nx = sp[i + 1][0] if i + 1 < len(sp) else " "      # (an alternate's own width; the pair's kerning the plain letters')
        kern = f.getlength(c + nx) - f.getlength(nx) - f.getlength(c) if nx != " " else 0
        pen += f.getlength(c, features=ft) + kern + TRACK * px * SS
    a = ink / 255.0
    if flat:
        v = [np.full(a.shape, q, np.float32) for q in flat]
    else:
        yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
        ry, rx = (yy - top) / (k * SS) - 57, xx / (k * SS)      # (in the original's own rows and columns)
        light, dark, share = (np.interp(ry, FILL[:, 0], FILL[:, i]) for i in (1, 2, 3))
        wave = np.cos(2 * np.pi * (rx + ry) / 12) + np.cos(2 * np.pi * (rx - ry) / 12)
        g = np.arange(0, 12, .25)
        rank = np.sort((np.cos(2 * np.pi * (g[:, None] + g) / 12) + np.cos(2 * np.pi * (g[:, None] - g) / 12)).ravel())
        cut = rank[np.clip(((1 - share) * (len(rank) - 1)).astype(int), 0, len(rank) - 1)]
        dot = np.clip((wave - cut) * 4 + .5, 0, 1)
        v = [light * (1 - dot) + dark * dot] * 3
        s = scratches()
        a = a * (1 - s[np.clip(ry, 0, s.shape[0] - 1).astype(int), rx.astype(int) % s.shape[1]])
    r = np.dstack([q * a for q in v] + [a * 255]).astype(np.float32)      # (halved premultiplied: no fringe)
    r = r[:h // SS * SS, :w // SS * SS].reshape(h // SS, SS, w // SS, SS, 4).mean((1, 3))
    r[..., :3] = np.where(r[..., 3:] > 0, r[..., :3] * 255 / np.maximum(r[..., 3:], 1e-3), 0)
    if flat:
        r[..., :3] = flat
    im = Image.fromarray(r.round().clip(0, 255).astype(np.uint8), "RGBA")
    return im.crop(im.getbbox())


def wide(word, width, flat=None):
    """the word that many pixels wide (drawn at that size, then to the pixel)"""
    im = compose(word, round(300 * width / compose(word, 300, flat or (0, 0, 0)).width), flat)
    return im if im.width == width else im.resize((width, round(im.height * width / im.width)), Image.LANCZOS)


FACE_H, CX, OVER, WIDE = 887, 634, 0, 1090         # art/loaf_breaker.webp: the face's rows, its middle, the words' first row from its foot
                                                  # (never above it: the next run, and the editions, take the face from those rows)


def under(face, lines, gaps):
    """the words under the face, line after line (gaps: before each); the picture, and each line's first row"""
    h = face.height + sum(gaps) + sum(q.height for q in lines)
    im = Image.new("RGBA", (face.width, h), (0, 0, 0, 0))
    im.alpha_composite(face, (0, 0))
    y, tops = face.height, []
    for q, g in zip(lines, gaps):
        y += g
        tops.append(y)
        im.alpha_composite(q, (min(max(CX - q.width // 2, 0), face.width - q.width), y))
        y += q.height
    return im, tops


def fm1_rows(im, tops):
    """as tools/make_egg.py's --trim --fit 240x228 will have it: its size, the rows of tops in it (screen.c SPLASH_LOGO_ROW)"""
    a = np.array(im)[..., 3] > 40
    ys, xs = np.nonzero(a.any(1))[0], np.nonzero(a.any(0))[0]
    bw, bh = xs[-1] - xs[0] + 1, ys[-1] - ys[0] + 1
    k = min(240 / bw, 228 / bh)
    return round(bw * k), round(bh * k), [int((t - ys[0]) * k) for t in tops]


def main():
    argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter).parse_args()
    art = ROOT / "art" / "loaf_breaker.webp"
    face = Image.open(art).convert("RGBA").crop((0, 0, 1254, FACE_H))
    im, tops = under(face, [wide(NAME, WIDE)], [OVER])
    im.save(art, lossless=True, method=6)          # (lossless: the face stays the same pixels however often this runs)
    print(art.name, im.size, "on the FM-1 %d x %d, the name from row %s" % fm1_rows(im, tops))
    site = ROOT / "app" / "site" / "img"
    t = wide(NAME, 900)
    t.convert("LA").save(site / "lb_title.png", optimize=True)
    n = wide(NAME, 420, (235, 229, 216))           # (small, on black: one bone colour, no dots; 16 steps of see-through)
    p = Image.fromarray((np.array(n)[..., 3] / 17.0).round().astype(np.uint8), "P")
    p.putpalette([235, 229, 216] * 16)
    p.save(site / "lb_name.png", optimize=True, transparency=bytes(range(0, 256, 17)))
    print("lb_title.png", t.size, "lb_name.png", n.size)
    b = im.crop(im.getbbox())
    b = b.resize((560, round(b.height * 560 / b.width)), Image.LANCZOS)
    b.save(ROOT / "docs" / "img" / "banner.png", optimize=True)
    c = Image.new("RGBA", (620, b.height + 40), (13, 13, 15, 255))
    c.alpha_composite(b, (30, 20))
    m = Image.new("L", (c.width * 4, c.height * 4), 0)
    ImageDraw.Draw(m).rounded_rectangle((0, 0, m.width - 1, m.height - 1), 28 * 4, fill=255)
    c.putalpha(m.resize(c.size, Image.LANCZOS))
    c.save(ROOT / "docs" / "img" / "banner-light.png", optimize=True)
    k = Image.new("RGBA", (480, 480), (0, 0, 0, 255))
    q = im.crop(im.getbbox())
    q = q.resize((round(q.width * 424 / q.height), 424), Image.LANCZOS)
    k.alpha_composite(q, ((480 - q.width) // 2, 32))
    k.convert("RGB").save(ROOT / "docs" / "img" / "loaf_breaker_card.png", optimize=True)


if __name__ == "__main__":
    main()
