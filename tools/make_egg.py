#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""GLOUPI BREAKS' grey pictures (LOAF LORD's egg, LOAF BREAKER's splash and title): a picture -> a C header.

  tools/make_egg.py art/loaf_lord.webp app/egg_data.h                       # the egg: 240 x 240, centred
  tools/make_egg.py art/loaf_breaker.webp app/splash_data.h --name SPLASH --trim --fit 240x228 --smooth --ac2
  (the start screen's TITLE, title_data.h, gone 29 Nov 2026: it draws the splash's last rows, its lettering)

--rows A:B keeps the source's rows A..B-1 (before anything else); --trim cuts the transparent margins (alpha over 40);
--fit WxH scales it to fit W x H, aspect kept, and the picture is that size (without --fit: centred in SIZE x SIZE).
Transparent parts are --bg's grey (black at first). Greys reduced to LEVELS (2..16, black to white, dithered), run-length coded a byte a
run: bits 0-3 the grey, bits 4-7 the run's length less one (1..16 pixels), rows one after another, no run crossing a
row. The header defines NAME_W, NAME_H, NAME_PAL[], NAME_RLE[]. Needs Pillow.

--huff (5 Dec 2026, FLEXOR: "on optimise le firmware en terme de place"): the runs Huffman coded instead, the same pixels
in ~70 % of the room: each run its grey as a step from the run before's (mod 16) then its length less one, two canonical
codes of 16 symbols (at most 15 bits), the bits MSB first. The header defines NAME_N (the runs), NAME_HC[2][16] (each
code's count of codes of each length, [0] the greys', [1] the lengths'), NAME_HS[2][16] (their symbols in code order) and
NAME_HUF[]; the app's grey_draw reads it. --from-header HDR re-packs an RLE header as it is, every pixel kept (no Pillow).
"""
import argparse
from pathlib import Path



def huff_lengths(freq):
    """Huffman code lengths of {symbol: count} (a single symbol: 1)."""
    import heapq
    if len(freq) == 1:
        return {next(iter(freq)): 1}
    h = [(f, i, [sym]) for i, (sym, f) in enumerate(sorted(freq.items()))]
    heapq.heapify(h)
    ln = {sym: 0 for sym in freq}
    k = len(h)
    while len(h) > 1:
        a, b = heapq.heappop(h), heapq.heappop(h)
        for sym in a[2] + b[2]:
            ln[sym] += 1
        heapq.heappush(h, (a[0] + b[0], k, a[2] + b[2]))
        k += 1
    assert max(ln.values()) <= 15, "a code longer than 15 bits"
    return ln


def huff_pack(data):
    """RLE bytes -> (runs, counts[2][16], symbols[2][16], bitstream): canonical codes, symbols ordered by (length, value)."""
    from collections import Counter
    toks, prev = [], 0
    for b in data:
        toks.append(((b & 15) - prev) & 15)
        toks.append(b >> 4)
        prev = b & 15
    alph = [Counter(toks[0::2]), Counter(toks[1::2])]
    cnt, syms, codes = [], [], []
    for fr in alph:
        ln = huff_lengths(fr)
        order = sorted(ln, key=lambda v: (ln[v], v))
        c = [0] * 16
        for v in order:
            c[ln[v]] += 1
        code, cd = 0, {}
        last = 0
        for v in order:
            code <<= ln[v] - last
            last = ln[v]
            cd[v] = (code, ln[v])
            code += 1
        cnt.append(c)
        syms.append(order + [0] * (16 - len(order)))
        codes.append(cd)
    bits = []
    for i, t in enumerate(toks):
        code, n = codes[i & 1][t]
        bits += [(code >> (n - 1 - k)) & 1 for k in range(n)]
    bits += [0] * (-len(bits) % 8)
    out = bytes(sum(bits[i + k] << (7 - k) for k in range(8)) for i in range(0, len(bits), 8))
    return len(data), cnt, syms, out


def huff_unpack(n, cnt, syms, buf):
    """The reverse, as the app's grey_draw decodes it (the check)."""
    pos, out, prev = 0, bytearray(), 0
    def sym(a):
        nonlocal pos
        code = first = idx = 0
        for ln in range(1, 16):
            code |= (buf[pos >> 3] >> (7 - (pos & 7))) & 1
            pos += 1
            c = cnt[a][ln]
            if code - first < c:
                return syms[a][idx + code - first]
            idx += c
            first = (first + c) << 1
            code <<= 1
        raise ValueError("a bad code")
    for _ in range(n):
        prev = (prev + sym(0)) & 15
        out.append(sym(1) << 4 | prev)
    return bytes(out)


def huff_header(N, src, w, h, n, pal565, data):
    runs, cnt, syms, buf = huff_pack(data)
    assert huff_unpack(runs, cnt, syms, buf) == bytes(data), "the Huffman code does not give the runs back"
    arr = lambda t: "{" + ", ".join("{" + ", ".join(str(v) for v in r) + "}" for r in t) + "}"
    body = ",".join(("\n    " if i % 24 == 0 else " ") + f"0x{b:02X}" for i, b in enumerate(buf))
    return ("/* SPDX-License-Identifier: MPL-2.0 */\n"
            f"/* GLOUPI BREAKS: {N}, made by tools/make_egg.py from {src}: {w} x {h}, {n} greys, {runs} runs Huffman "
            f"coded in {len(buf)} bytes ({len(data)} as RLE). Regenerate it, don't edit it. */\n"
            "#pragma once\n#include <stdint.h>\n"
            f"#define {N}_W {w}\n#define {N}_H {h}\n#define {N}_N {runs}u\n"
            f"static const uint16_t {N}_PAL[{n}] = {{{pal565}}};\n"
            f"static const uint8_t {N}_HC[2][16] = {arr(cnt)};\n"
            f"static const uint8_t {N}_HS[2][16] = {arr(syms)};\n"
            f"static const uint8_t {N}_HUF[{len(buf)}] = {{{body}\n}};\n"), len(buf)


# --ac (5 Dec 2026): each pixel coded from its neighbours, a binary range coder (LZMA's) over its grey's 4 bits, MSB
# first, each bit's probability (12 bits, adapting by 1/16) in its context: the grey on its left (0 at a row's start)
# and the step to the grey above (0 on the first row), clamped to -2..+2: 16 x 5 contexts of a 16-node tree. The same
# pixels as the RLE in ~60 % of the Huffman's room; the app (screen.c ac_*) decodes it the same way.
AC_BITS, AC_SH = 12, 4


def ac_ctx(left, up):
    return left * 5 + max(-2, min(2, up - left)) + 2


def ac_pack(px, w, h):
    P = [[1 << (AC_BITS - 1)] * 16 for _ in range(80)]
    low, rng, cache, csize, out = 0, 0xFFFFFFFF, 0, 1, bytearray()

    def shift():
        nonlocal low, cache, csize
        if low < 0xFF000000 or low >= 1 << 32:
            carry, t = low >> 32, cache
            while True:
                out.append((t + carry) & 0xFF)
                t = 0xFF
                csize -= 1
                if not csize:
                    break
            cache = (low >> 24) & 0xFF
        csize += 1
        low = (low & 0x00FFFFFF) << 8
    for y in range(h):
        for x in range(w):
            v = px[y * w + x]
            left = px[y * w + x - 1] if x else 0
            up = px[(y - 1) * w + x] if y else 0
            p, node = P[ac_ctx(left, up)], 1
            for b in (3, 2, 1, 0):
                bit = v >> b & 1
                bound = (rng >> AC_BITS) * p[node]
                if not bit:
                    rng = bound
                    p[node] += ((1 << AC_BITS) - p[node]) >> AC_SH
                else:
                    low += bound
                    rng -= bound
                    p[node] -= p[node] >> AC_SH
                while rng < 1 << 24:
                    rng = (rng << 8) & 0xFFFFFFFF
                    shift()
                node = node * 2 + bit
    for _ in range(5):
        shift()
    return bytes(out)


def ac_unpack(buf, w, h):
    P = [[1 << (AC_BITS - 1)] * 16 for _ in range(80)]
    pos, rng, code = 5, 0xFFFFFFFF, int.from_bytes(buf[1:5], "big")
    px = []
    for y in range(h):
        for x in range(w):
            left = px[y * w + x - 1] if x else 0
            up = px[(y - 1) * w + x] if y else 0
            p, node = P[ac_ctx(left, up)], 1
            while node < 16:
                bound = (rng >> AC_BITS) * p[node]
                if code < bound:
                    rng = bound
                    p[node] += ((1 << AC_BITS) - p[node]) >> AC_SH
                    node = node * 2
                else:
                    code -= bound
                    rng -= bound
                    p[node] -= p[node] >> AC_SH
                    node = node * 2 + 1
                while rng < 1 << 24:
                    rng = (rng << 8) & 0xFFFFFFFF
                    code = ((code << 8) | (buf[pos] if pos < len(buf) else 0)) & 0xFFFFFFFF
                    pos += 1
            px.append(node - 16)
    return px


# --ac2 (27 Dec 2026, for room: 10 % less than --ac, as fast to read): the same range coder, each bit's probability the mean of two, one for each
# way of looking round the pixel (ac2_ctx: 64 contexts, 16 nodes a context), 16 bits each, adapting by 1/8, set at first as if their grey
# was the likely one. Where the four pixels round it are the same grey, one bit first, "the same" (node 0): a flat place is read in one bit, not
# four. The app's ui/common.c ac_row reads it (the update screen's picture, app/loader/ldr_loaf.h, is still --ac's: its own reader).


def ac2_ctx(l, u, ul, ur):
    return (u * 3 + 1 + (u > l) - (u < l)) * 16, (48 + (l + ur + 1 >> 1)) * 16


def ac2_code(bit_of, w, h):
    """a picture's bits in turn, for the writer and the reader: bit_of(the probability of a 0, 1..4095) -> the bit; the pixels"""
    P, rows = [0x8000] * (64 * 16), [[0] * (w + 2) for _ in range(h + 1)]     # (a grey 0 all round)
    for i in range(64):
        n = 16 + (i // 3 if i < 48 else i - 48)
        while n:
            n, q = n >> 1, n & 1
            P[i * 16 + n] = 0x2000 if q else 0xDFFF

    def one(at, y, x):
        q = bit_of(P[at[0]] + P[at[1]] >> 5 | 1, y, x)
        for a in at:
            P[a] += ((0 if q else 65535) - P[a]) >> 3
        return q
    for y in range(h):
        c, u = rows[y + 1], rows[y]
        for x in range(1, w + 1):
            at, node = ac2_ctx(c[x - 1], u[x], u[x - 1], u[x + 1]), 1
            if c[x - 1] == u[x] == u[x - 1] == u[x + 1] and one(at, y, x):
                node = 16 + c[x - 1]
            while node < 16:
                node = node * 2 + one([a + node for a in at], y, x)
            c[x] = node - 16
    return [v for r in rows[1:] for v in r[1:-1]]


def ac2_pack(px, w, h):
    low, rng, cache, csize, out, state = 0, 0xFFFFFFFF, 0, 1, bytearray(), []

    def shift():
        nonlocal low, cache, csize
        if low < 0xFF000000 or low >= 1 << 32:
            carry, t = low >> 32, cache
            while True:
                out.append((t + carry) & 0xFF)
                t = 0xFF
                csize -= 1
                if not csize:
                    break
            cache = (low >> 24) & 0xFF
        csize += 1
        low = (low & 0x00FFFFFF) << 8

    def bit_of(p, y, x):
        nonlocal low, rng
        v, at = px[y * w + x - 1], y * w + x
        if not state or state[0] != at:           # (a pixel's first bit: the flag, or its grey's highest)
            c = [px[j] if ok else 0 for ok, j in ((x > 1, at - 2), (y, at - w - 1), (y and x > 1, at - w - 2), (y and x < w, at - w))]
            flat = len(set(c)) == 1
            state[:] = [at, ([int(v == c[0])] if flat else []) + ([] if flat and v == c[0] else [v >> b & 1 for b in (3, 2, 1, 0)])]
        q = state[1].pop(0)
        bound = (rng >> 12) * p
        if not q:
            rng = bound
        else:
            low += bound
            rng -= bound
        while rng < 1 << 24:
            rng = (rng << 8) & 0xFFFFFFFF
            shift()
        return q
    assert ac2_code(bit_of, w, h) == list(px)
    for _ in range(5):
        shift()
    return bytes(out)


def ac2_unpack(buf, w, h):
    pos, rng, code = 5, 0xFFFFFFFF, int.from_bytes(buf[1:5], "big")

    def bit_of(p, y, x):
        nonlocal pos, rng, code
        bound = (rng >> 12) * p
        q = int(code >= bound)
        if not q:
            rng = bound
        else:
            code -= bound
            rng -= bound
        while rng < 1 << 24:
            rng = (rng << 8) & 0xFFFFFFFF
            code = (code << 8 | buf[pos]) & 0xFFFFFFFF    # (never past the end: the app doesn't look)
            pos += 1
        return q
    return ac2_code(bit_of, w, h)


def ac_header(N, src, w, h, n, pal565, data, two=False):
    px = []
    for b in data:
        px += [b & 15] * ((b >> 4) + 1)
    assert len(px) == w * h, "the runs do not fill the picture"
    buf = (ac2_pack if two else ac_pack)(px, w, h)
    assert (ac2_unpack if two else ac_unpack)(buf, w, h) == px, "the range coder does not give the pixels back"
    body = ",".join(("\n    " if i % 24 == 0 else " ") + f"0x{b:02X}" for i, b in enumerate(buf))
    return ("/* SPDX-License-Identifier: MPL-2.0 */\n"
            f"/* GLOUPI BREAKS: {N}, made by tools/make_egg.py from {src}: {w} x {h}, {n} greys, each pixel range coded "
            f"from its neighbours (--ac{'2' if two else ''}) in {len(buf)} bytes ({len(data)} as RLE). Regenerate it, don't edit it. */\n"
            "#pragma once\n#include <stdint.h>\n"
            f"#define {N}_W {w}\n#define {N}_H {h}\n"
            f"static const uint16_t {N}_PAL[{n}] = {{{pal565}}};\n"
            f"static const uint8_t {N}_AC[{len(buf)}] = {{{body}\n}};\n"), len(buf)


def from_header(hdr, out, ac=False, two=False):
    """--from-header: an RLE header re-packed, its pixels as they are."""
    import re
    t = hdr.read_text()
    N = re.search(r"#define (\w+)_W (\d+)", t)
    name, w = N.group(1), int(N.group(2))
    h = int(re.search(rf"#define {name}_H (\d+)", t).group(1))
    pal = re.search(rf"{name}_PAL\[(\d+)\] = \{{([^}}]*)\}}", t)
    rle = t[t.index(f"{name}_RLE["):]
    data = bytes(int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{2})", rle[rle.index("{"):]))
    src = re.search(r"from (\S+):", t).group(1)
    text, size = (ac_header if ac or two else huff_header)(name, src, w, h, int(pal.group(1)), pal.group(2), data, *([True] if two else []))
    out.write_text(text)
    print(f"{out}: {name} {w} x {h}, {len(data)} RLE bytes -> {size} {'range coded' if ac else 'Huffman'} bytes")


def main():
    import sys
    if len(sys.argv) in (4, 5) and sys.argv[1] == "--from-header":
        from_header(Path(sys.argv[2]), Path(sys.argv[3]), sys.argv[4:] == ["--ac"], sys.argv[4:] == ["--ac2"])
        return
    from PIL import Image
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("src", type=Path)
    ap.add_argument("header", type=Path)
    ap.add_argument("--name", default="EGG", help="the C names' prefix (default EGG)")
    ap.add_argument("--size", type=int, default=240, help="without --fit: the square it is centred in")
    ap.add_argument("--fit", help="WxH: scaled to fit, the picture that size")
    ap.add_argument("--rows", help="A:B: only the source's rows A..B-1")
    ap.add_argument("--trim", action="store_true", help="cut the transparent margins")
    ap.add_argument("--levels", type=int, default=16)
    ap.add_argument("--bg", type=int, default=0, help="the grey under its transparent parts and in the margins (0 black)")
    ap.add_argument("--preview", type=Path)
    ap.add_argument("--huff", action="store_true", help="the runs Huffman coded (NAME_HUF)")
    ap.add_argument("--ac", action="store_true", help="each pixel range coded from its neighbours (NAME_AC, the app's splash)")
    ap.add_argument("--ac2", action="store_true", help="the same, 10 %% shorter (27 Dec 2026): what the app reads; --ac: the update screen's")
    ap.add_argument("--smooth", action="store_true", help="in the three darkest greys, a pixel one grey off both its "
                    "neighbours, which agree: theirs (0.9.92: the dither's lone specks in the near-black gone, its runs "
                    "longer: the splash 1.2 KB smaller, nothing seen)")
    a = ap.parse_args()
    n = max(2, min(16, a.levels))
    src = Image.open(a.src).convert("RGBA")
    if a.rows:
        r0, r1 = (int(v) for v in a.rows.split(":"))
        src = src.crop((0, r0, src.width, min(r1, src.height)))
    if a.trim:
        box = src.split()[3].point(lambda v: 255 if v > 40 else 0).getbbox()
        if box:
            src = src.crop(box)
    if a.fit:
        fw, fh = (int(v) for v in a.fit.lower().split("x"))
        k = min(fw / src.width, fh / src.height)
        src = src.resize((max(1, round(src.width * k)), max(1, round(src.height * k))), Image.LANCZOS)
        w, h = src.width, src.height
        img = Image.new("RGBA", (w, h), (a.bg, a.bg, a.bg, 255))
        img.alpha_composite(src)
    else:
        src.thumbnail((a.size, a.size), Image.LANCZOS)
        w = h = a.size
        img = Image.new("RGBA", (w, h), (a.bg, a.bg, a.bg, 255))   # its transparent parts, and the margins
        img.alpha_composite(src, ((w - src.width) // 2, (h - src.height) // 2))
    img = img.convert("L")
    pal = Image.new("P", (1, 1))
    greys = [round(i * 255 / (n - 1)) for i in range(n)]
    pal.putpalette([v for g in greys for v in (g, g, g)] + [0, 0, 0] * (256 - n))
    q = img.convert("RGB").quantize(palette=pal, dither=Image.Dither.FLOYDSTEINBERG)
    q = q.point(lambda i: i if i < n else 0)
    px = q.load()
    if a.smooth:
        for y in range(h):
            for x in range(1, w - 1):
                l, c, r = px[x - 1, y], px[x, y], px[x + 1, y]
                if l == r and abs(c - l) == 1 and max(c, l) <= 2:
                    px[x, y] = l
    data = bytearray()
    for y in range(h):
        x = 0
        while x < w:
            c, r = px[x, y], 1
            while x + r < w and px[x + r, y] == c and r < 16:
                r += 1
            data.append((r - 1) << 4 | c)
            x += r
    N = a.name.upper()
    pal565 = ", ".join(f"0x{((g >> 3) << 11) | ((g >> 2) << 5) | (g >> 3):04X}u" for g in greys)
    body = ",".join(("\n    " if i % 24 == 0 else " ") + f"0x{b:02X}" for i, b in enumerate(data))
    if a.ac or a.ac2:
        a.header.write_text(ac_header(N, a.src.name, w, h, n, pal565, data, a.ac2)[0])
    elif a.huff:
        a.header.write_text(huff_header(N, a.src.name, w, h, n, pal565, data)[0])
    else:
      a.header.write_text(
        "/* SPDX-License-Identifier: MPL-2.0 */\n"
        f"/* GLOUPI BREAKS: {N}, made by tools/make_egg.py from {a.src.name}: {w} x {h}, {n} greys, "
        f"{len(data)} bytes. Regenerate it, don't edit it. */\n"
        "#pragma once\n#include <stdint.h>\n"
        f"#define {N}_W {w}\n#define {N}_H {h}\n"
        f"static const uint16_t {N}_PAL[{n}] = {{{pal565}}};\n"
        f"static const uint8_t {N}_RLE[{len(data)}] = {{{body}\n}};\n")
    if a.preview:
        prev = Image.new("L", (w, h))
        prev.putdata([greys[px[x, y]] for y in range(h) for x in range(w)])
        prev.save(a.preview)
    print(f"{a.header}: {N} {w} x {h}, {n} greys, {len(data)} bytes")


if __name__ == "__main__":
    main()
