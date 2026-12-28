#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The screens' texts coded in the FM-1's image, whatever the source writes (28 Dec 2026: 12,200 B less in the CUSTOM BLACK, with the 5.4 KB of SRAM
that its texts in .data took). outline_pass.py calls run() once each unit is optimised, before the code is made: the sources stay as they are, the
simulator, the VST and the site have the texts as they are.
- Each text that goes nowhere but to the screens' code (Texts.why_not: never to the platform, the engine, the audio's interrupt, the second core, the
  crash and update screens) is put in tx_code, a byte a sign or a pair of two such bytes (code_texts), and its address is a number under 65,536 there:
  no pointer is one. Compared, kept, handed about, it stays that number.
- Where a function begins to read letters, a call to tx_open (app/ui/tx_open.c, compiled here) lays the text out in a small ring; every other pointer
  comes back as it is. Which functions, which pointers: ir_points.py's analysis of the whole unity, not a list to keep. What can't be followed stops
  the build or leaves the text as it was, never a guess. after() sees that no text is read once others may have been laid out over it.
- A table all of whose texts are such numbers has 2 bytes each instead of 4 (Narrow), its readers with it.
Each text is read back from the coded bytes at each build. TEXTS=0 ./build.sh: without it."""
import collections
import re
import subprocess

import ir_points
import ir_read
import size_pass

RING, LONG, FIRST, LAST = 384, 120, 32, 95


def letters(t, v):
    """a constant's bytes, or None"""
    return v[1] if v and v[0] == "str" else b"\0" if v and v[0] == "zero" and t == ("a", 1, ("i", 8)) else None


# ------------------------------------------------------------------------------------------------ the coding

def free_codes():
    return [c for c in range(1, 256) if not FIRST <= c <= LAST]


def code_texts(times):
    """times: {text: how many times the code names it} -> {text: its place}, the coded bytes, the pairs (192, an unused one 0, 0). A text that ends
    another is read inside it."""
    texts = sorted(times, key=lambda t: (-len(t), t))
    ends, parts, chain = {}, {}, {}
    for t in texts:                              # t is in a longer one: that one is cut there
        k = ends.get(t)
        if k is None:
            for i in range(1, len(t)):
                ends.setdefault(t[i:], t)
    host = {t: ends[t] for t in texts if t in ends}
    # each text that isn't inside another, cut where the texts inside it begin
    cuts = collections.defaultdict(set)
    for t, h in host.items():
        while h in host:
            h = host[h]
        cuts[h].add(len(h) - len(t))
    lone = [t for t in texts if t not in host]
    used = {c for t in lone for c in t}
    odd = sorted(c for c in used if c and not FIRST <= c <= LAST)
    codes = free_codes()
    code_of = {c: codes[i] for i, c in enumerate(odd)}
    pairs = {codes[i]: (c, None) for i, c in enumerate(odd)}
    room = codes[len(odd):]
    seqs = []
    for t in lone:
        at = [0, *sorted(cuts[t]), len(t)]
        seqs.append([[code_of.get(c, c) for c in t[a:b]] for a, b in zip(at, at[1:])])
    flat = [s for q in seqs for s in q]
    ruled = []
    for new in room:
        n = collections.Counter()
        for s in flat:
            prev = None
            for a in zip(s, s[1:]):
                if a == prev:
                    prev = None
                    continue
                n[a] += 1
                prev = a
        if not n:
            break
        p, k = max(n.items(), key=lambda x: (x[1], x[0]))
        if k <= 2:
            break
        pairs[new] = p
        ruled.append(new)
        for s in flat:
            i, o = 0, []
            while i < len(s):
                if i + 1 < len(s) and s[i] == p[0] and s[i + 1] == p[1]:
                    o.append(new)
                    i += 2
                else:
                    o.append(s[i])
                    i += 1
            s[:] = o
    # with these pairs, each text again in as few bytes as can be
    said = {c: bytes([c]) for c in (0, *range(FIRST, LAST + 1))}
    for c, (a, b) in pairs.items():
        said[c] = bytes([a]) if b is None else said[a] + said[b]
    starts = collections.defaultdict(list)
    for c, x in said.items():
        starts[x[0]].append((x, c))
    coded = {}
    for t in lone:
        at, blob, inside = [0, *sorted(cuts[t]), len(t)], bytearray(), []
        for a, b in zip(at, at[1:]):
            inside.append((t[a:], len(blob)))
            best, how = [0] * (b - a + 1), [None] * (b - a)
            for i in range(b - a - 1, -1, -1):
                best[i], how[i] = min((1 + best[i + len(x)], (c, len(x))) for x, c in starts[t[a + i]] if t.startswith(x, a + i, b))
            i = 0
            while i < b - a:
                blob.append(how[i][0])
                i += how[i][1]
        coded[t] = bytes(blob), inside
    # a number under 256 takes an instruction of 2 bytes, any other 4: those the code names most, for their size, come first
    best = {0: (0, ())}
    for t, (b, inside) in coded.items():
        k = sum(times.get(x, 0) for x, _ in inside)
        if k:
            for n, (v, w) in sorted(best.items(), reverse=True):
                if n + len(b) < 256 and best.get(n + len(b), (-1,))[0] < v + k:
                    best[n + len(b)] = v + k, w + (t,)
    first = max(best.values(), key=lambda x: x[0])[1]
    blob, place = bytearray(1), {}
    for t in [*first, *(t for t in lone if t not in first)]:
        for x, a in coded[t][1]:
            place[x] = len(blob) + a
        blob += coded[t][0]
    table = [pairs.get((96 + i) & 255, (0, None)) for i in range(192)]
    table = [(0, a) if b is None else (a, b) for a, b in table]
    return place, bytes(blob), table, odd


def read_back(blob, table, n):
    """what app/ui/tx_open.c gives for the number n, and how deep it waited"""
    out, wait, deep = bytearray(), [], 0
    while True:
        if wait:
            b = wait.pop()
        else:
            b = blob[n]
            n += 1
        while b and (p := b - 96 & 255) < 192:
            b, then = table[p]
            if not b:
                b = then
                break
            wait.append(then)
            deep = max(deep, len(wait))
        out.append(b)
        if not b:
            return bytes(out), deep


# ------------------------------------------------------------------------------------------------ who reads what

NOT_FAULT = re.compile(r"^(app_render|perc_job|cpu2_\w+|\w*_irq\w*|\w*isr\w*)$")
READERS = {"text_w"}                             # the platform's own that may read a coded text (the main loop's: it draws one)
PLACE = re.compile(r"getelementptr inbounds \(\[\d+ x i8\], \[\d+ x i8\]\* (@[\w.$-]+), i(?:32|64) 0, i(?:32|64) ([^)\s,]+)\)")


def has_letters(M, t, seen=()):
    """a pointer to letters (or to bytes) among what this type holds or leads to"""
    k = t[0]
    if k == "p":
        return t[1] == ("i", 8) or has_letters(M, t[1], seen)
    if k == "a":
        return has_letters(M, t[2], seen)
    if k == "s":
        return t[1] not in seen and M.structs[t[1]][0] != "o" and has_letters(M, M.structs[t[1]], seen + (t[1],))
    return k == "t" and any(has_letters(M, x, seen) for x in t[1])


class Texts:
    def __init__(self, text, asm=(), engine=None):
        """text: the unity's IR once optimised; asm: the names the assembly uses; engine: the names other units define"""
        self.M = M = ir_read.Module(text)
        self.lines = text.split("\n")
        self.app = size_pass.app_names()
        roots = {f for f in M.fns if f[1:] in asm or size_pass.ROOTS.match(f[1:]) or f[1:] in (engine or ())}
        for f, x in M.fns.items():               # (what no other unit calls is this one's own)
            if f not in roots and " internal " not in x[1]:
                M.fns[f] = (x[0], x[1].replace("define ", "define internal ", 1), *x[2:])
        self.engine = {d for d in M.decl if not d.startswith("@llvm") and d[1:] not in asm}
        fns = {f[1:]: (x[1], [s for _, s in x[4]]) for f, x in M.fns.items()}
        # (the crash screen may stop the main loop anywhere, tx_open itself: its own texts are `early`'s, left plain, and tx_open hands those back at once)
        was, size_pass.ROOTS = size_pass.ROOTS, NOT_FAULT
        self.hot = size_pass.audio_path(self.lines, fns, self.app)
        size_pass.ROOTS = was
        self.early = size_pass.before_unpack(self.lines, fns)
        self.P = P = ir_points.Points(M, self.engine)
        P.solve()
        self.texts = {}
        for g, (i, const, t, init, link) in M.globals.items():
            b = letters(t, init)
            if const and ("private" in link or "internal" in link) and b and b[-1] == 0 and all(31 < x < 127 for x in b[:-1]) and len(b) <= LONG:
                self.texts[P.obj[g]] = b
        self.plain = {}                          # {object: why}

    def held(self, k):
        """the texts a node may be"""
        return {t[0] for t in self.P.pts[k]} & self.texts.keys() if k is not None else set()

    def leave(self, objs, why):
        for o in objs:
            self.plain.setdefault(o, why)

    def why_not(self):
        P, M = self.P, self.M
        self.leave(P.escaped & self.texts.keys(), "goes out of the unity")
        self.leave({o for o in self.texts if P.oname[o][1:] in self.early}, "read before the start is done")
        for k, s in P.narrow:
            for o, lo, hi, m, _, _ in P.pts[k]:
                for c, q in P.cells[o].items():
                    if P.meet((lo, hi, m, s), c):
                        self.leave(self.held(q), "its address read in pieces")
        for what, f, i, k in P.sinks:
            t = self.held(k)
            if not t:
                continue
            if what in ("extern", "engine", "asm", "called", "store", "part"):
                self.leave(t, f"{what} in {f}")
            elif what != "same" and (f[1:].split(".")[0] not in self.app | READERS or f[1:] in self.hot):
                self.leave(t, f"read by {f}" + (", the audio's" if f[1:] in self.hot else ", the platform's"))
        for f, x in M.fns.items():               # (the engine handed a structure with a text's address in it: it might read that)
            for i, s in x[4]:
                y = ir_read.instruction(s) if " call " in s else None
                if y and y[3][0][1][0] == "glob" and y[3][0][1][1] in self.engine:
                    for t, v in y[3][1:]:
                        k = P.value(f, v) if t[0] == "p" and has_letters(M, t[1]) else None
                        for z in P.pts[k] if k is not None else ():
                            for q in P.cells[z[0]].values():
                                self.leave(self.held(q), f"in what {y[3][0][1][1]} is handed in {f}")
        # a letter taken straight from a text named there; a text named otherwise than by its first letter's place, or a later one's
        names = {P.oname[o]: o for o in self.texts}
        for ln in self.lines:
            if "@" not in ln:
                continue
            seen = [(g, k) for g, k in PLACE.findall(ln) if g in names]
            for g, k in seen:
                if not k.isdigit():
                    self.leave([names[g]], "a letter of it: " + ln.strip()[:60])
            for g in set(re.findall(r"@[\w.$-]+", ln[1:])) & names.keys():
                if len(re.findall(re.escape(g) + r"(?![\w.$-])", ln)) != sum(x == g for x, _ in seen):
                    self.leave([names[g]], "named otherwise: " + ln.strip()[:60])
        for f, x in M.fns.items():
            for i, s in x[4]:
                if "@" in s and ("load" in s or "getelementptr" in s or "@mem" in s or "@llvm.mem" in s):
                    y = ir_read.instruction(s)
                    if y and (y[1] in ("load", "getelementptr") or y[1] == "call" and re.match(r"@(llvm\.)?mem", str(y[3][0][1][1]))):
                        for t, v in y[3]:
                            self.leave({z[0] for z in P.const(v)} & self.texts.keys(), f"named and read in {f}")

    # ---- each function that reads one
    def open(self, f):
        """{line: its new text}, [(line to put it before, the call)], the calls' list, for the function f. A text that can't be followed there: left"""
        P, M = self.P, self.M
        body = M.fns[f][4]
        ins = [(i, ir_read.instruction(s)) for i, s in body]
        D = {x[0]: (n, i, x) for n, (i, x) in enumerate(ins) if x and x[0]}
        node = lambda v: P.node.get((f, v))
        held = lambda v: self.held(node(v)) - self.plain.keys()
        roots, raw, todo = {}, set(), []

        def leads(v, to, seen):                  # does v come from `to` in this function?
            if v == to:
                return True
            if v in seen or v not in D:
                return False
            seen.add(v)
            x = D[v][2]
            return x[1] in ("getelementptr", "bitcast", "phi", "select", "ptrtoint", "inttoptr", "add", "sub") and any(
                a[1][0] == "loc" and leads(a[1][1], to, seen) for a in x[3][x[1] == "select":])

        def need(v):
            if v in raw or v in roots or not held(v):
                return
            x = D[v][2] if v in D else None
            if x is None or x[1] in ("load", "call", "extractvalue"):
                roots[v] = 1
            elif x[1] in ("getelementptr", "bitcast", "ptrtoint", "inttoptr", "add", "sub", "and"):    # (and: a length, one place less another, cut to 32 bits)
                raw.add(v)
                for t, a in x[3]:
                    todo.append(a)
            elif x[1] in ("phi", "select"):
                if x[2][0] != "p" or any(a[0] == "loc" and leads(a[1], v, set()) for t, a in x[3][x[1] == "select":]):      # (no address: a length)
                    raw.add(v)
                    todo.extend(a for t, a in x[3][x[1] == "select":])
                else:
                    roots[v] = 1
            else:
                self.leave(held(v), f"made by {x[1]} in {f}")
        reads = [(i, k) for what, g, i, k in P.sinks if g == f and what in ("load", "gep", "sum", "order", "copied") and self.held(k) - self.plain.keys()]
        at = dict(ins)
        for i, k in reads:
            x = at[i]
            for t, a in x[3]:
                if a[0] == "loc" and (x[1] != "load") | 1 and node(a[1]) == k:
                    todo.append(a)
        lines = {i for i, k in reads}
        while True:
            while todo:
                a = todo.pop()
                if a[0] == "loc":
                    need(a[1])
                else:                            # (a text by its name where its letters are read)
                    self.leave({y[0] for y in P.const(a)} & self.texts.keys(), f"named and read in {f}")
            more = False
            for i, x in ins:                     # a pointer into the letters set beside another: the same letters
                if x and x[1] == "icmp":
                    v = [a[1] for t, a in x[3] if a[0] == "loc"]
                    if any(a in raw for a in v):
                        lines.add(i)
                        for a in v:
                            if a not in raw and a not in roots and held(a):
                                todo.append(("loc", a))
                                more = True
            if not more:
                break
        if not roots and not raw:
            return {}, [], []
        lines |= {D[v][1] for v in raw}
        new, put, calls = {}, [], []
        for r in roots:
            name = "%tx." + re.sub(r"[^\w.]", "_", r[1:])
            if r in D:
                n = D[r][0] + 1
                if D[r][2][1] == "phi":
                    while ins[n][1] and ins[n][1][1] == "phi":
                        n += 1
                where = ins[n][0]
            else:                                # (an argument: the function's first instruction)
                where = next(i for i, x in ins if x or not re.match(r"^\s*(;|[\w.$-]+:)", self.lines[i]))
            put.append((where, f"  {name} = call i8* @tx_open(i8* {r})"))
            calls.append((r, where))
        for i in lines:
            s = self.lines[i]
            for r in roots:
                s = re.sub(re.escape(r) + r"(?![\w.$-])", "%tx." + re.sub(r"[^\w.]", "_", r[1:]), s)
            # (its own result is never one of them)
            if s != self.lines[i]:
                new[i] = s
        # what is read goes no further than this function and those it calls
        for i, x in ins:
            if x and x[1] in ("ret", "store"):
                for t, a in x[3][:1]:
                    if a[0] == "loc" and a[1] in raw and t[0] == "p":
                        self.leave(held(a[1]), f"a pointer into it kept in {f}")
        return new, put, calls

    def rewrite(self, decoder):
        """the unity's IR with its texts coded; decoder: ("the functions and data of app/ui/tx_open.c", as the compiler makes them for (sizes))"""
        P, M, lines = self.P, self.M, list(self.lines)
        want, was = {}, -1
        while was != len(self.plain):
            was = len(self.plain)
            for f in M.fns:
                self.open(f)
        coded = {P.oname[o]: b for o, b in self.texts.items() if o not in self.plain}
        for ln in lines:
            if "x i8]* @" in ln:
                for g, k in PLACE.findall(ln):
                    if g in coded:
                        t = coded[g][int(k):]
                        want[t] = want.get(t, 0) + (ln[0] != "@")
        place, blob, table, small = code_texts(want)
        deep = 0
        for t in want:
            got, d = read_back(blob, table, place[t])
            deep = max(deep, d)
            if got != t:
                raise SystemExit(f"text_pass: {t} comes back as {got}")
        put, n = collections.defaultdict(list), 0
        for f in M.fns:
            new, calls, _ = self.open(f)
            for i, s in new.items():
                lines[i] = s
            for i, s in calls:
                put[i].append(s)
                n += 1

        def number(m):
            return f"inttoptr (i32 {place[coded[m[1]][int(m[2]):]]} to i8*)" if m[1] in coded else m[0]
        out = []
        for i, ln in enumerate(lines):
            out += put.get(i, ())
            if "@" in ln:
                if ln[0] == "@" and ln.split(" ", 1)[0] in coded:
                    continue
                ln = PLACE.sub(number, ln)
            out.append(ln)
        code = decoder({"TX_CODE": len(blob), "TX_PAIRS": len(table), "TX_RING": RING, "TX_LONG": LONG, "TX_DEEP": deep + 1})
        hexa = lambda b: "".join(f"\\{x:02X}" for x in b)
        code = re.sub(r"^@tx_code = .*$", lambda m: f'@tx_code = internal constant [{len(blob)} x i8] c"{hexa(blob)}", align 1', code, flags=re.M)
        code = re.sub(r"^@tx_pair = .*$", lambda m: f"@tx_pair = internal constant [{len(table)} x [2 x i8]] [" +
                      ", ".join(f'[2 x i8] c"{hexa(p)}"' for p in table) + "], align 1", code, flags=re.M)
        self.said = (f"{len(want)} texts of {sum(map(len, want))} B in {len(blob)} and {2 * len(table)} of pairs, {len(self.plain)} left as they are, "
                     f"opened in {n} places")
        return "\n".join(out).rstrip("\n") + "\n" + code


def as_text(cc, flags, src, sizes, attrs):
    """tx_open.c as the IR of its functions and data, ready to be added to another unit's (attrs: the attributes' number there)"""
    r = subprocess.run([str(cc), *flags, *[f"-D{k}={v}" for k, v in sizes.items()], "-S", "-emit-llvm", str(src), "-o", "-"], capture_output=True, text=True)
    if r.returncode:
        raise SystemExit("text_pass: " + r.stderr[-600:])
    out, on = [], False
    for ln in r.stdout.split("\n"):
        if ln.startswith(("@", "%")) or ln.startswith("define"):
            on = ln.startswith("define")
            ln = re.sub(r"%struct\.anon\b", "%struct.tx_last", ln)
        elif not on:
            continue
        ln = re.sub(r", ![\w.]+ ![\d]+", "", ln)
        ln = re.sub(r"%struct\.anon\b", "%struct.tx_last", ln)
        if ln.startswith("define"):
            ln = re.sub(r"^define ", "define internal ", ln)
            ln = re.sub(r"#\d+", attrs, ln)
        else:
            ln = re.sub(r" #\d+$", "", ln)
        out.append(ln)
        on = on and ln != "}"
    return "\n".join(out) + "\n"


# The functions seen to read letters of a text again after what may have laid others out, or to give one back, and why that is well (looked at one by
# one; the ring holds RING - 2 * LONG letters more): any other stops the build.
KEPT = {
    "app_say": "its two texts, one after the other",
    "cv_text_pr": "key_tok is given the letters laid out, it lays out none",
    "text_fit": "text_ink is given the letters laid out, it lays out none",
    "rs_draw": "text_in is given one line of it, copied on the stack",
    "sk_short": "a word less its first four letters, drawn at once",
}

# The functions seen to be handed letters already laid out, not a text's address, by another, and to read them before they have others laid out: (who
# hands them, to whom). Any other stops the build.
HANDED = {("cv_text_pr", "key_tok"), ("lu_value", "text_cat"), ("kn_draw", "text_in"), ("sk_short", "text_in")}


def after(M):
    """{function: [(line, the instruction)]}: a text in hand read again after a call to what may lay others out; {function: ..}: one given back, or kept;
    {function: ..}: one handed to another function, once laid out"""
    ins = {f: [(i, s.strip(), ir_read.instruction(s)) for i, s in x[4]] for f, x in M.fns.items()}
    name = lambda y: y[3][0][1][1] if y and y[1] == "call" and y[3][0][1][0] == "glob" else None
    calls = {f: {name(y) for _, _, y in b} & M.fns.keys() for f, b in ins.items()}
    away = {f for f, b in ins.items() if any(y and y[1] == "call" and y[3][0][1][0] == "loc" for _, _, y in b)}       # (through a pointer: to anything)
    reach = {"@tx_open"} | away
    while True:
        more = {f for f, c in calls.items() if f not in reach and c & reach}
        if not more:
            break
        reach |= more
    late, out, on = {}, {}, {}
    for f, b in ins.items():
        if f == "@tx_open" or f not in reach:
            continue
        # the blocks
        blocks, cur, order = {}, None, []
        for i, s, y in b:
            m = re.match(r"^; <label>:(\d+)|^([\w.$-]+):", s)
            if m or cur is None:
                cur = "%" + (m[1] or m[2]) if m else "entry"
                blocks[cur] = []
                order.append(cur)
            blocks[cur].append((s, y, i))
        succ = {k: [x for x in re.findall(r"label (%[\w.$-]+)", " ".join(x[0] for x in v)) if x in blocks] for k, v in blocks.items()}
        for i0 in {y[0] for _, _, y in b if name(y) == "@tx_open"}:
            taint, grew = {i0}, True
            while grew:
                grew = False
                for _, s, y in b:
                    if y and y[0] and y[0] not in taint and y[1] in ("getelementptr", "bitcast", "phi", "select", "ptrtoint", "inttoptr", "add") and any(
                            v[0] == "loc" and v[1] in taint for _, v in y[3]):
                        taint.add(y[0])
                        grew = True
            uses = lambda s: any(x in taint for x in re.findall(r"%[\w.$-]+", s.split(" = ", 1)[-1]))
            for _, s, y in b:
                if y and y[1] == "call" and uses(s):
                    to = name(y) or "@(a pointer)"
                    if (to in reach or to[1] == "(") and to != "@tx_open" and (f[1:], to[1:].split(".")[0]) not in HANDED:
                        on[f] = s
                if s.startswith("ret ") and uses(s) or s.startswith("store ") and re.match(r"store (?:volatile )?\S+ (%[\w.$-]+)", s) and re.match(r"store (?:volatile )?\S+ (%[\w.$-]+)", s)[1] in taint:
                    out[f] = s
            # forward: after a call to what lays texts out, is one of the taint used?
            start = next(k for k, v in blocks.items() if any(y and y[0] == i0 for _, y, _ in v))
            seen, todo = set(), [(start, False, True)]
            while todo:
                k, gone, first = todo.pop()
                if (k, gone) in seen and not first:
                    continue
                seen.add((k, gone))
                live = not first
                for s, y, i in blocks[k]:
                    if first and not live:
                        live = bool(y and y[0] == i0)
                        continue
                    if y and y[0] == i0:         # (opened again: a new one)
                        gone = False
                        break
                    if gone and uses(s) and not s.startswith("; <label>"):
                        late.setdefault(f, {})[i] = s
                    if name(y) in reach or y and y[1] == "call" and y[3][0][1][0] == "loc":
                        gone = True
                else:
                    for t in succ[k]:
                        todo.append((t, gone, False))
    return late, out, on


def again(text):
    """the unity's IR with a text laid out again where its first letter is read once more after what may lay others out; no other such place but KEPT's"""
    lines, n = text.split("\n"), 0
    late, *_ = after(ir_read.Module(text))
    new = {}
    for f, at in late.items():
        for i, s in sorted(at.items()):
            m = re.match(r"(%\S+ = load i8, i8\* )(%tx\.[\w.]+)(,.*)$", s)
            if m and f[1:] not in KEPT:
                root = next(re.search(r"@tx_open\(i8\* (\S+)\)", ln)[1] for ln in lines[_head(lines, i):i] if ln.startswith(f"  {m[2]} = call"))
                n += 1
                new[i] = f"  {m[2]}.r{n} = call i8* @tx_open(i8* {root})\n  {m[1]}{m[2]}.r{n}{m[3]}"
    for i, s in new.items():
        lines[i] = s
    text = "\n".join(lines)
    late, out, on = after(ir_read.Module(text))
    bad = {**{f: "read after others: " + next(iter(x.values())) for f, x in late.items()}, **{f: "given back or kept: " + s for f, s in out.items()}}
    bad = {f: s for f, s in bad.items() if f[1:] not in KEPT} | {f: "handed on (HANDED): " + s for f, s in on.items()}
    if bad:
        raise SystemExit("text_pass: a text's letters held too long (tx_open.c's ring; look at each, then KEPT): " + "; ".join(f"{f}: {s[:90]}" for f, s in bad.items()))
    return text, n


def _head(lines, i):
    """the line of the function i is in"""
    while not lines[i].startswith("define "):
        i -= 1
    return i


# ------------------------------------------------------------------------------------------------ the tables of texts

LEAF = ("p", ("i", 8))


class Narrow:
    def __init__(self, text, P=None):
        self.P, self.as32 = P, set()
        self.M = M = ir_read.Module(text)
        self.lines = text.split("\n")
        self.up, self.bad, self._has = {}, {}, {}
        self.names, self.new_types = {}, []
        self.tables = {}
        for g, (i, const, t, init, link) in M.globals.items():
            if const and ("internal" in link or "private" in link) and init and self.has(t) and all(self.numbers(t, init)):
                self.tables[g] = i
                if P and P.obj[g] in P.escaped:
                    self.no(("g", g), "goes out of the unity")
            elif self.has(t):
                self.no(("g", g), "not a table of coded texts alone")
        self.walk()

    # ---- types
    def has(self, t):
        """a text's address among what this type lays out"""
        r = self._has.get(t)
        if r is None:
            k = t[0]
            r = t == LEAF or k == "a" and self.has(t[2]) or k == "t" and any(self.has(x) for x in t[1]) or k == "s" and self.M.structs[t[1]][0] != "o" and self.has(self.M.structs[t[1]])
            self._has[t] = r
        return r

    def to(self, t):
        return t[0] == "p" and self.has(t[1])

    def small(self, t):
        """the type with numbers of 16 bits for the texts"""
        if not self.has(t):
            return t
        if t == LEAF:
            return ("i", 16)
        if t[0] == "a":
            return ("a", t[1], self.small(t[2]))
        if t[0] == "t":
            return ("t", tuple(self.small(x) for x in t[1]), t[2])
        n = self.names.get(t[1])
        if n is None:
            n = self.names[t[1]] = t[1] + ".n16"
            self.M.structs[n] = self.small(self.M.structs[t[1]])
            self.new_types.append(f"{n} = type {self.show(self.M.structs[n])}")
        return ("s", n)

    def show(self, t):
        k = t[0]
        if k == "i":
            return f"i{t[1]}"
        if k == "f":
            return {32: "float", 64: "double", 80: "x86_fp80", 128: "fp128"}[t[1]]
        if k == "p":
            return self.show(t[1]) + "*"
        if k == "a":
            return f"[{t[1]} x {self.show(t[2])}]"
        if k == "s":
            return t[1]
        if k == "t":
            s = "{ " + ", ".join(map(self.show, t[1])) + " }"
            return f"<{s}>" if t[2] else s
        if k == "fn":
            return self.show(t[1]) + " (" + ", ".join([*map(self.show, t[2]), *["..."] * t[3]]) + ")"
        if k == "v":
            return "void"
        raise SyntaxError(f"type {t}")

    # ---- constants
    def numbers(self, t, v):
        """for each text's place in the constant: may it be a number?"""
        if not self.has(t):
            return
        if t == LEAF:
            yield v[0] in ("null", "undef") or v[0] == "ce" and v[1] == "cast" and v[2] == "inttoptr" and v[4][0] == "int" and 0 < v[4][1] < 65536
        elif v[0] in ("zero", "undef"):
            yield True
        elif v[0] == "agg":
            for vt, vv in v[1]:
                yield from self.numbers(vt, vv)
        else:
            yield False

    named_too = None

    def constant(self, t, v, narrow=True):
        """a constant written, its texts as numbers"""
        k = v[0]
        if self.named_too and self.named_too(t, v):
            return self.named_too(t, v)
        if t == LEAF and narrow:
            return "0" if k in ("null", "undef") else str(v[4][1])
        if k == "agg":
            u = t
            while u[0] == "s":
                u = self.M.structs[u[1]]
            s = ", ".join(f"{self.show(self.small(vt) if narrow else vt)} {self.constant(vt, vv, narrow)}" for vt, vv in v[1])
            return "[" + s + "]" if u[0] == "a" else "<{ " + s + " }>" if u[2] else "{ " + s + " }"
        if k == "str":
            return 'c"' + "".join(f"\\\\{x:02X}"[1:] for x in v[1]) + '"'
        if k == "int":
            return ("true" if v[1] else "false") if t == ("i", 1) else str(v[1])
        if k in ("null", "undef"):
            return k
        if k == "zero":
            return "zeroinitializer"
        if k in ("fp", "glob", "loc"):
            return v[1]
        if k == "ce" and v[1] == "gep":
            return f"getelementptr inbounds ({self.show(v[2])}, " + ", ".join(f"{self.show(x)} {self.constant(x, y, False)}" for x, y in v[3]) + ")"
        if k == "ce" and v[1] == "cast":
            return f"{v[2]} ({self.show(v[3])} {self.constant(v[3], v[4], False)} to {self.show(v[5])})"
        raise SyntaxError(f"constant {v}")

    # ---- what goes with what
    def find(self, k):
        while k in self.up:
            k = self.up[k]
        return k

    def one(self, a, b):
        if a is None or b is None:
            return
        a, b = self.find(a), self.find(b)
        if a != b:
            self.up[a] = b
            if a in self.bad:
                self.bad.setdefault(b, self.bad[a])

    def no(self, k, why):
        if k is not None:
            self.bad.setdefault(self.find(k), why)

    def node(self, f, t, v):
        """what a pointer to texts is one with"""
        if v[0] == "loc" and (f, v[1]) in self.as32:
            return "v", f, v[1]
        if not self.to(t):
            return None
        k = v[0]
        if k == "loc":
            return "v", f, v[1]
        if k == "glob":
            return "g", v[1]
        if k in ("null", "undef"):
            return None
        if k == "ce" and v[1] == "gep":
            return self.node(f, *v[3][0])
        if k == "ce" and v[1] == "cast" and v[2] == "bitcast":
            self.no(self.node(f, v[3], v[4]), "seen as another type")
        return "x", f, id(v)

    def inside(self, f, t, v):
        """constants within a constant that lose a table's type"""
        if v[0] == "ce":
            for x in v[3] if v[1] == "gep" else [(v[3], v[4])] if v[1] == "cast" else [(v[3], v[4]), (v[3], v[5])] if v[1] == "bin" else []:
                if v[1] != "gep" or x is not v[3][0]:
                    self.no(self.node(f, *x), "in a constant")
                self.inside(f, *x)

    def named(self, g, t, v):
        """the tables a constant names: read by a pointer taken back from it (taken_back)"""
        if v[0] == "agg":
            for x in v[1]:
                self.named(g, *x)
        elif v[0] in ("glob", "ce") and (not self.to(t) or self.P is None or self.node(g, t, v) is None or self.node(g, t, v)[0] != "g"):
            for x in set(re.findall(r"@[\w.$-]+", str(v))):
                self.no(("g", x), f"named in {g}")

    def taken_back(self, f, r, me):
        """a pointer to texts that comes from the memory: one with all it may be"""
        k = self.P and self.P.node.get((f, r))
        if k is None:
            return self.no(me, f"kept somewhere, taken back in {f}")
        for tg in self.P.pts[k]:
            g = self.P.oname[tg[0]]
            if g in self.tables:
                self.one(me, ("g", g))
            else:
                self.no(me, f"{g}, perhaps, taken back in {f}")

    def walk(self):
        M = self.M
        for g, (i, const, t, init, link) in M.globals.items():
            if init:
                self.named(g, t, init)
        taken, placed = set(), set()
        for f, (i0, ln, ret, args, body, va) in M.fns.items():
            for j, (t, name) in enumerate(args):
                if self.to(t):
                    self.one(("v", f, name or f"%{j}"), ("a", f, j))
        for f, (i0, ln, ret, args, body, va) in M.fns.items():
            for i, s in body:
                x = ir_read.instruction(s)
                if x is None:
                    continue
                r, op, ty, a, more = x
                me = ("v", f, r)
                for t, v in a:
                    self.inside(f, t, v)
                if op == "bitcast" and self.to(ty) and ty[1] == LEAF and more == ("p", ("i", 32)):
                    self.as32.add((f, r))        # (a text's address moved about as a number of 32 bits)
                    self.one(self.node(f, *a[0]), me)
                    continue
                ns = [self.node(f, t, v) for t, v in a]
                if op != "load":
                    for (t, v), k in zip(a, ns):
                        if v[0] == "loc" and (f, v[1]) in self.as32:
                            self.no(k, f"{op} of it as a number in {f}")
                if op == "getelementptr":
                    if ns[0]:
                        self.one(ns[0], me)      # (a pointer to one of its numbers: never looked at again)
                elif op == "load":
                    if self.to(ty):
                        self.taken_back(f, r, me)
                    if ns[0] and ty not in (LEAF, ("i", 32)):
                        self.no(ns[0], f"read whole in {f}")
                elif op == "store":
                    if ns[0] and self.P is None:
                        self.no(ns[0], f"kept somewhere in {f}")
                    self.no(ns[1], f"written in {f}")
                elif op in ("phi", "select"):
                    if self.to(ty) or self.to(a[-1][0]):
                        for n in ns:
                            self.one(me, n)
                elif op == "bitcast" and self.to(more) and (f, a[0][1][1]) in placed:
                    self.taken_back(f, r, me)
                elif op == "icmp":
                    pass
                elif op == "ret":
                    if a:
                        self.one(ns[0], ("r", f))
                elif op == "call":
                    c = a[0][1]
                    if c == ("glob", "@pg_place"):   # (ui/page.c: a door's place, seen as its type by the next line)
                        placed.add((f, r))
                        continue
                    if c[0] == "glob" and c[1] in M.fns:
                        for j, n in enumerate(ns[1:]):
                            self.one(n, ("a", c[1], j))
                        if r and self.to(ty if ty[0] != "fn" else ty[1]):
                            self.one(me, ("r", c[1]))
                    else:
                        for n in ns[1:]:
                            self.no(n, f"handed out in {f}")
                        self.no(me, "from elsewhere")
                    for t, v in a[1:]:
                        if v[0] == "glob" and v[1] in M.fns:
                            taken.add(v[1])
                else:
                    for n in ns:
                        self.no(n, f"{op} in {f}")
                    self.no(me, f"{op} in {f}")
                if op != "call":
                    taken |= {y for y in re.findall(r"@[\w.$-]+", s) if y in M.fns}
        for g, (i, *_) in M.globals.items():
            taken |= {y for y in re.findall(r"@[\w.$-]+", self.lines[i]) if y in M.fns}
        for f, x in M.fns.items():
            if f in taken or " internal " not in x[1]:
                for j in range(len(x[3])):
                    self.no(("a", f, j), f"{f} may be called by its address")
                self.no(("r", f), f"{f} may be called by its address")
        self.good = {g for g in self.tables if self.find(("g", g)) not in self.bad}
        self.classes = {self.find(("g", g)) for g in self.good}

    def ours(self, f, t, v):
        n = self.node(f, t, v)
        return n is not None and self.find(n) in self.classes

    def rewrite(self):
        M, lines, n, saved = self.M, self.lines, 0, 0
        self.named_too = lambda t, v: value(None, t, v) if self.to(t) and v[0] in ("glob", "ce") and self.node(None, t, v) and self.node(None, t, v)[1] in self.good else None

        def value(f, t, v):
            """an operand of the old type, whatever it names now"""
            if v[0] == "glob" and v[1] in self.good:
                g = M.globals[v[1]][2]
                return f"bitcast ({self.show(self.small(g))}* {v[1]} to {self.show(g)}*)"
            if v[0] == "ce" and v[1] == "gep" and v[3][0][1][0] == "glob" and v[3][0][1][1] in self.good:
                s, g = v[2], v[3][0][1][1]
                e = s
                for _, k in v[3][2:]:
                    while e[0] == "s":
                        e = M.structs[e[1]]
                    e = e[1][k[1]] if e[0] == "t" else e[2]
                return (f"bitcast ({self.show(self.small(e))}* getelementptr inbounds ({self.show(self.small(s))}, {self.show(self.small(s))}* {g}, " +
                        ", ".join(f"{self.show(x)} {y[1]}" for x, y in v[3][1:]) + f") to {self.show(t)})")
            raise SystemExit(f"text_pass: a table's place written otherwise: {v}")

        def whole(i, t, init, narrow):
            """a constant's line written again"""
            tail = re.search(r'((?:, section "[^"]*")?)(?:, align (\d+))?$', lines[i])
            head = re.match(r"^.*?\b(?:global|constant) ", lines[i])[0]
            u = self.small(t) if narrow else t
            return f"{head}{self.show(u)} {self.constant(t, init, narrow)}{tail[1]}, align {M.align(u) if narrow else tail[2] or 4}"

        spot = re.compile(r"@(?:" + "|".join(sorted((re.escape(g[1:]) for g in self.good), key=lambda x: -len(x))) + r")(?![\w.$-])") if self.good else re.compile(r"(?!)")

        for g, (i, const, t, init, link) in M.globals.items():
            if g in self.good:
                lines[i] = whole(i, t, init, True)
                saved += M.size(t) - M.size(self.small(t))
            elif init and spot.search(lines[i][len(g):]):
                lines[i] = whole(i, t, init, False)

        def operands(f, s, x):
            """the line with each operand that names a narrowed table written anew"""
            for t, v in x[3]:
                while v[0] == "ce" and v[1] == "cast" and v[4][0] in ("ce", "glob"):
                    t, v = v[3], v[4]
                if v[0] == "glob" and v[1] in self.good:
                    s = re.sub(r"(?<=[*\[] )" + re.escape(v[1]) + r"(?![\w.$-]| to )", lambda m: value(f, t, v), s, count=1)
                elif v[0] == "ce" and spot.search(str(v)):
                    k = s.find("getelementptr inbounds (")
                    while k >= 0:
                        j, d = s.index("(", k), 0
                        while True:
                            d += (s[j] == "(") - (s[j] == ")")
                            j += 1
                            if not d:
                                break
                        got = ir_read.pvalue(ir_read.P(ir_read.lex(s[k:j])))
                        if got == v:
                            break
                        k = s.find("getelementptr inbounds (", k + 5)
                    if k < 0:
                        raise SystemExit(f"text_pass: {f}: not found again: {s}")
                    s = s[:k] + value(f, t, v) + s[j:]
            return s
        for f, (i0, ln, ret, args, body, va) in M.fns.items():
            for i, s in body:
                if "getelementptr" not in s and " = load i" not in s and not spot.search(s):
                    continue
                x = ir_read.instruction(s)
                if x is None:
                    continue
                r, op, ty, a, more = x
                mine = a and self.ours(f, *a[0])
                if spot.search(s):
                    s = operands(f, s, x)
                if mine and op == "getelementptr":
                    e = ty
                    for _, k in a[2:]:
                        while e[0] == "s":
                            e = M.structs[e[1]]
                        e = e[1][k[1]] if e[0] == "t" else e[2]
                    m = re.match(r"(\s*)\S+ = getelementptr (inbounds )?", s)
                    old, new = self.show(ty), self.show(self.small(ty))
                    rest = s[m.end():]
                    assert rest.startswith(f"{old}, {old}* "), rest
                    rest = rest[len(old) * 2 + 4:]
                    j, d = 0, 0                  # (the base's end: the first comma outside brackets)
                    while d or rest[j] != ",":
                        d += (rest[j] in "([{") - (rest[j] in ")]}")
                        j += 1
                    base, idx = rest[:j], rest[j:]
                    n += 1
                    out = [f"  %nt.{n} = bitcast {old}* {base} to {new}*"]
                    if self.has(e):
                        out += [f"  %nt.{n}.p = getelementptr {m[2] or ''}{new}, {new}* %nt.{n}{idx}",
                                f"  {r} = bitcast {self.show(self.small(e))}* %nt.{n}.p to {self.show(e)}*"]
                    else:
                        out += [f"  {r} = getelementptr {m[2] or ''}{new}, {new}* %nt.{n}{idx}"]
                    s = "\n".join(out)
                elif mine and op == "load":
                    n += 1
                    m = re.match(r"\s*\S+ = load (?:i8\*, i8\*|i32, i32)\* (.*?), align \d+", s)
                    if ty == ("i", 32):
                        lines[i] = (f"  %nt.{n} = bitcast i32* {m[1]} to i16*\n  %nt.{n}.h = load i16, i16* %nt.{n}, align 2\n"
                                    f"  {r} = zext i16 %nt.{n}.h to i32")
                        continue
                    s = (f"  %nt.{n} = bitcast i8** {m[1]} to i16*\n  %nt.{n}.h = load i16, i16* %nt.{n}, align 2\n"
                         f"  %nt.{n}.w = zext i16 %nt.{n}.h to i32\n  {r} = inttoptr i32 %nt.{n}.w to i8*")
                lines[i] = s
        at = next(i for i, ln in enumerate(lines) if ln.startswith("%"))
        lines[at] = "\n".join([*self.new_types, lines[at]])
        self.said = f"{len(self.good)} tables of texts with 2 bytes each instead of 4, {saved} B less; {len(self.tables) - len(self.good)} left"
        return "\n".join(lines)


# ------------------------------------------------------------------------------------------------ the whole

TABLE = re.compile(r"^(@[\w.$-]+) = (?:local_unnamed_addr )?(?:unnamed_addr )?constant (.*i8\*\].*), align (\d+)$", re.M)
CHARS = re.compile(r'^(@[\w.$-]+) = (?:private|internal) (?:unnamed_addr )?constant (\[\d+ x i8\]) (?:c"([^"]*)"|zeroinitializer)', re.M)


def bring_in(irs):
    """a table of texts that another unit makes and only the unity reads (the engine's OVL_NAME) goes to the unity"""
    unity, there = irs["unity"], set()
    for m in re.finditer(r"^(@[\w.$-]+) = external (?:local_unnamed_addr )?(?:unnamed_addr )?constant (.*\bi8\*\]+), align \d+$", unity, re.M):
        for u, ir in irs.items():
            d = u != "unity" and next((x for x in TABLE.finditer(ir) if x[1] == m[1]), None)
            if d and len(re.findall(re.escape(m[1]) + r"(?![\w.$-])", ir)) == 1:
                own, more = d[2], []
                for t in CHARS.finditer(ir):
                    name = f"@{u}.{t[1][1:]}"
                    now = re.sub(re.escape(t[1]) + r"(?![\w.$-])", name, own)
                    if now != own and name not in there:
                        there.add(name)
                        more.append(name + ir[t.end(1):ir.index("\n", t.end())])
                    own = now
                irs[u] = ir[:d.start()] + f"{d[1]} = external constant {m[2]}, align {d[3]}" + ir[d.end():]
                unity = unity.replace(m[0], "\n".join([*more, f"{d[1]} = internal constant {own}, align {d[3]}"]), 1)
    irs["unity"] = unity


def apart(text, app, hot, early):
    """a text the platform's functions name, or one a function takes letters from by its name, has two lives: as it is for those, coded for the
    others (its other name: .asis; the linker keeps one of the same)"""
    lines, f, mine, more = text.split("\n"), None, False, {}
    defs = {m[1]: m for m in CHARS.finditer(text) if re.fullmatch(r"(?:[ -!#-\[\]-~]|\\2[0-9A-F]|\\5C)*\\00", m[3] or "") or m[2] == "[1 x i8]" and not m[3]}
    for i, ln in enumerate(lines):
        if ln.startswith("define "):
            f = re.search(r"@([\w.$-]+)\(", ln)[1]
            mine = f.split(".")[0] in app | READERS and f not in hot and f not in early
        elif f and "x i8]* @" in ln:
            if mine and not re.match(r"\s*(\S+ = (load|getelementptr)\b|.*\bcall [^@]*@(llvm\.)?mem\w+)", ln):
                continue

            def other(m):
                if m[1] not in defs:
                    return m[0]
                more[m[1]] = 1
                return "x i8]* " + m[1] + ".asis"
            lines[i] = re.sub(r"x i8\]\* (@[\w.$-]+)", other, ln)
    at = next(i for i, ln in enumerate(lines) if ln.startswith("@"))
    lines[at:at] = [g + ".asis" + defs[g][0][len(g):].replace("internal", "private", 1).replace("private constant", "private unnamed_addr constant") + ", align 1"
                    for g in more]
    return "\n".join(lines)


def seen_to(text, engine_defs, asm):
    """the coded texts' numbers followed through the unity once all is written: none reaches a read, a sum or another unit but through tx_open"""
    i = text.index("\ndefine internal i8* @tx_open(")
    text = text[:i] + "\ndeclare i8* @tx_open(i8*)" + text[text.index("\n}\n", i) + 2:]
    M, P = points(text, engine_defs, asm, number=True)
    lines = text.split("\n")
    bad = [f"{what} in {f}: {lines[i].strip()[:90]}" for what, f, i, k in P.sinks
           if what != "same" and "@tx_open(" not in lines[i] and any(t[0] == P.number for t in P.pts[k])]
    if bad or P.number in P.escaped:
        raise SystemExit("text_pass: a coded text's number read as a pointer: " + "; ".join(bad[:9]))


def points(text, engine_defs, asm, number=False):
    """the unity read, what no other unit calls taken for its own; and what its pointers may be"""
    M = ir_read.Module(text)
    for f, x in M.fns.items():
        if f[1:] not in asm and not size_pass.ROOTS.match(f[1:]) and f[1:] not in engine_defs and " internal " not in x[1]:
            M.fns[f] = (x[0], x[1].replace("define ", "define internal ", 1), *x[2:])
    P = ir_points.Points(M, {d for d in M.decl if not d.startswith("@llvm") and d[1:] not in asm}, number)
    P.solve()
    return M, P


def run(irs, cc, flags, src, asm):
    """irs: {unit: its IR once optimised}, put right in place; what was done, to print"""
    bring_in(irs)
    called = {x for u, ir in irs.items() if u != "unity" for x in re.findall(r"^declare [^@]*@([\w.$-]+)\(", ir, re.M)}
    text = irs["unity"]
    T = Texts(text, asm, called)
    text = apart(text, T.app, T.hot, T.early)
    T = Texts(text, asm, called)
    T.why_not()
    at = re.search(r"^define [^\n]*@text_ink\([^\n]*(#\d+)", text, re.M)[1]
    text = T.rewrite(lambda sizes: as_text(cc, flags, src, sizes, at))
    said = [f"  ok    text_pass: {T.said}"]
    text, n = again(text)
    seen_to(text, called, asm)
    N = Narrow(text, points(text, called, asm)[1])
    if N.good:
        text = N.rewrite()
        said.append(f"  ok    text_pass: {N.said}; {n} laid out again")
    irs["unity"] = text
    for u, ir in irs.items():                    # (a name for each constant without one: fm1-base's stack count takes the bytes after a function's label for code)
        irs[u] = re.sub(r"^(@[\w.$-]+ = )private ((?:local_)?unnamed_addr constant )", r"\1internal \2", ir, flags=re.M)
    return "\n".join(said) + "\n"
