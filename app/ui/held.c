/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: a black key held: the settings of what it switches, on its knobs, from any page (bk_more_*). (Part of app.c's unity: included by
 * main.c, where this code was until 24 Dec 2026.) */

/* (3 Dec 2026, FLEXOR: "quand je maintiens la touche noire de move de shred ... utiliser le knob K1 ... où que je sois
 * ... comme par exemple je peux naviguer dans le menu arp à partir de la touche noire, tous les paramètres où c'est
 * pertinent"): a black key held, the settings of what it switches on its knobs, from any page: DST DISTO, DRV DRIVE, SDR
 * SUB DRIVE, XSB X FREQ, PEQ the PRE EQ's three DB (the knob functions', selk_*), SPL HOME › SPLIT's B and bars, CHS
 * K3 / K4 CHAOS's AMOUNT and ROLLS, SHR SHRED's MOVE and EVERY, SCH / BSQ BRK SEQ's pattern and MIX (their pages' own
 * code, ui.chpg / ui.plane put back after) */
/* (4 Dec 2026) the sculpting keys held: d 0 the value into t, else a turn; through the pages' own code (ui.kpage put
 * back after: HARMONICS, DRIVE ENV, WRECK), selk's DISTO + (D+ DRIVE, TYPE, TAIL), a layer's LEVEL */
static void bk_kick_knob(int pad, int k, int32_t d, char *t)
{
    uint8_t pg = ui.kpage;
    int i = pad == BKF_HRM ? k : k == 3 ? (pad == BKF_DEN ? 2 : 3) : k;   /* (K4: the third or fourth setting) */
    if (pad == BKF_DPL) {
        if (d)
            selk_turn(4u, i, d);
        else
            selk_value(4u, i, t);
        return;
    }
#if LB_KM2                                /* (22 Dec 2026: PUNCH or HIT a mode: its own level, what is heard) */
    if ((pad == BKF_PNC && k2_mode(1u)) || (pad == BKF_CLK && k2_mode(2u))) {
        if (d)
            k2_turn(pad == BKF_PNC ? K2_P0 : K2_H0, d);
        else
            k2_value(pad == BKF_PNC ? K2_P0 : K2_H0, t);
        return;
    }
#endif
    if (pad >= (int)BKF_PNC) {
        kick_layer_t *l = &set.kick.l[KL_PUNCH + (pad - (int)BKF_PNC)];
        char v[12];
        if (d) {
            l->level = knob_f(l->level, d, 0.02f, 0.0f, 1.0f);
            changed_kick();
        }
        v[0] = 0;
        int_text((int32_t)(l->level * 100.0f + 0.5f), v);
        text_cat(v, "%");
        if (d)
            app_say(PAD_TITLE[pad], v);
        else {
            t[0] = 0;
            text_cat(t, v);
        }
        return;
    }
    ui.kpage = (uint8_t)(pad == BKF_HRM ? KP_HARM : pad == BKF_DEN ? KP_DENV : KP_WRECK);
    if (pad == BKF_WRK) {
        if (d)
            wr_turn(i, d);
        else
            wr_value(i, t);
    } else if (d)
        ps_turn(i, d);
    else
        ps_value(i, t);
    ui.kpage = pg;
}
static int bk_more(int pad, int k)
{
    switch (pad) {
    case BKF_DST: case BKF_DRV: case BKF_SDR: case BKF_XSB: return k == 0;
    case BKF_PEQ: case BKF_SPL: case BKF_MEQ: return k != 2;   /* (3 Dec 2026, FLEXOR: K3 left to the page, HOME's DRUM FLT) */
    case BKF_CHS: return k >= 2;
    case BKF_BRC: return k != 2;         /* (5 Dec 2026: K4 WHERE; K3 the page's, HOME's DRUM FLT) */
    case BKF_SCH: case BKF_PLY: return 1;
    case BKF_BTM: return k == 0;
    case BKF_HRM: case BKF_BMX: return 1;
    case BKF_SCR: case BKF_SCK: case BKF_PNC: case BKF_GRT: case BKF_CLK: return k == 0;
    case BKF_DPL: case BKF_WRK: case BKF_DEN: return k != 2;   /* (K3 the page's) */
#if LB_KM2
    case BKF_MOD: return k != 2;         /* (22 Dec 2026) */
    case BKF_AIR: return k == 0 || k == 3;
    case BKF_CRK: return k != 2;
    case BKF_RSB: return k == 0;
    case BKF_X2: case BKF_X4: case BKF_TRI: return k == 1;
#endif
    default: return 0;
    }
}
static int32_t bk_more_sk(int pad, int k)   /* (the knob function it stands for, SK_*; -1 none) */
{
    return pad == BKF_DST ? 3 : pad == BKF_DRV ? 5 : pad == BKF_SDR ? 21 : pad == BKF_XSB ? (int32_t)SK_XO :
           pad == BKF_PEQ ? (int32_t)SK_PRE + (k == 3 ? 2 : k) : pad == BKF_SCR ? 1 : pad == BKF_SCK ? 7 : -1;
}
static void bk_meq(int k, int32_t d, char *t)   /* (20 Dec 2026: MEQ held, K1 BAND, K2 GAIN, K4 FREQ: the page's code,
                                          * the key's switch left as it is) */
{
    uint8_t pg = ui.kpage;
    int i = k == 3 ? 2 : k;
    ui.kpage = (uint8_t)KP_MEQ;
    if (d)
        me_turn(i, d);
    else
        me_value(i, t);
    ui.kpage = pg;
}
#if LB_KM2
static int bk_k2(int pad, int k, int32_t d, char *t)   /* (22 Dec 2026: MOD, AIR, CRACK, X2 X4 TRI's ROLL SUB held: d 0
                                          * the value into t, else a turn; 0 not theirs) */
{
    uint32_t cr = pad == BKF_CRK;
    char v[12];
    if (pad == BKF_MOD || (pad >= (int)BKF_X2 && pad <= (int)BKF_TRI)) {
        uint32_t id = pad == BKF_MOD ? K2_MSUB + (uint32_t)(k == 3 ? 2 : k) : K2_ROLL;
        if (d)
            k2_turn(id, d);
        else
            k2_value(id, t);
        return 1;
    }
    if (pad == BKF_RSB) {                /* (its amount: the kick's own ROLL SUB when it has one, else the key's; the key
                                          * does the off: 5 at least) */
        kick_src_t *s = k2_at(set.kslot);
        if (d) {
            uint32_t r = s->roll ? s->roll : dx.rsa && dx.rsa <= 100u ? dx.rsa : 100u;
            *(s->roll ? &s->roll : &dx.rsa) = (uint8_t)clamp((int32_t)r + d * 5, 5, 100);
            dx.rs = RS_ON;
            changed_kick();
            set_dirty = 1u;
        }
        v[0] = 0;
        pct_text((float)k2_roll() * 0.01f, d ? v : t);
        if (d)
            app_say("ROLL SUB", v);
        return 1;
    }
    if (pad != BKF_AIR && !cr)
        return 0;
    if (d && k == 3)                     /* (LATCH: AIR's bit 0 on, CRACK's bit 1 off: on at first) */
        dx.airl = (uint8_t)((dx.airl & ~(1u << cr)) | ((uint32_t)(d > 0) ^ cr) << cr);
    else if (d && k == 1)                /* (CRACK's LENGTH) */
        dx.crkt = (uint8_t)(1 + clamp((int32_t)k2_crk_time() + d * 5, 0, 100));
    else if (d) {
        uint8_t *on = cr ? &k2_crk : &k2_air, n = (uint8_t)clamp((int32_t)(cr ? k2_crk_key() : k2_air_key()) + d * 5, 5, 100);
        *(cr ? &dx.crk : &dx.air) = n;
        if (*on)
            *on = n;
    } else if (k == 3)
        text_cat(t, (dx.airl >> cr & 1u) ^ cr ? "ON" : "OFF");
    else if (k == 1)
        ms_text(40.0f * brk_exp2f_c((float)k2_crk_time() * 0.0332193f), t);
    else
        pct_text((float)(cr ? k2_crk_key() : k2_air_key()) * 0.01f, t);
    if (d) {
        v[0] = 0;
        (void)bk_k2(pad, k, 0, v);
        app_say(k == 3 ? "LATCH" : k ? "LENGTH" : BKF_LONG[pad], v);
        changed_kick();
        set_dirty = 1u;
    }
    return 1;
}
#endif
static void bk_more_value(int pad, int k, char *t)
{
    int32_t f = bk_more_sk(pad, k);
    uint8_t pg = ui.chpg, pl = ui.plane;
    t[0] = 0;
#if LB_KM2
    if (bk_k2(pad, k, 0, t))
        return;
#endif
    if (f >= 0) {
        selk_value((uint32_t)f, 0, t);
        return;
    }
    if (pad >= (int)BKF_DPL && pad <= (int)BKF_CLK) {   /* (4 Dec 2026: the sculpting keys' settings, their pages' code) */
        bk_kick_knob(pad, k, 0, t);
        return;
    }
    if (pad == BKF_HRM) {
        bk_kick_knob(pad, k, 0, t);
        return;
    }
    if (pad == BKF_MEQ) {
        bk_meq(k, 0, t);
        return;
    }
    if (pad == BKF_BMX)
        bmx_value(k, t);                 /* (5 Dec 2026: MIX › BRK MIX's) */
    else if (pad == BKF_BTM)
        hset_value(3, t);                /* (4 Dec 2026: BREAK TIME) */
    else if (pad == BKF_SPL)
        split_value(k == 0 ? 1 : k == 1 ? 4 : 5, t);   /* (K1 BREAK B, K2 BAR OF A, K4 BAR OF B) */
    else if (pad == BKF_CHS) {
        ui.chpg = 0u;
        chaos_value(k == 2 ? 0 : 1, t);
    } else if (pad == BKF_BRC) {
        ui.chpg = 0u;
        chaos_value(k == 0 ? 2 : 4, t);
    } else if (k == 0)
        pl_name(set2.pl_cur, t);
    else {
        ui.chpg = 3u;
        ui.plane = (uint8_t)PL_MIX;
        poly_value(k == 1 ? 2 : k == 2 ? 0 : 1, t);   /* (MIX: K1 VARY, K2 GAPS, K3 PICK) */
    }
    ui.chpg = pg;
    ui.plane = pl;
}
static void bk_more_turn(int pad, int k, int32_t d)
{
    int32_t f = bk_more_sk(pad, k);
    uint8_t pg = ui.chpg, pl = ui.plane;
#if LB_KM2
    if (bk_k2(pad, k, d, 0)) {
        ui.redraw |= RG_FOOT;
        return;
    }
#endif
    if (f >= 0) {
        xo_key = pad == BKF_XSB;         /* (9 Dec 2026: XSB's K1 down to OFF too) */
        selk_turn((uint32_t)f, 0, d);
        xo_key = 0u;
        ui.redraw |= RG_FOOT;
        return;
    }
    if (pad == BKF_HRM || (pad >= (int)BKF_DPL && pad <= (int)BKF_CLK)) {
        bk_kick_knob(pad, k, d, 0);
        ui.redraw |= RG_FOOT;
        return;
    }
    if (pad == BKF_MEQ) {
        bk_meq(k, d, 0);
        ui.redraw |= RG_FOOT;
        return;
    }
    if (pad == BKF_BMX)
        bmx_turn(k, d);
    else if (pad == BKF_BTM)
        hset_turn(3, d);
    else if (pad == BKF_SPL)
        split_turn(k == 0 ? 1 : k == 1 ? 4 : 5, d);
    else if (pad == BKF_CHS) {
        ui.chpg = 0u;
        chaos_turn(k == 2 ? 0 : 1, d);
    } else if (pad == BKF_BRC) {
        ui.chpg = 0u;
        chaos_turn(k == 0 ? 2 : 4, d);
    } else if (k == 0)
        poly_preset_turn(d > 0 ? 1 : -1);
    else {
        ui.chpg = 3u;
        ui.plane = (uint8_t)PL_MIX;
        poly_turn(k == 1 ? 2 : k == 2 ? 0 : 1, d);   /* (its own say: VARY, GAPS, PICK) */
    }
    ui.chpg = pg;
    ui.plane = pl;
    ui.redraw |= RG_FOOT;
}
/* (3 Dec 2026) KIL's LINK TO: the chain applied again as KIL takes the kicks out or brings them back (a bypass, not a
 * setting: nothing to save) */
static void kil_link_poll(void)
{
    uint8_t want = kil_link_now();
    if (want != kil_linked || (kick_hold && kil_what() != KIL_DRUMS) != bmix_kq) {   /* (and BREAK MIX's ACTIVE) */
        apply_fx = 1u;
        foot_dirty = 1u;
    }
}
