#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""scen_sound.py OLDTREE NEWTREE OUTDIR [NAME ..]: every scenario of the CI's list (NEWTREE's tests/ci_list.txt, the CUSTOMs' tests/ci_custom.txt;
tools/ci.py: an empty list is an error) that is the same file in both trees, its whole sound recorded on both simulators and
compared sample for sample; the ones that differ listed, how far from the start and by how much (23 Dec 2026). A scenario with a
wav of its own: its wavs. Both trees: ./build.sh --host first. Exit 1 if one differs."""
import array
import math
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

if len(sys.argv) < 4:
    raise SystemExit(__doc__)
A, B, D = (os.path.abspath(x) for x in sys.argv[1:4])
sys.path.insert(0, B + "/tools")
import ci                                             # noqa: E402

only = set(sys.argv[4:])
todo = [(n, e) for n, e in ci.names(None, Path(B)) if not only or n in only]
if not todo:
    raise SystemExit("scen_sound: none of these names is in the list")
os.makedirs(D, exist_ok=True)
HOST = "/app/build/host/loaf-breaker_host"


def rd(p):
    if not os.path.exists(p):
        return array.array("h")
    b = open(p, "rb").read()[44:]                     # (a script that ends before its wavstop: no header yet, the samples there)
    a = array.array("h")
    a.frombytes(b[:len(b) // 2 * 2])
    return a


same, quiet, sec, out, chg = 0, 0, 0.0, [], []
for s, env in todo:
    pa, pb = (f"{t}/tests/scenarios/{s}.txt" for t in (A, B))
    if not os.path.exists(pa):
        chg.append(s + " (new)")
        continue
    t = open(pb).read()
    if open(pa).read() != t:
        chg.append(s)
        continue
    w, r = re.findall(r"^wav (\S+)", t, re.M), []
    for k, T in (("a", A), ("b", B)):
        d, q = f"{D}/{k}", f"{D}/s.txt"
        shutil.rmtree(d, ignore_errors=True)
        os.makedirs(d)
        open(q, "w").write(t if w else "wav _all.wav\n" + t + "\nwavstop\n")
        subprocess.run([T + HOST, q, d], capture_output=True, cwd=T, env={**os.environ, **env})
        r.append([rd(f"{d}/{f}") for f in (w or ["_all.wav"])])
    a, b = r
    sec += sum(len(x) for x in a) / 88200
    if a == b:
        same += 1
        quiet += max(max(x) if len(x) else 0 for x in a) < 100
    else:
        x, y = next((x, y) for x, y in zip(a, b) if x != y)
        f = next((i for i in range(min(len(x), len(y))) if x[i] != y[i]), -1)
        e, dd = sum(q * q for q in x) or 1, sum((q - z) ** 2 for q, z in zip(x, y)) or 1
        g = sum(q * q for q in y) or 1
        out.append(f"{s}: from {f / 88200:.2f} s of {len(x) / 88200:.1f}, {10 * math.log10(dd / e):.0f} dB, "
                   f"level {10 * math.log10(g / e):+.1f} dB")
    shutil.rmtree(D + "/a", ignore_errors=True)
    shutil.rmtree(D + "/b", ignore_errors=True)
print(f"{same + len(out)} scenarios with the same script, {sec / 60:.0f} minutes of sound: {same} the same sample for sample "
      f"({quiet} of them silent), {len(out)} other; {len(chg)} scripts changed")
print("\n".join(out))
print("changed:", " ".join(chg))
sys.exit(1 if out else 0)
