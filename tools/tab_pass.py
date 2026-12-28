#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The tables read now and then, coded in the image (27 Dec 2026, for room): those the C code reads through TAB(table, s) (app/ui/common.c tab_at),
a byte table read whole, in the canvas, when it is needed: MAKE's ranges, MAKE's BASEs and DIRTs, PRESS PLAY's wave. The C code has them as they
are, and so does the simulator; on an FM-1 this pass, run by tools/size_pass.py on the unity unit's IR, puts in their place what encode() makes
of them, some 70 % of their bytes: the pictures' range coder (make_egg.py), each bit's probability the mean of two, by the byte s places before (its
five high bits) and by whether the place is even, adapting by 1/8.

Anything the pass doesn't know stops the build. check(), at each build (tools/outline_check.py): the linked image's bytes decoded again.
  tools/tab_pass.py             the test: tab_at() itself, out of common.c, on tables of all sorts"""
import json
import re
from pathlib import Path

CALL = re.compile(r"(?P<a>@tab_at\(i8\* )getelementptr inbounds \((?P<t>\[.*?\]), (?P=t)\* @(?P<g>[\w.$]+)(?:, i32 0)+\), i32 (?P<n>\d+), i32 (?P<s>\d+)\)")


def model(bit_of, n, s, at):
    """n bytes, bit by bit: bit_of(the probability of a 0, 1..4095, the bit's place) -> the bit; the probabilities as tab_at has them"""
    P, out = [0x8000] * (34 * 256), bytearray()
    for i in range(n):
        p, q, v = (out[i - s] >> 3 if i >= s else 0) * 256, (32 + (i & 1)) * 256, 1
        while v < 256:
            b = bit_of(P[p + v] + P[q + v] >> 5 | 1, at(i, v))
            for a in (p + v, q + v):
                P[a] += ((0 if b else 65535) - P[a]) >> 3
            v = v * 2 + b
        out.append(v & 255)
    return bytes(out)


def encode(b, s):
    low, rng, out = 0, 0xFFFFFFFF, bytearray()

    def carry():
        k = len(out) - 1
        while out[k] == 255:
            out[k] = 0
            k -= 1
        out[k] += 1

    def bit_of(p, x):
        nonlocal low, rng
        bound = (rng >> 12) * p
        if not x:
            rng = bound
        else:
            low += bound
            rng -= bound
        while rng < 1 << 24:
            if low >> 32:
                carry()
            out.append(low >> 24 & 255)
            low, rng = low << 8 & 0xFFFFFFFF, rng << 8
        return x
    model(bit_of, len(b), s, lambda i, v: (b[i] | 256) >> (8 - v.bit_length()) & 1)
    for k in range(5):                           # (the shortest end: whatever follows it in the image is read as its last bytes)
        m = (1 << 8 * (4 - k)) - 1
        x = low + m & ~m
        if x + m < low + rng:
            break
    if x >> 32:
        carry()
    return bytes(out + (x & 0xFFFFFFFF).to_bytes(4, "big")[:k])


def decode(c, n, s):
    """the n bytes back, and how many of c they took (tab_at reads up to 4 bytes past them: whatever they are)"""
    code, rng, pos = int.from_bytes((c + bytes(4))[:4], "big"), 0xFFFFFFFF, 4

    def bit_of(p, _):
        nonlocal code, rng, pos
        bound = (rng >> 12) * p
        b = int(code >= bound)
        if b:
            code -= bound
            rng -= bound
        else:
            rng = bound
        while rng < 1 << 24:
            code, rng, pos = code << 8 & 0xFFFFFFFF | (c[pos] if pos < len(c) else 0xA5), rng << 8, pos + 1
        return b
    return model(bit_of, n, s, lambda i, v: 0)


def constant(t, v):
    """an array of bytes' constant in the IR -> its bytes"""
    t, v = t.strip(), v.strip()
    if t == "i8":
        return bytes([int(v) & 255])
    m = re.match(r"^\[(\d+) x (.*)\]$", t)
    if not m:
        raise SystemExit(f"tab_pass: not bytes: {t}")
    if v == "zeroinitializer":
        n = 1
        for x in re.findall(r"\[(\d+) x ", t):
            n *= int(x)
        return bytes(n)
    if v.startswith('c"'):
        return b"".join(bytes([int(x[1:], 16)]) if len(x) == 3 else x.encode() for x in re.findall(r"\\[0-9A-F]{2}|[^\\]", v[2:-1]))
    out, k, e = b"", 0, m[2]
    v = v[1:-1]
    parts, deep, quoted, at = [], 0, False, 0
    for k, c in enumerate(v):
        if c == '"':
            quoted = not quoted
        elif not quoted:
            deep += (c == "[") - (c == "]")
            if c == "," and not deep:
                parts.append(v[at:k].strip())
                at = k + 1
    for x in parts + [v[at:].strip()]:
        if not x.startswith(e + " "):
            raise SystemExit(f"tab_pass: {x[:60]}")
        out += constant(e, x[len(e) + 1:])
    return out


def tabs(lines, out=None):
    """in place; how many tables, their bytes, what they take"""
    said, big, small = {}, 0, 0
    for i, ln in enumerate(lines):
        if "@tab_at(" not in ln or ln.startswith(("define ", "@")):
            continue
        m = CALL.search(ln)
        if not m or m["g"] in said and said[m["g"]]["s"] != int(m["s"]):
            raise SystemExit(f"tab_pass: tab_at() called otherwise: {ln.strip()[:200]}")
        g, n, s = m["g"], int(m["n"]), int(m["s"])
        if g not in said:
            j = next(j for j, x in enumerate(lines) if x.startswith(f"@{g} = "))
            d = re.match(r"^@\S+ = internal constant (" + re.escape(m["t"]) + r") (.*), align (\d+)$", lines[j])
            b = constant(d[1], d[2]) if d else b""
            if len(b) != n:
                raise SystemExit(f"tab_pass: @{g}: {len(b)} B, not {n}")
            c = encode(b, s)
            if decode(c, n, s) != b:
                raise SystemExit(f"tab_pass: @{g} doesn't come back")
            said[g] = {"n": n, "s": s, "bytes": b.hex(), "code": len(c)}
            lines[j] = f"@{g} = internal constant [{len(c)} x i8] c\"" + "".join(f"\\{x:02X}" for x in c) + '", align 1'
            big, small = big + n, small + len(c)
        lines[i] = ln[:m.start()] + f"{m['a']}getelementptr inbounds ([{said[g]['code']} x i8], [{said[g]['code']} x i8]* @{g}, i32 0, i32 0), i32 {n}, i32 {s})" + ln[m.end():]
    for i, ln in enumerate(lines):               # (nobody else reads them)
        for g in re.findall(r"@([\w.$]+)", ln) if said else ():
            if g in said and not ln.startswith(f"@{g} = ") and "@tab_at(" not in ln:
                raise SystemExit(f"tab_pass: @{g} read otherwise: {ln.strip()[:160]}")
    if out:
        Path(out).write_text(json.dumps(said))
    return len(said), big, small


def check(image, said, base):
    """as door_pass.py's: each table of the linked image decoded, against the IR's constant"""
    bad = []
    for g, x in said.items():
        for a in {a for a in image.at if g in image.at[a]}:
            c = bytes(image.text[a - base:a - base + x["code"] + 4])
            if decode(c, x["n"], x["s"]).hex() != x["bytes"]:
                bad.append((g, "doesn't come back from the image"))
    return bad, len(said)


def test():
    """tab_at() as common.c has it, compiled here, against encode()"""
    import random
    import subprocess
    import tempfile
    t = (Path(__file__).resolve().parents[1] / "app/ui/common.c").read_text()
    c = ["#include <stdint.h>\n#include <stdio.h>\n#include <string.h>\n#define CV_MAX 14400u\nstatic uint16_t cv_px[CV_MAX];\nstatic void lcd_sync(void) {}\n"]
    for a, b in (("#define AC_N (", "} ac_t;\n"), ("static uint32_t ac_bit(", "\n}\n"),
                 ("static void ac_start(", "\n}\n"), ("static __attribute__((noinline)) const void *tab_at(", "\n}\n")):
        i = t.index(a)
        c.append(t[i:t.index(b, i) + len(b)])
    rnd, tables = random.Random(1), []
    for k in range(60):
        n, s = rnd.choice((1, 2, 3, 60, 314, 720, 960, 2000)), rnd.choice((1, 2, 3, 60, 68))
        kind = k % 4
        tables.append((bytes(rnd.randrange(256) if kind == 0 else rnd.randrange(3) * 5 if kind == 1 else 255 * (kind == 2) if rnd.random() < .97 else 7
                             for _ in range(n)), s))
    c.append("int main(void)\n{\n    const uint8_t *o;\n    uint32_t i;\n")
    for b, s in tables:
        z = encode(b, s)
        assert decode(z, len(b), s) == b
        z += bytes(rnd.randrange(256) for _ in range(4))
        c.append(f"    {{ static const uint8_t z[] = {{{','.join(map(str, z))}}}; memset(cv_px, 0x5A, sizeof cv_px); o = tab_at(z, {len(b)}u, {s}u);\n"
                 f"      for (i = 0; i < {len(b)}u; i++) printf(\"%02x\", o[i]); puts(\"\"); }}\n")
    with tempfile.TemporaryDirectory() as d:
        Path(d, "t.c").write_text("".join(c) + "    return 0;\n}\n")
        subprocess.run(["cc", "-std=gnu99", "-O1", "-o", f"{d}/t", f"{d}/t.c"], check=True)
        got = subprocess.run([f"{d}/t"], check=True, capture_output=True, text=True).stdout.split("\n")
    bad = sum(g != b.hex() for g, (b, _) in zip(got, tables))
    print(f"tab_pass: {len(tables)} tables coded here, read back by ui/common.c tab_at: {bad} wrong")
    return bad


if __name__ == "__main__":
    raise SystemExit(1 if test() else 0)
