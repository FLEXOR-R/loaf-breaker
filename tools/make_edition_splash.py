#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The editions' start-up pictures (18 Dec 2026, FLEXOR: "refais l'image ... fais un LOAF KICKER pour l'image d'accueil,
le press play"): art/loaf_breaker.webp's face, darker and harder, their names under it in LOAF LORD's own face
(28 Dec 2026, FLEXOR: "de vraies polices et pas celles que tu a imaginé": K I C were cut out of other letters).

  VIOLENT_BRAVE=ViolentBrave-Regular.ttf tools/make_edition_splash.py   # -> art/loaf_kicker.webp, art/loaf_breaker_break.webp
  tools/make_egg.py art/loaf_kicker.webp app/splash_kicker.h --name SPLASH --trim --fit 240x228 --smooth --ac2
  tools/make_egg.py art/loaf_breaker_break.webp app/splash_break.h --name SPLASH --trim --fit 240x228 --smooth --ac2

The font is not in the repository (tools/make_lettering.py, which writes the words, says why).
The script prints where the lettering begins in the 228 rows' picture: screen.c's SPLASH_LOGO_ROW (the start screen
draws those rows at y 116, 74 at most). Needs Pillow, numpy and scipy.
"""
import os
from PIL import Image, ImageDraw, ImageFilter
import numpy as np
from scipy import ndimage
from scipy.spatial import cKDTree
from make_lettering import FACE_H, NAME, OVER, fm1_rows, under, wide
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SRC = Image.open(os.path.join(ROOT, 'art', 'loaf_breaker.webp')).convert('RGBA')
W, H = SRC.size

EYES = [(473, 377), (727, 390)]

def grit(face, seed=7, cracks=True):
    """the editions' LOAF LORD (18 Dec 2026, FLEXOR: "un air un peu agressif, sombre, gritty"): face RGBA (W x 887),
    darker and harder, frowning (a shadow slanting down to the nose over each eye), its stare harder, two cracks in
    the crust, grain and specks, a vignette"""
    rnd = np.random.default_rng(seed)
    a = np.array(face).astype(np.float32)
    al = a[..., 3] / 255.0
    L = a[..., 0] * .3 + a[..., 1] * .59 + a[..., 2] * .11
    h, w = L.shape
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    # light from below: the forehead into the dark, the cheeks and the grin lit
    lift = np.clip((yy - 110) / 300, 0, 1)
    L = L * (0.55 + 0.45 * lift)
    # angry brows: a shadow slanting down to the nose over each eye
    br = Image.new('L', (w, h), 0)
    d = ImageDraw.Draw(br)
    for (ex, ey), s in zip(EYES, (1, -1)):
        d.polygon([(ex - s * 95, ey - 95), (ex + s * 80, ey - 30), (ex + s * 85, ey - 5),
                   (ex - s * 10, ey - 38), (ex - s * 100, ey - 55)], fill=255)
    br = np.array(br.filter(ImageFilter.GaussianBlur(10))) / 255.0
    L = L * (1 - 0.85 * br)
    # the eyes: whites harder, pupils black, a pinpoint glint
    for ex, ey in EYES:
        r = np.hypot(xx - ex, (yy - ey) * 1.25)
        m = np.clip(1 - r / 70, 0, 1)
        L = L + m * np.clip(L - 110, 0, 255) * 0.9
    # hard contrast
    L = np.clip((L - 6) * 1.35, 0, 255)
    L = 255 * (L / 255) ** 0.85
    # cracks in the crust: jagged dark lines with a lit lip
    cr = Image.new('L', (w, h), 0)
    cl = Image.new('L', (w, h), 0)
    dc, dl = ImageDraw.Draw(cr), ImageDraw.Draw(cl)
    starts = [(372, 210, 0.9), (880, 230, 2.3)]
    for sx, sy, ang in (starts if cracks else []):
        x, y, A = sx, sy, ang
        n = int(rnd.integers(14, 24))
        for i in range(n):
            A += rnd.normal(0, 0.45)
            ln = rnd.uniform(6, 16)
            nx, ny = x + np.cos(A) * ln, y + np.sin(A) * ln
            wd = max(1, int(6 * (1 - i / n)) + 1)
            dc.line([(x, y), (nx, ny)], fill=255, width=wd)
            dl.line([(x + 2, y + 2), (nx + 2, ny + 2)], fill=255, width=1)
            if rnd.random() < 0.18:
                bx, by, B = x, y, A + rnd.choice([-1, 1]) * rnd.uniform(0.6, 1.1)
                for j in range(int(rnd.integers(3, 7))):
                    B += rnd.normal(0, 0.4)
                    q = (bx + np.cos(B) * 9, by + np.sin(B) * 9)
                    dc.line([(bx, by), q], fill=255, width=1)
                    bx, by = q
            x, y = nx, ny
    crk = np.array(cr.filter(ImageFilter.GaussianBlur(0.6))) / 255.0
    lip = np.array(cl.filter(ImageFilter.GaussianBlur(0.8))) / 255.0
    inside = (al > 0.9)
    L = np.where(inside, L * (1 - 0.95 * crk) + 60 * lip * (1 - crk), L)
    # grit: grain, speckle, scratches
    L = L + rnd.normal(0, 14, L.shape) * inside
    sp = rnd.random(L.shape) < 0.004
    L = np.where(sp & inside, L * 0.2, L)
    L = np.clip(L, 0, 255)
    # a vignette
    vg = np.clip(1.35 - np.hypot((xx - 615) / 430, (yy - 420) / 520), 0, 1)
    L = L * (0.6 + 0.4 * vg)
    out = np.dstack([L, L, L, a[..., 3]]).astype(np.uint8)
    return Image.fromarray(out, 'RGBA')

MARGIN = 110

def shatter(face, cx=612, cy=455, seed=5, spread=0.17, tilt=5.0):
    """LOAF BREAKER BREAK's LOAF LORD shattered (18 Dec 2026, FLEXOR: "un shattered loaf lord", "plus un éclat au
    centre", "que l'image s'écarte là où il y a une fissure, que si je reconstituais les morceaux je reconstitue
    l'image"): broken from a blow in the middle of the face into shards (Voronoi cells round it, their borders a little
    jagged), each moved straight out from the blow (spread x its distance) and turned a few degrees its own way (FLEXOR: "pas
    tout à fait orientés dans le même sens"), every pixel kept: the gaps are the moves alone. The picture comes back taller (MARGIN rows under it for the shards pushed down)."""
    rnd = np.random.default_rng(seed)
    a = np.array(face)
    h, w = a.shape[:2]
    pts = [(cx, cy)]
    for ring, (r, n) in enumerate([(45, 4), (110, 6), (210, 8), (340, 10), (500, 12)]):
        off = rnd.uniform(0, 2 * np.pi)
        for k in range(n):
            t = off + 2 * np.pi * k / n + rnd.normal(0, 0.12)
            rr = r * rnd.uniform(0.8, 1.15)
            pts.append((cx + np.cos(t) * rr, cy + np.sin(t) * rr * 1.05))
    pts = np.array(pts)
    yy, xx = np.mgrid[0:h, 0:w]
    jx = ndimage.gaussian_filter(rnd.normal(0, 1, (h, w)), 3) * 12     # (jagged borders: the lookup point wobbles)
    jy = ndimage.gaussian_filter(rnd.normal(0, 1, (h, w)), 3) * 12
    _, lab = cKDTree(pts).query(np.dstack([xx + jx, yy + jy]).reshape(-1, 2))
    lab = lab.reshape(h, w)
    out = Image.new('RGBA', (w, h + MARGIN), (0, 0, 0, 0))
    for i in range(len(pts)):
        m = (lab == i) & (a[..., 3] > 0)
        if not m.any():
            continue
        ys, xs = np.nonzero(m)
        x0, x1, y0, y1 = xs.min(), xs.max() + 1, ys.min(), ys.max() + 1
        sh = a[y0:y1, x0:x1].copy()
        sh[~m[y0:y1, x0:x1]] = 0
        ccx, ccy = xs.mean(), ys.mean()
        dx, dy = ccx - cx, ccy - cy
        d = np.hypot(dx, dy)
        ang = rnd.normal(0, tilt) * min(1.0, 0.35 + d / 300)   # (each its own way, the outer ones more)
        im = Image.fromarray(sh).rotate(ang, resample=Image.BICUBIC, expand=True)
        # (the shard's centre moved out from the blow, the turned shard centred on it)
        px = ccx + dx * spread - im.width / 2
        py = ccy + dy * spread - im.height / 2
        out.alpha_composite(im, (int(round(px)), int(round(py))))
    return out


def full(lines, gaps, out, broken=False):
    face = grit(SRC.crop((0, 0, W, FACE_H)), cracks=not broken)
    if broken:
        face = shatter(face)
        face = face.crop((0, 0, W, int(np.nonzero(np.array(face)[..., 3].max(1) > 40)[0][-1]) + 1))   # (to the shards' last row)
    im, tops = under(face, lines, gaps)
    im.save(out, quality=92, method=6)
    print(os.path.basename(out), 'on the FM-1 %d x %d, the lines from rows %s' % fm1_rows(im, tops))

full([wide('L o a3 f _ K i7 c k e R', 1010)], [OVER], os.path.join(ROOT, 'art', 'loaf_kicker.webp'))
full([wide(NAME, 800), wide('B r e a3 K', 330)], [OVER, -26], os.path.join(ROOT, 'art', 'loaf_breaker_break.webp'), broken=True)
