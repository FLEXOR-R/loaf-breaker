#!/usr/bin/env python3
"""The stacks' static worst, every call counted (24 Dec 2026).

fm1-base's own check (fm1.toml stack_check, base/tools/stack_depth.py) reads the calls in the disassembly by the name the
disassembler writes beside them. Inside a conditional block it writes none ("ifs (r9 > 103) { call 904 }"): about a hundred
calls were lost, one of them VINYL BREAK's picture's (ui/pads.c vn_band -> face_decode), the deepest path of all: 6.1 KB
where the build said 4.7. Here each such call is given its name back (the target is the next instruction's address plus the
number), then the same analysis is run on the same files. Over a stack's size, or under its margin (25 %, 1 KB at least),
or a call that leads nowhere: the build fails (build.sh).

  tools/stack_calls.py app/build [NAME.elf ...]"""
import pathlib
import re
import sys

HERE = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(HERE / "base/tools"))
import stack_depth                                 # noqa: E402
try:
    import tomllib
except ImportError:                                # (Python 3.10 and before)
    import tomli as tomllib

BARE = re.compile(r"^(call|goto) (-?\d+)\s*$")


def named(dis):
    """the disassembly with every bare call and goto named; -> (text, how many named, those leading nowhere)"""
    start, name, lines = {}, None, dis.splitlines()
    for ln in lines:                               # each function's first address
        m = stack_depth.FN.match(ln)
        if m:
            name = m.group(1)
            continue
        m = stack_depth.INS.match(ln)
        if m and name:
            start[int(m.group(1), 16)] = name
            name = None
    ends, out, n, lost, cur = sorted(start), [], 0, [], None
    import bisect
    for ln in lines:
        m = stack_depth.FN.match(ln)
        if m:
            cur = m.group(1)
        m = stack_depth.INS.match(ln)
        b = BARE.match(m.group(3).strip()) if m else None
        if b:
            a = int(m.group(1), 16)
            t = a + len(m.group(2).split()) + int(b.group(2))
            if t in start:
                ln = f"{ln.rstrip()} <{start[t]} : {t:x} >"
                n += 1
            else:                                  # (inside a function: a goto of its own; a call there: never)
                i = bisect.bisect_right(ends, t) - 1
                own = i >= 0 and start[ends[i]] == cur
                if b.group(1) == "call" or not own:
                    lost.append(f"{cur} {a:x} {b.group(0)}")
        out.append(ln)
    return "\n".join(out), n, lost


def free_cycles(dis, words, irs, bounds):
    """the recursions no bounded function (fm1.toml stack_bounds, stack_depth.BOUNDS) is part of: the same analysis with
    those functions' bodies left out. A bounded cycle is entered at any of its functions (a page's drawing calls dp_value
    before track_value does; the outliner's shared tails are in it too), in the order Python's sets have: the first
    analysis named one of them at random, one build in five (24 Dec 2026)"""
    hold, out, skip = set(bounds) | set(stack_depth.BOUNDS), [], 0
    for ln in dis.splitlines():
        m = stack_depth.FN.match(ln)
        if m:
            skip = 1 if m.group(1).split("#")[0] in hold else 0
        elif skip and stack_depth.INS.match(ln):   # (its first instruction kept for its address, if it calls nothing)
            skip += 1
            if skip > 2 or stack_depth.CALL.search(ln) or stack_depth.GOTO.search(ln):
                continue
        out.append(ln)
    r = stack_depth.analyse("\n".join(out), words, irs, {})
    return [f"{f} ({' > '.join(r['cycles'].get(f, []))})" for f in r["notes"]["recursion"]]


def openers(dis, words, irs):
    """the way from an interrupt, the audio or the second core to tx_open (tools/text_pass.py: the screens' texts, the main loop's alone), or nothing: the
    same analysis with no frame but tx_open's, on the image itself (28 Dec 2026). The crash screen's left out: nothing runs after it, and tx_open hands
    its plain texts back at once."""
    was = stack_depth.parse

    def parse(d):
        fns = {k: {**v, "frame": int(k.split("#")[0] == "tx_open")} for k, v in was(d).items()}
        fns.get("fm1_fault_c", {})["calls"] = set()
        return fns
    try:
        stack_depth.parse = parse
        r = stack_depth.analyse(dis, words, irs, {})
    finally:
        stack_depth.parse = was
    if not r["main"][0]:
        return []                                  # (an image without it)
    more = [r["depth"]("fm1_cpu1_main")] if "fm1_cpu1_main" in r["frames"] else []
    return next((p for _, d, p in [*r["irq"], *[("cpu1", *m) for m in more]] if d), [])


def main():
    out = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else "app/build")
    conf = tomllib.loads((HERE / "app/fm1.toml").read_text())
    elf = out / (conf.get("name", "loaf-breaker").lower() + ".elf")
    dis, n, lost = named(elf.with_suffix(".dis").read_text(errors="replace"))
    irs = [p.read_text(errors="replace") for p in sorted(out.rglob("*.opt.ll"))]
    if not irs:
        raise SystemExit("stack_calls: no optimised IR (app/build/*.opt.ll)")
    bounds = {k: int(v) for k, v in (b.split("=") for b in conf.get("stack_bounds", []))}
    words = stack_depth.elf_words(elf)
    r = stack_depth.analyse(dis, words, irs, bounds)
    r["notes"]["recursion"] = free_cycles(dis, words, irs, bounds)
    bad = [f"a call that leads nowhere: {', '.join(lost[:6])}"] if lost else []
    bad += [f"{k}: {', '.join(v[:8])}" for k, v in r["notes"].items()
            if v and k in ("recursion", "var", "indirect, all taken")]
    for what, d, path, size in (("main", r["main"][0], r["main"][1], conf["main_stack"]),
                                ("interrupt", r["irq_total"], [p[2][-1] for p in r["irq"] if p[2]], conf["irq_stack"])):
        need = stack_depth.need(d)
        line = f"{what} stack {d:,} B at most of {size:,} ({' > '.join(path[-5:])})"
        print(f"stack_calls: {line}")
        if need > size:
            bad.append(f"{line}: {need:,} B wanted (fm1.toml {'main' if what == 'main' else 'irq'}_stack)")
    way = openers(dis, words, irs)
    if way:
        bad.append(f"a coded text opened outside the main loop: {' > '.join(way)}")
    c2 = r["depth"]("fm1_cpu1_main")[0] if "fm1_cpu1_main" in r["frames"] else 0
    print(f"stack_calls: {n} calls in conditional blocks counted; the second core's stack {c2:,} B at most of "
          f"{conf.get('cpu2_stack', 0) - 256:,}")
    if c2 > conf.get("cpu2_stack", 1 << 20) - 256:
        bad.append(f"the second core's stack: {c2:,} B (fm1.toml cpu2_stack, its lowest 256 B the guard)")
    for b in bad:
        print(f"stack_calls: ERROR {b}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
