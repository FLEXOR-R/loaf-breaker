#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# A page's door has its page alone (24 Dec 2026, app/ui/page.h): on every line of the rows, with a stand-in behind it that takes all it is asked
# (`trial 2`) and changes nothing, stopped then playing: K1-K4, PRESETS and ALGORITHM turned one way, then twice the other, the sixteen white
# keys, the eleven black ones, OCT- and OCT+, SEL + REC, ARP, FX, HOME, and a second at rest: not a byte of what is saved may move (page.c
# `sum`). What moves one is a page of before, still answering by its name behind the door's back. Needs ./build.sh --host first.
#   tests/doors_alone.sh
set -e
cd "$(dirname "$0")/.."
O=app/build/doors_alone
rm -rf "$O"
mkdir -p "$O"
H="${HOST:-$(ls app/build/host/*_host | head -1)}"   # (HOST: another simulator)
python3 - "$H" "$O" <<'PY'
import re, subprocess, sys
H, O = sys.argv[1:3]

def run(name, lines):
    open("%s/%s.txt" % (O, name), "w").write("\n".join(lines) + "\n")
    return subprocess.run([H, "%s/%s.txt" % (O, name), O], capture_output=True, text=True).stdout

rows = int(re.search(r"prows == 0, got (\d+)", run("rows", ["wait 4200", "expect prows 0"])).group(1))
do = []
for k in ("K1", "K2", "K3", "K4", "PRESET", "ALGO"):
    do += [(k, ["turn %s 1 30" % k]), (k + "_back", ["turn %s -2 30" % k])]
do += [("w%d" % i, ["tapkey w%d" % i]) for i in range(16)] + [("b%d" % i, ["tapkey b%d" % i]) for i in range(11)]
do += [("OCT-", ["tap OCT-"]), ("OCT+", ["tap OCT+"])]
do += [("SEL+" + b, ["press SEL", "wait 60", "tap " + b, "wait 60", "release SEL"]) for b in ("REC", "ARP", "FX", "HOME")]
do += [("rest", ["wait 1000"])]
L = ["wait 4200", "turn K1 1", "wait 300", "tap HOME", "wait 1500", "tap SAVE", "wait 1500", "motab 1"]
# (a detent: WHAT'S NEW, the hint over; SAVE: the first save of a new FM-1 writes its mark, set2.ltok, once)
n = 0
for r in range(rows):
    for on in (0, 1):
        L += ["trial 0", "pg %d" % r, "wait 60", "trial 2"] + (["tap PLAY", "wait 300"] if on else []) + ["sum keep"]
        for name, act in do:
            L += act + ["wait 60", "sum same line_%d,_%s%s" % (r, name, ",_playing" if on else "")]
            n += 1
        L += ["at %d" % r] + (["tap PLAY", "wait 200"] if on else [])
out = run("alone", L)
bad = [l for l in out.splitlines() if l.startswith("FAIL")]
ok = out.count("  ok sum same")
for l in bad[:20]:
    print(l)
print("doors_alone: %d lines, %d checks, %d bad" % (rows, n, len(bad)))
sys.exit(1 if bad or ok != n or rows < 1 else 0)
PY
