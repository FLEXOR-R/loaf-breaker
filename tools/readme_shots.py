#!/usr/bin/env python3
# LOAF BREAKER: the README's pictures (docs/img/screens.png, kick.png, break.png, drums.png, pads.png, live.png,
# menus.png), each a grid of
# the host simulator's screens. Run after ./build.sh --host and sh tools/site_shots.sh (which runs every scenario into
# app/build/scenarios):
#   python3 tools/readme_shots.py
import sys
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
SHOTS = ROOT / "app/build/scenarios"
OUT = ROOT / "docs/img"
BG, TILE, GAP = (40, 40, 46), 240, 10

GRIDS = {  # the picture: (columns, the scenarios' shots in order; 2 Dec 2026, FLEXOR: "met a jour la page github, tout,
           # surtout les captures d'écran")
    "screens": (3, "u0_splash u3_intro_full site_cdj home_slices km_big taptempo"),
    "kick": (4, "km_preset kickpost_harm wreck kickpost_mb subsplit preeq kickpost_eq kickpost_denv"),
    "break": (3, "poly_play chaos_page chaosplus brkcore split_page stepbrk"),
    "drums": (4, "sv_bar sv_lane_kick seqfill hatopen snl_make snl_clap d_big_clap h_step"),
    "pads": (4, "p_roll8 p_gate a_freeze p_filter a_flt p_arp tri_on rollview_color"),
    "live": (3, "t_tracks t_play t_build dropbreak_hdr m_maxout filters"),
    "menus": (4, "a_blackkeys sk_page arpassign motion mset hset lights_pulse loafrain_2"),
}

miss = []
for name, (cols, shots) in GRIDS.items():
    shots = shots.split()
    rows = (len(shots) + cols - 1) // cols
    pic = Image.new("RGB", (GAP + cols * (TILE + GAP), GAP + rows * (TILE + GAP)), BG)
    for i, s in enumerate(shots):
        p = SHOTS / (s + ".png")
        if not p.exists():
            miss.append(s)
            continue
        pic.paste(Image.open(p).convert("RGB").resize((TILE, TILE)),
                  (GAP + (i % cols) * (TILE + GAP), GAP + (i // cols) * (TILE + GAP)))
    pic.save(OUT / (name + ".png"), optimize=True)
print(f"readme_shots: {len(GRIDS)} pictures in {OUT}" + (f"; missing: {' '.join(miss)}" if miss else ""))
sys.exit(1 if miss else 0)
