/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: what a new FM-1 has in it, and one after RESET ALL (24 Dec 2026): over the defaults, which stay 0.9.138's
 * (settings_defaults, bk_defaults: what an older save is completed with, and the simulator's start). A function an object, each
 * filled by the step that knows it (SPEC 4.1); RESET's items call the ones they name. They write what is saved, nothing else: whoever
 * calls them applies it (settings_apply, pat_apply, split_push, break_ask). (Part of app.c's unity.) */

/* KICK 1-20 (24 Dec 2026): 1-11 the built-in ones; 12-20 nine that MAKE makes, FK their BASE << 4 | DIRT, 1 + their places in its lists
 * (tools/make_kicks.json). FLEXOR, 24 Dec: "s'il n'y a pas de sub et si ça gronde pas derrière [...] ça a pas trop d'intérêt": each one's
 * SUB is there up to the next kick and moves, at 160 and at 230 BPM, whole and with DRV DST PEQ XSB MEQ off; no two the same kick.
 * FL, by hand, is THIS KICK in dB: as loud as one another to AUTO GAIN's ear (LEVEL's bars: 1 dB apart at 170 BPM, 1.5 at 175, a new
 * FM-1's tempo, 13 without it; 2 to 2.5 at 180 to 230: the tails move with it), and as loud as they go so (25 Dec 2026: 1 dB more, the
 * kick over the break): the plain 909 and TECHNO, two round waves, have THIS KICK at its end, +6, and 2 dB more TRIM */
#define FACT_KM2 (LB_KM2 && LB_AG)
#if FACT_KM2
static const uint8_t FK[9] = {0x4Au, 0x7Bu, 0x39u, 0x5Au, 0x9Au, 0xA5u, 0xBAu, 0xC4u, 0x8Au};
static void fact_kick(uint32_t k)        /* KICK 1 + k as it came, in hand: its volume, FX1, FX2 and knobs' functions kept (RESET, THIS KICK) */
{
#if LAY_HIS_KICKS
    static const uint8_t HK[9] = {1, 2, 0, 0, 3, 0, 0, 4, 5};   /* (FLEXOR's kept ones, in the places no scene and no drop names: as they are, no TRIM) */
    static const uint8_t FR[9] = {84, 83, 81, 82, 85, 81, 77, 83, 81};
    static const int8_t FL[KICK_MEMS] = {6, -3, 6, -3, -2, 2, -3, 2, -3, -2, 2, -4, -3, -2, -3, -4, -2, 0, -3, -2};
#else
    static const uint8_t FR[9] = {82, 87, 81, 82, 86, 81, 77, 85, 84};   /* how loud AUTO GAIN hears them (170 and 230 BPM; ag_made's, as good
                                          * as heard until each has played: LEVEL's twenty bars there, AUTO GAIN right at once) */
    static const int8_t FL[KICK_MEMS] = {6, -3, 6, -3, -2, 2, -3, 2, -3, -2, 2, -2, -5, -2, -3, -5, -2, 0, -4, -4};
#endif
    kick_mem_go(k);
    kpre_is(kmem_pre(k));
    if (k > 10u) {
#if LAY_HIS_KICKS
        if (HK[k - 11u])
            mk_kept(HK[k - 11u] - 1u);
        else
#endif
        {
            ag_ps(k)->old[3] = 0u;       /* (its TRIM the pair's own, whatever was heard there) */
            mk_make(k, FK[k - 11u] >> 4, FK[k - 11u] & 15u);
            ag_ps(k)->old[1] += 12u;     /* (6 dB more into the first limiter, taken back below: the hit held, the SUB behind it nearer) */
        }
        ag_ps(k)->old[3] = (uint8_t)(128u | FR[k - 11u]);
    } else if (!(k & ~2u)) {
        ag_ps(k)->old[0] = LU_TAG;
        ag_ps(k)->old[1] = 4u;
        ag_ps(k)->old[3]++;
    }
    ag_ps(k)->old[4] = (uint8_t)FL[k];
}
#endif
static void fact_kicks(void)             /* (and the kick playing: KICK 14, P1's) */
{
#if FACT_KM2
    uint8_t d = set_dirty;
    uint32_t k;
    for (k = 0; k < KICK_MEMS; k++)
        fact_kick(k);
    kick_mem_go(13u);
    set_dirty = d;
#endif
}
static void fact_drums(void) { drum_kits(); }   /* the snare's, the hat's and the clap's ten memories: KIT 1-10 (perc.c) */
static void fact_mix(void)               /* FX's four slots, all off: DRIVE CRUNCH EQ COMP, FLEXOR's MAGIC EQ and MAGIC MBC in them; SPACE OFF; LFO's five
                                          * tabs as FLEXOR had them on 23 Dec 2026: BREAK 55, DUCK 32 % 52 ms NO SNARE, the snare +6 dB ON 5+13,
                                          * CROSS 20 % 200 / 200 ms on it, FILTERS SMOOTH */
{
    static const uint8_t CH[BRK_FX_SLOTS] = {FXT_DRIVE, FXT_CRUNCH, FXT_EQ, FXT_MBCOMP};
    uint32_t k;
    for (k = 0; k < BRK_FX_SLOTS; k++) {
        brk_mbc_defaults(&set.mbc[k]);
        fx_new(k, CH[k], 0);
    }
    memset(set2.space, 0, sizeof set2.space);
    set.brk_level = 55u;
    set.kick.volume = set.perc.volume = 1.0f;
    set.duck = 32u;
    set.duck_rel = 26u;
    tk_put(1u);
    bmx_tag();
    bmx_b[1] = 76u;
    bmx_b[3] = bmx_last = 5u;
    xb_tag();
    set2.ptest[1] = 4u;
    set2.ptest[2] = set2.ptest[3] = XB_N - 1u;
    set2.ptest[4] = 3u;
    ft_put(5u);
}
static void fact_knobs(void)             /* SEL + K1-K4 on the kick in hand (a kick's own four; RESET, THIS KICK): DRIVE TYPE DECAY DISTO */
{
    static const uint8_t F[4] = {5u, 6u, 10u, 3u};
    uint32_t k;
    for (k = 0; k < 4u; k++)             /* (the switches of set.selk_hi, bits 4-6, stay the kick's) */
        sk_give(k, F[k]);
}
/* the black keys, SPEC 3.1 (24 Dec 2026): FLEXOR's three layers of 23 December key for key (ovl.c KY_FACT, KY_ARP; LAYOUT's card says LOAF
 * while YOURS holds them), written as a layout of the player's own, which 0.9.138 plays too; REC + K1-K4; SEL + K1-K4 on the twenty kicks */
static void fact_keys(void)
{
    uint32_t k;
#if KY_LOAFS
    static const uint8_t RK[4] = {24u, 27u, 19u, 30u};   /* (PRE MID, its FREQ, DRUM FLT, X FREQ: 1 + SK_*) */
    uint32_t p;
    set.bkeys.bk[1] = BKP_CUSTOM;
    for (p = 0; p < 3u; p++)
        for (k = 0; k < (p ? 13u : 11u); k++)
            *ky_at(p, k) = (uint8_t)(KY_FACT[p][k] - !p);
    for (k = 0; k < 4u; k++) {
        *rl_at(11u + k) = RK[k];
        arpk_set_fx(KY_ARP[k][0], KY_ARP[k][1]);
    }
    kx2.rsv[RL_RSV] |= 1u;               /* (0.9.138's REC MODE BLACK KEYS: the layer heard there too) */
    kx2.px_rsv[0] = kx2.px_rsv[1] = 0u;  /* (nothing of YOURS put aside: ui/ovl.c ky_layout) */
    arp_route_set(OV_LOFI, 1u);          /* (LO-FI TAKES BREAK) */
    set.half_mt_off = 0x38u;             /* (X2 X4 TRI and KIL stop with the finger, KIL MUTES the kicks: one byte) */
#else
    set.bkeys.bk[1] = BKP_FLEXOR;
#endif
    set.ovl_amt[OV_CRUSH] = 100u;        /* (EFFECTS' white key 4: at the 70 of before what it adds is 37 dB under the kick and the break:
                                          * nobody hears it; at 100, 17) */
    fact_knobs();
    for (k = 0; k < KICK_MEMS; k++) {
        kx_at(k)[0] = set.selk_asg;
        kx_at(k)[1] = set.selk_asg2;
        *kxh_at(k) = (uint8_t)((*kxh_at(k) & 112u) | (set.selk_hi & 143u));
        memcpy(set2.skxm[k], set2.skx, 4u);
    }
}
static void fact_chaos(void)             /* what waits behind CHS and SHR (SPEC 3.1, 4.1): CHAOS 40, ROLLS 20, SEED 7, held off by its key; FILL DRILL
                                          * BURST, BY KEY; the GENERATOR at 0 */
{
    static const uint8_t C[4] = {40u, 0u, 20u, 7u};
    memcpy(kx2.chaos, C, sizeof kx2.chaos);
    kx2.ch_tag = CH_TAG;
    kx2.ch_sw = CH_SW | 1u;
    set2.bc[1] = 2u;
    set2.bc[2] = 0u;
    set.gen.complexity = set.gen.roll = set.gen.fill = 0.0f;
    chaos_push();                        /* (settings_apply doesn't) */
}
static void fact_look(void)              /* the screen and the lights (RESET, KEYS AND KNOBS has them from here) */
{
    def_look();
    led_put(0u, LED_GLOWS - 1u);         /* (GLOW 7: the names on the keys read on a dark stage) */
}
/* ---- the eight scenes, P1-P8 (SPEC 4.2): a kick, a break and a BRK SEQ pattern, by their names and never their numbers, so that a build
 * whose bank or lists differ finds the right one, or says SAME; `mk` a kick of MAKE's (FK), else `kick` a built-in one. `st` the kick's
 * steps in a bar, both bars alike; `dr` a drum beside it, on `ds`. Heard and measured (25 Dec 2026, at a new FM-1's 175 BPM, ten seconds of
 * each): -22 to -18 dB, 1.5 dB from one another to AUTO GAIN's ear, the six breaks all played, no two alike ---- */
static const struct {
    const char *name, *kick, *brk, *bsq;
    uint16_t st, ds;
    uint8_t mk, dr;
} SCN[8] = {
    {"GABBER", 0, "UPDOWN 165", PL_NAME0, 0x1111u, 0x4444u, 0x39u, DR_HAT},
    {"JUNGLE", "909 DRIVE", "AMEN10 135", "JUNGLE", 0x0441u, 0u, 0u, 0u},
    {"ROTTERDAM", "ROTTERDAM", "FOCUZ 175", PL_NAME0, 0x1111u, 0x1010u, 0u, DR_CLAP},
    {"BREAKCORE", "INDUSTRIAL", "AMEN19 172", "AMEN CUT", 0x0449u, 0u, 0u, 0u},
    {"TERROR", "TERROR", "SATAN 200", "DRILL", 0x5555u, 0u, 0u, 0u},
    {"CROSSBREED", 0, "AMEN14 175", "ROLLER", 0x4441u, 0x1010u, 0xA5u, DR_SNARE},
    {"DOOM", 0, "UPDOWN 165", "HALFTIME", 0x0101u, 0u, 0x5Au, 0u},
    {"SPEEDCORE", "MILLENNIUM", "SATAN 200", "HARD CUT", 0xFFFFu, 0u, 0u, 0u},
};
static int scn_is(uint32_t i, uint32_t c, uint32_t v)   /* v, a pattern's KICK, BREAK or BRK SEQ (scene_get's byte c): what scene i names there? */
{
    const char *n = c == 2u ? SCN[i].bsq : SCN[i].kick, *a;
    char t[16];
    if (c == 1u)
        return v && brk_named(v - 1u, SCN[i].brk);
    if (c == 2u) {
        if (v == PL_SAME)
            return 0;
        pl_name(v, t);
        a = t;
    } else if (!n) {
#if FACT_KM2
        return v > KICK_PRESETS_ON && v <= KICK_MEMS && FK[v - 1u - KICK_PRESETS_ON] == SCN[i].mk;
#else
        return 0;
#endif
    } else if (!v || v > KICK_PRESETS_ON)
        return 0;
    else
        a = KICK_PRESET_NAME[kmem_pre(v - 1u)];
    for (; *a == *n; a++, n++)
        if (!*a)
            return 1;
    return 0;
}
/* pattern p's name (SPEC 4.2): a scene's while its BREAK and its BRK SEQ are that one's, its KICK that one's or SAME: compared, nothing
 * stored; a KICK's own knobs turned keep it: it is the track's name. No pattern of an older save has one by chance: none has a BREAK */
static const char *scene_name(uint32_t p)
{
    uint8_t s[3];
    uint32_t i;
    scene_get(p, s);
    for (i = 0; s[1] && i < 8u; i++)
        if (scn_is(i, 1u, s[1]) && scn_is(i, 2u, s[2]) && (!s[0] || scn_is(i, 0u, s[0])))
            return SCN[i].name;
    return 0;
}
static uint8_t scn_find(uint32_t i, uint32_t c)   /* that byte; what this build hasn't: SAME */
{
    uint32_t v;
    for (v = 1u; v < PL_SAME; v++)
        if (scn_is(i, c, v))
            return (uint8_t)v;
    return c == 2u ? PL_SAME : 0u;
}
static void scn_put(uint32_t i, uint32_t g)   /* scene i, the whole of pattern g (0..63), its group in hand */
{
    uint32_t k = g % NPAT, s;
    pat_t *p = &pats.p[k];
    memset(p, 0, sizeof *p);
    memset(pats.kn[k], 0, sizeof pats.kn[k]);
    memset(pats.hits[k], 0, sizeof pats.hits[k]);
    memset(steps.b[k], 0, sizeof steps.b[k]);
    memset(dx.b[g / NPAT % NGRP][k], 0, sizeof dx.b[0][0]);
    PAT_LEN(p) = PAT_ALL32;
    for (s = 0; s < PAT_STEPS; s++) {
        p->st[s][0] = 1u;                /* (the break as it goes) */
        if (SCN[i].dr == DR_HAT && SCN[i].ds >> (s & 15u) & 1u)
            hat_open_set(k, s, 1);
    }
    for (s = 0; s < 2u; s++) {           /* (both bars: a row of 32 steps, one bar alone would be every other one) */
        kick_bar_set(p, s, SCN[i].st);
        if (!LB_CUT_DRUMS && SCN[i].dr)
            drum_bar_set(p, SCN[i].dr, s, SCN[i].ds);
    }
    kfxm.sck[g] = scn_find(i, 0u);
    kfxm.scb[g] = scn_find(i, 1u);
    pl_own_put(g, scn_find(i, 2u));
}
static void fact_scenes(void)            /* P1-P8 */
{
#if MS_FACT
    uint32_t i;
    for (i = 0u; i < 8u; i++)
        scn_put(i, i);
    if (kfxm.scb[0])
        set.brk = (uint8_t)(kfxm.scb[0] - 1u);   /* (P1 in: its break, its kick with fact_kicks; THE BREAK plays, P2's JUNGLE behind the BSQ key) */
    set2.pl_cur = (uint8_t)pl_own_get(1u);
    pl_bare = 1u;
    set2.pl_off = 2u;                    /* (the BSQ key's switch on; THE BREAK in, as a SAVE notes it) */
#endif
}
static void fact_drops(void)             /* DROP 1-8 (SPEC 4.3), eight that differ, in dm_put's order: BARS, PATTERN, its BREAK, CRASH, BUILD KICK, ROLL,
                                          * SWEEP, RISER (half of what is shown), GAP, its KICK, BREAK in the build, GAP KEEPS; NEXT sure to land */
{
#if MS_FACT
    static const uint8_t D[NDROPS][DM_N] = {
        {3u, 0u, 0u, 100u, 0u, DS_SNARE, 0u, 50u, 4u, AKICK_TAG, 0xE9u, DM_NEXT | 1u},
        {1u, DROP_SAME, 0u, 0u, 0u, DS_STUTTER, 2u, 0u, 2u, AKICK_TAG, 0xE5u, DM_NEXT},
        {2u, 0u, 0u, 100u, 0u, DS_KICK, 1u, 30u, 4u, AKICK_TAG, 0xE0u, DM_NEXT | 3u},
        {4u, 0u, 0u, 100u, 0u, DS_BOTH, 0u, 80u, 5u, AKICK_TAG, 0xE9u, DM_NEXT | 1u},
        {3u, 0u, 0u, 100u, 0u, DS_SWEEP, 0u, 0u, 3u, AKICK_TAG | 18u, 0xE1u, DM_NEXT | 2u},
        {2u, 0u, DBRK_NEXT, 100u, 0u, DS_SNARE, 2u, 100u, 0u, AKICK_TAG, 0xE0u, DM_NEXT},
        {3u, DROP_SAME, 0u, 100u, 0u, DS_STUTTER, 1u, 50u, 1u, AKICK_TAG, 0xE0u, DM_NEXT | 3u},
        {1u, 0u, 0u, 50u, 0u, DS_RANDOM, 3u, 50u, 3u, AKICK_TAG, 0xE9u, DM_NEXT},
    };
    memcpy(steps.dm, D, sizeof D);
    steps.dsel = 0u;                     /* (DROP 1 the one in hand) */
    steps.dtag = DM_TAG;
    dm_get(steps.dm[0]);
#endif
}
static void fact_chains(uint32_t at, const uint8_t *c)   /* the scenes' two chains, on chains c[0] and c[1] (8: none), the eight from pattern `at` on:
                                          * P1 P3 P1 P4 twice, then a drop into the other (the next one, else round); P2 P6 P2 P5, round */
{
#if MS_FACT
    static const uint8_t C[2][4] = {{1u, 3u, 1u, 4u}, {2u, 6u, 2u, 5u}};
    uint32_t i, j;
    for (i = 0u; i < 2u; i++)
        if (c[i] < 8u) {
            for (j = 0u; j < 4u; j++)
                set2.chn[c[i]][j] = (uint8_t)(at + C[i][j]);
            kfxm.cth[c[i]] = 0u;         /* (THEN: LOOP) */
        }
    if (c[1] < 8u && chain_follow(c[0]) == (int32_t)c[1])
        kfxm.cth[c[0]] = 6u;             /* (X2 DROP) */
#endif
}
/* ---- READY SCENES (RESET; SPEC 2.8, 4.2): the eight and their chains beside what a player has, in places nobody wrote. Like the other items it
 * writes no save by itself: SAVE or AUTO SAVE does, a restart before that gives everything back ---- */
static uint32_t rdy_at(uint8_t *c)       /* the first of the first eight patterns together, by eights, with nothing in them and that no chain and no
                                          * drop names: 0, 8 .. 56, NPAT_ALL none; c: the first two chains with nothing in them, 8 none */
{
    uint32_t i, j, v, m = 0u;            /* (a bit an eight: somebody's) */
    c[0] = c[1] = 8u;
    pfull[set.pgrp % NGRP] = pat_scan(pats.p);
    for (i = 0; i < NPAT_ALL; i++)
        m |= (uint32_t)(pat_wrote(i) != 0) << (i >> 3);
    for (i = 8u; i--;) {
        if (!chain_count(i))
            c[1] = c[0], c[0] = (uint8_t)i;
        for (j = 0; j < 9u; j++) {       /* (a chain's eight, then DROP 1 + i's PATTERN) */
            v = j < 8u ? set2.chn[i][j] : steps.dm[i][1];
            if (v && v <= NPAT_ALL)
                m |= 1u << ((v - 1u) >> 3);
        }
    }
    if (set.drop_after && set.drop_after <= NPAT_ALL)
        m |= 1u << ((set.drop_after - 1u) >> 3);
    for (i = 0; m >> i & 1u; i++)
        ;
    return i * 8u;
}
static void rdy_text(char *t)            /* ("TO P9-P16, C2, C3") */
{
    uint8_t c[2];
    uint32_t at = rdy_at(c), i;
    t[0] = 0;
    if (at >= NPAT_ALL)
        return;
    text_cat(t, RS_TO "P");
    int_text((int32_t)at + 1, t + text_n(t));
    text_cat(t, "-P");
    int_text((int32_t)at + 8, t + text_n(t));
    for (i = 0; i < 2u && c[i] < 8u; i++) {
        text_cat(t, ", ");
        chain_name(t + text_n(t), 0, c[i]);
    }
}
#if FACT_KM2
#define RDY_N (sizeof(kick_t) - 4u + KS_N + sizeof(kick_lab_t) + 7u + sizeof kfxm.k[0] + sizeof(kick_x2_t) + sizeof(kick_px_t) + sizeof(kick_wr_t) + \
               sizeof(kick_ps_t) + sizeof(kick_wv_t) + sizeof(kick_me_t) + sizeof(kick_src_t))
static void rdy_mem(uint32_t k, uint8_t *b, int back)   /* kick k as its memory has it, all of its sound but its level (not the one playing), into b, or b back there */
{
    uint8_t *const at[] = {(uint8_t *)kmem_at(k), (uint8_t *)ksmem_at(k), (uint8_t *)klmem_at(k), kx_at(k) + 2, (uint8_t *)&kfxm.k[k],
                           (uint8_t *)kx2_at(k), (uint8_t *)kpx_at(k), (uint8_t *)&set2.kwr[k], (uint8_t *)&set2.kps[k], (uint8_t *)kwv_at(k),
                           (uint8_t *)kme_at(k), (uint8_t *)k2_at(k)};
    static const uint8_t n[] = {sizeof(kick_t) - 4u, KS_N, sizeof(kick_lab_t), 7u, sizeof kfxm.k[0], sizeof(kick_x2_t), sizeof(kick_px_t),
                                sizeof(kick_wr_t), sizeof(kick_ps_t), sizeof(kick_wv_t), sizeof(kick_me_t), sizeof(kick_src_t)};
    uint32_t i;
    for (i = 0; i < sizeof n; b += n[i++])
        memcpy(back ? at[i] : b, back ? b : at[i], n[i]);
}
static int rdy_free(uint32_t k)          /* no pattern, no drop, no other kick's MORPH or STACK names kick k */
{
    uint32_t i, m = k + 1u, n = set.drop_kick == m || set.drop_accel == (AKICK_TAG | m);
    for (i = 0; i < NPAT_ALL; i++)
        n |= kfxm.sck[i] == m;
    for (i = 0; i < NDROPS; i++)
        n |= steps.dm[i][4] == m || steps.dm[i][9] == (AKICK_TAG | m);
    for (i = 0; i < KICK_MEMS; i++)
        n |= (kx_at(i)[7] && kx_at(i)[8] == k) || klmem_at(i)->src == m;
    return !n;
}
/* a scene's KICK 1 + k, one of MAKE's: 1 it is there. It is, or its memory is still as the first start of 0.9.138 left it and nobody asks for it: made
 * there. Else not a byte of it has moved, and the scene goes without. was: the kick to come back to */
static int rdy_kick(uint32_t k, uint32_t was)
{
    uint8_t a[RDY_N], b[RDY_N];
    kick_ps_t *ps = ag_ps(k);
    uint32_t i, away = k ^ 1u;
    uint8_t heard = ps->old[3], due = ps->old[5];   /* (AUTO GAIN's reading: no part of what it is) */
    int ok = 0;
    kick_mem_go(away);                   /* (the kick in hand put away: every one of them is in its memory) */
    rdy_mem(k, a, 0);
    for (i = 0; !ok && i < 2u && !mk_of(k); i++) {   /* (0 as a new FM-1's, 1 as 0.9.138's) */
        if (i) {
            kick_mem_go(k);
            kpre_is(kmem_pre(k));
            def_kfx();
        } else
            fact_kick(k);
        kick_mem_go(away);
        ps->old[3] = heard, ps->old[5] = due;
        rdy_mem(k, b, 0);
        ok = !memcmp(a, b, sizeof a);
        if (ok && i) {
            ok = k != was && rdy_free(k);
            if (ok) {
                fact_kick(k);
                kick_mem_go(away);
                rdy_mem(k, a, 0);
            }
            break;
        }
    }
    rdy_mem(k, a, 1);
    kick_mem_go(was);
    return ok;
}
#endif
static int fact_ready(void)              /* RESET, READY SCENES: 1 done; 0 it plays, there is no room, or the group left couldn't be saved: nothing written */
{
#if MS_FACT
    uint8_t c[2], sc[3];
    uint32_t i, at = rdy_at(c), was = set.kslot;
    if (playing_now() || at >= NPAT_ALL || !pat_go(at))
        return 0;
    ch_run = ch_pend = -1;               /* (as on the wheel: a pattern, no chain) */
    for (i = 0; i < 8u; i++) {
#if FACT_KM2
        int bare = SCN[i].mk && !rdy_kick(scn_find(i, 0u) - 1u, was);   /* (its kick isn't there: SAME) */
#else
        int bare = 0;
#endif
        scn_put(i, at + i);
        if (bare)
            kfxm.sck[at + i] = 0u;
    }
    (void)was;
    fact_chains(at, c);
    undo_idx = 0xFFu;                    /* (a pattern of before) */
    dx_lens();
    pat_apply();
    scene_get(at, sc);                   /* (the first of them in, GABBER, its scene with it, though it was the pattern in hand) */
    for (i = 0; i < 3u; i++)
        scene_in(i, sc[i]);
    set_dirty = 1u;
    ui.redraw = RG_ALL;
    return 1;
#else
    return 0;
#endif
}
static void fact_rest(void)
{
    set.novice = 0u;                     /* (one firmware, no mode, no question) */
    set.tempo_x10 = 1750u;
    set.auto_save = 1u;
    set.bkeys.bk[BK_VIEW] = 1u;          /* (PERFORM shows its sixteen slices: the long wave is black until something plays) */
    hint_put(1);                         /* (the six hints, none of them done) */
}
static void fact_all(void)
{
    static const uint8_t C12[2] = {0u, 1u};
    fact_kicks();
    fact_drums();
    fact_mix();
    fact_keys();
    fact_chaos();
    fact_look();
    fact_scenes();
    fact_drops();
    fact_chains(0u, C12);
    fact_rest();
}
#ifdef PLAT_HOST
/* ---- a scenario's ear on what leaves the FM-1 (host.c's CMD[] and PROBE[]) ----
 * outdb: how loud since PLAY, tenths of dB (0 a full scale's mean square). take N: what leaves from the next PLAY on is take N (1..48),
 * 16 s at most, heard as five bands every 23 ms; take 0: no more. takeoff, takeback: how far the last take is from take 1, from the one before; takegap: the two nearest of
 * all: tenths of dB from one moment to the same of the other, in the band they differ most in: 0 the same */
#ifndef PLAT_WEB
#define TK_N 48u
#define TK_FR 700u
static float tk[TK_N + 1u][TK_FR][5];
static uint32_t tk_n[TK_N + 1u], tk_at;   /* (its blocks of 1024 samples; the take being made, 0 none) */
static uint8_t tk_run;
static float host_sq, host_n;
static void host_out(const float *l, const float *r, uint32_t n, float g)   /* (the render's, its last word) */
{
    static const float C[4] = {0.0170f, 0.0554f, 0.1925f, 0.5095f};   /* (120, 400, 1500, 5000 Hz) */
    static float lp[4], e[5];
    static uint32_t c;
    static uint8_t was;
    brk_status_t st;
    uint32_t i, j;
    brk_status(&st);
    if (st.playing && !was) {
        host_sq = host_n = 0.0f;
        tk_run = tk_at != 0u;
        c = tk_n[tk_at] = 0u;
        memset(e, 0, sizeof e);
    }
    was = st.playing;
    for (i = 0; i < n; i++) {
        float a = l[i] * g, b = r[i] * g, x = 0.5f * (a + b), v = 0.0f;
        host_sq += a * a + b * b;
        for (j = 0; j < 5u; j++) {
            float y = v;
            if (j < 4u)
                lp[j] += (x - lp[j]) * C[j];
            v = j < 4u ? lp[j] : x;
            e[j] += (v - y) * (v - y);
        }
        if (++c % 1024u == 0u) {
            if (tk_run && tk_n[tk_at] < TK_FR) {
                for (j = 0; j < 5u; j++)
                    tk[tk_at][tk_n[tk_at]][j] = 3.0103f * brk_log2f_c(e[j] * (1.0f / 1024.0f) + 1e-8f);
                tk_n[tk_at]++;
            }
            memset(e, 0, sizeof e);
        }
    }
    host_n += 2.0f * (float)n;
}
static int tk_far(uint32_t a, uint32_t b)   /* (the band they differ most in) */
{
    uint32_t i, j, n = tk_n[a] < tk_n[b] ? tk_n[a] : tk_n[b];
    float m = 0.0f;
    for (j = 0; j < 5u; j++) {
        float d = 0.0f;
        for (i = 0; i < n; i++)
            d += brk_fabsf(tk[a][i][j] - tk[b][i][j]);
        m = d > m ? d : m;
    }
    return n ? (int)(m * 10.0f / (float)n + 0.5f) : 999;
}
#endif
static int fa_cmd(const char *cmd, const char *a, const char *b)
{
    (void)a, (void)b;
#ifndef PLAT_WEB
    if (!strcmp(cmd, "take")) {
        tk_run = 0u;
        tk_at = (uint32_t)atoi(a) % (TK_N + 1u);
        return 1;
    }
#endif
    return 0;
}
static int fa_probe(const char *name, int *v)
{
#ifndef PLAT_WEB
    uint32_t i, k;
    if (!strcmp(name, "outdb")) {
        *v = (int)floorf(30.103f * brk_log2f_c(host_sq / (host_n > 0.0f ? host_n : 1.0f) + 1e-10f) + 0.5f);
        return 1;
    }
    if (!strcmp(name, "takeoff") || !strcmp(name, "takeback")) {
        *v = tk_far(name[4] == 'o' || !tk_at ? 1u : tk_at - 1u, tk_at);
        return 1;
    }
    if (!strcmp(name, "takegap")) {
        for (*v = 999, i = 1u; i <= TK_N; i++)
            for (k = 1u; k < i; k++)
                if (tk_n[i] && tk_n[k] && tk_far(i, k) < *v)
                    *v = tk_far(i, k);
        return 1;
    }
#endif
    (void)name, (void)v;
    return 0;
}
#endif
