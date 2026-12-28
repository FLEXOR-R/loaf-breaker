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
the code changed a lot, measure again. 18 Dec 2026 (room2): the 487 the optimiser
inlined, each out alone, then the nine that shrank the image added one at a time: brk_mb_db24 .. draw_vinyl, -256 B
(brk_mb_knee_db and draw_fx left: with the others they gained nothing).

LEFT_IN (18 Dec 2026, room2): the other way round, functions with 16 B or more of local arrays left to the optimiser
(16-56 B each: their callers' frames that much bigger): each of the 158 the pass kept out let in alone, then the 29 of
app/ that shrank the image let in one at a time, kept while it shrank: -976 B (fm1-base's own, bu_step fm1_main
safe_main ota_stage_head restore_rx, never tried together; snl_turn, edx_view, co_picture, ovl_order_fix,
pad_knob_turn, poly_row_turn and wipe_step gained nothing with the others). Main loop only, as OUT_TOO.

Both lists measured again on 25 Dec 2026 (the next LOAF BREAKER, its pages' doors in; kpx_at, k2_at and kme_at, which find a kick's
settings, had been copied into every page of the KICK): each of the 411 functions the optimiser copies or a list lets in, the other way
round and alone, on this unit's own object (many a build: those whose callers have nothing in common), then the winners one at a time
from the largest, kept while the object shrank by 6 B; twice over. The object -2,618 B, the image -1,856. 16 B is still the best least
size (8: +186 B, 24: +368, 32: +784). Names the code lost are out of both. tools/size_tune.py does it again and prints the two lists.
OUT_CUSTOM, IN_CUSTOM (27 Dec 2026): what the CUSTOMs have otherwise, the BLACK's code measured the same way on its own tree (size_tune.py run in it prints
its two lists whole: these are what differs): the object -1,194 B, the image -632. The public firmware's lists, and its image, as they were.

RAM_TEXTS (25 Dec 2026): the bytes of SRAM the app's texts may take, the longest first: a text there is stored LZMA-packed with the start's RAM
images (fm1.toml boot_pack), and no code changes. 0 in the public firmware: nothing done, the same image byte for byte. 26 Dec 2026: in the CUSTOMs
(RAM_TEXTS_CUSTOM, by app/lb_custom.h's LB_CUSTOM) 5,640 B and RAM_TABLES' 2,360, the BLACK's image 570,416 -> 565,572 B, its SRAM 8,064 less; the
public one keeps its 0 until an FM-1 has started one of them so. A text read before the start has unpacked them stays in the flash (before_unpack:
none today). SIZE_PASS_RAM_TEXTS=N ./build.sh takes another number, in either build (0: as before). The table: docs/notes/room-cores.md.
27 Dec 2026, in the CUSTOMs: 14,500 B, in SRAM that nothing else could use (the main stack 3,840 B smaller, RAM_SHARE's 5,376), and no longer the longest
first: those that pack best for each byte they take (packing, worth), laid in the order of the alphabet: -6,064 B of the BLACK's image. RAM_TABLES has six more.
28 Dec 2026: with the texts coded in the flash (tools/text_pass.py: half their size, which takes less than the packed ones did), none of them in the RAM: their 14,500 B are for the
day room_on.py TEXTS is False. RAM_TABLES stay there.
RAM_TABLES: the tables that go with them, on top of the number, because they repeat themselves: packed, a byte of them takes 0.13 to 0.37 of the
flash, a text's 0.43. No table of functions: a wild write there would be a jump. The unity's and the engine's; a name no longer there does nothing.
tools/ram_tables.py says which others would pay, on a build.

  size_pass.py IN.ll OUT.ll [UNIT]
"""
import collections
import math
import os
import re
import sys
from pathlib import Path

import door_pass
import ram_share
import room_on
import tab_pass

ROOTS = re.compile(r"^(app_render|perc_job|cpu2_\w+|\w*_irq\w*|\w*isr\w*|(?!\w*default)\w*fault\w*)$")
DEF = re.compile(r"^define [^@]*@([\w.$]+)\(.*?(#\d+)[^{]*\{\s*$")
REF = re.compile(r"@([\w.$]+)")
CALL = re.compile(r"\bcall [^@]*?@([\w.$]+)\(")
GLOBAL = re.compile(r"^@([\w.$]+) = ")
ALLOCA = re.compile(r"= alloca \[(\d+) x (i8|i16|i32|i64|float|%[\w.]+)\]")
WIDTH = {"i8": 1, "i16": 2, "i32": 4, "i64": 8, "float": 4}
RAM_TEXTS, RAM_TEXTS_CUSTOM = 0, 0 if room_on.TEXTS and os.environ.get("TEXTS", "1") != "0" else 14500
RAM_SHARE, RAM_SHARE_CUSTOM = 0, int(room_on.SHARE)   # (tools/ram_share.py: buffers never in use together in one place)
RAM_TABLES = {"PRESET", "PL_NEW", "KT_X", "brk_fxx_defaults.D", "brk_fx_slot_defaults.D", "K2_ST", "LP_SAY", "XL_HI", "XL_LO",
              "PL_PRE", "PRESET_X", "K2_SAY", "K2_MODE", "XL_STYLE_NAME"}
TABLE = re.compile(r"^@([\w.$]+) = internal constant .*(, align \d+)$")
TEXT = re.compile(r'^(@\.str(?:\.\d+)?) = private unnamed_addr constant \[(\d+) x i8\] (?:c"(.*)"|zeroinitializer), align 1$')
TEXT_AT = re.compile(r"getelementptr inbounds \(\[\d+ x i8\], \[\d+ x i8\]\* (@\.str(?:\.\d+)?), i32 0, i32 (\d+)\)")
OUT_TOO = {"ag_ps", "apply_flush", "bch_bars_of", "bk_more_turn", "bk_more_value", "bmx_from_fx", "brk_mb_db24",
           "chain_len16", "chain_name", "chain_picture", "chain_poll", "co_put", "ctl_input", "ctl_midi", "dk_pic",
           "draw_help", "draw_vinyl", "draw_wave", "edx_bank", "edx_sysex", "edx_vedit", "ext_fit", "fx_mem_put", "fx_reset",
           "fxm_f", "intro_leds", "k2_at", "kfx_mem_put", "kick_hc", "kk_tile", "kme_at", "kpx_at",
           "kv_sig_now", "kwv_at", "kx2_at", "lu_turn", "mx_pic", "pg_chips", "play_why", "rain_frame", "rst_confirm",
           "seq_rows", "serato_col", "sk_set_norm", "sv_dim", "wk_unpack"}
LEFT_IN = {"chain_land", "co_poll", "co_turn", "draw_mset", "draw_pe", "edx_model", "edx_page", "edx_rgb", "keq_turn",
           "klab_turn", "kp_over", "kpre_turn", "kx2_turn", "lu_picture", "mb_knob_turn", "mr_walk", "ms_turn", "mutate",
           "ovl_order_fix", "page_cards", "perc_picture", "poly_row_turn", "poly_strip", "scene_turn", "seq_rotate",
           "sl_kick", "slx_knob_turn", "tap_tempo", "wv_turn", "x_knob_turn", "xb_turn", "xl_turn"}
# (27 Dec 2026) What the CUSTOM BLACK's own code wants otherwise, measured on it by size_tune.py: kept out here and not above, or let in here and not above
OUT_CUSTOM = {"break_poll", "dr_hear", "ed_sysex", "glide_begin", "held_key", "hq_put", "kfx_picture", "klab_send", "lay_fx", "mk_make", "nh",
              "poly_strip", "un_swap", "xl_of"}
IN_CUSTOM = {"bk_more_turn", "bmx_turn", "edx_bank", "fact_break", "intro_leds", "kit_sysex", "kk_tile", "kv_sig_now", "play_why", "poly_turn",
             "sv_kk_picture", "tempo_turn", "tkk_put", "ts_put"}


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


def custom():
    """whether this is a CUSTOM's tree (tools/custom_commit.py: LB_CUSTOM 1, never on dev)"""
    return bool(re.search(r"^#define LB_CUSTOM 1\b", (Path(__file__).resolve().parent.parent / "app/lb_custom.h").read_text(), re.M))


if custom():
    OUT_TOO, LEFT_IN = OUT_TOO - IN_CUSTOM | OUT_CUSTOM, LEFT_IN - OUT_CUSTOM | IN_CUSTOM


def before_unpack(lines, fns):
    """what may be read before the start has unpacked the RAM images: all that fm1_cstart (base/device/main_fm1.c) reaches but fm1_main, which
    it runs last; and all that fm1_fault_c does, the crash screen: fm1_irq_init takes the faults before the images are unpacked, and only the
    assembly (base/bsp/chip/fm1_vec.S) names it. (The interrupts are off until then; the second core and safe mode come after.)"""
    if not {"fm1_cstart", "fm1_main", "fm1_fault_c"} <= set(fns):
        raise SystemExit("size_pass: fm1_cstart, fm1_main or fm1_fault_c not found: RAM_TEXTS doesn't know what runs before the RAM is unpacked (0 does without)")
    glob = {m[1]: ln for ln in lines for m in (GLOBAL.match(ln),) if m}
    seen, todo = {"fm1_main"}, ["fm1_cstart", "fm1_fault_c"]
    while todo:
        x = todo.pop()
        if x not in seen:
            seen.add(x)
            todo += {r for ln in (fns[x][1] if x in fns else [glob.get(x, "")]) for r in REF.findall(ln)}
    return seen


def packing(texts):
    """what each text takes once LZMA has packed them together, about, in bytes: a letter by how often it follows the one before it, or a piece of
    3 to 12 letters that comes back in another text (27 Dec 2026: a text a byte of which packs well is worth more SRAM than a long one)"""
    pair, one, piece = collections.Counter(), collections.Counter(), collections.Counter()
    for t in texts:
        for a, b in zip("\0" + t, t):
            pair[a, b] += 1
            one[a] += 1
        for k in range(len(t) - 2):
            for n in range(3, min(12, len(t) - k) + 1):
                piece[t[k:k + n]] += 1

    def cost(t):
        at = [0.0] + [math.inf] * len(t)
        for k, (a, b) in enumerate(zip("\0" + t, t)):
            at[k + 1] = min(at[k + 1], at[k] + 1 + math.log2((one[a] + 60) / (pair[a, b] + 0.3)))
            for n in range(3, min(12, len(t) - k) + 1):
                if piece[t[k:k + n]] < 2:
                    break
                at[k + n] = min(at[k + n], at[k] + 16.5)
        return at[-1] / 8
    return cost


def worth(texts, room):
    """the texts to put in `room` bytes: those that lose the most bytes for each they take there"""
    pick = texts
    for _ in range(4):                            # (first beside all of them, then beside those picked)
        cost, left, was = packing(pick), room, pick
        rate = {t: round(cost(t) / len(t), 6) for t in texts}
        pick = []
        for t in sorted(texts, key=lambda t: (rate[t], t)):
            if len(t) <= left:
                left -= len(t)
                pick.append(t)
        if pick == was:
            break
    return set(pick)


def ram_texts(lines, fns, room):
    """RAM_TEXTS: the texts into .data while they fit in `room` bytes, those that pack best first, in the order of the alphabet (what begins the
    same side by side: LZMA says it in fewer bits). One that ends another is read inside it (the linker does that for the flash's, not for
    .data's), if nothing takes it but by its address."""
    early = before_unpack(lines, fns)
    if RAM_TABLES & early:
        raise SystemExit(f"size_pass: read before the RAM is unpacked: {', '.join(sorted(RAM_TABLES & early))} (RAM_TABLES)")
    texts, at = {}, {}
    for i, ln in enumerate(lines):
        m = TEXT.match(ln)
        if m and m[1][1:] not in early:
            t = re.sub(r"\\([0-9A-Fa-f]{2})", lambda x: chr(int(x[1], 16)), m[3]) if m[3] is not None else "\0" * int(m[2])
            texts[m[1]], at[m[1]] = t, i
    rest = "\n".join(TEXT_AT.sub("", ln) for ln in lines if not TEXT.match(ln))
    odd, ends, put, inside = set(re.findall(r"@\.str(?:\.\d+)?\b", rest)), {}, [], {}
    back = sorted(t[::-1] for t in set(texts.values()))
    pick = worth([a[::-1] for a, b in zip(back, back[1:] + [""]) if not b.startswith(a)], room)
    for n in sorted(texts, key=lambda n: (-len(texts[n]), at[n])):
        t = texts[n]
        if t in ends and n not in odd:
            inside[n] = ends[t]
            lines[at[n]] = ""
        elif t in pick and t not in ends:
            put.append(n)
            for k in range(len(t)):
                ends.setdefault(t[k:], (n, k))

    def inner(m):
        if m[1] not in inside:
            return m[0]
        n, k = inside[m[1]]
        return f"getelementptr inbounds ([{len(texts[n])} x i8], [{len(texts[n])} x i8]* {n}, i32 0, i32 {k + int(m[2])})"
    first = min((at[n] for n in put), default=0)
    moved = [lines[at[n]].replace(", align 1", ', section ".data.texts", align 1') for n in sorted(put, key=lambda n: texts[n])]
    for n in put:
        lines[at[n]] = ""
    lines[:] = [TEXT_AT.sub(inner, ln) if "@.str" in ln else ln for ln in lines]
    if put:
        lines[first] = "\n".join(moved)
    print(f"  ok    size_pass: {sum(len(texts[n]) for n in put)} B of texts in the packed RAM image, {len(inside)} more read inside them")


def main():
    src, dst = sys.argv[1], sys.argv[2]
    unit = sys.argv[3] if len(sys.argv) > 3 else None
    lines = open(src).read().split("\n")
    room = int(os.environ.get("SIZE_PASS_RAM_TEXTS", RAM_TEXTS_CUSTOM if custom() else RAM_TEXTS))
    for i, ln in enumerate(lines if room or custom() else ()):
        m = TABLE.match(ln)
        if m and m[1] in RAM_TABLES:
            lines[i] = ln[:m.start(2)] + ', section ".data.texts"' + m[2]
    if unit is not None:                         # an o2 unit (the engine): its code as it is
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
    fns = {f: (defline[f], body[f]) for f in funcs}
    hot = audio_path(lines, fns, app_names())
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
    if room:
        ram_texts(lines, fns, room)
    if int(os.environ.get("SIZE_PASS_RAM_SHARE", RAM_SHARE_CUSTOM if custom() else RAM_SHARE)):
        ram_share.share(lines, fns, hot)
        lines[:] = "\n".join(lines).split("\n")   # (it puts lines in)
    k, big, small = tab_pass.tabs(lines, Path(dst).parent / "tabs.json")
    print(f"  ok    tab_pass: {k} tables coded, {big} B as {small} B")
    d, e = door_pass.doors(lines, Path(dst).parent / "doors.json")
    open(dst, "w").write("\n".join(lines))
    print(f"  ok    size_pass: {n} UI functions with {least} B or more of local arrays, or in OUT_TOO, kept out of their "
          "callers")
    print(f"  ok    door_pass: {d} doors stored without their {e} empty places")


if __name__ == "__main__":
    main()
