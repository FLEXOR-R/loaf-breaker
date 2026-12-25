#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The CI's three lists, read in one place (24 Dec 2026: the scenarios' names stood in one line of loaf.yml, and four tools
took them out of it with a sed: the line moved, each of them said "all good" having looked at nothing).

  tests/ci_list.txt     the public firmware's scenarios, a name a line; after it what its run needs, VAR=VALUE (firstplay
                        LOAF_FRESH=1); # a comment
  tests/ci_custom.txt   the CUSTOMs' (app/lb_custom.h LB_CUSTOM 1; KICKER's and BREAK's own one: by its name, here)
  tests/ci_falls.txt    what falls for now, a line each: NAME STEP [words]: a scenario, layout, glide_holes, a test of tests/*.sh.
                        custom:NAME falls on the CUSTOMs' build alone. layout STEP 42 texts: 42 at most
                        STEP: who repairs it (the build plan's S1b .. S9a)

  tools/ci.py list [public|custom]      the names to run, one a line with their VAR=VALUE (default: this tree's edition).
                                        An empty list, a file that isn't there, a name without its scenario: an error, exit 2
  tools/ci.py edition                   public, custom, kicker or break
  tools/ci.py judge WHAT RESULTS [LOGS] RESULTS a line a name: NAME EXITCODE [SECONDS] [N] (- for a code: skipped). What
                                        falls and is in ci_falls: a warning; what falls and isn't: the error (its first
                                        FAIL lines, from LOGS/NAME.log); what is there and passes: said, TAKE ITS LINE OUT;
                                        what didn't end (a crash, a time-out): always the error. WHAT: scenarios, or tests.
                                        Exit 1 on an error. CI_STRICT=1 (a release): what is known is an error too
"""
import os
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def die(why):
    print(f"ci.py: {why}", file=sys.stderr)
    raise SystemExit(2)


def edition(root=ROOT):
    t = (root / "app/lb_custom.h").read_text()
    for name, macro in (("kicker", "LB_KICKER"), ("break", "LB_BREAK"), ("custom", "LB_CUSTOM")):
        if re.search(rf"^#define {macro} 1\b", t, re.M):
            return name
    return "public"


def lines(path):
    if not path.exists():
        die(f"{path} isn't there")
    for ln in path.read_text().splitlines():
        ln = ln.split("#")[0].strip()
        if ln:
            yield ln.split()


def names(which=None, root=ROOT):
    """[(name, {VAR: VALUE})]: never empty"""
    which = which or edition(root)
    if which in ("kicker", "break"):                 # (its own scenario, whole)
        got = [[which]]
    else:
        got = list(lines(root / ("tests/ci_custom.txt" if which == "custom" else "tests/ci_list.txt")))
    out, seen = [], set()
    for w in got:
        if w[0] in seen:                             # (two branches added it: the lists merge by union, .gitattributes)
            continue
        seen.add(w[0])
        if any("=" not in v for v in w[1:]):
            die(f"{' '.join(w)}: after a name, VAR=VALUE alone")
        if not (root / f"tests/scenarios/{w[0]}.txt").exists():
            die(f"{w[0]} is in the list, tests/scenarios/{w[0]}.txt isn't there")
        out.append((w[0], dict(v.split("=", 1) for v in w[1:])))
    if not out:
        die(f"the {which} list is empty: nothing would be looked at")
    return out


def falls(which, root=ROOT):
    """{name: (step, words, the most it may leave or None)}, this edition's"""
    out = {}
    for w in lines(root / "tests/ci_falls.txt"):
        ed, name = w[0].split(":", 1) if ":" in w[0] else ("public", w[0])
        if len(w) < 2:
            die(f"tests/ci_falls.txt: {w[0]}: who repairs it?")
        if ed == which:
            n = w[2] if len(w) > 2 and w[2].isdigit() else None
            out[name] = (w[1], " ".join(w[2:]), int(n) if n else None)
    return out


def judge(what, results, logs=None, root=ROOT):
    ed = edition(root)
    known = falls(ed, root)
    res, skipped = {}, []
    for w in lines(Path(results)):
        if w[1] == "-":
            skipped.append(w[0])
        else:
            res[w[0]] = (int(w[1]), int(w[3]) if len(w) > 3 and w[3].isdigit() else None)
    if not res:
        die(f"{results}: nothing was run")
    gh = os.environ.get("GITHUB_ACTIONS") == "true"

    def say(kind, text):
        print((f"::{kind}::" if gh else "") + text)

    def why(name):
        p = Path(logs) / f"{name}.log" if logs else None
        if not p or not p.exists():
            return []
        t = p.read_text(errors="replace").splitlines()
        return ([ln for ln in t if ln.startswith("FAIL")] or t[-3:])[:6]

    new, old, ended, back = [], {}, [], []
    for n, (rc, left) in res.items():
        if rc == 0:
            if n in known:
                back.append(n)
        elif rc > 1:                                 # (124 a time-out, 134 139 a crash: never "known")
            ended.append((n, rc))
        elif n in known and (known[n][2] is None or (left is not None and left <= known[n][2])):
            old.setdefault(known[n][0], []).append(n)
        else:
            new.append((n, left))
    good = sum(rc == 0 for rc, _ in res.values())
    k = sum(len(v) for v in old.values())
    print(f"{what} ({ed}): {len(res)} run, {good} pass, {len(res) - good} fall: {k} known, {len(new)} new"
          + (f", {len(ended)} didn't end" if ended else "") + (f"; skipped: {' '.join(skipped)}" if skipped else ""))
    strict = os.environ.get("CI_STRICT") == "1"
    if old:
        say("error" if strict else "warning", f"{what} that fall for now (tests/ci_falls.txt): "
            + " · ".join(f"{s}: {' '.join(sorted(v))}" for s, v in sorted(old.items())))
    for n in back:
        say("notice", f"{n} passes: TAKE ITS LINE OUT of tests/ci_falls.txt ({known[n][0]})")
    if what == "scenarios":                          # (a line for a scenario no list has any more)
        have = {n for n, _ in names(None, root)}
        for n in known:
            if n not in have and not is_test(n, root):
                say("notice", f"{n} isn't in the list any more: TAKE ITS LINE OUT of tests/ci_falls.txt ({known[n][0]})")
    for n, rc in ended:
        say("error", f"{n} DIDN'T END (exit {rc})")
        for ln in why(n):
            print("    " + ln[:200])
    for n, left in new:
        say("error", f"{n} FALLS: " + (f"{left} left, {known[n][2]} known" if n in known else "it isn't in tests/ci_falls.txt"))
        for ln in why(n):
            print("    " + ln[:200])
    return 1 if new or ended or (strict and old) else 0


def is_test(n, root):
    return n in ("layout", "glide_holes", "loader") or (root / f"tests/{n}.sh").exists()


def main():
    a = sys.argv[1:]
    if a[:1] == ["list"]:
        for n, env in names(a[1] if len(a) > 1 else None):
            print(" ".join([n] + [f"{k}={v}" for k, v in env.items()]))
        return 0
    if a[:1] == ["edition"]:
        print(edition())
        return 0
    if a[:1] == ["judge"] and len(a) >= 3:
        return judge(a[1], a[2], a[3] if len(a) > 3 else None)
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main())
