/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: ENV, where TAP TEMPO was: TRACKS (the patterns in an order, their loops, DROPs between them), PLAY
 * (a track from its start, or from an item: back to HOME as it starts) and DROP (the build's bars, the pattern after
 * the drop, the drop's break and crash). ENV again: the next part. The track plays from the main loop: as a pattern
 * comes into the last bar of its last loop, the next item is asked for (a pattern: in at the loop's end, pat_next; a
 * DROP: the build from the next bar, then the drop into the pattern after it). (Part of app.c's unity: included
 * there in order.) */

static void page_say(void);
static void break_ask(uint32_t i);      /* (scene.c) */
#define NTPART 10u
static const char *const TPART[NTPART] = {"TRACKS", "PLAY", "DROP", "KNOB", "BUILD", "RESET", "BUILD BRK", "DROP BANK",
                                          "CHAIN", "BRK CHAIN"};
#if LB_CUSTOM                            /* (14 Dec 2026, FLEXOR's CUSTOM: TRACKS and PLAY out, the chains kept) */
#define NTORD 6u
static const uint8_t TORDER[NTORD] = {2u, 4u, 6u, 7u, 8u, 9u};
#elif MS_NOTRK && MS_NOBCH
#define NTORD 2u
static const uint8_t TORDER[NTORD] = {2u, 8u};
#elif MS_NOTRK
#define NTORD 3u
static const uint8_t TORDER[NTORD] = {2u, 8u, 9u};
#else
#define NTORD 5u
static const uint8_t TORDER[NTORD] = {0u, 1u, 2u, 8u, 9u};   /* (8 Dec 2026, FLEXOR: CHAIN, BRK CHAIN last) */   /* (0.9.58, FLEXOR: DROPS, DROP 1-8, last) */   /* (0.9.50, FLEXOR: BREAK after BUILD, the break in the build) */
#endif
#define DM_NEXT 4u                       /* (steps.dm[][11]: bits 0-1 GAP KEEPS, bit 2 this drop's NEXT: drop_lands) */
#define NGPART 8u                        /* (GLO's parts' code: MIDI, PITCH (SOUNDS' BREAK), SETUP, EFFECTS, FX SET,
                                          * RESET; SYSTEM shows GLO_ORD's) */
#define RST_ON (ui.page == PG_GLOBAL && ui.gpage == 5u)   /* (GLO RESET: drawn and turned by ENV's code here) */
#include "reset.c"                       /* (GLO's RESET) */
static const char *const DS_NAME[DS_N] = {"SNARE ROLL", "KICK ROLL", "KICK+SNARE", "STUTTER", "SWEEP ONLY", "RANDOM"};
static const char *const SWEEP_NAME[4] = {"HIGH-PASS", "LOW-PASS", "NONE", "RANDOM"};
static uint32_t drop_rng = 0x2545F491u;
static uint32_t drop_rand(uint32_t n)    /* 0..n-1, by chance (the drops unlike each other) */
{
    drop_rng = drop_rng * 1664525u + 1013904223u + plat_ms();
    return (drop_rng >> 16) % n;
}
static const char *const TRK_END_NAME[3] = {"LOOP", "STOP", "HOLD"};

static track_t *trk_now(void) { return &pats.trk[set.trk % NTRACKS]; }
/* (0.9.58, FLEXOR) a track's DROP item: its drop, bits 3-6 of its byte (bits 0-2 its STUTTER, its GAP KEEPS): 0 the
 * drop selected, 1..8 DROP n; and its build's length in bars */
static uint32_t trk_dropn_of(uint32_t tr, uint32_t i) { return steps.tb[tr % NTRACKS][i % TRK_ITEMS] >> 3 & 15u; }
static uint32_t drop_bars_of(uint32_t n)   /* (n: 0 the drop selected, 1..8 DROP n) */
{
    return DROP_BARS[(n && n - 1u != drop_sel() ? steps.dm[(n - 1u) % NDROPS][0] : set.drop_bars) % 5u];
}
static uint32_t trk_dbars(const track_t *t, uint32_t i) { return drop_bars_of(trk_dropn_of((uint32_t)(t - pats.trk), i)); }
static void drop_go(uint32_t n)          /* DROP n+1 selected: the one set into its memory, the new one out of its own */
{
    n %= NDROPS;
    if (n == drop_sel())
        return;
    dm_put(steps.dm[drop_sel()]);
    steps.dsel = (uint8_t)n;
    dm_get(steps.dm[n]);
    changed();
    ui.redraw |= RG_BLOCKS | RG_FOOT | RG_HEAD;
}
#define TRK_FROM (trk_now()->rsv[0])     /* LOAF BREAKER: the track's first item (TRACKS: SEL + PLAY; PLAY's FROM), saved
                                          * with it */
static uint8_t *trk_brk(uint32_t i) { return &steps.tb[set.trk % NTRACKS][i % TRK_ITEMS]; }   /* (the item's break) */
static uint8_t *trk_kick(uint32_t i) { return &steps.tk[set.trk % NTRACKS][i % TRK_ITEMS]; }   /* (LOAF BREAKER: its
                                          * kick: 0 the one playing, n KICK n) */
static uint8_t trk_kick_due;             /* (a track's next item's kick, + 1: taken as its pattern comes in) */
static void kick_mem_go(uint32_t n);
static void trk_kick_go(uint32_t i, int now)   /* a pattern item coming: its own kick, now or as it comes in */
{
    uint32_t k = *trk_kick(i);
    trk_kick_due = 0u;
    if (!k || k > KICK_MEMS || k - 1u == set.kslot % KICK_MEMS)
        return;
    if (now)
        kick_mem_go(k - 1u);
    else
        trk_kick_due = (uint8_t)k;
}
static int trk_is_pat(const track_t *t, uint32_t i)
{
    uint32_t v = t->it[i % TRK_ITEMS];
    return v != TI_END && v != TI_DROP && v != TI_GAP;
}
static void trk_brk_go(uint32_t i)       /* a pattern item coming: its own break, if it has one (at the bar's end) */
{
    uint32_t b = *trk_brk(i);
    if (b && b <= n_breaks && b - 1u != set.brk)
        break_ask(b - 1u);
}
static uint32_t trk_len(const track_t *t)   /* its items before the END */
{
    uint32_t n = 0u;
    while (n < TRK_ITEMS && t->it[n] != TI_END)
        n++;
    return n;
}
static uint32_t trk_bars(const track_t *t)   /* how long it plays, in bars (the drops' builds counted) */
{
    uint32_t i, b = 0u, n = trk_len(t), lb = pat_len() / 16u;
    for (i = 0; i < n; i++)
        b += t->it[i] == TI_DROP ? trk_dbars(t, i) : t->it[i] == TI_GAP ? 0u : (uint32_t)t->rep[i] * lb;
    return b;
}
/* LOAF BREAKER TEST: a track playing, where it is in bars (done of total), and the bars left before its next DROP
 * (-1: none next); 0 when no track plays */
static int trk_where(const brk_status_t *st, uint32_t *done, uint32_t *total, int32_t *drop_in)
{
    const track_t *t = trk_now();
    uint32_t i, b = 0u, lb = pat_len() / 16u, pos = ui.trk_pos % TRK_ITEMS, n = trk_len(t), in, item;
    if (!TRK_ON || !n)
        return 0;
    if (!lb)
        lb = 1u;
    for (i = 0; i < pos && i < n; i++)
        b += t->it[i] == TI_DROP ? trk_dbars(t, i) : t->it[i] == TI_GAP ? 0u : (uint32_t)t->rep[i] * lb;
    item = t->it[pos] == TI_DROP ? trk_dbars(t, pos) : (uint32_t)t->rep[pos] * lb;
    in = t->it[pos] == TI_DROP ? 0u : (uint32_t)ui.trk_loops * lb + (st->step >= 0 ? (uint32_t)st->step / 16u : 0u);
    if (in > item)
        in = item;
    *done = b + in;
    *total = trk_bars(t);
    *drop_in = -1;
    for (i = pos + 1u; i < n && t->it[i] == TI_GAP; i++)
        ;
    if (i < n && t->it[i] == TI_DROP && t->it[pos] != TI_DROP)
        *drop_in = (int32_t)(item - in);
    return 1;
}
static int trk_pat_from(const track_t *t, uint32_t i, int wrap)   /* the first pattern item at i or after (wrap: from
                                          * the start again past the END), -1 none */
{
    uint32_t n = trk_len(t), k;
    for (k = 0; k < (wrap ? 2u * TRK_ITEMS : TRK_ITEMS); k++, i++) {
        if (i >= n) {
            if (!wrap || !n)
                return -1;
            i = 0u;
        }
        if (t->it[i] != TI_DROP && t->it[i] != TI_GAP)
            return (int)i;
    }
    return -1;
}

/* the drop asked for: a build into pattern to (its drums ready for the render), or (building) the drop at the
 * next bar */
static uint8_t drop_kick_want, drop_kick_back;   /* LOAF BREAKER: the build's kick (+ 1, 0: the one playing), and the
                                          * one to come back at the drop (+ 1) */
static void drop_start_k(uint32_t to, int item);
static uint8_t b_stut;                   /* (0.9.26, FLEXOR: this build's STUTTER, a track's DROP item's K3: the break
                                          * rolled over the BUILD's style; kept in the item's break byte, a DROP's unused:
                                          * bit 0; bits 1-2 its K4, what the GAP keeps, b_gapm) */
static const char *const GAPM_NAME[4] = {"NOTHING", "BREAK", "DRUMS", "ECHOES"};
#define AKICK_TAG 0xA0u                  /* (DROP's K3 AFTER DROP KICK in set.drop_accel, TEMPO RISE's byte: the tag | 0..20) */
static uint32_t drop_akick(void)         /* (29 Nov 2026, FLEXOR: "met after drop kick sur k3 dans drop": the kick the drop
                                          * brings in, 0 SAME, n KICK n) */
{
    uint32_t v = set.drop_accel;
    return (v & 0xE0u) == AKICK_TAG && (v & 0x1Fu) <= KICK_MEMS ? v & 0x1Fu : 0u;
}
static void kick_or_same(uint32_t k, char *t)   /* (0 SAME, n KICK n) */
{
    text_cat(t, k && k <= KICK_MEMS ? "KICK " : "SAME");
    if (t[0] == 'K')
        int_text((int32_t)k, t + 5);
}
static void drop_kick_text(char *t) { kick_or_same(set.drop_kick, t); }   /* (the Studio's) */
static void drop_start(uint32_t to) { drop_start_k(to, -1); }
/* (15 Dec 2026, FLEXOR: "si je fais une chaîne de 8 patterns ... quand je lance un drop ... ça arrive forcément donc sur
 * le premier pattern ou sur le 5e pattern ... à la moitié et dans les temps"): a drop by hand while a chain plays lands
 * on one of its places every four (chain_landing: 1 and 5 of eight, 1 of four), the first such boundary its build has
 * the room for; the chain plays on from there (DROP's AFTER no matter then). BRK CHAIN's too, with 4 or 8 places */
static const pat_t *pat_of(uint32_t pi)  /* (24 Dec 2026) pattern pi (0..63) of any group: in RAM, its own or the parked
                                          * one (0.9.99), else read from its object, the canvas for room (it is drawn again
                                          * before it is shown); none saved: an empty one, as grp_blank's */
{
    uint32_t g = pi / NPAT % NGRP, sl = pi % NPAT, n = (sl + 1u) * (uint32_t)sizeof(pat_t);
    const pat_t *p = g == set.pgrp ? pats.p : grp_parked(g);
    pat_t *tp = (pat_t *)(void *)cv_px;
    if (p)
        return &p[sl];
    lcd_sync();
    if (!st_skip(OBJ_PG0 + g) && plat_store_head(OBJ_PG0 + g, tp, n) == (int)n)
        return &tp[sl];
    memset(tp, 0, sizeof(pat_t));
    PAT_LEN(tp) = PAT_ALL32;
    return tp;
}
static uint32_t chain_len16(uint32_t pi) /* (a chain place's pattern: its length in 16ths, as pat_full16 once it plays) */
{
    uint32_t l = loop_len16(), d;
    const pat_t *p = pat_of(pi);
    for (d = DR_UI0; d < NDR_UI; d++) {  /* (as pat_full16: the CUSTOM, the kick's lane alone) */
        uint32_t b = drum_bars(p, d) * BRK_STEPS_PER_BAR;
        if (b > l)
            l = b;
    }
    return l;
}
static uint32_t chain_places(const uint8_t *w, int32_t pos, uint8_t *rows, int32_t *at)   /* a chain's places with something, in
                                          * order; at: pos's (-1: none) */
{
    uint32_t r, n = 0u;
    *at = -1;
    for (r = 0; r < 8u; r++)
        if (w[r]) {
            if ((int32_t)r == pos)
                *at = (int32_t)n;
            rows[n++] = (uint8_t)r;
        }
    return n;
}
static uint32_t chain_rows(uint8_t *rows, int32_t *at)   /* the chain playing's (the patterns' chain, else BRK CHAIN's:
                                          * chain_brk); at: the one playing's (-1: none) */
{
    int brk = ch_run < 0;
    int32_t run = brk ? bch_run : ch_run;
    *at = -1;
    return run < 0 ? 0u : chain_places((brk ? kfxm.bchn : set2.chn)[run], brk ? bch_pos : ch_pos, rows, at);
}
#define chain_brk() (ch_run < 0 && (!MS_NOCHAIN && !MS_NOBCH && bch_run >= 0))
/* (15 Dec 2026, FLEXOR: "quand une chaîne est sur 4 ou sur 8, un drop arrive forcément au bon moment, donc à la fin de la
 * chaîne ou tous les 4 patterns"): a drop lands every four places, 1 and 5 of eight, 1 of four */
static int chain_landing(uint32_t o, uint32_t n) { (void)n; return !(o & 3u); }
static uint32_t bch_bars_of(uint32_t c)  /* (a BRK SEQ pattern's bars, as bch_len: its longest lane) */
{
    pl_pat_t p;
    plx_t x;
    uint32_t l, b = 1u, n;
    if (c < PL_PATS) {
        p = set2.pl[c];
        x = set2.plx[c];
    } else
        pl_pre_load(&p, &x, c - PL_PATS);
    for (l = 0u; l < 5u; l++)
        if ((n = pl_steps(l < 3u ? p.len[l] : x.len[l > 3u])) > 16u && n / 16u > b)
            b = n / 16u;
    return b;
}
#define TH_N 10u
#define TH_STOP 9u
static const char *const TH_NAME[TH_N] = {"LOOP", "NEXT", "X2 NEXT", "X4 NEXT", "X8 NEXT", "DROP", "X2 DROP", "X4 DROP", "X8 DROP", "STOP"};
static uint8_t th_drop;                  /* (the drop asked by THEN: on the next chain's first place) */
static uint32_t ch_then(uint32_t c) { uint32_t v = kfxm.cth[c & 7u]; return MS_THEN && v < TH_N ? v : 0u; }
static int32_t chain_follow(uint32_t c)  /* the next chain to the right that can play, round */
{
    uint32_t k;
    for (k = 1u; k <= 8u; k++)
        if (chain_ok((c + k) & 7u))
            return (int32_t)((c + k) & 7u);
    return -1;
}
static int32_t chain_goes(uint32_t c, uint32_t rnd)   /* the chain after c's round rnd (from 0), by its THEN; -1: c once more */
{
    uint32_t v = ch_then(c);
    return v && v < TH_STOP && rnd + 1u >= 1u << ((v - 1u) & 3u) ? chain_follow(c) : -1;
}
static int chain_land(uint32_t need, uint16_t *at)   /* need: the build's 16ths (1: none); the place it lands on (BRK
                                          * CHAIN's: 8 + it) and its first step (as play_pos), -1 no chain. The places as they
                                          * will come, THEN's next chain after the last round's (24 Dec 2026: a drop by hand at
                                          * a chain's end brought its first pattern again, in the next chain's first place) */
{
    brk_status_t bs;
    uint8_t rows[8];
    int32_t o, c = ch_run, dc = -1;
    uint32_t n, k, b, full, rnd = ch_rnd;
    int brk = chain_brk();
    brk_status(&bs);
    if (TRK_ON || (!MS_NOCHAIN && ch_pend >= 0 && chain_ok((uint32_t)ch_pend)) ||   /* (24 Dec 2026: a chain with nothing to
                                          * play, the wheel's place alone, no matter; nor a BRK CHAIN asked beside the patterns') */
        (!MS_NOCHAIN && !MS_NOBCH && brk && bch_pend >= 0 && chain_after(kfxm.bchn, (uint32_t)bch_pend, 7u) >= 0) ||
        bs.bar64 < 0 || (n = chain_rows(rows, &o)) == 0u ||
        o < 0 || (brk && n != 4u && n != 8u))   /* (BRK CHAIN any length: a drop on its places with 4 or 8 only) */
        return -1;
    if (brk) {                           /* (its place's bars, in the tempo's 16ths: BREAK TIME's bar) */
        uint32_t m = bt_mode(), bar = m == 1u ? 32u : m == 3u ? 8u : 16u, len = bch_len();
        uint32_t kd = bch_bars + ((bt_bpos(bs.pat_pos) & 15u) == 15u && (uint16_t)(bs.play_pos - bch_at) <= 2u ? 0u : 1u);
        full = bar;
        b = ((uint32_t)bs.pat_pos / bar + 1u) * bar + (len > kd ? (len - kd) * bar : 0u);
    } else {
        full = pat_full16();
        b = CH_STEP(bs) == ch_at ? bs.pat_pos + 1u + full   /* (24 Dec 2026: the place just come in, still to begin) */
            : ((uint32_t)bs.pat_pos / full + 1u) * full;   /* (the end of the one playing: its first step's distance) */
    }
    for (k = 0; k < 36u; k++) {
        if (MS_THEN && th_drop && b > (uint32_t)bs.pat_pos + need + 17u)
            return -1;                   /* (THEN's own, too soon: asked in the bar before its build, what a hand picks until then comes at
                                          * once, 24 Dec 2026) */
        o = (int32_t)(((uint32_t)o + 1u) % n);
        if (MS_THEN && !o && !brk) {
            int32_t f = chain_goes((uint32_t)c, rnd++);
            if (f >= 0 && (!th_drop || b > (uint32_t)bs.pat_pos + need)) {   /* (no room for its build: one round more, chain_poll) */
                c = dc = f;
                rnd = 0u;
                n = chain_places(set2.chn[c], -1, rows, &o);
                o = 0;
            }
        }
        if ((MS_THEN && th_drop ? dc >= 0 : chain_landing((uint32_t)o, n)) && b > (uint32_t)bs.pat_pos + need && !(b & 15u)) {
            *at = (uint16_t)(bs.play_pos - bs.pat_pos + b);
            if (MS_THEN)
                ch_dc = (int8_t)dc;
            return brk ? 8 + rows[o] : rows[o];
        }
        b += brk ? bch_bars_of((uint32_t)kfxm.bchn[bch_run][rows[o]] - 1u) * full
                 : chain_len16((uint32_t)set2.chn[c][rows[o]] - 1u);
    }
    return -1;
}
/* (24 Dec 2026, evo/design/players.md) the pattern the drop brings, to (0..63), its drums ready for the drop's step: as the build begins, or
 * picked in it (scene.c pat_pick_at_drop); refused by grp_blocked: the one playing goes on */
static void drop_aim(uint32_t to)
{
    uint16_t nx[NDRUMS][4];
    const pat_t *p;
    uint32_t d, b;
    ui.drop_pat = (uint8_t)(to % NPAT_ALL);   /* (LOAF BREAKER: 0..63; another group's: in at the drop) */
    drop_to = to / NPAT % NGRP == set.pgrp ? (uint8_t)(to % NPAT) : 0xFFu;
    if (drop_to == 0xFFu && grp_blocked(ui.drop_pat))
        ui.drop_pat = 0xFFu;
    p = &pats.p[drop_to < NPAT ? drop_to : set.pattern % NPAT];
    if (drop_to >= NPAT && ui.drop_pat < NPAT_ALL) {   /* (LOAF BREAKER: another group's) */
        dx_tp = p = pat_of(ui.drop_pat);  /* (0.9.30: its drums' bars 3 and 4, OBJ_DX's) */
        dx_tg = (uint8_t)(ui.drop_pat / NPAT);
        dx_ts = (uint8_t)(ui.drop_pat % NPAT);
    }
    for (d = 0; d < NDRUMS; d++)
        for (b = 0; b < 4u; b++)
            nx[d][b] = (uint16_t)drum_bar(p, d, b % drum_bars(p, d));
    dx_tp = 0;
    drum_next_ok = 0u;                   /* (picked in the build: the drop may come at any time) */
    for (d = 0; d < NDRUMS; d++)
        for (b = 0; b < 4u; b++)
            drum_next[d][b] = nx[d][b];
    drum_next_ok = 1u;
}
static void drop_word(int come);         /* (scene.c: what a hand picks in a build, what a drop brings) */
static int build_on(void);               /* (scene.c) */
static void drop_start_k(uint32_t to, int item)   /* item: a track's DROP item (its kick), -1 none (DROP's PRESETS) */
{
    if (!playing_now()) {
        app_say("DROP", "PLAY FIRST");
        return;
    }
    if (build_p < 0.0f && !build_wait) {
        char t[16] = "> P";
        uint16_t cat = 0u;
        int cr = -1;
        ch_drow = -1;
        if (MS_THEN)
            ch_dc = -1;
        if (item < 0) {                  /* (15 Dec 2026: a chain playing: on its place 1 or its half) */
            uint32_t bb = DROP_BARS[set.drop_bars % 5u];
            if (!MS_NOCHAIN && !MS_NOLAND && (cr = chain_land(bb ? 16u * bb : 1u, &cat)) >= 0 && cr < 8)
                to = (uint32_t)set2.chn[MS_THEN && ch_dc >= 0 ? ch_dc : ch_run][cr] - 1u;   /* (BRK CHAIN's: DROP's AFTER as ever, the place its own) */
        }
        if (MS_THEN && th_drop && cr < 0)
            return;                      /* (no room for its build this round) */
        if (item >= 0 && trk_dropn_of(set.trk, (uint32_t)item))   /* (0.9.58: a DROP item's own drop, selected as it
                                          * builds, as an item's kick) */
            drop_go(trk_dropn_of(set.trk, (uint32_t)item) - 1u);
        drop_aim(to);
        drop_word(0);
        drop_kick_want = item >= 0 ? *trk_kick((uint32_t)item) : set.drop_kick;   /* (the build's kick) */
        b_stut = (uint8_t)(item >= 0 && *trk_brk((uint32_t)item) & 1u);
        b_gapm = (uint8_t)(item >= 0 ? *trk_brk((uint32_t)item) >> 1 & 3u : 0u);
        if (!b_gapm)                     /* (0.9.58: the item's GAP KEEPS NOTHING, or a drop by hand: the drop's own) */
            b_gapm = (uint8_t)(steps.dm[drop_sel()][11] & 3u);
        build_bars = DROP_BARS[set.drop_bars % 5u];
        drop_gain = (float)set.drop_crash * 0.01f;
        b_style = (uint8_t)(set.drop_style < DS_RANDOM ? set.drop_style : drop_rand(DS_RANDOM));   /* (BUILD) */
        b_sweep = (uint8_t)(set.drop_sweep < 3u ? set.drop_sweep : drop_rand(3u));
        b_riser = (float)(set.drop_riser > 100u ? 100u : set.drop_riser) * 0.02f;
        b_gap = DROP_GAP[set.drop_gap % 6u];
        ui.build_said = plat_ms();
        ui.drop_early = ui.drop_asked = 0u;
        int_text((int32_t)ui.drop_pat + 1, t + 3);
        if (!MS_NOLAND && !MS_NOCHAIN && cr >= 0) {                   /* (the chain's: its step, as CHAIN's K2 names it, "STEP 5 > P12") */
            char c[24] = "STEP ";
            int_text((cr & 7) + 1, c + 5);
            if (cr >= 8)                 /* (BRK CHAIN's place: its BRK SEQ pattern) */
                pl_name((uint32_t)kfxm.bchn[bch_run][cr & 7] - 1u, t);
            text_cat(c, " ");
            text_cat(c, t);
            ch_drow = (int8_t)cr;
            ch_dt = cat;
            ch_dm = 1u;
            app_say(build_bars ? "BUILD, CHAIN DROP" : "CHAIN DROP", c);
        } else
            app_say(build_bars ? "BUILD, DROP AT LOOP END" : "DROP AT LOOP END", t);
    } else if (!MS_NOCHAIN && !MS_NOLAND && ch_dm && ch_drow >= 0) {  /* (a chain's drop: always on its place, never sooner) */
        char c[16] = "ON STEP ";
        int_text((ch_drow & 7) + 1, c + 8);
        app_say("DROP", c);
        return;
    } else if (build_p >= 0.0f) {
        app_say("DROP", "AT LOOP END");
        ui.drop_early = 1u;
    } else
        return;                          /* (asked already: it comes) */
    build_n++;
}
/* NEXT, sure to land on something (24 Dec 2026, the players' review: a drop into a pattern nobody wrote plays no kick): the pattern after
 * the one playing; nobody having written it, the one playing again. A saved drop keeps what it did: only where DM_NEXT is (a new FM-1's
 * eight, a RESET's, a drop whose PATTERN a hand turned to NEXT on ENV's DROP) */
static uint32_t drop_lands(void)         /* (the pattern a drop by hand brings: DROP's PATTERN; from RAM alone, a card asks it as it is drawn) */
{
    uint32_t a = set.drop_after, p = pat_cur(), n = (p + 1u) % NPAT_ALL;
    pfull[set.pgrp % NGRP] = pat_scan(pats.p);
    return a == DROP_SAME || (!a && steps.dm[drop_sel()][11] & DM_NEXT && !pat_wrote(n)) ? p : a ? (a - 1u) % NPAT_ALL : n;
}
/* SEL + ENV: the drop, into DROP's PATTERN (a track playing: its next pattern, the track on from it) */
static void build_click(void)
{
    if (TRK_ON && build_p < 0.0f && !build_wait) {
        const track_t *t = trk_now();
        int i = trk_pat_from(t, ui.trk_pos + 1u, t->end == 0u);
        if (i >= 0) {
            ui.trk_drop = (uint8_t)i;
            drop_start((uint32_t)t->it[i] - 1u);
            return;
        }
    }
    drop_start(drop_lands());
}

/* PLAY: the track from its first item (TRK_FROM; a DROP there: the pattern after it), from bar 1; HOME (home: 0, from
 * TRACKS: it stays). ext: a MIDI Start (track_ext_start), the transport started here without a Start sent back */
static int track_play_ex(int home, int ext)
{
    const track_t *t = trk_now();
    int i = trk_pat_from(t, TRK_FROM < trk_len(t) ? TRK_FROM : 0u, 0);
    char n[8] = "TRACK ";
    if (i < 0) {
        app_say("TRACK", "EMPTY");
        return 0;
    }
    if (!pat_go(t->it[i] - 1u))          /* (LOAF BREAKER: another group's; refused: SAVE OR STOP) */
        return 0;
    pat_next = -1;
    pat_apply();
    trk_brk_go((uint32_t)i);             /* (its break) */
    trk_kick_go((uint32_t)i, 1);         /* (LOAF BREAKER: its kick) */
    if (ext) {                           /* (the clock's Start: bar 1 on its first tick, as any Start) */
        brk_play(0);
        brk_reset();
        brk_play(1);
    } else if (playing_now())
        transport(1, 1);                 /* (from bar 1) */
    else {
        brk_reset();
        transport(1, 0);
    }
    ui.trk_on = 2u;
    ui.trk_pos = (uint8_t)i;
    ui.trk_loops = ui.trk_cnt = ui.trk_stop = 0u;
    ui.trk_drop = 0xFFu;
    ui.trk_prev = -1;
    if (home)
        ui.page = PG_HOME;
    ui.redraw = RG_ALL;
    int_text((int32_t)set.trk + 1, n + 6);
    app_say(n, ext ? "MIDI START" : "PLAYING");
    return 1;
}
static void track_play(int home) { (void)track_play_ex(home, 0); }
/* (10 Dec 2026, issue #9, a player slaving the FM-1 dawless: "Tracks do not auto start when slaved"; FLEXOR: "si je
 * lance un play en MIDI alors que je suis sur le menu Home, ça ne déclenche pas la track. Mais si je suis sur le menu
 * track et sur le menu play, oui"): a MIDI Start (or Continue) on SONG › TRACKS or PLAY plays the track picked there
 * from its first item, as PLAY pressed there; anywhere else, or an empty track, the pattern as ever (app.c's 0xFA) */
static int track_ext_start(void)
{
    if (LB_CUSTOM || MS_NOTRK || ui.page != PG_TRACK || ui.tpage > (MS_NOPLAY ? 0u : 1u))
        return 0;
    return track_play_ex(ui.tpage == 1u, 1);
}
static void track_stop(const char *why)
{
    ui.trk_on = 0u;
    ui.trk_drop = 0xFFu;
    trk_kick_due = 0u;
    app_say("TRACK", why);
    ui.redraw |= RG_HEAD | RG_BLOCKS;
}
/* the track's next item, as the last bar of the one playing begins (its last loop) */
static void track_next(void)
{
    const track_t *t = trk_now();
    uint32_t n = trk_len(t), i = ui.trk_pos + 1u;
    while (i < n && t->it[i] == TI_GAP)  /* (a gap left: played past) */
        i++;
    if (i >= n) {                        /* its end */
        if (t->end == 1u) {
            ui.trk_stop = 1u;            /* (at the loop's end) */
            return;
        }
        if (t->end == 2u) {
            track_stop("END  HELD");
            return;
        }
        i = 0u;
        while (i < n && t->it[i] == TI_GAP)
            i++;
        if (i >= n) {
            track_stop("EMPTY");
            return;
        }
    }
    if (t->it[i] == TI_DROP) {           /* a drop: the build, into the pattern after it */
        int j = trk_pat_from(t, i + 1u, t->end == 0u);
        if (j < 0) {
            ui.trk_pos = (uint8_t)i;
            return;
        }
        ui.trk_drop = (uint8_t)j;
        ui.trk_pos = (uint8_t)i;
        drop_start_k((uint32_t)t->it[j] - 1u, (int)i);
        return;
    }
    ui.trk_pos = (uint8_t)i;
    ui.trk_loops = 0u;
    if (t->it[i] - 1u != pat_cur() && !grp_blocked(t->it[i] - 1u))
        pat_next = (int8_t)(t->it[i] - 1u), pat_next_full = 0u;   /* (a track: at the loop's end, its loops
                                          * counted so) */
    trk_brk_go(i);                       /* (its break, from the same bar: break_poll swaps at its last 16th) */
    trk_kick_go(i, 0);                   /* (LOAF BREAKER: its kick, as its pattern comes in) */
    ui.redraw |= RG_HEAD | RG_BLOCKS;
}
/* the main loop, each frame: the loops counted (one as its last bar begins), the next item asked for */
static void track_poll(const brk_status_t *st)
{
    if (!TRK_ON)
        return;
    if (!st->playing) {
        if (TRK_ON == 1u)
            track_stop("STOPPED");
        return;
    }
    ui.trk_on = 1u;
    if (st->step < 0)
        return;
    if (st->step < ui.trk_prev) {        /* a new loop */
        ui.trk_cnt = 0u;
        if (trk_kick_due) {              /* (LOAF BREAKER: the item come in: its kick) */
            kick_mem_go(trk_kick_due - 1u);
            trk_kick_due = 0u;
        }
        if (ui.trk_stop) {
            transport(0, 0);
            track_stop("END");
            return;
        }
    }
    ui.trk_prev = (int16_t)st->step;
    if (build_p >= 0.0f || build_wait || ui.trk_drop != 0xFFu)
        return;                          /* (a drop on its way: the track waits for it) */
    {
        uint32_t len = pat_len(), last = len > 16u ? len - 16u : 0u;
        const track_t *t = trk_now();
        if ((uint32_t)st->step >= last && !ui.trk_cnt) {
            ui.trk_cnt = 1u;
            if (t->it[ui.trk_pos % TRK_ITEMS] == TI_DROP || ++ui.trk_loops >= t->rep[ui.trk_pos % TRK_ITEMS])
                track_next();
            ui.redraw |= RG_HEAD | (ui.page == PG_TRACK ? RG_BLOCKS : 0);
        }
    }
}
/* the break a drop brings in, + 1 (0: none): a track's, the pattern dropped into's own; else DROP's DROP BREAK */
static uint32_t trk_drop_brk(void)
{
    uint32_t b = TRK_ON && ui.trk_drop != 0xFFu ? *trk_brk(ui.trk_drop) : 0u;
    if (!b || b > n_breaks)
        b = set.drop_brk == DBRK_NEXT && n_breaks ? bord_step(set.brk, 1) + 1u   /* (0.9.71, FLEXOR: NEXT, the break
                                          * after the one playing, round) */
            : set.drop_brk <= n_breaks ? set.drop_brk : 0u;
#if MS_SCENE
    if (!b && ui.drop_pat < NPAT_ALL && kfxm.scb[ui.drop_pat] <= n_breaks)
        b = kfxm.scb[ui.drop_pat];       /* PROTOTYPE: the drop's pattern's own break */
#endif
    return b;
}
/* the drop came (the main loop, drop_n): a track's on from the pattern it went to */
static void track_dropped(void)          /* (the drop has come, its pattern in) */
{
    drop_word(1);
    if (LB_CUSTOM || MS_NOTRK || ui.trk_drop == 0xFFu)
        return;
    ui.trk_pos = ui.trk_drop;
    ui.trk_drop = 0xFFu;
    trk_kick_go(ui.trk_pos, 1);          /* (LOAF BREAKER: the pattern dropped into: its kick, with the drop) */
    ui.trk_loops = 0u;
    ui.trk_cnt = 0u;
    ui.trk_prev = -1;
}

#include "selk.c"                        /* (the knob functions: SEL + K1-K4) */

/* ---- the page ---- */
static void trk_item_text(const track_t *t, uint32_t i, char *s, char *r)   /* "P3" "X4", "DROP" "", "END" "" */
{
    uint32_t v = t->it[i];
    s[0] = r[0] = 0;
    if (v == TI_END)
        text_cat(s, "END");
    else if (v == TI_DROP && trk_dropn_of((uint32_t)(t - pats.trk), i)) {   /* (0.9.58: DROP 1-8) */
        text_cat(s, "DROP ");
        int_text((int32_t)trk_dropn_of((uint32_t)(t - pats.trk), i), s + 5);
    } else if (v == TI_DROP)
        text_cat(s, "DROP");
    else if (v == TI_GAP)
        text_cat(s, "EMPTY");
    else {
        s[0] = 'P';
        int_text((int32_t)v, s + 1);
        r[0] = 'X';
        int_text((int32_t)t->rep[i], r + 1);
    }
}
/* ---- SONG › CHAIN and BRK CHAIN (8 Dec 2026, FLEXOR: "un système pour chaîner des patterns ... jusqu'à 256 steps",
 * "8 colonnes de 8 comme dans track", then "dans les patterns sélectionnables ... de 1 jusqu'à 64 ... et après ... C1
 * jusqu'à C8 ... une grande roue ... un deuxième menu avec exactement la même tronche ... B1 jusqu'à B8"): eight chains
 * (the columns) of eight places (the rows), each a pattern (CHAIN, set2.chn) or a BRK SEQ pattern (BRK CHAIN,
 * kfxm.bchn), or none. A chain plays when picked on its wheel (PRESETS: P1-P64 then C1-C8; BRK SEQ's PRESETS: its
 * patterns and presets then B1-B8): each place to its own end, then the next, round; a pattern picked by hand ends it
 * (app.c ch_* / bch_*). 24 Dec 2026: one page, K1 the sixteen, C1-C8 then B1-B8 (ui.chn_c 0..15) ---- */
#define CHN_BRK (ui.chn_c > 7u)
/* (24 Dec 2026, the players' review: a chain on a MIDI clock came back as one pattern after a power-off) The chain picked is what SAVE keeps:
 * set2.chp 1 + C, 0 none (a B chain: none), its bit 7 the line below said. A chain that can't play any more stays written there until
 * another pattern or chain comes: the FM-1 opens on the pattern, nothing saved is changed by a power-on */
static uint8_t ch_kept;                  /* (what is picked, as last looked at) */
static uint8_t ch_song;                  /* (CHAIN opened for the first time on a save with a song of its own: said a frame later, over the
                                          * page's title) */
static void chain_keep(int moved)
{
    uint8_t v = (uint8_t)((ch_pend >= 0 && chain_ok((uint32_t)ch_pend) ? ch_pend : ch_run >= 0 ? (int32_t)ch_home : -1) + 1);
    if (v != ch_kept || (moved && v != (set2.chp & 15u))) {
        ch_kept = v;
        set2.chp = (uint8_t)((set2.chp & 0x80u) | v);
        set_dirty = 1u;
    }
    if (ch_song) {
        ch_song = 0u;
        set2.chp |= 0x80u;               /* (kept at the next SAVE) */
        head_say(HD_TRACKS, 3500u);
    }
}
static int trk_wrote(void)               /* (a track somebody wrote: not the one every FM-1 started with, trk_defaults', nor one emptied) */
{
    static const uint8_t T1[2][5] = {{1u, 2u, TI_DROP, 3u, TI_END}, {4u, 4u, 1u, 8u, 1u}};
    const track_t *k = pats.trk;
    uint32_t t;
    int n = k->it[0] != TI_END && (memcmp(k->it, T1[0], 5u) || memcmp(k->rep, T1[1], 5u));
    for (t = 1; t < NTRACKS; t++)
        n |= k[t].it[0] != TI_END;
    return n;
}
static void cn_in(uint32_t p) { (void)p; ch_song = !(set2.chp & 0x80u) && trk_wrote(); }
static void cn_load(void)                /* a power-on: the chain kept, picked as the wheel picks it, stopped, from its first step, with that
                                          * pattern's own kick and break */
{
    uint32_t c = (set2.chp & 15u) - 1u, p = pat_cur(), was = p;
    uint8_t d = set_dirty;
    int on = ch_seen >= 0;               /* (a RESET: on already, the chain it plays is what it was) */
    ch_kept = (uint8_t)(on && ch_run >= 0 ? ch_home + 1u : 0u);
    if (on)
        return;
    if (c < 8u && chain_ok(c)) {
        int32_t r = chain_after(set2.chn, c, 7u);
        if (pat_go(set2.chn[c][r] - 1u)) {
            pat_apply();
            ch_run = (int8_t)c;
            ch_home = (uint8_t)c;
            ch_rnd = 0u;
            ch_pos = (int8_t)r;
            ch_kept = (uint8_t)(c + 1u);
            p = pat_cur();
        }
    }
    ch_seen = (int32_t)p;
    if (p != was && kfxm.sck[p] && kfxm.sck[p] <= KICK_MEMS)
        kick_mem_go(kfxm.sck[p] - 1u);
    if (p != was && kfxm.scb[p] && kfxm.scb[p] <= n_breaks) {
        set.brk = (uint8_t)(kfxm.scb[p] - 1u);
        wk_follow();
        brk_set_break(break_load(set.brk));   /* (the audio isn't running yet) */
        split_push();
    }
    set_dirty = d;
}
static void chain_poll(void)             /* each frame: the patterns' chain playing, what it brings next */
{
    int32_t p = (int32_t)pat_cur(), r;
    int moved = p != ch_seen;
    if (TRK_ON) {
        ch_run = ch_pend = -1;
        ch_next = -1;
        ch_seen = p;
        return;
    }
    if (p != ch_seen) {
        ch_seen = p;
        if ((!MS_NOCHAIN && ch_pend >= 0) && chain_ok((uint32_t)ch_pend) && (r = chain_after(set2.chn, (uint32_t)ch_pend, 7u)) >= 0 &&
            p == (int32_t)set2.chn[ch_pend][r] - 1) {
            char t[4];
            ch_run = ch_pend;            /* (the chain picked: its first in) */
            if (MS_THEN) {
                ch_rnd = 0u;
                ch_home = (uint8_t)ch_run;
            }
            ch_pos = (int8_t)r;
            chain_name(t, 0, (uint32_t)ch_run);
            app_say("CHAIN", t);
        } else if (!ch_adv)
            ch_run = -1;                 /* (a pattern from elsewhere: the chain ends) */
        ch_adv = 0u;
        ch_pend = -1;
    }
    if (!MS_NOLAND && ch_dm && build_wait) {           /* (15 Dec 2026: the chain's drop: its build's first step gone by unseen (a
                                          * late frame), or the chain left: the loop's end as ever) */
        brk_status_t bs;
        uint32_t need = build_bars ? 16u * build_bars : 1u;
        brk_status(&bs);
        if ((ch_drow < 8 ? ch_run : bch_run) < 0 || (int16_t)(uint16_t)(ch_dt - need - bs.play_pos) <= 0) {
            ch_dm = 0u;
            ch_drow = -1;
        }
    }
    ch_nrow = (!MS_NOCHAIN && ch_run >= 0) ? (int8_t)chain_after(set2.chn, (uint32_t)ch_run, (uint32_t)ch_pos) : (int8_t)-1;
    ch_next = ch_nrow >= 0 && ch_nrow != ch_pos ? (int32_t)set2.chn[ch_run][ch_nrow] - 1 : -1;
#if MS_THEN
    {
        static uint8_t th_bar;           /* (the bar THEN's drop was last looked for) */
        uint32_t v = ch_run >= 0 ? ch_then((uint32_t)ch_run) : 0u, full = pat_full16(), left;
        int32_t c = v ? chain_goes((uint32_t)ch_run, ch_rnd) : -1;   /* (its last round: the chain after it) */
        brk_status_t bs;
        brk_status(&bs);
        left = CH_STEP(bs) == ch_at ? full + 1u : full - (uint32_t)bs.pat_pos % full;   /* (the 16ths to this place's end; come in on the last
                                          * one before it, it hasn't begun yet) */
        ch_nrun = ch_run;
        if (v == TH_STOP && ch_nrow <= ch_pos && playing_now() && !build_on()) {   /* (a drop by hand on its way: it lands, the chain on) */
            if (left == 1u)
                ch_end = 1u;
            else if (ch_end) {
                ch_end = 0u;
                transport(0, 0);
                app_say("CHAIN", "END");
            }
            ch_next = -1;
        } else
            ch_end = 0u;
        if (v > 4u && v < TH_STOP && playing_now() && !build_on() && (uint8_t)((bs.play_pos + 1u) >> 4) != th_bar) {
            th_bar = (uint8_t)((bs.play_pos + 1u) >> 4);   /* (once a bar, on the last 16th before it: chain_land) */
            th_drop = 1u;
            drop_start_k(0u, -1);
            th_drop = 0u;
        }
        if (c >= 0 && ch_nrow <= ch_pos &&   /* (its last place: the next chain's first; a DROP that lands later, no room for its build
                                          * before this place's end: one round more) */
            (v < 5u || left > 16u * DROP_BARS[set.drop_bars % 5u] || (build_on() && ch_dm && (uint16_t)(ch_dt - bs.play_pos) == left))) {
            ch_nrun = (int8_t)c;
            ch_nrow = (int8_t)chain_after(set2.chn, (uint32_t)c, 7u);
            ch_next = (int32_t)set2.chn[c][ch_nrow] - 1;
        }
    }
#endif
    chain_keep(moved);
}
/* (8 Dec 2026, FLEXOR: "quand je mets sur pause, si je suis en train d'utiliser une chaîne ... il faudra revenir sur le
 * premier pattern. Comme ça, quand je relance, ça relance la chaîne"): stopped while a chain still plays (the one picked,
 * not left since), back to its first place: the patterns' and BRK SEQ's alike */
static void chain_stop_poll(int playing)
{
    static int was;
    int32_t r;
    if (was && !playing) {
        ch_drow = -1;
        ch_at = 0xFFFFFFFFu;             /* (the bug found: a stale step, its first place played twice) */
        if (MS_THEN && ch_run >= 0) {
            ch_run = (int8_t)(ch_home & 7u);
            ch_rnd = 0u;
        }
        if ((!MS_NOCHAIN && ch_run >= 0) && (r = chain_after(set2.chn, (uint32_t)ch_run, 7u)) >= 0 && (r != ch_pos || (MS_THEN && (uint32_t)set2.chn[ch_run][r] - 1u != pat_cur())) &&
            pat_go((uint32_t)set2.chn[ch_run][r] - 1u)) {
            pat_apply();
            ch_pos = (int8_t)r;
            ch_seen = (int32_t)pat_cur();
            pat_next = -1;
        }
        if ((!MS_NOCHAIN && !MS_NOBCH && bch_run >= 0) && (r = chain_after(kfxm.bchn, (uint32_t)bch_run, 7u)) >= 0) {
            pl_next = 0xFFu;
            bch_arm = 0u;
            bch_bars = 0u;
            if (r != bch_pos) {
                set2.pl_cur = (uint8_t)(kfxm.bchn[bch_run][r] - 1u);
                poly_push();
            }
            bch_pos = (int8_t)r;
        }
        bch_at = 0xFFF0u;                /* (its bars counted afresh from PLAY) */
        ui.redraw |= RG_HEAD | RG_BLOCKS;
    }
    was = playing;
}
static const char *cn_name(uint32_t p, uint32_t k)
{
    static const char *const N[4] = {"CHAIN", "STEP", "PATTERN", "THEN"};
    (void)p;
    return k == 3u && CHN_BRK ? 0 : N[k];
}
static uint8_t *cn_at(void) { return &(CHN_BRK ? kfxm.bchn : set2.chn)[ui.chn_c & 7u][ui.chn_r & 7u]; }   /* (the step in hand) */
static void cn_value(uint32_t p, uint32_t k, char *t)
{
    uint32_t v = *cn_at();
    (void)p;
    if (!k)
        chain_name(t, CHN_BRK, ui.chn_c);
    else if (k == 1u)
        int_text((int32_t)ui.chn_r + 1, t);
    else if (k == 3u)
        text_cat(t, TH_NAME[ch_then(ui.chn_c)]);
    else if (v && CHN_BRK)
        pl_name(v - 1u, t);
    else {
        text_cat(t, v ? "P" : "EMPTY");
        if (v)
            int_text((int32_t)v, t + 1);
    }
}
static const char *cn_wait(uint32_t p, uint32_t k)   /* (15 Dec 2026, FLEXOR: a chain of patterns plays with 4 or 8 of its places filled) */
{
    (void)p;
    return k == 3u && !chain_ok(ui.chn_c) ? CN_PLAYS : 0;
}
static void cn_say(uint32_t k)           /* (the header: C1 STEP 3 and what is there, C1 THEN and what) */
{
    char a[12], v[16];
    chain_name(a, CHN_BRK, ui.chn_c);
    text_cat(a, k == 3u ? " THEN" : " STEP ");
    if (k != 3u)
        int_text((int32_t)ui.chn_r + 1, a + 8);
    v[0] = 0;
    cn_value(0u, k == 3u ? 3u : 2u, v);
    app_say(a, v);
}
static void cn_turn(uint32_t p, uint32_t k, int32_t d)
{
    uint8_t *c = cn_at();
    uint32_t was = chain_count(ui.chn_c);
    (void)p;
    if (!k)
        ui.chn_c = (uint8_t)((ui.chn_c + (d > 0 ? 1u : 15u)) & 15u);
    else if (k == 1u)
        ui.chn_r = (uint8_t)((ui.chn_r + (d > 0 ? 1u : 7u)) & 7u);
    else if (k == 3u)
        kfxm.cth[ui.chn_c & 7u] = (uint8_t)clamp((int32_t)ch_then(ui.chn_c) + d, 0, (int32_t)TH_N - 1);
    else if (CHN_BRK) {                  /* (in BRK SEQ's wheel order, EMPTY first) */
        int32_t w = clamp((*c ? (int32_t)pl_pos(*c - 1u) + 1 : 0) + d, 0, (int32_t)PL_WHEEL);
        *c = (uint8_t)(w ? pl_ord((uint32_t)w - 1u) + 1u : 0u);
    } else
        *c = (uint8_t)clamp((int32_t)*c + d, 0, (int32_t)NPAT_ALL);
    if (k > 1u)
        set_dirty = 1u;
    cn_say(k);
    if (k == 2u && !CHN_BRK && chain_count(ui.chn_c) != was) {   /* (15 Dec 2026: 4 or 8 patterns to play) */
        char t[16];
        chain_name(t, 0, ui.chn_c);
        text_cat(t, " ");
        int_text((int32_t)chain_count(ui.chn_c), t + 3);
        text_cat(t, chain_count(ui.chn_c) == 1u ? " PATTERN" : " PATTERNS");
        app_say(t, chain_ok(ui.chn_c) ? "READY TO PLAY" : CN_PLAYS);
    }
}
static int chain_algo(int32_t d)         /* (ALGORITHM: the steps in turn, a chain after the other) */
{
    uint32_t k = (ui.chn_c * 8u + ui.chn_r + (d > 0 ? 1u : 127u)) & 127u;
    ui.chn_c = (uint8_t)(k >> 3);
    ui.chn_r = (uint8_t)(k & 7u);
    cn_say(1u);
    return 1;
}
static void chain_picture(void)          /* the 8 x 8 grid: the place edited framed, the chain playing lit, its place
                                          * playing in the highlight, the next amber */
{
    uint32_t c, r;
    int brk = CHN_BRK;
    int32_t run = brk ? bch_run : ch_run, pos = brk ? bch_pos : ch_pos, nx = brk ? bch_nrow : ch_nrow;
    char t[12];
    for (c = 0u; c < 8u; c++) {
        int32_t x = 1 + (int32_t)c * 30;
        chain_name(t, brk, c);
        cv_text(x + (28 - text_w(&FONT_XS, t)) / 2, 2, &FONT_XS, t, (int32_t)c == run ? C_HI
                : brk || c == (ui.chn_c & 7u) || chain_ok(c) || !chain_count(c) ? C_GRAY : C_LINE);   /* (15 Dec 2026: a pattern chain
                                          * that can't play, not 4 or 8, dim; 24 Dec: never the one being written) */
        for (r = 0u; r < 8u; r++) {
            int32_t y = MS_THEN && !brk ? 16 + (int32_t)r * 14 : 16 + (int32_t)r * 16, ch = MS_THEN && !brk ? 12 : 14;
            uint32_t v = (brk ? kfxm.bchn : set2.chn)[c][r];
            int now = (int32_t)c == run && (int32_t)r == pos, nxt = (int32_t)c == run && (int32_t)r == nx && nx != pos;
            uint16_t bg = now ? C_HI : nxt ? C_AMB : v ? C_BLOCK : C_BLACK;
            if (v || now)
                cv_rect(x, y, 28, ch, bg);
            else
                cv_rect(x + 10, y + ch / 2, 8, 1, C_LINE);
            if (c == (ui.chn_c & 7u) && r == ui.chn_r)
                cv_frame(x - 1, y - 1, 30, ch + 2, C_WHITE);
            if (v) {
                uint32_t n;
                if (brk)
                    pl_name(v - 1u, t);
                else {
                    t[0] = 'P';
                    int_text((int32_t)v, t + 1);
                }
                for (n = 0u; t[n]; n++)
                    ;
                while (n > 1u && text_w(&FONT_T, t) > 27)   /* (a preset's long name cut to the cell) */
                    t[--n] = 0;
                text_in(x, y, 28, ch, t, now || nxt ? C_BLACK : C_WHITE, 0, 0);
            }
        }
        if (MS_THEN && !brk && chain_count(c)) {   /* (THEN: LOOP, x2 > the next chain, amber with a drop, STOP; one that
                                          * can't play: how many patterns of how many, 3/4) */
            static const char *const TS[TH_N] = {"LOOP", "X1 >", "X2 >", "X4 >", "X8 >", "X1 >", "X2 >", "X4 >", "X8 >", "STOP"};
            uint32_t v = ch_then(c), n = chain_count(c);
            int ok = chain_ok(c), dr = ok && v > 4u && v < TH_STOP;
            t[0] = (char)('0' + n);
            t[1] = '/';
            t[2] = n < 4u ? '4' : '8';
            t[3] = 0;
            cv_rect(x, 129, 28, 14, dr ? C_AMB : C_BLOCK);
            text_in(x, 129, 28, 14, ok ? TS[v] : t, dr ? C_BLACK : v && ok ? C_WHITE : C_GRAY, 0, 0);
        }
    }
}
/* ---- ENV › DROP (24 Dec 2026: the tabs DROP, BUILD, BUILD BRK and DROP BANK in one page; 0.9.58, FLEXOR: "customiser des drops comme si
 * j'avais des patterns de drop"): PRESETS the drop, 1-8, a whole one each; ALGORITHM its three parts: BUILD what rolls before it, AFTER what
 * it brings, SOUND the build's noise, what its gap keeps, its kick. A card is q = 4 x part + knob. What only a build plays waits for one
 * (BARS), what a gap keeps for a gap ---- */
static const char *const DP_NAME[3][4] = {{"BARS", "ROLL", "BREAK", "GAP"}, {"PATTERN", "KICK", "BREAK", "CRASH"},
                                          {"SWEEP", "RISER", "GAP KEEPS", "BUILD KICK"}};
static const char *const DP_ROLL[4] = {"PLAYS ON", "ROLLS", "ROLLS 1/2", "ROLLS 1/4"};
static const char *const DP_GAP[6] = {"NONE", "1/16", "1/8", "1 BEAT", "1/2 BAR", "1 BAR"};
static uint8_t *const DP_V[12] = {&set.drop_bars, &set.drop_style, 0, &set.drop_gap, 0, 0, 0, &set.drop_crash, &set.drop_sweep,
                                  &set.drop_riser, 0, &set.drop_kick};   /* (the bytes a card is as they are; the others: below) */
static int32_t dp_get(uint32_t q)        /* a card's place on its wheel, 0 the first */
{
    uint32_t v = bk_broll();
    if (q == 2u)
        return v & 1u ? 1 + (int32_t)((v >> 2) % 3u) : 0;
    if (q == 4u)                         /* (0.9.55, FLEXOR: SAME left of NEXT, then P1..P64) */
        return set.drop_after == DROP_SAME ? 0 : (int32_t)set.drop_after + 1;
    if (q == 5u)
        return (int32_t)drop_akick();
    if (q == 6u)                         /* (0.9.71, FLEXOR: SAME, NEXT, then each break) */
        return set.drop_brk == DBRK_NEXT ? 1 : set.drop_brk && set.drop_brk <= n_breaks ? (int32_t)set.drop_brk + 1 : 0;
    return q == 10u ? (int32_t)(steps.dm[drop_sel()][11] & 3u) : (int32_t)*DP_V[q];
}
static const char *dp_name(uint32_t p, uint32_t k) { return DP_NAME[p][k]; }
static void dp_value(uint32_t p, uint32_t k, char *t)
{
    uint32_t q = p * 4u + k, v = (uint32_t)dp_get(q);
    if (q == 5u || q == 11u)
        kick_or_same(v, t);
    else if (q == 0u && v)
        int_text((int32_t)DROP_BARS[v % 5u], t);
    else if (q == 4u && v) {             /* (NEXT says where it lands) */
        text_cat(t, v == 1u ? HD_NEXT : "P");
        int_text((int32_t)(v == 1u ? drop_lands() + 1u : v - 1u), t + text_n(t));
    } else if (q == 6u && v > 1u)
        text_cat(t, break_name(v - 2u));
    else if ((q == 7u || q == 9u) && v) {
        int_text((int32_t)(q == 9u ? 2u * v : v), t);
        text_cat(t, "%");
    } else
        text_cat(t, q == 1u ? DS_NAME[v % DS_N] : q == 2u ? DP_ROLL[v] : q == 3u ? DP_GAP[v % 6u] : q == 8u ? SWEEP_NAME[v & 3u]
                 : q == 10u ? GAPM_NAME[v] : q == 0u ? "NONE" : q == 4u ? "SAME" : q == 6u ? v ? "NEXT" : "SAME" : "OFF");
}
static float dp_norm(uint32_t p, uint32_t k)
{
    uint32_t q = p * 4u + k;
    return q == 7u || q == 9u ? (float)dp_get(q) * 0.01f : -1.0f;
}
static const char *dp_wait(uint32_t p, uint32_t k)
{
    uint32_t q = p * 4u + k;
    if (!q || p == 1u)
        return 0;
    return !set.drop_bars ? DP_WBARS : q == 10u && !set.drop_gap ? DP_WGAP : q == 2u && set.drop_style == DS_STUTTER ? DP_WSTUT : 0;
}
static void dp_turn(uint32_t p, uint32_t k, int32_t d)
{
    static const uint8_t MAX[12] = {4u, DS_N - 1u, 3u, 5u, NPAT_ALL + 1u, KICK_MEMS, 0u, 100u, 3u, 100u, 3u, KICK_MEMS};
    uint32_t q = p * 4u + k;
    int32_t v = clamp(dp_get(q) + (q == 7u || q == 9u ? 5 * d : d), 0, q == 6u ? (int32_t)n_breaks + 1 : (int32_t)MAX[q]);
    uint8_t *g = &steps.dm[drop_sel()][11];
    char t[16];
    if (q == 2u)
        set.bkeys.bk[BK_BROLL] = (uint8_t)(0xE0u | (v ? 1u | (uint32_t)(v - 1) << 2 : 0u));
    else if (q == 4u) {
        set.drop_after = (uint8_t)(v ? v - 1 : (int32_t)DROP_SAME);
        if (v == 1)
            *g |= DM_NEXT;               /* (NEXT by a hand, here: sure to land on something) */
    } else if (q == 5u)
        set.drop_accel = (uint8_t)(AKICK_TAG | (uint32_t)v);
    else if (q == 6u)
        set.drop_brk = (uint8_t)(v == 1 ? (int32_t)DBRK_NEXT : v ? v - 1 : 0);
    else if (q == 10u)
        *g = (uint8_t)((*g & ~3u) | (uint32_t)v);
    else
        *DP_V[q] = (uint8_t)v;
    changed();
    t[0] = 0;
    dp_value(p, k, t);
    app_say(DP_NAME[p][k], t);
}
static int dp_presets(int32_t d)
{
    char t[4];
    drop_go((drop_sel() + (d > 0 ? 1u : NDROPS - 1u)) % NDROPS);
    set_dirty = 1u;
    int_text((int32_t)drop_sel() + 1, t);
    app_say("DROP", t);
    return 1;
}
static void track_value(int i, char *t)
{
    const track_t *tr = trk_now();
    char r[6];
    t[0] = 0;
    if (RST_ON) {                        /* RESET (GLO): what, and K2-K4: the clicks */
        if (i == 3)                      /* (LOAF BREAKER, 0.239, FLEXOR: K4 what, K2 the clicks, then GLO) */
            text_cat(t, RST_NAME[ui.rst_sel % NRST]);
        else if (i == 1)
            text_cat(t, rst_cool() ? "DONE" : rst_asking() ? "PRESS GLO" : rst_live() ? "MORE!" : "TURN x5");
        return;
    }
    if (LB_CUSTOM || MS_NOTRK)
        return;
    if (!MS_NOPLAY && ui.tpage == 1u) {                /* PLAY */
        if (i == 0) {
            text_cat(t, "TRACK ");
            int_text((int32_t)set.trk + 1, t + 6);
        } else if (i == 1)
            int_text((int32_t)TRK_FROM + 1, t);
        else if (i == 2)
            text_cat(t, TRK_END_NAME[tr->end % 3u]);
        return;
    }
    if (i == 0) {                        /* TRACKS: the item's kick (LOAF BREAKER; the item: ALGORITHM) */
        if (!trk_is_pat(tr, ui.trk_cur) && tr->it[ui.trk_cur % TRK_ITEMS] != TI_DROP)
            text_cat(t, "-");
        else if (!*trk_kick(ui.trk_cur))
            text_cat(t, "SAME");
        else {
            text_cat(t, "KICK ");
            int_text((int32_t)*trk_kick(ui.trk_cur), t + 5);
        }
    }
    else if (i == 1)
        trk_item_text(tr, ui.trk_cur % TRK_ITEMS, t, r);
    else if (i == 2) {
        if (tr->it[ui.trk_cur % TRK_ITEMS] != TI_END && tr->it[ui.trk_cur % TRK_ITEMS] != TI_DROP &&
            tr->it[ui.trk_cur % TRK_ITEMS] != TI_GAP) {
            text_cat(t, "X");
            int_text(tr->rep[ui.trk_cur % TRK_ITEMS], t + 1);
        } else if (tr->it[ui.trk_cur % TRK_ITEMS] == TI_DROP)
            text_cat(t, *trk_brk(ui.trk_cur) & 1u ? "ON" : "OFF");
        else
            text_cat(t, "-");
    } else if (tr->it[ui.trk_cur % TRK_ITEMS] == TI_DROP)
        text_cat(t, GAPM_NAME[*trk_brk(ui.trk_cur) >> 1 & 3u]);
    else if (!trk_is_pat(tr, ui.trk_cur))
        text_cat(t, "-");
    else if (!*trk_brk(ui.trk_cur) || *trk_brk(ui.trk_cur) > n_breaks)
        text_cat(t, "SAME");
    else
        text_cat(t, break_name(*trk_brk(ui.trk_cur) - 1u));
}
static void track_say(int i)             /* the knob turned, on the strip */
{
    static const char *const N[2][4] = {{"KICK", "PUT", "LOOPS", "BREAK"}, {"PLAY", "FROM ITEM", "AT THE END", ""}};
    char t[20];
    track_value(i, t);
    int drp = !MS_NOTRK && !ui.tpage && trk_now()->it[ui.trk_cur % TRK_ITEMS] == TI_DROP;
    app_say(drp && i == 2 ? "STUTTER" : drp && i == 3 ? "GAP KEEPS" : N[ui.tpage & 1u][i & 3], t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
/* LOAF BREAKER (FLEXOR, 11 Nov 2026): BEGINNER's SONG keeps each part's essentials: TRACKS the item's pattern (K2)
 * and its loops (K3); PLAY the track (K1); DROP the build's length (K1); BUILD its style (K1). The rest as it was set */
static int trk_knob_ok(int i)            /* (0.9.22, FLEXOR: BEGINNER's SONG whole, as EXPERT's: every knob, ALGORITHM
                                          * the items, PRESETS' BUILD KICK and TEMPO RISE) */
{
    (void)i;
    return 1;
}
static void track_turn(int i, int32_t d)
{
    track_t *t = trk_now();
    uint32_t c = ui.trk_cur % TRK_ITEMS;
    int dir = d > 0 ? 1 : -1;
    if (RST_ON) {                        /* RESET (GLO): K1 (or ALGORITHM) what; K2, K3 or K4 turned RST_TURNS clicks:
                                          * done (then 3 s of nothing: the clicks past the last don't count) */
        if (rst_cool())
            return;
        if (i == 3)                      /* (LOAF BREAKER, 0.239, FLEXOR: K4 what; K2 alone the clicks, then GLO asked) */
            reset_pick(d);
        else if (i == 1) {
            uint32_t n = (uint32_t)(d < 0 ? -d : d);
            if (rst_asking())            /* (asked already: another turn, no harm) */
                return;
            if (!rst_live())
                ui.rst_n = 0u;
            ui.rst_n = (uint8_t)(ui.rst_n + n < RST_TURNS ? ui.rst_n + n : RST_TURNS);
            ui.rst_arm = plat_ms() | 1u;
            if (ui.rst_n >= RST_TURNS) {
                ui.rst_n = 0u;
                ui.rst_arm = 0u;
                ui.rst_ask = plat_ms() | 1u;
                app_say(RST_NAME[ui.rst_sel % NRST], "PRESS GLO TO RESET");
            } else {
                char t[16] = "TURN: ";
                int_text((int32_t)ui.rst_n, t + 6);
                text_cat(t, " / 5");
                app_say(RST_NAME[ui.rst_sel % NRST], t);
            }
        }
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    }
    if (!trk_knob_ok(i)) {
        easy_no(knob_name(i));           /* (BEGINNER: not this one) */
        return;
    }
    if (LB_CUSTOM || MS_NOTRK) {
        return;
    } else if (!MS_NOPLAY && ui.tpage == 1u) {
        if (i == 0) {
            set.trk = (uint8_t)clamp((int32_t)set.trk + dir, 0, (int32_t)NTRACKS - 1);
            changed();
        } else if (i == 1) {
            uint32_t n = trk_len(t);
            TRK_FROM = (uint8_t)clamp((int32_t)TRK_FROM + dir, 0, n ? (int32_t)n - 1 : 0);
            set_dirty = 1u;
        } else if (i == 2) {
            t->end = (uint8_t)clamp((int32_t)t->end + dir, 0, 2);
            set_dirty = 1u;
        } else
            return;
    } else {
        if (i < 0) {                     /* (ALGORITHM) the item: up to the one after the last */
            uint32_t n = trk_len(t);
            char s[8];
            ui.trk_cur = (uint8_t)clamp((int32_t)c + dir, 0, (int32_t)(n < TRK_ITEMS ? n : TRK_ITEMS - 1u));
            int_text((int32_t)ui.trk_cur + 1, s);
            app_say("ITEM", s);
            ui.redraw |= RG_BLOCKS | RG_FOOT;
            return;
        } else if (i == 0) {             /* LOAF BREAKER: K1 the item's kick: SAME (the one playing), KICK 1..10; a
                                          * DROP's: its build's (back at the drop) */
            if (!trk_is_pat(t, c) && t->it[c] != TI_DROP)
                return;
            *trk_kick(c) = (uint8_t)clamp((int32_t)*trk_kick(c) + dir, 0, (int32_t)KICK_MEMS);
        } else if (i == 1) {             /* END, EMPTY, DROP, P1..P64 (LOAF BREAKER: DROP just left of P1, the 64
                                          * past; EMPTY left of it, a case emptied: gone with one more turn left, or
                                          * ENV held) */
            static uint32_t del_t;       /* (0.9.26, FLEXOR: an item deleted, K2 left does nothing until the knob has
                                          * rested 0.7 s, each turn meanwhile counted again: the next item,
                                          * moved into its place, not deleted too by a hard turn) */
            if (dir < 0 && del_t && plat_ms() - del_t < 700u) {
                del_t = plat_ms() | 1u;
                return;
            }
            uint32_t dn = *trk_brk(c) >> 3 & 15u;
            int32_t v = t->it[c] == TI_DROP ? (dn ? 1 + (int32_t)dn : 2 + (int32_t)NDROPS) : t->it[c] == TI_GAP ? 1 :
                        t->it[c] == TI_END ? 0 : (int32_t)t->it[c] + 2 + (int32_t)NDROPS;   /* (0.9.58: END, EMPTY, DROP
                                          * 1-8, DROP (the one selected: just left of P1, as ever), the patterns) */
            v = clamp(v + (t->it[c] == TI_END && dir > 0 ? 3 + (int32_t)NDROPS : dir), 0, (int32_t)NPAT_ALL + 2 + (int32_t)NDROPS);   /* (the END: P1 at once) */
            if (v == 0 && trk_len(t) > c + 1u) {   /* (an END inside: the items after it moved up, the item gone) */
                uint32_t k;
                for (k = c; k + 1u < TRK_ITEMS; k++) {
                    t->it[k] = t->it[k + 1u];
                    t->rep[k] = t->rep[k + 1u];
                    *trk_brk(k) = *trk_brk(k + 1u);
                    *trk_kick(k) = *trk_kick(k + 1u);
                }
                t->it[TRK_ITEMS - 1u] = TI_END;
                *trk_brk(TRK_ITEMS - 1u) = *trk_kick(TRK_ITEMS - 1u) = 0u;
                if (TRK_FROM > c)        /* (the first item: where it was) */
                    TRK_FROM--;
                app_say("ITEM", "DELETED");
                del_t = plat_ms() | 1u;
                set_dirty = 1u;
                ui.redraw |= RG_BLOCKS | RG_FOOT;
                return;
            }
            if (t->it[c] == TI_END && v && c > trk_len(t))
                return;
            if ((v >= 2 && v <= 2 + (int32_t)NDROPS) != (t->it[c] == TI_DROP))
                *trk_brk(c) = 0u;        /* (a DROP's byte its STUTTER, a pattern's its break: neither carried over) */
            if (v >= 2 && v <= 2 + (int32_t)NDROPS)   /* (0.9.58: its drop, bits 3-6: 1..8, 0 the one selected) */
                *trk_brk(c) = (uint8_t)((*trk_brk(c) & 7u) | (uint32_t)(v < 2 + (int32_t)NDROPS ? v - 1 : 0) << 3);
            t->it[c] = v >= 2 && v <= 2 + (int32_t)NDROPS ? TI_DROP : v == 1 ? TI_GAP : v == 0 ? TI_END
                       : (uint8_t)(v - 2 - (int32_t)NDROPS);
            if (!t->rep[c])
                t->rep[c] = 1u;
        } else if (i == 2) {
            if (t->it[c] == TI_DROP) {   /* (0.9.26, FLEXOR: a DROP's K3 its STUTTER, right ON, left OFF) */
                *trk_brk(c) = (uint8_t)((*trk_brk(c) & ~1u) | (dir > 0 ? 1u : 0u));
                set_dirty = 1u;
                track_say(2);
                return;
            }
            if (t->it[c] == TI_END || t->it[c] == TI_GAP)
                return;
            t->rep[c] = (uint8_t)clamp((int32_t)t->rep[c] + dir, 1, 16);
        } else if (t->it[c] == TI_DROP) {   /* (0.9.26, FLEXOR: a DROP's K4, what its GAP keeps: NOTHING, BREAK,
                                          * DRUMS, ECHOES; the GAP's length BUILD's K4) */
            *trk_brk(c) = (uint8_t)((*trk_brk(c) & ~6u) |
                                    (uint32_t)clamp((int32_t)(*trk_brk(c) >> 1 & 3u) + dir, 0, 3) << 1);   /* (its drop kept) */
            set_dirty = 1u;
            if (!set.drop_gap) {
                app_say("NO GAP YET", "SONG > BUILD: K4 GAP");
                ui.redraw |= RG_BLOCKS | RG_FOOT;
                return;
            }
        } else {                         /* (LOAF BREAKER: K4 the item's break; the END on PLAY's K3) */
            if (!trk_is_pat(t, c))
                return;
            *trk_brk(c) = (uint8_t)clamp((int32_t)*trk_brk(c) + dir, 0, (int32_t)n_breaks);
        }
        set_dirty = 1u;
    }
    track_say(i);
}
/* PRESETS on ENV: the track (TRACKS and PLAY the same) */
static void track_pick(int32_t d)
{
    set.trk = (uint8_t)clamp((int32_t)set.trk + (d > 0 ? 1 : -1), 0, (int32_t)NTRACKS - 1);
    ui.trk_cur = 0u;
    changed();
    say_int("TRACK", (int32_t)set.trk + 1, "");
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
/* LOAF BREAKER: TRACKS, SEL + PLAY: the item edited is where PLAY starts the track (again on it: from the first) */
static void track_from_here(void)
{
    const track_t *t = trk_now();
    uint32_t c = ui.trk_cur % TRK_ITEMS;
    if (c >= trk_len(t)) {
        app_say("START", "PAST THE END");
        return;
    }
    TRK_FROM = (uint8_t)(TRK_FROM == c ? 0u : c);
    set_dirty = 1u;
    say_int("START AT ITEM", (int32_t)TRK_FROM + 1, "");
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
/* (0.9.80, FLEXOR: the white keys no longer pick on SONG (TRACKS' pattern, PLAY's track, DROP BANK's drop): unnumbered,
 * a wrong one is too easy; the knobs do it, the keys play the slices) */
/* ENV held on TRACKS: the items after the one edited one place right, a gap after it (the one edited stays where it
 * is); the gap edited with K2 (a pattern or a DROP; K2 left: the gap gone again). Played past if left.
 * ENV held on a gap: it goes, the items on its sides closed up */
static void track_gap(void)
{
    track_t *t = trk_now();
    uint32_t n = trk_len(t), c = ui.trk_cur % TRK_ITEMS, k;
    if (c < n && t->it[c] == TI_GAP) {   /* (on a space: it goes, the items on each side close up, the cursor on the
                                          * one before) */
        for (k = c; k + 1u < TRK_ITEMS; k++) {
            t->it[k] = t->it[k + 1u];
            t->rep[k] = t->rep[k + 1u];
            *trk_brk(k) = *trk_brk(k + 1u);
            *trk_kick(k) = *trk_kick(k + 1u);
        }
        t->it[TRK_ITEMS - 1u] = TI_END;
        *trk_brk(TRK_ITEMS - 1u) = *trk_kick(TRK_ITEMS - 1u) = 0u;
        if (TRK_ON && ui.trk_pos > c)
            ui.trk_pos--;
        if (ui.trk_drop != 0xFFu && ui.trk_drop > c)
            ui.trk_drop--;
        if (TRK_FROM > c)
            TRK_FROM--;
        ui.trk_cur = (uint8_t)(c ? c - 1u : 0u);
        set_dirty = 1u;
        app_say("SPACE", "REMOVED");
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    }
    if (c >= n) {
        app_say("SPACE", "NOTHING AFTER");
        return;
    }
    if (n >= TRK_ITEMS) {
        app_say("SPACE", "TRACK FULL");
        return;
    }
    for (k = n; k > c + 1u; k--) {       /* (the END too, once there is room for it) */
        t->it[k] = t->it[k - 1u];
        t->rep[k] = t->rep[k - 1u];
        *trk_brk(k) = *trk_brk(k - 1u);
        *trk_kick(k) = *trk_kick(k - 1u);
    }
    t->it[c + 1u] = TI_GAP;
    t->rep[c + 1u] = 0u;
    *trk_brk(c + 1u) = *trk_kick(c + 1u) = 0u;
    ui.trk_cur = (uint8_t)(c + 1u);
    if (TRK_ON && ui.trk_pos > c && ui.trk_pos + 1u < TRK_ITEMS)
        ui.trk_pos++;                    /* (a track playing: on where it was) */
    if (ui.trk_drop != 0xFFu && ui.trk_drop > c && ui.trk_drop + 1u < TRK_ITEMS)
        ui.trk_drop++;
    if (TRK_FROM > c && TRK_FROM + 1u < TRK_ITEMS)
        TRK_FROM++;
    set_dirty = 1u;
    say_int("SPACE AT", (int32_t)c + 2, "");
    app_say(ui.msg[0], "K2: A PATTERN");
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}

/* the picture, y 44..191 (148 rows, drawn in strips): TRACKS and PLAY the track's items in four rows of eight (a
 * pattern "P3" and its loops "X4", a DROP lit amber, the END), the item edited (TRACKS) or played from (PLAY)
 * outlined, the one playing lit; above them the track, its length and what it does at its end. DROP: its four
 * settings, large */
#define TK_GY 22                         /* the items' grid begins */
#define TK_CH 31                         /* a row of items */
/* LOAF BREAKER: ENV's PLAY, a radio: the stations (the tracks 1-8) on a lit dial, the needle gliding to the one K1
 * tunes, a big knob turned to it, the station's name and what it plays, PRESS PLAY blinking (ON AIR while it plays) and
 * the speaker's grille */
static void radio_disc(int32_t cx, int32_t cy, int32_t r, uint16_t c)   /* a filled circle */
{                                        /* (18 Dec 2026: its rows in this strip alone, each half-width w from the row
                                          * before's, the largest with w * w + y * y <= r * r as ever, not counted from 0) */
    int32_t y = -r, y1 = r, w = 0;
    if (y < cv_y0 - cv_oy - cy)
        y = cv_y0 - cv_oy - cy;
    if (y1 > cv_y1 - 1 - cv_oy - cy)
        y1 = cv_y1 - 1 - cv_oy - cy;
    for (; y <= y1; y++) {
        while ((w + 1) * (w + 1) + y * y <= r * r)
            w++;
        while (w > 0 && w * w + y * y > r * r)
            w--;
        cv_rect(cx - w, cy + y, 2 * w + 1, 1, c);
    }
}
static void radio_picture(void)
{
    const track_t *t = trk_now();
    uint32_t i, n = trk_len(t), now = plat_ms();
    int32_t x, k;
    float a;
    char s[24], u[8];
    int on_air = TRK_ON && 1;
    /* the dial: a lit window, a scale, the stations */
    cv_rect(6, 2, 228, 44, C_BLOCK);
    cv_rect(10, 6, 220, 36, RGB(40, 26, 12));
    for (x = 0; x <= 56; x++) {          /* (the scale's ticks, the long ones the stations) */
        int32_t px = 20 + x * 200 / 56, lng = !(x % 8);
        cv_rect(px, lng ? 22 : 26, 1, lng ? 12 : 5, lng ? C_AMB : RGB(120, 80, 40));
    }
    for (i = 0; i < NTRACKS; i++) {
        int32_t px = 20 + (int32_t)i * 200 / 7;
        s[0] = (char)('1' + i);
        s[1] = 0;
        cv_text(px - 2, 8, &FONT_XS, s, i == set.trk % NTRACKS ? C_WHITE : trk_len(&pats.trk[i]) ? C_AMB
                : RGB(110, 70, 35));
    }
    x = 20 + (int32_t)(ui.radio * 200.0f / 7.0f + 0.5f);
    cv_rect(x - 1, 7, 3, 34, C_HI);      /* the needle */
    cv_rect(x, 7, 1, 34, C_WHITE);
    /* the knob: a dark ring, its face, a line to where it points (-135..+135 degrees over the eight) */
    radio_disc(42, 100, 30, C_BLOCK);
    radio_disc(42, 100, 25, RGB(70, 70, 78));
    radio_disc(42, 100, 21, RGB(110, 110, 120));
    a = (-0.375f + 0.75f * ui.radio / 7.0f);   /* (turns from straight up) */
    for (k = 6; k <= 20; k++)
        cv_rect(42 + (int32_t)((float)k * brk_sin_turns(a)), 100 - (int32_t)((float)k * brk_sin_turns(a + 0.25f)), 3,
                3, C_HI);
    for (k = 0; k < 9; k++) {            /* (its marks around) */
        float b = -0.375f + 0.75f * (float)k / 8.0f;
        cv_rect(42 + (int32_t)(34.0f * brk_sin_turns(b)), 100 - (int32_t)(34.0f * brk_sin_turns(b + 0.25f)), 2, 2,
                C_GRAY);
    }
    cv_text(26, 136, &FONT_XS, "TUNING", C_GRAY);
    /* the station */
    s[0] = 0;
    text_cat(s, "TRACK ");
    int_text((int32_t)set.trk + 1, s + 6);
    cv_text(86, 56, &FONT_B, s, C_WHITE);
    s[0] = 0;
    int_text((int32_t)trk_bars(t), s);
    text_cat(s, " BARS  ");
    int_text((int32_t)n, u);
    text_cat(s, u);
    text_cat(s, n == 1u ? " ITEM" : " ITEMS");
    cv_text(86, 78, &FONT_XS, n ? s : "EMPTY: MAKE IT ON TRACKS", C_GRAY);
    s[0] = 0;
    text_cat(s, "FROM ");
    int_text((int32_t)TRK_FROM + 1, u);
    text_cat(s, u);
    text_cat(s, "  ");
    text_cat(s, TRK_END_NAME[t->end % 3u]);
    cv_text(86, 90, &FONT_XS, s, C_GRAY);
    if (on_air)                          /* ON AIR, or PRESS PLAY blinking */
        cv_text(86, 106, &FONT_T, (now / 400u) & 1u ? "ON AIR" : "", C_HI);
    else if (n)
        cv_text(86, 106, &FONT_T, (now / 500u) & 1u ? "PRESS PLAY" : "", C_HI);
    for (k = 0; k < 4; k++)              /* the speaker's grille */
        for (x = 0; x < 24; x++)
            cv_rect(88 + x * 6, 124 + k * 6, 2, 2, RGB(60, 60, 66));
}
/* the build on its time line: its bars, the drums' roll, the break, the filter's sweep, the riser, the gap (what it keeps still there), the
 * drop, what comes after at its right; the drops 1-8 on top (PRESETS), the lines of the part in hand lit; while it builds, where it is */
static void drop_picture(void)
{
    static const char *const LN[4] = {"DRUMS", "BREAK", "SWEEP", "RISER"};
    uint32_t i, k, p = pg_part(), bars = DROP_BARS[set.drop_bars % 5u], sty = set.drop_style % DS_N, br = (uint32_t)dp_get(2u);
    uint32_t keep = steps.dm[drop_sel()][11] & 3u, sw = set.drop_sweep & 3u;
    int32_t x0 = 44, w = 128, x1 = x0 + w, gx = x1 - (bars ? w * DROP_GAP[set.drop_gap % 6u] / (int32_t)(16u * bars) : 0), x, y;
    char s[20] = "DROP ";
    int_text((int32_t)drop_sel() + 1, s + 5);
    cv_text(6, 1, &FONT_B, s, C_HI);
    for (i = 0; i < NDROPS; i++) {
        s[0] = (char)('1' + i);
        s[1] = 0;
        cv_rect(76 + (int32_t)i * 20, 2, 18, 15, i == drop_sel() ? C_HI : C_BLOCK);
        text_in(76 + (int32_t)i * 20, 2, 18, 15, s, i == drop_sel() ? C_BLACK : C_GRAY, 0, 0);
    }
    for (i = 0; i < 4u; i++) {
        y = 23 + (int32_t)i * 26;
        text_in(4, y, 38, 22, LN[i], p == (i < 2u ? 0u : 2u) ? C_WHITE : C_DIM, 1, 1);
        for (k = 0; k < bars; k++)
            cv_rect(x0 + w * (int32_t)k / (int32_t)bars, y, w / (int32_t)bars - 1, 22, C_BLOCK);
        for (k = 0; bars && k < 32u; k++) {   /* (32 columns of 4 px: how near the drop) */
            uint32_t n = k < 8u ? 8u : k < 16u ? 4u : k < 24u ? 2u : 1u;
            int hit = !(k % n), dr = sty <= DS_BOTH || sty == DS_RANDOM;
            int32_t h = 0;
            uint16_t c = C_AMB;
            x = x0 + (int32_t)k * 4;
            if (x >= gx && !(i == 0u && keep == 2u) && !(i == 1u && keep == 1u))
                continue;
            if (i == 0u && dr && hit)
                h = 20, c = sty == DS_KICK ? DR_COL[0] : DR_COL[1];
            else if (i == 1u)
                h = sty == DS_STUTTER || (br && k >= (br == 1u ? 0u : br == 2u ? 16u : 24u)) ? hit ? 20 : 0 : 10, c = C_GRAY;
            else if (i == 2u && sw < 2u)
                h = 2 + (int32_t)(sw ? 31u - k : k) * 18 / 31, c = C_HI;
            else if (i == 3u)
                h = (int32_t)(k * set.drop_riser) / 155;
            if (h)
                cv_rect(x, y + 21 - h, 3, h, c);
            if (h && i == 0u && sty == DS_BOTH)
                cv_rect(x, y + 11, 3, 10, DR_COL[0]);
        }
    }
    if (!bars)
        text_in(x0, 23, w, 100, "NO BUILD", C_GRAY, 1, 0);
    else if (build_p >= 0.0f)            /* (where the build is) */
        cv_rect(x0 + (int32_t)((float)(w - 2) * build_p), 21, 2, 104, C_WHITE);
    cv_rect(x1 + 1, 21, 2, 104, C_HI);   /* the drop */
    for (i = 0; i < 4u; i++) {           /* (what comes after) */
        y = 23 + (int32_t)i * 26;
        s[0] = 0;
        dp_value(1u, i, s);
        text_in(x1 + 7, y, 60, 10, DP_NAME[1][i], p == 1u ? C_WHITE : C_DIM, 0, 1);
        text_in(x1 + 7, y + 10, 60, 12, s, p == 1u ? C_HI : C_GRAY, 1, 1);
    }
}
static void track_picture(int32_t top)
{
    const track_t *t = trk_now();
    uint32_t i, n = trk_len(t);
    char s[20], r[8];
    cv_oy = -top;
    if (RST_ON) {                        /* RESET (GLO): the list (K4), what it puts back, the clicks */
        uint32_t w = ui.rst_sel % NRST;
        uint32_t on = rst_live() ? ui.rst_n : 0u;
        {                                /* (five at a time, the one picked kept in view) */
            uint32_t first = w < 2u ? 0u : w + 3u > NRST ? NRST - 5u : w - 2u;
            for (i = first; i < first + 5u && i < NRST; i++) {
                int32_t y = 6 + (int32_t)(i - first) * 20;
                cv_rect(6, y, 108, 17, i == w ? C_HI : C_BLOCK);
                cv_text(12, y + 2, &FONT_T, RST_NAME[i], i == w ? C_BLACK : C_GRAY);
            }
            if (first)                   /* (more above, more below) */
                cv_rect(116, 6, 2, 6, C_DIM);
            if (first + 5u < NRST)
                cv_rect(116, 92, 2, 6, C_DIM);
        }
        cv_text(124, 8, &FONT_XS, w == RST_WIPE ? (wiped ? "DONE: NOW INSTALL" : "ERASED FOR GOOD:")
                                                : "BACK TO THE START:", wiped && w == RST_WIPE ? C_HI : C_GRAY);
        {                                /* (what it puts back, in lines of ~18) */
            const char *p = RST_WHAT[w];
            int32_t y = 22;
            while (*p && y <= 82) {   /* (15 Dec 2026: the last line clear of the box under it) */
                char line[20];
                uint32_t n = 0u, cut = 0u;
                while (p[n] && n < 18u) {
                    if (p[n] == ' ')
                        cut = n;
                    n++;
                }
                if (p[n] && cut)
                    n = cut;
                memcpy(line, p, n);
                line[n] = 0;
                cv_text(124, y, &FONT_XS, line, C_WHITE);
                p += n;
                while (*p == ' ' || *p == ',')
                    p++;
                y += 12;
            }
        }
        {                                /* (LOAF BREAKER, 0.239: K2 five clicks, then GLO; just reset: DONE, the five
                                          * lit, the knobs at rest 3 s) */
            uint32_t done = rst_cool(), ask = rst_asking();
            cv_rect(6, 104, 148, 24, on || done || ask ? C_HI : C_BLOCK);
            cv_text(12, 110, &FONT_T, done ? "DONE  (WAIT 3 S)" : ask ? "PRESS GLO TO RESET" : on ? "KEEP TURNING K2"
                    : "TURN K2 x5, THEN GLO", on || done || ask ? C_BLACK : C_GRAY);
            for (i = 0; i < RST_TURNS; i++)  /* (the clicks so far: five boxes) */
                cv_rect(160 + (int32_t)i * 15, 106, 12, 20, done || ask || i < on ? C_HI : C_BLOCK);
        }
        cv_oy = 0;
        return;
    }
    if (LB_CUSTOM || MS_NOTRK || (!MS_NOPLAY && ui.tpage == 1u)) {
        if (!LB_CUSTOM && !MS_NOTRK)
            radio_picture();
        cv_oy = 0;
        return;
    }
    s[0] = 0;
    text_cat(s, "TRACK ");
    int_text((int32_t)set.trk + 1, s + 6);
    cv_text(6, 2, &FONT_B, s, C_WHITE);
    s[0] = 0;
    int_text((int32_t)trk_bars(t), s);
    text_cat(s, " BARS  ");
    text_cat(s, TRK_END_NAME[t->end % 3u]);
    cv_text(234 - text_w(&FONT_XS, s), 6, &FONT_XS, s, C_GRAY);
    if (TRK_ON && ui.tpage == 1u)
        cv_text(100, 6, &FONT_XS, "PLAYING", C_HI);
    if (!ui.tpage && TRK_FROM && TRK_FROM < n) {   /* (LOAF BREAKER: where PLAY starts it) */
        char f[12] = "FROM ";
        int_text((int32_t)TRK_FROM + 1, f + 5);
        cv_text(100, 6, &FONT_XS, f, C_WHITE);
    }
    for (i = 0; i < TRK_ITEMS; i++) {
        int32_t x = 1 + (int32_t)(i % 8u) * 30, y = TK_GY + (int32_t)(i / 8u) * TK_CH;
        int mark = ui.tpage ? i == TRK_FROM : i == ui.trk_cur;
        int now = TRK_ON && i == ui.trk_pos;
        uint16_t bg = now ? C_HI : i < n ? (t->it[i] == TI_DROP ? C_AMB : C_BLOCK) : C_BLACK;
        if (i > n)
            cv_rect(x + 10, y + 13, 8, 1, C_LINE);   /* (past the END: nothing) */
        else if (i < n && t->it[i] == TI_GAP) {   /* (a gap: its outline, a +) */
            cv_frame(x, y, 28, TK_CH - 3, C_LINE);
            cv_rect(x + 10, y + 12, 9, 1, C_GRAY);
            cv_rect(x + 14, y + 8, 1, 9, C_GRAY);
        } else
            cv_rect(x, y, 28, TK_CH - 3, bg);
        if (mark) {                      /* (the item edited: a white frame) */
            cv_frame(x - 1, y - 1, 30, TK_CH - 1, C_WHITE);
        }
        if (i == TRK_FROM && i < n && !ui.tpage) {   /* (LOAF BREAKER: the first item PLAY plays: a flag at its corner) */
            uint16_t fc = now ? C_BLACK : C_WHITE;
            cv_rect(x + 1, y + 1, 1, 7, fc);
            cv_rect(x + 2, y + 2, 1, 5, fc);
            cv_rect(x + 3, y + 3, 1, 3, fc);
            cv_rect(x + 4, y + 4, 1, 1, fc);
        }
        if (i > n || (i < n && t->it[i] == TI_GAP))
            continue;
        trk_item_text(t, i, s, r);
        {
            uint16_t c = now || t->it[i] == TI_DROP ? C_BLACK : i == n ? C_DIM : C_WHITE;
            char kk[6] = "";
            if (t->it[i] == TI_DROP && *trk_kick(i) && *trk_kick(i) <= KICK_MEMS) {
                kk[0] = 'K';
                int_text((int32_t)*trk_kick(i), kk + 1);
            }
            if (t->it[i] == TI_DROP && *trk_brk(i) & 1u)
                text_cat(kk, "S");       /* (0.9.26: its STUTTER; what its GAP keeps: B, D, E) */
            if (t->it[i] == TI_DROP && *trk_brk(i) >> 1 & 3u) {
                uint32_t kn = text_n(kk);
                kk[kn] = "BDE"[(*trk_brk(i) >> 1 & 3u) - 1u];
                kk[kn + 1u] = 0;
            }
            char dn[4] = "DRP";          /* (0.9.58: DROP n, "D2") */
            if (t->it[i] == TI_DROP && *trk_brk(i) >> 3 & 15u) {
                dn[0] = 'D';
                int_text((int32_t)(*trk_brk(i) >> 3 & 15u), dn + 1);
            }
            if (t->it[i] == TI_DROP && kk[0]) {   /* (LOAF BREAKER: its build's kick under it, S its STUTTER) */
                text_in(x, y, 28, 14, dn, c, 1, 0);   /* (15 Dec 2026: two lines, each in its half of the 28) */
                text_in(x, y + 14, 28, 14, kk, c, 1, 0);
            } else if (t->it[i] == TI_DROP)
                text_in(x, y, 28, 28, dn, c, 1, 0);
            else {
                text_in(x, y, 28, r[0] ? 14 : 28, s, c, 0, 0);
                if (r[0]) {                  /* (its loops, its own break, its own kick: "X4 B3 K7", the first ones
                                          * left out where they don't fit) */
                    char b[4] = "B", kk[4] = "K";
                    const char *part[3];
                    uint16_t col[3];
                    uint32_t np = 0u, q, a = 0u;
                    int32_t w = 0, x0;
                    part[np] = r;
                    col[np++] = now ? C_BLACK : C_GRAY;
                    if (*trk_brk(i) && *trk_brk(i) <= n_breaks) {
                        int_text((int32_t)*trk_brk(i), b + 1);
                        part[np] = b;
                        col[np++] = now ? C_BLACK : C_AMB;
                    }
                    if (*trk_kick(i) && *trk_kick(i) <= KICK_MEMS) {
                        int_text((int32_t)*trk_kick(i), kk + 1);
                        part[np] = kk;
                        col[np++] = now ? C_BLACK : C_HI;
                    }
                    for (;;) {                   /* (from the first that fits on) */
                        w = 0;
                        for (q = a; q < np; q++)
                            w += text_w(&FONT_XS, part[q]) + (q > a ? 3 : 0);
                        if (w <= 27 || a + 1u >= np)
                            break;
                        a++;
                    }
                    x0 = x + (28 - w) / 2;
                    for (q = a; q < np; q++) {
                        cv_text(x0, y + 13, &FONT_XS, part[q], col[q]);   /* (its ink 16..24: centred in the lower half) */
                        x0 += text_w(&FONT_XS, part[q]) + 3;
                    }
                }
            }
        }
    }
    cv_oy = 0;
}
static void draw_track(void)
{
    int32_t top;
    for (top = 0; top < 148; top += 60) {   /* (the canvas holds 60 rows) */
        int32_t h = 148 - top < 60 ? 148 - top : 60;
        cv_begin(240, (uint32_t)h, C_BLACK);
        track_picture(top);
        cv_blit(0, (uint32_t)(44 + top));
    }
}
#include "motion.c"                      /* (MOTION, M SET) */

#include "assign.c"                      /* (ASSIGN, REC ASN, HOME K4) */

/* the doors of ENV's DROP and CHAIN (ui/page.h) */
static void env_draw(const brk_status_t *st, uint32_t now)
{
    uint32_t y0 = pg_top(), y1 = pg_end(), y;
    (void)st, (void)now;
    for (y = y0; y < y1; y += 60u) {     /* (the canvas holds 60 rows) */
        cv_begin(240, y1 - y < 60u ? y1 - y : 60u, C_BLACK);
        cv_oy = (int32_t)y0 - (int32_t)y;
        if (pg_row() == R_CN)
            chain_picture();
        else
            drop_picture();
        cv_oy = 0;
        cv_blit(0, y);
    }
}
static void drop_clip(void);             /* (main.c) */
static int dp_copy(void) { drop_clip(); return 1; }
static const page_t DP_DOOR = {.say = DP_SAY, .part = DP_PART, .name = dp_name, .value = dp_value, .norm = dp_norm, .wait = dp_wait,
    .turn = dp_turn, .presets = dp_presets, .copy = dp_copy, .draw = env_draw};
static const page_t CN_DOOR = {.say = CN_SAY, .in = cn_in, .load = cn_load, .name = cn_name, .value = cn_value, .wait = cn_wait, .turn = cn_turn, .algo = chain_algo,
    .draw = env_draw};
