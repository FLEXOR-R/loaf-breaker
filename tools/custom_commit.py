#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
# The CUSTOM's one commit on perso/custom (docs/notes/custom.md): lb_custom.h's LB_CUSTOM 1 and the switches named (the
# functions FLEXOR put back, e.g. SPLASH SFX), breaks/breaks.txt's * marks to breaks/CUSTOM.txt's list. Never on dev.
#   python3 tools/custom_commit.py SPLASH SFX
# (16 Dec 2026, FLEXOR: two FM-1s, two CUSTOMs, their breaks alone differ): BLACK (the default, breaks/CUSTOM.txt, on
# perso/custom-black) or ORANGE (breaks/CUSTOM_ORANGE.txt, on perso/custom-orange) among the words.
#   python3 tools/custom_commit.py ORANGE SPLASH SFX VINYL STUDIO   (STUDIO, 19 Dec 2026: the Studio's link kept)
# (26 Dec 2026, FLEXOR) DRUMS: the snare, the hat, the clap and their LABs' pages back: the BLACK is BLACK SPLASH SFX VINYL STUDIO DRUMS
import re, sys
# (18 Dec 2026, FLEXOR: his two live editions, extensions of the CUSTOM) KICKER: LOAF KICKER (LB_KICKER 1, no break
# built in, perso/kicker); BREAK: LOAF BREAKER BREAK (LB_BREAK 1, CUSTOM BLACK's breaks, perso/break).
#   python3 tools/custom_commit.py KICKER SPLASH SFX
#   python3 tools/custom_commit.py BREAK SPLASH SFX VINYL
# (24 Dec 2026, FLEXOR: "sur la black, on peut enlever un, même deux breaks sans aucun problème, le temps qu'on teste des
# fonctions") OUT=IN, two built-in breaks' names (breaks.txt's, before the space): OUT's samples left out of the image, its
# number kept, playing IN's under the name "=IN" (the same BPM, on the same grid): the breaks after it, the player's own, keep
# the numbers their patterns, splits and keys are saved by.
#   python3 tools/custom_commit.py BLACK SPLASH SFX VINYL STUDIO TOASPC=TOASLEEP175
ED = ('BLACK', 'ORANGE', 'KICKER', 'BREAK')
keep = [a for a in sys.argv[1:] if a not in ED and '=' not in a]   # e.g. SPLASH SFX
swap = dict(a.split('=') for a in sys.argv[1:] if '=' in a)
LIST = 'breaks/CUSTOM_ORANGE.txt' if 'ORANGE' in sys.argv[1:] else 'breaks/CUSTOM.txt'
KICKER = 'KICKER' in sys.argv[1:]
s = open('app/lb_custom.h').read()
s = s.replace('#define LB_CUSTOM 0', '#define LB_CUSTOM 1', 1)
for e in ('KICKER', 'BREAK'):
    if e in sys.argv[1:]:
        s, n = re.subn(r'#define LB_%s 0' % e, '#define LB_%s 1' % e, s)
        assert n == 1, e
for k in keep:
    s, n = re.subn(r'#define LB_CUSTOM_%s 0' % k, '#define LB_CUSTOM_%s 1' % k, s)
    assert n == 1, k
if not {'ORANGE', 'KICKER', 'BREAK'} & set(sys.argv[1:]):   # (26 Dec 2026: ARP's second sixteen, dsp/ovl2.h, the BLACK's)
    s, n = re.subn(r'#define LB_FX2 0', '#define LB_FX2 1', s)
    assert n == 1, 'LB_FX2'
    s, n = re.subn(r'#define LB_VIS 0', '#define LB_VIS 1', s)
    assert n == 1, 'LB_VIS'
    s, n = re.subn(r'#define LB_KM3 0', '#define LB_KM3 1', s)   # (27 Dec 2026: the kick's second round, dsp/kick.h kick_src_t's last four bytes)
    assert n == 1, 'LB_KM3'
    s, n = re.subn(r'#define LB_KEQ 0', '#define LB_KEQ 1', s)   # (27 Dec 2026: the kick's EQs, further; its four things each have their line in app/lb_custom.h)
    assert n == 1, 'LB_KEQ'
    s, n = re.subn(r'#define LB_KM4 0', '#define LB_KM4 1', s)   # (28 Dec 2026: its third round; its six sounds each have their line in app/lb_custom.h)
    assert n == 1, 'LB_KM4'
open('app/lb_custom.h', 'w').write(s)
want = [] if KICKER else [l.strip() for l in open(LIST) if l.strip() and not l.startswith('#')]
out, seen = [], set()
for l in open('breaks/breaks.txt'):
    m = re.match(r'^([*-])(=?)(\s+)(\S+)', l)
    if m:
        on = m.group(4) in want
        if on: seen.add(m.group(4))
        l = ('*' if on else '-') + re.sub(r'\s+#\d+(?=\s*$)', '', l[1:])   # (#N, a place in the public bank: not in a CUSTOM's)
    out.append(l)
assert (want or KICKER) and seen == set(want), set(want) - seen
IN = re.compile(r'^(\*=?\s+)(\S+)(\s+)(\S+)(\s+\d+\s+\d+\s+)(.*\S)\s*$')
for a, b in swap.items():
    at = {m.group(6).split()[0]: (i, m) for i, m in ((i, IN.match(l)) for i, l in enumerate(out)) if m}
    (i, x), (_, y) = at[a], at[b]
    assert x.group(4) == y.group(4), (a, b, 'not the same BPM')
    name = '=' + y.group(6)
    name = name if len(name) < 12 else name.rstrip('0123456789 ')   # (11 characters at most: its tempo left out)
    out[i] = x.group(1) + y.group(2) + x.group(3) + x.group(4) + x.group(5) + name + '\n'
open('breaks/breaks.txt', 'w').write(''.join(out))
