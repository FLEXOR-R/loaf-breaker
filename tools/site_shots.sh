#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# LOAF BREAKER (25 Dec 2026, the next one's pages): every picture of the manual, of the site and of the README, in one command, after any change
# of what the FM-1's screen shows or of what a new FM-1 holds:
#   ./build.sh --host && sh tools/site_shots.sh
# Three scenarios (tests/scenarios: sitepics, the manual but the kick; site_kick, the kick; start5, Start in 5 minutes), which ask first for
# what each picture promises: one line of them false and nothing is copied. The update's screen is the loader's own drawing (tests/loader).
# Then the README's grids, made of the same pictures (tools/readme_shots.py). LB_HOST=PATH: from another build's simulator.
set -e
cd "$(dirname "$0")/.."
H=${LB_HOST:-app/build/host/loaf-breaker_host}
PY=${PYTHON:-python3}                    # (the one with Pillow: loaf.yml's /usr/bin/python3)
OUT=app/build/pics
[ -x "$H" ] || { echo "site_shots: build the host first (./build.sh --host)"; exit 1; }
rm -rf "$OUT"
mkdir -p "$OUT"
for sc in sitepics site_kick start5; do
    v=$("$PY" tools/ci.py list | sed -n "s/^$sc //p")   # (what its run needs: LOAF_FRESH=1)
    # shellcheck disable=SC2086
    env $v "$H" "tests/scenarios/$sc.txt" "$OUT" >"$OUT/$sc.log" 2>&1 || { grep FAIL "$OUT/$sc.log"; echo "site_shots: $sc falls, no picture taken"; exit 1; }
done
cc -std=c99 -I tests/loader/src -I tests/loader/boards/fm1 -I app/loader tests/loader/src/preview.c -o "$OUT/ldr_preview"
(cd "$OUT" && ./ldr_preview >/dev/null)
"$PY" - "$OUT" app/docs/img <<'PY'
import sys
from pathlib import Path
from PIL import Image
out, img = map(Path, sys.argv[1:3])
MAP = {p.stem[4:]: p for p in out.glob("man_*.png")}                       # sitepics: man_NAME, NAME in the manual
MAP |= {"kick-" + n: out / f"site_kick_{s}.png" for n, s in (("preset", "sound"), ("level", "level"), ("more", "more"), ("attack", "punch"),
        ("body", "sub"), ("tail", "tail"), ("dist", "drive"), ("xsub", "xsub"), ("off", "off"), ("preeq", "preeq"), ("eq", "eq"), ("midtype", "midtype"), ("fx", "fx"))}
MAP |= {n: out / f"s5_{s}.png" for n, s in (("start-play", "play"), ("kick-make", "make"), ("start-break", "break"), ("key-held", "held"),
        ("seq-prow", "prow"), ("env-atdrop", "drop"), ("env-chain", "chain"), ("start-save", "save"))}
MAP["screen-updating"] = out / "ldr_50.ppm"
for name, src in MAP.items():
    Image.open(src).convert("RGB").save(img / (name + ".png"), optimize=True)
for old in sorted(p for p in img.glob("*.png") if p.stem not in MAP):
    sys.exit(f"site_shots: {old} is taken by no scenario any more")
print(f"site_shots: {len(MAP)} pictures in {img}")
PY
"$PY" tools/readme_shots.py
rm -rf "$OUT"
