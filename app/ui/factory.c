/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: what a new FM-1 has in it, and one after RESET ALL (24 Dec 2026): over the defaults, which stay 0.9.138's
 * (settings_defaults, bk_defaults: what an older save is completed with, and the simulator's start). A function an object.
 * (Part of app.c's unity.) */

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
static void fact_rest(void)
{
    set.novice = 0u;                     /* (one firmware, no mode, no question) */
    set.tut = 0x80u;                     /* (the hints, none of them done: hint_frame) */
}
static void fact_set(void)               /* the settings' part: before settings_apply */
{
    fact_drums();
    fact_mix();
    fact_keys();
    fact_rest();
}
