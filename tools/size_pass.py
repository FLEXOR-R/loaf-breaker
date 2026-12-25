#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""LOAF BREAKER's pass over the unity unit's LLVM IR (fm1.toml ir_pass; base/tools/build.py runs it before the code is
made from the IR), 5 Dec 2026 (FLEXOR: "grapiller un peu de mémoire partout ... sans enlever les fonctionnalités"):
a UI function with big local arrays is kept out of its callers (noinline). Inlined into app_frame (48 KB, nearly the
whole UI), its arrays made app_frame's stack frame larger, and every access to app_frame's other locals a longer
instruction: out of it, the same code is smaller.

Left as they are (inlined as the optimiser likes, as fast as before): whatever the audio interrupt may run (audio_path: what
app_render, the interrupt and fault handlers, the second core's job, the RAM code and any function whose address is
stored reach), the always_inline ones and the o2 units (app/dsp). SIZE_PASS_MIN (bytes, default 16: measured best, 569,624 B against 571,912 without the pass; 8: 569,944, 64:
570,596, 256: 571,600): the least of local
arrays a function needs to be kept out.

OUT_TOO (16 Dec 2026, for room): UI functions kept out of their callers as well, whatever their arrays: each one found
by building the image with it out, one at a time over every UI function the optimiser had inlined (the 261 of app/
with a body, the largest first), kept when the image got smaller with the ones before it: -1,408 B, the same code
otherwise (main loop only: never one the audio path, the second core or the RAM code reaches; never a per-pixel or
per-bit helper: ac_bit, -32 B, left inlined in the splash's decoder). A name no longer in the code does nothing; with
the code changed a lot, measure again (the image with and without each). 18 Dec 2026 (room2): the 487 the optimiser
inlined, each out alone, then the nine that shrank the image added one at a time: brk_mb_db24 .. draw_vinyl, -256 B
(brk_mb_knee_db and draw_fx left: with the others they gained nothing).

LEFT_IN (18 Dec 2026, room2): the other way round, functions with 16 B or more of local arrays left to the optimiser
(16-56 B each: their callers' frames that much bigger): each of the 158 the pass kept out let in alone, then the 29 of
app/ that shrank the image let in one at a time, kept while it shrank: -976 B (fm1-base's own, bu_step fm1_main
safe_main ota_stage_head restore_rx, never tried together; snl_turn, edx_view, co_picture, ovl_order_fix,
pad_knob_turn, poly_row_turn and wipe_step gained nothing with the others). Main loop only, as OUT_TOO.

  size_pass.py IN.ll OUT.ll [UNIT]
"""
import os
import re
import sys
from pathlib import Path

ROOTS = re.compile(r"^(app_render|perc_job|cpu2_\w+|\w*_irq\w*|\w*isr\w*|\w*fault\w*)$")
DEF = re.compile(r"^define [^@]*@([\w.$]+)\(.*?(#\d+)[^{]*\{\s*$")
REF = re.compile(r"@([\w.$]+)")
CALL = re.compile(r"\bcall [^@]*?@([\w.$]+)\(")
GLOBAL = re.compile(r"^@([\w.$]+) = ")
ALLOCA = re.compile(r"= alloca \[(\d+) x (i8|i16|i32|i64|float|%[\w.]+)\]")
WIDTH = {"i8": 1, "i16": 2, "i32": 4, "i64": 8, "float": 4}
OUT_TOO = {"edx_sysex", "draw_wave", "edx_vedit", "chain_picture", "draw_help", "chain_land", "ctl_input", "edx_bank",
           "chain_poll", "fx_slice_col", "bk_more_turn", "fx_reset", "bk_more_value", "bmx_from_fx", "bch_bars_of",
           "kfx_mem_put", "seq_rows", "rst_confirm", "chaos_print", "clk_mul", "sl_kick", "kx2_at", "fxm_f",
           "brk_mb_db24", "chain_name", "apply_flush", "sv_dim", "draw_perc_big", "draw_split", "draw_vinyl"}
LEFT_IN = {"xl_turn", "klab_turn", "co_turn", "edx_rgb", "kx2_turn", "lu_turn", "ms_turn", "mutate", "wv_turn",
           "x_knob_turn", "draw_pe", "mb_knob_turn", "notes_ch_turn", "ovl_step", "slx_knob_turn", "chain_turn",
           "keq_turn", "kick_cards", "perc_cards", "co_poll", "lu_picture", "xb_turn"}


def app_names():
    """the names app/ defines a function by (fm1-base's and felucca-bsp's are the others)"""
    app = Path(__file__).resolve().parent.parent / "app"
    text = "\n".join(re.sub(r"/\*.*?\*/", " ", p.read_text(errors="replace"), flags=re.S)
                     for p in sorted(app.rglob("*.[ch]")) if "build" not in p.relative_to(app).parts)
    return set(re.findall(r"\b([A-Za-z_]\w*)\s*\((?:[^();{}]|\((?:[^();{}]|\([^();{}]*\))*\))*\)\s*\{", text))


def audio_path(lines, fns, app):
    """The functions the audio interrupt, the second core or the platform may run at any moment (fns: {name: (its define line, its body's
    lines)}): what ROOTS, the RAM code and what the linker is told to keep reach, by a call, by a name or by a table one of them reads; and every
    function whose address is stored somewhere, or handed over by the platform. A function in a table that only the UI reads (a page's door,
    ui/page.h), or that one of app/'s hands to another (off_turn), isn't there (25 Dec 2026: a table's functions all were, so since the doors
    1,375 of the 1,998 functions counted as the audio's, their arrays left in their callers, their code the usual one)."""
    glob, hot = {}, set()
    for ln in lines:
        m = GLOBAL.match(ln)
        if m:
            glob[m.group(1)] = set(REF.findall(ln)) - {m.group(1)}
    for f, (d, body) in fns.items():
        if ROOTS.match(f) or re.search(r'section "\.(ram_text|app_ram)', d):
            hot.add(f)
        for ln in body:
            called, refs = CALL.findall(ln), REF.findall(ln)
            if not (called and all(x.split(".")[0] in app for x in (f, *called))):
                hot |= {r for r in refs if r in fns and refs.count(r) > called.count(r)}
    hot |= {r for r in glob.get("llvm.used", ()) if r in fns}
    todo, seen = list(hot), set()
    while todo:
        x = todo.pop()
        for r in ({r for ln in fns[x][1] for r in REF.findall(ln)} if x in fns else glob[x]):
            if r in fns and r not in hot:
                hot.add(r)
                todo.append(r)
            elif r in glob and r not in seen:
                seen.add(r)
                todo.append(r)
    return hot


def main():
    src, dst = sys.argv[1], sys.argv[2]
    unit = sys.argv[3] if len(sys.argv) > 3 else None
    lines = open(src).read().split("\n")
    if unit is not None:                         # an o2 unit (the engine): as it is
        open(dst, "w").write("\n".join(lines))
        return
    least = int(os.environ.get("SIZE_PASS_MIN", "16"))
    groups = {}
    for ln in lines:
        m = re.match(r"^attributes (#\d+) = \{(.*)\}", ln)
        if m:
            groups[m.group(1)] = m.group(2)
    funcs, body, cur, defline = {}, {}, None, {}
    for i, ln in enumerate(lines):
        m = DEF.match(ln)
        if m:
            cur = m.group(1)
            funcs[cur] = (i, m.group(2))
            body[cur] = []
            defline[cur] = ln
            continue
        if cur is not None:
            if ln == "}":
                cur = None
            else:
                body[cur].append(ln)
    hot = audio_path(lines, {f: (defline[f], body[f]) for f in funcs}, app_names())
    n = 0
    for f, (i, g) in funcs.items():
        attrs = groups.get(g, "")
        if f in hot or "alwaysinline" in attrs or "noinline" in attrs:
            continue
        arr = sum(int(k) * WIDTH.get(t, 4) for ln in body[f] for k, t in ALLOCA.findall(ln))
        if (arr < least or f in LEFT_IN) and f not in OUT_TOO:
            continue
        lines[i] = re.sub(r" (#\d+)([^{]*\{\s*)$", r" noinline \1\2", lines[i])
        n += 1
    open(dst, "w").write("\n".join(lines))
    print(f"  ok    size_pass: {n} UI functions with {least} B or more of local arrays, or in OUT_TOO, kept out of their "
          "callers")


if __name__ == "__main__":
    main()
