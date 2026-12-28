/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the pattern sequencer (SEQ), the drum lanes and REC. (Part of app.c's unity: included there in order.) */

/* ---- the pattern sequencer (SEQ) and the drum lanes: the white keys on the SEQ, KICK and SNARE / HAT pages, REC */
enum { SL_BREAK1, SL_BREAK2, SL_KICK, SL_KICK2, SL_KICK3, SL_KICK4, SL_SNARE, SL_SNARE2, SL_SNARE3, SL_SNARE4, SL_HAT,
       SL_HAT2, SL_HAT3, SL_HAT4, SL_CLAP, SL_CLAP2, SL_CLAP3, SL_CLAP4, NSEQL };   /* (0.9.30, FLEXOR: every drum four bars) */   /* (LOAF BREAKER, 0.209: the MELODY's two gone) */                /* GLOUPI BREAKS: the kick's four bars and the snare's two, a lane each;
                                          * LOAF BREAKER: the hat's two, the clap's two */
static const char *const SEQ_LANE_NAME[NSEQL] = {"BRK 1-16", "BRK 17-32", "KICK 1-16", "KICK 17-32", "KICK 33-48",
                                                 "KICK 49-64",
#if !LB_CUT_DRUMS                        /* (the CUSTOM: the kick's lanes alone, the drums' names never shown) */
                                                 "SNARE 1-16", "SNARE 17-32", "SNARE 33-48", "SNARE 49-64",
                                                 "HAT 1-16", "HAT 17-32", "HAT 33-48", "HAT 49-64", "CLAP 1-16",
                                                 "CLAP 17-32", "CLAP 33-48", "CLAP 49-64"
#endif
};
#define SQ_BRK_MIN 18                    /* LOAF BREAKER (0.242, FLEXOR): a break row's pitch, the rows' average (the grid's
                                          * height over its rows), between this (its number inside its box) and 24 */
#define SQ_BRK_MAX 24
#define SQ_H 162                         /* the picture's rows (screen 44..205; 0.9.86, FLEXOR: "enlève la ligne des
                                          * touches noires au dessus des carrés de knob pour gagner de la place pour le
                                          * séquenceur": 148 before, 44..191, the black keys' row under it) */
#define SQ_X 30                          /* the steps begin (the names before) */
static uint32_t text_n(const char *t) { uint32_t n = 0u; while (t[n]) n++; return n; }   /* (no libc's strlen on the FM-1) */
#define NDR_UI (LB_CUT_DRUMS ? 1u : NDRUMS)   /* (the drums the pages show: the CUSTOM, the kick alone) */
#define DR_UI0 (LB_NOKICK ? 1u : 0u)     /* (the first: LOAF BREAKER BREAK v2, no kick, the SNARE) */
#define SL_FIRST (LB_NOKICK ? SL_SNARE : SL_KICK)   /* (SEQ's first drum lane) */
static const char *const DRUM_NAME[NDRUMS] = {"KICK", "SNARE", "HAT", "CLAP"};
static const char *const DRUM_TAG[NDRUMS] = {"KICK", "SN", "HH", "CP"};   /* (EDIT's tabs) */
static const uint8_t SL_DR[NSEQL] = {0u, 0u, DR_KICK, DR_KICK, DR_KICK, DR_KICK, DR_SNARE, DR_SNARE, DR_SNARE, DR_SNARE,
                                     DR_HAT, DR_HAT, DR_HAT, DR_HAT, DR_CLAP, DR_CLAP, DR_CLAP, DR_CLAP};   /* a drum
                                          * lane's drum, and its bar */
static const uint8_t SL_BAR[NSEQL] = {0u, 1u, 0u, 1u, 2u, 3u, 0u, 1u, 2u, 3u, 0u, 1u, 2u, 3u, 0u, 1u, 2u, 3u};
static int sl_kick(uint32_t sl) { return sl >= SL_KICK && sl <= SL_KICK4; }
#if LB_CUT_DRUMS                            /* (22 Dec 2026, for room: the CUSTOM's lanes the kick's alone, sl_active) */
static uint32_t sl_drum(uint32_t sl) { (void)sl; return DR_KICK; }
#else
static uint32_t sl_drum(uint32_t sl) { return SL_DR[sl % NSEQL]; }
#endif
static uint32_t sl_get(const pat_t *p, uint32_t sl)   /* the 16 steps a drum lane of SEQ (SL_KICK..) edits */
{
    return drum_bar(p, sl_drum(sl), SL_BAR[sl % NSEQL]);
}
static void sl_set(pat_t *p, uint32_t sl, uint32_t m)
{
    drum_bar_set(p, sl_drum(sl), SL_BAR[sl % NSEQL], m & 0xFFFFu);
}
static uint32_t sl_bars(const pat_t *p, uint32_t sl)   /* the bars its drum plays now: the kick 4, 2 or 1, the rest 2 or 1 */
{
    return drum_bars(p, sl_drum(sl));
}
static int sl_active(const pat_t *p, uint32_t sl)   /* a lane of SEQ the pattern has (its drum's length) */
{
    if (LB_CUT_DRUMS && sl >= SL_SNARE)     /* (the CUSTOM: the kick's lanes alone) */
        return 0;
    if (LB_NOKICK && sl_kick(sl))        /* (LOAF BREAKER BREAK v2: no kick lane) */
        return 0;
    return sl < SL_KICK || SL_BAR[sl % NSEQL] < sl_bars(p, sl);
}
static int sl_now(const brk_status_t *st, uint32_t sl)   /* the step playing in that lane's 16, -1 another bar or none */
{
    const pat_t *p = &pats.p[set.pattern % NPAT];
    if (!st->playing || st->bar64 < 0 || (uint32_t)(st->bar64 >> 4) % sl_bars(p, sl) != SL_BAR[sl % NSEQL])
        return -1;
    return st->bar64 & 15;
}
static void seq_lane_fix(void)           /* a lane the pattern hasn't (a length shortened, another pattern): its first */
{
    const pat_t *p = &pats.p[set.pattern % NPAT];
    if (!sl_active(p, ui.seq_lane))
        ui.seq_lane = (uint8_t)(ui.seq_lane - SL_BAR[ui.seq_lane % NSEQL]);
    if (LB_NOKICK && sl_kick(ui.seq_lane))   /* (LOAF BREAKER BREAK v2: no kick lane: the SNARE's) */
        ui.seq_lane = SL_SNARE;
    if (ui.seqv >= SV_ONE && ui.seqv < SV_ONE + 5u)   /* (a row put in hand from outside, on an instrument's tab: that row's tab) */
        ui.seqv = (uint8_t)(SV_ONE + (ui.seq_lane < SL_KICK ? 4u : (ui.seq_lane - SL_KICK) / 4u));
}
static int brk_shown(uint32_t sl)         /* (a break row on the grid: SELECT's FULL view, BREAK ROWS 16 or 32; 0.9.31,
                                          * FLEXOR: BEGINNER too) */
{
    (void)sl;                            /* (3 Dec 2026, FLEXOR: "tu supprime full et tu le remplace par drum que tu nommera
                                          * full (il s'appellera full mais sans le break)": the grid never shows the break's
                                          * rows now; its steps are BAR's and STEP's. set.brkv kept for an older firmware) */
    return 0;
}
/* (29 Nov 2026, a TEST, FLEXOR: "Montre moi ... ce que donnerai le séquenceur comme tu l'imagine"): SEQ's views BAR
 * (one bar of every drum, large, the four bars' map over it, the keys' numbers under it) and LANE (one drum's four bars,
 * its steps' HITS, COND, NUDGE and NOTE / OH under them); ui.seqv, 0 the grid as before */
enum { SV_GRID = MS_NOFULL ? 0xFFF0 : 0, SV_BAR = 1, SV_LANE = MS_NOLANE ? 0xFFF1 : 2 };
/* ONE INSTRUMENT ALONE (26 Dec 2026, FLEXOR: "si j'ai des nombres de steps qui ne sont pas égaux sur le kick, le snare, le hi-hat ... il est difficile de
 * s'y retrouver ... un autre sous-menu dans lequel il y ait les catégories d'instruments seuls"): SEQ's tabs KICK SNARE HAT CLAP BREAK, ui.seqv SV_ONE and
 * the instrument: its bars alone, one under the other, as large as there are few; ALGORITHM the one in hand. PATTERN has them all, a bar at a time */
static uint32_t sv_one(void) { return ui.seqv >= SV_ONE && ui.seqv < SV_ONE + 5u ? ui.seqv - SV_ONE + 1u : 0u; }   /* (0 no; 1 + DR_*; 5 the break) */
static int sv_rows(void) { return ui.seqv == SV_BAR || sv_one(); }   /* (a page of the pattern's rows) */
static int lane_ok(uint32_t sl)          /* (a lane ALGORITHM stops on: the pattern's drums, the break's rows shown) */
{
    if (ui.seqv == SV_BAR && sl < SL_KICK)   /* (BAR: the break's two halves, bars 1 and 2; LOAF KICKER none) */
        return !LB_NOBRK;
#if !MS_NOLANE
    if (ui.seqv == SV_LANE && sl < SL_KICK)   /* (LANE: the drums alone) */
        return 0;
#endif
    return sl >= SL_KICK ? sl_active(&pats.p[set.pattern % NPAT], sl) : brk_shown(sl);
}
static uint8_t rec_step;                 /* LOAF BREAKER: REC stopped, step by step (and STEP): the step the next key writes */
static void step_say(const char *what);
static void seq_value(int i, char *t);
enum { UNDO_PASTE = 1, UNDO_CLEAR, UNDO_LANE };   /* (UNDO_LANE + the knob) */
static void undo_mark(uint32_t what);
static uint32_t n_slices(void)
{
    const brk_break_t *b = brk_get_break();
    return b && b->nslices < 16u ? b->nslices : 16u;
}
static pat_t *pat_now(void) { return &pats.p[set.pattern % NPAT]; }

/* a pattern's scene (24 Dec 2026, SPEC 2.3), three bytes: its KICK and its BREAK (0 SAME, else 1 + the number), its BRK SEQ (pl_own_get's) */
static void kick_mem_go(uint32_t n);     /* (kick.c) */
static void scene_get(uint32_t p, uint8_t *s)
{
    s[0] = kfxm.sck[p];
    s[1] = kfxm.scb[p];
    s[2] = (uint8_t)pl_own_get(p);
}
static void scene_in(uint32_t i, uint32_t v)   /* (its i-th heard, as a turn on the P row brings it; SAME: what plays goes on) */
{
    if (i == 2u) {                       /* (by hand: it ends a BRK CHAIN; playing, in at the bar's end, as on BRK SEQ's page) */
        if (pl_free)
            return;
        pl_next = PL_SAME;
        if (v == PL_SAME || v == pl_in())
            return;
        bch_run = bch_pend = -1;
        if (playing_now())
            pl_next = (uint8_t)v;
        else
            pl_set(v);
    } else if (i) {                      /* (asked once the knob rests, as ALGORITHM's: break_poll; stopped, at once) */
        brk_pick = (int16_t)(v && v <= n_breaks ? (int32_t)v - 1 : -1);
        brk_pick_t = plat_ms();
    } else if (v && v - 1u != set.kslot)
        kick_mem_go(v - 1u);
}
static void scene_put(uint32_t p, const uint8_t *s)   /* (the pattern in hand's: what changes is heard, a kick taken by hand since stays) */
{
    uint8_t o[3];
    uint32_t i;
    scene_get(p, o);
    kfxm.sck[p] = s[0];
    kfxm.scb[p] = s[1];
    pl_own_put(p, s[2]);
    for (i = 0; p == pat_cur() && i < 3u; i++)
        if (s[i] != o[i])
            scene_in(i, s[i]);
}
/* a pattern whole, out of its places and back (24 Dec 2026): its steps, its kick notes (pats.kn), its steps' settings, its drums' bars 3 and 4, its scene;
 * k its slot in the group in hand. Given back to the pattern in hand, it is heard, and its scene as scene_put says */
typedef struct {
    pat_t p;
    uint16_t dx[6];
    uint8_t kn[13], sc[3], b[STEPB_N];
} pat_whole_t;
static void pat_take(pat_whole_t *a, uint32_t k)
{
    a->p = pats.p[k];
    memcpy(a->kn, pats.kn[k], sizeof a->kn);
    memcpy(a->b, steps.b[k], sizeof a->b);
    memcpy(a->dx, dx.b[set.pgrp % NGRP][k], sizeof a->dx);
    scene_get(set.pgrp % NGRP * NPAT + k, a->sc);
}
static void pat_give(const pat_whole_t *a, uint32_t k)
{
    pats.p[k] = a->p;
    memcpy(pats.kn[k], a->kn, sizeof a->kn);
    memcpy(steps.b[k], a->b, sizeof a->b);
    memcpy(dx.b[set.pgrp % NGRP][k], a->dx, sizeof a->dx);
    if (k == set.pattern % NPAT)
        pat_apply();
    scene_put(set.pgrp % NGRP * NPAT + k, a->sc);
    set_dirty = 1u;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
/* undo: a copy of the pattern taken before a change that wipes (SEL + ARP, SEL + REC, the drum lanes' FILL, CLEAR /
 * 4X4, COPY); a burst of the same change within 1.5 s is one. SEL + SAVE swaps it back in, and again swaps it out (redo) */
static pat_whole_t undo_pat;
static uint8_t undo_idx = 0xFFu, undo_what, undo_re;   /* (undo_re: taken back already, SEL + SAVE puts it in again: bit 0 a pattern's, 1 KICK KEYS') */
static uint32_t undo_t;
static void undo_say(uint32_t bit, const char *n)   /* (24 Dec 2026: the second press said UNDO as the first) */
{
    app_say(undo_re & bit ? "REDO" : "UNDO", n);
    undo_re ^= (uint8_t)bit;
}
static void undo_mark(uint32_t what)     /* what: which change (UNDO_*), a burst of the same one is one */
{
    uint32_t now = plat_ms();
    if (undo_idx != set.pattern % NPAT || what != undo_what || now - undo_t > 1500u) {
        undo_what = (uint8_t)what;
        undo_idx = (uint8_t)(set.pattern % NPAT);
        pat_take(&undo_pat, undo_idx);
        undo_re &= 2u;
    }
    undo_t = now;
}
static void undo_pattern(void)
{
    pat_whole_t t = undo_pat;
    char n[6] = "P";
    if (undo_idx >= NPAT) {
        app_say("UNDO", "NOTHING YET");
        return;
    }
    pat_take(&undo_pat, undo_idx);
    pat_give(&t, undo_idx);
    undo_t = 0u;                         /* (the next change takes a fresh copy) */
    int_text((int32_t)(set.pgrp % NGRP * NPAT + undo_idx) + 1, n + 1);
    undo_say(1u, n);
}
static void kk_undo(void);
static void undo_swap(void)              /* SEL + SAVE: what the page shows, a pattern; KICK KEYS: its own (24 Dec 2026) */
{
    if (ui.page == PG_SEQ && ui.seqv == SV_KK)
        kk_undo();
    else
        undo_pattern();
}
/* LOAF BREAKER: SEL + SEQ copies the pattern playing; SEL + SEQ on another pattern pastes it there (all of it: the
 * break's steps, every drum and its length), once (SEL + SAVE takes it back) */
static pat_whole_t clip_pat;
static int8_t clip_from = -1;            /* the pattern copied, -1 none */
static void pat_copy_paste(void)
{
    char t[16] = "P", u[4];
    uint32_t cur = set.pattern % NPAT, all = pat_cur();   /* (its slot in the group; its number in all 64) */
    if (clip_from < 0 || (uint32_t)clip_from == all) {
        pat_take(&clip_pat, cur);
        clip_from = (int8_t)all;
        int_text((int32_t)all + 1, t + 1);
        app_say("COPIED", t);
        return;
    }
    undo_mark(UNDO_PASTE);
    pat_give(&clip_pat, cur);
    int_text(clip_from + 1, t + 1);
    int_text((int32_t)all + 1, u);
    text_cat(t, " > P");
    text_cat(t, u);
    clip_from = -1;
    app_say("PASTED", t);
}
static uint32_t pat_len(void)            /* the steps the engine plays of a pattern: the break's (2 bars: 32) */
{
    const brk_break_t *b = brk_get_break();
    uint32_t n = (b ? b->bars : 2u) * BRK_STEPS_PER_BAR;
    return n < PAT_STEPS ? n : PAT_STEPS;
}
/* A BAR WRITTEN GOES ON (24 Dec 2026, SPEC 2.3): sl's bar, then those after it for as long as they are what this one was: four on the floor on bar 1
 * is four on the floor, not every other bar; bar 3 alone: write 3, then 4. On PATTERN alone, where one bar is in sight: an instrument's tab shows its bars
 * one under the other, each written by itself (26 Dec 2026, FLEXOR: "quand je mets 4 steps sur un étage, ça me met 4 steps sur l'étage juste en
 * dessous aussi"), but for the tutorial's A KICK ON EACH BEAT, all of them. The page's own hand alone (HITS, BEAT, a step pressed, SEL + REC):
 * never sl_set, which the Studio, the live record and a whole pattern's clear use. put_bars: those written, framed on the map for PUT_MS.
 * While it plays the bar in sight is the one playing, no choice of the hand's: a row with nothing in it is written in every bar, and goes on so while
 * its bars are alike and the hand goes on, PUT_ALL_MS (25 Dec 2026: a new FM-1 has no pattern written, the first one is written while it plays) */
#define PUT_MS 700u
#define PUT_ALL_MS 8000u
static uint8_t put_bars;
static uint8_t put_all;                  /* (1 + the row, that one's; 0 none) */
static uint32_t put_t;
static uint32_t tut_beat(void)           /* (the tutorial is at its step of K1: words.c TUT) */
{
    uint32_t s = set.tut - 0x80u;
    return s < TUT_N && TUT[s].wheel == EN_K1;
}
static void sl_put_on(uint32_t sl, uint32_t m)
{
    pat_t *p = pat_now();
    uint32_t d = sl_drum(sl), b = SL_BAR[sl % NSEQL], n = drum_bars(p, d), o = drum_bar(p, d, b);
    uint32_t i, any = 0u, same = 1u, all = sv_one() && tut_beat();
    put_bars = 0u;
    for (i = 0; i < n; i++) {
        any |= drum_bar(p, d, i);
        same &= drum_bar(p, d, i) == o;
    }
    if (!playing_now() || sv_one() || !same || (any && (put_all != 1u + d || plat_ms() - put_t >= PUT_ALL_MS)))
        put_all = 0u;
    else
        put_all = (uint8_t)(1u + d), b = 0u;
    if (all)
        b = 0u;
    do {
        drum_bar_set(p, d, b, m);
        put_bars |= (uint8_t)(1u << b);
    } while (++b < n && (all || (!sv_one() && drum_bar(p, d, b) == o)));
    put_t = plat_ms();
    pat_lanes_out();
    set_dirty = 1u;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void step_say_n(const char *what, uint32_t n, const char *v)   /* ("ROLL 7", "X2": step n's) */
{
    char t[16];
    t[0] = 0;
    text_cat(t, what);
    text_cat(t, " ");
    int_text((int32_t)n, t + text_n(t));
    app_say(t, v);
}
static void lane_say(uint32_t sl, uint32_t i)   /* ("KICK 5", "OFF 5") */
{
    say_int(sl_get(pat_now(), sl) >> i & 1u ? DRUM_NAME[sl_drum(sl)] : "OFF", (int32_t)i + 1 + 16 * (int32_t)SL_BAR[sl % NSEQL], "");
}
static void lane_toggle(uint32_t sl, uint32_t i)   /* sl: SL_KICK.. (the Studio's: that step alone) */
{
    sl_set(pat_now(), sl, sl_get(pat_now(), sl) ^ 1u << i);
    pat_lanes_out();
    lane_say(sl, i);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    set_dirty = 1u;
}
/* REC: the step a key or a note lands on (the one playing, or the next past its middle) */
static uint32_t rec_at(uint32_t len, int bar)
{
    brk_status_t st;
    int32_t k;
    brk_status(&st);
    k = bar ? st.bar16 : st.step;
    if (k < 0)
        k = 0;
    return ((uint32_t)k + (st.phase > 0.5f ? 1u : 0u)) % len;
}
static int playing_now(void)
{
    brk_status_t st;
    brk_status(&st);
    return st.playing;
}
static void rec_at_text(char *t)         /* ("7 / 32", after what t says: the step REC writes next) */
{
    uint32_t n = pat_len();
    int_text((int32_t)(rec_step % n) + 1, t + text_n(t));
    text_cat(t, " / ");
    int_text((int32_t)n, t + text_n(t));
}
static void rec_say(const char *what)
{
    char t[12] = "";
    rec_at_text(t);
    app_say(what, t);
    ui.redraw |= RG_BLOCKS;
}
static void rec_slice(uint32_t s)
{
    int live = playing_now();
    uint32_t n = pat_len(), k = live ? rec_at(n, 0) : rec_step % n;   /* (stopped: the step shown, then the next) */
    pat_now()->st[k][0] = (uint8_t)(s + 2u);
    pat_step_out(k);
    set_dirty = 1u;
    if (!live) {
        rec_step = (uint8_t)((k + 1u) % n);
        rec_say("REC STEP");
    }
}
/* LOAF BREAKER: REC stopped, step by step: OCT+ on to the next (the step left as it is), OCT- a step back */
static void rec_move(int32_t d)
{
    uint32_t n = pat_len();
    rec_step = (uint8_t)((rec_step % n + (d > 0 ? 1u : n - 1u)) % n);
    rec_say(d > 0 ? "NEXT STEP" : "STEP BACK");
}
/* STEP BY STEP (29 Nov 2026, FLEXOR: "à la fin du séquenceur une fonction pour jouer, quand le break est sur pause, une séquence
 * de break avec les touches blanches en mode step by step avec la dernière touche noire qui devient une fonction REST
 * uniquement dans ce mode"): SEQ's tab STEP then; since 24 Dec 2026 (SPEC 2.3) PATTERN's BRK rows with REC on, stopped. A white key plays its slice
 * and writes it on the step rec_step, then on to the next; the last black key (11) a REST: the step off (no slice starts there), on to
 * the next. OCT+ on without writing, OCT- back; ALGORITHM the other row. K1-K4 the step's, the one a white key still held wrote, else the next:
 * K3 its ROLL (29 Nov 2026, FLEXOR: "un roll 3/16 assigné à un step": the slice again every 1/4 .. 1/64, through the RESTs after it, app.c
 * sroll_*, brk.c sr_*). The row shown is that step's (brk_at) */
static const char *const SROLL_NAME[BRK_SROLL_N] = {"OFF", "1/4", "3/16", "1/8", "3/32", "1/8T", "1/16", "1/16T",
                                                     "1/32", "1/64"};
static int8_t step_hk = -1;              /* (the white key that wrote last, while held: its step) */
static uint8_t step_hs;
static int step_row(void)                /* (where it can be: one of those rows in hand, stopped) */
{
    return ui.page == PG_SEQ && sv_rows() && ui.seq_lane < SL_KICK && !playing_now();
}
static int step_entry(void) { return ui.rec && step_row(); }
#define UNDO_STEP 12u
static void step_say(const char *what)
{
    char t[40] = "STEP ";
    uint32_t r = sroll_of(set.pattern, rec_step % pat_len());
    rec_at_text(t);
    if (r) {                             /* (on a step with a ROLL: its rate) */
        text_cat(t, "  ROLL ");
        text_cat(t, SROLL_NAME[r]);
    }
    app_say(what, t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static uint32_t step_tgt(void)           /* (the step K1-K4 edit: a held key's, else the outlined one) */
{
    if (step_hk >= 0 && ui.keys >> WK[step_hk] & 1u)
        return step_hs;
    step_hk = -1;
    return rec_step % pat_len();
}
static uint32_t brk_at(void)             /* the break's step in hand on PATTERN's BRK rows: the one picked; written step by step, step_tgt's, its row */
{
    if (step_entry()) {
        ui.seq_step = (uint8_t)step_tgt();
        ui.seq_lane = (uint8_t)(ui.seq_step / 16u);
    } else
        ui.seq_step = (uint8_t)(ui.seq_lane % 2u * 16u + ui.seq_step % 16u);
    return ui.seq_step;
}
static void step_write(uint32_t v, int key)   /* (v: st[k][0], 0 a REST, 2 + a slice; key the white key, -1 none) */
{
    uint32_t n = pat_len(), k = rec_step % n;
    uint8_t *b = pat_now()->st[k];
    char t[16];                          /* (3 Dec 2026, FLEXOR: "la touche 10 fait planter la machine dans l'onglet
                                          * STEP": t[8] took "SLICE 9" and its end, "SLICE 10" ran past it on the stack) */
    undo_mark(UNDO_STEP);
    step_hk = (int8_t)key;
    step_hs = (uint8_t)k;
    b[0] = (uint8_t)v;                   /* (a new hit, as it was heard: no PITCH, ROLL, REVERSE of the step before it) */
    b[1] = 0u;
    b[2] &= 0xF8u;
    sroll_set(set.pattern, k, 0u);
    pat_step_out(k);
    set_dirty = 1u;
    rec_step = (uint8_t)((k + 1u) % n);
    t[0] = 0;
    if (v >= 2u) {
        text_cat(t, "SLICE ");
        int_text((int32_t)v - 1, t + 6);
    }
    step_say(v >= 2u ? t : "REST");
}
/* a break's step's ROLL (24 Dec 2026, PATTERN's K3 on its BRK rows): OFF, 1/4 .. 1/64. A step saved with HITS X2-X4 (st[k][2] bits 1-2, the grid's K3
 * until then) still plays them: they are left of OFF until turned */
static void step_roll(uint32_t k, int32_t d)
{
    uint8_t *b = pat_now()->st[k];
    uint32_t r = sroll_of(set.pattern, k);
    if (!r && b[2] & 6u && d < 0)
        return;
    r = !r && b[2] & 6u ? 0u : (uint32_t)clamp((int32_t)r + (d > 0 ? 1 : -1), 0, (int32_t)BRK_SROLL_N - 1);
    b[2] = (uint8_t)(b[2] & ~6u);
    sroll_set(set.pattern, k, r);
    pat_step_out(k);
    set_dirty = 1u;
    step_say_n("ROLL", k + 1u, SROLL_NAME[r]);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void step_turn(int i, int32_t d)  /* (the Studio's: the ROLL alone) */
{
    (void)i;
    step_roll(step_tgt(), d);
}
static void midi_slice(int s, int on)    /* a note 48..63: as the white key, recorded with REC */
{
    if (on && ui.rec)
        rec_slice((uint32_t)s);
    brk_key(s, on);
}
static void midi_drum(uint32_t d)        /* a drum note (DR_*): the hit now, and with REC into its lane */
{
    if (d == DR_KICK) {
#if LB_AG
        lu_all_stop();                   /* (23 Dec 2026: LEVEL hearing the kicks in silence: the player's back first) */
#endif
        kick_hit();
    } else if (LB_CUT_DRUMS)                  /* (the CUSTOM: no drums) */
        return;
    else
        perc_hit(d - 1u);
    if (ui.rec && playing_now()) {
        brk_status_t st;
        uint32_t k, b;
        brk_status(&st);                 /* (into its bar playing, the nearest of the tempo's 16ths: 16 Dec 2026, the
                                          * break's step's phase put every hit on an even 16th in HALF, and a quarter
                                          * of a 16th early or late in DOUBLE) */
        k = ((uint32_t)(st.bar64 < 0 ? 0 : st.bar64) + (st.phase16 > 0.5f ? 1u : 0u)) % 64u;
        b = (k >> 4) % drum_bars(pat_now(), d);
        drum_bar_set(pat_now(), d, b, drum_bar(pat_now(), d, b) | 1u << (k & 15u));
        pat_lanes_out();
        set_dirty = 1u;
    }
}
static void midi_ohat(void)             /* (0.9.97: MIDI 46, the hat open: the hit now, and with REC into its lane, OH) */
{
    if (LB_CUT_DRUMS)
        return;
    perc_hit(PV_STAB);
    if (ui.rec && playing_now()) {
        brk_status_t st;
        uint32_t k, b;
        brk_status(&st);
        k = ((uint32_t)(st.bar64 < 0 ? 0 : st.bar64) + (st.phase16 > 0.5f ? 1u : 0u)) % 64u;
        b = (k >> 4) % drum_bars(pat_now(), DR_HAT);
        drum_bar_set(pat_now(), DR_HAT, b, drum_bar(pat_now(), DR_HAT, b) | 1u << (k & 15u));
        hat_open_set(set.pattern, b * 16u + (k & 15u), 1);
        pat_lanes_out();
        set_dirty = 1u;
    }
}
/* K1-K4 on a drum's row: HITS n spread evenly (Euclidean, from the downbeat; FILL until 24 Dec 2026), ROTATE its steps (seq_rotate), BEAT CLEAR (left) or
 * the drum's own (right), LENGTH 16, 32 or 64 steps. The Studio's K2 is what the drum plays (lane_sound_turn) */
static void kick_mem_turn(int32_t d);    /* (kick.c, perc.c: further on) */
static void perc_mem_turn(uint32_t v, int32_t d);
static void lane_sound_turn(int32_t d)   /* LOAF BREAKER: what a drum lane plays (the Studio's; EDIT's, and the P row's KICK) */
{
    uint32_t dr = sl_drum(ui.seq_lane);
    if (dr == DR_KICK)
        kick_mem_turn(d);
    else
        perc_mem_turn(dr - 1u, d);
}
/* K3 right: the lane's own classic, the kick four on the floor, the snare and the clap on 5 and 13, the hat off the beat */
static const uint16_t LANE_BEAT[4] = {0x1111u, 0x1010u, 0x4444u, 0x1010u};
static const char *const LANE_BEAT_NAME[4] = {"4X4", "5+13", "OFFBEAT", "5+13"};
static const char *const LANE_NAME[4] = {"HITS", "ROTATE", "BEAT", "LENGTH"};
static const char *const HELD_NAME[2][4] = {{"NOTE", "ROLL", "CHANCE", "NUDGE"}, {"HAT", "ROLL", "CHANCE", "NUDGE"}};
static uint16_t note_keys;               /* (PATTERN: the steps held, a bit each; ui.note_key the last one pressed, + 1) */
static uint16_t note_at;                 /* (their pattern << 8 | their row) */
/* A STEP HELD (24 Dec 2026, SPEC 2.3: several, one turn): its own settings, every step of `on` (a bit each, the row's bar) at once. The value moves from step
 * `at`'s, the last one pressed, and all take it. i: 0 the kick's NOTE (-8 .. +7 semitones), the hat closed or open (0.9.97), 1 ROLL (OFF, X2-X4), 2 CHANCE,
 * 3 NUDGE (later alone). An empty one comes on with it (8 Dec 2026, FLEXOR: "poser une note, ça compte comme si j'avais posé une step ... sinon on
 * a l'impression qu'on change rien") */
static void step_knob(uint32_t on, uint32_t at, int i, int32_t d)
{
    static const uint8_t SH[4] = {0u, 0u, 2u, 5u}, TOP[4] = {0u, 3u, 5u, 7u};
    uint32_t sl = ui.seq_lane, dr = sl_drum(sl), b = SL_BAR[sl % NSEQL] * 16u, s, m = sl_get(pat_now(), sl),
             bits = (i == 1 ? 3u : 7u) << SH[i & 3];
    int32_t v;
    char t[16];
    if (!i && dr != DR_KICK && dr != DR_HAT)
        return;                          /* (the snare, the clap: no note) */
    v = i ? clamp((int32_t)((*stepb(set.pattern, dr, b + at) & bits) >> SH[i & 3]) + (d > 0 ? 1 : -1), 0, TOP[i & 3])
        : dr == DR_KICK ? kick_note(pat_now(), b + at) + (d > 0 ? 1 : -1) : d > 0;
    for (s = 0; s < 16u; s++)
        if (on >> s & 1u) {
            uint8_t *x = stepb(set.pattern, dr, b + s);
            if (i)
                *x = (uint8_t)((*x & ~bits) | (uint32_t)v << SH[i & 3]);
            else if (dr == DR_KICK)
                kick_note_set(pat_now(), b + s, v);
            else
                hat_open_set(set.pattern, b + s, v);
        }
    if ((m | on) != m) {
        sl_set(pat_now(), sl, m | on);
        pat_lanes_out();
    }
    ui.note_turned = 1u;
    set_dirty = 1u;
    seq_value(i, t);
    step_say_n(HELD_NAME[dr == DR_HAT][i & 3], b + at + 1u, t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void lane_knob(int i, int32_t d)
{
    uint32_t sl = ui.seq_lane, dr = sl_drum(sl), m = sl_get(pat_now(), sl), n = 0u, k;
    char t[16];
    if (ui.note_key) {
        step_knob(1u << (ui.note_key - 1u), ui.note_key - 1u, i, d);
        return;
    }
    if (i == 1) {
        lane_sound_turn(d);
        ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
        return;
    }
    if (i == 3) {                        /* LENGTH: 16, 32 or 64 steps, right longer (the kick's bits say 16 and 32, the others' 32 and 64) */
        uint8_t *len = &PAT_LEN(pat_now());
        uint32_t at = (uint32_t)clamp((int32_t)(drum_bars(pat_now(), dr) / 2u) + (d > 0 ? 1 : -1), 0, 2);
        if (dr == DR_KICK)
            *len = (uint8_t)((*len & ~(PAT_KICK16 | PAT_KICK32)) | (at == 0u ? PAT_KICK16 : at == 1u ? PAT_KICK32 : 0u));
        else
            *len = (uint8_t)((*len & ~(LEN_BIT[dr] | LEN64[dr])) | (at == 1u ? LEN_BIT[dr] : at == 2u ? LEN64[dr] : 0u));
        pat_lanes_out();
        seq_lane_fix();
        set_dirty = 1u;
        ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
    } else {
        undo_mark(UNDO_LANE + (uint32_t)i);
        if (i == 0) {
            for (k = m; k; k >>= 1)
                n += k & 1u;
            n = (uint32_t)clamp((int32_t)n + (d > 0 ? 1 : -1), 0, 16);
            for (m = 0u, k = 0u; k < 16u; k++)
                if (k * n % 16u < n)
                    m |= 1u << k;
        } else                           /* (LOAF BREAKER: no more 8X8, 16X16, 2-STEP, HALF-TIME after it) */
            m = d > 0 ? LANE_BEAT[dr & 3u] : 0u;
        sl_put_on(sl, m);
    }
    seq_value(i, t);
    app_say(LANE_NAME[i & 3], t);
}
/* a drum's whole row, every bar it plays, a step later or earlier, round, its steps' own settings with it: K2 */
static uint32_t lane_len(const pat_t *p, uint32_t sl)   /* the lane's steps: the break 32, a drum its bars' */
{
    return sl < SL_KICK ? PAT_STEPS : 16u * sl_bars(p, sl);
}
static void seq_rotate(int32_t d)
{
    pat_t *p = pat_now();
    uint32_t sl = ui.seq_lane % NSEQL, n = lane_len(p, sl), dr = sl_drum(sl), s, k;
    uint8_t on[64], sb[64];
    int8_t nt[64];
    if (sl < SL_KICK)                    /* (the break's 32 steps: their fourth byte is the drums' lengths and bars, never to be moved) */
        return;
    undo_mark(UNDO_LANE + 1u);
    for (s = 0; s < n; s++) {            /* (the lane as it is) */
        on[s] = (uint8_t)(drum_bar(p, dr, s >> 4) >> (s & 15u) & 1u);
        sb[s] = *stepb(set.pattern, dr, s);
        nt[s] = (int8_t)(dr == DR_KICK ? kick_note(p, s) : dr == DR_HAT ? hat_open(set.pattern, s) : 0);   /* (0.9.97:
                                          * the hat's OPEN marks with their steps) */
    }
    for (s = 0; s < n; s++) {            /* (each step takes the one before it, or after it) */
        uint32_t f = (s + (d > 0 ? n - 1u : 1u)) % n;
        *stepb(set.pattern, dr, s) = sb[f];
        if (dr == DR_KICK)
            kick_note_set(p, s, nt[f]);
        else if (dr == DR_HAT)
            hat_open_set(set.pattern, s, nt[f] != 0);
    }
    for (k = 0; k < n / 16u; k++) {
        uint32_t m = 0u;
        for (s = 0; s < 16u; s++)
            m |= (uint32_t)on[(k * 16u + s + (d > 0 ? n - 1u : 1u)) % n] << s;
        drum_bar_set(p, dr, k, m);
    }
    pat_lanes_out();
    set_dirty = 1u;
    app_say("ROTATE", d > 0 ? "A STEP LATER" : "A STEP EARLIER");
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void seq_follow(const brk_status_t *st)   /* (each frame) FOLLOW: SEQ playing, a lane of 32 or 64 steps: its keys, its row show the bar
                                          * that plays (once ALGORITHM or SEQ has picked one: not, until stopped) */
{
    const pat_t *p = pat_now();
    uint32_t sl = ui.seq_lane % NSEQL, n = lane_len(p, sl) / 16u, bar, want;
    if (ui.page != PG_SEQ || !st->playing || ui.seq_manual || sv_one() || ui.note_key || SEQ_BRK || bk_seq() & 1u)
        return;
    bar = sl < SL_KICK ? (st->step >= 16 ? 1u : 0u) : st->bar64 >= 0 ? (uint32_t)(st->bar64 >> 4) % n : 0u;
    want = sl - SL_BAR[sl] + bar;
    if (n > 1u && want != sl && want < NSEQL && (want >= SL_KICK ? 1 : lane_ok(want))) {   /* (0.234: not onto a break row hidden) */
        ui.seq_lane = (uint8_t)want;
        ui.redraw |= RG_BLOCKS | RG_FOOT;
    }
}
/* SEL + ARP on PATTERN (24 Dec 2026, SPEC 2.3; SEQ held + a white key 1-4 before): the bar in hand copied, its steps' settings and notes with it; on another
 * one, of any pattern, pasted: a drum's onto a drum's, the break's onto the break's, a kick's onto a key of KICK KEYS too (kq_copy). A copy of the
 * bar itself, so its pattern may have changed or left since; emptied by its paste, and by a bank's copy: what was copied last is what is pasted */
static struct {
    uint8_t on, sl, pat;                 /* 1 a drum's, 2 the break's; its row, its pattern */
    uint16_t m;                          /* a drum's steps */
    uint8_t b[16][4];                    /* a step: a drum's, its setting, its note + 8 or its open hat; the break's, its three bytes, its ROLL */
} clip_bar;
static int8_t clip_bank = -1;            /* (KICK KEYS: the bank copied, -1 none) */
static void bar_copy_paste(void)
{
    pat_t *p = pat_now();
    uint32_t sl = ui.seq_lane % NSEQL, dr = sl_drum(sl), at = SL_BAR[sl] * 16u, s, k, kind = sl < SL_KICK ? 2u : 1u;
    uint32_t paste = clip_bar.on == kind && (clip_bar.sl != sl || clip_bar.pat != pat_cur()), from = sl_drum(clip_bar.sl);
    if (paste)
        undo_mark(UNDO_LANE + 4u);
    for (s = 0; s < 16u; s++) {
        uint8_t *c = clip_bar.b[s], *b = kind == 2u ? p->st[at + s] : stepb(set.pattern, dr, at + s);
        if (!paste) {
            for (k = 0; k < (kind == 2u ? 3u : 1u); k++)
                c[k] = b[k];
            if (kind == 2u)
                c[3] = (uint8_t)sroll_of(set.pattern, at + s);
            else
                c[1] = (uint8_t)(dr == DR_KICK ? kick_note(p, at + s) + 8 : hat_open(set.pattern, at + s));
            continue;
        }
        for (k = 0; k < (kind == 2u ? 3u : 1u); k++)
            b[k] = c[k];
        if (kind == 2u) {
            sroll_set(set.pattern, at + s, c[3]);
            pat_step_out(at + s);
        } else if (dr == DR_KICK)        /* (a bar with no notes: none) */
            kick_note_set(p, at + s, from == DR_KICK ? (int32_t)c[1] - 8 : 0);
        else if (dr == DR_HAT)
            hat_open_set(set.pattern, at + s, from == DR_HAT && c[1]);
    }
    if (paste) {
        if (kind == 1u) {
            sl_set(p, sl, clip_bar.m);
            pat_lanes_out();
        }
        clip_bar.on = 0u;
        set_dirty = 1u;
    } else {
        clip_bar.on = (uint8_t)kind;
        clip_bar.sl = (uint8_t)sl;
        clip_bar.pat = (uint8_t)pat_cur();
        clip_bar.m = (uint16_t)(kind == 1u ? sl_get(p, sl) : 0u);
        clip_bank = -1;
    }
    app_say(paste ? "PASTED" : "COPIED", SEQ_LANE_NAME[sl]);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void seq_key(uint32_t i)          /* a white key on SEQ: the step to edit, or a drum step on and off */
{
    char t[8];
    seq_lane_fix();
    ui.seq_manual = 1u;                  /* (19 Dec 2026, FLEXOR: "la ligne que j'édite ... se déplace avec la track
                                          * qui joue ... rester sur une seule ligne"): a step edited, the line stays
                                          * where it is, no longer the bar playing, until stopped (as ALGORITHM) */
    if (ui.seq_lane >= SL_KICK) {
        sl_put_on(ui.seq_lane, sl_get(pat_now(), ui.seq_lane) ^ 1u << i);
        lane_say(ui.seq_lane, i);
        return;
    }
    rec_step = ui.seq_step = (uint8_t)(ui.seq_lane * 16u + i);   /* (REC on, playing: where the writing goes on once stopped) */
    seq_value(0, t);
    say_int("STEP", (int32_t)ui.seq_step + 1, "");
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void seq_clear(void)              /* SEL + REC: the row in hand: a drum's bar, going on (sl_put_on), or the break's 16 steps, the loop again */
{
    pat_t *p = pat_now();
    uint32_t k, at = ui.seq_lane * 16u;
    char t[12] = "";
    text_cat(t, SEQ_LANE_NAME[ui.seq_lane]);
    undo_mark(UNDO_CLEAR);
    if (ui.seq_lane >= SL_KICK) {
        sl_put_on(ui.seq_lane, 0u);
        for (k = 0u; t[k] != '-'; k++)   /* (24 Dec 2026: every bar it emptied, KICK 1-64: KICK 1-16 was said) */
            ;
        for (at = 4u; !(put_bars >> (at - 1u)); at--)
            ;
        int_text((int32_t)at * 16, t + k + 1);
    } else
        for (k = at; k < at + 16u; k++) {
            p->st[k][0] = 1u;
            p->st[k][1] = 0u;
            p->st[k][2] &= 0xF8u;        /* (bits 3-7: the MELODY's, 0.200-0.208) */
            sroll_set(set.pattern, k, 0u);
        }
    pat_apply();
    set_dirty = 1u;
    app_say("CLEARED", t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
/* a note's name: "C3", "F#4" (0: C3; kick.c's KICK LAB NOTE) */
static void note_name(int32_t n, char *t)   /* "C3", "F#4" (0: C3) */
{
    static const char *const NN[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    int32_t o = (n + 120) / 12 - 10;
    t[0] = 0;
    text_cat(t, NN[(n + 120) % 12]);
    int_text(3 + o, t + text_n(t));
}
static void kk_value(int i, char *t);
static void kk_turn(int i, int32_t d);
/* THE P ROW, what the pattern brings with it (24 Dec 2026, SPEC 2.3; a tab, SCENE, before): K1 KICK, K2 BREAK, K3 BRK SEQ, SAME or its own, K4 SWING, one for
 * every pattern. SAME is the knobs' left end; BREAK in the player's order, BRK SEQ in its own wheel's, THE BREAK first */
static const char *const SCENE_NAME[4] = {"KICK", "BREAK", "BRK SEQ", "SWING"};
static uint32_t scene_place(uint32_t i, uint32_t v, uint8_t *o, uint32_t *n)   /* scene byte v's place on its knob, 0 SAME; *n the last, o the breaks' order */
{
    uint32_t k;
    if (i == 2u) {
        *n = 1u + PL_WHEEL;
        return v == PL_SAME ? 0u : 1u + pl_place(v);
    }
    if (!i) {
        *n = KICK_MEMS;
        return v;
    }
    *n = bord_list(o);
    for (k = *n; k && o[k - 1u] + 1u != v; k--)
        ;
    return k;
}
static void scene_value(int i, char *t)
{
    uint8_t s[3];
    uint32_t v;
    scene_get(pat_cur(), s);
    v = i == 3 ? 0u : s[i];
    t[0] = 0;
    if (i == 3) {
        int_text(set.swing, t);
        text_cat(t, "% ALL");
    } else if (i == 2 ? v == PL_SAME : !v || (i && v > n_breaks))
        text_cat(t, "SAME");
    else if (i == 2)
        pl_name(v, t);
    else if (i)
        text_cat(t, break_name(v - 1u));
    else {
        text_cat(t, "KICK ");
        int_text((int32_t)v, t + 5);
    }
}
static void scene_turn(int i, int32_t d)
{
    uint8_t s[3], o[BORD_N];
    uint32_t n, at;
    char t[16];
    if (i == 3) {
        set.swing = (uint8_t)clamp((int32_t)set.swing + d, 50, 75);
        changed();
    } else {
        scene_get(pat_cur(), s);
        at = scene_place((uint32_t)i, s[i], o, &n);
        at = (uint32_t)clamp((int32_t)at + (d > 0 ? 1 : -1), 0, (int32_t)n);
        s[i] = (uint8_t)(i == 2 ? (at ? pl_at(at - 1u) : PL_SAME) : i && at ? o[at - 1u] + 1u : at);
        if (i == 2)
            pl_own_put(pat_cur(), s[2]);
        else
            *(i ? &kfxm.scb[pat_cur()] : &kfxm.sck[pat_cur()]) = s[i];
        scene_in((uint32_t)i, s[i]);
    }
    set_dirty = 1u;
    scene_value(i, t);
    app_say(SCENE_NAME[i & 3], t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void seq_value(int i, char *t)    /* the card of the row in hand: P, a break's step, a drum's bar, a step held; KICK KEYS */
{
    static const char *const C[6] = {"ALWAYS", "75%", "50%", "25%", "1:2", "2:2"};
    uint32_t sl = ui.seq_lane, dr = sl_drum(sl), v, n = 0u;
    int32_t sg = 0;                      /* (1: a signed number of semitones, w) */
    int32_t w = 0;
    t[0] = 0;
    if (ui.seqv == SV_KK) {
        kk_value(i, t);
        return;
    }
    if (ui.seqv == SV_SCENE) {
        scene_value(i, t);
        return;
    }
    if (sl < SL_KICK) {
        const uint8_t *b = pat_now()->st[ui.seq_step % PAT_STEPS];
        v = sroll_of(set.pattern, ui.seq_step);
        if (i == 0) {
            if (b[0] < 2u)
                text_cat(t, b[0] ? "LOOP" : "REST");
            else
                int_text(b[0] - 1, t);
        } else if (i == 1)
            w = (int8_t)b[1], sg = 1;
        else if (i == 2) {
            text_cat(t, !v && b[2] & 6u ? "X" : SROLL_NAME[v]);
            if (!v && b[2] & 6u)
                int_text((b[2] >> 1 & 3) + 1, t + 1);
        } else
            text_cat(t, b[2] & 1u ? "ON" : "OFF");
    } else if (ui.note_key) {            /* a step held */
        uint32_t ks = SL_BAR[sl % NSEQL] * 16u + ui.note_key - 1u, sb = *stepb(set.pattern, dr, ks);
        if (i == 0 && dr == DR_HAT)
            text_cat(t, hat_open(set.pattern, ks) ? "OPEN" : "CLOSED");
        else if (i == 0)
            w = kick_note(pat_now(), ks), sg = 1;
        else if (i == 1) {
            text_cat(t, sb & 3u ? "X" : "OFF");
            if (sb & 3u)
                int_text((int32_t)(sb & 3u) + 1, t + 1);
        } else if (i == 2)
            text_cat(t, C[(sb >> 2 & 7u) >= 6u ? 0u : sb >> 2 & 7u]);   /* (0.244: FILL's two, ALWAYS now) */
        else if (!(sb >> 5))
            text_cat(t, "ON TIME");
        else {
            text_cat(t, "+");
            int_text((int32_t)(sb >> 5), t + 1);
            text_cat(t, "/16");
        }
    } else {                             /* a drum's bar */
        uint32_t m = sl_get(pat_now(), sl);
        for (v = m; v; v >>= 1)
            n += v & 1u;
        if (i == 0)
            int_text((int32_t)n, t);
        else if (i == 3) {
            int_text((int32_t)(16u * sl_bars(pat_now(), sl)), t);
            text_cat(t, " STEPS");
        } else
            text_cat(t, i == 1 || (m && m != LANE_BEAT[dr & 3u]) ? "< >" : m ? LANE_BEAT_NAME[dr & 3u] : "CLEAR");
    }
    if (sg) {
        if (w > 0)
            text_cat(t, "+");
        int_text(w, t + text_n(t));
        text_cat(t, " ST");
    }
}
static void seq_turn(int i, int32_t d)   /* (a break's step: K1 SLICE, K2 PITCH, K4 REVERSE; the Studio's K3 its HITS, the page's its ROLL) */
{
    uint8_t *b = pat_now()->st[ui.seq_step % PAT_STEPS];
    char t[16];
    if (i == 0)                          /* REST, LOOP (follow the break), slices 1.. */
        b[0] = (uint8_t)clamp((int32_t)b[0] + d, 0, (int32_t)(n_slices() + 1u));
    else if (i == 1)
        b[1] = (uint8_t)(int8_t)clamp((int8_t)b[1] + d, -12, 12);
    else if (i == 2)
        b[2] = (uint8_t)((b[2] & ~6u) | (uint32_t)clamp((int32_t)((b[2] >> 1) & 3u) + (d > 0 ? 1 : -1), 0, 3) << 1);
    else
        b[2] = (uint8_t)((b[2] & ~1u) | (d > 0 ? 1u : 0u));
    pat_step_out(ui.seq_step % PAT_STEPS);
    set_dirty = 1u;
    seq_value(i, t);
    step_say_n("STEP", ui.seq_step + 1u, t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;    /* (the knobs' values too: they show the step) */
}
static const char *grp_name(uint32_t g)  /* LOAF BREAKER: a group of 16 as the screen says it */
{
    static const char *const N[NGRP] = {"P1-16", "P17-32", "P33-48", "P49-64"};
    return N[g % NGRP];
}
static uint16_t pfull[NGRP];             /* (a bit a pattern written: pat_scan, below) */
static uint16_t pat_scan(const pat_t *ps);
static int grp_blocked(uint32_t g)       /* LOAF BREAKER: pattern g (0..63) can't come in now: another group, this
                                          * one's changes not saved, playing (said); 0.9.99: only when another changed
                                          * group is parked already (park in app.c) */
{
    uint32_t grp = g / NPAT % NGRP;
    if (grp == set.pgrp || !grp_changed() || !playing_now() || !park.on || park.g == grp)
        return 0;
    app_say("SAVE OR STOP", grp_name(park.g));
    return 1;
}
static int pat_go(uint32_t g)            /* LOAF BREAKER: pattern g (0..63) the one playing (its group in first: this
                                          * one's changes saved before, stopped); 0 refused */
{
    uint32_t grp = g / NPAT % NGRP;
    pl_leave();
    if (grp != set.pgrp) {
        uint32_t was = set.pgrp % NGRP;
        int chg;
        if (grp_blocked(g))
            return 0;
        pfull[was] = pat_scan(pats.p);   /* (24 Dec 2026: left by a chain or a drop too) */
        chg = grp_changed();
        if (chg && !playing_now() && !grp_save()) {
            app_say("SAVE", "FAILED");
            return 0;
        }
        chg = chg && playing_now();      /* (0.9.99: playing, a changed group is parked, not written) */
        if (chg)
            lu_free_bu();                /* (18 Dec 2026: its place, lb_bu_buf, KICK › MORE › LEVEL's measure's no more) */
        if (park.on && park.g == grp) {  /* (back to the parked group: from RAM, swapped with this one) */
            park_swap();
            set.pgrp = (uint8_t)grp;
            dx_lens();
            grp_sum = grp_hash();
            grp_new = 0u;
            grp_unsaved = 1u;
            park.g = (uint8_t)was;
            park.on = (uint8_t)chg;
        } else {
            if (chg) {
                memcpy(parkd.p, pats.p, sizeof parkd.p);
                memcpy(parkd.kh, pats.kn, KH_SIZE);
                memcpy(parkd.sb, steps.b, sizeof parkd.sb);
                park.g = (uint8_t)was;
                park.on = 1u;
            }
            grp_load(grp);
        }
        undo_idx = 0xFFu;                /* (an undo was the other group's) */
    }
    set.pattern = (uint8_t)(g % NPAT);
    return 1;
}
static uint32_t pat_full16(void)        /* (2 Dec 2026) the pattern playing's whole length in the tempo's 16ths: the
                                          * break's loop (BREAK TIME HALF: twice) or its longest drum lane, 16 .. 64 */
{
    uint32_t l = loop_len16(), d;
    for (d = DR_UI0; d < NDR_UI; d++) {       /* (NDR_UI: the CUSTOM's hidden, silent drum lanes never hold
                                          * the pattern on) */
        uint32_t b = drum_bars(pat_now(), d) * BRK_STEPS_PER_BAR;
        if (b > l)
            l = b;
    }
    return l;
}
/* (8 Dec 2026, FLEXOR: "de 1 jusqu'à 64 ... et après, il y aura les C1, C2 jusqu'à C8. Et après, ça recommencera à 1"):
 * chain c picked on the wheel: its first pattern in at the end of the one playing (stopped: at once), the chain from it;
 * one with nothing in it said EMPTY, kept as the wheel's place */
/* (15 Dec 2026, FLEXOR: "il faut un nombre pair de patterns qui soit 4 ou 8 pour faire une chaîne. Voilà. Nouvelle
 * règle"): a chain of patterns plays with 4 or 8 of its places filled, never another count */
static uint32_t chain_count(uint32_t c)
{
    uint32_t r, n = 0u;
    for (r = 0; r < 8u; r++)
        n += set2.chn[c & 7u][r] != 0u;
    return n;
}
static int chain_ok(uint32_t c) { uint32_t n = chain_count(c); return n == 4u || n == 8u; }
static void chain_pick(uint32_t c)
{
    int32_t r = chain_after(set2.chn, c, 7u), p;
    char t[4];
    chain_name(t, 0, c);
    if (!playing_now() && ch_run < 0)    /* (24 Dec 2026: the pattern turned past in this same frame is seen: chain_poll took it for one come in */
        ch_seen = (int32_t)pat_cur();    /* after the pick and let the wheel's place go, a detent lost between P1 and C8) */
    ch_pend = (int8_t)c;
    ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
    if (r < 0) {
        app_say(t, "EMPTY");
        return;
    }
    if (!chain_ok(c)) {                  /* (kept as the wheel's place, never played: chain_poll asks it again) */
        app_say(t, "4 OR 8 PATTERNS");
        return;
    }
    p = (int32_t)set2.chn[c][r] - 1;
    if (grp_blocked((uint32_t)p))
        return;
    if (playing_now() && p != (int32_t)pat_cur()) {
        pat_next = (int8_t)p;
        pat_next_full = 1u;
        app_say("NEXT CHAIN", t);
        return;
    }
    if (!playing_now()) {
        if (!pat_go((uint32_t)p))
            return;
        pat_apply();
        set_dirty = 1u;
    }
    pat_next = -1;                       /* (25 Dec 2026: its first playing: a pattern turned past on the way to it no longer comes in, and ends it) */
    ch_run = (int8_t)c;                  /* (stopped, or its first already playing: on from it now) */
    if (MS_THEN) {
        ch_rnd = 0u;
        ch_home = (uint8_t)c;
    }
    ch_pos = (int8_t)r;
    ch_pend = -1;
    ch_seen = p;
    app_say("CHAIN", t);
}
/* (24 Dec 2026, evo/design/hands.md) LB_HANDS: PRESETS off SEQ walks what is written: the patterns with something in them, the
 * first empty one, the chains filled (P8 to C1: 2 detents, 57 before); on SEQ all of them. A bit a pattern: the group in RAM
 * looked at as it is turned, the three others read once at power-on (pfull_boot). HOME again and REC + PRESETS: main.c */
#if LB_HANDS
static uint16_t pat_scan(const pat_t *ps)   /* (sb: the same patterns' steps' own bytes, right after them in pfull_boot's) */
{
    const uint8_t *sb = ps == pats.p ? steps.b[0] : (const uint8_t *)(ps + NPAT);
    uint32_t i, j, d, m = 0u, v;
    for (i = 0; i < NPAT; i++, sb += STEPB_N) {
        v = ps[i].kick2;
        for (d = 0; d < sizeof ps[i].lane / sizeof ps[i].lane[0]; d++)
            v |= ps[i].lane[d];
        for (j = 0; j < PAT_STEPS; j++) {   /* (a blank step follows the loop, 1, as it plays; the spare bytes of steps 1-13: the drums'
                                          * other bars, the clap's two among them, and their lengths, which play nothing alone) */
            const uint8_t *b = ps[i].st[j];
            v |= (b[0] ^ 1u) | b[1] | (b[2] & 7u) | (j < 13u && j != 6u ? b[3] : 0u);
        }
        for (j = 2; j < 18u && sb[SR_AT] == 'R' && sb[SR_AT + 1u] == 'L'; j++)
            v |= sb[SR_AT + j];          /* (a ROLL on a step that follows the loop) */
        m |= (v ? 1u : 0u) << i;
    }
    return (uint16_t)m;
}
static void pfull_boot(void)
{
    pat_t *q = (pat_t *)(void *)cv_px;
    uint32_t g;
    lcd_sync();
    for (g = 0; g < NGRP; g++) {
        pfull[g] = 0u;                   /* (a backup put back, a restart in the simulator: a group it hasn't is empty again) */
        if (g != set.pgrp % NGRP && grp_has(g) && lbs_load(OBJ_PG0 + g, q, sizeof pats.p) == (int)sizeof pats.p) {
            if (lbs_load(OBJ_SG0 + g, q + NPAT, sizeof steps.b) != (int)sizeof steps.b)
                memset(q + NPAT, 0, sizeof steps.b);
            pfull[g] = pat_scan(q);
        }
    }
}
static int pat_wrote(uint32_t g)         /* pattern g (0..63) has something: a step, a drum's bar 3 or 4 (dx), a kick, a break, a BRK SEQ pattern or
                                          * a MOTION of its own (the group in RAM looked at just before: pfull) */
{
    const uint16_t *x = dx.b[g / NPAT][g % NPAT];
#if !LB_CUT_MOTION
    if (mo.pat[g])
        return 1;
#endif
    return (pfull[g / NPAT] >> (g % NPAT) & 1u) || kfxm.sck[g] || kfxm.scb[g] || pl_own_get(g) != PL_SAME ||
           (x[0] | x[1] | x[2] | x[3] | x[4] | x[5]);
}
static int pat_stop(int32_t w)           /* (a place of the wheel worth a stop) */
{
    uint32_t i;
    if (w >= (int32_t)NPAT_ALL)
        return chain_count((uint32_t)w - NPAT_ALL) != 0u;
    if (pat_wrote((uint32_t)w))
        return 1;
    for (i = 0; i < NPAT_ALL && pat_wrote(i); i++)
        ;
    return (uint32_t)w == i;             /* (the first empty one: a new pattern) */
}
#endif
static void pat_said(uint32_t p)         /* (the pattern picked, the kick and the break it brings: "P2  KICK 2, AMEN10 135") */
{
    uint32_t k = LB_NOKICK || kfxm.sck[p] > KICK_MEMS ? 0u : kfxm.sck[p], b = kfxm.scb[p] > n_breaks ? 0u : kfxm.scb[p];
    char n[24], t[24] = "KICK ";
    if (!k && !b) {
        say_int(playing_now() ? "NEXT PATTERN" : "PATTERN", (int32_t)p + 1, "");
        return;
    }
    n[0] = 0;
    text_cat(n, playing_now() ? "NEXT P" : "P");
    int_text((int32_t)p + 1, n + text_n(n));
    if (k)
        int_text((int32_t)k, t + 5);
    else
        t[0] = 0;
    if (b) {
        text_cat(t, k ? ", " : "");
        text_cat(t, break_name(b - 1u));
    }
    app_say(n, t);
}
static int pat_pick_at_drop(int32_t d);  /* (scene.c) */
static void pattern_pick(int32_t d)      /* PRESETS: the next or previous pattern (playing: at the end of the one
                                          * playing, its longest lane); past P64 the chains C1-C8, then P1 again */
{
    int32_t w = (int32_t)NPAT_ALL + (MS_NOCHAIN ? 0 : 8);
    int32_t cur = (!MS_NOCHAIN && ch_pend >= 0) ? (int32_t)NPAT_ALL + ch_pend : pat_next >= 0 ? pat_next
                  : (!MS_NOCHAIN && ch_run >= 0) ? (int32_t)NPAT_ALL + ch_run : (int32_t)pat_cur();
    int32_t want = (cur + (d > 0 ? 1 : w - 1)) % w;
    if (pat_pick_at_drop(d))             /* (24 Dec 2026: in a build, the pattern the drop lands on) */
        return;
#if LB_HANDS
    pfull[set.pgrp % NGRP] = pat_scan(pats.p);
    while (ui.page != PG_SEQ && want != cur && !pat_stop(want))
        want = (want + (d > 0 ? 1 : w - 1)) % w;
#endif
    if (!MS_NOCHAIN && want >= (int32_t)NPAT_ALL) {
        chain_pick((uint32_t)(want - (int32_t)NPAT_ALL));
        return;
    }
    if (grp_blocked((uint32_t)want))
        return;
    ch_run = ch_pend = -1;               /* (a pattern by hand: no chain) */
    if (playing_now()) {
        pat_next = (int8_t)want;
        pat_next_full = 1u;
    } else {
        if (!pat_go((uint32_t)want))
            return;
        pat_apply();
        set_dirty = 1u;
    }
    pat_said((uint32_t)want);
    ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
}
static int8_t lit_head = -1;             /* (0.9.57: the step playing on a lane's page, 0..15, -1 none: leds() shows it
                                          * at the middle level; it was the step's light turned over) */
static uint32_t keys_lit(const brk_status_t *st)   /* the white keys' lights on a lane's page (ENV: its own) */
{
    lit_head = -1;
    uint32_t m = 0u, i;
    if (ui.page == PG_SEQ && ui.seqv == SV_KK)   /* (18 Dec 2026: KICK KEYS, the key edited's steps) */
        return ui.kk_edit < 15u ? kr_mask(ui.kk_edit) : 0u;
    if (ui.seq_lane >= SL_KICK) {
        int now = sl_now(st, ui.seq_lane);
        m = sl_get(pat_now(), ui.seq_lane);
        if (now >= 0)
            lit_head = (int8_t)now;
        return m;
    }
    for (i = 0; i < 16u; i++)            /* SEQ's break steps: the ones with a slice of their own */
        if (pat_now()->st[ui.seq_lane * 16u + i][0] >= 2u)
            m |= 1u << i;
    if (st->playing && st->step >= 0 && (uint32_t)st->step / 16u == ui.seq_lane)
        lit_head = (int8_t)(st->step % 16);
    return m;
}
/* LOAF BREAKER: the SEQ page, everything at once. Under the tabs (y 44..191, drawn in three bands), a row of 16 steps
 * each: the break's half the keys edit, when they edit it (each step its slice, LOOP a dot, off a dash; the one edited
 * outlined; gone while a drum lane is picked), then every drum
 * over the length it has (the kick's 1, 2 or 4 bars, the snare's, hat's and clap's 1 or 2), named by its letters
 * ("K", "SN"; its other bars "2", "3", "4"). The rows share the height: fewer rows, bigger steps. The step playing
 * white; the lane the keys edit named lit, a line under it */
static uint32_t seq_rows(uint8_t *row)   /* the rows, top to bottom (SL_*); their count */
{
    uint32_t sl, n = 0u;
    for (sl = 0; sl < NSEQL; sl++)       /* (the break's half: only while the keys edit it; LOAF BREAKER, 0.232, FLEXOR:
                                          * BEGINNER, its two halves always on top, the function in sight) */
        if (sl >= SL_KICK ? sl_active(pat_now(), sl) : !MS_NOGRIDBRK && (brk_shown(sl) || (sl == ui.seq_lane && !SEQ_BRK)))
            row[n++] = (uint8_t)sl;
    return n;
}
static void seq_picture(const brk_status_t *st, int32_t top)
{
    static const char *const TAG[NDRUMS] = {"K", "SN", "HH", "CP"};
    const pat_t *p = pat_now();
    uint8_t row[NSEQL];
    uint32_t i, r, n = seq_rows(row), nb = 0u;
    int32_t y0, nd, bh;
    char t[8];
    while (!MS_NOGRIDBRK && nb < n && row[nb] < SL_KICK)  /* (the break's rows on top: one, or BEGINNER's two) */
        nb++;
    bh = SQ_H / (int32_t)(n ? n : 1u);   /* (0.242: the break's rows as tall as the grid's average, its numbers in) */
    bh = bh < SQ_BRK_MIN ? SQ_BRK_MIN : bh > SQ_BRK_MAX ? SQ_BRK_MAX : bh;
    y0 = bh * (int32_t)nb;
    nd = (int32_t)(n - nb ? n - nb : 1u);
    cv_oy = -top;
    for (r = 0; r < n; r++) {
        uint32_t sl = row[r], brk = !MS_NOGRIDBRK && sl < SL_KICK, m = brk ? 0u : sl_get(p, sl);
        int32_t y = brk ? bh * (int32_t)r : y0 + (int32_t)(r - nb) * (SQ_H - y0) / nd, at = brk ? -1 : sl_now(st, sl);
        /* (27 Nov 2026, FLEXOR: "les 64 steps ne prennent pas toute la place il y a un écart en bas": the height's
         * remainder spread over the rows, a row a pixel taller here and there, down to the grid's last row) */
        int32_t pitch = brk ? bh : y0 + (int32_t)(r - nb + 1u) * (SQ_H - y0) / nd - y;
        int32_t ch = brk ? bh - 2 : pitch > 4 ? pitch - 2 : pitch;   /* (the break's half: tall enough for its
                                          * numbers) */
        int picked = SEQ_BRK ? brk : sl == ui.seq_lane;   /* (on BREAK: the break's rows named lit) */
        t[0] = 0;                        /* the row's name: the drum and its length on its first bar, else the bar */
        if (brk)
            text_cat(t, sl ? "BRK2" : "BRK1");
        else if (SL_BAR[sl]) {
            t[0] = (char)('1' + SL_BAR[sl]);
            t[1] = 0;
        } else
            text_cat(t, TAG[sl_drum(sl)]);   /* (LOAF BREAKER: the letters alone, the length the grid shows) */
        cv_text(SQ_X - 3 - text_w(&FONT_XS, t), y + (ch - 8) / 2, &FONT_XS, t, picked ? C_WHITE : brk ? C_GRAY :
                !SL_BAR[sl] ? DR_COL[sl_drum(sl) % 4u] : (uint16_t)((DR_COL[sl_drum(sl) % 4u] >> 1) & 0x7BEFu));   /* (3 Dec
                                          * 2026, FLEXOR: FULL in the drums' colours, as BAR and LANE) */
        for (i = 0; i < 16u; i++) {
            int32_t x = SQ_X + (int32_t)(i * (240u - SQ_X) / 16u), w = SQ_X + (int32_t)((i + 1u) * (240u - SQ_X) / 16u) - x - 2;
            uint16_t c;
            if (brk) {                   /* a step of the break: its slice */
                uint32_t k = sl * 16u + i, v = p->st[k][0];
                int now = st->playing && st->step == (int32_t)k, sel = ui.seq_lane < SL_KICK && !SEQ_BRK && k == ui.seq_step;
                cv_rect(x, y, w, ch, sel ? C_WHITE : now ? C_BLOCK_HI : (i & 3u) ? C_BLOCK : C_LINE);
                if (sel && ch > 4)
                    cv_rect(x + 1, y + 1, w - 2, ch - 2, now ? C_BLOCK_HI : C_BLOCK);
                t[0] = 0;
                if (v >= 2u)
                    int_text((int32_t)v - 1, t);
                else
                    text_cat(t, v ? "." : "-");
                if (ch >= 9)             /* (0.242: centred, clear of the mark under it) */
                    cv_text(x + (w - text_w(&FONT_XS, t)) / 2, y + (ch - 10) / 2, &FONT_XS, t,
                            now ? C_BLACK : v >= 2u ? C_HI : C_GRAY);
                else if (v >= 2u)        /* (too small for its number: a mark) */
                    cv_rect(x + 1, y + ch / 2, w - 2, 1, now ? C_BLACK : C_HI);
                if (p->st[k][2] & 7u && ch >= 6)   /* reversed or ratcheted: a mark */
                    cv_rect(x + 2, y + ch - 2, w - 4, 1, now ? C_BLACK : C_AMB);
                continue;
            }
            c = at == (int32_t)i ? C_WHITE : m >> i & 1u ? DR_COL[sl_drum(sl) % 4u] : (i & 3u) ? C_BLOCK : C_LINE;
            cv_rect(x, y, w, ch, c);
            if (m >> i & 1u && ch > 4) { /* (LOAF BREAKER: the step's own: its HITS split it, a CHANCE dims its
                                          * lower half, a NUDGE marks how late) */
                uint32_t sb = *stepb(set.pattern, sl_drum(sl), SL_BAR[sl % NSEQL] * 16u + i), hn = (sb & 3u) + 1u, j;
                for (j = 1; !MS_UINOHITS && j < hn; j++)
                    cv_rect(x + w * (int32_t)j / (int32_t)hn, y + 1, 1, ch - 2, C_BLACK);
                if (!MS_UINOCOND && sb >> 2 & 7u)
                    cv_rect(x + 1, y + ch / 2, w - 2, ch - ch / 2 - 1, C_BLOCK);
                if (!MS_UINONUDGE && sb >> 5)
                    cv_rect(x + (w - 3) * (int32_t)(sb >> 5) / 8, y + ch - 2, 3, 2, C_WHITE);
            }
            if (at == (int32_t)i && ch > 6)
                cv_rect(x + 2, y + 2, w - 4, ch - 4, m >> i & 1u ? C_BLOCK_HI : C_BLOCK);
            if (m >> i & 1u && ch > 6 && w > 6 && sl_drum(sl) == DR_HAT && at != (int32_t)i &&
                hat_open(set.pattern, SL_BAR[sl % NSEQL] * 16u + i))   /* (0.9.97: an open hat, OH: hollow) */
                cv_rect(x + 2, y + 2, w - 4, ch / 2 - 2, C_BLACK);
            if (ch > 5 && sl_kick(sl) && kick_note(p, SL_BAR[sl] * 16u + i))
                                          /* (a step with a note: a white line on top) */
                cv_rect(x + 1, y, w - 2, 2, C_WHITE);
        }
        if (!brk && r + 1u < n && row[r + 1u] >= SL_KICK && sl_drum(row[r + 1u]) != sl_drum(sl) && pitch - ch >= 2) {
            /* (3 Dec 2026, FLEXOR: "délimiter les drums entre elles (une barre horizontale de deux lignes de pixels, la
             * ligne du haut avec la couleur du drum du haut, et la ligne du bas avec la couleur du drum du bas") */
            cv_rect(SQ_X, y + ch, 240 - SQ_X - 2, 1, DR_COL[sl_drum(sl) % 4u]);   /* (FLEXOR: "être de la taille des 16
                                          * steps du séquenceur suffit") */
            cv_rect(SQ_X, y + ch + 1, 240 - SQ_X - 2, 1, DR_COL[sl_drum(row[r + 1u]) % 4u]);
        } else if (picked && !brk && pitch - ch >= 2)   /* the lane the keys edit: a line under it */
            cv_rect(SQ_X, y + ch, 240 - SQ_X - 2, 1, C_WHITE);
    }
    cv_oy = 0;
}
/* ---- BAR and LANE (29 Nov 2026, a TEST): the drums in their colours (the VST's: the kick red, the snare amber, the hat
 * cyan, the clap violet), a step's own settings drawn in it, the white keys' numbers under the steps */
static uint16_t sv_dim(uint16_t c) { return (uint16_t)((c >> 1) & 0x7BEFu); }   /* (half as bright) */
static uint32_t sv_shown(void)           /* the bar shown: the lane's (the break's halves 1 and 2) */
{
    return ui.seq_lane < SL_KICK ? ui.seq_lane : SL_BAR[ui.seq_lane % NSEQL];
}
static int32_t sv_x(uint32_t i) { return SQ_X + (int32_t)(i * (240u - SQ_X) / 16u); }
static int32_t sv_w(uint32_t i) { return sv_x(i + 1u) - sv_x(i) - 2; }
static void sv_numbers(int32_t y, const brk_status_t *st, int32_t at)   /* the keys' numbers, 1..16 (the beats' white) */
{
    uint32_t i;
    char t[4];
    (void)st;
    for (i = 0; i < 16u; i++) {
        int_text((int32_t)i + 1, t);
        cv_text(sv_x(i) + (sv_w(i) - text_w(&FONT_T, t)) / 2, y, &FONT_T, t,
                at == (int32_t)i ? C_WHITE : (i & 3u) ? C_DIM : C_GRAY);
        if (note_keys >> i & 1u)         /* (the keys held) */
            cv_rect(sv_x(i), y + 11, sv_w(i), 1, C_HI);
    }
}
/* (18 Dec 2026, FLEXOR: "un onglet pour créer les patterns des kick white keys, ça sera la deuxième page d'onglets de
 * SEQ ... modifier les patterns des 15 white keys + le play kick et choisir parmi 4 banques modifiables + celle de
 * base"): SEQ's second tab, KICK KEYS (ui.seqv SV_KK). ALGORITHM the key edited (ui.kk_edit, 1-15 and 16 the kick once), the white keys its
 * 16 steps (a bank's; BASE is the built-in one, read only), K1 BANK (the one HOME's KICKS plays: BASE, BANK 1-4; kx2.kkb_sel), K2 GRID (1/16, or
 * 1/8T: TRI's roll), K3 ROTATE, K4 RESET (five detents right within 2 s: as BASE's; five left: none); key 16: K1 TIMING, K2 REPEAT, K4 PITCH, as
 * HOME's key 16 held (kkeys.c k16_*). SEL + ARP copies the bank shown, on another pastes it; a KICK's bar copied on PATTERN is pasted on the key in
 * hand. SEL + REC empties that key. SEL + SAVE takes a paste, a clear or a RESET back (24 Dec 2026, SPEC 2.3) */
static void k16_turn(uint32_t n, int32_t d);
static void k16_value(uint32_t n, char *t);
static void kr_name(uint32_t k, char *t)     /* (key k's rhythm in words: the built-in name, or its steps) */
{
    uint32_t m = kr_mask(k), j, n = 0u;
    t[0] = 0;
    if (kr_tri(k)) {
        text_cat(t, "1/8T");
        return;
    }
    for (j = 0; j < 15u; j++)
        if (KR_MASK[j] && KR_MASK[j] == m) {
            text_cat(t, KR_NAME[j]);
            return;
        }
    if (!m) {
        text_cat(t, "NO KICK");
        return;
    }
    for (j = 0; j < 16u; j++)
        n += m >> j & 1u;
    if (n > 6u) {
        int_text((int32_t)n, t);
        text_cat(t, " KICKS");
        return;
    }
    for (j = 0; j < 16u; j++)
        if (m >> j & 1u) {
            if (t[0])
                text_cat(t, " ");
            int_text((int32_t)j + 1, t + text_n(t));
        }
}
static const char *kr_name_s(uint32_t k) { static char t[24]; kr_name(k, t); return t; }
static const char *const KKB_NAME[KKB_N + 1u] = {"BASE", "BANK 1", "BANK 2", "BANK 3", "BANK 4"};
static int8_t kk_rn;                     /* (K4 RESET's detents: right +, left -) */
static uint32_t kk_rt;
static kk_bank_t *kk_bank(void) { return kkb_sel() ? &kx2.kkb[kkb_sel() - 1u] : 0; }
static void kk_say_key(void)
{
    char t[12] = "KEY ";
    int_text((int32_t)ui.kk_edit + 1, t + 4);
    app_say(t, ui.kk_edit >= 15u ? "THE KICK, ONCE" : kr_name_s(ui.kk_edit));
}
/* what SEL + SAVE takes back here (24 Dec 2026): a key's rhythm as it was before a clear, a paste, a RESET; or, a bank pasted, the bank that was there */
static kk_bank_t undo_bank;
static uint8_t undo_bn, undo_bk;         /* (its number 1-4, 0 nothing; the key, 15: the whole bank) */
static void kk_mark(uint32_t k)
{
    undo_bank = *kk_bank();
    undo_bn = (uint8_t)kkb_sel();
    undo_bk = (uint8_t)k;
    undo_re &= 1u;
}
static void kk_undo(void)
{
    kk_bank_t t, *b = &kx2.kkb[(undo_bn - 1u) & 3u];
    uint32_t k = undo_bk;
    if (!undo_bn) {
        app_say("UNDO", "NOTHING YET");
        return;
    }
    t = *b;
    if (k >= 15u)
        *b = undo_bank;
    else {
        b->m[k] = undo_bank.m[k];
        b->tri = (uint16_t)((b->tri & ~(1u << k)) | (undo_bank.tri & 1u << k));
    }
    undo_bank = t;
    undo_say(2u, KKB_NAME[undo_bn]);
    set_dirty = 1u;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void kk_put(uint32_t k, uint32_t m)   /* (key k's rhythm, on the 16ths) */
{
    kk_bank_t *b = kk_bank();
    kk_mark(k);
    b->m[k] = (uint16_t)m;
    b->tri = (uint16_t)(b->tri & ~(1u << k));
    kk_rn = 0;
    set_dirty = 1u;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void kk_key_turn(int32_t d)       /* (ALGORITHM, SELECT: the key edited) */
{
    ui.kk_edit = (uint8_t)((ui.kk_edit + (d > 0 ? 1u : 15u)) % 16u);
    kk_rn = 0;
    kk_say_key();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static const char *kk_wait(uint32_t k)   /* (what decides in place of knob k, or of a step (4), on the key in hand: BASE stays, a TRI has no steps;
                                          * ROTATE with none: nothing to turn) */
{
    return ui.kk_edit >= 15u || !k ? 0 : !kkb_sel() ? KQ_BASE : kr_tri(ui.kk_edit) && !(k & 1u) ? KQ_TRI :
           k == 2u && !kk_bank()->m[ui.kk_edit] ? PL_STEP : 0;
}
static void kk_step(uint32_t j)          /* (white key j: step j of the key edited) */
{
    const char *w = kk_wait(4u);
    if (w) {
        foot_say(w);
        return;
    }
    if (ui.kk_edit < 15u) {
        kk_bank()->m[ui.kk_edit] ^= (uint16_t)(1u << (j & 15u));
        set_dirty = 1u;
    }
    kk_say_key();
    ui.redraw |= RG_BLOCKS;
}
static void kk_value(int i, char *t)
{
    uint32_t k = ui.kk_edit;
    t[0] = 0;
    if (k >= 15u)
        k16_value(i == 3 ? 2u : (uint32_t)i, t);
    else if (i == 0)
        text_cat(t, KKB_NAME[kkb_sel()]);
    else if (i == 1)
        text_cat(t, kr_tri(k) ? "1/8T" : "1/16");
    else if (i == 2)
        text_cat(t, "< >");
    else if (kk_rn) {
        int_text(5 - (kk_rn < 0 ? -kk_rn : kk_rn), t);
        text_cat(t, kk_rn > 0 ? " MORE >" : " MORE <");
    } else
        text_cat(t, "TURN 5X");
}
static void kk_turn(int i, int32_t d)
{
    kk_bank_t *b;
    uint32_t k = ui.kk_edit;
    if (k >= 15u) {                      /* key 16: TIMING, REPEAT, PITCH (BASE's too: HOME's KICKS, key 16 held) */
        k16_turn(i == 3 ? 2u : (uint32_t)i, d);
        return;
    }
    set_dirty = 1u;
    if (i == 0) {                        /* K1 BANK: the one HOME's KICKS plays */
        kx2.kkb_sel = (uint8_t)clamp((int32_t)kkb_sel() + (d > 0 ? 1 : -1), 0, (int32_t)KKB_N);
        kk_rn = 0;
        app_say("KICK KEYS", KKB_NAME[kkb_sel()]);
        return;
    }
    if (kk_wait((uint32_t)i))
        return;
    b = kk_bank();
    if (i == 1) {                        /* K2 GRID */
        b->tri = (uint16_t)(d > 0 ? b->tri | 1u << k : b->tri & ~(1u << k));
        app_say("GRID", kr_tri(k) ? "1/8T: TRI'S ROLL" : "1/16: THE STEPS");
    } else if (i == 2) {                 /* K3 ROTATE: the steps round */
        uint32_t m = b->m[k];
        b->m[k] = (uint16_t)(d > 0 ? m << 1 | m >> 15 : m >> 1 | m << 15);
        kk_say_key();
    } else {                             /* K4 RESET: five detents one way within 2 s */
        uint32_t now = plat_ms();
        if ((kk_rn > 0) != (d > 0) || now - kk_rt > 2000u)
            kk_rn = 0;
        kk_rn = (int8_t)(kk_rn + (d > 0 ? 1 : -1));
        kk_rt = now;
        if (kk_rn >= 5 || kk_rn <= -5) {
            int as = kk_rn > 0;
            kk_put(k, as ? KR_MASK[k] : 0u);
            if (as && k == 3u)
                b->tri |= 1u << 3;
            app_say(as ? "AS BASE" : "NO KICK", kr_name_s(k));
        } else {
            char t[16];
            kk_value(3, t);
            app_say(d > 0 ? "RESET TO BASE" : "CLEAR THE KEY", t);
        }
    }
}
/* a key's rhythm in its tile, here and on HOME › KICKS: a dot a 16th, a row a beat, dy apart (18 Dec 2026, FLEXOR: the
 * triplets seen as such: three a beat, spread over the row's width), now the one playing (-1 none). hot (24 Dec 2026):
 * the tile bright, the key held, latched, playing or edited: the kicks black, the other 16ths a shade of its ground, the
 * one playing white in a black ring, for the skins whose bright is near white (all of them near black before: the key
 * held hid its own rhythm); else the kicks c, the others e */
static void kr_dots(int32_t x, int32_t y, int32_t dy, uint32_t k, int hot, int32_t now, uint16_t c, uint16_t e)
{
    uint32_t j, tri = kr_tri(k), w = tri ? 3u : 4u, m = kr_mask(k);
    for (j = 0; j < 4u * w; j++) {
        int32_t px = x + (int32_t)(j % w) * (tri ? 9 : 6), py = y + (int32_t)(j / w) * dy;
        int lit = tri || m >> j & 1u, pl = lit && (int32_t)(tri ? j * 4u / 3u : j) == now;
        if (hot && pl)
            cv_rect(px - 1, py - 1, 6, 6, C_BLACK);
        cv_rect(px, py, 4, 4, pl ? C_WHITE : lit ? (hot ? C_BLACK : c) :
                              hot ? skin_rgb(SKIN_RGB[skin_idx()][4], 75u) : e);
    }
}
static void kk_tile(int32_t x, int32_t y, uint32_t k, int edit, int now16)   /* (a key's tile, 28 x 44) */
{
    uint32_t j;
    char t[4];
    cv_rect(x, y, 28, 44, edit ? C_WHITE : C_BLOCK);
    if (edit)
        cv_rect(x + 2, y + 2, 24, 40, C_BLOCK_HI);
    if (k == 15u) {                      /* (the kick once: its shape) */
        for (j = 0; j < 20u; j++) {
            int32_t h = (int32_t)(24u - j * 24u / 20u);
            cv_rect(x + 4 + (int32_t)j, y + 15 - h / 2, 1, h, edit ? C_BLACK : C_HI);
        }
    } else
        kr_dots(x + 3, y + 4, 6, k, edit, now16, C_HI, C_LINE);
    int_text((int32_t)k + 1, t);
    text_in(x + 2, y + 26, 24, edit ? 16 : 18, t, edit ? C_BLACK : C_AMB, 0, 0);
}
static void sv_kk_picture(const brk_status_t *st, int32_t top)   /* KICK KEYS: the bank, the key's steps large, every key */
{
    uint32_t k = ui.kk_edit % 16u, j, m = k < 15u ? kr_mask(k) : 0u, tri = k < 15u && kr_tri(k);
    int32_t now16 = st->playing && st->bar64 >= 0 ? st->bar64 & 15 : -1, pl = kr_key >= 0 ? kr_key : kr_lat;
    char t[24];
    cv_oy = -top;
    text_in(2, 1, 60, 14, KKB_NAME[kkb_sel()], kkb_sel() ? C_HI : C_GRAY, 0, 1);
    t[0] = 0;
    text_cat(t, "KEY ");
    int_text((int32_t)k + 1, t + 4);
    text_cat(t, "  ");
    if (k >= 15u)
        text_cat(t, "THE KICK, ONCE");
    else
        kr_name(k, t + text_n(t));
    text_in(64, 1, 174, 14, t, C_WHITE, 0, 1);
    cv_text(4, 30, &FONT_T, k >= 15u ? "16" : tri ? "1/8T" : "1/16", C_GRAY);
    if (k >= 15u) {                      /* key 16: its settings as words */
        char v[12];
        static const char *const N[3] = {"TIMING", "REPEAT", "PITCH"};
        for (j = 0; j < 3u; j++) {
            int32_t x = SQ_X + (int32_t)j * 70;
            k16_value(j, v);
            cv_rect(x, 18, 66, 36, C_BLOCK);
            text_in(x, 20, 66, 14, N[j], C_GRAY, 0, 0);
            text_in(x, 36, 66, 16, v, C_HI, 0, 0);
        }
    } else
        for (j = 0; j < (tri ? 12u : 16u); j++) {   /* the steps, large (1/8T: three a beat, the roll) */
            int32_t x = tri ? SQ_X + (int32_t)(j * (240u - SQ_X) / 12u) : sv_x(j),
                    w = tri ? (int32_t)((j + 1u) * (240u - SQ_X) / 12u - j * (240u - SQ_X) / 12u) - 2 : sv_w(j);
            uint32_t s16 = tri ? j * 4u / 3u : j, on = tri || (m >> j & 1u);
            int hd = pl == (int32_t)k && (int32_t)s16 == now16;
            cv_rect(x, 18, w, 34, hd ? C_WHITE : on ? C_HI : (j & 3u) && !tri ? C_LINE : C_BLOCK);
            if (on && !hd)
                cv_rect(x + 2, 20, w - 4, 30, C_BLOCK_HI);
        }
    if (!tri && k < 15u)
        sv_numbers(54, st, -1);
    for (j = 0; j < 16u; j++)            /* every key, 2 rows of 8 */
        kk_tile(1 + (int32_t)(j % 8u) * 30, 68 + (int32_t)(j / 8u) * 47, j, j == k, pl == (int32_t)j ? now16 : -1);
    cv_oy = 0;
}
static void sv_cell(uint32_t d, uint32_t pi, uint32_t ks, int32_t x, int32_t y, int32_t w, int32_t ch, int on, int now,
                    int dim, int held)   /* a drum's step: on in its colour, its HITS, COND, NUDGE, NOTE, OH in it */
{
    uint16_t col = dim ? sv_dim(DR_COL[d % NDRUMS]) : DR_COL[d % NDRUMS];
    int32_t nt = !MS_UINONOTE && d == DR_KICK && ch >= 14 ? kick_note(&pats.p[pi % NPAT], ks) : 0;
    cv_rect(x, y, w, ch, on ? col : (ks & 3u) ? C_BLOCK : C_LINE);
    if (!dim) {                          /* (8 Dec 2026, FLEXOR: a step off shows what it holds, dimmed: its NOTE's number, ROLL, CHANCE, NUDGE, OH) */
        uint32_t sb = *stepb(pi, d, ks), hn = (sb & 3u) + 1u, cd = sb >> 2 & 7u, j;
        uint16_t dc = sv_dim(col), c = on ? C_BLACK : dc;
        for (j = 1; !MS_UINOHITS && j < hn; j++)         /* ROLL X2-X4: the step split (its NOTE's number under it) */
            cv_rect(x + w * (int32_t)j / (int32_t)hn, y + 2, 1, nt ? 6 : ch - 4, c);
        if (!MS_UINOCOND && cd && cd < 6u) {             /* CHANCE: its lower part dark, as much as it is left out; under a NOTE's number, or off, a line as long */
            int32_t out = cd < 4u ? (int32_t)cd : 2, line = nt || !on, h = line ? 2 : (ch - 2) * out / 4;
            cv_rect(x + 1, y + ch - 1 - h, line ? (w - 2) * out / 4 : w - 2, h, dc);
        }
        if (!MS_UINONUDGE && sb >> 5)                     /* NUDGE: a white mark, as late as it is */
            cv_rect(x + (w - 3) * (int32_t)(sb >> 5) / 7, y + ch - 3, 3, 3, on ? C_WHITE : C_GRAY);
        if (d == DR_HAT && hat_open(pi, ks)) {           /* OH: hollow; off, its two edges */
            cv_rect(x + 2, y + 2, w - 4, on ? ch / 2 - 2 : 1, c);
            if (!on)
                cv_rect(x + 2, y + ch / 2 - 1, w - 4, 1, c);
        }
    }
    if (nt && !dim) {                    /* a kick's NOTE: its number, on a step off too */
        char t[4];
        t[0] = nt > 0 ? '+' : '-';
        int_text(nt > 0 ? nt : -nt, t + 1);
        text_fit(&FONT_T, x - 1, y + ch - 14, w + 2, 11, t, on ? C_BLACK : col, 0);
    }
    if (now) {                           /* the step playing: a white frame */
        cv_rect(x - 1, y - 1, w + 2, 1, C_WHITE);
        cv_rect(x - 1, y + ch, w + 2, 1, C_WHITE);
        cv_rect(x - 1, y, 1, ch, C_WHITE);
        cv_rect(x + w, y, 1, ch, C_WHITE);
    }
    if (held) {                          /* the step held (its knobs): a thick frame */
        cv_rect(x, y, w, 2, C_WHITE);
        cv_rect(x, y + ch - 2, w, 2, C_WHITE);
    }
}
static void sv_brk_row(const brk_status_t *st, const char *tag, uint32_t half, int32_t y, int32_t ch, int edit)   /* (edit: in hand) */
{
    const pat_t *p = pat_now();
    uint32_t i;
    text_fit(&FONT_XS, 2, y, SQ_X - 2, ch, tag, edit ? C_HI : C_GRAY, 0);
    for (i = 0; i < 16u; i++) {
        uint32_t k = half * 16u + i, v = p->st[k][0], j;
        char t[4] = ".";
        int now = st->playing && st->step == (int32_t)k, sel = edit && k == ui.seq_step;
        int32_t x = sv_x(i), w = sv_w(i), up = v && sroll_of(set.pattern, k) ? 2 : 0, dn = v && (p->st[k][1] || p->st[k][2] & 7u) ? 2 : 0;
        cv_rect(x - sel, y, w + 2 * sel, ch, sel ? C_WHITE : now ? C_BLOCK_HI : (i & 3u) ? C_BLOCK : C_LINE);
        if (sel)                         /* (in hand: a frame round the cell, two digits have its whole width) */
            cv_rect(x, y + 1, w, ch - 2, now ? C_BLOCK_HI : C_BLOCK);
        for (j = k; j && !p->st[j - 1u][0]; j--)
            ;
        if (v) {                         /* a slice's number; LOOP, a dot */
            if (v >= 2u)
                int_text((int32_t)v - 1, t);
            text_fit(&FONT_T, x, y + up, w + 1, ch - up - dn, t, now ? C_BLACK : v >= 2u ? C_HI : C_GRAY, 0);
        } else if (j && p->st[j - 1u][0] >= 2u && set.gate >= 100u)   /* a REST: empty, or the tail of the slice that rings on through it: 3/16 reads as one block */
            cv_rect(i && !sel ? x - 2 : x, y + 7, i && !sel ? w + 2 : w, 2, now ? C_BLACK : C_HI);
        if (dn)                          /* (its own PITCH, REVERSE, HITS: a line at its foot; a ROLL: over it) */
            cv_rect(x + 2, y + ch - 2, w - 4, 1, now ? C_BLACK : C_AMB);
        if (up)
            cv_rect(x + 2, y + 1, w - 4, 1, now ? C_BLACK : C_WHITE);
    }
}
static void sv_scene_line(void)          /* THE P ROW: the pattern, its KICK, its BREAK, its BRK SEQ, in words */
{
    char t[16] = "P";
    uint8_t s[3];
    uint32_t i, on = ui.seqv == SV_SCENE;
    int32_t w = 28, d = (240 - w) / 3;
    scene_get(pat_cur(), s);
    int_text((int32_t)pat_cur() + 1, t + 1);
    cv_rect(0, 0, w, 13, on ? C_HI : C_BLOCK);
    text_in(0, 0, w, 13, t, on ? C_BLACK : C_HI, 0, 0);
    if (!s[0] && !s[1] && s[2] == PL_SAME) {
        cv_rect(SQ_X, 0, 208, 13, C_BLOCK);
        text_in(SQ_X, 0, 208, 13, SQ_SAME, on ? C_WHITE : C_GRAY, 0, 0);
        return;
    }
    for (i = 0; i < 3u; i++) {
        int32_t x = w + 2 + (int32_t)i * d;
        scene_value((int)i, t);
        cv_rect(x, 0, d - 2, 13, C_BLOCK);
        text_in(x, 0, d - 2, 13, t, (i == 2u ? s[2] == PL_SAME : !s[i]) ? C_DIM : on ? C_WHITE : C_GRAY, 0, 0);
    }
}
static const char *const BN[4] = {"1-16", "17-32", "33-48", "49-64"};
static void sv_bar_picture(const brk_status_t *st, int32_t top)   /* PATTERN: what it brings, its four bars' map, one bar of every row, large */
{
    const pat_t *p = pat_now();
    uint32_t b = sv_shown(), d, r, i, pb = st->playing && st->bar64 >= 0 ? (uint32_t)(st->bar64 >> 4) & 3u : 9u, sc = ui.seqv == SV_SCENE;
    cv_oy = -top;
    sv_scene_line();
    for (i = 0; i < 4u; i++) {           /* the map: the four bars, each drum a line of 16, the one shown framed; those just written, white */
        int32_t bx = 2 + (int32_t)i * 60;
        int put = put_bars >> i & 1u && plat_ms() - put_t < PUT_MS;
        cv_rect(bx, 15, 56, 18, put ? C_WHITE : i == b ? C_HI : C_BLOCK);
        cv_rect(bx + 1, 16, 54, 16, C_BLOCK);
        for (d = DR_UI0; d < NDR_UI; d++) {
            uint32_t nb = drum_bars(p, d), m = drum_bar(p, d, i % nb), s;
            for (s = 0; s < 16u; s++)
                if (m >> s & 1u)
                    cv_rect(bx + 3 + (int32_t)(s * 3u + s / 4u), 17 + (int32_t)(d - DR_UI0) * 4, 2, 3,
                            i < nb ? DR_COL[d] : sv_dim(DR_COL[d]));
        }
        if (i == pb)                     /* (the bar playing: a white line under it) */
            cv_rect(bx + 3, 34, 50, 1, C_WHITE);
    }
    if (!LB_NOBRK) {                     /* (LOAF KICKER: no break row) */
        int hand = !sc && ui.seq_lane < SL_KICK;
        sv_brk_row(st, "BRK", b & 1u, 36, 16, hand);
        if (hand)
            cv_rect(SQ_X, 53, 240 - SQ_X - 2, 1, C_HI);
    }
    for (r = 0; r < (LB_CUT_DRUMS ? 4u : NDR_UI - DR_UI0); r++) {   /* the drums: this bar, large; the CUSTOM, its one drum: the kick's four bars */
        int32_t y = 55 + (int32_t)r * 24, ch = 21;
        uint32_t nb, db, m, bb = LB_CUT_DRUMS ? r : b;
        int picked, rep;
        int32_t at;
        d = LB_CUT_DRUMS ? DR_KICK : DR_UI0 + r;
        nb = drum_bars(p, d), db = bb % nb, m = drum_bar(p, d, db), rep = bb >= nb;
        picked = !sc && ui.seq_lane == SL_KICK + d * 4u + db && (!LB_CUT_DRUMS || !rep);
        at = st->playing && st->bar64 >= 0 && (LB_CUT_DRUMS ? pb == r : (uint32_t)(st->bar64 >> 4) % nb == db) ? st->bar64 & 15 : -1;
        cv_rect(0, y, 2, ch, rep ? sv_dim(DR_COL[d]) : DR_COL[d]);
        text_fit(LB_CUT_DRUMS ? &FONT_T : &FONT_XS, 2, y, SQ_X - 2, ch, LB_CUT_DRUMS ? BN[r] : DRUM_TAG[d], picked ? DR_COL[d] : rep ? C_DIM : C_GRAY, 0);
        for (i = 0; i < 16u; i++)
            sv_cell(d, set.pattern, db * 16u + i, sv_x(i), y, sv_w(i), ch, (int)(m >> i & 1u), at == (int32_t)i, rep,
                    picked && note_keys >> i & 1u);
        if (picked)                      /* the lane the keys edit: a line under it */
            cv_rect(SQ_X, y + ch + 1, 240 - SQ_X - 2, 1, DR_COL[d]);
    }
    sv_numbers(150, st, -1);
    cv_oy = 0;
}
static void sv_one_picture(const brk_status_t *st, int32_t top)   /* one instrument: its bars, one under the other, the keys' in hand underlined */
{
    const pat_t *p = pat_now();
    uint32_t one = sv_one(), d = one - 1u, nb = one == 5u ? 2u : drum_bars(p, d), b, i;
    int32_t ch = nb == 1u ? 60 : 148 / (int32_t)nb - 5;
    cv_oy = -top;
    for (b = 0; b < nb; b++) {
        int32_t y = (int32_t)b * (ch + 5) + (nb == 1u ? 44 : 0);
        int picked = b == SL_BAR[ui.seq_lane % NSEQL];
        int32_t at = st->playing && st->bar64 >= 0 && (uint32_t)(st->bar64 >> 4) % nb == b ? st->bar64 & 15 : -1;
        uint16_t c = one == 5u ? C_HI : DR_COL[d];
        if (one == 5u)
            sv_brk_row(st, BN[b], b, y, ch, picked);
        else {
            uint32_t m = drum_bar(p, d, b);
            text_fit(&FONT_XS, 2, y, SQ_X - 2, ch, BN[b], picked ? c : C_GRAY, 0);
            for (i = 0; i < 16u; i++)
                sv_cell(d, set.pattern, b * 16u + i, sv_x(i), y, sv_w(i), ch, (int)(m >> i & 1u), at == (int32_t)i, 0, picked && note_keys >> i & 1u);
        }
        cv_rect(0, y, 2, ch, c);
        if (picked)
            cv_rect(SQ_X, y + ch + 1, 240 - SQ_X - 2, 1, c);
    }
    sv_numbers(150, st, -1);
    cv_oy = 0;
}
static void draw_seq(const brk_status_t *st)
{
    int32_t top;
    seq_lane_fix();
    for (top = 0; top < SQ_H; top += 60) {   /* (the canvas holds 60 rows) */
        int32_t h = SQ_H - top < 60 ? SQ_H - top : 60;
        cv_begin(240, (uint32_t)h, C_BLACK);
        if (ui.seqv == SV_KK)
            sv_kk_picture(st, top);
        else if (sv_one())
            sv_one_picture(st, top);
        else if (MS_NOFULL || ui.seqv == SV_BAR || ui.seqv == SV_SCENE)
            sv_bar_picture(st, top);
        else
            seq_picture(st, top);
        cv_blit(0, (uint32_t)(44 + top));
    }
}

/* ---- KICK KEYS: its door (ui/page.h) */
static void kq_in(uint32_t p) { (void)p; kkb_fix(); kk_rn = 0; }
static const char *kq_name(uint32_t p, uint32_t k)
{
    static const char *const N[2][4] = {{"BANK", "GRID", "ROTATE", "RESET"}, {"TIMING", "REPEAT", 0, "PITCH"}};
    (void)p;
    return N[ui.kk_edit >= 15u][k];
}
static void kq_value(uint32_t p, uint32_t k, char *t) { (void)p; kk_value((int)k, t); }
static const char *kq_wait(uint32_t p, uint32_t k) { (void)p; return kk_wait(k); }
static void kq_turn(uint32_t p, uint32_t k, int32_t d) { (void)p; kk_turn((int)k, d); }
static int kq_algo(int32_t d) { kk_key_turn(d); return 1; }
static int kq_white(uint32_t i, uint32_t down)
{
    if (down)
        kk_step(i);
    return 1;
}
static uint32_t kq_lit(const brk_status_t *st) { return keys_lit(st); }
static int kq_clear(void)                /* SEL + REC: the key in hand, no kick */
{
    char t[8] = "KEY ";
    if (ui.kk_edit >= 15u)
        kk_say_key();
    else if (!kkb_sel())
        foot_say(KQ_BASE);
    else {
        kk_put(ui.kk_edit, 0u);
        int_text((int32_t)ui.kk_edit + 1, t + 4);
        app_say("CLEARED", t);
    }
    return 1;
}
static int kq_copy(void)                 /* SEL + ARP: a KICK's bar copied on PATTERN onto the key in hand; else the bank copied, pasted on another */
{
    uint32_t cur = kkb_sel(), bar = clip_bar.on == 1u && sl_kick(clip_bar.sl), paste = bar || (clip_bank >= 0 && (uint32_t)clip_bank != cur);
    char t[8] = "KEY ";
    if (paste && !cur) {
        foot_say(KQ_BASE);
        return 1;
    }
    if (bar && ui.kk_edit >= 15u) {
        kk_say_key();
        return 1;
    }
    if (bar) {
        kk_put(ui.kk_edit, clip_bar.m);
        int_text((int32_t)ui.kk_edit + 1, t + 4);
    } else if (paste) {
        kk_mark(15u);
        if (clip_bank)
            *kk_bank() = kx2.kkb[clip_bank - 1];
        else
            kkb_base(kk_bank());         /* (BASE: as built in, its key 16 HOME's KICKS's) */
        set_dirty = 1u;
    }
    clip_bar.on = 0u;                    /* (what was copied last is what is pasted, once) */
    clip_bank = paste ? -1 : (int8_t)cur;
    app_say(paste ? "PASTED" : "COPIED", bar ? t : KKB_NAME[cur]);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    return 1;
}
static void sq_draw(const brk_status_t *st, uint32_t now);
static const page_t KQ_DOOR = {.say = KQ_SAY, .in = kq_in, .name = kq_name, .value = kq_value, .wait = kq_wait, .turn = kq_turn, .algo = kq_algo,
                               .white = kq_white, .lit = kq_lit, .clear = kq_clear, .copy = kq_copy, .draw = sq_draw};

/* ---- PATTERN (24 Dec 2026, SPEC 2.3): its door (ui/page.h). The rows by ALGORITHM, round: P (ui.seqv SV_SCENE), BRK 1-16, 17-32, each drum's bars
 * (SV_BAR and ui.seq_lane); it always opens on the first drum's bar 1 */
static uint32_t sq_held(void)            /* the steps held, none once the row, the pattern or the page is another */
{
    if (note_keys && (ui.page != PG_SEQ || !sv_rows() || note_at != (pat_cur() << 8 | ui.seq_lane)))
        note_keys = 0u;
    if (!note_keys)
        ui.note_key = 0u;
    return note_keys;
}
static void sq_in(uint32_t p)
{
    ui.seqv = (uint8_t)(p ? SV_ONE + p - 1u : SV_BAR);
    ui.seq_lane = (uint8_t)(!p ? SL_FIRST : p == 5u ? 0u : SL_KICK + 4u * (p - 1u));
    (void)sq_held();
}
static const char *sq_name(uint32_t p, uint32_t k)
{
    static const char *const BRK_NAME[4] = {"SLICE", "PITCH", "ROLL", "REVERSE"};
    uint32_t dr = sl_drum(ui.seq_lane);
    (void)p;
    if (ui.seqv == SV_SCENE)
        return (LB_NOKICK && !k) || (LB_NOBRK && (k == 1u || k == 2u)) ? 0 : SCENE_NAME[k];
    return ui.seq_lane < SL_KICK ? BRK_NAME[k] : !sq_held() ? LANE_NAME[k] : k || dr == DR_KICK || dr == DR_HAT ? HELD_NAME[dr == DR_HAT][k] : 0;
}
static void sq_value(uint32_t p, uint32_t k, char *t)
{
    (void)p;
    if (sv_rows() && ui.seq_lane < SL_KICK)
        (void)brk_at();
    seq_value((int)k, t);
}
static float sq_norm(uint32_t p, uint32_t k)
{
    uint32_t sl = ui.seq_lane, dr = sl_drum(sl), m;
    int32_t v = -1, n = 1;
    (void)p;
    if (ui.seqv == SV_SCENE) {
        if (k == 3u)
            v = set.swing - 50, n = 25;
    } else if (sl < SL_KICK) {
        uint32_t at = brk_at();
        foot_bip = k == 1u;
        if (k == 1u)
            v = (int8_t)pat_now()->st[at][1] + 12, n = 24;
        else if (k == 2u)
            v = (int32_t)sroll_of(set.pattern, at), n = BRK_SROLL_N - 1;
    } else if (sq_held()) {
        uint32_t ks = SL_BAR[sl % NSEQL] * 16u + ui.note_key - 1u, sb = *stepb(set.pattern, dr, ks);
        foot_bip = !k && dr == DR_KICK;
        if (foot_bip)
            v = kick_note(pat_now(), ks) + 8, n = 16;
        else if (k == 1u)
            v = (int32_t)(sb & 3u), n = 3;
        else if (k == 3u)
            v = (int32_t)(sb >> 5), n = 7;
    } else if (!k) {
        for (v = 0, n = 16, m = sl_get(pat_now(), sl); m; m >>= 1)
            v += (int32_t)(m & 1u);
    } else if (k == 3u)
        v = (int32_t)sl_bars(pat_now(), sl), n = 4;
    return v < 0 ? -1.0f : (float)v / (float)n;
}
static const char *sq_wait(uint32_t p, uint32_t k)   /* (ROTATE on a drum's row with no step: nothing to turn, as BRK SEQ's) */
{
    uint32_t sl = ui.seq_lane, b;
    (void)p;
    if (ui.seqv == SV_SCENE && k == 2u)
        return nh(pl_free ? NH_FREE : 0);
    if (k != 1u || ui.seqv == SV_SCENE || sl < SL_KICK || sq_held())
        return 0;
    for (b = 0; b < sl_bars(pat_now(), sl); b++)
        if (drum_bar(pat_now(), sl_drum(sl), b))
            return 0;
    return PL_STEP;
}
static void sq_turn(uint32_t p, uint32_t k, int32_t d)
{
    uint32_t held = sq_held();
    (void)p;
    if (ui.seqv == SV_SCENE) {
        scene_turn((int)k, d);
        return;
    }
    ui.seq_manual = 1u;                  /* (19 Dec 2026, FLEXOR: "rester sur une seule ligne": until stopped, the row stays, FOLLOW or not) */
    if (ui.seq_lane < SL_KICK) {
        (void)brk_at();
        if (k == 2u)
            step_roll(ui.seq_step, d);
        else
            seq_turn((int)k, d);
    } else if (held)
        step_knob(held, ui.note_key - 1u, (int)k, d);
    else if (k == 1u)
        seq_rotate(d);
    else
        lane_knob((int)k, d);
}
/* the row after sl on PATTERN (26 Dec 2026): P, then bar 1 of every row, down the screen, then bar 2 of those that have one ..: the snare is as near
 * whatever the kick's length (it was all the kick's bars first). A CUSTOM without drums: its kick's bars are the picture's rows, one after the other */
static uint32_t sq_next(uint32_t sl, int32_t d)
{
    uint32_t k;
    if (LB_CUT_DRUMS)
        return (sl + (d > 0 ? 1u : NSEQL)) % (NSEQL + 1u);
    k = sl == NSEQL ? 0u : sl < SL_KICK ? 1u + 5u * sl : 2u + 5u * SL_BAR[sl] + sl_drum(sl);   /* (a bar's five: BRK K SN HH CP) */
    do
        k = (k + (d > 0 ? 1u : 20u)) % 21u;
    while (k == 11u || k == 16u);        /* (the break's bars 3 and 4: none) */
    return !k ? NSEQL : (k - 1u) % 5u ? SL_KICK + 4u * ((k - 1u) % 5u - 1u) + (k - 1u) / 5u : (k - 1u) / 5u;
}
static int sq_algo(int32_t d)
{
    uint32_t sl = ui.seqv == SV_SCENE ? NSEQL : ui.seq_lane, one = sv_one(), n;   /* (NSEQL: P, between the last row and the first) */
    if (one) {                           /* (its own bars, round) */
        n = one == 5u ? 2u : sl_bars(pat_now(), sl);
        sl = sl - SL_BAR[sl] + (SL_BAR[sl] + (d > 0 ? 1u : n - 1u)) % n;
    } else
        do
            sl = sq_next(sl, d);
        while (sl < NSEQL && ((LB_NOBRK && sl < SL_KICK) || !sl_active(pat_now(), sl)));
    if (!one)
        ui.seqv = sl == NSEQL ? SV_SCENE : SV_BAR;
    ui.seq_lane = (uint8_t)(sl < NSEQL ? sl : SL_FIRST);   /* (P: EDIT opens the kick's sound, as anywhere) */
    if (ui.rec && sl < SL_KICK)          /* (written step by step, now or once stopped: from there on, wherever the hand comes from) */
        rec_step = (uint8_t)(sl * 16u + rec_step % 16u);
    ui.seq_manual = 1u;
    (void)sq_held();
    app_say(sl == NSEQL ? "PATTERN" : SEQ_LANE_NAME[sl], sl == NSEQL ? SQ_BRINGS : "");
    return 1;
}
static int sq_white(uint32_t i, uint32_t down)   /* a drum's step acts as it comes up, unless a knob turned meanwhile: then that was its own */
{
    int slice = !sv_rows() || !LB_SEQ_KEYS || step_entry();   /* (P, a break written step by step: the slices) */
    if (i == PG_ASK)
        return !slice;
    if (down) {
        if (slice)
            return 0;
        if (ui.seq_lane < SL_KICK)
            seq_key(i);
        else if (ui.rec && playing_now())   /* (REC playing: the row's drum, written at the nearest 16th) */
            midi_drum(sl_drum(ui.seq_lane));
        else {
            if (!sq_held())
                ui.note_turned = 0u;
            note_at = (uint16_t)(pat_cur() << 8 | ui.seq_lane);
            note_keys |= (uint16_t)(1u << i);
            ui.note_key = (uint8_t)(i + 1u);
        }
    } else if (sq_held() >> i & 1u) {
        note_keys &= (uint16_t)~(1u << i);
        if (!ui.note_turned)
            seq_key(i);
        for (i = 0; !(note_keys >> (ui.note_key - 1u) & 1u) && i < 16u; i++)   /* (the cards: another one still held, or the row's) */
            if (note_keys >> i & 1u)
                ui.note_key = (uint8_t)(i + 1u);
        (void)sq_held();
    }
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    return 1;
}
static uint32_t sq_lit(const brk_status_t *st)
{
    static uint8_t rec, said, at, told;
    uint32_t m;
    if (!LAY_REC_TAP && rec_bk()) {      /* (the CUSTOMs, where REC writes nowhere else: said once as those rows come in hand, stopped) */
        if (!sv_rows() || ui.seq_lane >= SL_KICK)
            told = 0u;
        else if (!told && !st->playing) {
            told = 1u;
            foot_say(SQ_STEP);
        }
    }
    if (ui.rec && !said && sv_rows() && ui.seq_lane < SL_KICK) {   /* (what STEP's page said: once a record, on the break's rows) */
        foot_say(st->playing ? SQ_STOP : SQ_REST);
        said = 1u;
    }
    said &= ui.rec;
    if (step_entry()) {
        if (!rec) {                      /* (REC on: written from the step in hand) */
            rec_step = ui.seq_step;
            step_say("REC");
        }
        if (at != brk_at()) {            /* (a key let go: the next step is in hand) */
            at = ui.seq_step;
            ui.redraw |= RG_BLOCKS | RG_FOOT;
        }
    }
    rec = ui.rec;
    if (!sq_white(PG_ASK, 0u))
        return st->slice >= 0 && st->slice < 16 ? 1u << st->slice : 0u;
    m = keys_lit(st);
    return lit_head >= 0 ? (m & ~(1u << lit_head)) | 1u << (16 + lit_head) : m;
}
static int sq_clear(void)                /* SEL + REC: the row in hand, nothing that isn't on the page (SEL + SAVE takes it back) */
{
    static const uint8_t SAME[3] = {0u, 0u, PL_SAME};
    if (ui.seqv == SV_SCENE) {
        undo_mark(UNDO_CLEAR);
        scene_put(pat_cur(), SAME);
        set_dirty = 1u;
        app_say("CLEARED", SQ_CLEAR);
        ui.redraw |= RG_BLOCKS | RG_FOOT;
    } else
        seq_clear();
    return 1;
}
static int sq_copy(void)
{
    if (ui.seqv == SV_SCENE)
        foot_say(SQ_COPY);
    else
        bar_copy_paste();
    return 1;
}
static void sq_draw(const brk_status_t *st, uint32_t now)
{
    (void)now;
    if (sv_rows() && ui.seq_lane < SL_KICK)
        (void)brk_at();
    draw_seq(st);
}
static int sq_here(uint32_t p) { return !p || (!LB_CUT_DRUMS && (p == 5u ? !LB_NOBRK : p != 1u || !LB_NOKICK)); }   /* (a CUSTOM's one drum: PATTERN has its four bars) */
static const page_t SQ_DOOR = {.say = SQ_SAY, .here = sq_here, .in = sq_in, .name = sq_name, .value = sq_value, .norm = sq_norm, .wait = sq_wait, .turn = sq_turn, .algo = sq_algo,
                               .white = sq_white, .lit = sq_lit, .clear = sq_clear, .copy = sq_copy, .draw = sq_draw};

#ifdef PLAT_HOST
/* a scenario's: `go P`, `go K2`: PATTERN on that row (BRK1 BRK2, K1-K4, S1-S4, H1-H4, C1-C4), as ALGORITHM brings it (host.c's `go` has the tabs);
 * `follow 0`: FOLLOW off, as a save of before may hold it (its knob is gone) */
static const char *const SQ_ROW[NSEQL + 1u] = {"BRK1", "BRK2", "K1", "K2", "K3", "K4", "S1", "S2", "S3", "S4", "H1", "H2", "H3", "H4", "C1", "C2", "C3",
                                               "C4", "P"};
static int sq_cmd(const char *cmd, const char *a, const char *b)
{
    uint32_t sl;
    (void)b;
    if (!strcmp(cmd, "follow")) {
        set.bkeys.bk[BK_SEQ] = (uint8_t)(0xD0u | (atoi(a) ? bk_seq() & ~1u : bk_seq() | 1u));
        return 1;
    }
    for (sl = 0; sl <= NSEQL && strcmp(SQ_ROW[sl], a); sl++)
        ;
    if (strcmp(cmd, "go") || sl > NSEQL)
        return 0;
    pg_go(R_SQ, 0u);
    pg_seen();                           /* (sq_in: the first drum's bar 1) */
    ui.seqv = sl == NSEQL ? SV_SCENE : SV_BAR;
    ui.seq_lane = (uint8_t)(sl < NSEQL ? sl : SL_FIRST);
    ui.seq_manual = 1u;                  /* (as ALGORITHM's hand: playing, the row stays) */
    ui.redraw |= RG_ALL;
    return 1;
}
/* and what it can expect, of the pattern in hand: `row` the row (1 P, 2 3 BRK, 4 K1 ..), `held` the steps held; `skick` `sbrk` its KICK, its BREAK (0 SAME;
 * its BRK SEQ: `pbp`); `bar_K2` a bar's steps, a bit each; `put` the bars just written; a drum's step 1-64: `note_5` the kick's, `open_5` the hat's,
 * `roll_K5` `chance_K5` `nudge_K5` (K S H C); the break's step 1-32: `slice_5` (0 REST, 1 LOOP, 2 + its number), `pitch_5`, `sroll_5`, `rev_5`, `hits_5` */
static int sq_probe(const char *name, int *v)
{
    const pat_t *p = pat_now();
    const char *u = strchr(name, '_');
    uint32_t i, n, d;
    if (!strcmp(name, "row"))
        return *v = pg_row() != R_SQ ? 0 : ui.seqv == SV_SCENE ? 1 : ui.seq_lane + 2, 1;
    if (!strcmp(name, "held"))
        return *v = note_keys, 1;
    if (!strcmp(name, "put"))
        return *v = put_bars, 1;
    if (!strcmp(name, "skick"))
        return *v = kfxm.sck[pat_cur()], 1;
    if (!strcmp(name, "sbrk"))
        return *v = kfxm.scb[pat_cur()], 1;
    if (!u)
        return 0;
    if (!strncmp(name, "bar_", 4)) {
        for (i = SL_KICK; i < NSEQL; i++)
            if (!strcmp(u + 1, SQ_ROW[i]))
                return *v = (int)sl_get(p, i), 1;
        return 0;
    }
    n = (uint32_t)atoi(u + 1) - 1u;
    if (n < 64u) {
        static const char *const N[7] = {"note", "open", "slice", "pitch", "sroll", "rev", "hits"};
        for (i = 0; i < 7u; i++)
            if (strlen(N[i]) == (size_t)(u - name) && !strncmp(name, N[i], (size_t)(u - name))) {
                const uint8_t *b = p->st[n % PAT_STEPS];
                const int a[7] = {(int)kick_note(p, n), hat_open(set.pattern, n), b[0], (int8_t)b[1], (int)sroll_of(set.pattern, n), b[2] & 1,
                                  (b[2] >> 1 & 3) + 1};
                return *v = a[i], 1;
            }
        return 0;
    }
    for (d = 0; d < NDRUMS && "KSHC"[d] != u[1]; d++)
        ;
    n = d < NDRUMS && u[1] ? (uint32_t)atoi(u + 2) - 1u : 64u;
    if (n >= 64u)
        return 0;
    i = *stepb(set.pattern, d, n);
    if (!strncmp(name, "roll_", 5))
        return *v = (int)(i & 3u), 1;
    if (!strncmp(name, "chance_", 7))
        return *v = (int)(i >> 2 & 7u), 1;
    if (!strncmp(name, "nudge_", 6))
        return *v = (int)(i >> 5), 1;
    return 0;
}
#endif
