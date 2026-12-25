#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""LOAF BREAKER's faces with the letters its screens write, and no others (25 Dec 2026, for room: -1.8 KB). base/tools/gen_font.py makes 95 glyphs a
face; the screens are in capitals, and half of the signs are never written. fm1.toml `gen` runs this after it, on its header: the same generator, the
same glyphs to the pixel, but a letter that isn't in KEEP is blank (its width kept, so that nothing after it moves), every blank one stored once, and
the codes of the alphas made for what is left.

A text with a letter that isn't here has a hole in it: the build stops on one in capitals (texts), the simulator says FAIL when it draws any
(ui/common.c gt_text), and the letter goes in KEEP. The names a player writes (their breaks, their drums) come from the site's pages: capitals, digits, spaces. In small letters: the platform's "SEL yes   HOME no",
"then restore", RESET's "TURN x5".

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
    kept = []

    def render(ttf, px, scale, pixel, first, last):
        keep = KEEP.get(next(face))              # (a face the app doesn't draw with: as it was, the compiler leaves it out)
        h, glyphs = whole(ttf, px, scale, pixel, first, last)
        if keep is None:
            return h, glyphs
        gone = {chr(first + i) for i, (_, _, a) in enumerate(glyphs) if chr(first + i) not in keep and any(a)}
        kept.append(len(glyphs) - len(gone))
        return h, [(adv, bw, a if chr(first + i) in keep else [0] * len(a)) for i, (adv, bw, a) in enumerate(glyphs)]

    def pack_face(boxes):
        one = {}
        for h, a in boxes:
            one.setdefault((tuple(h), tuple(a)), len(one))
        data, offs = pack([(list(h), list(a)) for h, a in one])
        return data, [offs[one[tuple(h), tuple(a)]] for h, a in boxes]

    g.render, g.pack_face = render, pack_face
    with contextlib.redirect_stdout(io.StringIO()):   # (it has said its sizes already, whole)
        g.main(str(out))
    if len(kept) != len(KEEP):
        raise SystemExit("font_cut: the set hasn't the faces T, XS and B")
    size = {f: [int(re.search(rf"FONT_{f}_DATA\[(\d+)\]", t).group(1)) for t in (head, out.read_text())] for f in KEEP}
    print("font_cut: the letters the screens write alone: " + ", ".join(f"{f} {a} B -> {b} B" for f, (a, b) in size.items()))


if __name__ == "__main__":
    main()
