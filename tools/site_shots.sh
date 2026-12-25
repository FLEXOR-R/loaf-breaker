#!/bin/sh
# LOAF BREAKER: the manual's and the site's screenshots, from the host simulator's scenarios (and the update loader's
# preview), copied into app/docs/img under the names the manual uses. Run after ./build.sh --host:
#   sh tools/site_shots.sh
set -e
cd "$(dirname "$0")/.."
H=app/build/host/loaf-breaker_host
OUT=app/build/scenarios
IMG=app/docs/img
[ -x "$H" ] || { echo "site_shots: build the host first (./build.sh --host)"; exit 1; }
mkdir -p "$OUT"
RUNS=$(python3 tools/ci.py list)
for sc in tests/scenarios/*.txt; do      # (all of them: the pictures come from many; one failing is no matter here)
    v=$(printf '%s\n' "$RUNS" | sed -n "s/^$(basename "$sc" .txt) //p")   # (what its run needs: LOAF_FRESH=1 ..)
    env $v "$H" "$sc" "$OUT" >/dev/null 2>&1 || true
done
L=app/build/ldr_shots
mkdir -p "$L"
cc -std=c99 -I tests/loader/src -I tests/loader/boards/fm1 -I app/loader tests/loader/src/preview.c -o "$L/ldr_preview"
(cd "$L" && ./ldr_preview)
python3 - "$OUT" "$IMG" "$L" <<'PY'
import sys
from pathlib import Path
from PIL import Image
out, img, ldr = map(Path, sys.argv[1:4])
MAP = {  # the manual's name: the scenario's shot (7 Dec 2026: the manual remade, its pictures named by section)
    "boot": "u0_splash", "start": "u3_intro_full", "hint": "hint1", "selhelp": "recrule_sel",
    "home-perform": "site_cdj", "home-slices": "site_slices", "home-kicks": "kickkeys", "home-split": "split_page", "home-chaos": "chaos_page",
    "home-chaosplus": "chaosplus", "home-shred": "brkcore", "brkseq": "poly", "brkseq-fx": "poly_fx",
    "key-held": "site_held",
    "blackkeys": "a_blackkeys", "pad-roll": "p_roll8", "pad-vinyl": "p_stop", "selblack": "sk_page",
    "recblack": "reclayer_recblk", "arp": "a_thru_split", "assign": "arpassign", "motion": "motion", "mset": "mset",
    "seq-bar": "sv_bar", "seq-prow": "scene_set", "seq-step": "stepsheld", "seq-stepbrk": "stepheir_332", "seq-kickkeys": "kkb_edit",
    "env-build": "t_break_roll", "env-atdrop": "droppick_p", "env-after": "dropkpick_page", "env-chain": "dk_chain",
    "kick-preset": "site_kick_sound", "kick-attack": "site_kick_punch", "kick-body": "site_kick_sub", "kick-tail": "site_kick_tail",
    "kick-make": "site_kick_make", "kick-level": "site_kick_level", "kick-more": "site_kick_more", "kick-dist": "site_kick_drive",
    "kick-xsub": "site_kick_xsub", "kick-off": "site_kick_off", "kick-preeq": "site_kick_preeq", "kick-eq": "site_kick_eq", "kick-fx": "site_kick_fx",
    "drum-snare": "d_big_snare", "drum-preset": "d_big_snare_preset", "drum-make": "snl_make", "drum-hatlab": "hl_metal",
    "mix-levels": "x_levels", "mix-brkmix": "breakmix", "mix-duck": "ducklow", "mix-master": "m_maxout", "fx-eq": "magic_eq", "fx-space": "space_dub",
    "mix-cross": "cross", "fx-chain": "n_fx", "fx-mbcomp": "c_multiband",
    "sys-midi": "m_global", "sys-setup": "lights_page", "sys-screenfx": "strip_display", "sys-reset": "rs_reset",
}
miss = []
for dst, src in MAP.items():
    p = out / (src + ".png")
    if p.exists():
        Image.open(p).convert("RGB").save(img / (dst + ".png"), optimize=True)
    else:
        miss.append(src)
Image.open(ldr / "ldr_50.ppm").convert("RGB").save(img / "screen-updating.png", optimize=True)
print(f"site_shots: {len(MAP) + 1 - len(miss)} pictures in {img}" + (f"; missing: {' '.join(miss)}" if miss else ""))
if miss:
    sys.exit(1)
PY
