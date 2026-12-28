#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Which constant tables would pay to go in the packed RAM image (size_pass.py RAM_TABLES), measured on an FM-1's build of this tree (28 Dec 2026).

  tools/ram_tables.py app/build ROOM [LEAST]

ROOM: the bytes of SRAM to spend. LEAST (0.35): the least flash a byte of SRAM must save. Each table the linker left alone in the flash is
packed beside the image's own .data, the way the start's image is (base/tools/boot_pack.py), the best first, each beside those taken before it.
Prints what each rate gives and the names to add to RAM_TABLES. Left out: a table that names a function or a door (a wild write there would be
a jump), what may be read before the start has unpacked the RAM (size_pass.before_unpack: the start's own, the crash screen's), fm1-base's own
and the breaks' places in the flash (FLASH: a wild write there would erase something else)."""
import lzma
import os
import re
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent / "base/tools")]
import boot_pack                                   # noqa: E402
import size_pass                                   # noqa: E402

OBJDUMP = Path(os.environ.get("JIELI_TOOLCHAIN") or Path.home() / ".jieli/toolchain") / "common/bin/objdump"
XIP = 0x02000120
FLASH = {"CU_ZS"}
SYM = re.compile(r"^([0-9a-f]{8})\s+(.{0,9}?)\s*(\.[\w.]+)\s+([0-9a-f]{8})\s+(\S+)\s*$")


def packed(raw):
    return len(lzma.compress(raw, format=lzma.FORMAT_RAW, filters=boot_pack.FILTERS))


def candidates(out):
    """[(name, its size, its bytes to the next word)]"""
    lines = (out / "unity.ll").read_text().split("\n")
    fns, cur = {}, None
    for ln in lines:
        m = size_pass.DEF.match(ln)
        if m:
            cur = m[1]
            fns[cur] = (ln, [])
        elif ln == "}":
            cur = None
        elif cur:
            fns[cur][1].append(ln)
    early, funs = size_pass.before_unpack(lines, fns), size_pass.app_names()
    app = "\n".join(p.read_text(errors="replace") for p in sorted((HERE.parent / "app").rglob("*.[ch]")) if "build" not in p.parts)
    for p in sorted((out / "o2").rglob("*.ll")):
        text = p.read_text(errors="replace").split("\n")
        fns.update({m[1]: None for ln in text for m in (re.match(r"^(?:define|declare) [^@]*@([\w.$]+)\(", ln),) if m})
        lines += text
    tables = {}
    for ln in lines:
        m = size_pass.TABLE.match(ln)
        if m:
            tables[m[1]] = set(size_pass.REF.findall(ln)) - {m[1]}
    doors = {t for t, r in tables.items() if any(x in fns for x in r)}
    while True:                                    # (.. and a table of such tables)
        more = {t for t, r in tables.items() if r & doors} - doors
        if not more:
            break
        doors |= more
    text, at = (out / "text.bin").read_bytes(), {}
    for ln in subprocess.run([OBJDUMP, "-t", next(out.glob("*.elf"))], capture_output=True, text=True, check=True).stdout.splitlines():
        m = SYM.match(ln)
        if m and m[3] == ".text" and "F" not in m[2]:
            at.setdefault(m[5], []).append((int(m[1], 16) - XIP, int(m[4], 16)))
    keep = []
    for t in sorted(tables):
        f = t.split(".")[0]
        ours = f in funs if "." in t else re.search(rf"\bconst\b[^;={{}}()]*\b{re.escape(t)}\b", app)
        if ours and t not in doors | early | FLASH and not t.endswith("DOOR") and len(at.get(t, ())) == 1 and at[t][0][1] >= 8:
            a, n = at[t][0]
            keep.append((t, n, text[a:a + n] + b"\0" * (-n % 4)))
    return keep


def main():
    out, room, least = Path(sys.argv[1]), int(sys.argv[2]), float(sys.argv[3]) if len(sys.argv) > 3 else 0.35
    left, cur, took, used, saved = candidates(out), (out / "data.bin").read_bytes(), [], 0, 0
    q = packed(cur)
    rate = {t: (n - packed(cur + b) + q) / len(b) for t, n, b in left}
    print(f"{len(left)} tables, {sum(n for _, n, _ in left)} B")
    for floor in [x / 100 for x in range(70, 0, -5) if x / 100 >= least - 1e-9]:
        for t, n, b in sorted(left, key=lambda c: (-rate[c[0]], c[0])):
            if rate[t] < floor - .12:
                break
            if used + len(b) > room:
                continue
            p = packed(cur + b)
            rate[t] = (n - p + q) / len(b)
            if rate[t] >= floor:
                cur, q, used, saved = cur + b, p, used + len(b), saved + n - p + q
                took.append(t)
        left = [c for c in left if c[0] not in took]
        print(f"  {floor:.2f} of flash or more for a byte: {len(took)} tables, {used} B of SRAM, {saved} B of flash")
    print("RAM_TABLES too: " + " ".join(took))


if __name__ == "__main__":
    main()
