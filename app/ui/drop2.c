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
#define DP2 (dx.dp[drop_sel()])          /* [0] EFFECT, [1] LENGTH, FAKE << 3, ENTRY << 5, [2..4] VERSION 43's bank of kicks, bit 23 IN TURN, [5..8] VARY */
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
static uint8_t rt_l, rt_i;               /* (ROTATION's K1, K2: the list, the box in hand) */
static uint8_t b_brl, b_d, dv_due;       /* (the build's break, as bk_broll; the drop asked; VARY's to come) */
static int8_t b_dv[4];                   /* (VARY's, drawn) */
static uint32_t rt_left[NDROPS + 1u][RT_N] PLAT_POOL;   /* (RANDOM is a bag: a list's not come yet, a bit each: all of them once before one comes twice) */
static uint32_t left_was[RT_N] PLAT_POOL;
static uint8_t rt_was[RT_N];
static uint32_t rt_row(uint32_t l) { return l == L_DROP ? NDROPS : drop_sel(); }
static drop_rt_t *rt_at(uint32_t l) { return &dx.rt[rt_row(l)]; }
static uint8_t *dp_raw(uint32_t q)       /* the byte a card is as it is; 0: those below */
{
    switch (q) {
    case Q_BARS: return &set.drop_bars;
    case Q_SWEEP: return &set.drop_sweep;
    case Q_GAP: return &set.drop_gap;
    case Q_CRASH: return &set.drop_crash;
    case Q_RISER: return &set.drop_riser;
    case Q_BKICK: return &set.drop_kick;
    case Q_VPITCH: return &DP2[5];
    case Q_FX: return &DP2[0];
    case Q_LIST: return &rt_l;
    case Q_ITEM: return &rt_i;
    }
    return 0;
}
static uint32_t rt_ord(uint32_t l)       /* (1 RANDOM, 2 IN TURN, 3 AGAIN; none said: VERSION 43's, its bank's) */
{
    uint32_t o = rt_at(l)->ord & 3u;
    return o ? o : l != L_DROP && DP2[4] & 128u ? 2u : 1u;
}
static uint32_t dp_n(uint32_t q) { return q == Q_BRK ? n_breaks + 2u : DP_MAX[q]; }
static uint32_t rt_n(uint32_t q) { return q == Q_PAT ? NPAT + 2u : dp_n(q); }   /* (a list's boxes; PATTERN's: SAME, NEXT, the group playing's sixteen) */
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
        return f > 1u ? 8u : (steps.dm[drop_sel()][11] & 3u) + 4u * f;
    case Q_PAT:                          /* (0xFE: a TEST's of VERSION 43) */
        v = set.drop_after;
        return v == 0xFEu || (v == DROP_SAME && steps.dm[drop_sel()][11] & DM_RND) ? NPAT_ALL + 2u : v == DROP_SAME ? 0u : v + 1u;
    case Q_BRK:
        v = set.drop_brk;
        return v == DBRK_NEXT ? 1u : v == DBRK_RND ? n_breaks + 2u : v && v <= n_breaks ? v + 1u : 0u;
    case Q_ENTRY:
        return d[1] >> 5;
    case Q_KICK:
        v = set.drop_accel;
        return (v & 0xE0u) == AKICK_TAG && (v & 0x1Fu) <= AKICK_BANK ? v & 0x1Fu : 0u;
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
    uint8_t *b = DP2, *r = dp_raw(q), *g = &steps.dm[drop_sel()][11], *o = &rt_at(q == Q_DROP ? L_DROP : rt_l)->ord;
    if (r)
        *r = (uint8_t)v;
    else if (q == Q_ROLL) {
        set.drop_style = RP_DS[v];
        if (v < 10u)
            set.bkeys.bk[BK_BROLL] = (uint8_t)(0xE0u + RP_ROLLS(v));
    } else if (q == Q_LEN)
        b[1] = (uint8_t)((b[1] & ~7u) | v);
    else if (q == Q_KEEP) {
        b[1] = (uint8_t)((b[1] & ~0x18u) | v >> 2 << 3);
        if (v < 8u)
            *g = (uint8_t)((*g & ~3u) | (v & 3u));
    } else if (q == Q_PAT) {
        *g &= (uint8_t)~DM_RND;
        if (v > NPAT_ALL + 1u)
            *g |= DM_RND, v = 0u;
        set.drop_after = (uint8_t)(v ? v - 1u : DROP_SAME);
        if (v == 1u || *g & DM_RND)
            *g |= DM_NEXT;               /* (NEXT by a hand: sure to land on something) */
    } else if (q == Q_BRK)
        set.drop_brk = (uint8_t)(v == 1u ? DBRK_NEXT : v > n_breaks + 1u ? DBRK_RND : v ? v - 1u : 0u);
    else if (q == Q_ENTRY)
        b[1] = (uint8_t)((b[1] & 0x1Fu) | v << 5);
    else if (q == Q_KICK)
        set.drop_accel = (uint8_t)(AKICK_TAG | v);
    else if (q == Q_VSOUND)
        b[6] = b[7] = b[8] = (uint8_t)v;
    else if (q == Q_ORDER)
        *o = (uint8_t)((*o & 128u) | (v + 1u));
    else if (q == Q_DROP) {
        *o = (uint8_t)((*o & 127u) | v >> 3 << 7);
        drop_go(v < NDROPS ? v : drop_sel());
    }
}
static uint32_t rt_place(uint32_t q, uint32_t i) { return q == Q_PAT && i > 1u ? i + set.pgrp % NGRP * NPAT : i; }   /* (a box's place on its card) */
static uint32_t rt_bit(uint32_t q, uint32_t v)   /* (a place's bit in its list, 0 not there) */
{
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
static uint32_t rt_set(uint32_t l)       /* what may come, a bit each: the card's one, or those put in; none ever put in: what its RANDOM drew before */
{
    uint32_t q = RT_Q[l], v = dp_get(q), all = q == Q_PAT ? rt_wrote() : (1u << rt_n(q)) - 1u, m, s;
    if (v < dp_n(q))
        return rt_bit(q, v);
    m = rt_at(l)->m[l] & all;
    if (m)
        return m;
    switch (l) {
    case L_ROLL:                         /* (the five styles, or the one there was, the break rolled with them or not) */
        s = set.drop_style, v = bk_broll();
        m = s == DS_RANDOM ? 0x1Fu : 1u << s;
        s = (m & 7u) << RP_BRK | (m & 8u) | (m & 16u) << 4;
        return v == DROLL_RND ? m | s : v & 1u ? s : m;
    case L_GAP:                          /* (1/8, 1 BEAT, 1/2 BAR) */
        return 0x1Cu;
    case L_PAT:
        m = all & ~3u;
        return m ? m : 1u;
    case L_KICK:                         /* (VERSION 43's bank, else the twenty) */
        m = (DP2[2] | (uint32_t)DP2[3] << 8 | (uint32_t)DP2[4] << 16) << 1 & all;
        return m ? m : all - 1u;
    case L_BRK:
        return all & ~3u;
    case L_FX:                           /* (those heard with any roll and sweep: VINYL REVERSE HALF FREEZE DIVE RADIO LO-FI DIST RING CHOP GATE OCTAVE) */
        return 0x87D5Eu;
    case L_KEEP:                         /* (what the GAP kept, with a FAKE and without) */
        return 0x11u << (steps.dm[drop_sel()][11] & 3u);
    case L_ENTRY:                        /* (never without the kick unless it is asked for) */
        return 7u;
    }
    return all;
}
static uint32_t rt_now(uint32_t l)       /* (a card's place: its one, else the one drawn last) */
{
    uint32_t q = RT_Q[l], v = dp_get(q), i = rt_at(l)->last[l], s;
    if (v < dp_n(q))
        return v;
    s = rt_set(l);
    return i && s & rt_bit(q, i - 1u) ? i - 1u : rt_place(q, nth_bit(s, 0u));
}
static uint32_t rt_draw(uint32_t l)      /* the place this drop takes */
{
    uint32_t q = RT_Q[l], v = dp_get(q), s, m, o = rt_ord(l), i;
    uint32_t *left = &rt_left[rt_row(l)][l];
    drop_rt_t *r = rt_at(l);
    if (v < dp_n(q))
        return v;
    s = rt_set(l);
    i = r->last[l] - 1u;
    if (o != 3u || !r->last[l] || !(s & rt_bit(q, i))) {   /* (AGAIN: the last one, while it is there) */
        v = q == Q_KICK ? ks_now() + 1u : q == Q_BRK ? set.brk + 2u : q == Q_PAT ? pat_cur() + 2u : i;
        m = s & ~rt_bit(q, v);           /* (never the one playing, or the one of the last drop, while there is another) */
        if (l == L_SWEEP && o == 1u && b_style == DS_SWEEP && !b_brl && dp_get(Q_ROLL) == DP_MAX[Q_ROLL])
            m &= ~4u;                    /* (NO ROLL and NONE both by chance: a build always takes something away) */
        m = m ? m : s;
        if (o == 2u) {                   /* (IN TURN: the next box, round) */
            v = rt_bit(q, i) << 1;
            v = r->last[l] && v ? m & ~(v - 1u) : m;
            i = nth_bit(v ? v : m, 0u);
        } else {
            if (!(*left & m))            /* (all of them have come: again) */
                *left = s;
            m &= *left;
            i = nth_bit(m, drop_rand(bits_of(m)));
            *left &= ~(1u << i);
        }
        i = rt_place(q, i);
        r->last[l] = (uint8_t)(i + 1u);
    }
    return i;
}
static void rt_keep(void)                /* (what came last, and what is left: a STOP before the drop gives them back) */
{
    b_d = drop_sel();
    memcpy(rt_was, dx.rt[b_d].last, L_DROP);
    memcpy(left_was, rt_left[b_d], L_DROP * sizeof left_was[0]);
}
static void drop_which(int own)          /* (the DROPS put in rotation: which one comes; its choice is no change of a hand's) */
{
    uint8_t was = set_dirty;
    rt_was[L_DROP] = dx.rt[NDROPS].last[L_DROP];
    left_was[L_DROP] = rt_left[NDROPS][L_DROP];
    if (own) {
        drop_go(rt_draw(L_DROP));
        set_dirty = was;
    }
}
static void drop_late(void)              /* (KICK and BREAK: drawn again when the DROP in hand, or what is lit, changes while it builds) */
{
    uint32_t l, other = b_d != drop_sel();
    if (other)
        rt_keep();
    for (l = L_KICK; l <= L_BRK; l++)
        if (other || !(rt_set(l) & rt_bit(RT_Q[l], rt_at(l)->last[l] - 1u)))
            (void)rt_draw(l);
}
static void drop_draw(uint32_t keep)     /* (a drop asked for: what this one is made of, for the render; keep: a track's own GAP KEEPS) */
{
    const uint8_t *d = DP2;
    int8_t *dvl = dx.rt[drop_sel()].dv;
    uint32_t e, v, i, n = 16u * build_bars;
    v = rt_draw(L_ROLL);
    e = bk_broll();
    b_brl = (uint8_t)(!RP_ROLLS(v) ? 0u : e & 1u && e != DROLL_RND ? e : 1u);   /* (ROLLS 1/2, 1/4: a saved drop's) */
    b_style = RP_DS[v];
    b_sweep = (uint8_t)rt_draw(L_SWEEP);
    b_gap = DROP_GAP[rt_draw(L_GAP) % 6u];
    e = rt_draw(L_FX);
    v = rt_draw(L_KEEP);
    b_gapm = (uint8_t)(keep ? keep : v & 3u);
    b_fake = 0u;
    if (v > 3u) {                        /* (half of the GAP, a beat at most; of 1/16, its silence after it) */
        if (b_gap == 1u)
            b_gap = 2u;
        b_fake = (uint8_t)(b_gap > 7u ? 4u : b_gap / 2u);
    }
    v = rt_draw(L_ENTRY);
    b_in = (uint8_t)(v ? (v & 1u ? 16u : 32u) | (v > 2u ? 128u : 0u) : 0u);
    (void)rt_draw(L_KICK);
    (void)rt_draw(L_BRK);
    v = DF_LEN[(d[1] & 7u) % 5u];
    n = n > b_gap + 1u ? n - 1u - b_gap : 0u;   /* (it ends as the GAP begins) */
    b_fxl = (uint8_t)(v < n ? v : n);
    b_fxn = (uint8_t)(b_fxl + b_gap);
    if (!b_fxl)                          /* (no build, or no room before its GAP) */
        e = 0u;
    b_fxp = (uint16_t)(e && e <= DF_PADS ? 1u << DF_PAD[e - 1u] : 0u);
    b_fxo = (uint16_t)(e > DF_PADS ? 1u << (e - DF_PADS - 1u) : 0u);
    dv_due = 1u;
    for (i = 0; i < 4u; i++) {           /* (from half of it to all of it, up or down: always heard; AGAIN: the same) */
        int32_t a = d[5u + i] > 100u ? 100 : d[5u + i], r = a - (int32_t)drop_rand((uint32_t)a / 2u + 1u);
        if (rt_ord(0u) != 3u || !a || !dvl[i])
            dvl[i] = (int8_t)(drop_rand(2u) ? r : -r);
        b_dv[i] = dvl[i];
    }
}
static void vary_in(int on)              /* (with the drop's kick, ahead as it is, or on the drop; 0: stopped, the kick as it is again) */
{
    if (!on && dv_due) {                 /* (stopped before its drop: what was drawn hasn't had its turn) */
        memcpy(dx.rt[b_d].last, rt_was, L_DROP);
        memcpy(rt_left[b_d], left_was, L_DROP * sizeof left_was[0]);
        dx.rt[NDROPS].last[L_DROP] = rt_was[L_DROP];
        rt_left[NDROPS][L_DROP] = left_was[L_DROP];
        dv_due = 0u;
    }
    if (on ? !dv_due : !dv_k)
        return;
    dv_due = 0u;
    on = on && (b_dv[0] | b_dv[1] | b_dv[2] | b_dv[3]);
    if (!on && !dv_k)
        return;
    memcpy(dv, b_dv, sizeof dv);
    dv_pm = on ? brk_exp2f_c((float)dv[0] * (5.0f / 1200.0f)) : 1.0f;   /* (100: five semitones) */
    dv_k = (uint8_t)(on ? ks_now() + 1u : 0u);
    kick_send();
}
#define DROP2_PAGES
#else
static const char *const ROLL_NAME[10] = {"SNARE ROLL", "KICK ROLL", "KICK+SNARE", "STUTTER", "NO ROLL", "SNARE+BRK", "KICK+BRK", "ALL ROLL", "BRK ROLLS", "KICK CLIMB"};
static const char *const GAP_NAME[6] = {"NONE", "1/16", "1/8", "1 BEAT", "1/2 BAR", "1 BAR"};
static const char *const LEN_NAME[5] = {"1 BEAT", "1/2 BAR", "1 BAR", "2 BARS", "ALL OF IT"};
static const char *const KEEP_NAME[8] = {"NOTHING", "BREAK", "DRUMS", "ECHOES", "FAKE", "FAKE+BRK", "FAKE+DRUMS", "FAKE+ECHO"};
static const char *const IN_NAME[5] = {"ALL", "KICK 1 BAR", "KICK 2 BARS", "BRK 1 BAR", "BRK 2 BARS"};
static const char *const ORD_NAME[3] = {"RANDOM", "IN TURN", "AGAIN"};
static const char *const DP_NAME[Q_N] = {"BARS", "ROLL", "SWEEP", "GAP", "PATTERN", "KICK", "BREAK", "CRASH", "RISER", "BUILD KICK", "VARY PITCH", "VARY SOUND",
                                         "EFFECT", "LENGTH", "IN GAP", "ENTRY", "LIST", 0, "ROTATION", "ORDER", "DROPS"};
static uint32_t rt_q(void) { return RT_Q[rt_l % RT_N]; }
static const char *dp_name(uint32_t p, uint32_t k) { k += p * 4u; return DP_NAME[k == Q_ITEM ? rt_q() : k]; }
static int dp_pct(uint32_t q) { return q != Q_PAT && q < Q_LIST && DP_MAX[q] > 99u; }   /* (a card in per cent) */
static void dp_text(uint32_t q, uint32_t v, char *t)   /* a place in words */
{
    const char *const *n = q == Q_ROLL ? ROLL_NAME : q == Q_SWEEP ? SWEEP_NAME : q == Q_GAP ? GAP_NAME : q == Q_LEN ? LEN_NAME : q == Q_KEEP ? KEEP_NAME
                           : q == Q_ENTRY ? IN_NAME : q == Q_ORDER ? ORD_NAME : 0;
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
        text_cat(t, n ? n[v] : q == Q_LIST ? DP_NAME[RT_Q[v]] : q == Q_IN ? v ? "IN" : "OUT" : q == Q_BRK ? v > 1u ? break_name(v - 2u) : v ? "NEXT" : "SAME"
                 : q == Q_PAT ? "SAME" : dp_pct(q) ? "OFF" : !v ? "NONE" : v == 1u ? "VINYL" : v <= DF_PADS ? BKF_LONG[DF_PAD[v - 1u]] : OVL_NAME[v - DF_PADS - 1u]);
}
static uint32_t rt_of(uint32_t q)        /* (a card's list; RT_N: it has none) */
{
    uint32_t l = 0u;
    while (l < RT_N && RT_Q[l] != q)
        l++;
    return l;
}
static int rt_on(uint32_t l) { return dp_get(RT_Q[l]) >= dp_n(RT_Q[l]); }   /* (by chance) */
static int rt_known(uint32_t l) { return !rt_on(l) || build_on() || (rt_ord(l) == 3u && rt_at(l)->last[l]); }   /* (what comes is said already) */
static uint32_t dp_at(uint32_t q) { return q == Q_IN ? rt_set(rt_l) >> rt_i & 1u : dp_get(q); }   /* (its own: rt_set asks dp_get) */
static void dp_value(uint32_t p, uint32_t k, char *t)
{
    uint32_t q = p * 4u + k, v = dp_at(q), l = rt_of(q);
    if (l < RT_N && v >= dp_n(q)) {      /* (RANDOM 4: ORDER's word, how many are lit) */
        text_cat(t, ORD_NAME[rt_ord(l) - 1u]);
        cat_num(t, " ", (int32_t)bits_of(rt_set(l)), 0);
    } else
        dp_text(q == Q_ITEM ? rt_q() : q, q == Q_ITEM ? rt_place(rt_q(), v) : v, t);
}
static float dp_norm(uint32_t p, uint32_t k)
{
    uint32_t q = p * 4u + k;
    return dp_pct(q) ? (float)dp_get(q) / (float)DP_MAX[q] : -1.0f;
}
static const char *dp_wait(uint32_t p, uint32_t k)
{
    uint32_t q = p * 4u + k, l, on;
    if (q == Q_IN)
        return rt_q() == Q_PAT && !(rt_wrote() >> rt_i & 1u) ? DP_EMPTY : rt_set(rt_l) == 1u << rt_i && (!rt_i || RT_ONE >> rt_l & 1u) ? DP_LAST : 0;
    if (q == Q_ORDER) {
        on = rt_l != L_DROP && (DP2[5] | DP2[6] | DP2[7] | DP2[8]);
        for (l = 0; l < RT_N; l++)
            on |= (uint32_t)(rt_row(l) == rt_row(rt_l) && rt_on(l));
        return nh(on ? 0 : NH_ONE);
    }
    if (!q || (q >= Q_PAT && q <= Q_CRASH) || q > Q_KEEP || q == Q_VPITCH || q == Q_VSOUND)
        return 0;
    return nh(!set.drop_bars ? NH_BARS : q == Q_LEN && !DP2[0] ? NH_DFX : q == Q_KEEP && !set.drop_gap ? NH_GAP
              : q == Q_BKICK && !(rt_set(L_ROLL) & 0x3D6u) ? NH_NOK      /* (SNARE ROLL, STUTTER, SNARE+BRK: no kick in them) */
              : (q == Q_FX || q == Q_LEN) && set.drop_gap < 6u && 16u * DROP_BARS[set.drop_bars % 5u] <= DROP_GAP[set.drop_gap] ? NH_ROOM : 0);
}
static void rt_put(uint32_t l, uint32_t s)   /* these boxes lit: one, the card is on it; several, by chance among them */
{
    uint32_t q = RT_Q[l];
    rt_left[rt_row(l)][l] = 0u;
    if (s & (s - 1u)) {
        rt_at(l)->m[l] = s;
        dp_put(q, dp_n(q));
    } else
        dp_put(q, rt_place(q, nth_bit(s, 0u)));
}
static void rt_open(void)                /* (the box in hand: several lit, the one that came last; one alone, the box beside it, the first to put in) */
{
    uint32_t s = rt_set(rt_l), i = s ? nth_bit(s & (s - 1u) ? rt_bit(rt_q(), rt_now(rt_l)) : s, 0u) : 0u;
    rt_i = (uint8_t)(s & (s - 1u) ? i : i + 1u < rt_n(rt_q()) ? i + 1u : i - 1u);
}
static void dp_turn(uint32_t p, uint32_t k, int32_t d)
{
    uint32_t q = p * 4u + k, l = rt_of(q), s, b = 1u << rt_i;
    int32_t v = clamp((int32_t)dp_at(q) + (dp_pct(q) ? 5 * d : d), 0, (int32_t)(q == Q_ITEM ? rt_n(rt_q()) - 1u : dp_n(q)));
    char t[24];
    if (l < RT_N)
        rt_l = (uint8_t)l;               /* (ROTATION opens on the list of the last card turned) */
    if (q == Q_IN) {                     /* (NONE, SAME, ALL, NOTHING: out as the first one goes in, back as the last one goes) */
        const uint32_t one = RT_ONE >> rt_l & 1u;
        s = rt_set(rt_l);
        rt_put(rt_l, v ? (s == 1u && !one ? 0u : s) | b : s & ~b ? s & ~b : one ? s : 1u);
    } else
        dp_put(q, (uint32_t)v);
    if (q == Q_LIST || l < RT_N)
        rt_open();
    if (q != Q_LIST && q != Q_ITEM)
        changed();
    t[0] = 0;
    dp_value(p, k, t);
    app_say(q == Q_ORDER && rt_l != L_DROP ? "ORDER: ALL ITS LISTS" : dp_name(p, k), t);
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
    static const uint8_t L[8] = {L_KICK, L_FX, L_BRK, L_PAT, L_ENTRY, L_KEEP, L_GAP, L_ROLL};
    char s[20];
    uint32_t i;
    for (i = 0; i < 8u; i++)
        if (rt_on(L[i])) {
            s[0] = 0;
            dp_text(RT_Q[L[i]], rt_now(L[i]), s);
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
        uint32_t in = s >> i & 1u;
        t[0] = 0;
        dp_text(q, rt_place(q, i), t);
        box_in(x, y, bw - 2, h - 3, t, !in ? C_BLOCK : s & (s - 1u) && last == rt_place(q, i) + 1u ? C_AMB : C_HI, in ? C_BLACK : w >> i & 1u ? C_GRAY : C_DIM, 0u);
        if (i == rt_i)
            cv_frame(x - 1, y - 1, bw, h - 1, C_WHITE);
    }
}
#ifdef PLAT_HOST                         /* the scenarios': what was drawn (dgetN: a card's place, q; rtsetN: a list's boxes) */
static int lit_v[5];
static int dp2_cmd(const char *cmd, const char *a, const char *b)
{
    if (!strcmp(cmd, "kbar")) {          /* kbar P BITS: pattern P's (1..16 of the group playing) kick, these steps in each bar */
        uint32_t k;
        for (k = 0; k < 4u; k++)
            kick_bar_set(&pats.p[((uint32_t)atoi(a) - 1u) % NPAT], k, (uint32_t)strtoul(b, 0, 0));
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
                drop_which(1);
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
    if (!strncmp(name, "rtlast", 6))
        return *v = rt_at((uint32_t)atoi(name + 6) % RT_N)->last[atoi(name + 6) % RT_N], 1;
    for (i = 0; i < sizeof P / sizeof P[0]; i++)
        if (!strcmp(name, P[i].n))
            return *v = P[i].v, 1;
    return 0;
}
#endif
#endif
