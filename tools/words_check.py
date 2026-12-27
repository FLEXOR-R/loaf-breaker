#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Every text of app/ui/words.c in its place, by the FM-1's own fonts (24 Dec 2026): a sentence, a hint, a message of the header 212 px in
FONT_XS, why a card turned isn't heard (NH_*, and NH below) behind its NOT HEARD: ; a line of the foot 232, a chip 50 in FONT_T; WHAT'S NEW 182 beside a button's box, 212 alone; each line of what a RESET puts back (a /
between two) 144. A black key's label (27 Dec 2026, FLEXOR: three letters; ARP's thirty-two effects, the eighteen TRICKS): three characters, 18 px in FONT_T (its box holds
them unsqueezed), no two alike, none a function's own (ui/common.c BKF_NAME). A word changed, a line added: run it
(tools/layout_check.sh does). Exit 1: one too wide; 2: no simulator, nothing found.   tools/words_check.py [SIMULATOR]"""
import os, re, subprocess, sys, tempfile
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
H = sys.argv[1] if len(sys.argv) > 1 else R + '/app/build/host/loaf-breaker_host'
src = re.sub(r'/\*.*?\*/', '', open(R + '/app/ui/words.c').read(), flags=re.S)
STR = r'"((?:[^"\\]|\\.)*)"'
found = []                               # (name, place, text)
NH = ('OFF_CHS', 'OFF_BSQ', 'CN_PLAYS', 'FX_OFF', 'FX_KILON', 'FX_KILOFF', 'SP_NOFX', 'SP_FADER', 'SP_MUTED')   # (a picture's words too)
defs = {}
for n, rest in re.findall(r'^#define (\w+) (".*)$', src, re.M):
    defs[n] = re.findall(STR, rest)
    if n.startswith('NH_') and not n.startswith('NH_IS_') or n in NH:
        found += [(n, 'head', defs['NOT_HEARD'][0] + s) for s in defs[n]]
    k = 'head' if n.startswith('HD_') or n.endswith('_LINE') or n == 'KP_NEW' else 'tab' if n.startswith('T_') else 'foot'
    found += [(n, k, s) for s in defs[n]]
for n, body in re.findall(r'(\w+)(?:\[[^\]]*\])+ = \{(.*?)\};', src, re.S):
    if n == 'NEWS':
        found += [(n, 'news' if b else 'head', s) for b, s in re.findall(r'\{' + STR + ', ' + STR + r'\}', body)]
        continue
    k = 'head' if n.endswith('_SAY') or n in ('HINT', 'NEWS_SAVE') else 'key' if n == 'TK_LAB' else 'chip' if n.endswith('_PART') or n in ('BTN_NAME', 'WORD_NEW') else 'foot'
    found += [(n, k, s) for s in re.findall(STR, body)]
found = [(n, 'tell', l) for n, k, s in found if n in ('RS_TELL', 'RS_WIPED') for l in s.split('/')] + \
        [f for f in found if f[0] not in ('RS_TELL', 'RS_WIPED')]
L2 = open(R + '/app/dsp/ovl2.h').read()   # (26 Dec 2026: ARP's second sixteen: the tile's name, a black key's label; its K3's lists, on a card)
found += [(i, k, s) for i, nm, lab in re.findall(r'^ *X\((OV_\w+), ' + STR + ', ' + STR, L2, re.M) for k, s in (('tile', nm), ('key', lab))]
found += [(n, 'card', s) for n, four in re.findall(r'^ *Y\((\w+), (.*)\) \\', L2, re.M) for s in [n] + re.findall(STR, four)]
OV = re.search(r'^#if LB_FX2[^\n]*\n[^\n]*A\[OVL_N\] = \{(.*?)OVL2_LIST', open(R + '/app/ui/ovl.c').read(), re.S | re.M).group(1)   # (EFFECTS' sixteen, with EFFECTS 2)
found += [('bk_nm', 'key', s) for s in re.findall(STR, OV)]
own = re.findall(STR, re.search(r' BKF_NAME\[BKF_N\] = \{(.*?)\n *\};', open(R + '/app/ui/common.c').read(), re.S).group(1))
labs = [s for _, k, s in found if k == 'key']
odd = [s for i, s in enumerate(labs) if len(s) != 3 or s in own or s in labs[:i]]
if len(found) < 100 or len(own) < 51 or not os.path.exists(H):
    sys.exit(print('words_check: %d texts found, simulator %s' % (len(found), H)) or 2)
with tempfile.TemporaryDirectory() as d:
    open(d + '/t.txt', 'w').write(''.join('tw %s\n' % s for _, _, s in found if s.strip()))
    out = subprocess.run([H, d + '/t.txt', d], capture_output=True, text=True, errors='replace').stdout
W = {l.split(' ', 4)[4]: [int(x) for x in l.split()[1:4]] for l in out.split('\n') if l.startswith('TW ')}
MAX = {'head': (0, 212), 'foot': (1, 232),   # (a line of the foot is drawn in FONT_T when FONT_XS doesn't hold it: common.c text_in)
        'news': (0, 182), 'tell': (0, 144), 'chip': (1, 50), 'tab': (1, 60), 'tile': (0, 51), 'key': (1, 18), 'card': (0, 54)}
bad = [(n, k, W[s.strip()][MAX[k][0]] if s.strip() in W else W.get(s, [999] * 3)[MAX[k][0]], s) for n, k, s in found if s.strip()]
bad, top = [b for b in bad if b[2] > MAX[b[1]][1]], max(b[2] for b in bad if b[1] == 'head')
for n, k, w, s in bad:
    print('WIDE %-10s %-4s %3d px of %d: %s' % (n, k, w, MAX[k][1], s))
for s in odd:
    print('LABEL %s: not three letters, two keys\' or a function\'s own (BKF_NAME)' % s)
print('words_check: %d texts of ui/words.c and dsp/ovl2.h measured, the widest sentence %d px of 212, %d too wide; %d black keys\' labels, %d to change' % (len(found), top, len(bad), len(labs), len(odd)))
sys.exit(1 if bad or odd else 0)
