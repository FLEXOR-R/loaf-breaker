#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""MAKE's two lists (KICK > P > MAKE, app/ui/make2.c; 22 Dec 2026): a kick in two halves, its BASE (what makes the sound) and
its DIRT (what is done to it), each a few settings by name, as the simulator's `kset` takes them; every other setting of that
half is 0. And TRIM: each pair's gain, half dBs, so that every pair is as loud (measured by the kick lab's bench, K-weighted).
And "kept", whole kicks written the same way, both halves and NOTE, ROLL SUB and AIR: the five FLEXOR kept on 24 Dec 2026 (their
listening page's K01 K02 K07 K03 K04), a new FM-1's KICK 12 13 16 19 20 once app/lb_layout.h's LAY_HIS_KICKS is 1. That list isn't in the
repository, which is public, until they have said that everybody may have these: without it the table is left out, and the switch at 1 says so.
Their NAMES are the first two lines of make_kicks.json, in the lists' order: change a line, run this, and nothing saved moves (24 Dec
2026, FLEXOR: plain words a hardcore producer uses for a sound; a BASE is called by the part that makes it, a DIRT by how it sounds;
8 letters, no name in both). SUB's, PUNCH's and HIT's: app/ui/kick2.c K2_MODE.

    python3 tools/make_kicks.py app/ui/make2_tab.h      (regenerate it, never edit it)
    HOST SCENARIO DIR | python3 tools/make_kicks.py --halves   (each `mkdump` of the simulator: that kick's two halves, as JSON)
"""
import json, os, re, sys

FIELDS = {   # the setting's name: its id in make2.c
    # BASE: the layers (percents), the drop, TOK, the modes
    'sub.level': 'MKB_SLVL', 'sub.pitch': 'MKB_SPIT', 'sub.decay': 'MKB_SDEC', 'sub.tone': 'MKB_STON',
    'punch.level': 'MKB_PLVL', 'punch.pitch': 'MKB_PPIT', 'punch.decay': 'MKB_PDEC', 'punch.tone': 'MKB_PTON',
    'grit.level': 'MKB_GLVL', 'grit.pitch': 'MKB_GPIT', 'grit.decay': 'MKB_GDEC', 'grit.tone': 'MKB_GTON',
    'click.level': 'MKB_CLVL', 'click.pitch': 'MKB_CPIT', 'click.decay': 'MKB_CDEC', 'click.tone': 'MKB_CTON',
    'syn.drop': 'MKB_DROP', 'syn.time': 'MKB_TIME', 'syn.shape': 'MKB_SHAPE', 'syn.hold': 'MKB_HOLD', 'syn.asym': 'MKB_ASYM',
    'lab.curve': 'MKB_CURVE', 'tok': 'MKB_TOK', 'tok.type': 'MKB_TOKT', 'tok.pitch': 'MKB_TOKP', 'tok.len': 'MKB_TOKL',
    'src.sub': 'MKB_SUB', 'src.col': 'MKB_COL', 'src.punch': 'MKB_PUN', 'src.p0': 'MKB_P0', 'src.p1': 'MKB_P1', 'src.p2': 'MKB_P2',
    'src.p3': 'MKB_P3', 'src.hit': 'MKB_HIT', 'src.h0': 'MKB_H0', 'src.h1': 'MKB_H1', 'src.h2': 'MKB_H2', 'src.h3': 'MKB_H3',
    'syn.rumble': 'MKB_RUM', 'syn.rtime': 'MKB_RTIME', 'lab.src': 'MKB_STACK', 'bass': 'MKB_RBASS', 'bass.start': 'MKB_RBST',
    'bass.curve': 'MKB_RBCV', 'morph': 'MKB_MORPH',
    # DIRT: the SUB's effect, the drive, DISTO, SCREAM, PRE EQ, SUB SPLIT, HARMONICS, DRIVE ENV, MID EQ, GLUE, WRECK, TAIL
    'sub.fx': 'MKD_SFX', 'sub.fa': 'MKD_SFA', 'sub.fb': 'MKD_SFB', 'sub.wet': 'MKD_SWET', 'drive': 'MKD_DRIVE',
    'disto': 'MKD_DISTO', 't.sub': 'MKD_DSUB', 't.fizz': 'MKD_FIZZ', 't.sus': 'MKD_SUS', 't.drive': 'MKD_DDRV', 't.type': 'MKD_DTYPE',
    't.screech': 'MKD_SCRCH', 't.tail': 'MKD_DTAIL', 'wv.pos': 'MKD_WPOS', 'wv.table': 'MKD_WTAG', 'wv.scan': 'MKD_WSCAN',
    'disto2': 'MKD_SCRM', 'src.sc0': 'MKD_SC0', 'src.sc1': 'MKD_SC1', 'src.sc2': 'MKD_SC2',
    'px.g0': 'MKD_PG0', 'px.g1': 'MKD_PG1', 'px.g2': 'MKD_PG2', 'px.f0': 'MKD_PF0', 'px.f1': 'MKD_PF1', 'px.f2': 'MKD_PF2',
    'px.q': 'MKD_PQ1', 'px.ql': 'MKD_PQ0', 'px.qh': 'MKD_PQ2', 'px.xo': 'MKD_XO', 'px.sg': 'MKD_XLVL', 'px.sdrv': 'MKD_XDRV',
    'px.sdec': 'MKD_XDEC', 'ps.h0': 'MKD_H2', 'ps.h1': 'MKD_H3', 'ps.h2': 'MKD_H4', 'ps.h3': 'MKD_H5', 'ps.e0': 'MKD_DE0',
    'ps.e1': 'MKD_DE1', 'ps.e2': 'MKD_DE2', 'ps.e3': 'MKD_DE3', 'me.g0': 'MKD_MG0', 'me.g1': 'MKD_MG1', 'me.g2': 'MKD_MG2',
    'me.g3': 'MKD_MG3', 'me.f0': 'MKD_MF0', 'me.f1': 'MKD_MF1', 'me.f2': 'MKD_MF2', 'me.f3': 'MKD_MF3', 'me.q0': 'MKD_MQ0',
    'me.q1': 'MKD_MQ1', 'me.q2': 'MKD_MQ2', 'me.q3': 'MKD_MQ3', 'me.push': 'MKD_PUSH', 'me.clip': 'MKD_CLIP', 'me.out': 'MKD_OUT',
    'src.last': 'MKD_LAST', 'wr.type': 'MKD_WT', 'wr.amt': 'MKD_WA', 'wr.tone': 'MKD_WTON', 'wr.mix': 'MKD_WMIX',
    'lab.mode': 'MKD_TMODE', 'lab.amt': 'MKD_TAMT', 'lab.drive': 'MKD_TDRV', 'src.fix': 'MKD_FIX', 'lab.filt': 'MKD_FILT',
    'lab.ftime': 'MKD_FTIME', 'csub': 'MKD_CSUB', 'keq0': 'MKD_E0', 'keq1': 'MKD_E1', 'keq2': 'MKD_E2', 'keq3': 'MKD_E3', 'keq4': 'MKD_E4',
    'keq5': 'MKD_E5', 'keq6': 'MKD_E6', 'keq7': 'MKD_E7', 'keq.ql': 'MKD_EQ0', 'keq.qh': 'MKD_EQ1',
    # (PUNCH's, GRIT's and CLICK's own effects)
    'punch.fx': 'MKD_PFX', 'punch.fa': 'MKD_PFA', 'punch.fb': 'MKD_PFB', 'punch.wet': 'MKD_PWET', 'grit.fx': 'MKD_GFX',
    'grit.fa': 'MKD_GFA', 'grit.fb': 'MKD_GFB', 'grit.wet': 'MKD_GWET', 'click.fx': 'MKD_CFX', 'click.fa': 'MKD_CFA',
    'click.fb': 'MKD_CFB', 'click.wet': 'MKD_CWET',
    # (SCREAM's other three: SUB KEEP, SCREAM, PUSH)
    't2.sub': 'MKD_S2SUB', 't2.scream': 'MKD_S2BRI', 't2.push': 'MKD_S2PSH',
    # (a whole kick's, in neither half)
    'lab.note': 'MKH_NOTE', 'src.roll': 'MKH_ROLL', 'src.air': 'MKH_AIR'}


def val(name, v):
    v = int(round(v))
    if name == 'wv.table':
        v = 0xD0 | v
    assert -128 <= v <= 255, (name, v)
    return v & 255


def half(items, names, kind):
    out, at = [], [0]
    assert len(names) == len(items) and max(map(len, names)) <= 8, names
    for it, name in zip(items, names):
        for k, v in it['set'].items():
            f = FIELDS[k]
            assert f.startswith(kind), (name, k, 'is not in that half')
            if val(k, v) != (50 if f[:5] == 'MKD_E' and f[5:].isdigit() else 0):   # (what is not said: 0, the KICK EQ's 50)
                out.append((f, val(k, v)))
        at.append(len(out) * 2)
    return out, at


def nothing(f):
    return 50 if f[:5] == 'MKD_E' and f[5:].isdigit() else 0


def kept(kicks):
    """whole kicks: first what most of them have, a setting there only if that takes fewer bytes, then each one's own"""
    ks = [{FIELDS[k]: val(k, v) for k, v in it['set'].items()} for it in kicks]
    common = {}
    for f in [f for f in FIELDS.values() if any(f in k for k in ks)]:
        has = [k.get(f, nothing(f)) for k in ks]
        c = max(sorted(set(has)), key=has.count)
        if c != nothing(f) and 1 + sum(v != c for v in has) < sum(v != nothing(f) for v in has):
            common[f] = c
    out, at = list(common.items()), [2 * len(common)]
    for k in ks:
        out += [(f, k.get(f, nothing(f))) for f in FIELDS.values() if k.get(f, nothing(f)) != common.get(f, nothing(f))]
        at.append(2 * len(out))
    return out, at


def halves(text, here):
    """the simulator's mkdump (id value lines) as {"base": {..}, "dirt": {..}}, the settings by name"""
    src = open(os.path.join(here, '..', 'app', 'ui', 'make2.c'), encoding='utf-8').read()
    ids = [x for x in re.findall(r'MK[BD]_\w+', re.sub(r'/\*.*?\*/', '', src[src.index("enum {\n    /* the BASE's"):src.index('static const mk_f_t MK[')], flags=re.S))]
    ids = [x for i, x in enumerate(ids) if x != 'MKB_N']   # (MKB_N: the count, MKD_SFX takes its place)
    name = {v: k for k, v in FIELDS.items()}
    out, cur = [], {'base': {}, 'dirt': {}}
    for m in re.finditer(r'^  mk (?:(\d+) (-?\d+)|end)$', text, re.M):
        if m.group(1) is None:
            out.append(cur)
            cur = {'base': {}, 'dirt': {}}
            continue
        i = ids[int(m.group(1))]
        v = int(m.group(2))
        if i == 'MKD_WTAG':
            v &= 15
        cur['base' if i.startswith('MKB_') else 'dirt'][name[i]] = v
    return out


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    if sys.argv[1] == '--halves':
        print(json.dumps(halves(sys.stdin.read(), here), indent=1))
        return
    d = json.load(open(os.path.join(here, 'make_kicks.json')))
    bn, kn = d['names']['base'], d['names']['dirt']
    assert len(set(bn + kn)) == len(bn + kn), 'a name twice'
    b, bat = half(d['base'], bn, 'MKB_')
    k, kat = half(d['dirt'], kn, 'MKD_')
    trim = d.get('trim') or [[0] * len(kn) for _ in bn]
    assert len(trim) == len(bn) and all(len(r) == len(kn) for r in trim)
    o = ['/* SPDX-License-Identifier: MPL-2.0 */',
         '/* MAKE\'s lists: made by tools/make_kicks.py from tools/make_kicks.json, never edited (make2.c includes it) */']
    for n, names, cells, at in (('BASE', bn, b, bat), ('DIRT', kn, k, kat)):
        o.append('static const char *const MK_%s_NAME[%d] = {%s};' % (n, len(names), ', '.join('"%s"' % x for x in names)))
        o.append('static const uint8_t MK_%s[] = {%s};' % (n, ', '.join('%s, %du' % c for c in cells)))
        o.append('static const uint16_t MK_%s_AT[%d] = {%s};' % (n, len(at), ', '.join('%du' % x for x in at)))
    o.append('static const int8_t MK_TRIM[%d][%d] = {%s};' % (len(bn), len(kn), ', '.join('{%s}' % ', '.join(map(str, r)) for r in trim)))
    o.append('#if LAY_HIS_KICKS                        /* (what the five have in common, then each one\'s own, by MK_KEPT_AT) */')
    if d.get('kept'):
        cells, at = kept(d['kept'])
        o.append('static const uint8_t MK_KEPT[] = {%s};' % ', '.join('%s, %du' % c for c in cells))
        o.append('static const uint16_t MK_KEPT_AT[%d] = {%s};' % (len(at), ', '.join('%du' % x for x in at)))
    else:
        o.append('#error "LAY_HIS_KICKS: make_kicks.json has no list named kept (docs/notes/kick-sound.md, 25 Dec 2026)"')
    o.append('#endif')
    open(sys.argv[1], 'w').write('\n'.join(o) + '\n')


if __name__ == '__main__':
    main()
