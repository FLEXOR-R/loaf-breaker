#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""img_same.py A B: the FM-1's image of two builds, the same but for the build's own number? (24 Dec 2026: code moved from a file to another
must leave the image as it was, and a plain cmp always differs: FM1B_BUILD, a hash of every source's name and text (base/tools/build.py
build_id), is in it.) A, B: a tree (its app/build/loaf-breaker.bin) or an image. Every place that differs must hold A's number in A and
B's in B, the same two everywhere. Exit 0: the same; 1: not, the first places said."""
import sys
from pathlib import Path


def image(p):
    p = Path(p)
    return (p / "app/build/loaf-breaker.bin" if p.is_dir() else p).read_bytes()


def main():
    if len(sys.argv) != 3:
        print(__doc__)
        return 2
    a, b = (image(p) for p in sys.argv[1:])
    if a == b:
        print(f"img_same: {len(a)} B, the same to the byte")
        return 0
    if len(a) == len(b):
        first = next(i for i in range(len(a)) if a[i] != b[i])
        for i in range(max(0, first - 3), first + 1):           # (the number's four bytes, one of which is the first that differs)
            na, nb, at = a[i:i + 4], b[i:i + 4], []
            x, k = bytearray(a), a.find(na)
            while k >= 0:
                if b[k:k + 4] == nb:
                    x[k:k + 4] = nb
                    at.append(f"{k:#x}")
                k = a.find(na, k + 1)
            if bytes(x) == b:
                print(f"img_same: {len(a)} B, the same but for the build's number, {int.from_bytes(na, 'little'):08X} and "
                      f"{int.from_bytes(nb, 'little'):08X}, at {', '.join(at)}")
                return 0
    d = [i for i in range(min(len(a), len(b))) if a[i] != b[i]]
    print(f"img_same: NOT the same: {len(a)} and {len(b)} B, {len(d)} bytes differ, from {d[0] if d else min(len(a), len(b)):#x}")
    return 1


if __name__ == "__main__":
    sys.exit(main())
