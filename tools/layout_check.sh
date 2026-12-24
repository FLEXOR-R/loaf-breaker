#!/bin/sh
# The framing check (15 Dec 2026, FLEXOR: "que ce soit quelque chose que tu vérifies systématiquement pour que tout soit
# bien cadré"): every scenario of the CI's list (tests/ci_list.txt, the CUSTOMs' tests/ci_custom.txt: tools/ci.py) run with LOAF_LAYOUT
# (app/ui/common.c lc_check), each text looked at in the strip it went out in. Prints what's left once tests/layout_ok.txt's
# accepted lines are taken out (its lines: KIND "TEXT", KIND "TEXT" x,y, or KIND @function: what a drawing function does
# on purpose, a label over a picture). SAID: a message longer than the header keeps (24 Dec 2026). Exit 1 if anything's left.
# (24 Dec 2026) It says what it looked at: the scenarios, the texts, the pages. An empty list (it took the names out of loaf.yml with a sed: the
# line moved, "0 left" having looked at nothing), a scenario that doesn't end, no text at all: exit 2. And the tabs (ui/page.c ROW[]) and
# their parts that no scenario opened: exit 1 too, a text nobody saw isn't framed (not with LC_SC, nor on the CUSTOMs, whose list is ten).
# ./build.sh --host first.
# Usage: tools/layout_check.sh [OUTDIR]   (OUTDIR: each scenario's own list; default app/build/layout. JOBS: at a time, 8)
set -u
cd "$(dirname "$0")/.."
H=app/build/host/loaf-breaker_host
OUT=${1:-app/build/layout}
python3 tools/words_check.py; WORDS=$?   # (24 Dec 2026: every sentence of ui/words.c, those no scenario draws too)
[ $WORDS -le 1 ] || exit 2
rm -rf "$OUT"; mkdir -p "$OUT/shots"
if [ -n "${LC_SC:-}" ]; then SC=$(printf '%s\n' $LC_SC); else SC=$(python3 tools/ci.py list) || exit 2; fi   # (LC_SC: these scenarios alone)
SC=$(printf '%s\n' "$SC" | grep -vE '^(loafrain|sfxset)( |$)')
[ -n "$SC" ] || { echo "layout_check: no scenario to look at" >&2; exit 2; }
run() {                                  # NAME [VAR=VALUE ..]
    n=$1; shift
    env "$@" LOAF_LAYOUT_CROPS="${CROPS:-}" LOAF_LAYOUT="$OUT/$n.txt" timeout -k 5 300 "$H" "tests/scenarios/$n.txt" "$OUT/shots" >/dev/null 2>&1
    r=$?; [ $r -le 1 ] || echo "$n $r" >> "$OUT/_ended"
}
N=0
while read -r sc; do run $sc & N=$((N + 1)); while [ "$(jobs -p | wc -l)" -ge "${JOBS:-8}" ]; do sleep 0.2; done; done <<LIST
$SC
LIST
wait
rm -rf "$OUT/shots"
[ "$(python3 tools/ci.py edition)" = public ] && [ -z "${LC_SC:-}" ] && ALL=1 || ALL=
export N ALL
python3 - "$OUT" <<'PY'
import sys, os, re, collections, subprocess
out = sys.argv[1]
H = 'app/build/host/loaf-breaker_host'
ok = []                                  # (kind, text or None, xy or None, function or None)
if os.path.exists('tests/layout_ok.txt'):
    for l in open('tests/layout_ok.txt'):
        l = l.split('#')[0].strip()
        m = re.match(r'(\w+)\s+@(\S+)$', l)
        if m:
            ok.append((m.group(1), None, None, m.group(2)))
            continue
        m = re.match(r'(\w+)\s+"([^"]*)"\s*(\S+)?', l)
        if m: ok.append((m.group(1), m.group(2), m.group(3), None))
recs = []
PAGE = 'HOME GENERATOR FX GLOBAL KICK MIX SEQ DRUMS TRACK ARP KEQ DISPLAY SPLIT CHAOS'.split()   # (common.c PG_*)
looked, pages, end = 0, 0, 0              # (what was looked at: the last lines of each scenario's list)
rows = []                                # (the tabs: button, word, there in one scenario at least, parts, a bit a part seen)
for f in sorted(os.listdir(out)):
    if not f.endswith('.txt'): continue
    row = 0
    for l in open(os.path.join(out, f), errors='replace'):
        p = l.rstrip('\n').split('\t')
        if p[0] == 'ROW':
            if row == len(rows): rows.append([p[1], p[2], 0, int(p[4]), 0])
            rows[row][2] |= int(p[3]); rows[row][4] |= int(p[5], 16); row += 1
            continue
        if p[0] == 'LOOKED':
            looked += int(p[1]); pages |= int(p[2], 16); end += 1
        if len(p) < 5: continue
        recs.append((p[0], p[1], p[2], p[3], p[4].strip('"'), p[5] if len(p) > 5 else '', p[6] if len(p) > 6 else '', f[:-4]))
base = None
for l in subprocess.run(['nm', H], capture_output=True, text=True).stdout.splitlines():
    if l.endswith(' lc_note'): base = int(l.split()[0], 16)
ras = sorted({r[6] for r in recs if r[6]})
fn = {}
if base is not None and ras:
    q = '\n'.join(hex(base + int(r) - 1) for r in ras)
    o = subprocess.run(['addr2line', '-f', '-s', '-e', H], input=q, capture_output=True, text=True).stdout.splitlines()
    for i, r in enumerate(ras):
        fn[r] = o[2*i].split('.')[0] if 2*i < len(o) else '?'
seen = collections.OrderedDict()
for kind, page, box, dd, text, crop, ra, sc in recs:
    xy = box.split(' ')[0]
    f = fn.get(ra, '?')
    if any(k == kind and (t is None or t == text) and (w is None or w == xy) and (g is None or g == f)
           for k, t, w, g in ok): continue
    key = (kind, text, xy)
    if key not in seen: seen[key] = (page, box, dd, sc, crop, f)
for (kind, text, xy), (page, box, dd, sc, crop, f) in seen.items():
    print(f'{kind}\t{page}\t{box}\t{dd}\t"{text}"\t{sc}\t{crop}\t{f}')
n = int(os.environ['N'])
bad = open(out + '/_ended').read().split('\n')[:-1] if os.path.exists(out + '/_ended') else []
print(f'{n} scenarios, {looked} texts looked at on: ' + ' '.join(w for i, w in enumerate(PAGE) if pages >> i & 1), file=sys.stderr)
print(f'{len(seen)} left', file=sys.stderr)
there = [r for r in rows if r[2]]
shut = [f'{b} › {w}' for b, w, _, n, m in there if not m]
part = [f'{w} {i + 1}/{n}' for _, w, _, n, m in there if m for i in range(n) if not m >> i & 1]
print(f'{len(there) - len(shut)} of the {len(there)} tabs opened' + (', not ' + ', '.join(shut) if shut else '')
      + ('; parts not opened: ' + ', '.join(part) if part else ''), file=sys.stderr)
if not os.environ['ALL']: shut = part = []
if bad or end < n or not looked:
    print(f"layout_check: {n - end} of {n} didn't look to the end" + (': ' + ', '.join(bad) if bad else ''), file=sys.stderr)
    sys.exit(2)
sys.exit(1 if seen or shut or part else 0)
PY
L=$?; [ $L -eq 0 ] && L=$WORDS
exit $L
