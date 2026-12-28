#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Where each pointer may point, over a whole LLVM IR module (27 Dec 2026, for tools/text_pass.py): Andersen's analysis (what a place may hold is all
that is ever put there, whatever the order), a structure's fields and a table's rows kept apart.
A target: (object, lo, hi, m, alo, ahi): one of the bytes lo, lo + m, .. < hi of the object (m 0: lo alone), inside the array [alo, ahi) that
pointer arithmetic stays in. A number read by its structure's name for it is no pointer (`typed`), nor is a float."""
import collections
import math
import re
import sys

from ir_read import CASTS, BINARY, instruction

NOWHERE = {"llvm.lifetime.start", "llvm.lifetime.end", "llvm.dbg.value", "llvm.dbg.declare", "llvm.assume", "llvm.bswap.i16", "llvm.bswap.i32", "llvm.bswap.i64", "llvm.returnaddress",
           "llvm.lifetime.start.p0i8", "llvm.lifetime.end.p0i8", "llvm.trap"}
FMATH = re.compile(r"^llvm\.(fabs|sqrt|floor|ceil|fma|fmuladd|exp2?|log2?|pow|sin|cos|rint|nearbyint|round|trunc|minnum|maxnum|copysign|ctlz|cttz|ctpop|umul|uadd|usub|sadd|ssub|smul)")
COPY = {"memcpy", "memmove", "__memcpy_chk", "__memmove_chk"}
SET = {"memset", "__memset_chk", "bzero"}


def gcd(a, b):
    return math.gcd(a, b)


class Points:
    def __init__(self, M, engine=(), number=False):
        """engine: the functions other units define; number: follow the numbers under 65,536 that stand for a pointer too, as one more object"""
        self.M, self.engine, self.narrow, self.number = M, engine, [], None
        self.node = {}                           # {(function, local) or a tag: a node's number}
        self.pts, self.out = [], []              # each node's targets; its edges: (to, how, more)
        self.loads, self.stores, self.icalls, self.copies = collections.defaultdict(list), collections.defaultdict(list), collections.defaultdict(list), collections.defaultdict(list)
        self.doors = collections.defaultdict(list)
        self.obj, self.oname, self.osize = {}, [], []
        self.cells = collections.defaultdict(dict)   # {object: {(lo, hi, m, size): node}}
        self.watch = collections.defaultdict(list)   # {object: [((lo, hi, m, size), node to feed, line)]}
        self.work = []
        self.moved = []
        self.sinks = []                          # (what, function, line number, node): a pointer read, handed out, reckoned with
        self.where = {}
        self.ESC = self.n(("esc",))
        self.escaped = set()
        for g, (i, const, t, init, link) in M.globals.items():
            self.object(g, M.size(t) or 1 << 20)
        for f in list(M.fns) + list(M.decl):
            if f not in self.obj:
                self.object(f, 1)
        if number:
            self.number = self.object("(a number)", 1)
        for g, (i, const, t, init, link) in M.globals.items():
            if init is not None:
                self.init(self.obj[g], 0, t, init)
        for f in M.fns:
            self.function(f)

    # ---- nodes, objects
    def n(self, key):
        k = self.node.get(key)
        if k is None:
            k = self.node[key] = len(self.pts)
            self.pts.append(set())
            self.out.append([])
        return k

    def object(self, name, size):
        k = self.obj[name] = len(self.oname)
        self.oname.append(name)
        self.osize.append(size)
        return k

    def init(self, o, at, t, v):
        k = v[0]
        if k == "agg":
            u = t
            while u[0] == "s":
                u = self.M.structs[u[1]]
            if u[0] == "t":
                off = self.M.offs(u)
                for (vt, vv), a in zip(v[1], off):
                    self.init(o, at + a, vt, vv)
            else:
                s = self.M.size(u[2])
                for j, (vt, vv) in enumerate(v[1]):
                    self.init(o, at + j * s, vt, vv)
        elif k in ("glob", "ce"):
            tg = self.const(v)
            if tg:
                self.add(self.cell(o, (at, at + 1, 0, self.M.size(t))), tg)

    # ---- the targets' sums
    def shift(self, tg, off, more, m, arr):
        """tg moved: off bytes, then 0 .. more by steps of m (None: anywhere in its array); arr: (lo, hi) of the array reached, from the new place, or None"""
        o, lo, hi, m0, alo, ahi = tg
        if more is None:
            m2 = gcd(m, m0) if m else m0
            a, b = alo, ahi
            # (from anywhere in its array: the same step)
            if m2 > 1:
                r = (lo + off - a) % m2
                lo2, hi2 = a + r, b
            else:
                lo2, hi2, m2 = a, b, 1
            if hi2 <= lo2:
                lo2, hi2, m2 = a, b, 1
            return (o, lo2, hi2, m2, alo, ahi)
        lo2, hi2 = lo + off, hi + off + more
        m2 = gcd(m0, m) if more else m0
        if arr is None:
            return (o, lo2, hi2, m2, alo, ahi)
        return (o, lo2, hi2, m2, lo2 + arr[0] if not m0 else 0, lo2 + arr[1] if not m0 else self.osize[o])

    def gep(self, t, idx):
        """(offset, more, step, array) of a getelementptr over type t"""
        M, off, more, m, arr = self.M, 0, 0, 0, None
        first = True
        whole = None
        for v in idx:
            if first:
                first = False
                if v[0] == "int" and v[1] == 0:
                    continue
                s = M.size(t)
                if v[0] == "int":
                    off += v[1] * s
                more, m = None, gcd(m, s)
                continue
            u = t
            while u[0] == "s":
                u = M.structs[u[1]]
            if u[0] == "t":
                off += M.offs(u)[v[1]]
                t = u[1][v[1]]
                whole = None
            else:
                s = M.size(u[2])
                if whole is None:
                    whole = (off, off + M.size(u) if u[1] else 1 << 20)
                if v[0] == "int":
                    off += v[1] * s
                else:
                    if more is not None:
                        more += max(0, u[1] - 1) * s if u[1] else 1 << 20
                    m = gcd(m, s)
                t = u[2]
        if whole is not None and more is not None:
            arr = (whole[0] - off, whole[1] - off)
        return off, more, m, arr

    def const(self, v):
        """a constant's targets"""
        k = v[0]
        if k == "glob":
            o = self.obj.get(v[1])
            return {(o, 0, 1, 0, 0, self.osize[o])} if o is not None else set()
        if k == "agg":
            return set().union(*[self.const(x) for _, x in v[1]]) if v[1] else set()
        if k != "ce":
            return set()
        w = v[1]
        if w == "gep":
            base = self.const(v[3][0][1])
            if not base:
                return base
            g = self.gep(v[2], [x for _, x in v[3][1:]])
            return {self.shift(x, *g) for x in base}
        if w == "cast":
            if v[2] == "inttoptr" and v[4][0] == "int" and 0 < v[4][1] < 65536 and self.number is not None:
                return {(self.number, 0, 1, 0, 0, 1)}
            return self.const(v[4])
        if w == "bin":
            return {self.anywhere(x) for x in self.const(v[4]) | self.const(v[5])}
        if w == "select":
            return self.const(v[4]) | self.const(v[5])
        return set()

    def anywhere(self, tg):
        o, lo, hi, m, alo, ahi = tg
        return (o, alo, ahi, 1, alo, ahi)

    # ---- memory
    @staticmethod
    def meet(a, b):
        """two sets of places (lo, hi, m, size): may they touch?"""
        la, ha, ma, sa = a
        lb, hb, mb, sb = b
        if la >= hb - 1 + sb or lb >= ha - 1 + sa:
            return False
        g = gcd(ma, mb)
        if not g:
            return la < lb + sb and lb < la + sa
        d = (la - lb) % g                        # a's place less b's: d + k g; wanted between -sa and sb
        return d < sb or d - g > -sa

    def cell(self, o, c):
        d = self.cells[o]
        k = d.get(c)
        if k is None:
            k = d[c] = self.n(("cell", o, c))
            for w, to, _ in self.watch[o]:
                if self.meet(w, c):
                    self.edge(k, to)
        return k

    def reader(self, o, w, to, at):
        for x in self.watch[o]:
            if x[0] == w and x[1] == to:
                return
        self.watch[o].append((w, to, at))
        for c, k in list(self.cells[o].items()):
            if self.meet(w, c):
                self.edge(k, to)

    # ---- edges
    def edge(self, a, b, how=None):
        if a == b and how is None:
            return
        e = (b, how)
        if e in self.out[a]:
            return
        self.out[a].append(e)
        if self.pts[a]:
            self.add(b, self.move(self.pts[a], how))

    def move(self, s, how):
        if how is None:
            return s
        if how == "any":
            return {self.anywhere(x) for x in s}
        return {self.shift(x, *how) for x in s}

    def add(self, k, s):
        new = s - self.pts[k]
        if new:
            self.pts[k] |= new
            if len(self.pts[k]) > 40:            # (too many places of one object: all of it)
                c = collections.Counter(x[0] for x in self.pts[k])
                for o, q in c.items():
                    if q > 24:
                        w = (o, 0, self.osize[o], 1, 0, self.osize[o])
                        if w not in self.pts[k]:
                            self.pts[k].add(w)
                            new = new | {w}
            self.work.append((k, new))

    # ---- a function
    def value(self, f, v):
        """the node a value is read from, or None"""
        if v[0] == "loc":
            return self.n((f, v[1]))
        tg = self.const(v)
        if not tg:
            return None
        key = ("const", frozenset(tg))
        new = key not in self.node
        k = self.n(key)
        if new:
            self.add(k, tg)
        return k

    def sink(self, what, f, i, k):
        if k is not None:
            self.sinks.append((what, f, i, k))

    def function(self, f):
        M = self.M
        i0, ln, ret, args, body, va = M.fns[f]
        for j, (t, name) in enumerate(args):
            self.n((f, name or f"%{j}"))
        rets = self.n(("ret", f))
        inside = "define internal" in ln
        if not inside:                           # (another unit may call it: with what went out)
            for t, name in args:
                if name:
                    self.edge(self.ESC, self.n((f, name)))
            self.edge(rets, self.ESC)
        F, S = lambda x: self.n((f, x)), self.M.size
        self.defs = {x[0]: x for x in (instruction(s) for i, s in body) if x and x[0]}
        for i, s in body:
            x = instruction(s)
            if x is None:
                continue
            r, op, ty, a, more = x
            if ty[0] == "f" and op != "store" and op != "call" and op not in CASTS or op in CASTS and "f" in (ty[0], more[0]) or op == "store" and ty[0] == "f":
                continue                         # (no pointer goes through a number with a point)
            if op == "load":
                k = self.value(f, a[0][1])
                if k is not None:
                    self.sink("load", f, i, k)
                    if ty[0] != "p" and self.typed(a[0][1]):
                        continue                 # (a number read as the number its structure or its table says it is)
                    if S(ty) >= M.ptr:
                        self.put(self.loads, k, (F(r), S(ty), i))
                    else:
                        self.narrow.append((k, S(ty)))
            elif op == "store":
                v, k = self.value(f, a[0][1]) if S(ty) >= M.ptr else None, self.value(f, a[1][1])
                if k is not None:
                    self.sink("store", f, i, k)
                    if v is not None:
                        self.put(self.stores, k, (v, S(ty), i))
            elif op == "getelementptr":
                k = self.value(f, a[0][1])
                for t, v in a[1:]:
                    if v[0] != "int":
                        self.sink("sum", f, i, self.value(f, v))
                if k is not None:
                    g = self.gep(ty, [v for _, v in a[1:]])
                    if g[0] or g[1] != 0:
                        self.sink("gep", f, i, k)
                    self.edge(k, F(r), g if g != (0, 0, 0, None) else None)
            elif op in ("phi", "select") or op in CASTS and S(more) >= M.ptr or op in ("extractvalue", "insertvalue", "extractelement", "insertelement", "shufflevector"):
                for t, v in a[1:] if op == "select" else a:
                    k = self.value(f, v)
                    if k is not None:
                        self.edge(k, F(r))
            elif op in CASTS:
                self.sink("part", f, i, self.value(f, a[0][1]))
            elif op in BINARY:
                for t, v in a:
                    k = self.value(f, v)
                    if k is not None:
                        self.sink("sum", f, i, k)
                        if S(ty) >= M.ptr:
                            self.edge(k, F(r), "any")
            elif op in ("icmp", "fcmp"):
                for t, v in a:
                    self.sink("same" if more in ("eq", "ne") else "order", f, i, self.value(f, v))
            elif op == "ret":
                for t, v in a:
                    k = self.value(f, v)
                    if k is not None:
                        self.edge(k, rets)
            elif op == "alloca":
                size = S(ty) * more[1] if more[0] == "int" else 1 << 20
                o = self.object(f"{f}:{r}", size)
                self.add(F(r), {(o, 0, 1, 0, 0, size)})
            elif op == "call":
                self.call(f, i, r, a)
            else:
                raise SyntaxError(f"{op}? {s[:160]}")

    def typed(self, v, seen=()):
        """an address found by its fields' names, down to a number: never where a pointer is"""
        if v[0] == "ce" and v[1] == "gep":
            t, a = v[2], v[3]
        elif v[0] == "loc" and v[1] in self.defs and self.defs[v[1]][1] == "getelementptr":
            t, a = self.defs[v[1]][2:4]
        elif v[0] == "loc" and v[1] in self.defs and self.defs[v[1]][1] in ("phi", "select") and v[1] not in seen:
            x = self.defs[v[1]]
            return all(self.typed(w, seen + (v[1],)) or w[0] == "loc" and w[1] in seen for _, w in x[3][x[1] == "select":])
        elif v[0] == "glob" and v[1] in self.M.globals:
            return self.leaf(self.M.globals[v[1]][2])
        else:
            return False
        return self.leaf(t) if len(a) > 1 and t[0] in "sat" else len(a) == 2 and self.typed(a[0][1], seen + (v[1],) if v[0] == "loc" else seen)

    def leaf(self, t):
        """a type with a name for each of its places"""
        return t[0] in ("s", "t", "a", "i")

    def put(self, where, a, x):
        where[a].append(x)
        if self.pts[a]:
            self.apply(where, a, x, self.pts[a])

    def call(self, f, i, r, args):
        callee, args = args[0][1], args[1:]
        asm = callee[0] == "asm"
        a = [self.value(f, v) for _, v in args]
        res = self.n((f, r)) if r else None
        if asm:
            for v in a:
                if v is not None:
                    self.sink("asm", f, i, v)
                    if res is not None:
                        self.edge(v, res)
            return
        while callee[0] == "ce" and callee[1] == "cast":
            callee = callee[4]
        if callee[0] == "glob":
            self.direct(f, i, callee[1], a, args, res)
        elif callee[0] == "loc":
            k = self.n((f, callee[1]))
            self.sink("called", f, i, k)
            self.put(self.icalls, k, (f, i, tuple(a), res))
            self.args_i = args
        elif callee[0] == "ce":
            for tg in self.const(callee):
                self.direct(f, i, self.oname[tg[0]], a, args, res)

    def direct(self, f, i, g, a, args, res):
        name = g[1:]
        if name in NOWHERE or FMATH.match(name):
            return
        if name == "pg_place":                   # (ui/page.c, where a door is stored without its empty places: its place k, known by the door's word)
            if a[0] is not None and res is not None:
                self.put(self.doors, a[0], (res, args[1][1][1] if args[1][1][0] == "int" else None))
            return
        if name.startswith("llvm.memcpy") or name.startswith("llvm.memmove") or name in COPY:
            if a[0] is not None and a[1] is not None:
                self.sink("copied", f, i, a[1])
                n = args[2][1][1] if args[2][1][0] == "int" else None
                self.put(self.copies, a[0], ("to", a[1], n, i))
                self.put(self.copies, a[1], ("from", a[0], n, i))
            elif a[1] is not None:
                self.sink("copied", f, i, a[1])
            if res is not None and a[0] is not None:
                self.edge(a[0], res)
            return
        if name.startswith("llvm.memset") or name in SET:
            if res is not None and a[0] is not None:
                self.edge(a[0], res)
            return
        if g in self.M.fns:
            i0, ln, ret, fa, body, va = self.M.fns[g]
            for j, v in enumerate(a):
                if v is None:
                    continue
                if j < len(fa):
                    self.edge(v, self.n((g, fa[j][1] or f"%{j}")))
                else:
                    self.sink("extern", f, i, v)
            if res is not None:
                self.edge(self.n(("ret", g)), res)
            return
        if g in self.engine:                     # (the engine loads no pointer to letters: read_engine)
            for v in a:
                self.sink("engine", f, i, v)
            if res is not None:
                self.edge(self.ESC, res)
            return
        for v in a:                              # (another unit's, the assembly's)
            if v is not None:
                self.sink("extern", f, i, v)
                self.edge(v, self.ESC)
        if res is not None:
            self.edge(self.ESC, res)

    # ---- the sum of it all
    def apply(self, where, a, x, new):
        if where is self.loads:
            to, size, i = x
            for o, lo, hi, m, _, _ in new:
                self.reader(o, (lo, hi, m, size), to, i)
        elif where is self.stores:
            v, size, i = x
            for o, lo, hi, m, _, _ in new:
                if not self.constant(o):
                    self.edge(v, self.cell(o, (lo, hi, m, size)))
        elif where is self.icalls:
            f, i, args, res = x
            for tg in new:
                g = self.oname[tg[0]]
                if g in self.M.fns or g in self.M.decl:
                    self.direct(f, i, g, list(args), self.args_i, res)
        elif where is self.doors:
            to, k = x
            for tg in new:
                init = self.M.globals.get(self.oname[tg[0]], (0, 0, 0, None))[3]
                if not init or init[0] != "agg" or init[1][0][1][0] != "int" or bin(init[1][0][1][1]).count("1") != len(init[1]) - 1:
                    raise SystemExit(f"ir_points: pg_place reads {self.oname[tg[0]]}, no door")
                m = init[1][0][1][1]
                for j in range(32) if k is None else (k,):
                    if m >> j & 1:
                        self.add(to, self.const(init[1][1 + bin(m & (1 << j) - 1).count("1")][1]))
        elif where is self.copies:
            side, other, n, i = x
            for s in new:
                for t in list(self.pts[other]):
                    d, q = (s, t) if side == "to" else (t, s)
                    self.copy(d, q, n)

    def copy(self, d, q, n):
        """what q's object holds goes to d's: place for place when both are known, else anywhere in the array"""
        od, ld, hd, md, ad, bd = d
        oq, lq, hq, mq, aq, bq = q
        if self.constant(od):
            return
        if not md and not mq and n is not None:
            key = ("cp", od, ld, oq, lq, n)
        elif mq and n is not None and n <= mq:   # (one of a table's rows, a piece of it: what the other pieces hold doesn't move)
            key = ("cp", od, ld if not md else (ad, bd), oq, lq, hq, mq, n)
        else:
            key = ("cp", od, ad, bd, oq, aq, bq)
        if key in self.node:
            return
        self.n(key)
        self.where[key] = 1
        if len(key) != 8:
            self.reader(oq, (lq, lq + n if n else bq, 1, 1) if len(key) == 6 else (aq, bq, 1, 1), self.n(key + ("k",)), None)
        self.moved.append((key, d, q, n))

    moved = None

    def solve(self):
        """to the fixed point"""
        self.moved = self.moved or []
        turns = 0
        while self.work or self.moved:
            while self.work:
                k, new = self.work.pop()
                for b, how in self.out[k]:
                    self.add(b, self.move(new, how))
                for w in (self.loads, self.stores, self.icalls, self.copies, self.doors):
                    for x in list(w.get(k, ())):
                        self.apply(w, k, x, new)
                if k == self.ESC:
                    for tg in new:
                        o = tg[0]
                        if o not in self.escaped:
                            self.escaped.add(o)
                            w = (0, self.osize[o], 1, 1)
                            if self.oname[o] in self.M.fns:
                                for t, name in self.M.fns[self.oname[o]][3]:
                                    if name:
                                        self.edge(self.ESC, self.n((self.oname[o], name)))
                                self.edge(self.n(("ret", self.oname[o])), self.ESC)
                            else:
                                self.reader(o, w, self.ESC, None)
                                if not self.constant(o):
                                    self.edge(self.ESC, self.cell(o, w))
                turns += 1
            # the copies: each source cell to its place
            for key, d, q, n in self.moved:
                od, ld, hd, md, ad, bd = d
                oq, lq, hq, mq, aq, bq = q
                for c, k in list(self.cells[oq].items()):
                    if len(key) == 6:
                        if c[2] == 0 and lq <= c[0] and c[0] + c[3] <= lq + n:
                            self.edge(k, self.cell(od, (ld + c[0] - lq, ld + c[0] - lq + 1, 0, c[3])))
                        elif self.meet((lq, lq + n, 1, 1), c):
                            self.edge(k, self.cell(od, (ld, ld + n, 1, 1)))
                    elif len(key) == 8:
                        if self.meet((lq, hq, math.gcd(mq, c[2]), n), c):
                            r = (c[0] - lq) % mq
                            self.edge(k, self.cell(od, (ld + r, ld + r + 1, 0, c[3]) if not md and not c[2] and r + c[3] <= n else (ld, ld + n, 1, 1) if not md else (ad, bd, 1, 1)))
                    elif self.meet((aq, bq, 1, 1), c):
                        self.edge(k, self.cell(od, (ad, bd, 1, 1)))
            if not self.work:
                break
        return turns

    def constant(self, o):
        g = self.M.globals.get(self.oname[o])
        return bool(g and g[1])
