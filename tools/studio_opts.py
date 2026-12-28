#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The Studio's values: every setting's values, into app/site/editor_opts.js. Two tables, one a generation of the firmware:

OPTS (0.9.43 to 0.9.138): the VST core's dump of every setting's values (its core/optdump.c, JSON lines on stdin): K the settings' keys, each
[list, wraps]; L the lists, shared; FXL / FXK the effects PRESETS goes through (a slot of the chain / a kick's FX1 FX2).
    (cd ../loaf-breaker-vst && ./build/optdump) | tools/studio_opts.py --old
OPTN (from the version with the eight pages on, 25 Dec 2026): asked of this very firmware, over the Studio's own messages (scenario command
edxscan, app/ui/studio.c): K "ADDRESS|NAME" -> [[list, wraps] ..], the lists that setting has had (another under another first knob); an address
k64 (a KICK's part), d1.11 (a drum's), p5.0 (a page's), fDRIVE (an effect's); FXL FXK ROOMS PRESETS' wheels.
    ./build.sh --host && tools/studio_opts.py [HOST]      after any change of a setting's values or name
    .. --keep [HOST]      the lists the file has already stay, after the new ones (28 Dec 2026): when an address of a RELEASED version means
                          another setting now, an FM-1 that isn't updated keeps its knobs in the Studio"""
import json
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DST = ROOT / "app" / "site" / "editor_opts.js"
HEAD = """/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER Studio: every setting's values, to draw it by (tools/studio_opts.py says how; never by hand).
 * OPTS: 0.9.43 to 0.9.138, from the VST core. K: "K|PART|KNOB" the kick's, "SN|HH|CP|PART|KNOB" the drums', "FX|EFFECT|PAGE|KNOB" an effect's
 * page, "P|DOMAIN|TAB|KNOB" the pages'; each [list, wraps]. L: the lists. FXL / FXK: the effects PRESETS goes through (a slot / a kick's).
 * OPTN: the versions since, from the simulator: K: "ADDRESS|KNOB", each its lists (another where the first knob makes it another).
 * Values that follow the state (the breaks, a kick's name) may differ: the FM-1's text is shown then, the list a guide. */
"""


def table():
    lists, idx = [], {}

    def lid(v):
        t = tuple(v)
        if t not in idx:
            idx[t] = len(lists)
            lists.append(list(v))
        return idx[t]
    return lists, lid


def old(lines):
    lists, lid = table()
    keys, fxl, fxk = {}, None, None
    for line in lines:
        if not line.strip():
            continue
        x = json.loads(line)
        if "fxlist" in x:
            if x["fxlist"] == "KICK":
                fxk = x["v"]
            else:
                fxl = x["v"]
            continue
        v = x["v"]
        if x["n"] <= 1 or x["more"] or v == ["-"]:
            continue
        w = x["who"]
        if w == "KICK":
            key = f"K|{x['part']}|{x['knob']}"
        elif w in ("SN", "HH", "CP"):
            key = f"{w}|{x['part']}|{x['knob']}"
        elif w == "FX":
            key = f"FX|{x['part']}|{x['pi']}|{x['knob']}"
        elif x["dom"] == "EFFECTS":
            continue
        else:
            key = f"P|{x['dom']}|{x['tab'] if x['dom'] != 'SOUNDS' else 'BREAK'}|{x['knob']}"
        keys.setdefault(key, [lid(v), x["wrap"]])
    return {"L": lists, "K": keys, "FXL": fxl, "FXK": fxk}


def new(host):
    with tempfile.TemporaryDirectory() as d:
        s = Path(d) / "s.txt"
        s.write_text("wait 4200\nedxscan\n")
        out = subprocess.run([str(host), str(s), d], capture_output=True, text=True, check=True).stdout
    lists, lid = table()
    keys, r = {}, {}
    for line in out.splitlines():
        if not line.startswith("SCAN "):
            continue
        x = json.loads(line[5:])
        v = x["v"]
        if x["n"] == "*":
            r.setdefault(x["a"], v)
            continue
        if len(v) < 2 or len(v) >= 256 or x["n"] in ("SETTING", "RESET", "DICE") or any(t in ("-", "") for t in v):
            continue
        k = keys.setdefault(f"{x['a']}|{x['n']}", [])
        e = [lid(v), x["w"]]
        if e not in k and len(k) < 12:
            k.append(e)
    keys["k66|THIS KICK"] = [[lid([("+" if i > 0 else "") + f"{i} DB" for i in range(-12, 7)]), 0]]   # (0 holds it a moment: the scan stops there)
    if len(keys) < 200:
        raise SystemExit(f"only {len(keys)} settings: is {host} this firmware's?")
    return {"L": lists, "K": keys, **r}


def keep(o, before):
    """o, and what before had that it has no more: each list after o's own"""
    for k, v in before["K"].items():
        for i, w in v:
            t = before["L"][i]
            if not any(o["L"][j] == t for j, _ in o["K"].get(k, [])):
                if t not in o["L"]:
                    o["L"].append(t)
                o["K"].setdefault(k, []).append([o["L"].index(t), w])
    return o


def main():
    a = sys.argv[1:]
    stay = "--keep" in a
    a = [x for x in a if x != "--keep"]
    was = {}
    for line in DST.read_text(encoding="utf-8").splitlines():
        for n in ("OPTS", "OPTN"):
            if line.startswith(f"const {n} = "):
                was[n] = json.loads(line[len(n) + 9:].rstrip(";"))
    if a[:1] == ["--old"]:
        was["OPTS"] = old(sys.stdin)
    else:
        o = new(a[0] if a else ROOT / "app" / "build" / "host" / "loaf-breaker_host")
        was["OPTN"] = keep(o, was["OPTN"]) if stay and "OPTN" in was else o
    DST.write_text(HEAD + "".join(f"const {n} = {json.dumps(was[n], separators=(',', ':'))};\n" for n in ("OPTS", "OPTN") if n in was), encoding="utf-8")
    for n, o in was.items():
        print(f"{DST.name}: {n} {len(o['K'])} settings, {len(o['L'])} lists")


if __name__ == "__main__":
    main()
