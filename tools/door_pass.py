#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The pages' doors without their empty places (27 Dec 2026, for room). A door (app/ui/page.h page_t) is 21 pointers, and more than half of them
are 0 in every one: 276 of 504 in the BLACK. On an FM-1 a door is stored as a word (bit k: its place k holds something) and what it holds, in
order; each place read, `x->turn`, becomes a call to ui/page.c's pg_place(x, k), which gives the same pointer, or 0. The C code and the
simulator are as they were. tools/size_pass.py runs this at its end, on the unity unit's IR, before the middle end.

It takes the IR as clang -O0 writes a door's reading, an address and its one load, and nothing else: anything it doesn't know stops the build.
check(): the linked image read back at each build (tools/outline_check.py): every place of every door, against the IR's constants."""
import json
import re
from pathlib import Path

TYPE = "%struct.page"
TY = re.compile(r"^%struct\.page = type \{ (.*) \}$")
DOOR = re.compile(r"^@([\w.$]+) = internal constant %struct\.page (\{ .* \}|zeroinitializer), align 4$")
GEP = re.compile(r"^  (%\S+) = getelementptr inbounds %struct\.page, %struct\.page\* (%\S+), i32 0, i32 (\d+)$")
FINE = re.compile(r"^  (%\S+ = load %struct\.page\*, %struct\.page\*\* |store %struct\.page\* |%\S+ = alloca %struct\.page\*, |%\S+ = bitcast %struct\.page\*\* %\S+ to i8\*|"
                  r"%\S+ = getelementptr inbounds \[\d+ x %struct\.page\*\]|%\S+ = call %struct\.page\* @|ret %struct\.page\* |%\S+ = icmp )|^define |^%struct\.page = type ")


def split(s):
    """a list's elements, at its own commas"""
    out, deep, at = [], 0, 0
    for i, c in enumerate(s):
        if c in "([{<":
            deep += 1
        elif c in ")]}>":
            deep -= 1
        elif c == "," and not deep:
            out.append(s[at:i].strip())
            at = i + 1
    return out + [s[at:].strip()]


def doors(lines, out=None):
    """in place; how many doors, how many empty places"""
    kinds = next((split(m[1]) for m in map(TY.match, lines) if m), None)
    if kinds is None:
        return 0, 0
    if not any(ln.startswith("define ") and "@pg_place(" in ln for ln in lines):
        raise SystemExit("door_pass: ui/page.c's pg_place isn't there")
    small, said, empty = {}, {}, 0
    for i, ln in enumerate(lines):
        m = DOOR.match(ln)
        if not m:
            continue
        v = split(m[2][2:-2]) if m[2] != "zeroinitializer" else [f"{k} null" for k in kinds]
        if len(v) != len(kinds) or not all(x.startswith(k + " ") for x, k in zip(v, kinds)):
            raise SystemExit(f"door_pass: @{m[1]}'s places")
        has = [k for k, x in enumerate(v) if x != kinds[k] + " null"]
        t = "{ " + ", ".join(["i32"] + [kinds[k] for k in has]) + " }"
        small[m[1]] = t
        said[m[1]] = [re.findall(r"@([\w.$]+)", v[k])[0] if k in has else None for k in range(len(v))]
        empty += len(v) - len(has)
        lines[i] = f"@{m[1]} = internal constant {t} {{ " + ", ".join([f"i32 {sum(1 << k for k in has)}"] + [v[k] for k in has]) + " }, align 4"
    ref = re.compile(r"%struct\.page\* @(" + "|".join(map(re.escape, sorted(small, key=len, reverse=True))) + r")\b(?!\()")
    i = 0
    while i < len(lines):
        ln = lines[i]
        if TYPE not in ln or re.match(r"^%struct\.page = ", ln):
            i += 1
            continue
        g = GEP.match(ln)
        if g:
            k = int(g[3])
            nx = re.match(r"^  (%\S+) = load " + re.escape(f"{kinds[k]}, {kinds[k]}* {g[1]}") + r", align 4(?:, !tbaa !\d+)?$", lines[i + 1])
            if not nx:
                raise SystemExit(f"door_pass: a door's place read otherwise: {ln.strip()} | {lines[i + 1].strip()}")
            j = i + 2                            # (that load alone uses the address)
            while lines[j] != "}":
                if re.search(re.escape(g[1]) + r"(?![\w.])", lines[j]):
                    raise SystemExit(f"door_pass: a door's place used again: {lines[j].strip()}")
                j += 1
            lines[i:i + 2] = [f"  {g[1]} = bitcast {TYPE}* {g[2]} to i32*", f"  %pg.{g[1][1:]} = call i8* @pg_place(i32* {g[1]}, i32 {k})",
                              f"  {nx[1]} = bitcast i8* %pg.{g[1][1:]} to {kinds[k]}"]
            i += 3
            continue
        if re.match(r"^@[\w.$]+ = ", ln) and not re.match(r"^@DOOR = ", ln) or not re.match(r"^@DOOR = ", ln) and not FINE.match(ln):
            raise SystemExit(f"door_pass: a door used otherwise: {ln.strip()[:160]}")
        lines[i] = ref.sub(lambda m: f"{TYPE}* bitcast ({small[m[1]]}* @{m[1]} to {TYPE}*)", ln)
        i += 1
    if out:
        Path(out).write_text(json.dumps(said))
    return len(small), empty


def seen(ir, said):
    """the IR as the count of the stacks reads it (base/tools/stack_depth.py, stack_ir.py: which functions a call by a pointer may reach): each
    place got by pg_place() a load from a table of all that this place holds, in any door. That count's copy only: nothing is built from it"""
    call = re.compile(r"^  %(pg\.[\w.]+) = .*call i8\* @pg_place\(i32\* \S+, i32 ([%\w.]+)\)", re.M)
    tables = {}

    def table(k):
        tables[k] = sorted({p[j] for p in said.values() for j in ([int(k)] if k != "any" else range(len(p))) if p[j]})
        return f"@pg_place_{k}"
    out = []
    for f in re.split(r"^(?=define )", ir, flags=re.M):
        at = {m[1]: m[2] if m[2].isdigit() else "any" for m in call.finditer(f)}
        out.append(re.sub(r"^  (\S+) = bitcast i8\* %(pg\.[\w.]+) to (.*?)$", lambda m: f"  {m[1]} = load ptr, ptr {table(at[m[2]])}, align 4"
                          if m[2] in at else m[0], f, flags=re.M))
    return "".join(out) + "".join(f"@pg_place_{k} = internal constant [{len(v)} x i8*] [{', '.join('i8* @' + x for x in v)}]\n" for k, v in tables.items())


def check(image, names, base):
    """image: tools/outline_check.py's Image; names: what doors() wrote; base: the .text's address. What isn't as it was"""
    bad, n = [], 0
    word = lambda a: int.from_bytes(image.text[a - base:a - base + 4], "little")   # noqa: E731
    for d, places in names.items():
        for a in {a for a in image.at if d in image.at[a]}:
            m, at = word(a), a + 4
            if m != sum(1 << k for k, x in enumerate(places) if x):
                bad.append((d, f"its word {m:#x}"))
                continue
            for k, x in enumerate(places):
                if x:
                    n += 1
                    if x not in image.at.get(word(at), ()):
                        bad.append((d, f"place {k}: {word(at):#x} is not {x}"))
                    at += 4
    return bad, n
