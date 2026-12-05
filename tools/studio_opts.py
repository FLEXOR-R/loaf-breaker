#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The Studio's values (5 Dec 2026): the VST core's dump of every setting's values (its core/optdump.c, JSON lines on
stdin) into app/site/editor_opts.js, OPTS: K the settings' keys, each [list, wraps]; L the lists, shared; FXL / FXK the
effects PRESETS goes through (a slot of the chain / a kick's FX1 FX2).
    (cd ../loaf-breaker-vst && ./build/optdump) | tools/studio_opts.py"""
import json
import sys
from pathlib import Path

HEAD = """/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER Studio: every setting's values as the VST's menus list them (tools/studio_opts.py from the VST core's
 * optdump: lb_scan / lb_options / lb_fx_list over every page, the firmware's own values). K: "K|PART|KNOB" the kick's,
 * "SN|HH|CP|PART|KNOB" the drums', "FX|EFFECT|PAGE|KNOB" an effect's page, "P|DOMAIN|TAB|KNOB" the pages'; each
 * [list, wraps]. L: the lists. FXL / FXK: the effects PRESETS goes through (a slot of the chain / a kick's FX1 FX2).
 * Values that follow the state (the breaks, a kick's name) may differ: the FM-1's text is shown then, the list a guide. */
"""


def main():
    lists, idx, keys, fxl, fxk = [], {}, {}, None, None

    def lid(v):
        t = tuple(v)
        if t not in idx:
            idx[t] = len(lists)
            lists.append(v)
        return idx[t]

    for line in sys.stdin:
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
    out = json.dumps({"L": lists, "K": keys, "FXL": fxl, "FXK": fxk}, separators=(",", ":"))
    dst = Path(__file__).resolve().parent.parent / "app" / "site" / "editor_opts.js"
    dst.write_text(HEAD + "const OPTS = " + out + ";\n", encoding="utf-8")
    print(f"{dst}: {len(keys)} settings, {len(lists)} lists, {len(out)} bytes")


if __name__ == "__main__":
    main()
