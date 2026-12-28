#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The proof of tools/outline_pass.py's step 3 (shared instruction sequences), after each device build (build.sh).

It knows nothing of how the pass chose: it links the same code WITHOUT the shared bodies (outline/*.plain.s, each unit as the
pass wrote it before sharing anything) with the build's other objects, then reads that image and the real one side by side,
function by function: it goes into each shared body where the real one calls it, comes back where it returns, and asks for
the same instructions, byte for byte, the same branch targets, the same addresses (a flash object may have moved: the same
object, the same offset), the same read-only data, the same .data (what the start puts in the SRAM: size_pass.py's texts and tables, 26 Dec 2026);
and that the return address was on the stack wherever a call was put in.

  outline_check.py BUILD_DIR [NAME]        BUILD_DIR/NAME.elf (default loaf-breaker); exit 1 on any difference
"""
import bisect
import collections
import json
import os
import re
import subprocess
import sys
from pathlib import Path

import door_pass
import tab_pass

TC = Path(os.environ.get("JIELI_TOOLCHAIN") or Path.home() / ".jieli/toolchain")
CC, LD, OBJDUMP, OBJCOPY = (TC / p for p in ("pi32v2/bin/clang", "pi32v2/bin/ld", "common/bin/objdump", "common/bin/objcopy"))
XIP, TEXT = 0x02000000, 0x02000120                # the app's window; .text's address (device/app_packed.ld)
LINE = re.compile(r"^\s*([0-9a-f]+):\s+((?:[0-9a-f]{2} )+) *(?:\t|(?=< \d+ : 0x))(\t*)(.*)$")   # (or a jump table's entry)
OURS = re.compile(r"^ol_\d+$")
ANN = re.compile(r" <[^<>]*?(?:\+0x[0-9a-fA-F]+)? : [0-9a-f]+ >")
NUM = re.compile(r"\b(goto|call) (-?\d+)")
HEX = re.compile(r"\b0x([0-9a-fA-F]+)")          # (a branch nearer takes a shorter form: its test's number written otherwise)
SAVE = ("[--sp] = rets", "[--sp] = {rets}")
BACK = ("pc = [sp++]", "{pc} = [sp++]")
FROM15 = re.compile(r"^(r\d+) = r15(?: \+ (-?\w+))?$")   # (27 Dec 2026: outline_pass.py's R15, an address in the UI's functions)
DOOR = re.compile(r"^w15_(\w[\w.]*)$")
ACCESS = re.compile(r"^(?:(r\d+) = )?([bh]?)\[(r\d+)(?:\+(-?\d+))?\]((?: \([us]\))?|(?: = r\d+))$")   # (a load, or a store)


def run(*cmd):
    r = subprocess.run([str(c) for c in cmd], capture_output=True, text=True, errors="replace")
    if r.returncode:
        raise SystemExit(f"outline_check: {Path(str(cmd[0])).name}: {r.stderr[-500:]}")
    return r.stdout


def flash(a):
    return XIP <= a < XIP + 0x100000


def regs(text):
    """the registers an instruction names (r7-r4: all four; r1_r0: both)"""
    out = set()
    for a, b in re.findall(r"(?<![\w.])r(\d+)(?:[-_]r(\d+))?(?!\d)", text):
        out |= set(range(min(int(a), int(b or a)), max(int(a), int(b or a)) + 1))
    return out


class Dead:
    """the loads R15 does alone (outline_pass.py's Block.fold), proved on the plain image: where such a load read [rX+n], rX held the address it was
    given just before, whichever way it was reached; and nothing else could ever read that rX, so that the instruction that gave it may go"""
    def __init__(self, A):
        self.A, self.known, self.memo, self.second = A, {}, {}, {}

    def steps(self, lo, hi):
        """{an instruction: (where it goes on to, None: out of the function; the registers it writes for sure, those it may write)}"""
        if lo in self.known:
            return self.known[lo]
        A, out, a = self.A, {}, lo
        while a < hi:
            if a not in A.ins:
                a += 1
                continue
            raw, text = A.ins[a]
            t, n = ANN.sub("", text).rstrip("# ").strip(), a + len(raw)
            to, m = [n], re.match(r"^(r\d+(?:_r\d+)?|\{.*?\}) (=|\+=|-=|&=|\|=|\^=|<<=|>>=|>>>=|\*=) (.*)$", t)
            may = regs(m[1]) if m else set() if re.match(r"^([bhd]?\[.*\] = |if|\[sp|\}|goto|call|rts|sp)", t) else regs(t)
            may |= {r for x in re.findall(r"(?:\+\+|--)(r\d+)|(r\d+)(?:\+\+|--)", t) for r in regs(x[0] + x[1])}
            sure = regs(m[1]) if m else set()
            if text.rstrip().endswith("#"):       # (two at once: the second reads what was there before the first)
                u = ANN.sub("", A.ins[n][1]).rstrip("# ").strip()
                t, w, self.second[n] = t + " # " + u, re.match(r"^(r\d+(?:_r\d+)?|\{.*?\}) (=|\+=|-=|&=|\|=|\^=|<<=|>>=|>>>=|\*=) (.*)$", u), regs(t)
                may, sure = regs(t), sure | (regs(w[1]) if w else set())
            if re.search(r"\bcall\b", t):
                may, sure = may | {0, 1, 2, 3}, sure | {0, 1, 2, 3}
            if re.match(r"^tb[bh] \[", t):
                to, e = [], n
                while n in A.ins and re.search(r"< \d+ : 0x", A.ins[n][1]):
                    to.append(e + 2 * int.from_bytes(A.ins[n][0], "little"))
                    n += len(A.ins[n][0])
            elif "goto" in t:
                x = A.target(a)
                to = [x if x is not None and lo <= x < hi else None] + ([] if t.startswith("goto") else [n])
            elif re.match(r"^rts$|^(pc|\{pc.*\}) = ", t):
                to = [None]
            if a in A.past and t.endswith("{"):
                to.append(A.past[a])
            elif a in A.past and to == [n]:
                to = [A.past[a]]
            if a not in out:
                out[a] = to, sure, may, t
            a = n
        self.known[lo] = out
        return out

    def read(self, lo, hi, a, r, but=(), top=True):
        """whether r may be read from `a` on, before it is given another value (but: where that reading is known and done without)"""
        st, seen, todo = self.steps(lo, hi), set(), [a]
        while todo:
            a = todo.pop()
            if a in seen:
                continue
            seen.add(a)
            if a not in st:
                return True
            to, sure, _, t = st[a]
            x = self.A.target(a)
            for u in t.split(" # ") if r in regs(t) else ():
                m = re.match(r"^(r\d+(?:_r\d+)?|\{.*?\}) = (.*)$", u)     # (given a value it doesn't read)
                if r in regs(u) and (a not in but or "#" in t) and not (m and r in regs(m[1]) and r not in regs(m[2])):
                    return True
            if r < 4 and (t.startswith("call") or None in to and "goto" in t):
                f = self.A.func(x) if x is not None else None
                if f is None or f[1] or self.reads(f[0], x, r):
                    return True
            if r in sure:
                continue
            for q in to:
                if q is not None:
                    todo.append(q)
                elif top and (r < 2 and "goto" not in t or r > 3):
                    return True                   # (what the function gives back, or its caller's own)
        return False

    def reads(self, n, a, r):
        """whether the function n at a may read its argument r"""
        if (a, r) not in self.memo:
            self.memo[a, r] = True                # (while it isn't known: a function that calls itself)
            hi = next(e for b, e in self.A.named[n] if b == a)
            self.memo[a, r] = self.read(a, hi, a, r, top=False)
        return self.memo[a, r]

    def holds(self, lo, hi, a, r):
        """the one address r can hold at a (None: not known)"""
        st = self.steps(lo, hi)
        if ("in", lo) not in self.known:
            state, todo = {lo: {}}, [lo]          # (a register that isn't there: anything)
            while todo:
                p = todo.pop()
                now = dict(state[p])
                to, sure, may, t = st[p]
                for q in may:
                    now.pop(q, None)
                raw = self.A.ins[p][0]
                m = re.match(r"^r(\d+) = -?\d+$", t)
                if m and len(raw) == 6 and p not in self.A.block:
                    now[int(m[1])] = int.from_bytes(raw[2:6], "little")
                for q in to:
                    if q in st:
                        was = state.get(q)
                        new = now if was is None else {k: v for k, v in was.items() if now.get(k) == v}
                        if new != was:
                            state[q] = new
                            todo.append(q)
            self.known["in", lo] = state
        return None if r in self.second.get(a, ()) else self.known["in", lo].get(a, {}).get(r)


class Image:
    def __init__(self, elf):
        syms = []
        for ln in run(OBJDUMP, "-t", elf).splitlines():
            m = re.match(r"^([0-9a-f]+) (.)(.{6})\s*(\S+)\t+\s*([0-9a-f]+)\s*(.*)$", ln)
            if m and m.group(6).strip() and m.group(4) not in ("*ABS*", "*UND*"):
                syms.append((int(m.group(1), 16), int(m.group(5), 16), m.group(6).strip(), "F" in m.group(3)))
        self.ins, self.block = {}, set()          # {address: (bytes, text)}; the addresses inside an if-block
        self.past, last, opened, wait = {}, None, [], []     # past: {an if-block's head, or the last of its first half: where it goes instead}
        for ln in run(OBJDUMP, "-d", "-mcpu=r3", elf).splitlines():
            m = LINE.match(ln)
            if not m and opened and ln.strip().startswith("}"):
                head = opened.pop()
                wait.append(head)                 # (past its head: the other half, or the end)
                if ln.strip().startswith("} else"):
                    opened.append(last)
                continue
            if m:
                a = int(m.group(1), 16)
                self.past.update((h, a) for h in wait)
                wait, last = [], a
                if m.group(4).rstrip().endswith("{"):
                    opened.append(a)
                self.ins[a] = (bytes(int(x, 16) for x in m.group(2).split()), re.sub(r"\s+", " ", m.group(4).strip()))
                if m.group(3):
                    self.block.add(a)
        self.funcs = sorted((a, a + z, n) for a, z, n, f in syms if f and z)
        self.starts = [f[0] for f in self.funcs]
        self.named = collections.defaultdict(list)
        for a, e, n in self.funcs:
            self.named[n].append((a, e))
        self.objs = sorted((a, z, n) for a, z, n, f in syms if not f and z)
        self.objat = [o[0] for o in self.objs]
        self.at = collections.defaultdict(set)
        for a, z, n, f in syms:
            if not n.startswith("."):
                self.at[a].add(n)
        tmp = Path(str(elf) + ".text")
        self.text, self.data = b"", b""
        for sec in ("text", "data"):
            run(OBJCOPY, "-O", "binary", "-j", "." + sec, elf, tmp)
            setattr(self, sec, tmp.read_bytes())
            tmp.unlink()

    def func(self, a):
        i = bisect.bisect_right(self.starts, a) - 1
        return (self.funcs[i][2], a - self.funcs[i][0]) if i >= 0 and a < self.funcs[i][1] else None

    def obj(self, a):
        i = bisect.bisect_right(self.objat, a) - 1
        return (self.objs[i][2], a - self.objs[i][0]) if i >= 0 and a < self.objs[i][0] + self.objs[i][1] else None

    def target(self, a):                          # (from the distance: the disassembler doesn't always name it)
        raw, text = self.ins[a]
        m = NUM.search(ANN.sub("", text))
        return a + len(raw) + int(m.group(2)) if m else None

    def saved(self, lo, hi):
        """{address: the return address is on the stack there, whichever way it was reached}"""
        tab, a = {}, lo
        while a < hi:
            if a not in self.ins:
                a += 1
                continue
            raw, text = self.ins[a]
            n = a + len(raw)
            if re.match(r"^tb[bh] \[", text):
                e, tab[a] = n, []
                while n in self.ins and re.search(r"< \d+ : 0x", self.ins[n][1]):
                    tab[a].append(e + 2 * int.from_bytes(self.ins[n][0], "little"))
                    n += len(self.ins[n][0])
            a = n
        st, work = {lo: False}, [lo]

        def put(p, v):
            if lo <= p < hi and (p not in st or st[p] and not v):
                st[p] = v
                work.append(p)
        while work:
            a = work.pop()
            if a not in self.ins:
                continue
            v = w = st[a]
            raw, text = self.ins[a]
            n = a + len(raw)
            if re.match(r"^\[--sp\] = \{?rets", text):
                w = True
            elif re.match(r"^(\{rets.*\}|rets) = ", text):
                w = False
            if a in tab:
                for t in tab[a]:
                    put(t, w)
                continue
            if "goto" in text:
                t = self.target(a)
                if t is not None:
                    put(t, w)
            if text.endswith("{"):                # (a block: in, or past it)
                z = n
                while z in self.block:
                    z += len(self.ins[z][0])
                put(z, v)
            if re.match(r"^goto |^rts$|^(pc|\{pc.*\}) = ", text):
                continue
            put(n, w)
        return st


def plain_image(out):
    """the same code with nothing shared, linked as build.py links it"""
    w = out / "outline"

    def made(p):
        run(CC, "-target", "pi32v2", "-mcpu=r3", "-mfprev1", "-c", p, "-o", p.with_suffix(".o"))
        return p.with_suffix(".o")
    ld = next((p for p in (out / "ram_top.ld", out / "app_packed.ld") if p.exists()),    # (the link script this build used)
              Path(__file__).resolve().parent.parent / "base/device/app_packed.ld")
    objs = [out / "crt0.o", out / "fm1_vec.o", out / "fm1_isr.o", made(w / "unity.plain.s")] + \
        [o for o in (out / "fm1_cpu1.o",) if o.exists()] + \
        [made(p) for p in sorted(w.glob("*.plain.s")) if p.name != "unity.plain.s"]
    run(LD, "--gc-sections", "-e", "_start", "-T", ld, *objs, "-o", w / "plain.elf")
    return w / "plain.elf"


def compare(A, B):
    bad, addrs, jumps, never = [], [], [], []
    skips, loads, dead = {}, collections.defaultdict(set), Dead(A)
    r15, needs = {}, set()                        # what the doors put in r15; the functions and bodies of B that count on it
    for n, va in B.named.items():
        if DOOR.match(n):
            for lo, hi in va:
                t = [B.ins[a] for a in sorted(range(lo, hi, 2)) if a in B.ins]
                m = len(t) == 4 and re.match(r"^r15 = -?\d+", t[1][1]) and len(t[1][0]) == 6
                if not m or t[0][1] != "[--sp] = {rets, r15}" or t[3][1] != "{pc, r15} = [sp++]" or not t[2][1].startswith("call ") or (
                        B.func(B.target(lo + len(t[0][0]) + 6)) != (DOOR.match(n)[1], 0)):
                    bad.append((n, "is no door"))
                else:
                    r15[int.from_bytes(t[1][0][2:6], "little")] = n
    if len(r15) > 1:
        bad.append(("r15", "not the same address at each door"))
    r15 = min(r15, default=None)
    calls, short = 0, set()
    for n, va in A.named.items():
        if len(va) != len(B.named.get(n, ())):
            bad.append((n, "missing or doubled"))
    names = [(n, a, b) for n, va in A.named.items() if len(va) == len(B.named.get(n, ())) for a, b in zip(va, B.named[n])]
    start = next((a for a, n in B.at.items() if "_data_start" in n), 0)
    numbers = {a: int.from_bytes(B.data[a - start:a - start + 4], "little") for a, z, n in B.objs if n.startswith("w15k_")}
    given = set()
    begins = {a: n for a, _, n in B.funcs}
    ended = re.compile(r"^goto |^rts$|^(pc|\{pc.*\}) = ")

    def own(b, stack, a, safe, x):
        """B from b on, up to an instruction of its own: into and out of the shared bodies, along the gotos (28 Dec 2026: a function may end in
        another's, or go on into the next one) -> (where, the ways back: [(address, that body saved rets)]); or as soon as it is at the start of
        the function x, where A goes; or a text: what is wrong"""
        nonlocal calls
        met = set()
        while True:
            if b not in B.ins:
                return "no instruction in the shared image"
            if x is not None and begins.get(b) in (x, "w15_" + x) and not B.func(b)[1]:
                return b, stack
            if (b, stack) in met:                 # (it stays there for good: `while (1);`)
                return b, stack
            met.add((b, stack))
            raw, text = B.ins[b]
            t = B.target(b)
            f = begins.get(t)
            if stack and text in SAVE:            # (its own: the return address was there already)
                if stack[-1][1]:
                    return "the return address saved twice"
                stack = stack[:-1] + ((stack[-1][0], True),)
                b += len(raw)
            elif text.startswith("call ") and f and OURS.match(f):
                if not (stack[-1][1] if stack else safe):
                    return f"the return address lost, {f}"
                calls += 1
                stack, b = stack + ((b + len(raw), False),), t
            elif text.startswith("goto ") and t is not None and b not in B.block:
                calls += bool(f and OURS.match(f))
                b = t
            elif stack and (text == "rts" or text in BACK):
                if stack[-1][1] != (text in BACK):
                    return "comes back without its return address"
                b, stack = stack[-1][0], stack[:-1]
            else:
                return b, stack
    count = 0
    for n, (a0, a1), (b0, _) in names:
        safe, seen, todo, been = A.saved(a0, a1), set(), [(a0, b0, ())], set()
        while todo:                               # every pair of places the two reach together, from the function's start
            a, b, stack = todo.pop()
            loop = set()
            while a in A.ins and a not in A.block and A.ins[a][1].startswith("goto ") and a not in loop and (
                    A.target(a) is not None and a0 <= A.target(a) < a1):
                loop.add(a)
                a = A.target(a)
            been |= loop
            if a not in A.ins or not a0 <= a < a1:
                bad.append((n, "no instruction", hex(a)))
                break
            (ra, ta), x = A.ins[a], A.target(a)
            goes = re.match(r"^(call|goto) ", ta) and x is not None and a not in A.block and not a0 < x < a1 and A.func(x)
            if goes and goes[1]:
                bad.append((n, "goes into the middle of another", hex(a), ta))
                break
            at = own(b, stack, a, safe.get(a, False), goes[0] if goes and x != a else None)
            if type(at) is str:
                bad.append((n, at, hex(a), ta, hex(b)))
                break
            b, stack = at
            if (a, b, stack) in seen:
                continue
            seen.add((a, b, stack))
            been.add(a)
            if len(seen) > 20 * (a1 - a0):
                bad.append((n, "never ends"))
                break
            if a in loop:                         # (A goes round on itself for good: so must B)
                if B.target(b) != b or not B.ins[b][1].startswith("goto "):
                    bad.append((n, "another end", hex(a), ta, hex(b)))
                    break
                continue
            if goes and x != a and begins.get(b) in (goes[0], "w15_" + goes[0]):
                if ta.startswith("goto"):         # (there, by whichever way)
                    if stack:
                        bad.append((n, "leaves from a body it called", hex(a), ta, hex(b)))
                        break
                else:                             # (a body's last call: a goto, it returns for it)
                    if not stack or stack[-1][1]:
                        bad.append((n, "a call that doesn't come back", hex(a), ta, hex(b)))
                        break
                    if a + len(ra) < a1:
                        todo.append((a + len(ra), stack[-1][0], stack[:-1]))
                continue
            rb, tb = B.ins[b]
            y = B.target(b)
            sa, sb = ANN.sub("", ta), ANN.sub("", tb)
            if (a in A.block) != (b in B.block):
                bad.append((n, "in a block, and not", hex(a), ta, hex(b), tb))
                break
            whole = r15 is not None and len(ra) == 6 and re.match(r"^r\d+ = -?\d+$", sa)
            h = ACCESS.match(sb)
            if whole and h and h[3] == "r15" and h[1] == sa.split()[0] and not h[2] and not h[5] and r15 + int(h[4] or 0) in numbers:
                at = r15 + int(h[4] or 0)         # (a number read from the SRAM: the same one)
                if numbers[at] != int.from_bytes(ra[2:6], "little"):
                    bad.append((n, "another number", hex(a), ta, hex(b), tb))
                    break
                given.add(a)
                needs.add(B.func(b)[0])
                todo.append((a + 6, b + len(rb), stack))
                continue
            if whole and (sa.split()[0] != sb.split()[0] or ACCESS.match(sb)):
                skips[a] = a0, a1, a, int(sa.split()[0][1:])      # (an address B does without: asked of Dead below)
                todo.append((a + 6, b, stack))
                continue
            if x is not None:
                ka, kb = (HEX.sub(lambda m: str(int(m.group(1), 16)), NUM.sub(r"\1", z)) for z in (sa, sb))
                if ka != kb or len(ra) == len(rb) and x - a == y - b and ra != rb:
                    bad.append((n, "another instruction", hex(a), ta, hex(b), tb))
                    break
                if a0 < x < a1:
                    jumps.append((n, x, y))
                    todo.append((x, y, stack))
                elif A.func(x) is None or A.func(x) != B.func(y) and B.func(y) != ("w15_" + A.func(x)[0], A.func(x)[1]):
                    bad.append((n, "another target", hex(a), ta, tb))
            elif len(ra) == 6 and re.match(r"^r\d+ = -?\d+", sa) and ra[:2] == rb[:2]:
                p, q = (int.from_bytes(r[2:6], "little") for r in (ra, rb))
                if p != q:
                    addrs.append((n, a, p, q))
            elif ra != rb:
                g, h = ACCESS.match(sa), ACCESS.match(sb)
                if r15 is not None and g and h and h[3] == "r15" and (g[1], g[2], g[5]) == (h[1], h[2], h[5]) and g[5] != " = " + g[3] and a not in A.block:
                    loads[a0, int(g[3][1:])].add((a1, a, r15 + int(h[4] or 0) - int(g[4] or 0)))
                    needs.add(B.func(b)[0])
                else:
                    m = FROM15.match(sb) if whole else None
                    if not m or not sa.startswith(m[1] + " = ") or int.from_bytes(ra[2:6], "little") != r15 + int(m[2] or "0", 0):
                        bad.append((n, "other bytes", hex(a), ta, hex(b), tb))
                        break
                    short.add(a)
                    needs.add(B.func(b)[0])
            na, nb = a + len(ra), b + len(rb)
            if re.match(r"^tb[bh] \[", ta):       # its table
                ea, eb = na, nb
                while na in A.ins and re.search(r"< \d+ : 0x", A.ins[na][1]):
                    va, vb = (int.from_bytes(i[0], "little") for i in (A.ins[na], B.ins[nb]))
                    if va or vb:
                        jumps.append((n, ea + 2 * va, eb + 2 * vb))
                        todo.append((ea + 2 * va, eb + 2 * vb, stack))
                    been.add(na)
                    na, nb = na + len(A.ins[na][0]), nb + len(B.ins[nb][0])
            elif a in A.block or not ended.match(ta):
                if na < a1:
                    todo.append((na, nb, stack))
                elif not ta.startswith("call "):  # (what never comes back)
                    bad.append((n, "goes on past its end", hex(a), ta))
        else:
            count += len(been)
            miss = [a for a in range(a0, a1, 2) if a in A.ins and a not in been]
            if miss:
                never.append((n, len(miss), hex(miss[0])))

    def same(p, q):
        if p == q and not flash(p):
            return True
        if A.func(p) or B.func(q):
            return A.func(p) == B.func(q)
        if A.at.get(p, set()) & B.at.get(q, set()):
            return True
        if not (flash(p) and flash(q)):
            return False
        if A.obj(p) or B.obj(q):
            return A.obj(p) == B.obj(q)
        s, t = (e.text[v - TEXT:e.text.find(b"\0", v - TEXT)] for e, v in ((A, p), (B, q)))
        return s == t                             # (a string without a name: its letters)
    for n, a, p, q in addrs:
        if not same(p, q):
            bad.append((n, "another address", hex(a), hex(p), hex(q)))
    words = objects = 0
    left = collections.defaultdict(list)
    for a, z, n in B.objs:
        if flash(a):
            left[n].append((a, z))
    for a, z, n in A.objs:
        if not flash(a):
            continue
        objects += 1
        if not left[n] or left[n][0][1] != z:
            bad.append((n, "read-only data missing"))
            continue
        b = left[n].pop(0)[0]
        da, db = A.text[a - TEXT:a - TEXT + z], B.text[b - TEXT:b - TEXT + z]
        if da == db:
            continue
        if a % 4 or b % 4 or z % 4:
            bad.append((n, "read-only data changed"))
            continue
        for i in range(0, z, 4):
            if da[i:i + 4] != db[i:i + 4]:
                words += 1
                if not same(*(int.from_bytes(d[i:i + 4], "little") for d in (da, db))):
                    bad.append((n, "read-only data changed", i))
                    break
    if len(A.data) != len(B.data):
        bad.append((".data", "of another size"))
    for i in range(0, min(len(A.data), len(B.data)), 4):
        p, q = (int.from_bytes(d[i:i + 4], "little") for d in (A.data, B.data))
        if p != q and not same(p, q):
            bad.append((".data", "changed", hex(i)))
    ram, ram2 = ([o for o in e.objs if not flash(o[0]) and not o[2].startswith(".L")] for e in (A, B))   # (.L: a name only where something asks it)
    if ram != ram2:
        bad.append(("RAM", "laid out otherwise"))
    for (lo, r), which in loads.items():
        for hi, a, at in which:
            if dead.holds(lo, hi, a, r) != at:
                bad.append((A.func(a)[0], "a load from r15 of something else", hex(a), A.ins[a][1], hex(at)))
    for lo, hi, a, r in skips.values():
        if dead.read(lo, hi, a + 6, r, {q for _, q, _ in loads[lo, r]}):
            bad.append((A.func(a)[0], "an address gone that is still read", hex(a), A.ins[a][1]))
    for lo, hi, n in A.funcs:                     # (nothing else names those numbers: nobody writes them)
        for a in range(lo, hi, 2) if numbers else ():
            v = int.from_bytes(A.ins[a][0][2:6], "little") if a in A.ins and len(A.ins[a][0]) == 6 else 0
            if v & ~3 in numbers:
                bad.append((n, "names a number of r15's", hex(a), A.ins[a][1]))
    for a, z, n in B.objs:
        if a in numbers and (z != 4 or numbers[a] != int(n[5:], 16)):
            bad.append((n, "is another number"))
    if never:
        print("never reached:", len(never), sum(x[1] for x in never), never[:12])
    if needs:
        bad += held(B, needs)
    return bad, (f"{len(names)} functions, {count} instructions the same with the {calls} calls into shared bodies followed, "
                 f"{len(jumps)} branches, {len(addrs)} addresses, {objects} read-only objects ({words} pointers), {len(ram)} in RAM, "
                 f"{len(A.data)} B of .data" + (f"; {len(short)} addresses from r15 ({r15:#x}), {len(skips)} gone into the "
                  f"{sum(map(len, loads.values()))} loads and stores that read them, {len(given)} numbers from it, held in all that leads to them" if needs else ""))


def along(B, begins, a):
    """from the middle of a function on, straight to where it leaves: the instructions run, the functions called or gone to"""
    run_, to = [], set()
    while a in B.ins and a not in run_ and (a not in begins or not run_):
        raw, text = B.ins[a]
        t = B.target(a)
        run_.append(a)
        if re.search(r"\bif.* goto |\b(call|goto) r\d|^tb", text):
            raise SystemExit(f"outline_check: a goto to {a:x}, where the code doesn't go straight on")
        if t is not None and t in begins:
            to.add(begins[t])
        if re.match(r"^rts$|^(pc|\{pc.*\}) = ", text) or text.startswith("goto ") and t in begins:
            return run_, to
        a = t if text.startswith("goto ") else a + len(raw)
    return run_, to | ({begins[a]} if a in begins else set())


def held(B, needs):
    """r15 is what the doors put there wherever it is read: every function that leads to one of `needs`, by a call, a goto or a function pointer
    (base/tools/stack_ir.py: what each may hold, from the units' IR), up to the doors, never writes it; and nothing leads there but by a door"""
    sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "base/tools"))
    import stack_ir
    held.ir = held.ir or [p.read_text(errors="replace") for p in sorted(Path(sys.argv[1]).rglob("*.opt.ll"))]
    points, said = stack_ir.targets(held.ir)
    for text in held.ir:                          # (felucca-bsp's calls of its own RAM code: fl_far hands the very function it is given)
        for m in re.finditer(r"^define [^@]*@([\w.$]+)\(.*?^\}", text, re.M | re.S):
            if m[1] in said["any_in"]:
                body = m[0]
                far = dict(re.findall(r"^\s*(%\d+) = .*call [^@]*@fl_far\(i8\* bitcast \([^@]*@([\w.$]+) to i8\*\)\)", body, re.M))
                far |= {v: far[w] for v, w in re.findall(r"^\s*(%\d+) = bitcast i8\* (%\d+) to ", body, re.M) if w in far}
                calls = [ln for ln in body.split("\n") if stack_ir.ICALL.search(ln) and "@" not in ln.split("(")[0]]
                to = [far.get(stack_ir.ICALL.search(ln)[3]) for ln in calls]
                if to and all(to):
                    points[m[1]] = set(to)

    def way(n):
        while n:
            yield n
            n = seen[n]
    begins = {a: n for a, _, n in B.funcs}
    into, uses, bad = collections.defaultdict(set), collections.defaultdict(list), []
    for lo, hi, n in B.funcs:
        a = lo
        while a < hi:
            if a not in B.ins:
                a += 1
                continue
            raw, text = B.ins[a]
            t = B.target(a)
            f = B.func(t) if t is not None else None
            if f and f[0] != n and f[1]:          # (into another's end: what is run there is this one's too)
                run_, odd = along(B, begins, t)
                for q in run_:
                    u = ANN.sub("", B.ins[q][1])
                    if FROM15.match(u) or (ACCESS.match(u) or [0] * 4)[3] == "r15":
                        needs.add(n)
                for g in odd:
                    into[g].add(n)
            elif f and f[0] != n:
                into[f[0]].add(n)
            if re.search(r"\b(call|goto) r\d+", text):
                for f in points.get(n, ()):
                    into[f].add(n)
                if n not in points and text.startswith("call") and not OURS.match(n):
                    bad.append((n, "calls by a pointer, and its IR doesn't"))
            t = ANN.sub("", text)
            if re.search(r"\br15(?!\d)", text) and not FROM15.match(t) and not ((ACCESS.match(t) or [0] * 4)[3] == "r15" and t.count("r15") == 1):
                uses[n].append(text)
            a += len(raw)
        if a == hi in begins and (not re.match(r"^goto |^rts$|^(pc|\{pc.*\}) = ", text) or a - len(raw) in B.block):
            into[begins[a]].add(n)                # (it goes on into the next)
    seen, todo = {}, [(n, None) for n in needs]
    while todo:
        n, by = todo.pop()
        if n in seen:
            continue
        seen[n] = by
        if uses[n]:
            bad.append((n, "uses r15, and leads to what counts on it", uses[n][0], "by", *way(n)))
        come = into[n]
        if not come:
            bad.append((n, "counts on r15, and nothing seen leads to it", *way(n)))
        todo += [(c, n) for c in come if not DOOR.match(c)]
    return bad


held.ir = None


def main():
    out = Path(sys.argv[1])
    elf = out / f"{sys.argv[2] if len(sys.argv) > 2 else 'loaf-breaker'}.elf"
    asm = out / "outline" / "unity.outlined.s"
    if not asm.exists() or asm.stat().st_mtime < (out / "unity.ll").stat().st_mtime:
        print("  ok    outline_check: nothing shared in this build")   # (OUTLINE=0 or 2, or another ir_pass)
        return 0
    whole = Image(elf)
    bad, say = compare(Image(plain_image(out)), whole)
    names = json.loads((out / "outline" / "doors.json").read_text())
    odd, n = door_pass.check(whole, names, TEXT)
    bad, say = bad + odd, say + f"; {len(names)} doors, their {n} places as the C code has them"
    odd, n = tab_pass.check(whole, json.loads((out / "outline" / "tabs.json").read_text()), TEXT)
    bad, say = bad + odd, say + f"; {n} tables decoded from it, the same"
    if bad:
        print(f"outline_check: {len(bad)} differences between the code and its shared form:")
        for b in bad[:20]:
            print("  ", *b)
        return 1
    print("  ok    outline_check: " + say)
    return 0


if __name__ == "__main__":
    sys.exit(main())
