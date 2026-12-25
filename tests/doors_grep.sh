#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# A page answers by its door alone (app/ui/page.h): no branch on a page's name comes back (25 Dec 2026, the old code out).
#   tests/doors_grep.sh [TREE]
# 1. ui/main.c names no page: what it does for one page alone is that page's door's, or a function in that page's file.
# 2. elsewhere `ui.page == PG_X` (or !=) comes no more often than FEW says, by file: a file asking about its own page. One more: a line of
#    ROW[] or a member of the door does it; one less is said: its number goes down here.
# 3. `case PG_X`, `switch (ui.page)`: nowhere. The functions and names of the pages that went (GONE): nowhere.
# The comments are left out first. It tries itself on what it must refuse, or it could be green on nothing.
set -e
cd "${1:-$(dirname "$0")/..}"
python3 - <<'P'
import re, sys
from pathlib import Path
FEW = {"autogain.c": 1, "common.c": 9, "fx.c": 1, "home.c": 1, "host.c": 2, "kick.c": 10, "kick2.c": 1, "kickpage.c": 6,
       "kkeys.c": 4, "motion.c": 2, "perc.c": 1, "scene.c": 1, "screen.c": 1, "seq.c": 6, "studio.c": 4, "track.c": 2}
GONE = """track_turn track_value track_pick draw_track kick_cards perc_cards perc_kname perc_turn perc_value draw_kick_classic big_card KCLS_R
 KVIEW_R PBIG_R BMX_PAGE selk_assign_k kstyle_turn easy_no draw_fx_band drawn_page""".split()
OWN = {"PG_NONE", "PG_LEFT", "PG_ASK"}   # (page.h's own, no page)
HINT = "if (ui.page == PG_KICK && kn && !sel)"   # (the first steps' hints: a knob of the kick's turned; main.c's one)
ASK = re.compile(r"\bui\.page\s*[!=]=\s*PG_\w+|\bPG_\w+\s*[!=]=\s*ui\.page\b")

def bare(t):                             # the code without its comments nor its strings
    return re.sub(r"/\*.*?\*/|//[^\n]*|\"(?:\\.|[^\"\\\n])*\"", lambda m: "\n" * m[0].count("\n"), t, flags=re.S)

def faults(src):
    out = []
    for f, t in sorted(src.items()):
        t = bare(t)
        if f == "main.c":
            t = t.replace(HINT, "")
            for n, l in enumerate(t.split("\n"), 1):
                w = [x for x in re.findall(r"\bPG_\w+", l) if x not in OWN] + re.findall(r"\b(?:IS_PERC|NOT_PERC|KEQ_PG|IS_KFX|PL_PAGE|HOME_PG)\b", l)
                if w:
                    out.append(f"ui/main.c:{n} names a page ({w[0]}): its door's, or a function in its file")
        elif f != "page.c":
            n = len(ASK.findall(t))
            if n > FEW.get(f, 0):
                out.append(f"ui/{f} asks ui.page {n} times, {FEW.get(f, 0)} at most: the page's door does it, or a line of ROW[]")
        for n, l in enumerate(t.split("\n"), 1):
            if re.search(r"\bcase\s+PG_\w+\s*:|\bswitch\s*\(\s*ui\.page\s*\)", l):
                out.append(f"ui/{f}:{n} a branch by the page: {l.strip()[:60]}")
            for w in GONE:
                if re.search(rf"\b{w}\b", l):
                    out.append(f"ui/{f}:{n} {w} went with its page")
    return out

src = {p.name: p.read_text() for p in Path("app/ui").glob("*.c")}
src["app.c"] = Path("app/app.c").read_text()
if len(src) < 25 or "main.c" not in src or not set(FEW) <= set(src):
    sys.exit("doors_grep: the files aren't there, or FEW names one that isn't")
bad = faults(src)
plant = [("main.c", "\nstatic void z(void) { if (ui.page == PG_TRACK) { track(); return; } }\n"), ("main.c", "\nint z(void) { return IS_PERC; }\n"),
         ("seq.c", "\nint z(void) { return ui.page != PG_SEQ; }\n"), ("fx.c", "\nint z(void) { switch (ui.page) { case PG_FX: return 1; } return 0; }\n"),
         ("new.c", "\nint z(void) { return PG_HOME == ui.page; }\n"), ("screen.c", "\nvoid z(void) { draw_track(); }\n")]
for f, t in plant:
    if not set(faults({**src, f: src.get(f, "") + t})) - set(bad):
        sys.exit(f"doors_grep: it lets through{t.strip()!r} in ui/{f}: it checks nothing")
for b in bad:
    print("FAIL " + b)
if bad:
    sys.exit(1)
for f, n in FEW.items():
    if len(ASK.findall(bare(src[f]))) < n:
        print(f"  ui/{f}: {len(ASK.findall(bare(src[f])))} now, {n} in FEW: take it down")
print(f"doors_grep: no page's branch in main.c, {sum(FEW.values())} questions about a file's own page in the {len(src)} others and no more, {len(plant)} planted ones refused")
P
