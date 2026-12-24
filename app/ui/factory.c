/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: what a new FM-1 has in it, and one after RESET ALL (24 Dec 2026): over the defaults, which stay 0.9.138's
 * (settings_defaults, bk_defaults: what an older save is completed with, and the simulator's start). A function an object, each
 * filled by the step that knows it (SPEC 4.1); RESET's items call the ones they name. They write what is saved, nothing else: whoever
 * calls them applies it (settings_apply, pat_apply, split_push, break_ask). (Part of app.c's unity.) */

static void fact_kicks(void) {}          /* KICK 12-20 and the kick playing (S2) */
static void fact_drums(void) { drum_kits(); }   /* the snare's, the hat's and the clap's ten memories: KIT 1-10 (perc.c) */
static void fact_mix(void)               /* the FX chain's slots, all off: DRIVE CRUNCH EQ COMP, FLEXOR's MAGIC EQ and MAGIC MBC in them */
{
#if MFX_LAY
    static const uint8_t CH[BRK_FX_SLOTS] = {FXT_DRIVE, FXT_CRUNCH, FXT_EQ, FXT_MBCOMP};
#else                                    /* (0.9.138's) */
    static const uint8_t CH[BRK_FX_SLOTS] = {FXT_CRUNCH, FXT_FILTER, FXT_FLANGER, FXT_RING};
#endif
    uint32_t k;
    for (k = 0; k < BRK_FX_SLOTS; k++) {
        brk_fx_slot_defaults(&set.fx.slot[k], CH[k]);
        brk_mbc_defaults(&set.mbc[k]);
        brk_fxx_defaults(&set.fxx[k], CH[k]);
    }
#if MFX_LAY
    eq_magic_preset(&set.fx.slot[2], &set.fxx[2]);
    mb_magic_preset(&set.fx.slot[3], &set.mbc[3]);
#endif
}
static void fact_keys(void) { set.bkeys.bk[1] = BKP_FLEXOR; }   /* the black keys: FLEXOR LAYOUT */
/* P1-P8; only_empty: over a player's own save, the first eight patterns with nothing in them (READY SCENES, S6) */
static void fact_scenes(int only_empty)
{
#if MS_FACT
    /* the kick's rhythm in bars 1 and 2 (KR_MASK's 15), the kick, the break, the BRK SEQ pattern (1 + its code; 0 none). P2 is the SPEC's own,
     * JUNGLE (it was P1's double, and TURN PRESETS, ANOTHER TRACK, on a new FM-1 changed nothing at its first detent) */
    static const uint8_t F[7][5] = {{9u, 9u, 2u, 1u, 19u}, {0u, 14u, 7u, 2u, 17u}, {6u, 7u, 3u, 3u, 0u}, {12u, 12u, 5u, 4u, 19u},
                                    {10u, 11u, 8u, 5u, 0u}, {1u, 14u, 4u, 2u, 21u}, {4u, 5u, 9u, 3u, 18u}};
    uint32_t i;
    pats.p[0].lane[LANE_KICK] = pats.p[0].kick2 = KR_MASK[0];   /* (P1 plays at once: KICK 1 on every beat, until S6's own) */
    kfxm.sck[0] = 1u;
    if (!only_empty && set.kslot) {      /* (and its kick is in, whole: set.kslot alone changes no sound) */
        uint8_t d = set_dirty;
        kick_mem_go(0u);
        set_dirty = d;
    }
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
    fact_scenes(0);
    fact_drops();
    fact_chains(0);
    fact_rest();
}
