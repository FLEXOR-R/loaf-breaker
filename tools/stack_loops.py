#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""LOAF BREAKER: the loops of the FM-1 image's calls, by name, after a device build (./build.sh):

  python3 tools/stack_loops.py [APP_DIR]          (app by default: app/build/loaf-breaker.elf, its *.opt.ll, app/fm1.toml)

The build's own check (base/tools/stack_depth.py) walks the calls from the roots in the order Python's sets give, another at each run: a loop
that goes through a function fm1.toml bounds (stack_bounds) stops the build or not by the way it is entered. This says it whatever the
order: a loop is refused when a function of it that isn't bounded can be entered from outside. Two ways into one (24 Dec 2026): a door
(ui/page.h) or a held key's line (ui/held.c) that comes back to a dispatcher or to another door; a function given as a PARAMETER: the FM-1's
compiler doesn't tell the check what it can be, so it counts every function with the same types whose address is taken: give it types no door
and no table has (ui/common.c off_tf)."""
import pathlib
import subprocess
import sys
import tomllib

ROOT = pathlib.Path(__file__).resolve().parent.parent
APP = pathlib.Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else ROOT / "app"
sys.path.insert(0, str(ROOT / "base/tools"))
import stack_depth                                          # noqa: E402
import stack_ir                                             # noqa: E402

OBJDUMP = pathlib.Path.home() / ".jieli/toolchain/pi32/bin/objdump"
sys.setrecursionlimit(100000)


def main():
    conf = tomllib.loads((APP / "fm1.toml").read_text())
    elf = next(iter((APP / "build").glob("*.elf")))
    dis = subprocess.run([str(OBJDUMP), "-d", "-mcpu=r3", str(elf)], capture_output=True, text=True).stdout
    irt, _ = stack_ir.targets([p.read_text(errors="replace") for p in sorted((APP / "build").rglob("*.opt.ll"))])
    fns = stack_depth.parse(dis)
    start = {v["addr"]: k for k, v in fns.items() if v["addr"] is not None}
    copies = {}
    for k in fns:
        copies.setdefault(k.split("#")[0], []).append(k)
    calls = {}
    for f, v in fns.items():
        c = {start.get(a, n) for n, _, a in v["calls"]}
        if v["indirect"]:
            c |= {x for g in irt.get(f.split("#")[0], ()) for x in copies.get(g, [])}
        calls[f] = sorted(x for x in c if x in fns)
    bounds = set(stack_depth.BOUNDS) | {b.split("=")[0] for b in conf.get("stack_bounds", [])}
    index, low, stack, loops = {}, {}, [], []

    def walk(v):
        index[v] = low[v] = len(index)
        stack.append(v)
        for w in calls[v]:
            if w not in index:
                walk(w)
                low[v] = min(low[v], low[w])
            elif w in stack:
                low[v] = min(low[v], index[w])
        if low[v] == index[v]:
            i = stack.index(v)
            if len(stack) - i > 1 or v in calls[v]:
                loops.append(set(stack[i:]))
            del stack[i:]

    for f in sorted(calls):
        if f not in index:
            walk(f)
    bad = 0
    for loop in loops:
        free = {f for f in loop if f.split("#")[0] not in bounds}
        for f in sorted(free):
            into = sorted(g for g in calls if g not in loop and f in calls[g])
            if not into and len(loop) > 1:
                continue
            seen, todo = {f: None}, [f]                     # (its shortest way back to itself)
            path = []
            while todo and not path:
                g = todo.pop(0)
                for c in calls[g]:
                    if c == f:
                        while g is not None:
                            path.append(g)
                            g = seen[g]
                        break
                    if c in loop and c not in seen:
                        seen[c] = g
                        todo.append(c)
            bad += 1
            print(f"FAIL  {' > '.join([f] + path[::-1][1:] + [f])}   (entered from {', '.join(into[:4]) or 'itself'})")
    print(f"stack_loops: {len(loops)} loops, {sum(len(x) for x in loops)} functions in them, {bad} not bounded")
    return 1 if bad else 0


sys.exit(main())
