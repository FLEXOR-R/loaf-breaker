#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""LOAF BREAKER: the README's pictures (docs/img/screens.png, kick.png, break.png, drums.png, pads.png, live.png, menus.png), each a grid of
the manual's own (app/docs/img, taken by tools/site_shots.sh, which runs this one after them): what README.md says under each is its order here."""
import sys
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
SHOTS = ROOT / "app/docs/img"
OUT = ROOT / "docs/img"
BG, TILE, GAP = (40, 40, 46), 240, 10

GRIDS = {  # the picture: (columns, the manual's pictures in order)
    "screens": (3, "home-perform home-slices kick-preset seq-bar env-build mix-levels"),
    "kick": (4, "kick-preset kick-make kick-attack kick-body kick-tail kick-dist kick-xsub kick-eq"),
    "break": (3, "brkseq home-chaos home-shred home-split key-held fx-space"),
    "drums": (4, "seq-bar seq-prow seq-step seq-stepbrk drum-snare drum-hat home-kicks seq-kickkeys"),
    "pads": (3, "pad-roll pad-vinyl arp blackkeys selblack recblack"),
    "live": (4, "env-build env-atdrop env-after env-chain"),
    "menus": (4, "sys-midi sys-setup sys-screenfx sys-reset assign motion mix-master fx-eq"),
}

miss = [s for _, shots in GRIDS.values() for s in shots.split() if not (SHOTS / (s + ".png")).exists()]
if miss:
    sys.exit("readme_shots: no " + " ".join(miss))
for name, (cols, shots) in GRIDS.items():
    shots = shots.split()
    rows = (len(shots) + cols - 1) // cols
    pic = Image.new("RGB", (GAP + cols * (TILE + GAP), GAP + rows * (TILE + GAP)), BG)
    for i, s in enumerate(shots):
        pic.paste(Image.open(SHOTS / (s + ".png")).convert("RGB").resize((TILE, TILE)), (GAP + (i % cols) * (TILE + GAP), GAP + (i // cols) * (TILE + GAP)))
    pic.save(OUT / (name + ".png"), optimize=True)
print(f"readme_shots: {len(GRIDS)} pictures in {OUT.relative_to(ROOT)}")
