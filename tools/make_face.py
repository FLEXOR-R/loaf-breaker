#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""LOAF BREAKER (0.9.30, FLEXOR): the start-up picture's face, for the VINYL BREAK record's label: a square of the
picture, 16 greys, 0 outside the circle (the label's colour there). 5 Dec 2026: each pixel range coded from its
neighbours as the splash is (make_egg.py --ac: FACE_AC, 783 B; 2,048 packed two to a byte before), decoded by the app
(common.c ac_*) into its frame each time the record is drawn.

  tools/make_face.py art/loaf_breaker.webp app/face_data.h
  tools/make_face.py --from-header OLD.h app/face_data.h   (a header of FACE_PX, two pixels a byte, re-coded as it is)
"""
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from make_egg import ac_pack, ac_unpack  # noqa: E402

SIZE, CX, CY, R = 64, 640, 500, 300      # the label's picture; its square in the art (centre, half side)


def write(out, px):
    buf = ac_pack(px, SIZE, SIZE)
    assert ac_unpack(buf, SIZE, SIZE) == px, "the range coder does not give the pixels back"
    with open(out, "w") as f:
        f.write("/* SPDX-License-Identifier: MPL-2.0 */\n")
        f.write("/* LOAF BREAKER: FACE, made by tools/make_face.py from loaf_breaker.webp: %d x %d, 16 greys (0 outside the\n"
                " * circle), each pixel range coded from its neighbours in %d bytes. Regenerate it with: tools/make_face.py\n"
                " * art/loaf_breaker.webp app/face_data.h */\n" % (SIZE, SIZE, len(buf)))
        f.write("#pragma once\n#include <stdint.h>\n#define FACE_N %d\n" % SIZE)
        f.write("static const uint8_t FACE_AC[%d] = {\n" % len(buf))
        for i in range(0, len(buf), 16):
            f.write("    " + ", ".join("0x%02X" % b for b in buf[i:i + 16]) + ",\n")
        f.write("};\n")
    print(f"{out}: {SIZE} x {SIZE}, {len(buf)} bytes")


def main():
    if sys.argv[1] == "--from-header":
        t = Path(sys.argv[2]).read_text()
        px = []
        for b in re.findall(r"0x([0-9A-Fa-f]{2})", t[t.index("FACE_PX"):]):
            v = int(b, 16)
            px += [v >> 4, v & 15]
        write(sys.argv[3], px)
        return
    from PIL import Image, ImageDraw, ImageOps
    src, out = sys.argv[1], sys.argv[2]
    im = Image.open(src).convert("L").crop((CX - R, CY - R, CX + R, CY + R)).resize((SIZE, SIZE), Image.LANCZOS)
    im = ImageOps.autocontrast(im, cutoff=1)
    m = Image.new("L", (SIZE, SIZE), 0)
    ImageDraw.Draw(m).ellipse((0, 0, SIZE - 1, SIZE - 1), fill=255)
    p, mk = im.load(), m.load()
    write(out, [max(1, p[x, y] * 15 // 255) if mk[x, y] else 0 for y in range(SIZE) for x in range(SIZE)])


if __name__ == "__main__":
    main()
