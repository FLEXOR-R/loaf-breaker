/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: what a pattern and a drop bring: the build on its way, the pattern's own kick and break, what a hand picks in a build (AT THE
 * DROP), the break asked for (break_ask). (Part of app.c's unity: included by main.c, where this code was until 24 Dec 2026.) */

static uint8_t brk_by_drop;              /* (who asks for a break, not the player: 1 the drop, its AFTER; 2 a pattern, its own) */
static int build_on(void) { return build_p >= 0.0f || build_wait; }   /* (a build on its way to the drop) */
static int drop_near(void)               /* (26 Dec 2026: a drop with no build, armed, in the loop's last beat but its last 16th, which arms it: its break is
                                          * asked then, as its kick is, loop_last_beat: that 16th alone was not always enough to write it) */
{
    brk_status_t bs;
    uint32_t lp = loop_len16(), to;
    if (!build_wait || build_bars || (!MS_NOCHAIN && !MS_NOLAND && ch_dm))
        return 0;
    brk_status(&bs);
    to = lp - bs.pat_pos % lp;           /* (1 its last 16th: a drop still waiting then is for the loop after) */
    return bs.bar64 >= 0 && to >= 2u && to <= 4u;
}
static int build_last_bar(void)          /* (the bar that ends in the drop, or the drop asked early) */
{
    brk_status_t bs;
    uint32_t lp = loop_len16(), pos;
    if (build_p < 0.0f)
        return drop_near();
    brk_status(&bs);
    if (bs.bar64 < 0)                    /* (none yet: pat_pos 0xFFFF is a loop's last 16th too, 16 Dec 2026) */
        return 0;
    pos = bs.pat_pos % lp;               /* (29 Nov 2026: the drop at the loop's end, its last bar this one) */
    return pos + 16u >= lp && (ui.drop_early || build_p * (float)build_len + (float)(lp - 1u - pos) >= (float)build_len);
}
static int loop_last_beat(void)          /* (2 Dec 2026, FLEXOR: "priorité au kick du drop pas le kick du build up": the
                                          * loop's last beat, its last four 16ths: the drop's kick in there, a window wide
                                          * enough that a slow frame on the FM-1 never lets the drop's first hit go by
                                          * with the build's kick (the last 16th alone, 88 ms at 170, could be missed)) */
{
    brk_status_t bs;
    brk_status(&bs);
    return bs.bar64 >= 0 && bs.pat_pos % loop_len16() + 4u >= loop_len16();
}
static int loop_last16(void)             /* (the break loop's last 16th: the drop on the next) */
{
    brk_status_t bs;
    brk_status(&bs);
    return bs.bar64 >= 0 && bs.pat_pos % loop_len16() == loop_len16() - 1u;
}
/* (29 Nov 2026, FLEXOR: "la même chose avec le kick ... pendant le drop ... je navigue dans les kicks ... de manière
 * prioritaire, pour choisir un kick pour un drop. Si ... le drop a déjà un kick d'assigné, ça annule l'assignation ...
 * c'est la dernière chose de ces deux choses-là qui a été changée en dernier qui s'affichera en haut"): a kick turned
 * (SEL + PRESETS, PRESETS on the KICK menu, SEQ's K2) while a build runs waits for the drop: the header says AT THE DROP
 * and it, the build's own kick (BUILD KICK, a DROP item's) plays on to the drop, then this one comes in, not the one
 * before the build; the header shows whichever of the break and the kick was turned last */
static uint8_t drop_kpick;               /* (the kick for the drop, + 1; 0 none) */
static uint8_t drop_kat;                 /* (the kick playing as the last drop came, + 1: probe dkat) */
static uint8_t drop_chp;                 /* (the chain's place as the last drop came, + 1: probe chdrop) */
static uint8_t drop_kearly;              /* (the drop's kick put in ahead, + 1: in the GAP or the build's last 16th) */
/* (24 Dec 2026) What several say of a drop, in order: a hand's pick in the build, DROP's AFTER, the pattern's own (sck, scb), what was there.
 * What the first two brought stays over the pattern's own as it comes in (scene_poll); the pattern coming in another time brings its own */
static uint8_t drop_last;                /* (what the header names in the build: 1 the break, 2 the kick, 3 the BRK SEQ pattern, 4 the pattern) */
static uint8_t drop_tpick;               /* (the pattern picked in the build, + 1; 0 none) */
static uint8_t drop_bpick;               /* (the break of this drop picked by a hand) */
static uint8_t drop_k0, drop_b0;         /* (+ 1: the kick before the build; the break before the drop asked its own, 0 not yet) */
static uint8_t drop_left;                /* (brought by the drop come, for scene_poll to leave: 1 a kick, 2 a break) */
static uint8_t drop_kk;                  /* (the kick a drop gave, or varied, + 1: a chain stopped, back on its first pattern, leaves it) */
static void drop_word(int come)
{
    drop_left = come ? (uint8_t)((drop_kpick || drop_akick() ? 1u : 0u) | (drop_bpick || rt_now(RT_BRK) ? 2u : 0u)) : 0u;
    if (come && drop_kpick && rt_set(RT_KICK) >> drop_kpick & 1u)   /* (AGAIN: the kick the hand gave it) */
        dx.rt[drop_sel()].last[RT_KICK] = (uint8_t)(drop_kpick + 1u);
#if LB_BIG
    if (come && drop_bpick && rt_set(RT_BRK) & rt_bit(Q_BRK, set.brk + 2u))
#else
    if (come && drop_bpick && rt_set(RT_BRK) >> (set.brk + 2u) & 1u)   /* (its break too) */
#endif
        dx.rt[drop_sel()].last[RT_BRK] = (uint8_t)(set.brk + 3u);
    if (come)
        drop_kk = (uint8_t)(drop_left & 1u || dv_k ? ks_now() + 1u : 0u);
    drop_tpick = drop_bpick = drop_b0 = 0u;
    drop_k0 = (uint8_t)(ks_now() + 1u);
}
static int brk_held(void)                /* (24 Dec 2026: the break asked waits for the drop: all through the build; before it, where a hand picked one.
                                          * While a chain's drop waits for its bar, up to a round, its patterns bring theirs as ever) */
{
    return build_p >= 0.0f || (build_wait && (!ch_dm || drop_bpick));
}
static uint8_t sc_hand;                  /* (24 Dec 2026: the break asked last is a hand's, not heard yet when a pattern comes in with it: it stays
                                          * for that one, the next brings its own again; asked at sc_hat, a play_pos) */
static uint16_t sc_hat;
#if MS_SCENE
static int32_t sc_asked = -1;            /* PROTOTYPE: the pattern to come whose break is asked for */
static void scene_brk(uint32_t k)        /* (its break, + 1; in a build it waits for the drop, as a hand's, and is no hand's) */
{
    if (k && k <= n_breaks && k - 1u != set.brk) {
        brk_by_drop = 2u;
        msg_keep = 1u;
        break_ask(k - 1u);
        msg_keep = brk_by_drop = 0u;
    }
}
static void scene_poll(void)             /* the pattern come in: its kick; the one to come: its break, in its last loop */
{
    static int32_t seen = -1;
    uint32_t p, k;
    int32_t nx;
    uint8_t d;
    if (drop_tpick && !playing_now()) {  /* (stopped before the drop: the pattern picked, now, what else was picked over its own) */
        drop_left = (uint8_t)((drop_kpick ? 1u : 0u) | (drop_bpick ? 2u : 0u));
        if (pat_go(drop_tpick - 1u))
            pat_apply();
        pat_next = -1;
        dirty();
        drop_tpick = drop_bpick = 0u;
        ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
    }
    d = set_dirty;                       /* (24 Dec 2026: what a pattern brings is its own, already kept: a chain playing lit SAVE again a second
                                          * after SAVE DONE, no hand on it) */
    p = pat_cur() % NPAT_ALL;
    nx = pat_next >= 0 ? (int32_t)pat_next : (!MS_NOCHAIN && ch_run >= 0) ? (int32_t)ch_next : -1;
    if ((int32_t)p != seen) {
        k = kfxm.sck[p];
        if (seen >= 0 && k && k <= KICK_MEMS && !(drop_left & 1u) && !(drop_kearly && (drop_kpick || drop_akick()))) {   /* (the drop's, in ahead) */
            drop_k0 = (uint8_t)k;
            if (drop_kick_back)          /* (come in during a build that has a kick of its own: at the drop) */
                drop_kick_back = (uint8_t)k;
            else if (k - 1u != set.kslot) {
                msg_keep = (uint8_t)(!playing_now() || (!MS_NOCHAIN && ch_run >= 0));   /* (a chain playing: its patterns' kicks unsaid,
                                          * a bar each had KICK n over the name and the tempo most of the time) */
                kick_mem_go(k - 1u);
                msg_keep = 0u;
            }
        }
        if (sc_hand && playing_now()) {
            brk_status_t bs;
            brk_status(&bs);
            if (brk_next >= 0 || gl.stage || (uint16_t)(bs.play_pos - sc_hat) <= loop_len16())
                drop_left |= 2u;
        }
        if (!gl.stage || brk_next < 0)   /* (else asked as this pattern's was already being written: in after it) */
            sc_hand = 0u;
        if (seen >= 0 && !(drop_left & 2u) && !(playing_now() && build_on() && (drop_bpick || (build_p >= 0.0f && trk_drop_brk()))))
            scene_brk(kfxm.scb[p]);      /* (asked too late, or stopped: now; for the drop a hand's pick stays, then the drop's own) */
        seen = (int32_t)p;
        sc_asked = -1;
        sc_b0 = 0u;
    }
    drop_left = 0u;                      /* (this time alone) */
    if (sc_b0 && (playing_now() ? nx != sc_asked && !brk_held() && (nx < 0 || !kfxm.scb[(uint32_t)nx % NPAT_ALL]) : pat_next < 0)) {
        scene_brk(sc_b0);                /* (25 Dec 2026, the wheel turned past P2-P8 to an empty one, or a chain stopped in its first: the break
                                          * stays the one there was; stopped, a pattern picked by hand comes in, with its own) */
        spv_a = 0u;
        sc_b0 = 0u;
        sc_asked = -1;
    }
    if (nx >= 0 && nx != sc_asked && playing_now() && !brk_held()) {
        brk_status_t bs;
        uint32_t f = pat_full16(), at;
        brk_status(&bs);
        at = (uint32_t)bs.pat_pos % f;   /* (its last 16th is where a pattern comes in, the one before's still: not yet, or a pattern of four
                                          * bars had the next one's break from its third, a build the one it was not to bring) */
        k = kfxm.scb[(uint32_t)nx % NPAT_ALL];
        if (k && k - 1u != set.brk && at + 1u < f && f - at <= loop_len16() &&
            (pat_next >= 0 || (brk_next < 0 && !(sc_hand && gl.stage)))) {   /* (a pattern picked by a hand after a break: its own) */
            sc_asked = nx;
            if (!sc_b0)
                sc_b0 = (uint8_t)(set.brk + 1u);
            scene_brk(k);
        }
    }
    set_dirty = d;
}
#else
static void scene_poll(void) {}
#endif
static uint32_t drop_kick_target(void)   /* (the kick the drop brings, + 1: the one picked in the build, DROP's AFTER DROP
                                          * KICK, or the one from before the build; 0 none to change) */
{
    if (drop_kpick)
        return drop_kpick;
    if (drop_akick())
        return drop_akick();
#if MS_SCENE
    if (ui.drop_pat < NPAT_ALL && kfxm.sck[ui.drop_pat] && kfxm.sck[ui.drop_pat] <= KICK_MEMS)
        return kfxm.sck[ui.drop_pat];    /* PROTOTYPE: the drop's pattern's own kick */
#endif
    return drop_kick_back;
}
static void drop_kpick_say(void)
{
    char t[10] = "KICK ";
    int_text((int32_t)drop_kpick, t + 5);
    app_say("AT THE DROP", t);
}
static int kick_pick_at_drop(int32_t d)
{
    uint32_t k;
    if (!build_on() || !playing_now())
        return 0;
    k = drop_kpick ? drop_kpick - 1u : drop_akick() ? drop_akick() - 1u : drop_kick_back ? drop_kick_back - 1u :
        ks_now();   /* (from yours,
                                          * the build's own kick playing or not) */
    drop_kpick = (uint8_t)((k + (d > 0 ? 1u : KICK_MEMS - 1u)) % KICK_MEMS + 1u);
    drop_last = 2u;
    drop_kpick_say();
    ui.redraw |= RG_HEAD | RG_FOOT;
    return 1;
}
/* (1 Dec 2026, FLEXOR: "le choix d'un pattern de break ait le même comportement que le choix d'un kick ou d'un break
 * quand j'envoie un drop ... ça m'affiche le pattern de break en priorité"): the BRK SEQ pattern turned (its PRESETS,
 * REC + ALGORITHM) while a build runs waits for the drop as the kick does: AT THE DROP and its name in the header (the
 * last turned of the three there), in on the build's last 16th (or the GAP's silence), so the drop's first step plays it */
static uint8_t drop_ppick;               /* (the BRK SEQ pattern for the drop, + 1; 0 none) */
static void drop_ppick_say(void)
{
    char t[24];
    pl_name(drop_ppick - 1u, t);
    app_say("AT THE DROP", t);
}
static uint8_t pbp_drop;                 /* (the BRK SEQ pattern picked for the drop is in: the pattern the drop brings
                                          * takes it, rather than its own; 2: the drop has come, its pattern in by the
                                          * next pbp_poll) */
static void drop_ppick_in(void)          /* (the pattern picked, in now) */
{
    bch_run = bch_pend = -1;             /* (24 Dec 2026: by hand: it ends a BRK CHAIN, as poly_preset_turn's; the chain
                                          * took its place back at once, or its next place's a bar or four later) */
    pl_next = PL_SAME;                   /* (28 Dec 2026: heard from here; no pattern's own yet, pbp_poll: it was the build's pattern's too) */
    pl_set(drop_ppick - 1u);
    pbp_drop = 1u;
    drop_ppick = 0u;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
/* (3 Dec 2026, FLEXOR: "un systeme de break patterns assignables a chaque pattern classique ... P0 + BP0"): each frame,
 * a pattern come in (PRESETS, a track, a drop, stopped or playing) puts its own BRK SEQ pattern in (set2.pbp, given as
 * one is picked on it); none given: the one playing stays. At a drop whose BRK SEQ pattern was picked in the build, the
 * pattern the drop brings takes that one instead */
static void pbp_poll(void)
{
    static int32_t seen = -1;
    uint32_t p = pat_cur() % 64u, b;
    if (pbp_drop && (pbp_drop == 2u || (int32_t)p != seen || (!build_on() && drop_n == ui.drop_seen))) {
        pbp_drop = 0u;                   /* (the drop's pick: the own of the pattern the drop brought, the one playing again too, AFTER SAME or a
                                          * chain's place; stopped before the drop, or the build gone: of the one there is) */
        seen = (int32_t)p;
        pl_assign();
        dirty();
    }
    if ((int32_t)p == seen)
        return;
    seen = (int32_t)p;
    b = pl_own_get(p);
    if ((!MS_NOCHAIN && !MS_NOBCH && bch_run >= 0) || (!MS_NOCHAIN && !MS_NOBCH && bch_pend >= 0))   /* (8 Dec 2026: a BRK CHAIN playing or asked wins over the pattern's own) */
        return;
    if (pl_free)
        return;
    if (b == pl_in() && pl_bare == 3u)   /* (by its name the one the BSQ key had over THE BREAK: it is in) */
        pl_bare = 0u;
    if (b == PL_SAME || b == pl_in())    /* (SAME: what plays goes on, the bare break too: only a name wakes BRK SEQ) */
        return;
    pl_next = PL_SAME;
    pl_set(b);
    ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
}
static int poly_pick_at_drop(int32_t d)
{
    uint32_t f;
    if (!build_on() || !playing_now())
        return 0;
    f = drop_ppick ? drop_ppick - 1u : pl_next != PL_SAME ? pl_next : pl_in();
    drop_ppick = (uint8_t)(pl_turn(f, d) + 1u);
    pl_next = PL_SAME;                   /* (no bar's-end change in the build: the drop's) */
    drop_last = 3u;
    drop_ppick_say();
    ui.redraw |= RG_HEAD | RG_FOOT | RG_BLOCKS;
    return 1;
}
/* (24 Dec 2026, the players' review: P3 picked in a build, the pattern came in after the drop, which had P2) PRESETS in a build: the pattern
 * the drop lands on, never a chain's own drop's; P1-P64, the chains are asked for with no build */
static void drop_tpick_say(void)
{
    char t[4] = "P";
    int_text((int32_t)drop_tpick, t + 1);
    app_say("AT THE DROP", t);
}
static int pat_pick_at_drop(int32_t d)
{
    uint32_t p0 = ui.drop_pat < NPAT_ALL ? ui.drop_pat : pat_cur(), w = p0;
    if (!build_on() || !playing_now() || ch_dm)
        return 0;
    pfull[set.pgrp % NGRP] = pat_scan(pats.p);
    do
        w = (w + (d > 0 ? 1u : NPAT_ALL - 1u)) % NPAT_ALL;
    while (ui.page != PG_SEQ && w != p0 && !pat_stop((int32_t)w));
    if (grp_blocked(w))
        return 1;
    drop_aim(w);
    if (drop_kearly) {                   /* (the kick of the one before in ahead already: this one's, or the one from before the build) */
        drop_kearly = 0u;
        drop_kick_back = drop_k0;
    }
    if (ui.drop_asked && !drop_bpick) {  /* (its break asked: this one's, or the one playing) */
        if (drop_b0) {
            brk_by_drop = 1u;
            break_ask(drop_b0 - 1u);
        }
        brk_by_drop = drop_b0 = ui.drop_asked = 0u;
    }
    drop_tpick = (uint8_t)(w + 1u);
    drop_last = 4u;
    drop_tpick_say();
    ui.redraw |= RG_HEAD | RG_FOOT;
    return 1;
}
static void break_ask(uint32_t i)
{
    int held = build_on() && playing_now() && !brk_by_drop;
    sc_hand = (uint8_t)(!brk_by_drop && playing_now() && !held);
#if MS_SCENE
    if (brk_by_drop != 2u)               /* (a hand's, a drop's: nothing to give back) */
        sc_b0 = 0u;
#endif
    if (sc_hand) {
        brk_status_t bs;
        brk_status(&bs);
        sc_hat = bs.play_pos;
    }
    if (brk_by_drop == 1u && build_on() && !drop_b0)
        drop_b0 = (uint8_t)(set.brk + 1u);
    if (held) {                          /* (29 Nov 2026, FLEXOR: "quand je change de break pendant un drop, le break se
                                          * mette, mais une fois que le drop est parti": the player's break waits for
                                          * the GAP's silence, or the drop itself, never in the build; and the drop's
                                          * DROP BRK no longer overrides it) */
        ui.drop_asked = 1u;
        drop_last = drop_bpick = 1u;
    }
    if (kfxm.spc && i != set.brk && set.brk >= n_synth && brk_next < 0 && !spv_on && playing_now() && !held && !gl.stage)
        spv_a = (uint8_t)(set.brk + 1u);   /* (8 Dec 2026, SPLIT+ CHANGE BY SPLIT: a loop of the old as A, the new as B) */
    if (spv_on && i != set.brk)          /* (20 Dec 2026: another break during a BLEND: the loop playing its last, then
                                          * that break) */
        spv_l = 0u;
    set.brk = (uint8_t)i;                /* turning on fast just moves the target */
    wk_follow();                         /* (0.9.71, FLEXOR: the white keys, the break's own) */
    brk_next = (int32_t)i;
    brk_again = 1u;
    if (MS_NOCHAIN || !brk_by_drop || ch_run < 0)   /* (a chain's drop's: the chain's own, nothing to keep) */
        dirty();
    app_say(held ? "AT THE DROP" : playing_now() ? "NEXT BREAK" : "BREAK", break_name(i));
    ui.redraw |= RG_HEAD;
}
#ifdef PLAT_HOST
/* a scenario's: what a save can hold and no page turns (24 Dec 2026): core2 0, 1: 2ND CORE off (at once), on (from the next power-on);
 * thrufx 0, 1: the drums around the FX chain, through it. scene P K B: pattern P (1..64) has KICK K and break B (from 1) of its own, 0 none.
 * ENV's probes: the pattern a drop by hand brings (1..64), this drop's NEXT sure
 * to land, its KICK (0 SAME); CHAIN's K1 (0 C1 .. 15 B8), its step; the chain SAVE keeps (0 none) */
static int env_cmd(const char *cmd, const char *a, const char *b)
{
    if (!strcmp(cmd, "scene")) {
        uint32_t p = ((uint32_t)atoi(a) - 1u) % NPAT_ALL, w[3] = {0u, 0u, 0u};
        (void)b;
        sscanf(plat_host_line, " %*s %u %u %u", &w[0], &w[1], &w[2]);
        kfxm.sck[p] = (uint8_t)w[1];
        kfxm.scb[p] = (uint8_t)w[2];
    } else if (!strcmp(cmd, "eight")) {   /* (eight: P1-P8 written as somebody's, a kick, a break and a BRK SEQ pattern each, C1 P1 P3 P1 P4, then a drop,
                                          * and C2 P2 P6 P2 P5: what the tests of the wheel, the drops and the chains play. A new FM-1 has none) */
        static const struct { uint8_t kick, dr; uint16_t st, ds; const char *brk, *bsq; } E[8] = {
            {14u, DR_HAT, 0x1111u, 0x4444u, "TOASPC 175", PL_NAME0}, {2u, 0u, 0x0441u, 0u, "AMEN10 135", "JUNGLE"},
            {4u, DR_CLAP, 0x1111u, 0x1010u, "FOCUZ 175", PL_NAME0}, {6u, 0u, 0x0449u, 0u, "BANGPHS 155", "AMEN CUT"},
            {7u, 0u, 0x5555u, 0u, "POLYCHR 190", "DRILL"}, {17u, DR_SNARE, 0x4441u, 0x1010u, "AMEN14 175", "ROLLER"},
            {15u, 0u, 0x0101u, 0u, "TOASPC 175", "HALFTIME"}, {10u, 0u, 0xFFFFu, 0u, "POLYCHR 190", "HARD CUT"}};
        static const uint8_t C[2][4] = {{1u, 3u, 1u, 4u}, {2u, 6u, 2u, 5u}};
        uint32_t i, k, v;
        char t[16];
        for (i = 0; i < 8u; i++) {
            pat_t *p = &pats.p[i];
            for (k = 0; k < 2u; k++) {
                kick_bar_set(p, k, E[i].st);
                if (!LB_CUT_DRUMS && E[i].dr)
                    drum_bar_set(p, E[i].dr, k, E[i].ds);
            }
            for (k = 0; k < PAT_STEPS && E[i].dr == DR_HAT; k++)
                if (E[i].ds >> (k & 15u) & 1u)
                    hat_open_set(i, k, 1);
            kfxm.sck[i] = E[i].kick;
            for (v = 0; v < n_breaks; v++)
                if (brk_named(v, E[i].brk))
                    kfxm.scb[i] = (uint8_t)(v + 1u);
            for (v = 0; v < PL_SAME; v++) {
                pl_name(v, t);
                if (!strcmp(t, E[i].bsq))
                    pl_own_put(i, (uint8_t)v);
            }
        }
        memcpy(set2.chn[0], C[0], 4u);
        memcpy(set2.chn[1], C[1], 4u);
        kfxm.cth[0] = 6u;
        dx_lens();
        pat_apply();
        dirty();
    } else if (!strcmp(cmd, "splitb"))   /* (splitb A B: break A's split, its B the break B, from 0) */
        sp_put((uint32_t)atoi(a), SP_ON | ((uint32_t)atoi(b) + 1u));
    else if (!strcmp(cmd, "own")) {      /* (own N: N breaks of the player's, silent, as the site writes them; read at the next reboot) */
        static uint8_t im[4096u * 32u];
        const uint32_t n = (uint32_t)atoi(a) % (CU_MAX + 1u), len = 60000u, at = 16u + 168u * CU_MAX;
        bank_header_t *h = (bank_header_t *)im;
        uint32_t i, k;
        memset(im, 0, sizeof im);
        *h = (bank_header_t){BANK_MAGIC, BANK_VERSION, (uint16_t)n, at - 16u + n * len / 2u, 0u};
        for (i = 0; i < n; i++) {
            bank_slot_t *s = (bank_slot_t *)(im + 16u + 168u * i);
            memcpy(s->name, "OWN 1", 5u);
            s->name[4] = (char)('1' + i);
            s->bpm_x100 = 17600u, s->rate = 22000u, s->len = len, s->data_off = at + i * len / 2u, s->data_len = len / 2u;
            s->bars = 2u, s->nslices = 16u;
            for (k = 0; k <= 16u; k++)
                s->slice[k] = k * len / 16u;
        }
        h->crc32 = crc32_of(im + 16, h->data_size);
        for (i = 0; i < 32u; i++) {
            plat_data_erase(CU_ZB[0] + i * 4096u);
            if (n)
                plat_data_write(CU_ZB[0] + i * 4096u, im + i * 4096u, 4096u);
        }
    } else if (!strcmp(cmd, "wrote")) {  /* (wrote BASE SIX: the save's own breaks begin at BASE, a CUSTOM's 7; SIX 0: by a firmware of
                                          * five breaks) */
        set2.un_base = (uint8_t)atoi(a);
        set2.chp = (uint8_t)((set2.chp & ~UN_SIX) | (atoi(b) ? UN_SIX : 0u));
        (void)klab_save();
    } else if (!strcmp(cmd, "song")) {   /* (a track written on an older firmware: P1, P2) */
        pats.trk[1].it[0] = 1u;
        pats.trk[1].it[1] = 2u;
    } else if (!strcmp(cmd, "thrufx"))
        set.drums_chain = a[0] == '1';
    else if (!strcmp(cmd, "core2")) {
        set2.cpu1 = a[0] != '1';
        if (set2.cpu1 && plat_cpu2_on())
            (void)plat_cpu2_set(0);
    } else
        return 0;
    return 1;
}
static int env_probe(const char *name, int *v)
{
    static const char *const N[7] = {"dland", "dnext", "dakick", "chc", "chr", "chp", "lane_kick2"};
    const int a[7] = {(int)drop_lands() + 1, steps.dm[drop_sel()][11] >> 2 & 1, (int)drop_akick(), ui.chn_c, ui.chn_r, set2.chp & 15,
                      pats.p[pat_cur() % NPAT].kick2};
    uint32_t i;
    if (!strcmp(name, "bheard")) {       /* (the break playing, 1 + its number, by its name: brk is the one asked for; 0 none) */
        const brk_break_t *b = brk_get_break();
        const uint8_t *bk;
        for (i = 0u, *v = 0; b && i < n_breaks && !*v; i++)
            if (slot_of(i, &bk) && !strncmp(slot_of(i, &bk)->name, b->name, 12u))
                *v = (int)i + 1;
        return 1;
    }
    if (!strncmp(name, "p_brk", 5u))     /* (p_brk5: P5's own break, 1 + its number) */
        return *v = kfxm.scb[((uint32_t)atoi(name + 5) - 1u) % NPAT_ALL], 1;
    if (!strncmp(name, "d_brk", 5u))     /* (d_brk2: DROP 2's) */
        return *v = steps.dm[((uint32_t)atoi(name + 5) - 1u) % NDROPS][2], 1;
    if (!strncmp(name, "b_split", 7u))   /* (b_split0: break 0's B, 1 + its number) */
        return *v = (int)(kx2.sp[(uint32_t)atoi(name + 7) % WK_NB] & SP_BMASK), 1;
    if (!strncmp(name, "b_len", 5u))     /* (b_len6: break 6's first white key's LENGTH, as SAVE would write it) */
        return wk_store(), *v = kx2.wk[(uint32_t)atoi(name + 5) % WK_NB][0] & 15, 1;
    for (i = 0u; i < 7u; i++)
        if (!strcmp(name, N[i]))
            return *v = a[i], 1;
    return 0;
}
#endif
