#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""LOAF BREAKER's code made smaller, nothing changed for the player (fm1.toml ir_pass: base/tools/build.py runs it on each
unit's LLVM IR before the unit's code is made from it). The unity unit's turn comes first, the engine's units (app/dsp, o2)
are there already as IR: all of them are done in that one turn, the others then find theirs ready. Three steps:

1. tools/size_pass.py, as before (functions kept out of their callers); then, all units optimised, tools/text_pass.py (27 Dec 2026: the screens'
   texts coded, and read through app/ui/tx_open.c).
2. The best of several codes for each cold function. The middle end runs once; the code is then generated CODEGENS times
   from that same IR with other switches, and each cold function is taken from the smallest. A hot one (HOT, LOOPS,
   EVERY_BLOCK, everything of the unity that the audio interrupt, the second core or a function pointer may run, whatever
   of the engine isn't BRK_COLD) and the platform's (but PLATFORM's) keep the compiler's usual code. Nothing passes from one code to another
   but the calling convention: the interprocedural register allocation is off, and the data must be laid out the same in
   all of them (checked line by line). In the CUSTOMs (27 Dec 2026) six other switches than the public's three, and after a first go of 3 each
   function taken again, by what it weighs once shared (Match): 1,868 B less in the BLACK's image, ONCE's four 440 more.
3. The instruction sequences that come back in cold code are kept once and called (`ol_N`): on the FM-1 a call is 4 bytes,
   an address 6. Never in HOT's functions, in the loops of LOOPS's, in the RAM code nor in the platform's; never inside an
   if-block, nor where the return address isn't saved, nor with a stack argument in the way. Every instruction moved keeps
   the very bytes the compiler gave it (.short): only calls, branches and symbols go through the assembler again.

What is handed back is a .ll that holds nothing but that assembly (outline/*_ir.opt.ll keep the IR for the stack's count,
base/tools/stack_depth.py). tools/outline_check.py reads the linked image and the same image without 3, puts every shared
body back in its place and compares them instruction by instruction.

  outline_pass.py IN.ll OUT.ll [UNIT]        OUTLINE=0: step 1 alone; 1: steps 1 and 3 (the usual code, shared); 2: 1 and 2
"""
import collections
import heapq
import json
import os
import re
import shutil
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import door_pass
import room_on
import size_pass
import text_pass

HERE = Path(__file__).resolve().parent
APP = HERE.parent / "app"
TC = Path(os.environ.get("JIELI_TOOLCHAIN") or Path.home() / ".jieli/toolchain")
CC, OBJDUMP, LD = TC / "pi32v2/bin/clang", TC / "common/bin/objdump", TC / "pi32v2/bin/ld"
BASE = ["-target", "pi32v2", "-ffunction-sections", "-fno-builtin", "-mcpu=r3", "-mfprev1", "-ffp-contract=off"]
MID = ["-phi-node-folding-threshold=1"]           # the middle end's switches (one instruction speculated at most: -2.2 KB)
CODEGENS = [[],                                   # 0: the usual code (the hot functions')
            ["-enable-tail-merge", "-tail-merge-size=1", "-disable-machine-licm", "-enable-misched=0", "-disable-lsr"],
            ["-disable-block-placement", "-disable-machine-licm", "-enable-misched=0"],
            ["-machine-sink-split=0", "-disable-machine-licm", "-enable-misched=0"]]
# (27 Dec 2026) The CUSTOMs', for the BLACK's room: other switches (these six measured the best of forty, one more at a time), and a function's code
# taken by what it weighs once the shared bodies are out (Match), not before. NO_MERGE: each variable by its own address, not by the block of them the
# compiler makes; `merged` then names it by its place in the usual code's block: the data are laid out as they were. The public firmware's four codes, and
# its image, as they were.
CUSTOM = size_pass.custom()
NO_MERGE = "-enable-global-merge=0"
if CUSTOM:
    CODEGENS[1:] = [CODEGENS[1] + [NO_MERGE, "-disable-machine-sink"], CODEGENS[1] + [NO_MERGE, "-pre-RA-sched=source"],
                    CODEGENS[1] + ["-disable-phi-elim-edge-splitting"], CODEGENS[1] + ["-disable-machine-cse"], *CODEGENS[2:]]
# Called more than 20 times a frame, or run once a pixel, a letter, a column (measured on a host built with line counts: 47 scenarios, 53,651
# frames; again with the doors, 25 Dec 2026: 287 scenarios, 597,237 frames). HOT: left whole. LOOPS: left alone inside their loops, shared
# outside them.
HOT = set("""glyph face_gl gt_mix lb_rect plat_ms plat_enc playing_now bk_preset selb_fn rl_ok recb_fn bk_fn ex_plat_enc
 arp_route ac_row ac_bit bkf_mask drum_hear_key arpk_on kk_mode_of kick_keys_page kkb_sel lat_bit vnl_lat bk_lat
 k2_hold ws_style cv_pset wave_col bk_plain pg_at pg_row pg_door pg_on slices_page rec_mod ex_plat_buttons""".split())
LOOPS = set("""tx_open text_w gt_long gt_decode cv_text2 key_tok gt_text cv_text_pr grp_hash wave_step arp_mask meter app_render
 ac_open lb_begin crt_blit grey_draw ovl_pad_bits pl_empty input cv_line cdj_picture kp_here text_ink sig_of wk_bits pg_parts of_has
 edx_sysex crc32_of split_tail_step pat_scan""".split())
# The engine's BRK_COLD functions that run about once a block all the same (0.3 a block and more, same measure): left whole.
EVERY_BLOCK = set("""slot_block mod_block svf_coef brk_fx_kick_eq_on kick_last dl_settings brk_fx_drums_dj brk_fx_brk_hz
 kick_wt_at bell_make kick_hit_load kick_lab_ms kick_pitch_hz kick_decay_ms brk_exp2f_c brk_tan_pi_c brk_log2f_c
 brk_decay_c brk_get_tempo brk_status""".split())
# (27 Dec 2026, the CUSTOMs') Run once a pass, a block or a message, not a sample, a column or a letter: the smallest code too, their loops left alone.
ONCE = set("input kx_hits dbl_hits edx_sysex".split()) if CUSTOM else set()
# The platform's (fm1-base, never changed here) that only answer a computer over USB: the crash report, the start's announcement, the backup, the
# restore. Treated as app/'s cold ones (26 Dec 2026: -368 B). The others stay the compiler's usual code: the start, the update, safe mode, the
# saves, the interrupts (all the cold ones: 528 B more, docs/notes/room-cores.md).
PLATFORM = set("log_frame log_line_send ann_send bu_end bu_frame bu_step bu_stop restore_rx rs_show rs_stage".split())
# The functions fm1.toml's stack_bounds names (a turn that turns another page's knob): a shared body that ends in one of them
# would be a function of its own inside their cycle, and the platform's stack check, that enters a cycle where Python's sets
# happen to begin, then failed one build in five on a name that changes at every build (24 Dec 2026): their calls stay put.
BOUNDED = set(re.findall(r'"(\w+)=\d+"', (re.search(r"^stack_bounds = \[(.*?)\]", (APP / "fm1.toml").read_text(), re.M | re.S)
                                          or re.match("()", "")).group(1)))
PREFIX = "ol_"


def sh(*cmd):
    r = subprocess.run([str(c) for c in cmd], capture_output=True, text=True)
    if r.returncode:
        raise SystemExit(f"outline_pass: {Path(str(cmd[0])).name} failed: {r.stderr[-600:]}")
    return r.stdout


# ------------------------------------------------------------------------------------------------ the IR

DEF = re.compile(r"^define [^@]*@([\w.$]+)\(")
REF = re.compile(r"@([\w.$]+)")
CALL = re.compile(r"\bcall [^@]*?@([\w.$]+)\(")


def functions(text):
    """{name: (its define line, its body's lines)}"""
    out, cur = {}, None
    for ln in text.split("\n"):
        m = DEF.match(ln)
        if m:
            cur = out[m.group(1)] = (ln, [])
        elif cur is not None:
            if ln == "}":
                cur = None
            else:
                cur[1].append(ln)
    return out


def app_functions(fns):
    """the functions app/ itself defines, and PLATFORM's (all the others are fm1-base's or felucca-bsp's: left alone)"""
    names = size_pass.app_names() | PLATFORM
    return {f for f in fns if f.split(".")[0] in names}


def register_args(*texts):
    """the functions whose arguments are all in registers (four words at most, none by value, no ...)"""
    ok, no = set(), set()
    for text in texts:
        for ln in text.split("\n"):
            if not ln.startswith(("define ", "declare ")):
                continue
            m = re.search(r"@([\w.$]+)\(", ln)
            if not m:
                continue
            i = j = m.end()
            depth = 1
            while depth:
                depth += (ln[j] == "(") - (ln[j] == ")")
                j += 1
            words, bad, d, cur, args = 0, False, 0, "", []
            for ch in ln[i:j - 1]:
                d += (ch in "([{<") - (ch in ")]}>")
                if ch == "," and not d:
                    args.append(cur.strip())
                    cur = ""
                else:
                    cur += ch
            for a in args + ([cur.strip()] if cur.strip() else []):
                if "byval" in a or "..." in a:
                    bad = True
                elif "*" in a or re.match(r"^(i1|i8|i16|i32|float)\b", a):
                    words += 1
                elif re.match(r"^\[(\d+) x i32\]", a):
                    words += int(re.match(r"^\[(\d+)", a).group(1))
                else:
                    bad = True                   # (64 bits, a structure: not worth a rule)
            (no if bad or words > 4 else ok).add(m.group(1))
    return ok - no


# ------------------------------------------------------------------------------------------------ the assembly

LINE = re.compile(r"^\s*([0-9a-f]+):\s+((?:[0-9a-f]{2} )+)\s*\t(.*)$")


class Tok:                                        # one instruction (a pack or a whole if-block counts as one)
    __slots__ = ("kind", "key", "size", "emit", "l0", "l1", "sp", "down", "own", "callee", "free", "text")
    # kind: L label, D directive, B branch, R leaves the function, C call, I any other, P touches rets, X never moved
    # free: rets is on the stack here, a call may be put in; down: it takes sp down (a frame, a register pushed)
    # own: it names something only its unit may


class Fn:                                         # unit: the unit it belongs to (a shared body: None when any may call it)
    __slots__ = ("code", "unit", "name", "sec", "toks", "lo", "hi")


SYMBOL = re.compile(r"[A-Za-z_.$][\w.$]*")
UNMERGED = re.compile(r"^\s*\.set\s+([\w.$]+),\s*(\.L_MergedGlobals[\w.]*)(?:\+(\d+))?$", re.M)   # (the usual code says it of each)
VARIABLE = re.compile(r"^(r\d+ = )\(?([A-Za-z_][\w.$]*)(?: ?\+ ?(\d+)\)?)?$")


def merged(blocks, text):
    """an instruction of a NO_MERGE code, the variable whose address it takes named as the usual code has it (it is named nowhere else)"""
    m = VARIABLE.match(text) if blocks else None
    if not m or m[2] not in blocks:
        return text
    block, at = blocks[m[2]]
    at += int(m[3] or 0)
    return f"{m[1]}({block} + {at})" if at else m[1] + block


class Code:
    """one compile of a unit: its assembly's lines, and each function's instructions with the bytes of the object"""
    def __init__(self, unit, n, sfile, ofile, internal, blocks=None):
        self.unit, self.n, self.blocks = unit, n, blocks       # blocks: {variable: (the usual code's block, where in it)}
        self.lines = Path(sfile).read_text().split("\n")
        made = {m.group(1) for ln in self.lines for m in [re.match(r"^([^\s:;]+):|^\s*\.(?:set|l?comm)\s+([^\s,]+)", ln)]
                if m and m.group(1)} | {m.group(1) for ln in self.lines for m in [re.match(r"^\s*\.(?:set|l?comm)\s+([^\s,]+)", ln)] if m}
        seen = {ln.split()[1] for ln in self.lines if ln.strip().startswith(".globl")}
        self.local = made - seen | internal | {b for b, _ in (blocks or {}).values()}       # the names only this unit may use
        dis, cur = {}, None
        for ln in sh(OBJDUMP, "-d", "-mcpu=r3", ofile).split("\n"):
            if ln.startswith("Disassembly of section "):
                cur = dis.setdefault(ln.split()[-1].rstrip(":"), [])
                continue
            m = LINE.match(ln)
            if m and not re.search(r"< \d+ : 0x", m.group(3)):    # (a jump table's entries: data)
                cur.append((int(m.group(1), 16), bytes(int(x, 16) for x in m.group(2).split())))
        rel, cur = collections.defaultdict(set), None
        for ln in sh(OBJDUMP, "-r", ofile).split("\n"):
            m = re.match(r"RELOCATION RECORDS FOR \[(?:\.rela(?=\.))?(.*?)\]", ln)
            if m:
                cur = m.group(1)
                continue
            m = re.match(r"^\s*([0-9a-f]+)[: ]\s*R_", ln)
            if m and cur:
                rel[cur].add(int(m.group(1), 16))
        self.fns, done = {}, {}                   # done: how far each section's instructions are read (.app_ram: many functions)
        sec, lo, items, first = None, 0, [], None
        for i, ln in enumerate(self.lines + ["\t.section\t.end"]):
            t = ln.strip()
            if t.startswith(".section") or t in (".text", ".data", ".bss"):
                if first is None:
                    first = i
                if sec and any(k == "I" for k, _, _ in items):
                    hi = i - 1
                    while hi > lo and not self.lines[hi].strip():
                        hi -= 1
                    f = Fn()
                    f.code, f.unit, f.sec, f.lo, f.hi = self, self.unit, sec, lo, hi
                    names = [t for k, t, _ in items if k == "L" and not t.startswith(".L")]
                    f.name = sec[6:] if sec.startswith(".text.") else names[0] if len(names) == 1 else sec
                    f.toks, done[sec] = self.tokens(sec, items, dis.get(sec, []), rel.get(sec, set()), done.get(sec, 0))
                    key = sec if sec.startswith(".text.") else f"{sec}:{names[0]}"
                    if key in self.fns:
                        raise SystemExit(f"outline_pass: {key} twice in the assembly")
                    self.fns[key] = f
                sec, lo, items = t.split()[1].split(",")[0] if t.startswith(".section") else t, i, []
                continue
            if sec is None or not t or t.startswith(";"):
                continue
            m = re.match(r"^([^\s:]+):", ln) if ln[0] not in " \t" else None
            if m:
                items.append(("L", m.group(1), i))
            elif t.startswith("."):
                items.append(("D", t, i))
            else:
                items.append(("I", merged(blocks, re.sub(r"\s+", " ", t.split(";")[0].strip())), i))
        assert all(n == len(dis.get(q, [])) for q, n in done.items()), done

    def rest(self):
        """everything that is no function: the data, their symbols"""
        out, p = [], 0
        for f in sorted(self.fns.values(), key=lambda f: f.lo):
            out += self.lines[p:f.lo]
            p = f.hi + 1
        return [re.sub(r"\s*;.*$", "", x) for x in out + self.lines[p:] if x.strip() and not x.strip().startswith(";")]

    def constants(self):
        """of rest(), what is read only (a NO_MERGE code lays its variables out otherwise, and only those: none of its lines is kept)"""
        out, on = [], False
        for ln in (ln.strip() for ln in self.rest()):
            if ln.startswith(".section") or ln in (".text", ".data", ".bss"):
                on = ".rodata" in ln or ".data.texts" in ln
            elif on and not ln.startswith((".local", ".comm", ".type", ".set")) and not re.match(r"\.size\s+[A-Za-z]", ln):
                out.append(ln)
        return out

    def tokens(self, sec, items, d, rel, di):
        out, i = [], 0
        while i < len(items):
            k, t, li = items[i]
            x = Tok()
            x.l0 = li
            x.callee, x.sp, x.down, x.own, x.free, x.emit = None, False, False, False, False, None
            if k in "LD":
                x.kind, x.key, x.size, x.l1, x.text = k, None, 0, li, t
                out.append(x)
                i += 1
                continue
            j, depth, raw, more, texts = i, 0, [], True, []
            while more:
                k2, t2, _ = items[j]
                assert k2 == "I", (sec, t, t2)
                j += 1
                texts.append(t2)
                if t2 == "}":
                    depth -= 1
                    more = depth > 0
                    continue
                if t2.startswith("} else"):
                    continue
                depth += t2.endswith("{")
                off, b = d[di]
                di += 1
                raw.append((t2, b, any(o in rel for o in range(off, off + len(b)))))
                more = depth > 0 or t2.endswith("#")
            x.l1, x.size, x.text = items[j - 1][2], sum(len(b) for _, b, _ in raw), " / ".join(texts)
            i = j
            whole = " ; ".join(t2 for t2, _, _ in raw)
            em = []
            for t2, b, symb in raw:
                if symb or "goto" in t2 or re.search(r"\bcall (?!r\d+$)", t2):
                    assert not t2.endswith("{"), (sec, t2)
                    em.append("\t" + t2)
                else:
                    em.append("\t.short\t" + ", ".join("0x%04x" % (b[q] | b[q + 1] << 8) for q in range(0, len(b), 2)))
            x.emit, x.key, x.sp = em, "\n".join(em), bool(re.search(r"\bsp\b", whole))
            x.down = bool(re.search(r"\[--sp\]|\bsp \+= -|\bsp = |\bsp \+= r", whole))
            x.own = any(q in self.local for ln in em if not ln.startswith("\t.short") for q in SYMBOL.findall(ln))
            one = len(raw) == 1
            if re.search(r"\bgoto \.L|\btb[bh]\b", whole):
                x.kind = "B"
            elif one and re.search(r"^rts$|\bpc\b.*=", whole):
                x.kind = "R"
            elif one and re.match(r"^goto [\w.$]+$", whole):
                x.kind, x.callee = "R", whole.split()[1]
            elif re.search(r"\brts\b|\bpc\b|\bgoto\b", whole):
                x.kind = "X"
            elif re.search(r"\bcall\b", whole):
                x.kind = "X" if not one or re.match(r"^call r\d+", whole) else "C"   # (an indirect call stays where it is:
                # base/tools/stack_depth.py finds its targets by the function it is in)
                m = re.match(r"^call (?!r\d+$)([A-Za-z_.][\w.$]*)$", whole)
                x.callee = m.group(1) if m else None
            elif re.search(r"\b(rets|reti|rete|retx|ssp|usp|psr|icfg|cli|sti|rti|rte|idle|csync|ssync|rep|swi|lock|testset|"
                           r"trigger|bkpt|hbkpt)\b", whole):
                x.kind = "P"
            else:
                x.kind = "I"
            if getattr(x, "callee", None) in BOUNDED:
                x.kind = "X"
            out.append(x)
        self.saved(out)
        return out, di

    @staticmethod
    def saved(toks):
        """.free: the meet over every way in"""
        at = {x.text: i for i, x in enumerate(toks) if x.kind == "L"}
        tab = {m for x in toks if x.kind == "D" for m in re.findall(r"\((\.L[\w.]+)-\.GJ", x.text)}
        state, work = {0: False}, [0]

        def put(i, v):
            if i < len(toks) and (i not in state or state[i] and not v):
                state[i] = v
                work.append(i)
        while work:
            i = work.pop()
            v, x = state[i], toks[i]
            if x.kind == "P":
                if re.search(r"\[--sp\] = \{?rets", x.text):
                    v = True
                elif re.search(r"\{rets.*\} = |^rets = ", x.text):
                    v = False
            if x.kind not in "LD":
                for m in re.findall(r"goto (\.L[\w.]+)", x.text):
                    put(at[m], v)
                if re.search(r"\btb[bh]\b", x.text):
                    for m in tab:
                        put(at[m], v)
                    continue
                if x.kind == "R" or x.kind == "B" and x.text.startswith("goto "):
                    continue
            put(i + 1, v)
        for i, x in enumerate(toks):
            x.free = state.get(i, False)


def in_loops(toks):
    """the tokens a loop goes through (they reach themselves again: Tarjan's components)"""
    n = len(toks)
    at = {x.text: i for i, x in enumerate(toks) if x.kind == "L"}
    tab = {at[m] for x in toks if x.kind == "D" for m in re.findall(r"\((\.L[\w.]+)-\.GJ", x.text)}
    succ = []
    for i, x in enumerate(toks):
        s = [i + 1]
        if x.kind not in "LD":
            s = [at[m] for m in re.findall(r"goto (\.L[\w.]+)", x.text)]
            if re.search(r"\btb[bh]\b", x.text):
                s += tab
            elif x.kind != "R" and not x.text.startswith("goto "):
                s.append(i + 1)
        succ.append([q for q in s if q < n])
    idx, low, on, st, c, out = [0] * n, [0] * n, [False] * n, [], 1, set()
    for r in range(n):
        if idx[r]:
            continue
        work = [(r, 0)]
        idx[r] = low[r] = c
        c += 1
        st.append(r)
        on[r] = True
        while work:
            v, k = work[-1]
            if k < len(succ[v]):
                work[-1] = (v, k + 1)
                w = succ[v][k]
                if not idx[w]:
                    idx[w] = low[w] = c
                    c += 1
                    st.append(w)
                    on[w] = True
                    work.append((w, 0))
                elif on[w]:
                    low[v] = min(low[v], idx[w])
            else:
                work.pop()
                if work:
                    low[work[-1][0]] = min(low[work[-1][0]], low[v])
                if low[v] == idx[v]:
                    comp = []
                    while True:
                        w = st.pop()
                        on[w] = False
                        comp.append(w)
                        if w == v:
                            break
                    if len(comp) > 1 or v in succ[v]:
                        out.update(comp)
    return out


# ------------------------------------------------------------------------------------------------ the shared bodies

def suffixes(a):
    """the stream's suffixes in order, and how much each shares with the one before (prefix doubling, Kasai)"""
    n = len(a)
    order = {v: i for i, v in enumerate(sorted(set(a)))}
    rank, k = [order[v] for v in a], 1
    sa = sorted(range(n), key=lambda i: rank[i])
    while True:
        key = [rank[i] * (n + 1) + (rank[i + k] + 1 if i + k < n else 0) for i in range(n)]
        sa.sort(key=key.__getitem__)
        new, r = [0] * n, 0
        for p, q in zip(sa, sa[1:]):
            r += key[p] != key[q]
            new[q] = r
        rank = new
        if r == n - 1 or k > 512:
            break
        k *= 2
    pos = [0] * n
    for i, s in enumerate(sa):
        pos[s] = i
    lcp, h = [0] * n, 0
    for i in range(n):
        if pos[i]:
            j = sa[pos[i] - 1]
            while i + h < n and j + h < n and a[i + h] == a[j + h]:
                h += 1
            lcp[pos[i]] = h
            h -= h > 0
        else:
            h = 0
    return sa, lcp


class Outliner:
    MAX, LEAST = 400, 2                           # a body's longest, its least gain (bytes)

    def __init__(self, fns, still, safe):
        self.seqs = [[f, list(f.toks)] for f in fns]
        self.still, self.safe = still, safe       # still: {id(function): None (all of it) or the tokens (ids) never moved}
        self.bodies, self.sp, self.made = [], set(), {}   # made: {a body's name: (its kind, its instructions, its unit)}, for Match

    def round(self):
        """the best sequences of this pass over the code, each kept once; bytes saved"""
        ids, stream, ref, toks, tgt, refs, uq = {}, [], [], [], [], [], -1
        for si, (f, tk) in enumerate(self.seqs):
            still = self.still.get(id(f), ()) if f.code else ()
            base, at, rf = len(stream), {}, collections.defaultdict(list)
            if still is not None:
                at = {x.text: i for i, x in enumerate(tk) if x.kind == "L"}
                for i, x in enumerate(tk):
                    if x.kind == "D":
                        for m in re.findall(r"\.L[\w.]+", x.text):
                            rf[m].append(-1)
                    elif x.kind in "BX":
                        for m in re.findall(r"goto (\.L[\w.]+)", x.text):
                            rf[m].append(base + i if x.kind == "B" else -1)
            for ti, x in enumerate(tk):
                g = rr = key = None
                if still is None or id(x) in still:
                    pass
                elif x.kind in "ICR":
                    key = (x.kind == "R", x.key, f.unit if x.own else None)
                elif x.kind == "L":
                    rr = rf.get(x.text, [])
                    if rr and -1 not in rr:
                        key = "L"
                elif x.kind == "B":
                    m = re.findall(r"goto (\.L[\w.]+)", x.text)
                    if len(m) == 1 and m[0] in at and not re.search(r"\btb[bh]\b|[{#]", x.text):
                        g = base + at[m[0]]
                        key = ("B", x.text.replace(m[0], "@%d" % (at[m[0]] - ti)))
                if key is None:
                    uq -= 1
                stream.append(ids.setdefault(key, len(ids)) if key is not None else uq)
                ref.append((si, ti))
                toks.append(x)
                tgt.append(g)
                refs.append(rr)
            uq -= 1
            stream.append(uq)
            ref.append((si, -1))
            toks.append(None)
            tgt.append(None)
            refs.append(None)
        n = len(stream)
        size = [0]
        for x in toks:
            size.append(size[-1] + (x.size if x else 0))
        sa, lcp = suffixes(stream)
        cands, st = [], [(0, 0)]                  # (length, the shorter one's, the run in the suffixes' order)
        for i in range(1, n + 1):
            h, lb = lcp[i] if i < n else 0, i - 1
            while st and st[-1][0] > h:
                ln, lb = st.pop()
                cands.append((ln, max(h, st[-1][0] if st else 0), lb, i - 1))
            if not st or st[-1][0] < h:
                st.append((h, lb))
        used = bytearray(n)
        free = [bool(x and x.free) for x in toks]

        def shape(p, ln):
            """None: can't be a body; else its kind (P plain, T ends with a call, R leaves the function, S calls inside),
            whether it touches sp, whether a branch goes to its end"""
            last = toks[p + ln - 1]
            if last.kind == "L" or toks[p].kind == "L":
                return None
            end = sp = down = False
            calls, ret = [], 0
            for q in range(p, p + ln):
                x = toks[q]
                if x.kind == "B":
                    if not p <= tgt[q] <= p + ln:
                        return None
                    end |= tgt[q] == p + ln
                elif x.kind == "C":
                    calls.append(x)
                elif x.kind == "R":
                    ret += 1
                sp |= x.sp or x.callee in self.sp
                down |= x.down
            if last.kind == "R" or ret and last.kind == "B" and last.text.startswith("goto "):
                return None if end else ("R", sp, False)
            if ret or down:                       # (a frame made in a body that comes back would be missed by stack_depth.py)
                return None
            if not calls:
                return "P", sp, end
            if last.kind == "C" and last.callee and len(calls) == 1 and not end:
                return "T", sp, False
            if sp or not all(x.callee and x.callee in self.safe for x in calls):
                return None
            return "S", False, end

        def places(ln, lo, hi, kind):
            out, last = [], -1
            for p in sorted(sa[lo:hi + 1]):
                if p < last or any(used[p:p + ln]) or kind != "R" and not all(free[p:p + ln]):
                    continue
                if any(r < p or r >= p + ln for q in range(p, p + ln) if refs[q] for r in refs[q]):
                    continue                      # a label of it reached from outside
                out.append(p)
                last = p + ln
            return out

        def gain(s, k, kind):
            return (k - 1) * s - 4 * k - {"R": 0, "T": 0, "P": 2, "S": 4}[kind]
        heap = []
        for ln, shorter, lo, hi in cands:
            p, got = sa[lo], 0
            for m in range(min(ln, self.MAX), shorter, -1):
                sh_ = shape(p, m)
                if sh_ is None:
                    continue
                s = size[p + m] - size[p]
                if gain(s, hi - lo + 1, sh_[0]) < self.LEAST:
                    break
                k = len(places(m, lo, hi, sh_[0]))
                if k > 1 and gain(s, k, sh_[0]) >= self.LEAST:
                    heap.append((-gain(s, k, sh_[0]), m, p, lo, hi, sh_))
                    got += 1
                if got >= 6:
                    break
        heapq.heapify(heap)
        cut, total, new = collections.defaultdict(list), 0, []
        while heap:
            _, ln, p, lo, hi, sh_ = heapq.heappop(heap)
            o = places(ln, lo, hi, sh_[0])
            if len(o) < 2:
                continue
            g = gain(size[p + ln] - size[p], len(o), sh_[0])
            if g < self.LEAST:
                continue
            if heap and -g > heap[0][0]:
                heapq.heappush(heap, (-g, ln, p, lo, hi, sh_))
                continue
            name = f"{PREFIX}{len(self.bodies) + len(new)}"
            saved = [all(free[q + z] for q in o) for z in range(ln)]
            body = toks[o[0]:o[0] + ln]
            unit = self.seqs[ref[o[0]][0]][0].unit if any(x.own for x in body) else None
            new.append((name, sh_, body, saved, unit))
            if sh_[1]:
                self.sp.add(name)
            for p in o:
                used[p:p + ln] = b"\1" * ln
                cut[ref[p][0]].append((ref[p][1], ln, name, sh_[0], unit))
            total += g
        for si, cs in cut.items():
            tk = self.seqs[si][1]
            for t, ln, name, kind, unit in sorted(cs, reverse=True, key=lambda c: c[0]):
                x = self.tok(("goto " if kind == "R" else "call ") + name, "R" if kind == "R" else "C", 4)
                x.callee, x.free, x.own, x.l0, x.l1 = name, tk[t].free, unit is not None, tk[t].l0, tk[t + ln - 1].l1
                tk[t:t + ln] = [x]
        for name, sh_, body, saved, unit in new:
            f = Fn()
            f.code, f.unit, f.name, f.sec, f.toks = None, unit, name, ".text." + name, None
            self.bodies.append(name)
            self.made[name] = sh_[0], body, unit
            self.seqs.append([f, self.wrap(name, sh_, body, saved)])
        return total

    @staticmethod
    def tok(text, kind, size, raw=None):
        x = Tok()
        x.kind, x.text, x.size, x.callee, x.l0, x.l1 = kind, text, size, None, -1, -1
        x.free = x.sp = x.down = x.own = False
        x.emit = [raw or "\t" + text]
        x.key = x.emit[0]
        return x

    def wrap(self, name, sh_, body, saved):
        """a body as it is called: P + rts; T its last call a goto; S rets kept on the stack; R as it is"""
        kind, _, end = sh_
        out, lab = [], {}
        for x in body:
            if x.kind == "L":
                lab[x.text] = f".L{name}_{len(lab)}"
        for x, sv in zip(body, saved):
            y = Tok()
            for s in Tok.__slots__:
                setattr(y, s, getattr(x, s))
            if x.kind == "L":
                y.text = lab[x.text]
                y.emit = [y.text + ":"]
            elif x.kind == "B":
                m = re.search(r"goto (\.L[\w.]+)", x.text).group(1)
                y.text = x.text.replace(m, lab.get(m, f".L{name}_end"))
                y.emit = ["\t" + y.text]
                y.key = y.text
            y.free = kind == "S" or kind == "R" and sv
            out.append(y)
        if end:
            e = self.tok(f".L{name}_end", "L", 0, f".L{name}_end:")
            e.key, e.free = None, kind == "S"
            out.append(e)
        if kind == "P":
            out.append(self.tok("rts", "R", 2, "\t.short\t0x0080"))
        elif kind == "T":
            c = out.pop()
            y = self.tok("goto " + c.callee, "R", 4)
            y.callee, y.own = c.callee, c.own
            out.append(y)
        elif kind == "S":
            out.insert(0, self.tok("[--sp] = rets", "P", 2, "\t.short\t0x0410"))
            out.append(self.tok("pc = [sp++]", "R", 2, "\t.short\t0x0400"))
        return out


class Match:
    """what a function would weigh once shared (27 Dec 2026, CUSTOM): its code covered as cheaply as can be by the bodies a first go has found, four
    bytes each. An estimate, for the choice of a code alone: the bodies are then looked for again from nothing"""
    def __init__(self, ol):
        self.bodies, self.ways, self.seen = ol.made, {}, {}
        for name, (kind, _, unit) in ol.made.items():
            way = self.ways
            for k in self.keys(self.whole(name), unit)[0]:
                way = way.setdefault(k, {})
            way[None] = way.get(None, False) or kind == "R"

    def whole(self, name):
        """a body's instructions, those of the bodies it calls in their places"""
        out = []
        for x in self.bodies[name][1]:
            out += self.whole(x.callee) if x.kind in "CR" and x.callee in self.bodies else [x]
        return out

    @staticmethod
    def keys(toks, unit):
        """what makes two instructions the same, a branch's by how far it goes (None: never shared); {a label's place: the branches to it}"""
        at = {x.text: i for i, x in enumerate(toks) if x.kind == "L"}
        to, out = collections.defaultdict(list), []
        for i, x in enumerate(toks):
            if x.kind in "BXD":
                for m in re.findall(r"\.L[\w.]+", x.text):
                    to[at.get(m, len(toks))].append(i if x.kind == "B" else -1)
        for i, x in enumerate(toks):
            m = re.findall(r"goto (\.L[\w.]+)", x.text) if x.kind == "B" and not re.search(r"\btb[bh]\b|[{#]", x.text) else ()
            out.append((x.kind == "R", x.key, unit if x.own else None) if x.kind in "ICR" else
                       (x.text.replace(m[0], "@"), at.get(m[0], len(toks)) - i) if len(m) == 1 else
                       "L" if x.kind == "L" and to[i] and -1 not in to[i] else None)
        return out, to

    def weigh(self, f):
        if id(f) not in self.seen:
            self.seen[id(f)] = self.keys(f.toks, f.unit)
        (keys, to), n = self.seen[id(f)], len(f.toks)
        cost = [0] * (n + 1)                      # (from each instruction to the end)
        for i in range(n - 1, -1, -1):
            cost[i] = cost[i + 1] + f.toks[i].size
            way, j, saved, lo, hi = self.ways, i, True, i, i
            while j < n and keys[j] is not None and keys[j] in way:
                way, saved = way[keys[j]], saved and f.toks[j].free
                if keys[j] == "L":
                    lo, hi = min(lo, *to[j]), max(hi, *to[j])
                j += 1
                if None in way and lo >= i and hi < j and (saved or way[None]):
                    cost[i] = min(cost[i], 4 + cost[j])
        return cost[0]


# ------------------------------------------------------------------------------------------------ written out

def text_of(f, toks, internal):
    """a function's assembly, its labels its own (each code numbers them alike)"""
    lines, out, p = f.code.lines, [], f.lo
    for x in toks:
        if x.emit is not None and x.l0 >= 0:
            out += lines[p:x.l0] + x.emit
            p = x.l1 + 1
    out += lines[p:f.hi + 1]
    out = [re.sub(r"\s*;.*$", "", ln) for ln in out]
    if f.code.n:
        mine = {x.text for x in f.toks if x.kind == "L" and x.text != f.name}
        out = [re.sub(r"\.[LG][\w.]+", lambda m: m.group(0) + f"v{f.code.n}" if m.group(0) in mine else m.group(0), ln)
               for ln in out]
    return [ln for ln in out if ln.strip() and not (ln.split()[0] == ".globl" and ln.split()[1] in internal)]


def write(path, unit, seqs=None, bodies=()):
    """a unit's assembly: the base code's file with each function from its own code, the shared bodies at its end"""
    out, p, base = [], 0, unit.codes[0]
    for sec, f0 in sorted(base.fns.items(), key=lambda kv: kv[1].lo):
        out += [ln for ln in base.lines[p:f0.lo] if ln.strip()]
        f = unit.chosen[sec]
        out += text_of(f, (seqs or {}).get(id(f), f.toks), unit.internal)
        p = f0.hi + 1
    out += [ln for ln in base.lines[p:] if ln.strip()]
    # (a text put in a section by name: the compiler prints the merge flags without the size its own assembler asks for)
    out = [re.sub(r'^(\s*\.section\s+[^,]+,"a)M?S?(w?",@progbits)$', r"\1\2", ln) for ln in out]
    for f, toks in bodies:
        out += [f'\t.section\t{f.sec},"ax",@progbits', f"\t.globl\t{f.name}", "\t.p2align\t1", f"\t.type\t{f.name},@function",
                f.name + ":"]
        for x in toks:
            out += x.emit
        out += [f".Lend_{f.name}:", f"\t.size\t{f.name}, .Lend_{f.name}-{f.name}"]
    Path(path).write_text("\n".join(out) + "\n")
    return out


def as_ir(path, asm, head):
    with open(path, "w") as f:
        f.write("\n".join(head) + "\n")
        for ln in asm:
            f.write('module asm "' + ln.replace("\\", "\\5C").replace('"', "\\22").replace("\t", "\\09") + '"\n')


class Unit:
    """a compile unit: the unity ("unity") or one of the engine's ("dsp_kick")"""
    def __init__(self, name, src, level, mid):
        self.name, self.src, self.level, self.midflags = name, src, level, mid

    def middle(self, work):
        """size_pass.py, then the middle end once; its functions visible (a second optimiser may not change what they take)"""
        sized, mid = (work / f"{self.name}{e}" for e in (".sized.ll", ".mid.ll"))
        said = sh(sys.executable, HERE / "size_pass.py", self.src, sized,
                  *([] if self.name == "unity" else [self.name.replace("_", "/", 1) + ".c"]))
        sh(CC, *BASE, self.level, *[z for f in self.midflags for z in ("-mllvm", f)],
           *([] if CODEGENS[0] is not None else ["-Xclang", "-emit-llvm-uselists"]), "-S", "-emit-llvm", sized, "-o", mid)
        self.ir = mid.read_text()
        return said

    def ready(self, work):
        """the code as the texts' pass left it, for the compiler and for the stack's count"""
        seen = work / f"{self.name}.seen.ll"
        self.fns = functions(self.ir)
        self.internal = {f for f, (d, _) in self.fns.items() if d.startswith("define internal ")}
        seen.write_text(re.sub(r"^define internal ", "define ", self.ir, flags=re.M) if CODEGENS[0] is not None else
                        re.sub(r"^\s*uselistorder [^\n]*\basm\b[^\n]*\n", "", self.ir, flags=re.M))   # (it can't read those back)
        doors = work / "doors.json"                              # (door_pass.py, the unity's: what each place of a door may reach)
        (work / f"{self.name}_ir.opt.ll").write_text(door_pass.seen(self.ir, json.loads(doors.read_text()))
                                                     if self.name == "unity" and doors.exists() else self.ir)    # (fm1.toml stack_check reads every *.opt.ll of the build)

    def jobs(self, work):
        for n, more in enumerate(CODEGENS):
            for ext in "os":
                yield [CC, *BASE, self.level, "-Xclang", "-disable-llvm-optzns",
                       *[z for f in (["-enable-ipra=0"] + more if more is not None else []) for z in ("-mllvm", f)],
                       "-c" if ext == "o" else "-S",
                       work / f"{self.name}.seen.ll", "-o", work / f"{self.name}.{n}.{ext}"]

    def read(self, work):
        blocks = {v: (b, int(at or 0)) for v, b, at in UNMERGED.findall((work / f"{self.name}.0.s").read_text())}
        self.codes = [Code(self.name, n, work / f"{self.name}.{n}.s", work / f"{self.name}.{n}.o", self.internal,
                           blocks if NO_MERGE in (more or ()) else None) for n, more in enumerate(CODEGENS)]
        rest, const = self.codes[0].rest(), self.codes[0].constants()
        for c in self.codes[1:]:
            if (c.constants() != const if c.blocks is not None else c.rest() != rest) or c.fns.keys() != self.codes[0].fns.keys():
                raise SystemExit(f"outline_pass: {self.name}: code {c.n} lays its data out otherwise")

    def choose(self, gone, still):
        """each function's code, and what of it is never moved"""
        self.gone = gone
        if self.name == "unity":
            hot, ours = size_pass.audio_path(self.ir.split("\n"), self.fns, size_pass.app_names()), app_functions(self.fns)
        else:                                     # (the engine: BRK_COLD alone, less what runs every block)
            at = dict(re.findall(r"^attributes (#\d+) = \{(.*)\}$", self.ir, re.M))
            hot, ours = set(), {f for f, (d, _) in self.fns.items() if f not in EVERY_BLOCK and
                                any("minsize" in at.get(a, "") for a in re.findall(r"#\d+", d))}
        self.chosen, self.cold = {}, []
        for sec, f in self.codes[0].fns.items():
            live = f.sec not in gone
            free = live and f.name in ours and f.name not in HOT and f.sec.startswith((".text.", ".app_ram"))
            cold = free and f.name not in hot and f.name not in LOOPS
            small = cold or free and f.name in ONCE
            g = min((c.fns[sec] for c in self.codes), key=lambda g: (sum(x.size for x in g.toks), g.code.n)) if small else f
            self.chosen[sec] = g
            if small and f.sec != ".app_ram":
                self.cold.append(sec)
            if not free or f.sec == ".app_ram":   # (a function kept in the RAM, packed at the start: no call out of it)
                still[id(g)] = None
            elif not cold:
                for g in (c.fns[sec] for c in self.codes) if small else (f,):
                    still[id(g)] = {id(g.toks[i]) for i in in_loops(g.toks)}
            self.size0 += sum(x.size for x in f.toks) if live else 0
            self.size1 += sum(x.size for x in g.toks) if live else 0

    size0 = size1 = 0


def dead(objs, out):
    """the sections nothing reaches, unit by unit: asked of the linker (each unit's own names are visible here, so one that
    two units use counts once: the other's copy is then left as it is)"""
    ld = out / "app_packed.ld"
    cmd = [LD, "--gc-sections", "--print-gc-sections", "--allow-multiple-definition", "--unresolved-symbols=ignore-all", "-e",
           "_start", "-T", ld if ld.exists() else HERE.parent / "base/device/app_packed.ld"]
    cmd += [o for o in (out / "crt0.o", out / "fm1_vec.o", out / "fm1_isr.o") if o.exists()] + objs + \
        [o for o in (out / "fm1_cpu1.o",) if o.exists()]
    r = subprocess.run([str(c) for c in cmd + ["-o", "/dev/null"]], capture_output=True, text=True)
    gone = {str(o): set() for o in objs}
    for m in re.finditer(r"emoving unused section '(.*?)' in file '(.*?)'", r.stderr):
        if m.group(2) in gone:
            gone[m.group(2)].add(m.group(1))
    if not any(gone.values()):
        raise SystemExit("outline_pass: the linker names no unused section: " + r.stderr[-300:])
    return [gone[str(o)] for o in objs]


def main():
    src, dst = Path(sys.argv[1]), Path(sys.argv[2])
    unit = sys.argv[3] if len(sys.argv) > 3 else None
    level = int(os.environ.get("OUTLINE", "3"))
    if level == 1:                                # (the very code of a build without this pass)
        MID.clear()
        CODEGENS[:] = [None]
    if not level:
        shutil.rmtree(dst.parent / "outline", ignore_errors=True)
        sys.stdout.write(sh(sys.executable, HERE / "size_pass.py", src, dst, *([unit] if unit else [])))
        return
    if unit:                                      # (made in the unity's turn)
        ready = src.parent.parent / "outline" / (src.stem + ".pass.ll")
        if not ready.exists() or ready.stat().st_mtime < src.stat().st_mtime:
            raise SystemExit(f"outline_pass: {ready.name}: not made with the unity's")
        shutil.copy(ready, dst)
        return
    t0 = time.time()
    out, work = dst.parent, dst.parent / "outline"
    shutil.rmtree(work, ignore_errors=True)
    work.mkdir()
    units = [Unit("unity", src, "-Oz", MID)]      # (then the engine's, those of this very build)
    units += [Unit(p.stem, p, "-O2", []) for p in sorted((out / "o2").glob("*.ll"))
              if not p.name.endswith((".pass.ll", ".opt.ll")) and p.stat().st_mtime > src.stat().st_mtime - 300]
    with ThreadPoolExecutor(int(os.environ.get("OUTLINE_JOBS", "0")) or min(4, os.cpu_count() or 1)) as ex:
        for said in ex.map(lambda u: u.middle(work), units):
            sys.stdout.write(said)
        if os.environ.get("TEXTS", "1") != "0" and (room_on.TEXTS if CUSTOM else room_on.TEXTS_PUBLIC) and CODEGENS[0] is not None:
            irs = {u.name: u.ir for u in units}
            asm = {x for p in (HERE.parent / "base/bsp/chip").glob("*.S") for x in re.findall(r"\w+", p.read_text())}
            sys.stdout.write(text_pass.run(irs, CC, [*BASE, "-Oz"], APP / "ui/tx_open.c", asm))
            for u in units:
                u.ir = irs[u.name]
        for u in units:
            u.ready(work)
        list(ex.map(lambda c: sh(*c), [c for u in units for c in u.jobs(work)]))
    for u in units:
        u.read(work)
    still = {}
    for u, gone in zip(units, dead([work / f"{u.name}.0.o" for u in units], out)):
        u.choose(gone, still)
    before = sum(u.size0 for u in units)
    chosen = before - sum(u.size1 for u in units)
    ol, total = None, 0
    for again in range(0 if level == 2 else 2 if CUSTOM else 1):
        if again:
            m = Match(ol)
            for u in units:
                for sec in u.cold:                # (as light: the one there is)
                    u.chosen[sec] = min([u.chosen[sec]] + [c.fns[sec] for c in u.codes], key=m.weigh)
            chosen = before - sum(sum(x.size for x in f.toks) for u in units for f in u.chosen.values() if f.sec not in u.gone)
        ol, total = Outliner([f for u in units for f in u.chosen.values()], still, register_args(*[u.ir for u in units])), 0
        while True:
            g = ol.round()
            total += g
            if g < 8:
                break
    for u in units:
        head = [ln for ln in u.ir.split("\n") if ln.startswith(("target datalayout", "target triple"))]
        asm = write(work / f"{u.name}.plain.s", u)
        if ol:
            seqs = {id(f): tk for f, tk in ol.seqs if f.code}
            asm = write(work / f"{u.name}.outlined.s", u, seqs,
                        [(f, tk) for f, tk in ol.seqs if not f.code and (f.unit or "unity") == u.name])
        as_ir(dst if u.name == "unity" else work / f"{u.name}.pass.ll", asm, head)
    (work / "chosen.txt").write_text("".join(f"{u.name} {f.code.n} {f.name}\n" for u in units for f in u.chosen.values()))
    for p in work.iterdir():                      # (~40 MB of what was only on the way)
        if re.search(r"\.(sized|mid|seen)\.ll$|\.[1-9]\.[os]$", p.name) and not os.environ.get("OUTLINE_KEEP"):
            p.unlink()
    gone = sorted((HOT | LOOPS | EVERY_BLOCK | PLATFORM) - {f for u in units for f in u.fns})
    if gone:                                      # (inlined, taken out of this build, or renamed: then its list to be put right)
        print("  ok    outline_pass: left whole by name, not in this build: " + " ".join(gone))
    print(f"  ok    outline_pass: {before} B of code in {len(units)} units: each cold function from the smallest of {len(CODEGENS)} "
          f"codes, {chosen} B less" + (f"; {len(ol.bodies)} shared bodies, {total} B less" if ol else "") + f" ({time.time() - t0:.0f} s)")


if __name__ == "__main__":
    main()
