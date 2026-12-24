/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: what a pattern and a drop bring: the build on its way, the pattern's own kick and break, what a hand picks in a build (AT THE
 * DROP), the break asked for (break_ask). (Part of app.c's unity: included by main.c, where this code was until 24 Dec 2026.) */

static uint8_t brk_by_drop;              /* (the drop's own DROP BRK asking: not the player's) */
static int build_on(void) { return build_p >= 0.0f || build_wait; }   /* (a build on its way to the drop) */
static int build_last_bar(void)          /* (the bar that ends in the drop, or the drop asked early) */
{
    brk_status_t bs;
    uint32_t lp = loop_len16(), pos;
    if (build_p < 0.0f)
        return 0;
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
#if MS_SCENE
static int32_t sc_asked = -1;            /* PROTOTYPE: the pattern to come whose break is asked for */
static void scene_poll(void)             /* the pattern come in: its kick; the one to come: its break, in its last loop */
{
    static int32_t seen = -1;
    uint32_t p = pat_cur() % NPAT_ALL, k;
    int32_t nx = pat_next >= 0 ? (int32_t)pat_next : (!MS_NOCHAIN && ch_run >= 0) ? (int32_t)ch_next : -1;
    if ((int32_t)p != seen) {
        k = kfxm.sck[p];
        if (seen >= 0 && k && k <= KICK_MEMS && k - 1u != set.kslot)
            kick_mem_go(k - 1u);
        k = kfxm.scb[p];                 /* (asked too late, or stopped: now) */
        if (seen >= 0 && k && k <= n_breaks && k - 1u != set.brk)
            break_ask(k - 1u);
        seen = (int32_t)p;
        sc_asked = -1;
    }
    if (nx >= 0 && nx != sc_asked && playing_now() && !build_on()) {
        brk_status_t bs;
        uint32_t f = pat_full16();
        brk_status(&bs);
        k = kfxm.scb[(uint32_t)nx % NPAT_ALL];
        if (k && k <= n_breaks && k - 1u != set.brk && brk_next < 0 && f - (uint32_t)bs.pat_pos % f <= loop_len16()) {
            sc_asked = nx;
            break_ask(k - 1u);
        }
    }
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
static uint8_t drop_last;                /* (what the header names in the build: 1 the break, 2 the kick) */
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
        set.kslot % KICK_MEMS;   /* (from yours,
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
                                          * next pbp_poll, the same pattern's already its own) */
static void drop_ppick_in(void)          /* (the pattern picked, in now) */
{
    bch_run = bch_pend = -1;             /* (24 Dec 2026: by hand: it ends a BRK CHAIN, as poly_preset_turn's; the chain
                                          * took its place back at once, or its next place's a bar or four later) */
    pl_next = 0xFFu;
    set2.pl_cur = (uint8_t)(drop_ppick - 1u);
    pl_assign();
    pbp_drop = playing_now() ? 1u : 0u;
    poly_push();
    set_dirty = 1u;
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
    if (pbp_drop && !playing_now())      /* (stopped before the drop: the pick is the pattern playing's own already) */
        pbp_drop = 0u;
    if ((int32_t)p == seen) {
        if (pbp_drop == 2u)              /* (the drop brought the pattern playing again, AFTER SAME or a chain's place:
                                          * drop_ppick_in made the pick its own; never the next pattern's) */
            pbp_drop = 0u;
        return;
    }
    if (seen >= 0 && pbp_drop) {         /* (the drop's pick: it, on the pattern after the drop too) */
        pbp_drop = 0u;
        seen = (int32_t)p;
        pl_assign();
        set_dirty = 1u;
        return;
    }
    seen = (int32_t)p;
    b = pl_own_get(p);
    if ((!MS_NOCHAIN && !MS_NOBCH && bch_run >= 0) || (!MS_NOCHAIN && !MS_NOBCH && bch_pend >= 0))   /* (8 Dec 2026: a BRK CHAIN playing or asked wins over the pattern's own) */
        return;
    if (b >= PL_WHEEL || b == set2.pl_cur % PL_WHEEL)   /* (PL_THEBREAK: S1b's) */
        return;
    pl_next = 0xFFu;
    set2.pl_cur = (uint8_t)b;
    poly_push();
    ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
}
static int poly_pick_at_drop(int32_t d)
{
    uint32_t f;
    if (!build_on() || !playing_now())
        return 0;
    f = drop_ppick ? drop_ppick - 1u : pl_next < PL_WHEEL ? pl_next : set2.pl_cur % PL_WHEEL;
    drop_ppick = (uint8_t)(pl_turn(f, d) + 1u);
    pl_next = 0xFFu;                     /* (no bar's-end change in the build: the drop's) */
    drop_last = 3u;
    drop_ppick_say();
    ui.redraw |= RG_HEAD | RG_FOOT | RG_BLOCKS;
    return 1;
}
static void break_ask(uint32_t i)
{
    int held = build_on() && playing_now() && !brk_by_drop;
    if (held) {                          /* (29 Nov 2026, FLEXOR: "quand je change de break pendant un drop, le break se
                                          * mette, mais une fois que le drop est parti": the player's break waits for
                                          * the GAP's silence, or the drop itself, never in the build; and the drop's
                                          * DROP BRK no longer overrides it) */
        ui.drop_asked = 1u;
        drop_last = 1u;
    }
    if (kfxm.spc && i != set.brk && set.brk >= n_synth && brk_next < 0 && !spv_on && playing_now() && !held && !gl.stage)
        spv_a = (uint8_t)(set.brk + 1u);   /* (8 Dec 2026, SPLIT+ CHANGE BY SPLIT: a loop of the old as A, the new as B) */
    if (spv_on && i != set.brk)          /* (20 Dec 2026: another break during a BLEND: the loop playing its last, then
                                          * that break) */
        spv_l = 0u;
    set.brk = (uint8_t)i;                /* turning on fast just moves the target */
    wk_follow();                         /* (0.9.71, FLEXOR: the white keys, the break's own) */
    brk_next = (int32_t)i;
    set_dirty = 1u;
    app_say(held ? "AT THE DROP" : playing_now() ? "NEXT BREAK" : "BREAK", break_name(i));
    ui.redraw |= RG_HEAD;
}
#ifdef PLAT_HOST
/* a scenario's: what a save can hold and no page turns (24 Dec 2026): core2 0, 1: 2ND CORE off (at once), on (from the next power-on);
 * thrufx 0, 1: the drums around the FX chain, through it. ENV's probes: the pattern a drop by hand brings (1..64), this drop's NEXT sure
 * to land, its KICK (0 SAME); CHAIN's K1 (0 C1 .. 15 B8), its step; the chain SAVE keeps (0 none) */
static int env_cmd(const char *cmd, const char *a, const char *b)
{
    (void)b;
    if (!strcmp(cmd, "thrufx"))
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
    static const char *const N[6] = {"dland", "dnext", "dakick", "chc", "chr", "chp"};
    const int a[6] = {(int)drop_lands() + 1, steps.dm[drop_sel()][11] >> 2 & 1, (int)drop_akick(), ui.chn_c, ui.chn_r, set2.chp};
    uint32_t i;
    for (i = 0u; i < 6u; i++)
        if (!strcmp(name, N[i]))
            return *v = a[i], 1;
    return 0;
}
#endif
