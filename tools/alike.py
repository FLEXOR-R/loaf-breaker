#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""LOAF BREAKER: where a break sounds like an earlier place of its own bar (a hit played again) -> breaks/alike.txt, a line a break. The bank built into
the firmware is coded shorter with them (tools/prep_breaks.py, CODED: the same samples bit for bit, with or without; about 1.8 KB a break).

    python3 tools/alike.py              every break of breaks/breaks.txt that has no line, or whose samples changed since (its level, its nibbles)
    python3 tools/alike.py --all        every one again (some minutes)
    python3 tools/alike.py --built      those marked * alone

By hand, when a break comes in or changes: a C compiler (cc), never needed by a build. A break without its line plays the same and takes more room."""
import argparse
import subprocess
import struct
import tempfile
import zlib
from pathlib import Path

import prep_breaks as pb

HERE = Path(__file__).resolve().parent
HEAD = """# LOAF BREAKER: where each break sounds like an earlier place of its own bar. Written by tools/alike.py, read by tools/prep_breaks.py (CODED) to
# take less room in the firmware: the same sound bit for bit, whatever is here or not.
# the CRC-32 of its ADPCM, its samples, its name, then FROM:BACK .., from this sample on the place so many samples back (:4 its own last moves)
"""


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--built", action="store_true")
    ap.add_argument("--list", type=Path, default=HERE.parent / "breaks" / "breaks.txt")
    ap.add_argument("-o", "--out", type=Path, default=pb.ALIKE)
    a = ap.parse_args()
    args = argparse.Namespace(bars=1, slices=16, break_slices=16, rate=22050, transients=True, loudness=-12.0, name_prefix="", pcm16=False)
    old = {}
    if a.out.exists():
        for line in a.out.read_text(encoding="utf-8").splitlines():
            f = line.split("#")[0].split()
            if len(f) >= 3:
                old[f[0]] = " ".join(f)
    lines, new = [], []
    for spec, shown in pb.read_list(a.list, not a.built):
        try:
            s = pb.prepare(spec, args, shown)
        except SystemExit as e:                      # (one the firmware can't take as it stands: left out, said)
            print(e)
            continue
        crc, bars = f"{zlib.crc32(s['data']):08x}", s["bars"]
        if crc in (x[0] for x in lines):
            continue
        name = s["name"].strip().replace(" ", "_")
        lines.append([crc, f"{crc} {s['len']} {name}", old.get(crc)])
        if a.all or crc not in old:
            new.append((lines[-1], s["len"], (s["len"] // bars) & ~1 if bars >= 2 else 0, pb.nibbles(s["data"], s["len"])))
    print(f"{len(lines)} breaks, {len(new)} to look at")
    if new:
        with tempfile.TemporaryDirectory() as d:
            subprocess.run(["cc", "-O3", "-fwrapv", "-ffast-math", "-o", f"{d}/alike", str(HERE / "alike.c"), "-lm"], check=True)
            data = struct.pack("<I", len(new)) + b"".join(struct.pack("<II", n, mid) + bytes(nib) for _, n, mid, nib in new)
            out = subprocess.run([f"{d}/alike"], input=data, stdout=subprocess.PIPE, check=True).stdout.decode().splitlines()
        for (x, _, _, _), places in zip(new, out):
            x[2] = f"{x[1]} {places}".strip()
    keep = [x[2] for x in lines] + ([v for k, v in old.items() if k not in (x[0] for x in lines)] if a.built else [])
    a.out.write_text(HEAD + "\n".join(sorted(keep, key=lambda v: v.split()[2])) + "\n", encoding="utf-8")
    print(f"wrote {a.out}")


if __name__ == "__main__":
    main()
