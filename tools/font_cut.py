#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""LOAF BREAKER's faces with the letters its screens write, and no others (25 Dec 2026, for room: -1.8 KB). base/tools/gen_font.py makes 95 glyphs a
face; the screens are in capitals, and half of the signs are never written. fm1.toml `gen` runs this after it, on its header: the same generator, the
same glyphs to the pixel, but a letter that isn't in KEEP is blank (its width kept, so that nothing after it moves), every blank one stored once, and
the codes of the alphas made for what is left.

A text with a letter that isn't here has a hole in it: the build stops on one in capitals (texts), the simulator says FAIL when it draws any
(ui/common.c gt_text), and the letter goes in KEEP. The names a player writes (their breaks, their drums) come from the site's pages: capitals, digits, spaces. In small letters: the platform's "SEL yes   HOME no",
"then restore", RESET's "TURN x5".

faces() (27 Dec 2026, for room: 600 B less, the same letters to the pixel): then the three faces laid out together (FONT_FACES), for ui/common.c face_gl
and gt_text. One code of the alphas for the three (FACE_CODE, the first bytes of FACE_DATA), the letters' bits after it and three bytes to read past the
last; each different box (left, top, rows, width) once (FACE_BOX); a letter two bytes (FONT_x_BW: its box's number, its bits' place after its eight's),
eight letters one place (FONT_x_OFF, in FACE_DATA). 28 Dec 2026, 430 B less again: a row that is the one above says so in a bit (from the second on),
and an alpha's code goes by the one on its left in the row (0, another, 15) and by the one above it, over 7 or not: six codes, not three.

  font_cut.py HEADER       (base/tools/gen_font.py's; written again)
"""
import contextlib
import io
import os
import re
import string
import sys
from pathlib import Path

APP = Path(__file__).resolve().parent.parent / "app"
SIGNS = " #%&'()+,-./:<>?^_"
KEEP = {f: set(string.ascii_uppercase + string.digits + SIGNS + small) for f, small in (("T", ""), ("XS", "ehnorstxy"), ("B", "ehnorstxy"))}


def texts():
    """the app's own texts in capitals that hold a letter the faces haven't"""
    for p in sorted(APP.rglob("*.[ch]")):
        if "build" in p.relative_to(APP).parts or p.name == "bank_data.h":
            continue
        t = re.sub(r"/\*.*?\*/", lambda m: "\n" * m[0].count("\n"), p.read_text(errors="replace"), flags=re.S)
        for i, ln in enumerate(t.split("\n")):
            for s in [] if ln.lstrip().startswith("#") else re.findall(r'"((?:[^"\\]|\\.)*)"', ln):
                if re.search(r"[A-Z0-9]", s) and not re.search(r"[a-z\\]", s) and not set(s) <= KEEP["T"]:
                    yield f'{p.relative_to(APP)}:{i + 1}: "{s}"'


def faces(g, text, packed):
    """gen_font's header with KEEP's faces laid out together, the faces the app doesn't draw with gone (one named in the code: it doesn't build); their bytes"""
    def coded(alphas, w):
        """a letter in turn: (None, a bit: this row is the one above) or (the code, the alpha)"""
        up = [0] * w
        for j in range(0, len(alphas), max(w, 1)):
            row = list(alphas[j:j + w])
            if j:
                yield None, int(row == up)
            if not j or row != up:
                for i, a in enumerate(row):
                    left = row[i - 1] if i else 0
                    yield (left > 0) + (left == 15) + 3 * (up[i] > 7), a
            up = row
    width = {f: [int(v) for v in re.search(rf"FONT_{f}_BW\[\d+\] = \{{(.*?)\}}", text).group(1).split(",")] for f in KEEP}
    freq = [dict.fromkeys(range(16), 0) for _ in range(6)]
    for f in KEEP:
        for alphas, w in {(tuple(h), tuple(a)): (a, w) for (h, a), w in zip(packed[f], width[f])}.values():
            for k, a in coded(alphas, w):
                if k is not None:
                    freq[k][a] += 1
    made = [g.huff_code(g.huff_lengths(c)) for c in freq]
    data, codes = [b for t, _ in made for b in t], [c for _, c in made]
    box, arrays, small = {}, [], len(data)
    out = [ln for ln in text.split("\n")]
    for f in KEEP:
        at, places, kinds = {}, [], []
        for (head, alphas), w in zip(packed[f], width[f]):
            if len(alphas) != w * head[2]:
                raise SystemExit(f"font_cut: a letter's box in {f}")
            b = (*head, w) if alphas else (0, 0, 0, 0)
            kinds.append(box.setdefault(b, len(box)))
            if not alphas:
                places.append(None)
                continue
            k = (b, tuple(alphas))
            if k not in at:
                at[k], acc, nb = len(data), 0, 0
                for c, a in coded(alphas, w):
                    code, n = (a, 1) if c is None else codes[c][a]
                    acc, nb = acc << n | code, nb + n
                acc <<= -nb % 8
                data += acc.to_bytes((nb + 7) // 8, "big")
            places.append(at[k])
        off = [min([p for p in places[i:i + 8] if p is not None], default=0) for i in range(0, len(places), 8)]
        low = [0 if p is None else p - off[i >> 3] for i, p in enumerate(places)]
        if max(low) > 255 or len(box) > 256:
            raise SystemExit(f"font_cut: {f}: eight letters over 255 B, or over 256 boxes")
        arrays += [f"static const uint8_t FONT_{f}_BW[{2 * len(low)}] = {{" + ", ".join(f"{k}, {v}" for k, v in zip(kinds, low)) + "};",
                   f"static const uint16_t FONT_{f}_OFF[{len(off)}] = {{" + ", ".join(map(str, off)) + "};"]
        small += 2 * len(low) + 2 * len(off)
    data += [0] * 3
    keep, skip = [], False
    for ln in out:
        m = re.match(r"static const \w+ FONT_(\w+?)(?:_(DATA|OFF|BW|ADV))?(?:\[\d+\])? = ", ln)
        if m and (m[1] not in KEEP or m[2] not in (None, "ADV")):
            skip = not ln.rstrip().endswith("};")
        elif skip:
            skip = ln != "};"
        elif ln.startswith("#define FONT_BOX_MAX "):   # (the largest of these)
            keep.append(re.sub(r" \d+ ", f" {max(b[2] * b[3] for b in box)} ", ln, count=1))
        elif m and m[2] is None:
            keep.append(ln.replace(f"FONT_{m[1]}_DATA", "FACE_DATA"))
        else:
            keep.append(ln)
    first = next(i for i, ln in enumerate(keep) if ln.startswith("static const uint8_t FONT_"))
    lines = [f"#define FONT_BOX_W {max(b[3] for b in box)}u", "#define FONT_FACES 1  /* the faces laid out together (tools/font_cut.py faces) */", f"static const uint8_t FACE_DATA[{len(data)}] = {{"]
    lines += ["    " + ", ".join(f"0x{b:02x}" for b in data[i:i + 24]) + "," for i in range(0, len(data), 24)]
    lines += ["};", "#define FACE_CODE FACE_DATA", f"static const uint8_t FACE_BOX[{len(box)}][4] = {{" + ", ".join("{%d, %d, %d, %d}" % b for b in box) + "};"]
    return "\n".join(keep[:first] + lines + arrays + keep[first:]), len(data) + 4 * len(box) + small - 84


def main():
    out = Path(sys.argv[1])
    if bad := list(texts()):
        raise SystemExit("font_cut: a letter the faces haven't (KEEP): " + "; ".join(bad))
    head = out.read_text()
    for k in ("TRIM", "PACK"):                   # (as fm1.toml asked for them)
        os.environ["FM1_FONT_" + k] = "1" if re.search(rf"^#define FONT_{k} 1\b", head, re.M) else ""
    if not os.environ["FM1_FONT_PACK"]:
        raise SystemExit("font_cut: the faces aren't packed (fm1.toml font_trim, font_pack): nothing to win")
    sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "base/tools"))
    import gen_font as g
    whole, pack, face = g.render, g.pack_face, iter([s[0] for s in g.SIZES])
    kept, packed = [], []

    def render(ttf, px, scale, pixel, first, last):
        keep = KEEP.get(next(face))              # (a face the app doesn't draw with: as it was, the compiler leaves it out)
        h, glyphs = whole(ttf, px, scale, pixel, first, last)
        if keep is None:
            return h, glyphs
        gone = {chr(first + i) for i, (_, _, a) in enumerate(glyphs) if chr(first + i) not in keep and any(a)}
        kept.append(len(glyphs) - len(gone))
        return h, [(adv, bw, a if chr(first + i) in keep else [0] * len(a)) for i, (adv, bw, a) in enumerate(glyphs)]

    def pack_face(boxes):                        # (kept for faces(); what gen_font writes of them is taken out there)
        packed.append(boxes)
        return pack([([0, 0, 0], [])])[0], [0] * len(boxes)

    g.render, g.pack_face = render, pack_face
    with contextlib.redirect_stdout(io.StringIO()):   # (it has said its sizes already, whole)
        g.main(str(out))
    if len(kept) != len(KEEP):
        raise SystemExit("font_cut: the set hasn't the faces T, XS and B")
    text, size = faces(g, out.read_text(), dict(zip([s[0] for s in g.SIZES], packed)))
    out.write_text(text)
    was = sum(int(re.search(rf"FONT_{f}_DATA\[(\d+)\]", head).group(1)) + 3 * int(re.search(rf"FONT_{f}_BW\[(\d+)\]", head).group(1)) for f in KEEP)
    print(f"font_cut: the letters the screens write alone, the three faces together: {was} B -> {size} B")


if __name__ == "__main__":
    main()
