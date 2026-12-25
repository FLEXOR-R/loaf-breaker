/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: what a new FM-1 has in it, and one after RESET ALL (24 Dec 2026): over the defaults, which stay 0.9.138's
 * (settings_defaults, bk_defaults: what an older save is completed with, and the simulator's start). A function an object, each
 * filled by the step that knows it (SPEC 4.1); RESET's items call the ones they name. They write what is saved, nothing else: whoever
 * calls them applies it (settings_apply, pat_apply, split_push, break_ask). (Part of app.c's unity.) */

/* KICK 1-20 (24 Dec 2026): 1-11 the built-in ones; 12-20 nine that MAKE makes, FK their BASE << 4 | DIRT, 1 + their places in its lists
 * (tools/make_kicks.json). FLEXOR, 24 Dec: "s'il n'y a pas de sub et si ça gronde pas derrière [...] ça a pas trop d'intérêt": each one's
 * SUB is there up to the next kick and moves, at 160 and at 230 BPM, whole and with DRV DST PEQ XSB MEQ off; no two the same kick.
 * FL, by hand, is THIS KICK in dB: as loud as one another to AUTO GAIN's ear (LEVEL's bars: 1 dB apart at 170 BPM, 13 without it;
 * 1.5 to 3 at other tempos: TECHNO's and DOOMCORE's tails move with it) */
#define FACT_KM2 (LB_KM2 && LB_AG)
#if FACT_KM2
static void fact_kick(uint32_t k)        /* KICK 1 + k as it came, in hand: its volume, FX1, FX2 and knobs' functions kept (RESET, THIS KICK) */
{
    static const uint8_t FK[9] = {0x4Au, 0x7Bu, 0x39u, 0x59u, 0x9Au, 0xA5u, 0xBAu, 0xC4u, 0x8Au};
    static const uint8_t FR[9] = {82, 87, 80, 83, 86, 81, 76, 86, 85};   /* how loud AUTO GAIN hears them (170 and 230 BPM; ag_made's, as good
                                          * as heard until each has played: LEVEL's twenty bars there, AUTO GAIN right at once) */
    static const int8_t FL[KICK_MEMS] = {6, -5, 5, -4, -4, 1, -4, 1, -4, -4, 1, -4, -6, -3, -5, -6, -3, -1, -6, -5};
    kick_mem_go(k);
    kpre_is(kmem_pre(k));
    if (k > 10u) {
        ag_ps(k)->old[3] = 0u;           /* (its TRIM the pair's own, whatever was heard there) */
        mk_make(k, FK[k - 11u] >> 4, FK[k - 11u] & 15u);
        ag_ps(k)->old[1] += 12u;         /* (6 dB more into the first limiter, taken back below: the hit held, the SUB behind it nearer) */
        ag_ps(k)->old[3] = (uint8_t)(128u | FR[k - 11u]);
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
static void fact_look(void) { def_look(); }   /* the screen and the lights (S6: LIGHTS GLOW 7; RESET, KEYS AND KNOBS has them from here) */
/* P1-P8; only_empty: over a player's own save, the first eight patterns with nothing in them (READY SCENES, S6) */
static void fact_scenes(int only_empty)
{
#if MS_FACT
    /* the kick's rhythm in bars 1 and 2 (KR_MASK's 15), the kick, the break, the BRK SEQ pattern (1 + its code; 0 none). P2 is the SPEC's own,
     * JUNGLE (it was P1's double, and TURN PRESETS, ANOTHER TRACK, on a new FM-1 changed nothing at its first detent) */
    static const uint8_t F[7][5] = {{9u, 9u, 2u, 1u, 19u}, {0u, 14u, 7u, 2u, 17u}, {6u, 7u, 3u, 3u, 0u}, {12u, 12u, 5u, 4u, 19u},
                                    {10u, 11u, 8u, 5u, 0u}, {1u, 14u, 4u, 2u, 21u}, {4u, 5u, 9u, 3u, 18u}};
    uint32_t i;
    pats.p[0].lane[LANE_KICK] = pats.p[0].kick2 = KR_MASK[0];   /* (P1 plays at once: KICK 14, the one fact_kicks leaves in hand, on every
                                          * beat, until S6's own) */
    kfxm.sck[0] = 14u;
    for (i = 0u; i < 7u; i++) {
        pat_t *p = &pats.p[1u + i];
        p->lane[LANE_KICK] = KR_MASK[F[i][0]];
        p->kick2 = KR_MASK[F[i][1]];
        kfxm.sck[1u + i] = F[i][2];
        kfxm.scb[1u + i] = F[i][3];
        pl_own_put(1u + i, F[i][4] - 1u);
    }
#endif
    (void)only_empty;
}
static void fact_drops(void)             /* DROP 1-8 (S6); their NEXT sure to land on something (drop_lands) */
{
    uint32_t n;
    for (n = 0; n < NDROPS; n++)
        steps.dm[n][11] |= DM_NEXT;
}
static void fact_chains(int only_empty)  /* C1, C2; only_empty: the first two with nothing in them */
{
#if MS_FACT
    static const uint8_t C[2][4] = {{2u, 3u, 2u, 4u}, {5u, 6u, 5u, 7u}};
    uint32_t i, k;
    for (i = 0u; i < 2u; i++) {
        for (k = 0u; k < 4u; k++)
            set2.chn[i][k] = C[i][k];
        kfxm.cth[i] = 6u;                /* (X2 DROP: the two in turn) */
    }
#endif
    (void)only_empty;
}
static void fact_rest(void)
{
    set.novice = 0u;                     /* (one firmware, no mode, no question) */
    hint_put(1);                         /* (the six hints, none of them done) */
}
static void fact_all(void)
{
    fact_kicks();
    fact_drums();
    fact_mix();
    fact_keys();
    fact_chaos();
    fact_look();
    fact_scenes(0);
    fact_drops();
    fact_chains(0);
    fact_rest();
}
