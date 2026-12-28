#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Buffers never in use together, in one place (27 Dec 2026): the CUSTOMs' SRAM, 5,376 B of it, spent on the texts that size_pass.py packs
(RAM_TEXTS_CUSTOM). Three of fm1-base's buffers hold something only while one function runs, in the main loop; each gets its place in another
buffer that holds nothing then. In the unity's IR, before anything is optimised (the submodule isn't touched); size_pass.py calls it.

  the store's (st_buf, 3,840 B: an object as it is read or written, base/device/storage.c, backup.c) -> the last 16 rows of the canvas (cv_px):
      a strip is begun, drawn and sent in one function (cv_begin or lb_begin .. a blit), and none of those reads or writes an object. The
      panel may still be reading the last strip: every function of the store's that touches the buffer waits for it first (lcd_sync, what
      cv_begin does). Those that keep something else in the canvas between two strips (FRONT) use its first bytes only.
  the update's (ota_stage's hdr and b, 1,536 B, base/bsp/chip/ota.c) -> the mirror's two (mr_wire, mr_msg): filled and sent in one call. The
      update's screens go to a mirror too, but nothing is kept in hdr or b from before one of them to after (AROUND).

What makes that true is looked for again in each build's own code, by check(): a call added in the wrong place stops the build and is named."""
import re

SHARES = (                                        # (a buffer, its size, where it goes, from which byte, of how many)
    ("st_buf", 3840, "cv_px", 24960, 28800),
    ("ota_stage.hdr", 1024, "mr_wire", 0, 1132),
    ("ota_stage.b", 512, "mr_msg", 0, 988),
)
SYNC = {"st_buf"}                                 # (whoever touches it waits for the panel)
BEGIN, END = {"cv_begin", "lb_begin", "cv_new"}, {"cv_blit", "cv_blit_from", "crt_blit", "cv_put"}   # (cv_new, cv_put: ui/common.c, one inside the other)
FRONT = {"app_sysex", "cu_reply", "ed_reply", "edx_bank", "pat_of", "pfull_boot"}   # (the canvas as room, from its first byte: two groups' worth, 7,612 B, at most)
AROUND = {"ota_show"}                             # (called by the update's between two uses of its buffers)
AT_START = {"cn_load"}                            # (reads an object, and its address is in a table: a page's .load, app_init's alone)
REF = re.compile(r"@([\w.$]+)")
CALL = re.compile(r"\bcall [^@]*?@([\w.$]+)\(")
GLOBAL = re.compile(r"^@([\w.$]+) = .*?\bglobal \[(\d+) x (i8|i16)\] zeroinitializer")


def check(lines, fns, hot):
    """what the sharing rests on, in this very code (fns: {name: (its define line, its body's lines)}; hot: size_pass.audio_path's)"""
    calls = {f: {r for ln in b for r in CALL.findall(ln) if r in fns} for f, (_, b) in fns.items()}
    refs = {f: {r for ln in b for r in REF.findall(ln)} for f, (_, b) in fns.items()}

    def reach(f, but=frozenset()):
        seen, todo = {f}, [f]
        while todo:
            for r in calls[todo.pop()] - seen - but:
                seen.add(r)
                todo.append(r)
        return seen
    bad = []
    for g, _, h, _, _ in SHARES:
        ug, uh = {f for f in fns if g in refs[f]}, {f for f in fns if h in refs[f]}
        if not ug or not uh:
            bad.append(f"{g} or {h}: nobody's any more")
        bad += [f"{f}, the audio's or the second core's, takes {g}" for f in ug & hot]
        bad += [f"{f}, holding {g}, reaches {x}, that writes {h}" for f in ug for x in reach(f, AROUND) & uh]
        bad += [f"{f}, holding {h}, reaches {x}, that writes {g}" for f in uh - FRONT for x in reach(f) & ug]
    store = {f for f in fns if "st_buf" in refs[f]}
    store = {f for f in fns if reach(f) & store}  # (every function that may read or write an object)
    for f in fns:
        if calls[f] & BEGIN and f not in BEGIN:
            if not calls[f] & END:
                bad.append(f"{f} begins a strip and doesn't send it")
            if f in store:
                bad.append(f"{f} draws a strip and may read or write an object")
        if "tab_at" in calls[f] and f in store:   # (a table opened in the canvas's last bytes: ui/common.c TAB)
            bad.append(f"{f} opens a table and may read or write an object")
    for ln in lines:                              # (a table of functions: who calls them isn't seen above)
        m = re.match(r"^@([\w.$]+) = ", ln)
        if m and m[1] != "llvm.used":
            bad += [f"{r}, in the table {m[1]}, may read or write an object" for r in set(REF.findall(ln)) & (store - AT_START)]
    for f, (_, b) in fns.items():                 # (.. and one whose address is handed over)
        for ln in b:
            for r in set(REF.findall(ln)) & store - set(CALL.findall(ln)):
                bad.append(f"{f} hands over {r}, that may read or write an object")
    return ["buffers that must not share any more (tools/ram_share.py):", *sorted(set(bad))] if bad else []


def ready(lines, fns, hot):
    """room_on.py SHARE at False: would it hold, the day it is wanted"""
    bad = check(lines, fns, hot)
    print("  ok    ram_share: off, " + ("and it would not hold: " + "; ".join(bad) if bad else "and it would hold"))


def share(lines, fns, hot):
    bad = check(lines, fns, hot)
    if bad:
        raise SystemExit("ram_share: " + "\n  ".join(bad))
    at = {m[1]: (i, int(m[2]) * (1 + (m[3] == "i16")), m[2], m[3]) for i, ln in enumerate(lines) for m in (GLOBAL.match(ln),) if m}
    put, saved = {}, 0
    for g, size, h, off, room in SHARES:
        if g not in at or h not in at or at[g][1] != size or at[h][1] != room or off % 4 or off + size > room:
            raise SystemExit(f"ram_share: {g} in {h}: not the sizes they had (tools/ram_share.py SHARES)")
        i, _, n, t = at[h]
        lines[i] = re.sub(r"align \d+", "align 4", lines[i])
        put[g] = (f"bitcast ({t}* getelementptr inbounds ([{n} x {t}], [{n} x {t}]* @{h}, i32 0, i32 {off // (1 + (t == 'i16'))}) "
                  f"to [{size} x i8]*)")
        lines[at[g][0]] = ""
        saved += size
    one = re.compile(r"@(" + "|".join(re.escape(g) for g in put) + r")(?![\w.$])")
    first = {d: f for f, (d, b) in fns.items() if any("@" + g in ln for g in SYNC for ln in b)}
    n = 0
    for i, ln in enumerate(lines):
        if "@" in ln:
            if ln in first:
                lines[i] = ln + "\n  call void @lcd_sync()"
                n += 1
            else:
                lines[i] = one.sub(lambda m: put[m[1]], ln)
    if n != len(first):
        raise SystemExit("ram_share: a function of the store's not found again")
    print(f"  ok    ram_share: {saved} B of SRAM shared by buffers never in use together, checked in this code ({n} of the store's functions wait for the panel)")
