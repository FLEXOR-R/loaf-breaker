#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""size_pass.py's two lists, OUT_TOO and LEFT_IN, measured again on the code as it is: after ./build.sh (the FM-1's: it leaves app/build/unity.ll),
  python3 tools/size_tune.py [ROUNDS]        (two by default; some 7 minutes each, one process; prints the two lists to put in size_pass.py)
The measure is the unity's own object, as the usual code comes out (9 s each): the image follows it by some 70 % (25 Dec 2026: the object
-2,618 B, the image -1,856), and only ./build.sh's image line says so. A round: every function of the UI that the optimiser copies into a
caller tried out of it, every one kept out tried in, each alone (many in one build: those whose callers have nothing in common); then the
winners one at a time from the largest, kept while the object is 6 B smaller or more. The interrupt's functions, the always_inline ones and
outline_pass.py's HOT are left alone, as in the build."""
import collections
import contextlib
import io
import re
import subprocess
import sys
import tempfile
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import outline_pass as op  # noqa: E402
import size_pass  # noqa: E402

UNITY = HERE.parent / "app/build/unity.ll"


def build(out, inn, work, keep=False):
    """-> {function: its bytes} with these two lists (and the IR before and after the middle end)"""
    size_pass.OUT_TOO, size_pass.LEFT_IN = set(out), set(inn)
    sized, mid, seen, o = (work / f for f in ("sized.ll", "mid.ll", "seen.ll", "o.o"))
    argv, sys.argv = sys.argv, ["size_pass.py", str(UNITY), str(sized)]
    with contextlib.redirect_stdout(io.StringIO()):
        size_pass.main()
    sys.argv = argv
    op.sh("nice", op.CC, *op.BASE, "-Oz", *[z for f in op.MID for z in ("-mllvm", f)], "-S", "-emit-llvm", sized, "-o", mid)
    ir = mid.read_text()
    seen.write_text(re.sub(r"^define internal ", "define ", ir, flags=re.M))
    op.sh("nice", op.CC, *op.BASE, "-Oz", "-Xclang", "-disable-llvm-optzns", "-mllvm", "-enable-ipra=0", "-c", seen, "-o", o)
    nm = subprocess.run([op.TC / "pi32v2/bin/nm", "-S", o], capture_output=True, text=True, check=True).stdout
    size = collections.Counter()
    for p in (ln.split() for ln in nm.splitlines()):
        if len(p) == 4 and p[2] in "tT":
            size[p[3]] += int(p[1], 16)
    return (size, op.functions(sized.read_text()), op.functions(ir)) if keep else size


def candidates(work, out, inn):
    """{function: ("out" or "in", the functions whose size it may change)}, and what they weigh today"""
    base, before, after = build(out, inn, work, True)
    app, text = size_pass.app_names(), UNITY.read_text()
    first = op.functions(text)
    hot = size_pass.audio_path(text.split("\n"), first, app) | set(op.HOT)
    group = dict(re.findall(r"^attributes (#\d+) = \{(.*)\}", text, re.M))
    calls = collections.defaultdict(collections.Counter)
    for f, (_, body) in before.items():
        for g in (g for ln in body for g in op.CALL.findall(ln)):
            calls[g][f] += 1

    def where(f, seen=()):               # the functions of the object that hold f's code
        return {f} if f in after else {x for c in calls[f] if c not in seen for x in where(c, seen + (f,))}
    todo = {}
    for f in first:
        m = size_pass.DEF.match(first[f][0])
        if f not in app or f in hot or re.search("alwaysinline|noinline", group.get(m.group(2), "") if m else ""):
            continue
        if f not in after:
            todo[f] = ("out", where(f) | {f})
        elif "noinline" in before[f][0] and 0 < sum(calls[f].values()) <= 3:
            todo[f] = ("in", {x for c in calls[f] for x in where(c)} | {f})
    return base, {f: v for f, v in todo.items() if len(v[1]) > 1}


def flip(out, inn, f, how):
    return (out | {f}, inn - {f}) if how == "out" else (out - {f}, inn | {f})


def main():
    out, inn, t0 = set(size_pass.OUT_TOO), set(size_pass.LEFT_IN), time.time()
    with tempfile.TemporaryDirectory(dir=UNITY.parent) as d:
        work = Path(d)
        for n in range(int(sys.argv[1]) if len(sys.argv) > 1 else 2):
            base, todo = candidates(work, out, inn)
            best, won, left = sum(base.values()), [], sorted(todo)
            print(f"round {n + 1}: the object {best} B, {len(todo)} functions to try", flush=True)
            while left:
                used, now, a, b = set(), [], out, inn
                for f in left:
                    if not todo[f][1] & used:
                        now.append(f)
                        used |= todo[f][1]
                        a, b = flip(a, b, f, todo[f][0])
                left = [f for f in left if f not in now]
                r = build(a, b, work)
                won += [(sum(r[x] - base[x] for x in todo[f][1]), f) for f in now]
            for gain, f in sorted(w for w in won if w[0] <= -6):
                a, b = flip(out, inn, f, todo[f][0])
                s = sum(build(a, b, work).values())
                if s <= best - 6:
                    print(f"  {s - best:+d} B  {f} {todo[f][0]}  ({time.time() - t0:.0f} s)", flush=True)
                    best, out, inn = s, a, b
    app = size_pass.app_names()
    for name, v in (("OUT_TOO", out), ("LEFT_IN", inn)):
        print(f"{name} = {{" + ", ".join(f'"{f}"' for f in sorted(v & app)) + "}")
    print(f"the object {best} B")


if __name__ == "__main__":
    main()
