/* SPDX-License-Identifier: MPL-2.0 */
/* WHAT IS LIT MAY COME (31 Dec 2026, VERSION 45; FLEXOR: "pouvoir choisir exactement tout ce qui est en rotation avec un mode aléatoire, mais des choses
 * choisies comme par exemple pour les kicks ... un algorithme de drop aléatoire, mais avec des effets choisis seulement ... pousse le concept encore plus
 * loin ... fais un drop mode overhaul en gardant le corps"): ENV › DROP's cards, and what a drop draws. A card's choices are a row of boxes: one lit, always
 * that one; several, chance draws among those alone (the card's last place, "RANDOM 4"). The same for ten lists, RT_Q, each of the eight drops its own
 * boxes (dx.rt), and which of the eight comes (dx.rt[NDROPS]). A list nobody touched has what its RANDOM drew before (rt_set). Included twice by track.c:
 * what a drop draws, before drop_start_k; then the pages */
#ifndef DROP2_PAGES
/* a card is q = 4 x part + knob: BUILD, AFTER, SOUND, EFFECT, ROTATION; then which DROP, PRESETS' */
enum { Q_BARS, Q_ROLL, Q_SWEEP, Q_GAP, Q_PAT, Q_KICK, Q_BRK, Q_CRASH, Q_RISER, Q_BKICK, Q_VPITCH, Q_VSOUND, Q_FX, Q_LEN, Q_KEEP, Q_ENTRY,
       Q_LIST, Q_ITEM, Q_IN, Q_ORDER, Q_DROP, Q_N };
enum { L_ROLL, L_SWEEP, L_GAP, L_PAT, L_KICK, L_BRK, L_FX, L_KEEP, L_ENTRY, L_DROP };   /* (the lists, in ROTATION's order: dx.rt's m[], last[]) */
_Static_assert(L_DROP + 1 == RT_N && L_BRK == RT_BRK, "the lists of dx.rt");
#define RT_ONE ((1u << L_ROLL) | (1u << L_SWEEP) | (1u << L_DROP))   /* (no first box that means nothing, SAME, NONE, ALL: the last one lit stays) */
#define DP2 dp2()                        /* [0] EFFECT, [1] LENGTH, FAKE << 3, ENTRY << 5, [2..4] VERSION 43's bank of kicks, bit 23 IN TURN, [5..8] VARY */
#define DF_PADS 5u
#define DF_N (DF_PADS + 17u)             /* (EFFECT: after ARP's sixteen) */
#define AKICK_BANK (KICK_MEMS + 1u)      /* (KICK, past KICK 20) */
#define DBRK_RND 0xFEu                   /* (BREAK, set.drop_brk) */
#define DM_RND 8u                        /* (PATTERN, a bit beside DM_NEXT, set.drop_after on SAME: what an older firmware reads) */
#define DROLL_RND 13u                    /* (the build's break, bk_broll: a card until VERSION 44, ROLL's now) */
#define RP_BRK 5u                        /* (ROLL's places: 0-4 the styles, 5-8 those with the break rolled too: SNARE KICK BOTH and SWEEP's, 9 KICK CLIMB) */
#define RP_CLIMB 9u
#define RP_ROLLS(v) ((v) - RP_BRK < 4u)
static const uint8_t RP_DS[11] = {DS_SNARE, DS_KICK, DS_BOTH, DS_STUTTER, DS_SWEEP, DS_SNARE, DS_KICK, DS_BOTH, DS_SWEEP, DS_CLIMB, DS_RANDOM};
static const uint8_t RT_Q[RT_N] = {Q_ROLL, Q_SWEEP, Q_GAP, Q_PAT, Q_KICK, Q_BRK, Q_FX, Q_KEEP, Q_ENTRY, Q_DROP};
/* a card's places, 0 the first; a list's chance is the one after them */
static const uint8_t DP_MAX[Q_N] = {4u, 10u, 3u, 6u, NPAT_ALL + 2u, KICK_MEMS + 1u, 0u, 100u, 200u, KICK_MEMS, 100u, 100u, DF_N, 4u, 8u, 5u, RT_N - 1u, 0u, 1u, 2u, NDROPS};
static const uint8_t DF_PAD[DF_PADS] = {PAD_TAPESTOP, PAD_REVERSE, PAD_HALF, PAD_FREEZE, PAD_DUB};
static const uint8_t DF_LEN[5] = {4u, 8u, 16u, 32u, 128u};   /* (EFFECT's LENGTH, in 16ths) */
static uint8_t rt_li[2];                 /* (ROTATION's K1, K2: the list, the box in hand) */
#define rt_l rt_li[0]
#define rt_i rt_li[1]
static uint8_t b_brl, b_d, b_e, dv_due;  /* (the build's break, as bk_broll; the drop asked, the one whose KICK and BREAK come; VARY's to come) */
static int8_t b_dv[4];                   /* (VARY's, drawn) */
static uint32_t rt_left[NDROPS + 1u][RT_N] PLAT_POOL;   /* (RANDOM is a bag: a list's not come yet, a bit each: all of them once before one comes twice) */
static struct { uint32_t left[RT_N]; uint8_t last[RT_N + 4u]; } rt_was[2] PLAT_POOL;   /* (before this drop's draws: b_d's row, last[] and dv[]; b_e's KICK and BREAK) */
static uint32_t left_was;                /* (the DROPS') */
static uint8_t drop_was;
static uint8_t b_say[RT_N];              /* (what chance drew for the build on its way: the place, + 1; 0 nothing, a hand's or a chain's) */
static __attribute__((noinline)) uint8_t *dp2(void) { return dx.dp[drop_sel()]; }
static __attribute__((noinline)) uint8_t *dm11(void) { return &steps.dm[drop_sel()][11]; }   /* (GAP KEEPS, DM_NEXT, DM_RND) */
static uint32_t rt_row(uint32_t l) { return l == L_DROP ? NDROPS : drop_sel(); }
static drop_rt_t *rt_at(uint32_t l) { return &dx.rt[rt_row(l)]; }
static uint8_t *dp_raw(uint32_t q)       /* the byte a card is as it is; 0: those below */
{
    static const uint16_t AT[Q_VPITCH] = {[Q_BARS] = offsetof(settings_t, drop_bars), [Q_SWEEP] = offsetof(settings_t, drop_sweep),
        [Q_GAP] = offsetof(settings_t, drop_gap), [Q_CRASH] = offsetof(settings_t, drop_crash), [Q_RISER] = offsetof(settings_t, drop_riser),
        [Q_BKICK] = offsetof(settings_t, drop_kick)};
    if (q < Q_VPITCH)
        return AT[q] ? (uint8_t *)&set + AT[q] : 0;
    return q == Q_VPITCH ? &DP2[5] : q == Q_FX ? DP2 : q - Q_LIST < 2u ? &rt_li[q - Q_LIST] : 0;
}
static uint32_t rt_ord(uint32_t l)       /* (1 RANDOM, 2 IN TURN, 3 AGAIN; none said: VERSION 43's, its bank's) */
{
    uint32_t o = rt_at(l)->ord & 3u;
    return o ? o : l == L_KICK && DP2[4] & 128u ? 2u : 1u;
}
static uint32_t dp_n(uint32_t q) { return q == Q_BRK ? n_breaks + 2u : DP_MAX[q]; }
static uint32_t rt_n(uint32_t q)         /* (a list's boxes; PATTERN's: SAME, NEXT, the group playing's sixteen) */
{
#if LB_BIG
    if (q == Q_BRK) {                    /* (the VST: SAME, NEXT, then the breaks of its table) */
        uint32_t i = sizeof kfxm.rtb;
        while (i && !kfxm.rtb[i - 1u])
            i--;
        return i + 2u;
    }
#endif
    return q == Q_PAT ? NPAT + 2u : dp_n(q);
}
static uint32_t rt_set(uint32_t l);
static uint32_t dp_get(uint32_t q)       /* a card's place on its wheel */
{
    const uint8_t *d = DP2, *r = dp_raw(q);
    uint32_t v = bk_broll(), s = set.drop_style, f;
    if (r)
        return *r;
    switch (q) {
    case Q_ROLL:
        return s == DS_CLIMB ? RP_CLIMB : s > DS_SWEEP || (v == DROLL_RND && s != DS_STUTTER) ? 10u
               : s == DS_STUTTER || !(v & 1u) ? s : s == DS_SWEEP ? RP_BRK + 3u : RP_BRK + s;
    case Q_LEN:
        return (d[1] & 7u) % 5u;
    case Q_KEEP:                         /* (what the GAP keeps, and FAKE's: 0 OFF, 1 ON, 2 now and then) */
        f = d[1] >> 3 & 3u;
        return f > 1u ? 8u : (*dm11() & 3u) + 4u * f;
    case Q_PAT:                          /* (0xFE: a TEST's of VERSION 43) */
        v = (set.drop_after + 1u) & 255u;   /* (SAME: 0) */
        return v > 254u || (!v && *dm11() & DM_RND) ? NPAT_ALL + 2u : v;
    case Q_BRK:
        v = set.drop_brk;
        return v == DBRK_NEXT ? 1u : v == DBRK_RND ? n_breaks + 2u : v && v <= n_breaks ? v + 1u : 0u;
    case Q_ENTRY:
        return d[1] >> 5;
    case Q_KICK:
        v = set.drop_accel - AKICK_TAG;
        return v <= AKICK_BANK ? v : 0u;
    case Q_VSOUND:                       /* (LENGTH, DRIVE, TONE: three knobs until VERSION 44) */
        v = d[6] > d[7] ? d[6] : d[7];
        return v > d[8] ? v : d[8];
    case Q_ORDER:
        return rt_ord(rt_l) - 1u;
    }
    return dx.rt[NDROPS].ord & 128u ? NDROPS : drop_sel();
}
static void dp_put(uint32_t q, uint32_t v)
{
    uint8_t *b = DP2, *p = dp_raw(q), *g = dm11();
    uint32_t m = 0u;                     /* (the bits of p that stay) */
    if (!p) {
        p = &b[1];
        switch (q) {
        case Q_ROLL:
            if (v < 10u && v != dp_get(q))   /* (ROLLS 1/2, 1/4: until it is turned) */
                set.bkeys.bk[BK_BROLL] = (uint8_t)(0xE0u + RP_ROLLS(v));
            p = &set.drop_style, v = RP_DS[v];
            break;
        case Q_LEN:
            m = 0xF8u;
            break;
        case Q_KEEP:
            if (v < 8u)
                *g = (uint8_t)((*g & ~3u) | (v & 3u));
            m = 0xE7u, v = v >> 2 << 3;
            break;
        case Q_PAT:
            *g &= (uint8_t)~DM_RND;
            if (v > NPAT_ALL + 1u)
                *g |= DM_RND | DM_NEXT, v = 0u;
            if (v == 1u)
                *g |= DM_NEXT;           /* (NEXT by a hand: sure to land on something) */
            p = &set.drop_after, v -= 1u;   /* (SAME: 0xFF) */
            break;
        case Q_BRK:
            p = &set.drop_brk, v = v == 1u ? DBRK_NEXT : v > n_breaks + 1u ? DBRK_RND : v ? v - 1u : 0u;
            break;
        case Q_ENTRY:
            m = 0x1Fu, v <<= 5;
            break;
        case Q_KICK:
            p = &set.drop_accel, v |= AKICK_TAG;
            break;
        case Q_VSOUND:
            b[6] = b[7] = (uint8_t)v, p = &b[8];
            break;
        case Q_ORDER:
            p = &rt_at(rt_l)->ord, m = 128u, v++;
            break;
        case Q_DROP:
            drop_go(v < NDROPS ? v : drop_sel());
            p = &rt_at(L_DROP)->ord, m = 127u, v = v >> 3 << 7;
        }
    }
    *p = (uint8_t)((*p & m) | v);
    if ((q == Q_VPITCH || q == Q_VSOUND) && dv_k && !(b[5] | b[6] | b[7] | b[8])) {   /* (VARY turned OFF: the kick as it was made) */
        dv_k = 0u;
        kick_send();
    }
}
#if LB_BIG
static uint32_t rt_bigs(uint32_t v)      /* (its table: the bit of the place v, 0 not in it; 0: all those there) */
{
    uint32_t i, m = 0u;
    for (i = 0; i < sizeof kfxm.rtb; i++)
        if (kfxm.rtb[i] && kfxm.rtb[i] <= n_breaks && (!v || kfxm.rtb[i] + 1u == v))
            m |= 4u << i;
    return m;
}
static uint32_t rt_place(uint32_t q, uint32_t i) { return q == Q_PAT && i > 1u ? i + set.pgrp % NGRP * NPAT : q == Q_BRK && i > 1u && i < 31u ? kfxm.rtb[i - 2u] + 1u : i; }
#else
static uint32_t rt_place(uint32_t q, uint32_t i) { return q == Q_PAT && i > 1u ? i + set.pgrp % NGRP * NPAT : i; }   /* (a box's place on its card) */
#endif
static uint32_t rt_bit(uint32_t q, uint32_t v)   /* (a place's bit in its list, 0 not there) */
{
#if LB_BIG
    if (q == Q_BRK && v > 1u)
        return rt_bigs(v);
#endif
    if (q == Q_PAT && v > 1u) {
        v -= set.pgrp % NGRP * NPAT;
        if (v < 2u)
            return 0u;
    }
    return v < rt_n(q) ? 1u << v : 0u;
}
static uint32_t rt_wrote(void)           /* (the patterns somebody wrote, SAME and NEXT) */
{
    uint32_t i, m = 3u, g = set.pgrp % NGRP * NPAT;
    pfull[set.pgrp % NGRP] = pat_scan(pats.p);
    for (i = 0; i < NPAT; i++)
        m |= (uint32_t)(pat_wrote(g + i) != 0) << (i + 2u);
    return m;
}
static uint32_t nth_bit(uint32_t m, uint32_t n)
{
    uint32_t i = 0u;
    while (i < 31u && (!(m >> i & 1u) || n--))
        i++;
    return i;
}
static uint32_t bits_of(uint32_t m) { uint32_t n = 0u; for (; m; m &= m - 1u) n++; return n; }
#if LB_BIG
static uint32_t rt_all(uint32_t q) { return q == Q_PAT ? rt_wrote() : q == Q_BRK ? 3u | rt_bigs(0u) : (1u << rt_n(q)) - 1u; }
#else
static uint32_t rt_all(uint32_t q) { return q == Q_PAT ? rt_wrote() : (1u << rt_n(q)) - 1u; }
#endif
static uint32_t rt_set(uint32_t l)       /* what may come, a bit each: the card's one, or those put in; none ever put in: what its RANDOM drew before */
{
    /* (SWEEP all; GAP 1/16 to 1/2 BAR; the patterns written; the twenty kicks; the breaks; ENTRY; DROPS) */
    static const int8_t DEF[RT_N] = {[L_SWEEP] = -1, [L_GAP] = 0x1E, [L_PAT] = ~3, [L_KICK] = ~1, [L_BRK] = ~3, [L_ENTRY] = -1, [L_DROP] = -1};
    uint32_t q = RT_Q[l], v = dp_get(q), all = rt_all(q), m = rt_at(l)->m[l], s;
    if (v < dp_n(q))
        return rt_bit(q, v);
    if (l == L_KICK && !m)               /* (VERSION 43's bank) */
        m = (DP2[2] | (uint32_t)DP2[3] << 8 | (uint32_t)DP2[4] << 16) << 1 & all;
    if (m)                               /* (none of them there any more, breaks taken out, patterns cleared: SAME) */
        return m & all ? m & all : 1u;
    if (l == L_ROLL) {                   /* (the five styles, or the one there was, the break rolled with them or not) */
        s = set.drop_style, v = bk_broll();
        m = s == DS_RANDOM ? 0x1Fu : 1u << s;
        s = (m & 7u) << RP_BRK | (m & 8u) | (m & 16u) << 4;
        return v == DROLL_RND ? m | s : v & 1u ? s : m;
    }
    if (l == L_FX)                       /* (those heard with any roll and sweep: VINYL REVERSE HALF FREEZE DIVE RADIO LO-FI DIST RING CHOP GATE OCTAVE) */
        return 0x87D5Eu;
    if (l == L_KEEP)                     /* (what the GAP kept, with a FAKE and without) */
        return 0x11u << (*dm11() & 3u);
#if LB_BIG
    if (l == L_BRK)
        all &= kfxm.rtd;
#endif
    m = (uint32_t)DEF[l] & all;
    return m ? m : 1u;                   /* (PATTERN, none written: SAME) */
}
#define RT_DRAW 16u
#define rt_draw(l) rt_now((l) | RT_DRAW)
static uint32_t rt_now(uint32_t l)       /* (a card's place: its one, else the one drawn last; rt_draw: the place this drop takes) */
{
    const uint32_t draw = l & RT_DRAW;
    uint32_t q, v, s, m, o, i, *left;
    drop_rt_t *r;
    l &= RT_DRAW - 1u;
    q = RT_Q[l], v = dp_get(q);
    if (draw)
        b_say[l] = 0u;
    if (v < dp_n(q))
        return v;
    if (!draw && build_on() && b_say[l])
        return b_say[l] - 1u;
    s = rt_set(l), r = rt_at(l), o = rt_ord(l);
    i = r->last[l] - 1u;
    m = s & rt_bit(q, i);                /* (none came yet: no bit) */
    if (!draw)
        return m ? i : rt_place(q, nth_bit(s, 0u));
    if (o != 3u || !m) {                 /* (AGAIN: the last one, while it is there) */
        v = q == Q_KICK ? ks_now() + 1u : q == Q_BRK ? set.brk + 2u : q == Q_PAT ? pat_cur() + 2u : i;
        m = l - L_PAT < 3u || bits_of(s) > 2u ? s & ~rt_bit(q, v) : s;   /* (never the one playing, or the one of the last drop, while there is another; of
                                          * two rolls, two effects, a FAKE or none: either, or they would only alternate) */
        if (l == L_SWEEP && o == 1u && b_style == DS_SWEEP && !b_brl && dp_get(Q_ROLL) == DP_MAX[Q_ROLL])
            m = (m & ~4u ? m : s) & ~4u;   /* (NO ROLL and NONE both by chance: a build always takes something away) */
        m = m ? m : s;
        if (o == 2u) {                   /* (IN TURN: the next box, round) */
            v = m & (0u - 2u * rt_bit(q, i));
            i = nth_bit(v ? v : m, 0u);
        } else {
            left = &rt_left[rt_row(l)][l];
            if (!(*left & m))            /* (all of them have come: again) */
                *left = s;
            m &= *left;
            i = nth_bit(m, drop_rand(bits_of(m)));
            *left &= ~(1u << i);
        }
        i = rt_place(q, i);
        r->last[l] = (uint8_t)(i + 1u);
    }
    b_say[l] = (uint8_t)(i + 1u);
    return i;
}
static void rt_io(uint32_t k, uint32_t l, uint32_t n, int back)   /* (row k's lists l .. n - 1, L_DROP and after it VARY's: kept, or given back) */
{
    const uint32_t d = k ? b_e : b_d;
    uint8_t *r = (uint8_t *)&dx.rt[d] + offsetof(drop_rt_t, last), *w = rt_was[k].last;
    for (; l < n; l++) {
        *(back ? r + l : w + l) = back ? w[l] : r[l];
        if (l < L_DROP)
            *(back ? &rt_left[d][l] : &rt_was[k].left[l]) = back ? rt_was[k].left[l] : rt_left[d][l];
    }
}
static void rt_keep(void)                /* (a STOP before the drop gives them back) */
{
    b_d = b_e = drop_sel();
    rt_io(0u, 0u, RT_N + 4u, 0);
    rt_io(1u, L_KICK, L_BRK + 1u, 0);
}
static void drop_which(int own, int got)   /* (the DROPS put in rotation: which one comes; its choice is no change of a hand's; got: drawn already, for a chain) */
{
    uint8_t was = set_dirty;
    if (!got) {
        drop_was = dx.rt[NDROPS].last[L_DROP];
        left_was = rt_left[NDROPS][L_DROP];
        b_say[L_DROP] = 0u;
    }
    memset(b_say, 0, L_DROP);
    if (own) {
        drop_go(rt_draw(L_DROP));
        set_dirty = was;
    }
}
static void drop_late(void)              /* (KICK and BREAK: drawn again when the DROP in hand, or what is lit, changes while it builds) */
{
    uint32_t l, other = b_e != drop_sel();
    if (other) {                         /* (these two alone: the roll and the effect of the one asked are what plays) */
        if (dv_due)
            rt_io(1u, L_KICK, L_BRK + 1u, 1);
        b_e = drop_sel();
        rt_io(1u, L_KICK, L_BRK + 1u, 0);
    }
    for (l = L_KICK; l <= L_BRK; l++)
        if (other || !(rt_set(l) & rt_bit(RT_Q[l], b_say[l] - 1u)))
            (void)rt_draw(l);
}
static void drop_draw(uint32_t keep)     /* (a drop asked for: what this one is made of, for the render; keep: a track's own GAP KEEPS) */
{
    static const uint8_t DF_IN[5] = {0u, 16u, 32u, 128u | 16u, 128u | 32u};   /* (b_in, by ENTRY) */
    const uint8_t *d = DP2;
    int8_t *dvl = rt_at(L_ROLL)->dv;
    uint32_t e, v, i, g, n = 16u * build_bars;
    v = rt_draw(L_ROLL);
    e = bk_broll();
    b_brl = (uint8_t)(!RP_ROLLS(v) ? 0u : e & 1u && e != DROLL_RND ? e : 1u);   /* (ROLLS 1/2, 1/4: a saved drop's) */
    b_style = RP_DS[v];
    b_sweep = (uint8_t)rt_draw(L_SWEEP);
    g = DROP_GAP[rt_draw(L_GAP)];
    e = rt_draw(L_FX);
    v = rt_draw(L_KEEP);
    b_gapm = (uint8_t)(keep ? keep : v & 3u);
    b_fake = 0u;
    if (v > 3u) {                        /* (half of the GAP, a beat at most; of 1/16, its silence after it) */
        if (g == 1u)
            g = 2u;
        b_fake = (uint8_t)(g > 7u ? 4u : g / 2u);
    }
    b_gap = (uint8_t)g;
    b_in = DF_IN[rt_draw(L_ENTRY)];
    (void)rt_draw(L_KICK);
    (void)rt_draw(L_BRK);
    v = DF_LEN[dp_get(Q_LEN)];
    n = n > g + 1u ? n - 1u - g : 0u;    /* (it ends as the GAP begins) */
    v = v < n ? v : n;
    b_fxl = (uint8_t)v;
    b_fxn = (uint8_t)(v + g);
    if (!v)                              /* (no build, or no room before its GAP) */
        e = 0u;
    b_fxp = (uint16_t)(e - 1u < DF_PADS ? 1u << DF_PAD[e - 1u] : 0u);
    b_fxo = (uint16_t)((1u << e) >> (DF_PADS + 1u));
    dv_due = 1u;
    for (i = 0; i < 4u; i++) {           /* (from half of it to all of it, up or down: always heard; AGAIN: the same) */
        int32_t a = d[5u + i] > 100u ? 100 : d[5u + i], r = a - (int32_t)drop_rand((uint32_t)a / 2u + 1u), o = dvl[i] < 0 ? -dvl[i] : dvl[i];
        if (rt_ord(0u) != 3u || o > a || 2 * o < a || !o)   /* (the knob turned since: another) */
            dvl[i] = (int8_t)(drop_rand(2u) ? r : -r);
        b_dv[i] = dvl[i];
    }
}
static void vary_in(int on)              /* (with the drop's kick, ahead as it is, or on the drop; 0: stopped before it. 31 Dec 2026, FLEXOR: "Si un kick a été
                                          * induit par un drop, il faut que ce kick reste ... jusqu'à ce qu'il soit changé": a STOP leaves it) */
{
    if (!dv_due)
        return;
    dv_due = 0u;
    if (!on) {                           /* (what was drawn hasn't had its turn) */
        rt_io(0u, 0u, RT_N + 4u, 1);
        rt_io(1u, L_KICK, L_BRK + 1u, 1);
        dx.rt[NDROPS].last[L_DROP] = drop_was;
        rt_left[NDROPS][L_DROP] = left_was;
        return;
    }
    on = (b_dv[0] | b_dv[1] | b_dv[2] | b_dv[3]) != 0;
    if (!on && !dv_k)
        return;
    memcpy(dv, b_dv, sizeof dv);
    dv_pm = on ? brk_exp2f_c((float)dv[0] * (5.0f / 1200.0f)) : 1.0f;   /* (100: five semitones) */
    dv_k = (uint8_t)(on ? ks_now() + 1u : 0u);
    kick_send();
}
#define DROP2_PAGES
#else
/* the cards' words, one row; W_AT: where a card's begin */
enum { W_ROLL, W_SWEEP = 10, W_GAP = 12, W_LEN = 15, W_KEEP = 20, W_ENTRY = 28, W_ORD = 33, W_IN = 36, W_SAME = 38, W_NONE = 40, W_OFF = 42, W_N };
static const char *const WORD[W_N] = {"SNARE ROLL", "KICK ROLL", "KICK+SNARE", "STUTTER", "NO ROLL", "SNARE+BRK", "KICK+BRK", "ALL ROLL", "BRK ROLLS", "KICK CLIMB",
    "HIGH-PASS", "LOW-PASS", "NONE", "1/16", "1/8", "1 BEAT", "1/2 BAR", "1 BAR", "2 BARS", "ALL OF IT",   /* (SWEEP, its last GAP's first; GAP, its last three LENGTH's first) */
    "NOTHING", "BREAK", "DRUMS", "ECHOES", "FAKE", "FAKE+BRK", "FAKE+DRUMS", "FAKE+ECHO", "ALL", "KICK 1 BAR", "KICK 2 BARS", "BRK 1 BAR", "BRK 2 BARS",
    "RANDOM", "IN TURN", "AGAIN", "OUT", "IN", "SAME", "NEXT", "NONE", "VINYL", "OFF"};
static const uint8_t W_AT[Q_DROP] = {[Q_BARS] = W_NONE, [Q_ROLL] = W_ROLL, [Q_SWEEP] = W_SWEEP, [Q_GAP] = W_GAP, [Q_PAT] = W_SAME, [Q_BRK] = W_SAME, [Q_CRASH] = W_OFF,
    [Q_RISER] = W_OFF, [Q_VPITCH] = W_OFF, [Q_VSOUND] = W_OFF, [Q_FX] = W_NONE, [Q_LEN] = W_LEN, [Q_KEEP] = W_KEEP, [Q_ENTRY] = W_ENTRY, [Q_IN] = W_IN, [Q_ORDER] = W_ORD};
static const char *const DP_NAME[Q_N] = {"BARS", "ROLL", "SWEEP", "GAP", "PATTERN", "KICK", "BREAK", "CRASH", "RISER", "BUILD KICK", "VARY PITCH", "VARY SOUND",
                                         "EFFECT", "LENGTH", "IN GAP", "ENTRY", "LIST", 0, "ROTATION", "ORDER", "DROPS"};
static uint32_t rt_q(void) { return RT_Q[rt_l % RT_N]; }
static const char *dp_name(uint32_t p, uint32_t k) { k += p * 4u; return DP_NAME[k == Q_ITEM ? rt_q() : k]; }
_Static_assert(NPAT_ALL + 2u < 100u, "PATTERN isn't in per cent");
static int dp_pct(uint32_t q) { return DP_MAX[q] > 99u; }   /* (a card in per cent) */
static void dp_text(uint32_t q, uint32_t v, char *t)   /* a place in words */
{
    if (q == Q_KICK || q == Q_BKICK)
        kick_or_same(v, t);
    else if (q == Q_PAT && v)            /* (NEXT says where it lands) */
        cat_num(t, v == 1u ? HD_NEXT : "P", (int32_t)(v == 1u ? pat_to(1u) + 1u : v - 1u), 0);
    else if (q == Q_DROP)
        cat_num(t, "DROP ", (int32_t)v + 1, 0);
    else if (q == Q_BARS && v)
        int_text((int32_t)DROP_BARS[v % 5u], t);
    else if (dp_pct(q) && v)
        num_unit((int32_t)(q == Q_RISER ? 2u * v : v), t, "%");
    else
        text_cat(t, q == Q_LIST ? DP_NAME[RT_Q[v]] : q == Q_BRK && v > 1u ? break_name(v - 2u) : q != Q_FX || v < 2u ? WORD[W_AT[q] + v]
                    : v <= DF_PADS ? BKF_LONG[DF_PAD[v - 1u]] : OVL_NAME[v - DF_PADS - 1u]);
}
static uint32_t rt_of(uint32_t q)        /* (a card's list; RT_N: it has none) */
{
    uint32_t l = 0u;
    while (l < RT_N && RT_Q[l] != q)
        l++;
    return l;
}
static int rt_on(uint32_t l) { return dp_get(RT_Q[l]) >= dp_n(RT_Q[l]); }   /* (by chance) */
static uint32_t rt_state(uint32_t l)     /* (0 its one, or no list; by chance: 1 not known yet, 2 what comes is said already) */
{
    return l >= RT_N || !rt_on(l) ? 0u : (build_on() ? b_say[l] : rt_ord(l) == 3u && rt_set(l) & rt_bit(RT_Q[l], rt_at(l)->last[l] - 1u)) ? 2u : 1u;
}
static uint32_t dp_at(uint32_t q) { return q == Q_IN ? rt_set(rt_l) >> rt_i & 1u : dp_get(q); }   /* (its own: rt_set asks dp_get) */
static void dp_value(uint32_t p, uint32_t k, char *t)
{
    uint32_t q = p * 4u + k, v = dp_at(q), l = rt_of(q);
    if (l < RT_N && v >= dp_n(q)) {      /* (RANDOM 4: ORDER's word, how many are lit) */
        text_cat(t, WORD[W_ORD - 1u + rt_ord(l)]);
        if (rt_ord(l) != 3u)
            cat_num(t, " ", (int32_t)bits_of(rt_set(l)), 0);
        return;
    }
    if (q == Q_ITEM)
        q = rt_q(), v = rt_place(q, v);
    dp_text(q, v, t);
}
static float dp_norm(uint32_t p, uint32_t k)
{
    uint32_t q = p * 4u + k;
    return dp_pct(q) ? (float)dp_get(q) / (float)DP_MAX[q] : -1.0f;
}
static int rt_void(void) { return rt_q() == Q_PAT && !((rt_wrote() | rt_set(rt_l)) >> rt_i & 1u); }   /* (a pattern nobody wrote) */
static const char *dp_wait(uint32_t p, uint32_t k)
{
    uint32_t q = p * 4u + k, l, on;
    if (q == Q_IN)
        return rt_void() ? DP_EMPTY : rt_set(rt_l) == 1u << rt_i && (!rt_i || RT_ONE >> rt_l & 1u) ? DP_LAST : 0;
    if (q == Q_ORDER) {                  /* (the DROPS' list has its own) */
        on = 0u, l = L_DROP;
        if (rt_l != L_DROP)
            on = dp_get(Q_VPITCH) | dp_get(Q_VSOUND), l = 0u;
        do
            on |= (uint32_t)rt_on(l);
        while (++l < L_DROP);
        return nh(on ? 0 : NH_ONE);
    }
    if (!(0x730Eu >> q & 1u))            /* (ROLL SWEEP GAP, RISER, BUILD KICK, EFFECT LENGTH IN GAP: a build's) */
        return 0;
    return nh(!set.drop_bars ? NH_BARS : q == Q_LEN && !DP2[0] ? NH_DFX : q == Q_KEEP && !set.drop_gap ? NH_GAP
              : q == Q_BKICK && !(rt_set(L_ROLL) & 0x3D6u) && !(set.drop_gap && rt_set(L_KEEP) & 0xF0u) ? NH_NOK   /* (SNARE ROLL, STUTTER, SNARE+BRK: no kick in them, nor a FAKE's) */
              : (q | 1u) == Q_LEN && set.drop_bars == 1u && set.drop_gap == 5u ? NH_ROOM : 0);   /* (1 BAR, all of it the GAP's) */
}
static void rt_put(uint32_t l, uint32_t s)   /* these boxes lit: one, the card is on it; several, by chance among them */
{
    uint32_t q = RT_Q[l], v = dp_n(q);
    rt_left[rt_row(l)][l] = 0u;
    if (s & (s - 1u))                    /* (those that can't be seen now, another group's: still in) */
        rt_at(l)->m[l] = s | (rt_on(l) ? rt_at(l)->m[l] & ~rt_all(q) : 0u);
    else
        v = rt_place(q, nth_bit(s, 0u));
    dp_put(q, v);
}
static void rt_open(void)                /* (the box in hand: several lit, the one that came last; one alone, the box beside it, the first to put in) */
{
    uint32_t s = rt_set(rt_l), q = rt_q(), i = s ? nth_bit(rt_bit(q, rt_now(rt_l)), 0u) : 0u;
    if (!(s & (s - 1u)))
        i += i + 1u < rt_n(q) ? 1u : ~0u;
    rt_i = (uint8_t)i;
}
static void dp_turn(uint32_t p, uint32_t k, int32_t d)
{
    uint32_t q = p * 4u + k, l = rt_of(q), s, b = 1u << rt_i;
    int32_t v = clamp((int32_t)dp_at(q) + (dp_pct(q) ? 5 * d : d), 0, (int32_t)(q == Q_ITEM ? rt_n(rt_q()) - 1u : dp_n(q)));
    char t[24];
    if (l < RT_N)
        rt_l = (uint8_t)l;               /* (ROTATION opens on the list of the last card turned) */
    if (q == Q_IN) {                     /* (NONE, SAME, ALL, NOTHING: out as the first one goes in, back as the last one goes) */
        const uint32_t none = ~(RT_ONE >> rt_l) & 1u;
        s = rt_set(rt_l);
        if ((s & b ? 0 : 1) == v)
            rt_put(rt_l, v ? (s == none ? b : s | b) : s & ~b ? s & ~b : none ? none : s);
    } else
        dp_put(q, (uint32_t)v);
    if (q == Q_LIST || l < RT_N)
        rt_open();
    if (q != Q_LIST && q != Q_ITEM)
        changed();
    t[0] = 0;
    dp_value(p, k, t);
    app_say(q != Q_ORDER || rt_l == L_DROP ? dp_name(p, k) : v == 2 ? "THE LAST DROP" : "ORDER: ALL ITS LISTS", t);
}
static void dp_in(uint32_t p) { if (p == 4u && rt_set(rt_l) == 1u << rt_i) rt_open(); }   /* (not on the one alone, which can't go out) */
static int dp_clear(void)                /* (SEL + REC on ROTATION: the box in hand alone; the same press again: those that were lit back) */
{
    static uint32_t m, raw;
    static uint8_t at;
    char t[24];
    uint32_t s = rt_set(rt_l), b = 1u << rt_i, w = rt_row(rt_l) * 28u + rt_l;
    int back = 0;
    t[0] = 0;
    if (pg_part() < 4u)
        text_cat(t, "NOTHING HERE");
    else if (rt_void())
        text_cat(t, DP_EMPTY);
    else {
        uint32_t *lit = &rt_at(rt_l)->m[rt_l];
        back = s == b && at == (uint8_t)w && m;
        if (!back)
            raw = *lit;
        rt_put(rt_l, back ? m : b);
        if (back && m & (m - 1u) && (raw || rt_l - L_PAT < 3u))
            *lit = raw;                  /* (those of another group too; PATTERN, KICK, BREAK never chosen: all there are) */
        m = back ? 0u : s;
        at = (uint8_t)w;
        changed();
        dp_value(4u, 1u, t);
    }
    app_say(pg_part() < 4u ? "CLEAR" : back ? "BACK" : "ONLY", t);
    return 1;
}
static int dp_presets(int32_t d)         /* DROP 1-8; after 8, those put in rotation */
{
    char t[16];
    uint32_t n = NDROPS + (bits_of(dx.rt[NDROPS].m[L_DROP]) > 1u);
    dp_put(Q_DROP, (dp_get(Q_DROP) + (d > 0 ? 1u : n - 1u)) % n);
    dirty();
    t[0] = 0;
    if (rt_on(L_DROP))
        dp_value(5u, 0u, t);
    else
        int_text((int32_t)drop_sel() + 1, t);
    app_say("DROP", t);
    return 1;
}
static void drop_comes(char *t)          /* (the header while it builds: what chance drew for this one, as many names as there is room for) */
{
    static const uint8_t L[7] = {L_DROP, L_KICK, L_FX, L_BRK, L_PAT, L_KEEP, L_ROLL};
    char s[20];
    uint32_t i;
    for (i = 0; i < 7u; i++)
        if (b_say[L[i]] > !(RT_ONE >> L[i] & 1u)) {   /* (never NONE, SAME, NOTHING) */
            s[0] = 0;
            dp_text(RT_Q[L[i]], b_say[L[i]] - 1u, s);
            if (text_n(t) + text_n(s) < 23)
                cat_two(t + text_n(t), " ", s);
        }
}
/* ROTATION: the list in hand, every box by its name: what is lit may come, the last that came amber, the one in hand framed */
static void drop2_list(void)
{
    uint32_t q = rt_q(), n = rt_n(q), s = rt_set(rt_l), i, w = q == Q_PAT ? rt_wrote() : ~0u, last = rt_at(rt_l)->last[rt_l];
    uint32_t nc = q == Q_BRK ? 3u : 4u;  /* (a break's name is long) */
    int32_t h = 106 / (int32_t)((n + nc - 1u) / nc), bw = 232 / (int32_t)nc;
    char t[24];
    if (h > 26)
        h = 26;
    for (i = 0; i < n; i++) {
        int32_t x = 4 + (int32_t)(i % nc) * bw, y = 22 + (int32_t)(i / nc) * h;
        const uint32_t in = s >> i & 1u, v = rt_place(q, i);
#if LB_BIG
        if (q == Q_BRK && !(rt_all(q) >> i & 1u))
            continue;                    /* (a place of the table with no break) */
#endif
        t[0] = 0;
        dp_text(q, v, t);
        box_in(x, y, bw - 2, h - 3, t, !in ? C_BLOCK : s & (s - 1u) && last == v + 1u ? C_AMB : C_HI, in ? C_BLACK : w >> i & 1u ? C_GRAY : C_DIM, 0u);
        if (i == rt_i)
            cv_frame(x - 1, y - 1, bw, h - 1, C_WHITE);
    }
}
#ifdef PLAT_HOST                         /* the scenarios': what was drawn (dgetN: a card's place, q; rtsetN: a list's boxes) */
static int lit_v[5];
static int dp2_cmd(const char *cmd, const char *a, const char *b)
{
    if (!strcmp(cmd, "kbar")) {          /* kbar P BITS: pattern P's (1..16 of the group playing) kick, these steps in each bar; bit 16: in the first alone */
        uint32_t k, m = (uint32_t)strtoul(b, 0, 0);
        for (k = 0; k < 4u; k++)
            kick_bar_set(&pats.p[((uint32_t)atoi(a) - 1u) % NPAT], k, k && m >> 16 ? 0u : m & 0xFFFFu);
        pat_lanes_out();
        return 1;
    }
    if (!strcmp(cmd, "lits")) {          /* lits L N: the drop in hand asked N times, nothing played, the kick and the break drawn put in: list L's boxes that
                                          * came (litseen), how many times each at least and at most (litmin, litmax), twice in a row (litback), builds with
                                          * neither roll nor sweep (litnone) */
        const uint32_t l = (uint32_t)atoi(a) % RT_N, q = RT_Q[l], d0 = drop_sel();
        const uint8_t was = set.brk;
        uint32_t n = (uint32_t)atoi(b), i, k, c[32] = {0}, last = 99u;
        memset(lit_v, 0, sizeof lit_v);
        while (n--) {
            if (l == L_DROP)
                drop_which(1, 0);
            drop_draw(0u);
            i = nth_bit(rt_bit(q, l == L_DROP ? drop_sel() : rt_now(l)), 0u);
            c[i]++;
            lit_v[0] |= 1 << i;
            lit_v[3] += i == last;
            lit_v[4] += b_style == DS_SWEEP && !b_brl && b_sweep == 2u;
            last = i;
            k = rt_now(L_KICK);
            if (k)
                kick_mem_go(k - 1u);
            k = rt_now(L_BRK);
            if (k > 1u)
                set.brk = (uint8_t)(k - 2u);
        }
        for (lit_v[1] = 999, i = 0; i < 32u; i++)
            if (c[i]) {
                lit_v[1] = (int)c[i] < lit_v[1] ? (int)c[i] : lit_v[1];
                lit_v[2] = (int)c[i] > lit_v[2] ? (int)c[i] : lit_v[2];
            }
        set.brk = was;
        dv_due = 0u;
        if (l == L_DROP)
            drop_go(d0);
        return 1;
    }
    return 0;
}
static int dp2_probe(const char *name, int *v)
{
    const struct { const char *n; int v; } P[] = {{"dfxp", b_fxp}, {"dfxo", b_fxo}, {"dfxn", b_fxn}, {"dfxl", b_fxl}, {"dfake", b_fake}, {"dfkd", b_fkd}, {"din", b_in},
        {"dinl", in_left}, {"dbank", (int)rt_now(L_KICK)}, {"dvk", dv_k}, {"dv0", dv[0]}, {"dv1", dv[1]}, {"dv2", dv[2]}, {"dv3", dv[3]},
        {"dgap16", b_gap}, {"dgapm", b_gapm}, {"dbrl", b_brl}, {"dstyle", b_style}, {"dsweep", b_sweep}, {"dbrkr", (int)rt_now(L_BRK)}, {"dpatr", (int)rt_now(L_PAT)},
        {"dpm", (int)(dv_pm * 1000.0f + 0.5f)}, {"rtl", rt_l}, {"rti", rt_i},
        {"litseen", lit_v[0]}, {"litmin", lit_v[1]}, {"litmax", lit_v[2]}, {"litback", lit_v[3]}, {"litnone", lit_v[4]}};
    uint32_t i;
    if (!strncmp(name, "dget", 4))
        return *v = (int)dp_at((uint32_t)atoi(name + 4) % Q_N), 1;
    if (!strncmp(name, "rtset", 5))
        return *v = (int)rt_set((uint32_t)atoi(name + 5) % RT_N), 1;
    if (!strncmp(name, "rtmask", 6))
        return *v = (int)rt_at((uint32_t)atoi(name + 6) % RT_N)->m[atoi(name + 6) % RT_N], 1;
    if (!strncmp(name, "rtnow", 5))
        return *v = (int)rt_now((uint32_t)atoi(name + 5) % RT_N), 1;
    if (!strncmp(name, "rtlast", 6))
        return *v = rt_at((uint32_t)atoi(name + 6) % RT_N)->last[atoi(name + 6) % RT_N], 1;
    for (i = 0; i < sizeof P / sizeof P[0]; i++)
        if (!strcmp(name, P[i].n))
            return *v = P[i].v, 1;
    return 0;
}
#endif
#endif
