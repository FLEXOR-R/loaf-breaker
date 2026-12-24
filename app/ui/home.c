/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: HOME's four knobs, PERFORM's and KICKS': turned, and as shown (knob_turn's and knob_value's in main.c until 24 Dec 2026).
 * (Part of app.c's unity: included by main.c.) */

static void home_turn(int i, int32_t d)  /* the page's knob i turned */
{
    int k = EN_K1 + i;
    if (k == EN_K1 && ui.hkick) {    /* (18 Dec 2026, FLEXOR: KICKS's K1 LATCH, the white keys' rhythms kept) */
        kk_lat = (uint8_t)(d > 0);
        app_say("LATCH", kk_lat ? "ON: A KEY KEEPS PLAYING" : "OFF: WHILE HELD");
        ui.redraw |= RG_BLOCKS | RG_FOOT;
    } else if (k == EN_K1)           /* the gate: how much of every slice sounds (complexity: GENERATOR); the knob
                                      * function's own code (4 Dec 2026: back from OFF, its value) */
        selk_turn(SK_GATE, 0, d);
    else if (k == EN_K2 && ui.hkick) {   /* (18 Dec 2026, a TEST: KICKS, the keys' kicks on or off) */
        int32_t p = 0;
#if LB_CUSTOM                            /* (19 Dec 2026, FLEXOR: R KILL after REPLACE) */
        uint32_t c = kk_rkil() ? 5u : kk_mode;
        while (p < 5 && KK_ORD6[p] != c)
            p++;
        kx2.kkb_rsv[0] = (uint8_t)(KKM_TAG | KK_ORD6[clamp(p + (d > 0 ? 1 : -1), LB_NOBRK ? 1 : 0, 5)]);
#else
        while (p < 4 && KK_ORD[p] != kk_mode)   /* (FLEXOR: OFF, REPLACE, ADD, KEYS ONLY, CHAIN) */
            p++;
        kx2.kkb_rsv[0] = (uint8_t)(KKM_TAG | KK_ORD[clamp(p + (d > 0 ? 1 : -1), LB_NOBRK ? 1 : 0, 4)]);
#endif
        set_dirty = 1u;
        app_say("KICK KEYS",
#if LB_CUSTOM
                kk_rkil() ? "R KILL: KIL MUTES KEYS" :
#endif
                kk_mode == 1u ? "REPLACE WHILE HELD" : kk_mode == 2u ? "KEYS ONLY, NO SEQ" :
                kk_mode == 3u ? "ADDED TO THE SEQ" : kk_mode == 4u ? "CHAIN: 4 KEYS, BAR EACH" :
                "OFF: THE SLICES");
        ui.redraw |= RG_BLOCKS | RG_FOOT;
    } else if (k == EN_K2)           /* the break's DJ filter (LOAF BREAKER: a low-pass alone) */
        brk_flt_turn(d);             /* (LOAF BREAKER: a low-pass alone, pads.c) */
    else if (k == EN_K3)             /* GLOUPI BREAKS: the kick's own DJ filter (CHOPPAH: FX) */
        kick_flt_turn(d);            /* (LOAF BREAKER: SEQ's K2 the same) */
    else                             /* GLOUPI BREAKS: the kick's SUB decay (EDIT's; CHOPPAH: COMPLEXITY, on
                                      * GENERATOR alone now); 0.9.86: the knob function ARP › HOME K4 gives it */
    {
        if (LB_NOKICK && !sk_brk(home_k4()))   /* (LOAF BREAKER BREAK: none of the kick's) */
            return;
        sk_home = 1u;                /* (17 Dec 2026, FLEXOR: SUB DECAY there twice as fast, 4 % a detent (18 Dec: 2.5, 5 %, before)) */
        selk_turn(home_k4(), 0, d);
        sk_home = 0u;
    }
    changed();
}
static void home_value(int i, char *t)   /* knob i (0..3), as shown under its name */
{
    if (i == 0 && ui.hkick)          /* (18 Dec 2026: KICKS's K1) */
        text_cat(t, kk_lat ? "ON" : "OFF");
    else if (i == 0) {
        if (!set.gate || set.gate >= 100u)
            text_cat(t, "OFF");
        else {
            int_text(set.gate, t);
            text_cat(t, "%");
        }
    } else if (i == 2)               /* GLOUPI BREAKS: the kick's filter (SEQ's K2 the same) */
        kick_flt_text(t);
    else if (i == 1 && ui.hkick)     /* (18 Dec 2026: KICKS's K2) */
#if LB_CUSTOM
        text_cat(t, kk_rkil() ? "R KILL" : KK_NAME[kk_mode % 5u]);
#else
        text_cat(t, KK_NAME[kk_mode % 5u]);
#endif
    else if (i == 1)                 /* the break's DJ filter (LOAF BREAKER: a low-pass) */
        brk_flt_text(t);
    else if (!LB_NOKICK || sk_brk(home_k4()))   /* GLOUPI BREAKS: the kick's SUB decay; 0.9.86 ARP › HOME K4's function */
        selk_value(home_k4(), 0, t);
}
