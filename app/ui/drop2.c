/* SPDX-License-Identifier: MPL-2.0 */
/* DROP 2 (29 Dec 2026, FLEXOR: "cherche aussi une bonne façon d'améliorer le système de drop. je veux pouvoir régler des paramètres aléatoires
 * ou mettre plusieurs kicks possibles dans une banque pour avoir des kicks nouveaux mais choisis a chaque drop ... de façon digeste, garder le
 * coeur mais tout améliorer et pousser plus loin. aussi les effets et les possibilités des drops"): ENV › DROP's parts EFFECT, BANK and VARY,
 * each of the eight drops its own (dx.dp, all 0: the drop as it was), and what chance draws as a drop is asked for (drop_draw): the last place
 * of a wheel, RANDOM, as ROLL and SWEEP always had it. Included by track.c, before drop_start_k; the pages' half at its end */
#ifndef DROP2_PAGES
#define DP2 (dx.dp[drop_sel()])          /* [0] EFFECT, [1] LENGTH, FAKE << 3, ENTRY << 5, [2..4] BANK's kicks, a bit each, bit 23 IN TURN, [5..8] VARY */
#define DF_PADS 5u
#define DF_N (DF_PADS + 17u)             /* (EFFECT's RANDOM: after ARP's sixteen) */
#define AKICK_BANK (KICK_MEMS + 1u)      /* (AFTER's KICK, past KICK 20: the bank) */
#define DBRK_RND 0xFEu                   /* (AFTER's BREAK, set.drop_brk) */
#define DM_RND 8u                        /* (AFTER's PATTERN, a bit beside DM_NEXT, set.drop_after on SAME: what an older firmware reads) */
#define DGAP_RND 6u                      /* (BUILD's GAP) */
#define DROLL_RND 13u                    /* (BUILD's BREAK, bk_broll) */
#define BANK_ALL ((1u << KICK_MEMS) - 1u)
static const uint8_t DF_PAD[DF_PADS] = {PAD_TAPESTOP, PAD_REVERSE, PAD_HALF, PAD_FREEZE, PAD_DUB};
static const uint8_t DF_LEN[5] = {4u, 8u, 16u, 32u, 128u};   /* (EFFECT's LENGTH, in 16ths) */
static uint8_t bank_k, brk_rnd, pat_rnd, b_brl, dv_due, dr_got, bank_was;   /* (drawn: the bank's kick + 1, the break + 1, the pattern, BREAK in the build; VARY's to come) */
static uint32_t bank_left, left_was;     /* (RANDOM: the bank's kicks not come yet, a bit each: all of them once before one comes twice) */
static int8_t b_dv[4];                   /* (VARY's, drawn) */
static int drop_prnd(void)               /* (AFTER's PATTERN on RANDOM; 0xFE: a TEST's of VERSION 43) */
{
    return set.drop_after == 0xFEu || (set.drop_after == DROP_SAME && steps.dm[drop_sel()][11] & DM_RND);
}
static uint32_t bank_in(void) { return (DP2[2] | (uint32_t)DP2[3] << 8 | (uint32_t)DP2[4] << 16) & BANK_ALL; }   /* (the kicks put in) */
static uint32_t bank_mask(void)          /* (the bank's kicks; none put in: all twenty) */
{
    uint32_t m = bank_in();
    return m ? m : BANK_ALL;
}
static uint32_t nth_bit(uint32_t m, uint32_t n)
{
    uint32_t i = 0u;
    while (!(m >> i & 1u) || n--)
        i++;
    return i;
}
static uint32_t bits_of(uint32_t m) { uint32_t n = 0u; for (; m; m &= m - 1u) n++; return n; }
static void bank_draw(void)              /* (never the one playing while the bank has another) */
{
    uint32_t b = bank_mask(), m = b, i;
    if (m & (m - 1u))
        m &= ~(1u << ks_now());
    if (DP2[4] & 128u) {                 /* (IN TURN: the next one after the last) */
        for (i = bank_k ? bank_k : 0u; !(m >> (i % KICK_MEMS) & 1u); i++)
            ;
        i %= KICK_MEMS;
    } else {
        if (!(bank_left & m))            /* (all of them have come: again, the one playing kept for later) */
            bank_left = b;
        m &= bank_left;
        i = nth_bit(m, drop_rand(bits_of(m)));
        bank_left &= ~(1u << i);
    }
    bank_k = (uint8_t)(i + 1u);
}
static void pat_draw(void)               /* (PATTERN RANDOM: one of this group's written, not the one playing) */
{
    uint32_t i, m = 0u, g = set.pgrp % NGRP * NPAT;
    pfull[set.pgrp % NGRP] = pat_scan(pats.p);
    for (i = 0; i < NPAT; i++)
        if (g + i != pat_cur() && pat_wrote(g + i))
            m |= 1u << i;
    pat_rnd = (uint8_t)(m ? g + nth_bit(m, drop_rand(bits_of(m))) : pat_cur());
}
static void drop_late(void)              /* (the drop's BREAK and its bank's KICK: as it is asked for, and while it builds if AFTER or the DROP in
                                          * hand changes) */
{
    if (set.drop_brk == DBRK_RND && !(dr_got & 1u) && n_breaks > 1u) {
        dr_got |= 1u;
        brk_rnd = (uint8_t)((set.brk + 1u + drop_rand(n_breaks - 1u)) % n_breaks + 1u);
    }
    if (set.drop_accel == (AKICK_TAG | AKICK_BANK) && (!(dr_got & 2u) || !(bank_mask() >> (bank_k - 1u) & 1u))) {
        dr_got |= 2u;
        bank_draw();
    }
}
static void drop_draw(void)              /* (a drop asked for: what this one is made of, for the render) */
{
    const uint8_t *d = DP2;
    uint32_t e = d[0], v, i, n = 16u * build_bars;
    if (e >= DF_N)                       /* (what a build likes: the five black keys, DIVE .. GATE) */
        e = 1u + drop_rand(DF_PADS + 9u);
    v = d[1] >> 3 & 3u;
    if (set.drop_gap == DGAP_RND)
        b_gap = DROP_GAP[1u + drop_rand(4u)];
    b_fake = 0u;
    if (v == 1u || (v == 2u && drop_rand(2u))) {   /* (half of the GAP, a beat at most; of 1/16, its silence after it) */
        if (b_gap == 1u)
            b_gap = 2u;
        b_fake = (uint8_t)(b_gap > 7u ? 4u : b_gap / 2u);
    }
    v = d[1] >> 5;
    if (v > 4u)
        v = drop_rand(5u);
    b_in = (uint8_t)(v ? (v & 1u ? 16u : 32u) | (v > 2u ? 128u : 0u) : 0u);
    v = DF_LEN[(d[1] & 7u) % 5u];
    n = n > b_gap + 1u ? n - 1u - b_gap : 0u;   /* (it ends as the GAP begins) */
    b_fxl = (uint8_t)(v < n ? v : n);
    b_fxn = (uint8_t)(b_fxl + b_gap);
    if (!b_fxl)                          /* (no build, or no room before its GAP) */
        e = 0u;
    b_fxp = (uint16_t)(e && e <= DF_PADS ? 1u << DF_PAD[e - 1u] : 0u);
    b_fxo = (uint16_t)(e > DF_PADS ? 1u << (e - DF_PADS - 1u) : 0u);
    v = drop_rand(4u);
    b_brl = (uint8_t)(v ? 1u | (v - 1u) << 2 : 0u);
    dr_got = 0u;
    bank_was = bank_k;
    left_was = bank_left;
    drop_late();
    dv_due = 1u;
    for (i = 0; i < 4u; i++) {           /* (from half of it to all of it, up or down: always heard) */
        int32_t a = d[5u + i] > 100u ? 100 : d[5u + i], r = a - (int32_t)drop_rand((uint32_t)a / 2u + 1u);
        b_dv[i] = (int8_t)(drop_rand(2u) ? r : -r);
    }
}
static void vary_in(int on)              /* (with the drop's kick, ahead as it is, or on the drop; 0: stopped, the kick as it is again) */
{
    if (!on && dv_due) {                 /* (stopped before its drop: the kick drawn hasn't had its turn) */
        bank_k = bank_was;
        bank_left = left_was;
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
static uint8_t bk_at;                    /* (BANK's K1: the kick in hand) */
static const char *const DF_LEN_NAME[5] = {"1 BEAT", "1/2 BAR", "1 BAR", "2 BARS", "ALL OF IT"};
static const char *const DF_FAKE[3] = {"OFF", "ON", "RANDOM"};
static const char *const DF_IN[6] = {"ALL", "KICK 1 BAR", "KICK 2 BARS", "BREAK 1 BAR", "BREAK 2 BARS", "RANDOM"};
static int32_t dp_get(uint32_t q);
static int32_t dp2_get(uint32_t q)       /* (q = 4 x part + knob, from 12) */
{
    const uint8_t *d = DP2;
    return q == 12u ? d[0] : q == 13u ? d[1] & 7 : q == 14u ? d[1] >> 3 & 3 : q == 15u ? d[1] >> 5 : q == 16u ? bk_at
         : q == 17u ? (int32_t)(bank_in() >> bk_at & 1u) : q == 18u ? d[4] >> 7 : q > 19u ? d[q - 15u] : 0;
}
static void dp2_value(uint32_t q, char *t)
{
    uint32_t v = (uint32_t)dp2_get(q);
    if (q == 16u)
        kick_or_same(v + 1u, t);
    else if (q > 19u && v)
        num_unit((int32_t)v, t, "%");
    else if (q != 19u)
        text_cat(t, q == 12u ? v >= DF_N ? "RANDOM" : !v ? "NONE" : v == 1u ? "VINYL" : v <= DF_PADS ? BKF_LONG[DF_PAD[v - 1u]] : OVL_NAME[v - DF_PADS - 1u]
                 : q == 13u ? DF_LEN_NAME[v % 5u] : q == 14u ? DF_FAKE[v % 3u] : q == 15u ? DF_IN[v % 6u]
                 : q == 17u ? v ? "IN" : "OUT" : q == 18u ? v ? "IN TURN" : "RANDOM" : "OFF");
}
static const char *dp2_wait(uint32_t q)
{
    if (q == 12u || q == 13u || q == 14u)
        return nh(!set.drop_bars ? NH_BARS : q == 13u && !DP2[0] ? NH_DFX : q == 14u ? set.drop_gap ? 0 : NH_GAP
                  : 16u * DROP_BARS[set.drop_bars % 5u] <= DROP_GAP[set.drop_gap % 6u] ? NH_ROOM : 0);
    return nh(q > 15u && q < 19u && set.drop_accel != (AKICK_TAG | AKICK_BANK) ? NH_BANK : 0);
}
static void dp2_turn(uint32_t q, int32_t d)
{
    static const uint8_t MAX[12] = {DF_N, 4u, 2u, 5u, KICK_MEMS - 1u, 1u, 1u, 0u, 100u, 100u, 100u, 100u};
    uint8_t *b = DP2;
    int32_t v = clamp(dp2_get(q) + (q > 19u ? 5 * d : d), 0, (int32_t)MAX[q - 12u]);
    uint32_t m = bank_in();
    if (q == 12u)
        b[0] = (uint8_t)v;
    else if (q < 16u) {
        static const uint8_t SH[3] = {0u, 3u, 5u}, MK[3] = {0x07u, 0x18u, 0xE0u};
        b[1] = (uint8_t)((b[1] & ~MK[q - 13u]) | (uint32_t)v << SH[q - 13u]);
    } else if (q == 16u)
        bk_at = (uint8_t)v;
    else if (q == 17u) {                 /* (the first put in is alone; the last taken out: all twenty again) */
        m = v ? m | 1u << bk_at : m & ~(1u << bk_at);
        b[2] = (uint8_t)m, b[3] = (uint8_t)(m >> 8), b[4] = (uint8_t)((b[4] & 0xF0u) | m >> 16);
        bank_left = 0u;
    } else if (q == 18u)
        b[4] = (uint8_t)((b[4] & 0x7Fu) | (uint32_t)v << 7);
    else if (q > 19u)
        b[q - 15u] = (uint8_t)v;
    if (q != 16u && q != 19u)
        changed();
}
/* EFFECT: on the build's time line, in SWEEP's and RISER's places; BANK: the twenty kicks, those in it lit, the one drawn or playing amber, the
 * one in hand framed; VARY: how far chance goes, and where it went */
static void drop2_effect(int32_t x0, int32_t x1, int32_t gx, uint32_t bars)
{
    uint32_t n = DF_LEN[(DP2[1] & 7u) % 5u], f = DP2[1] >> 3 & 3u;
    int32_t w = x1 - x0, x = gx - w * (int32_t)n / (int32_t)(16u * bars), h = (x1 - gx) / 2;
    char t[16];
    t[0] = 0;
    dp2_value(12u, t);
    if (x < x0)
        x = x0;
    if (h > w / (int32_t)(4u * bars))    /* (the FAKE: half the GAP, a beat at most) */
        h = w / (int32_t)(4u * bars);
    if (DP2[0] && gx > x) {
        cv_rect(x, 75, gx - x, 22, C_AMB);
        if (gx - x > 60)
            text_in(x, 75, gx - x, 22, t, C_BLACK, 1, 0);
        else                             /* (its name before it) */
            text_in(x0, 75, x - x0 - 4, 22, t, C_AMB, 1, 1);
    }
    if (f)
        cv_rect(gx, 101, h > 3 ? h : 3, 22, f == 1u ? DR_COL[0] : C_GRAY);
}
static void drop2_bank(void)
{
    uint32_t i, m = bank_in(), now = build_p >= 0.0f && drop_akick() ? drop_akick() - 1u : ks_now();
    char t[4];
    for (i = 0; i < KICK_MEMS; i++) {
        int32_t x = 4 + (int32_t)(i % 5u) * 47, y = 23 + (int32_t)(i / 5u) * 26;
        int in = (int)(m >> i & 1u);
        int_text((int32_t)i + 1, t);
        box_in(x, y, 44, 22, t, i == now ? C_AMB : in ? C_HI : C_BLOCK, i == now || in ? C_BLACK : !m ? C_WHITE : C_GRAY, 0u);
        if (i == bk_at)
            cv_frame(x - 1, y - 1, 46, 24, C_WHITE);
    }
}
static void drop2_vary(void)
{
    uint32_t i;
    for (i = 0; i < 4u; i++) {
        int32_t y = 23 + (int32_t)i * 26, h = DP2[5u + i] * 90 / 100;
        text_in(4, y, 44, 22, DP_NAME[5][i], C_WHITE, 1, 1);
        cv_rect(52, y, 182, 22, C_BLOCK);
        if (h)
            cv_rect(143 - h, y + 3, 2 * h, 16, C_HI);
        cv_rect(142, y, 2, 22, C_GRAY);
        if (h && dv_k == ks_now() + 1u)
            cv_rect(141 + dv[i] * 90 / 100, y, 4, 22, C_WHITE);
    }
}
#ifdef PLAT_HOST                         /* the scenarios': what was drawn (dgetN: a card's place, q) */
static int dp2_probe(const char *name, int *v)
{
    const struct { const char *n; int v; } P[] = {{"dfxp", b_fxp}, {"dfxo", b_fxo}, {"dfxn", b_fxn}, {"dfxl", b_fxl}, {"dfake", b_fake}, {"dfkd", b_fkd}, {"din", b_in},
        {"dinl", in_left}, {"dbank", bank_k}, {"dbankm", (int)bank_mask()}, {"dvk", dv_k}, {"dv0", dv[0]}, {"dv1", dv[1]}, {"dv2", dv[2]}, {"dv3", dv[3]},
        {"dgap16", b_gap}, {"dbrl", b_brl}, {"dbrkr", brk_rnd}, {"dpatr", pat_rnd}, {"dpm", (int)(dv_pm * 1000.0f + 0.5f)}};
    uint32_t i;
    if (!strncmp(name, "dget", 4))
        return *v = (int)dp_get((uint32_t)atoi(name + 4)), 1;
    for (i = 0; i < sizeof P / sizeof P[0]; i++)
        if (!strcmp(name, P[i].n))
            return *v = P[i].v, 1;
    return 0;
}
#endif
#endif
