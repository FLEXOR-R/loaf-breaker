#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The names the site writes in capitals, held to the firmware's: a page, a knob, a key or a message that the manual, "Start in 5 minutes", the
README or the site's own pages name must be a word the FM-1 writes (a text of app/, drawn or built from), so a page renamed there is found here.
No build needed. tests/site_words.py [FILE..] ; the names that are nobody's page: OK, below. And its pictures: each one a page shows is there,
none is there that no page shows (tools/site_shots.sh takes them all)."""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
APP = ROOT / "app"
PAGES = ["app/docs/MANUAL.md", *(f"app/site/{p}" for p in ("start.html", "home.html", "tools.html", "live.html", "app.html", "import.html", "breaks.html", "older.html",
         "landing.md")), "README.md", "docs/NEXT.md", "fmhub.json"]
CARD = "fmhub.json"     # (25 Dec 2026: the Firmware Hub's card said a BEGINNER mode long gone; its `what` alone: `sounds` is artists' names)
# names of things that are on no page of the FM-1: the makers, the machine, a computer's words, a break's title, two of a new FM-1's eight tracks
# (ui/factory.c)
OK = set("""LOAF BREAKER LORD M-VAVE FM-1 FM1 CHOPPAH FLEXOR VST VST3 VST-X VSTI DAW DAWS USB-C USB MIDI CPU WAV MP3 FLAC OGG AIFF DNGN DRGNS
DO NOT UNPLUG UPDATING JIELI AC791N PCM MPL-2.0 MPL GPL AGPL CC BY SA HTML ZIP BPM TEST CI SDK API JS CSS SEO OK SITE LICENSE README MANUAL PRD
MACOS PC LED LEDS KHZ KB MB FL AU CD CDJ IMA ADPCM AC79 OUTDIR DETEST CROSSBREED DOOM
OTG HARDCORE""".split())


OLD = {"app/site/older.html": {"BEGINNER", "AMEN19"}, "docs/NEXT.md": {"BEGINNER", "EXPERT", "TUTORIAL", "TRACKS", "LAB", "ROOM", "AMEN19"},
       "app/docs/MANUAL.md": {"AMEN19"}}    # (what a version of before had; AMEN19 172 until VERSION 7)


def said():
    """every word of every text of the firmware"""
    w = set()
    for f in [*APP.glob("*.[ch]"), *(APP / "ui").glob("*.[ch]"), *(APP / "dsp").glob("*.[ch]"), *(APP / "loader").glob("*.[ch]")]:
        for t in re.findall(r'"((?:[^"\\\n]|\\.)*)"', f.read_text(errors="replace")):
            w |= set(re.findall(r"[A-Z0-9+#./&'-]+", t.replace("\\n", " ")))
    for l in (ROOT / "breaks" / "breaks.txt").read_text().splitlines():    # the built-in breaks, by name
        w |= set(re.findall(r"[A-Z0-9]+", l.upper())) if l.startswith("*") else set()
    return w


def pictures():
    """the manual's pictures: one a page shows and that isn't there, one that no page shows"""
    shown = {}
    for name in PAGES:
        for d, n in re.findall(r"((?:manual/|docs/)?img/)([\w-]+\.(?:png|jpg))", (ROOT / name).read_text()):
            where = "docs/img" if d == "docs/img/" else "app/docs/img" if d == "manual/img/" or name.endswith("MANUAL.md") else "app/site/img"
            shown[f"{where}/{n}"] = name
    bad = [f"{n}: no {p}" for p, n in shown.items() if not (ROOT / p).exists()]
    bad += [f"app/docs/img/{q.name}: no page shows it" for q in sorted((APP / "docs/img").iterdir()) if f"app/docs/img/{q.name}" not in shown]
    print("\n".join(bad + [f"the manual's pictures: {len(shown)} shown" + (f", {len(bad)} to see to (sh tools/site_shots.sh)" if bad else ", all there")]))
    return len(bad)


def main():
    have = said()
    bad = 0
    for name in sys.argv[1:] or PAGES:
        s = (ROOT / name).read_text()
        if name == CARD:
            s = json.loads(s)["what"]
            if len(s) > 300 or re.search(r"[<>{}`]|https?:|www\.", s):
                print(f"{name}: its text is {len(s)} characters (300 at most), or has a link or a sign the hub refuses")
                bad += 1
        s = re.sub(r"<!--.*?-->|<style.*?</style>|<script.*?</script>", lambda m: "\n" * m.group(0).count("\n"), s, flags=re.S)
        s = re.sub(r"\]\([^)]*\)|<[^>]+>|&[a-z]+;", " ", s)
        for i, l in enumerate(s.split("\n"), 1):
            for t in re.findall(r"(?<![A-Za-z0-9_/.-])[A-Z][A-Z0-9+#&'.-]*[A-Z0-9+](?![A-Za-z_])", l):
                u = t.strip("+-.'")
                if len(u) < 2 or u in OK or u in OLD.get(name, ()) or t in have or u in have or re.fullmatch(r"(P|BP|C|B|M|K|A)\d+(-(P|BP|C|B|M|K|A)?\d+)?", u):
                    continue
                if all(q in have or q in OK or q.isdigit() for q in re.split(r"[-+/.]", u) if q):
                    continue
                print(f"{name}:{i}: {t}, a name the FM-1 doesn't write: {l.strip()[:90]}")
                bad += 1
    print("the site's names: " + (f"{bad} the FM-1 doesn't write" if bad else "all the FM-1's"))
    sys.exit(bad + (0 if sys.argv[1:] else pictures()) > 0)


if __name__ == "__main__":
    main()
