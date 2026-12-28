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
# (27 Dec 2026, the CUSTOMs') A register that holds one address all the time the UI runs: r15 = W15 + 8,192, W15 a 16 KB block of SRAM where the UI's
# most used variables are put side by side. "r0 = set" is 6 bytes (the address whole in the instruction), "r0 = r15 + 1200" 4, "r0 = r15" 2: the same
# value. Only in the functions of app/ that nothing but the main loop runs (size_pass.audio_path: none of the others can reach one of them): none of
# them uses r15 for itself (KEPT, a switch of the compiler; the interrupts, the engine and the platform use it as they like and give it back, as the calling
# convention wants), and the platform enters them by a door that sets it (w15_NAME). tools/outline_check.py follows it in the linked image.
KEPT, BLOCK = "-pi32v2-fixed-r15", "W15"
R15 = CUSTOM and room_on.R15 and os.environ.get("OUTLINE_R15", "1") == "1"
R15_ROOM, R15_AT = 16380, 8192
NEAR = CUSTOM and room_on.NEAR and os.environ.get("OUTLINE_NEAR", "1") == "1"     # (class Near)
if R15:
    CODEGENS[1:] = [more + [KEPT] for more in CODEGENS[1:]] + [[KEPT]]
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


def register_args(*texts, count=None):
    """the functions whose arguments are all in registers (four words at most, none by value, no ...); count: takes how many words each has"""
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
            if count is not None:
                count[m.group(1)] = 4 if bad else min(4, words)
    return ok - no


# ------------------------------------------------------------------------------------------------ the assembly

LINE = re.compile(r"^\s*([0-9a-f]+):\s+((?:[0-9a-f]{2} )+)\s*\t(.*)$")


class Tok:                                        # one instruction (a pack or a whole if-block counts as one)
    __slots__ = ("kind", "key", "size", "emit", "l0", "l1", "sp", "down", "own", "callee", "free", "text", "was")
    # was: its assembly before R15 had it shorter (None: the same)
    # kind: L label, D directive, B branch, R leaves the function, C call, I any other, P touches rets, X never moved
    # free: rets is on the stack here, a call may be put in; down: it takes sp down (a frame, a register pushed)
    # own: it names something only its unit may


class Fn:                                         # unit: the unit it belongs to (a shared body: None when any may call it)
    __slots__ = ("code", "unit", "name", "sec", "toks", "lo", "hi", "drop")
    # drop: {a line the code does without: what the plain code has there}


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


class Unlike(Exception):
    """(28 Dec 2026) the assembler made one instruction of two ([r0+0] = r4, r0 += 4: [r0++=4] = r4), so the bytes can't be told line by line"""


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
                    f.code, f.unit, f.sec, f.lo, f.hi, f.drop = self, self.unit, sec, lo, hi, {}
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
        # (28 Dec 2026) the assembler makes one instruction of two ([r0+0] = r4, r0 += 4: [r0++=4] = r4): told by how many the object has
        ins = [q for q, (k, t, _) in enumerate(items) if k == "I" and t != "}" and not t.startswith("} else")]
        two = {a for a, b in zip(ins, ins[1:]) if b == a + 1 and (m := re.match(r"\[(r\d+)\+0\] = r\d+$", items[a][1]))
               and items[b][1] == m[1] + " += 4"}
        if len(ins) - len(two) != len(d) - di:
            two = set()
        while i < len(items):
            k, t, li = items[i]
            x = Tok()
            x.l0 = li
            x.callee, x.sp, x.down, x.own, x.free, x.emit, x.was = None, False, False, False, False, None, None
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
                if j - 1 in two:
                    t2 += " ; " + items[j][1]
                    j += 1
                if di >= len(d):
                    raise Unlike(sec)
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
            return (k - 1) * s - 4 * k - {"R": near, "T": near, "P": 2, "S": 4}[kind]
        near = -4 if NEAR else 0                  # (Near takes back some of what a body and its jumps cost: measured from -6 to 2)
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
        x.kind, x.text, x.size, x.callee, x.l0, x.l1, x.was = kind, text, size, None, -1, -1, None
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


# ------------------------------------------------------------------------------------------------ where the functions lie

class Near:
    """(28 Dec 2026, the CUSTOMs') The functions of a unit and its shared bodies in one section, in an order of our own. A `goto X` that ends one is not
    needed when X comes right after it (4 bytes; a block that ends so is first put last in its function, if nothing falls into or out of it); a goto
    that stays is 2 bytes instead of 4 within 2 KB; and two of them that end alike, one jumps into the other's end, if 2 bytes are less.
    The instructions run are the same, but for a goto less, or one more. The hot functions (`still`) keep their code whole: only what they jump to
    comes nearer"""
    REACH = 1950                                  # (bytes: a goto's 2,048, some left for a branch that comes out longer)

    def __init__(self, unit, seqs, still, gone):
        self.unit, self.out = unit, {}
        self.fs = [(f, tk) for f, tk in seqs if (f.unit or "unity") == unit and f.sec.startswith(".text.") and f.sec not in gone]
        self.at = {f.name: i for i, (f, _) in enumerate(self.fs)}
        kept = [still.get(id(f), ()) if f.code else () for f, _ in self.fs]
        self.head, self.segs, self.tail, first = [], [], [], []
        for f, tk in self.fs:
            a, b = 0, len(tk)
            while a < b and tk[a].kind in "LD":
                a += 1
            while b > a and tk[b - 1].kind in "LD":
                b -= 1
            self.head.append(tk[:a])
            self.tail.append(tk[b:])
            self.segs.append(self.cut(tk[a:b]))
            first.append(not any(re.match(r"\.p2align\s+([2-9]|1\d)", x.text) for x in tk[:a]))
        self.chain(kept, first)
        self.code = [[x for sg in segs for x in sg] for segs in self.segs]
        self.size = [sum(x.size for x in c) - (4 if i in self.next else 0) for i, c in enumerate(self.code)]
        self.ends(kept)
        self.order()
        self.join()

    @staticmethod
    def cut(tk):
        """its pieces, each up to an instruction that never goes on to the next (a jump by a table: the table with it)"""
        out, i = [[]], 0
        while i < len(tk):
            x = tk[i]
            out[-1].append(x)
            i += 1
            table = x.kind == "B" and re.match(r"tb[bh]\b", x.text)
            while table and i < len(tk) and (tk[i].kind == "D" or tk[i].kind == "L" and ".GJ" in tk[i].text):
                out[-1].append(tk[i])
                i += 1
            if table or x.kind == "R" or x.kind == "B" and x.text.startswith("goto "):
                out.append([])
        return out if out[-1] else out[:-1]

    def goes(self, x):
        return self.at.get(x.callee) if x.kind == "R" and x.callee else None

    def chain(self, kept, first):
        """.next: {a function: the one put right after it, where it goes at its end}"""
        ways, to = [{} for _ in self.fs], collections.defaultdict(list)
        for i, segs in enumerate(self.segs):
            for k, sg in enumerate(segs) if sum(map(len, segs)) > 1 else ():      # (a function of nothing has no name in the stacks' check)
                t, last = self.goes(sg[-1]), k == len(segs) - 1
                if t is not None and t != i and first[t] and (last or k and kept[i] == ()):
                    ways[i][t] = k
        for i, w in enumerate(ways):
            for t in w:
                to[t].append(i)
        self.next = nxt = {}

        def round_(i, t):                         # (t leads back to i)
            while t in nxt and t != i:
                t = nxt[t]
            return t == i

        def find(t, seen):
            for i in sorted(to[t], key=lambda i: (ways[i][t] != len(self.segs[i]) - 1, len(ways[i]), i)):
                if i not in nxt and not round_(i, t):
                    nxt[i] = t
                    return True
            for i in to[t]:
                if i in seen or i not in nxt:
                    continue
                seen.add(i)
                was = nxt.pop(i)
                if not round_(i, t):
                    nxt[i] = t
                    if find(was, seen):
                        return True
                nxt[i] = was
            return False
        for t in sorted(to, key=lambda t: (len(to[t]), t)):
            find(t, set())
        for i, t in nxt.items():
            self.segs[i].append(self.segs[i].pop(ways[i][t]))

    def ends(self, kept):
        """.last: of each function, each instruction that leaves it: (its place in the code, its offset, [(the place where the end that starts there
        starts, its offset, its bytes, its number: the same instructions, the same number; whether it may be taken out)], whether it falls into the
        next function, the function it goes to)"""
        self.last, ids = [], {}
        for i, c in enumerate(self.code):
            off, out = [0], []
            for x in c:
                off.append(off[-1] + x.size)
            for k, x in enumerate(c):
                if x.kind != "R":
                    continue
                ways, z, number, free, j = [], 0, 0, kept[i] is not None, k
                while j >= 0 and (j == k or c[j].kind in "ICPL") and not c[j].down:
                    if c[j].kind == "L":
                        free = False              # (something goes there)
                    else:
                        z += c[j].size
                        number = ids.setdefault((number, c[j].key), len(ids) + 1)
                        free = free and not (kept[i] and id(c[j]) in kept[i])
                        ways.append((j, off[j], z, number, free))
                    j -= 1
                out.append((k, off[k], ways, i in self.next and k == len(c) - 1, self.goes(x)))
            self.last.append(out)

    def order(self):
        """the functions one after the other: each time, of those that have an end, or a function gone to, in common with the last 2 KB, the one with
        the most of them a byte, the rare ones first"""
        heads = set(range(len(self.fs))) - set(self.next.values())
        chains = []
        for i in sorted(heads):
            chains.append([i])
            while chains[-1][-1] in self.next:
                chains[-1].append(self.next[chains[-1][-1]])
        who, ends, size, holds = collections.defaultdict(set), [], [], []
        for c, ch in enumerate(chains):
            q, e, h = 0, [], []
            for i in ch:
                h.append((i, q))
                who["f", i].add(c)
                for _, o, ways, falls, t in self.last[i]:
                    e.append((q + o, ways, falls, t))
                    for _, _, z, number, _ in ways:
                        if z > 2:
                            who[number].add(c)
                    if t is not None:
                        who["f", t].add(c)
                q += self.size[i]
            ends.append(e)
            size.append(q)
            holds.append(h)
        worth = {k: 1 / (len(w) - 1) if len(w) > 1 else 0 for k, w in who.items()}
        left, p, seen, wait, self.line = set(range(len(chains))), 0, {}, collections.defaultdict(list), []
        while left:
            near = set()
            for k, e in list(seen.items()):
                if p - e > self.REACH:
                    del seen[k]
                else:
                    near |= who[k] & left
            best = None
            for c in sorted(near) or sorted(left):
                s = 0 if near else -size[c]
                for o, ways, falls, t in ends[c] if near else ():
                    b = 0
                    for _, _, z, number, free in () if falls else ways:
                        if z > 2:
                            e = seen.get(number)
                            if e is None:
                                break
                            if free and p + o - e < self.REACH:
                                b = max(b, (z - 2) * worth[number])
                    if t is not None and not falls and p + o - seen.get(("f", t), -9999) < self.REACH:
                        b = max(b, 2 * worth["f", t])
                    s += b
                s += sum(2 * worth["f", i] for i, q in holds[c] for e in wait[i] if p + q - e < self.REACH) if near else 0
                if best is None or s / (size[c] + 1) > best[0]:
                    best = s / (size[c] + 1), c
            c = best[1]
            left.discard(c)
            self.line += chains[c]
            for i, q in holds[c]:
                seen["f", i] = p + q
            for o, ways, falls, t in ends[c]:
                seen.update((number, p + o) for _, _, z, number, _ in ways if z > 2)
                if t is not None and not falls:
                    wait[t].append(p + o)
                    seen["f", t] = max(seen.get(("f", t), 0), p + o)
            p += size[c]

    def label(self, i, j):
        """a name for the place j of the function i's code (its first one: where it begins)"""
        if (i, j) not in self.names:
            self.names[i, j] = f".Lnear_{len(self.names)}"
        return self.names[i, j]

    def join(self):
        """each end that is there already, less than 2 KB before: a goto there"""
        self.names, start, p, seen, new = {}, {}, 0, {}, {}
        for i in self.line:
            start[i] = p
            p += self.size[i]
        self.gain = 4 * len(self.next)
        for i in self.line:
            for k, o, ways, falls, t in self.last[i]:
                got, from_ = 0, None
                for j, off, z, number, free in ways:
                    e = seen.get(number)
                    if e is None:
                        break
                    if free and z - 2 > got and start[i] + off - e[0] < self.REACH and not falls:
                        got, from_, to = z - 2, j, e[1:]
                if got <= 2 and t is not None and abs(start[t] - start[i] - o) < self.REACH and not falls:
                    got, from_, to = 2, k, (t, 0)
                if got:
                    new[i, from_] = k, self.label(*to)
                    self.gain += got
                for j, off, z, number, _ in ways:
                    if from_ is None or j <= from_:
                        seen[number] = start[i] + off, i, j
        for i, (f, _) in enumerate(self.fs):
            out, c, j = list(self.head[i]), self.code[i], 0
            while j < len(c):
                if (i, j) in self.names:
                    out.append(Outliner.tok(self.names[i, j], "L", 0, self.names[i, j] + ":"))
                if (i, j) in new:
                    k, name = new[i, j]
                    out.append(Outliner.tok("goto " + name, "R", 2))
                    j = k + 1
                    continue
                if j < len(c) - 1 or i not in self.next:
                    out.append(c[j])
                j += 1
            self.out[id(f)] = out + self.tail[i]

    def text(self, internal):
        out = [f'\t.section\t.text.{self.unit}_near,"ax",@progbits']
        for i in self.line:
            f = self.fs[i][0]
            if f.code:
                out += relabel(f, [ln for x in self.out[id(f)] for ln in x.emit or f.code.lines[x.l0:x.l1 + 1]], internal)
            else:
                out += body(f, self.out[id(f)])[1:]
        return out


# ------------------------------------------------------------------------------------------------ written out

def relabel(f, out, internal):
    """a function's assembly, its labels its own (each code numbers them alike)"""
    out = [re.sub(r"\s*;.*$", "", ln) for ln in out]
    if f.code.n:
        mine = {x.text for x in f.toks if x.kind == "L" and x.text != f.name}
        out = [re.sub(r"\.[LG][\w.]+", lambda m: m.group(0) + f"v{f.code.n}" if m.group(0) in mine else m.group(0), ln)
               for ln in out]
    return [ln for ln in out if ln.strip() and not (ln.split()[0] == ".globl" and ln.split()[1] in internal)]


def body(f, toks):
    """a shared body's assembly"""
    return [f'\t.section\t{f.sec},"ax",@progbits', f"\t.globl\t{f.name}", "\t.p2align\t1", f"\t.type\t{f.name},@function", f.name + ":"] + \
        [ln for x in toks for ln in x.emit] + [f".Lend_{f.name}:", f"\t.size\t{f.name}, .Lend_{f.name}-{f.name}"]


def text_of(f, toks, internal, plain=False):
    """a function's assembly; plain: its addresses whole, r15 as if nobody had it"""
    lines, out, p = f.code.lines, [], f.lo

    def between(lo, hi):
        return [z for i in range(lo, hi) for z in ((f.drop[i] if plain else ()) if i in f.drop else (lines[i],))]
    for x in toks:
        if x.emit is not None and x.l0 >= 0:
            out += between(p, x.l0) + (x.was if plain and x.was else x.emit)
            p = x.l1 + 1
    out += between(p, f.hi + 1)
    return relabel(f, out, internal)


def write(path, unit, seqs=None, bodies=(), plain=False, near=None):
    """a unit's assembly: the base code's file with each function from its own code, the shared bodies at its end (near: those it orders after them)"""
    out, p, base = [], 0, unit.codes[0]
    for sec, f0 in sorted(base.fns.items(), key=lambda kv: kv[1].lo):
        out += [ln for ln in base.lines[p:f0.lo] if ln.strip()]
        f = unit.chosen[sec]
        if not near or id(f) not in near.out:
            out += text_of(f, (seqs or {}).get(id(f), f.toks), unit.internal, plain)
        p = f0.hi + 1
    out += [ln for ln in base.lines[p:] if ln.strip()]
    # (a text put in a section by name: the compiler prints the merge flags without the size its own assembler asks for)
    out = [re.sub(r'^(\s*\.section\s+[^,]+,"a)M?S?(w?",@progbits)$', r"\1\2", ln) for ln in out]
    if unit.block:
        out = unit.block.data(out) + ([] if plain else unit.block.doors())
    for f, toks in bodies:
        if not near or id(f) not in near.out:
            out += body(f, toks)
    out += near.text(unit.internal) if near else []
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
        if R15 and self.name == "unity":
            self.apart(seen)
        doors = work / "doors.json"                              # (door_pass.py, the unity's: what each place of a door may reach)
        (work / f"{self.name}_ir.opt.ll").write_text(door_pass.seen(self.ir, json.loads(doors.read_text()))
                                                     if self.name == "unity" and doors.exists() else self.ir)    # (fm1.toml stack_check reads every *.opt.ll of the build)

    ZERO = re.compile(r"^@([\w.$]+) = internal (?:unnamed_addr )?global (.*) (?:zeroinitializer|0|null|false|0\.0+e\+00), align \d+$")

    HELD = re.compile(r"^@([\w.$]+) = internal (?:unnamed_addr )?global (i\d+|float|\[\d+ x (?:i\d+|float)\]) (?!zeroinit).*, align \d+$")

    def apart(self, seen):
        """the variables the audio interrupt never names (size_pass.audio_path), each on its own: no code may count on what stands beside it, so R15's
        block orders them as it likes. Nobody's in the IR; Block.data gives them their place. {name: (its size, its alignment, what it holds at
        the start: its assembly, None: zeros)}: from their code"""
        text, s = seen.read_text(), seen.with_suffix(".apart.s")
        sh(CC, *BASE, self.level, "-Xclang", "-disable-llvm-optzns", "-mllvm", NO_MERGE, "-S", seen, "-o", s)
        room = {m[1]: (int(m[2]), int(m[3]), None) for m in re.finditer(r"^\s*\.comm\s+([\w.$]+),(\d+),(\d+)$", s.read_text(), re.M)}
        room |= {v: o[:3] for v, o in objects(s.read_text().split("\n")).items() if o[3] == ".data"}
        s.unlink()
        hot = size_pass.audio_path(self.ir.split("\n"), self.fns, size_pass.app_names())
        named = {r for f in hot for ln in self.fns[f][1] for r in REF.findall(ln)}
        self.alone, out = {}, []
        for ln in text.split("\n"):
            m = self.ZERO.match(ln) or self.HELD.match(ln)
            if m and m[1] in room and m[1] not in named and "@" not in ln[1:]:
                self.alone[m[1]] = room[m[1]]
                ln = f"@{m[1]} = external global {m[2]}, align {room[m[1]][1]}"
            out.append(ln)
        seen.write_text("\n".join(out))

    alone = {}

    def jobs(self, work):
        for n, more in enumerate(CODEGENS):
            for ext in "os":
                yield [CC, *BASE, self.level, "-Xclang", "-disable-llvm-optzns",
                       *[z for f in (["-enable-ipra=0"] + more if more is not None else []) for z in ("-mllvm", f)],
                       "-c" if ext == "o" else "-S",
                       work / f"{self.name}.seen.ll", "-o", work / f"{self.name}.{n}.{ext}"]

    def read(self, work):
        blocks = {v: (b, int(at or 0)) for v, b, at in UNMERGED.findall((work / f"{self.name}.0.s").read_text())}
        self.codes = []
        for n, more in enumerate(CODEGENS):
            try:
                self.codes.append(Code(self.name, n, work / f"{self.name}.{n}.s", work / f"{self.name}.{n}.o", self.internal,
                                       blocks if NO_MERGE in (more or ()) else None))
            except Unlike as e:
                if not n:
                    raise
                print(f"  ok    outline_pass: {self.name}: code {n} left out, {e}: two of its lines are one instruction")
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
            may = [c.fns[sec] for c in self.codes]
            if self.block and sec in self.block.ui:   # (the usual code, or the usual code without r15)
                f = f if self.block.keeps(f) else may[-1]
                may = [g for g in may if self.block.keeps(g)]
            g = min(may, key=lambda g: (sum(x.size for x in g.toks), g.code.n)) if small else f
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
    block = None


REG = re.compile(r"(?<![\w.])r(\d+)(?:(?:-|_)r(\d+))?(?!\d)")
ACCESS = re.compile(r"^(?:(r\d+) = ([bh]?)\[(r\d+)(?:\+(\d+))?\]( \([us]\))?|([bh]?)\[(r\d+)(?:\+(\d+))?\] = (r\d+))$")


def mentions(text):
    """the registers an instruction names (r7-r4: all four; r1_r0: both)"""
    out = set()
    for a, b in REG.findall(text):
        a, b = int(a), int(b or a)
        out |= set(range(min(a, b), max(a, b) + 1))
    return out


def defines(x):
    """the register a lone instruction gives a new value, not reading it: "r3 = .." (None: any other)"""
    m = re.match(r"^r(\d+) = (.*)$", x.text) if x.kind == "I" and " / " not in x.text and "#" not in x.text else None
    return int(m[1]) if m and "++" not in m[2] and int(m[1]) not in mentions(m[2]) else None


def flow(toks):
    """the tokens each one may go on to; None past the end of what is known (it leaves the function, or a jump table's)"""
    at = {x.text: i for i, x in enumerate(toks) if x.kind == "L"}
    tab = [at[m] for x in toks if x.kind == "D" for m in re.findall(r"\((\.L[\w.]+)-\.GJ", x.text)]
    out = []
    for i, x in enumerate(toks):
        s = [i + 1]
        if x.kind not in "LD":
            s = [at[m] for m in re.findall(r"goto (\.L[\w.]+)", x.text)]
            if re.search(r"\btb[bh]\b", x.text):
                s += tab
            elif x.kind == "R" or x.kind == "X" and re.search(r"\b(rts|pc|goto)\b", x.text):
                s += [None] + ([i + 1] if x.kind == "X" else [])
            elif not x.text.startswith("goto "):
                s.append(i + 1)
        out.append([q if q is not None and q < len(toks) else None for q in s])
    return out


def objects(lines):
    """the objects of a unit's assembly that hold something at the start: {name: (its size, its alignment, its lines, its section, its first line and the
    one after its last)}"""
    out, sec, align, name, at = {}, None, 1, None, 0
    for i, ln in enumerate(lines):
        t = re.sub(r"\s*;.*$", "", ln).strip()
        m = re.match(r"([\w.$]+):$", t)
        if t.startswith(".section") or t in (".text", ".data", ".bss"):
            sec, align, name = t.split()[1].split(",")[0] if t.startswith(".section") else t, 1, None
        elif t.startswith(".p2align"):
            align = 1 << int(t.split()[1])
        elif m:
            name, at = m[1], i
        elif t.startswith(".size") and name and t.startswith(f".size\t{name}, ") and t.split()[-1].isdigit():
            out[name] = int(t.split()[-1]), align, [re.sub(r"\s*;.*$", "", x) for x in lines[at + 1:i] if x.strip()], sec, at, i + 1
            name, align = None, 1
    return out


class Block:
    """R15's variables, side by side in .data, and what the UI's functions make of it. With them (28 Dec 2026) the smallest tables the UI names most, and
    the numbers its code gives whole four times and more (6 bytes each: "r0 = [r15+40]" is 4)"""
    NUMBER = re.compile(r"^r(\d+) = (-?\d+)$")
    ADDRESS = re.compile(r"^r(\d+) = \(?([A-Za-z_.][\w.$]*)(?: ?\+ ?(\d+)\)?)?$")

    def __init__(self, unit, gone):
        self.unit, app = unit, size_pass.app_names()
        hot = size_pass.audio_path(unit.ir.split("\n"), unit.fns, app)
        base, self.args = unit.codes[0], {}
        regs = register_args(unit.ir, count=self.args)
        self.ui = {sec for sec, f in base.fns.items() if f.name.split(".")[0] in app and f.name not in hot
                   and f.sec not in gone and f.sec.startswith(".text.")}
        names = {base.fns[sec].name for sec in self.ui}
        room = {m[1]: (int(m[2]), int(m[3] or 1), None) for ln in base.lines for m in [re.match(r"\s*\.comm\s+([\w.$]+),(\d+)(?:,(\d+))?", ln)] if m} | unit.alone
        # (what the crash's screen draws with stays in the flash, where a wild write can't reach it: the faces' records)
        early = size_pass.before_unpack(unit.ir.split("\n"), unit.fns)
        named, number = collections.Counter(), collections.Counter()
        for sec in self.ui:
            for x in base.fns[sec].toks:
                if x.kind == "I" and x.size == 6:
                    named.update(m[2] for m in [self.ADDRESS.match(x.text)] if m)
                    number.update(int(m[2]) & 0xffffffff for m in [self.NUMBER.match(x.text)] if m)
        for v, (z, al, held, sec, _, _) in objects(base.lines).items():
            if sec == ".data" or sec.startswith(".rodata") and v not in early and self.TABLE * named[v] >= z and "L.str" not in "".join(held):
                room[v] = z, al, held
        uses, first, self.room, wish = collections.Counter(), collections.Counter(), room, []
        for sec in self.ui:
            for x in base.fns[sec].toks:
                m = self.ADDRESS.match(x.text) if x.kind == "I" and x.size == 6 else None
                if m and m[2] in room:
                    uses[m[2]] += 1
                    first[m[2], int(m[3] or 0)] += 1
            self.fold(base.fns[sec], wish)
        for v, n in number.items():
            if n >= self.OFTEN:
                room[f"w15k_{v:08x}"] = 4, 4, [f"\t.long\t{v}"]
                wish.append((f"w15k_{v:08x}", 2 * n, [("", 0)]))
        size, left = {v: room[v][0] for v in uses | collections.Counter(w[0] for w in wish)}, R15_ROOM
        self.wish = wish, first, size
        near, far, here = self.arrange(wish, first, size)
        while True:                               # (what gives the most a byte; as much as its reach takes, on both sides of the nearest)
            took, rest = [], left - far
            for v in sorted(set(uses) - set(near), key=lambda v: (-uses[v] / size[v], v)):
                if room[v][1] <= 16 and size[v] <= rest:
                    took.append(v)
                    rest -= size[v]
            under, low = [], here
            for v in sorted(took, key=lambda v: (-size[v], v)):
                if low + size[v] + 15 & -16 <= R15_AT - 16:
                    low += size[v] + 15 & -16
                    under.append(v)
            at, self.at = 0, {}
            for v in under + [None] + sorted(set(took) - set(under), key=lambda v: (-room[v][1], -size[v], v)):
                if v is None:
                    at = at + 15 & -16
                    self.start = R15_AT - at - here
                    self.at |= {w: at + k for w, k in near.items()}
                    at += far
                    continue
                self.at[v] = at + room[v][1] - 1 & -room[v][1]
                at = self.at[v] + size[v]
            if self.start >= 0 and self.start + at <= R15_AT + 8192:
                break
            left -= 64
        self.at = {v: self.start + k for v, k in self.at.items()}
        self.top = max((k for k in first if self.at.get(k[0], -1) + k[1] == R15_AT), default=(min(near), here - near[min(near)]))   # (the address r15 holds, for its door)
        self.size, self.uses = self.start + at, sum(uses[v] for v in self.at)
        # who enters the UI from outside: by a door
        self.enter = set()
        for sec, f in (kv for c in unit.codes for kv in c.fns.items()):
            if sec in self.ui or f.sec in gone:
                continue
            for x in f.toks:
                for ln in x.emit or ():
                    for q in () if ln.startswith("\t.short") else SYMBOL.findall(ln):
                        if q in names:
                            if not re.search(r"\b(call|goto) " + re.escape(q) + r"$", ln.strip()) or q not in regs:
                                raise SystemExit(f"outline_pass: {f.name} enters {q} by no door: {ln.strip()}")
                            self.enter.add(q)
                            x.was = x.was or list(x.emit)
                            x.emit = [re.sub(rf"\b{re.escape(q)}$", "w15_" + q, z) for z in x.emit]
                            x.key = "\n".join(x.emit)
                            if x.callee == q:
                                x.callee = "w15_" + q
        self.kept = {id(c.fns[sec]) for sec in self.ui for c in unit.codes if not any(15 in mentions(x.text) for x in c.fns[sec].toks if x.kind not in "LD")}
        for sec in self.ui:
            for c in unit.codes:
                for x in c.fns[sec].toks:
                    self.shorter(x)
                self.fold(c.fns[sec])

    TABLE, OFTEN = 2, 6

    def shorter(self, x):
        m = self.NUMBER.match(x.text) if x.kind == "I" and x.size == 6 else None
        k = self.at.get(f"w15k_{int(m[2]) & 0xffffffff:08x}", 99999) - R15_AT if m else 99999
        if -1024 <= k <= 1020:
            x.was, x.size, x.emit = list(x.emit), 4, [f"\tr{m[1]} = [r15+{k}]"]
            x.key = x.emit[0]
        m = self.ADDRESS.match(x.text) if x.kind == "I" and x.size == 6 else None
        if not m or m[2] not in self.at:
            return
        k = self.at[m[2]] + int(m[3] or 0) - R15_AT
        if not -8192 <= k <= 8191:
            return
        d = int(m[1])
        x.was, x.own = list(x.emit), False
        x.size = 4 if k else 2
        x.emit = ["\t.short\t0x%04x, 0x%04x" % (0xe100 | (k >> 12 & 3) << 4 | d, 0xf000 | k & 0xfff)] if k else ["\t.short\t0x%04x" % (0x1600 | 0xf0 | d)]
        x.key = x.emit[0]

    LIMIT = {"b": (255, 1), "h": (510, 2), "": (1020, 4)}       # (how far from r15 a load or a store reaches by itself)

    def arrange(self, wish, first, size):
        """the variables most read by a load alone in the order, and r15 at the place among them, that let the most of those loads do without their
        address (and the addresses r15 holds itself be 2 bytes). The small ones go by lots, the most gained a byte first; then each lot and each large one
        is moved wherever it gains -> ({them: their places}, where they end, r15's place)"""
        gain = collections.defaultdict(collections.Counter)       # {a variable: {r15's distance to it: bytes more from there on}}
        reach, all_ = {}, collections.Counter()
        for v, g, reads in wish:
            lo, hi = max(at - self.LIMIT[k][0] for k, at in reads), min(at + sum(self.LIMIT[k]) for k, at in reads)
            if lo <= hi and self.room[v][1] <= 16:
                gain[v][lo] += g
                gain[v][hi + 1] -= g
                all_[v] += g
                reach[v] = min(reach.get(v, 2000), min(self.LIMIT[k][0] for k, _ in reads))
        for (v, k), n in first.items():
            if v in gain:
                gain[v][k] += 2 * n
                gain[v][k + 1] -= 2 * n
        lots, lot, held = [], None, 0             # [(its variables, its size, its alignment, {distance: more})]
        for v in sorted(gain, key=lambda v: (size[v] > 64, reach[v] > 300, -all_[v] / size[v], v)):
            if size[v] > 64 or not lot or held + size[v] > (32 if reach[v] < 300 else 128):
                lot, held = ([], [0], [4], collections.Counter()), 0
                lots.append(lot)
            held = held + self.room[v][1] - 1 & -self.room[v][1]
            lot[0].append(v)
            lot[2][0] = max(lot[2][0], self.room[v][1])
            for d, g in gain[v].items():
                lot[3][held + d + 3 & -4] += g    # (r15 on a multiple of 4: a word's reach asks for it)
            held += size[v]
            lot[1][0] = held + 3 & -4
            if size[v] > 64:
                lot = None
        value = lambda t: (-sum(all_[v] for v in t[0]), t[0])
        some, room = [], 12000
        for t in sorted(lots, key=value):
            if t[1][0] <= room and len(some) < 24:
                some.append(t)
                room -= t[1][0]

        def worth(order):
            steps, end = collections.Counter(), 0
            for _, (z,), (al,), more in order:
                k = end + al - 1 & -al
                end = k + z
                for d, g in more.items():
                    steps[k + d] += g
            now, best = 0, (-1, 0)
            for k in sorted(steps):
                now += steps[k]
                if now > best[0] and 0 <= k <= R15_AT - 512 and end - k <= 7680:
                    best = now, k
            return best
        best = None
        for turn in (0, 1, 2, 3):
            order = some[turn:] + some[:turn]
            order = order[::2][::-1] + order[1::2]
            now, better = worth(order), True
            while better:
                better = False
                for t in some:
                    i = next(i for i, o in enumerate(order) if o is t)
                    rest = order[:i] + order[i + 1:]
                    w, j = max((worth(rest[:j] + [t] + rest[j:]), -j) for j in range(len(order)))
                    if w[0] > now[0]:
                        order, now, better = rest[:-j] + [t] + rest[-j:], w, True
            if best is None or now[0] > best[0][0]:
                best = now, order
        at, end = {}, 0
        for vs, (z,), (al,), _ in best[1]:
            k = end = end + al - 1 & -al
            for v in vs:
                at[v] = k + self.room[v][1] - 1 & -self.room[v][1]
                k = at[v] + size[v]
            end += z
        return at, end, best[0][1]

    def fold(self, f, wish=None):
        """"r1 = r15 + 40" then "r0 = b[r1+3] (u)", r1 read by nothing else: "r0 = b[r15+43] (u)" alone. For an address whose every reader is such an
        access, reached by no other value of the register, where that is shorter"""
        toks = f.toks
        if wish is None and not any(x.was for x in toks):
            return
        to = flow(toks)
        come = collections.defaultdict(list)
        for i, s in enumerate(to):
            for q in s:
                if q is not None:
                    come[q].append(i)
        named, new, gone = [mentions(x.text) if x.kind not in "LD" else set() for x in toks], [defines(x) for x in toks], set()
        for i, x in enumerate(toks):
            m = self.ADDRESS.match(x.text) if x.was or wish is not None and x.kind == "I" and x.size == 6 else None
            if not m or m[2] not in (self.at if wish is None else self.room):
                continue
            r, k = int(m[1]), self.at[m[2]] + int(m[3] or 0) - R15_AT if wish is None else int(m[3] or 0)
            seen, todo, reads = set(), list(to[i]), set()
            while todo:                           # forward: who reads it
                q = todo.pop()
                if q in seen:
                    continue
                seen.add(q)
                y = toks[q] if q is not None else None
                if y is None or y.kind == "X" and r < 4 and re.search(r"\bcall\b", y.text):
                    todo = None                   # (out of what is known here)
                    break
                if y.kind == "R" and not y.callee and r < 4 and r not in named[q]:
                    if r < 2:                     # (what it gives back may be there)
                        todo = None
                        break
                    continue
                if y.kind in "RP" and r > 3 and r in named[q] and re.match(r"^\{.*\} = \[sp\+\+\]$", y.text):
                    continue                      # (its caller's own value back)
                if y.callee and r < 4:
                    if r < self.args.get(y.callee, 4):
                        todo = None
                        break
                    continue
                if r in named[q] and new[q] != r:
                    g = ACCESS.match(y.text)
                    if not g:
                        todo = None
                        break
                    reads.add(q)
                    if g[1] == f"r{r}":
                        continue
                if new[q] != r:
                    todo += to[q]
            if todo is None or not reads:
                continue
            cost, put = 0, []
            for q in reads:
                g = ACCESS.match(toks[q].text)
                kind, base, off = (g[2], g[3], g[4]) if g[1] else (g[6], g[7], g[8])
                at, (far, step) = k + int(off or 0), self.LIMIT[kind]
                if base != f"r{r}" or not g[1] and g[9] == base or at % step or \
                        wish is None and not -far - step <= at <= far:
                    cost = 99
                    break
                if wish is not None:
                    put.append((kind, at))
                    cost += 4 - toks[q].size
                    continue
                put.append((q, f"{g[1]} = {kind}[r15+{at}]{g[5] or ''}" if g[1] else f"{kind}[r15+{at}] = {g[9]}"))
                cost += 4 - toks[q].size
            if cost >= (x.size if wish is None else 4):
                continue
            back, todo = set(), [p for q in reads for p in come[q]]    # backward: nothing else gives it to them
            while todo:
                p = todo.pop()
                if p == i or p in back:
                    continue
                back.add(p)
                if p == 0 or new[p] == r or r in named[p] and p not in reads or toks[p].kind in "CXP" and r < 4 or \
                        p in reads and int((ACCESS.match(toks[p].text)[1] or "r99")[1:]) == r:
                    cost = 99
                    break
                todo += come[p] or [0]
            if cost >= (x.size if wish is None else 4):
                continue
            if wish is not None:
                wish.append((m[2], 4 - cost, put))
                continue
            for q, text in put:
                y = toks[q]
                y.was, y.text, y.size, y.emit = y.was or list(y.emit), text, 4, ["\t" + text]
                y.key = y.emit[0]
                named[q], new[q] = mentions(text), defines(y)
            gone.add(i)
        for i in gone:
            f.drop[toks[i].l0] = toks[i].was
        f.toks = [x for i, x in enumerate(toks) if i not in gone]

    def data(self, lines):
        """the unit's assembly, the block's variables in it as one object of .data"""
        out, held = [], {i for v, o in objects(lines).items() if v in self.at for i in range(o[4], o[5])}
        for i, ln in enumerate(lines):
            if i in held:
                continue
            m = re.match(r"\s*\.(?:local|comm)\s+([\w.$]+)", ln)
            if not m or m[1] not in self.at:
                out.append(ln)
        out += [f'\t.section\t.data.{BLOCK},"aw",@progbits', "\t.p2align\t4", f"\t.type\t{BLOCK},@object", BLOCK + ":"]
        end = self.start
        for v, at in sorted(self.at.items(), key=lambda kv: kv[1]):
            size, _, held = self.room[v]
            out += ([f"\t.zero\t{at - end}"] if at > end else []) + [v + ":", *(held or [f"\t.zero\t{size}"]), f"\t.size\t{v}, {size}"]
            end = at + size
        out.append(f"\t.size\t{BLOCK}, {self.size - self.start}")
        for v, (size, align, held) in sorted(self.unit.alone.items()):       # (those that found no place in it)
            if v not in self.at:
                out += ["\t.data", f"\t.p2align\t{align.bit_length() - 1}", v + ":", *held, f"\t.size\t{v}, {size}"] if held else [
                    f"\t.local\t{v}", f"\t.comm\t{v},{size},{align}"]
        return out

    def doors(self):
        out = []
        for f in sorted(self.enter):
            n = "w15_" + f
            out += [f'\t.section\t.text.{n},"ax",@progbits', f"\t.globl\t{n}", "\t.p2align\t1", f"\t.type\t{n},@function", n + ":",
                    "\t[--sp] = {rets, r15}", f"\tr15 = {self.top[0]} + {self.top[1]}", f"\tcall {f}", "\t{pc, r15} = [sp++]",
                    f".Lend_{n}:", f"\t.size\t{n}, .Lend_{n}-{n}"]
        return out

    def keeps(self, f):
        """nothing in it takes r15 for itself"""
        return id(f) in self.kept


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
        if R15 and u.name == "unity":
            u.block = Block(u, gone)
        u.choose(gone, still)
    before = sum(u.size0 for u in units)
    chosen = before - sum(u.size1 for u in units)
    ol, total = None, 0
    for again in range(0 if level == 2 else 2 if CUSTOM else 1):
        if again:
            m = Match(ol)
            for u in units:
                for sec in u.cold:                # (as light: the one there is)
                    u.chosen[sec] = min([u.chosen[sec]] + [c.fns[sec] for c in u.codes if not u.block or sec not in u.block.ui or
                                                           u.block.keeps(c.fns[sec])], key=m.weigh)
            chosen = before - sum(sum(x.size for x in f.toks) for u in units for f in u.chosen.values() if f.sec not in u.gone)
        ol, total = Outliner([f for u in units for f in u.chosen.values()], still, register_args(*[u.ir for u in units])), 0
        while True:
            g = ol.round()
            total += g
            if g < 8:
                break
    laid = 0
    for u in units:
        head = [ln for ln in u.ir.split("\n") if ln.startswith(("target datalayout", "target triple"))]
        asm = write(work / f"{u.name}.plain.s", u, plain=True)
        if u.block and not ol:
            asm = write(work / f"{u.name}.outlined.s", u)
        if ol:
            seqs = {id(f): tk for f, tk in ol.seqs if f.code}
            near = Near(u.name, ol.seqs, still, u.gone) if NEAR else None
            laid += near.gain if near else 0
            asm = write(work / f"{u.name}.outlined.s", u, seqs,
                        [(f, tk) for f, tk in ol.seqs if not f.code and (f.unit or "unity") == u.name], near=near)
        as_ir(dst if u.name == "unity" else work / f"{u.name}.pass.ll", asm, head)
    (work / "chosen.txt").write_text("".join(f"{u.name} {f.code.n} {f.name}\n" for u in units for f in u.chosen.values()))
    for p in work.iterdir():                      # (~40 MB of what was only on the way)
        if re.search(r"\.(sized|mid|seen)\.ll$|\.[1-9]\.[os]$", p.name) and not os.environ.get("OUTLINE_KEEP"):
            p.unlink()
    gone = sorted((HOT | LOOPS | EVERY_BLOCK | PLATFORM) - {f for u in units for f in u.fns})
    if gone:                                      # (inlined, taken out of this build, or renamed: then its list to be put right)
        print("  ok    outline_pass: left whole by name, not in this build: " + " ".join(gone))
    if R15:
        b = units[0].block
        print(f"  ok    outline_pass: r15 holds {b.top[0]} + {b.top[1]} in the UI: {b.uses} addresses of {len(b.at)} variables ({b.size - b.start} B) shorter, "
              f"{len(b.enter)} doors, {sum(len(u.drop) for u in units[0].chosen.values())} folded into what reads them")
    print(f"  ok    outline_pass: {before} B of code in {len(units)} units: each cold function from the smallest of {len(CODEGENS)} "
          f"codes, {chosen} B less" + (f"; {len(ol.bodies)} shared bodies, {total} B less" if ol else "") +
          (f"; {laid} B less where they lie" if laid else "") + f" ({time.time() - t0:.0f} s)")


if __name__ == "__main__":
    main()
