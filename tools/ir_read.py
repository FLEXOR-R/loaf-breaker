#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""LLVM 4 IR as text, read (27 Dec 2026, for tools/text_pass.py): types and their sizes, constants, a function's instructions."""
import re
import sys
import time
import collections

TOK = re.compile(r'\s*(c"(?:[^"\\]|\\.)*"|%"[^"]*"|@"[^"]*"|"[^"]*"|%[\w.$-]+|@[\w.$-]+|![\w.]*(?:\([^)]*\))?|#\d+|-?0x[0-9A-Fa-f]+|-?\d+\.\d+(?:e[+-]?\d+)?|-?\d+|[A-Za-z_][\w.]*|\.\.\.|[\[\]{}()<>,*=:|])')


def lex(s):
    return TOK.findall(s)


class P:
    """a line's tokens, read from left to right"""
    __slots__ = ("t", "i")

    def __init__(self, t, i=0):
        self.t, self.i = t, i

    def peek(self):
        return self.t[self.i] if self.i < len(self.t) else ""

    def next(self):
        x = self.t[self.i]
        self.i += 1
        return x

    def eat(self, x):
        if self.i < len(self.t) and self.t[self.i] == x:
            self.i += 1
            return True
        return False

    def want(self, x):
        y = self.next()
        if y != x:
            raise SyntaxError(f"{x!r} expected, {y!r}: {' '.join(self.t[max(0, self.i - 12):self.i + 12])}")


ATTR = {"nonnull", "nocapture", "readonly", "readnone", "writeonly", "noalias", "returned", "signext", "zeroext", "byval", "sret", "inreg", "swiftself",
        "swifterror", "nest", "inalloca", "nobuiltin", "immarg"}


def ptype(p):
    x = p.next()
    if x[0] == "i" and x[1:].isdigit():
        t = ("i", int(x[1:]))
    elif x == "float":
        t = ("f", 32)
    elif x == "double":
        t = ("f", 64)
    elif x == "x86_fp80":
        t = ("f", 80)
    elif x == "fp128":
        t = ("f", 128)
    elif x == "void":
        t = ("v",)
    elif x in ("label", "metadata", "token"):
        t = (x,)
    elif x == "opaque":
        t = ("o",)
    elif x[0] == "%":
        t = ("s", x)
    elif x == "[":
        n = int(p.next())
        p.want("x")
        e = ptype(p)
        p.want("]")
        t = ("a", n, e)
    elif x == "{":
        f = []
        while not p.eat("}"):
            f.append(ptype(p))
            p.eat(",")
        t = ("t", tuple(f), False)
    elif x == "<":
        if p.eat("{"):
            f = []
            while not p.eat("}"):
                f.append(ptype(p))
                p.eat(",")
            p.want(">")
            t = ("t", tuple(f), True)
        else:
            n = int(p.next())
            p.want("x")
            e = ptype(p)
            p.want(">")
            t = ("vec", n, e)
    else:
        raise SyntaxError(f"type {x!r}: {' '.join(p.t[max(0, p.i - 10):p.i + 10])}")
    while True:
        if p.eat("*"):
            t = ("p", t)
        elif p.peek() == "(":
            p.next()
            a, va = [], False
            while not p.eat(")"):
                if p.eat("..."):
                    va = True
                else:
                    a.append(ptype(p))
                p.eat(",")
            t = ("fn", t, tuple(a), va)
        else:
            return t


CASTS = {"bitcast", "inttoptr", "ptrtoint", "trunc", "zext", "sext", "fptrunc", "fpext", "fptoui", "fptosi", "uitofp", "sitofp", "addrspacecast"}
BINARY = {"add", "sub", "mul", "udiv", "sdiv", "urem", "srem", "shl", "lshr", "ashr", "and", "or", "xor", "fadd", "fsub", "fmul", "fdiv", "frem"}


def pvalue(p):
    """a value, its type known: ("loc", name) ("glob", name) ("int", n) ("null",) ("undef",) ("zero",) ("str", bytes) ("fp", text) ("agg", [(type, value)])
    ("ce", what, ...)"""
    x = p.next()
    c = x[0]
    if c == "%":
        return ("loc", x)
    if c == "@":
        return ("glob", x)
    if x.startswith("0x") or "." in x and (c.isdigit() or c == "-"):
        return ("fp", x)
    if c.isdigit() or c == "-":
        return ("int", int(x))
    if x == "null":
        return ("null",)
    if x == "undef":
        return ("undef",)
    if x == "true":
        return ("int", 1)
    if x == "false":
        return ("int", 0)
    if x == "zeroinitializer":
        return ("zero",)
    if x.startswith('c"'):
        return ("str", re.sub(rb"\\([0-9A-Fa-f]{2})", lambda m: bytes([int(m[1], 16)]), x[2:-1].encode("latin1")))
    if c == "[" or c == "{" or c == "<":
        end = {"[": "]", "{": "}", "<": ">"}[c]
        if c == "<" and p.eat("{"):
            end = "}"
        out = []
        while not p.eat(end):
            t = ptype(p)
            out.append((t, pvalue(p)))
            p.eat(",")
        if c == "<" and end == "}":
            p.want(">")
        return ("agg", out)
    if x == "getelementptr":
        p.eat("inbounds")
        p.want("(")
        t = ptype(p)
        p.want(",")
        a = []
        while True:
            at = ptype(p)
            a.append((at, pvalue(p)))
            if p.eat(")"):
                break
            p.want(",")
        return ("ce", "gep", t, a)
    if x in CASTS:
        p.want("(")
        t = ptype(p)
        v = pvalue(p)
        p.want("to")
        to = ptype(p)
        p.want(")")
        return ("ce", "cast", x, t, v, to)
    if x in BINARY:
        while p.peek() in ("nuw", "nsw", "exact"):
            p.next()
        p.want("(")
        t = ptype(p)
        a = pvalue(p)
        p.want(",")
        t2 = ptype(p)
        b = pvalue(p)
        p.want(")")
        return ("ce", "bin", x, t, a, b)
    if x == "select":
        p.want("(")
        ptype(p)
        c_ = pvalue(p)
        p.want(",")
        t = ptype(p)
        a = pvalue(p)
        p.want(",")
        ptype(p)
        b = pvalue(p)
        p.want(")")
        return ("ce", "select", t, c_, a, b)
    if x in ("icmp", "fcmp"):
        p.next()
        p.want("(")
        t = ptype(p)
        a = pvalue(p)
        p.want(",")
        ptype(p)
        b = pvalue(p)
        p.want(")")
        return ("ce", "cmp", t, a, b)
    if x == "asm":
        while not p.peek().startswith('"'):
            p.next()
        p.next()
        p.want(",")
        p.next()
        return ("asm",)
    raise SyntaxError(f"value {x!r}: {' '.join(p.t[max(0, p.i - 10):p.i + 10])}")


class Module:
    def __init__(self, text):
        self.lines = text.split("\n")
        m = re.search(r'^target datalayout = "([^"]*)"', text, re.M)
        self.dl = m[1]
        m = re.search(r"-p:(\d+):(\d+)", self.dl)
        self.ptr = int(m[1]) // 8 if m else 8
        m = re.search(r"-i64:(\d+)", self.dl)
        self.i64 = int(m[1]) // 8 if m else 4 if self.ptr == 4 else 8
        self.structs, self.globals, self.fns, self.decl = {}, collections.OrderedDict(), collections.OrderedDict(), {}
        self._size, self._off = {}, {}
        cur = None
        for i, ln in enumerate(self.lines):
            c = ln[:1]
            if cur is not None:
                if c == "}":
                    cur = None
                elif ln.strip():
                    cur.append((i, ln))
                continue
            if c == "%":
                n, _, rest = ln.partition(" = type ")
                if rest:
                    p = P(lex(rest))
                    self.structs[n] = ptype(p) if rest != "opaque" else ("o",)
            elif c == "@":
                self.global_(i, ln)
            elif ln.startswith("define "):
                name, ret, args, va = self.head(ln)
                cur = []
                self.fns[name] = (i, ln, ret, args, cur, va)
            elif ln.startswith("declare "):
                name, ret, args, va = self.head(ln)
                self.decl[name] = (i, ln, ret, args, va)

    def global_(self, i, ln):
        m = re.match(r'^(@[\w.$"-]+) = (.*?)\b(global|constant) ', ln)
        if not m:
            if " alias " in ln:
                raise SyntaxError("an alias: " + ln[:100])
            return
        p = P(lex(ln[m.end():]))
        t = ptype(p)
        init = None
        if p.i < len(p.t) and p.peek() != ",":
            init = pvalue(p)
        self.globals[m[1]] = (i, m[3] == "constant", t, init, m[2])

    def head(self, ln):
        t = lex(ln)
        k = next(i for i, x in enumerate(t) if x[0] == "@")
        # the return type: what is before the name, less the words
        j = 1
        words = {"internal", "private", "linkonce_odr", "weak", "weak_odr", "hidden", "dso_local", "local_unnamed_addr", "unnamed_addr", "fastcc", "coldcc", "available_externally", "common", "external",
                 "extern_weak", "linkonce", "protected", "default", "ccc"}
        while t[j] in words or t[j] in ATTR or t[j] == "align" or t[j].isdigit():
            j += 1
        p = P(t, j)
        ret = ptype(p)
        p = P(t, k + 1)
        p.want("(")
        args, va = [], False
        while not p.eat(")"):
            if p.eat("..."):
                va = True
                continue
            at = ptype(p)
            while p.peek() in ATTR or p.peek() in ("align", "dereferenceable", "dereferenceable_or_null"):
                if p.next() in ("align",):
                    p.next()
                elif p.eat("("):
                    p.next()
                    p.want(")")
            name = p.next() if p.peek()[:1] == "%" else None
            args.append((at, name))
            p.eat(",")
        return t[k], ret, args, va

    # ---- sizes
    def align(self, t):
        k = t[0]
        if k == "i":
            return {1: 1, 8: 1, 16: 2, 32: 4, 64: self.i64, 128: 16}.get(t[1], 4)
        if k == "f":
            return {32: 4, 64: 4 if self.ptr == 4 else 8, 80: 16, 128: 16}[t[1]]
        if k == "p":
            return self.ptr
        if k == "a" or k == "vec":
            return self.align(t[2]) if k == "a" else max(1, self.size(t))
        if k == "s":
            return self.align(self.structs[t[1]])
        if k == "t":
            return 1 if t[2] else max([1] + [self.align(x) for x in t[1]])
        return 1

    def size(self, t):
        r = self._size.get(t)
        if r is None:
            k = t[0]
            if k == "i":
                r = max(1, (t[1] + 7) // 8)
            elif k == "f":
                r = {32: 4, 64: 8, 80: 16, 128: 16}[t[1]]
            elif k == "p":
                r = self.ptr
            elif k == "a":
                r = t[1] * self.size(t[2])
            elif k == "vec":
                r = t[1] * self.size(t[2])
            elif k == "s":
                r = self.size(self.structs[t[1]])
            elif k == "t":
                r = self.offs(t)[-1]
            else:
                r = 0
            self._size[t] = r
        return r

    def offs(self, t):
        """a structure's fields' offsets, then its size"""
        while t[0] == "s":
            t = self.structs[t[1]]
        r = self._off.get(t)
        if r is None:
            r, at = [], 0
            for x in t[1]:
                a = 1 if t[2] else self.align(x)
                at = (at + a - 1) // a * a
                r.append(at)
                at += self.size(x)
            a = self.align(t)
            r.append((at + a - 1) // a * a)
            self._off[t] = r
        return r

    def fields(self, t):
        while t[0] == "s":
            t = self.structs[t[1]]
        return t[1]

    def path(self, t, idx):
        """a getelementptr's indices over the type t: (constant offset, how many bytes further it may go for its variable ones, None: any (a first index
        that varies: the array the pointer goes through isn't known), the type reached); idx: the values, the first one in elements of t"""
        off, more, first = 0, 0, True
        for v in idx:
            if first:
                first = False
                if v[0] == "int":
                    if v[1]:
                        off += v[1] * self.size(t)
                        more = None              # (pointer arithmetic: from where to where isn't said)
                else:
                    more = None
                continue
            u = t
            while u[0] == "s":
                u = self.structs[u[1]]
            if u[0] == "t":
                off += self.offs(u)[v[1]]
                t = u[1][v[1]]
            else:
                e = u[2]
                if v[0] == "int":
                    off += v[1] * self.size(e)
                elif more is not None:
                    more += max(0, u[1] - 1) * self.size(e) if u[1] else 1 << 20
                t = e
        return off, more, t


FLAGS = {"nuw", "nsw", "exact", "fast", "nnan", "ninf", "nsz", "arcp", "contract"}
CONV = {"fastcc", "coldcc", "ccc"}


def instruction(s):
    """one line of a function's body: (result or None, what, type, [(type, value), ..], more), or None (a label, a branch, a comment). load: [address];
    store: [value, address]; getelementptr: [base, index ..]; phi: [value ..], more the blocks; call: [callee, argument ..]; a cast: more the type reached;
    icmp: more the comparison; alloca: more its size's count"""
    s = s.strip()
    if s[0] == ";" or re.match(r'^(?:[\w.$-]+|"[^"]*"):|^i\d+ ', s) or s.startswith(("br ", "]", "unreachable", "switch", "fence")):
        return None
    t = lex(s)
    r, j = None, 0
    if len(t) > 1 and t[1] == "=":
        r, j = t[0], 2
    while t[j] in ("tail", "musttail", "notail"):
        j += 1
    op, p = t[j], P(t, j + 1)
    if op == "load":
        p.eat("volatile")
        ty = ptype(p)
        p.want(",")
        at = ptype(p)
        return r, op, ty, [(at, pvalue(p))], None
    if op == "store":
        p.eat("volatile")
        ty = ptype(p)
        v = pvalue(p)
        p.want(",")
        at = ptype(p)
        return r, op, ty, [(ty, v), (at, pvalue(p))], None
    if op == "getelementptr":
        p.eat("inbounds")
        ty = ptype(p)
        a = []
        while p.eat(","):
            if p.peek()[:1] == "!":
                break
            it = ptype(p)
            a.append((it, pvalue(p)))
        return r, op, ty, a, None
    if op == "phi":
        ty, a, b = ptype(p), [], []
        while p.peek() == "[":
            p.want("[")
            a.append((ty, pvalue(p)))
            p.want(",")
            b.append(p.next())
            p.want("]")
            p.eat(",")
        return r, op, ty, a, b
    if op == "select":
        a = []
        while True:
            ty = ptype(p)
            a.append((ty, pvalue(p)))
            if not p.eat(",") or p.peek()[:1] == "!":
                break
        return r, op, ty, a, None
    if op in CASTS:
        ty = ptype(p)
        v = pvalue(p)
        p.want("to")
        return r, op, ty, [(ty, v)], ptype(p)
    if op in BINARY:
        while p.peek() in FLAGS:
            p.next()
        ty = ptype(p)
        a = pvalue(p)
        p.want(",")
        return r, op, ty, [(ty, a), (ty, pvalue(p))], None
    if op in ("icmp", "fcmp"):
        while p.peek() in FLAGS:
            p.next()
        w = p.next()
        ty = ptype(p)
        a = pvalue(p)
        p.want(",")
        return r, op, ty, [(ty, a), (ty, pvalue(p))], w
    if op == "ret":
        ty = ptype(p)
        return r, op, ty, [] if ty == ("v",) else [(ty, pvalue(p))], None
    if op == "alloca":
        p.eat("inalloca")
        ty = ptype(p)
        n = ("int", 1)
        if p.eat(",") and p.peek() not in ("align",) and p.peek()[:1] != "!":
            ptype(p)
            n = pvalue(p)
        return r, op, ty, [], n
    if op == "call":
        while p.peek() in CONV or p.peek() in FLAGS or p.peek() in ATTR or p.peek().startswith("dereferenceable"):
            if p.next().startswith("dereferenceable"):
                p.want("(")
                p.next()
                p.want(")")
        ty = ptype(p)
        a = [(ty, pvalue(p))]
        p.want("(")
        while not p.eat(")"):
            at = ptype(p)
            while p.peek() in ATTR or p.peek() == "align" or p.peek().startswith("dereferenceable"):
                w = p.next()
                if w == "align":
                    p.next()
                elif w.startswith("deref"):
                    p.want("(")
                    p.next()
                    p.want(")")
            if at == ("metadata",):
                while p.peek() not in (",", ")"):
                    p.next()
                p.eat(",")
                continue
            a.append((at, pvalue(p)))
            p.eat(",")
        return r, op, ty, a, None
    if op in ("extractvalue", "insertvalue", "extractelement", "insertelement", "shufflevector"):
        a = []
        while True:
            if p.peek().lstrip("-").isdigit():   # (an extractvalue's place)
                p.next()
            else:
                ty = ptype(p)
                a.append((ty, pvalue(p)))
            if not p.eat(",") or p.peek()[:1] == "!":
                break
        return r, op, a[0][0], a, None
    raise SyntaxError(f"{op}? {s[:160]}")
