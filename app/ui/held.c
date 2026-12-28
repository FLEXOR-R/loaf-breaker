/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: a key held: the settings of what a black key switches, on its knobs, from any page (bk_more_*); a key pressed
 * (held_press), a knob turned (held_turn), the foot's cards (held_foot), white keys, key 16 of KICKS, KIL, X2 X4 TRI and the pads with
 * them. (Part of app.c's unity: included by main.c, where this code was until 24 Dec 2026.) */

/* (3 Dec 2026, FLEXOR: "quand je maintiens la touche noire de move de shred ... utiliser le knob K1 ... où que je sois
 * ... comme par exemple je peux naviguer dans le menu arp à partir de la touche noire, tous les paramètres où c'est
 * pertinent"): a black key held, the settings of what it switches on its knobs, from any page: DST DISTO, DRV DRIVE, SDR
 * SUB DRIVE, XSB X FREQ, PEQ the PRE EQ's three DB (the knob functions', selk_*), SPL HOME › SPLIT's B, bars and B PITCH, CHS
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
            app_say(BKF_LONG[pad], v);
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
    case BKF_BRC: return k != 2;         /* (5 Dec 2026: K4 LANDS; K3 the page's, HOME's DRUM FLT) */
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
        if (d) {
            if (pad == BKF_MOD)          /* (its own key held, a mode turned: heard) */
                kpx_at(set.kslot)->xoff2 &= (uint8_t)~KO2_MOD;
            k2_turn(id, d);
        } else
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
#if LB_MYK                               /* (28 Dec 2026: the amount, its key off or not: 0% while the knob moved it) */
        pct_text((float)(s->roll ? s->roll : dx.rsa && dx.rsa <= 100u ? dx.rsa : 100u) * 0.01f, d ? v : t);
#else
        pct_text((float)k2_roll() * 0.01f, d ? v : t);
#endif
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
        split_value(k == 0 ? SPT_B : k == 1 ? SPT_BARS : SPT_PITCH, t);
    else if (pad == BKF_CHS) {
        ui.chpg = 0u;
        chaos_value(k == 2 ? CHK_CHAOS : CHK_ROLLS, t);
    } else if (pad == BKF_BRC) {
        ui.chpg = 0u;
        chaos_value(k == 0 ? CHK_FILL : k == 1 ? CHK_EVERY : CHK_LANDS, t);
    } else if (k == 0)
        pl_name(pl_in(), t);
    else {
        ui.chpg = 3u;
        ui.plane = (uint8_t)PL_MIX;
        poly_value(k == 1 ? 2 : k == 2 ? 0 : 1, t);   /* (MIX: K1 VARY, K2 GAPS, K3 PICK) */
    }
    ui.chpg = pg;
    ui.plane = pl;
}
static uint32_t bk_card(int pad, int k)  /* the page's card this key's knob k is: its line << 16 | its part, BRK SEQ's row << 8 | its knob; 0 none's */
{
    return pad == BKF_BMX ? (uint32_t)R_BX << 16 | 1u << 8 | (uint32_t)k :
           pad == BKF_SPL && k != 1 ? (uint32_t)R_ST << 16 | (k ? 3u : 1u) :   /* (BREAK B, B PITCH) */
           pad == BKF_CHS ? (uint32_t)R_CH << 16 | (uint32_t)(k == 2 ? CHK_CHAOS : CHK_ROLLS) :
           pad == BKF_BRC ? (uint32_t)R_CH << 16 | 2u << 8 | (uint32_t)k :   /* (FILL, EVERY, LANDS) */
           (pad == BKF_PLY || pad == BKF_SCH) && k ? (uint32_t)R_PL << 16 | (uint32_t)PL_MIX << 8 | (k == 1 ? 2u : k == 2 ? 0u : 1u) :   /* (PICK, VARY, GAPS) */
           0u;
}
static const char *on_page(uint32_t c, int32_t d)   /* such a card, its page not shown (a black key held, the Studio), turned d: as there, what refuses
                                          * it and what isn't heard said the same. The refusal, if any; d 0: only that */
{
    uint32_t r = c >> 16, p = c >> 8 & 255u;
    const char *w;
    pos_t was;
    pos_get(&was);
    pg_put(r, r == R_PL ? 0u : p);
    if (r == R_PL)
        ui.plane = (uint8_t)p;
    w = page_wait(c & 3u);
    if (d)
        (void)page_turn(c & 3u, d);
    pos_put(&was);
    return w;
}
static void bk_more_turn(int pad, int k, int32_t d)
{
    int32_t f = bk_more_sk(pad, k);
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
    if (pad == BKF_BTM)
        hset_turn(3, d);
    else if (pad == BKF_SPL && k == 1)
        split_turn(SPT_BARS, d);
    else if (!bk_card(pad, k))
        poly_preset_turn(d > 0 ? 1 : -1);
    else {
        if (pad == BKF_CHS)              /* (its own key held: heard; BSQ's, PLY's too) */
            chaos_on(0);
        else if (pad == BKF_SCH || pad == BKF_PLY)
            set2.pl_off &= (uint8_t)~1u;
        (void)on_page(bk_card(pad, k), d);
    }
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
/* A KEY HELD IS A PAGE TOO (24 Dec 2026; SPEC 3.3, 3.4). A line of HELD[] a key, or a family of them: its knobs' names (0: that knob
 * stays the page's), their values, their turns, and `why`, asked once as it goes down: the line for the foot when it does nothing (ui/words.c
 * WY_*), 0 when it does something. f: BKF_*; HK_SLICE + the slice, a white key; HK_16, HOME › KICKS's last one. Two keys held: each has
 * the knobs the one before it leaves, X2 X4 TRI, KIL, the white key, the black one pressed last; the card shown is the knob turned. */
#define HK_SLICE 100
#define HK_16 120
typedef struct {
    uint8_t f;
    const char *(*name)(int f, int k);
    void (*value)(int f, int k, char *t);
    void (*turn)(int f, int k, int32_t d);
    const char *(*why)(int f);
} held_t;
static const char *hk_slice_name(int f, int k) { (void)f; return KEYL ? SLX_KNOB[k] : KEY_KNOB[k]; }   /* (its loop, or its slice's effect) */
static void hk_slice_value(int f, int k, char *t)
{
    if (KEYL)
        slx_knob_value(f - HK_SLICE, k, t);
    else
        key_knob_value(f - HK_SLICE, k, t);
}
static void hk_slice_turn(int f, int k, int32_t d) { key_knob_turn(f - HK_SLICE, k, d); }
static const char *hk_16_name(int f, int k) { (void)f; return k == 2 ? 0 : K16_KNOB[k]; }   /* (18 Dec 2026: TIMING, REPEAT, PITCH) */
static void hk_16_value(int f, int k, char *t) { (void)f; k16_value((uint32_t)k, t); }
static void hk_16_turn(int f, int k, int32_t d) { (void)f; k16_turn((uint32_t)k, d); }
static void hk_kil_turn(int f, int k, int32_t d)
{
    (void)f;
    if (k) {                             /* (K2 MUTES: KICKS, DRUMS, ALL; K3 LINK FX; K4 LINK TO) */
        if (k == 1) {
            if (!MFX_NOKILW)
                kil_what_turn(d);
        } else if (MFX_NOKLINK)
            ;
        else if (k == 2)
            kil_lfx_turn(d);
        else
            kil_link_turn(d);
        return;
    }
    set.half_mt_off = (uint8_t)(d > 0 ? set.half_mt_off | 4u : set.half_mt_off & ~4u);   /* (LATCH: right on, held now: it stays
                                          * quiet; left off) */
    if (d > 0)
        kick_hold = 1u;
    set_dirty = 1u;
    app_say("KIL LATCH", d > 0 ? "ON" : "OFF");
    ui.redraw |= RG_FOOT;
}
static void hk_x2_turn(int f, int k, int32_t d)   /* (0.9.48: K1 LATCH, right on, left off; 0.9.55 X4, TRI; 22 Dec 2026: K2 ROLL SUB) */
{
    uint32_t q = (uint32_t)(f - (int)BKF_X2);
    uint8_t lb = (uint8_t)(8u << q);
#if LB_KM2
    if (k) {
        k2_turn(K2_ROLL, d);
        return;
    }
#endif
    (void)k;
    set.half_mt_off = (uint8_t)(d > 0 ? set.half_mt_off & ~lb : set.half_mt_off | lb);
    if (d > 0) {
        kick_x2 = (uint8_t)(kick_x2 | 1u << q);
        x2_solo(q);
    }
    set_dirty = 1u;
    app_say(q == 0u ? "X2 LATCH" : q == 1u ? "X4 LATCH" : "TRI LATCH", d > 0 ? "ON" : "OFF");
    ui.redraw |= RG_FOOT;
}
/* why black key f, just pressed, does nothing (24 Dec 2026), from what its own code tests; 0: it does something */
static const char *no_kick_why(void)     /* (no kick in the pattern playing, nor a rhythm of KICK KEYS over it) */
{
    static char t[24];                   /* (NO KICK IN P5: SEQ; foot_say keeps its address) */
    const pat_t *p = pat_now();
    uint32_t b;
    for (b = 0; b < 4u; b++)
        if (kick_bar(p, b))
            return 0;
    if (kick_rhy | kick_rtri | kick_rcn | k16_rep)
        return 0;
    t[0] = 0;
    text_cat(t, WY_KICK);
    int_text((int32_t)pat_cur() + 1, t + text_n(t));
    text_cat(t, WY_KICK2);
    return t;
}
static const char *pad_mute_why(int f)
{
    const uint32_t s = set.kslot % KICK_MEMS, bp = set2.pl_cur % PL_WHEEL, e = arpk_fx(arpk_focus());
    const kick_px_t *x = kpx_at(s);
    const kick_me_t *m = kme_at(s);
    const kick_t *k = &set.kick;
#if LB_KM2
    const kick_src_t *q = k2_at(s);
    if (f == BKF_MOD)
        return q->sub || q->punch || q->hit ? 0 : WY_MOD;
    if (f == BKF_SCR && (q->sc[0] || q->sc[1] || q->sc[2]))   /* (its HIT, FADE and TAME are heard with AMOUNT at OFF) */
        return 0;
    if (f == BKF_AIR || f == BKF_CRK || f == BKF_RSB)
        return no_kick_why();
#endif
    switch (f) {
    case BKF_DRV: return k->intensity > 0.005f ? 0 : WY_DRV;
    case BKF_DST: return KICK_TERROR(k) ? 0 : WY_DST;
    case BKF_SDR: return k->l[KL_SUB].fa > 0.005f ? 0 : WY_SDR;
    case BKF_SCR: return KICK_TERROR2(k) ? 0 : WY_SCR;
    case BKF_WRK: return set2.kwr[s].type && set2.kwr[s].mix ? 0 : WY_WRK;
    case BKF_XSB: return x->xo ? 0 : WY_XSB;
    case BKF_PEQ: return x->eq_g[0] || x->eq_g[1] || x->eq_g[2] ? 0 : WY_PEQ;
    case BKF_MEQ: return m->g[0] || m->g[1] || m->g[2] || m->g[3] ? 0 : WY_MEQ;
    case BKF_KIL:                        /* (the drums muted too, an effect that goes with it: it does something) */
        if (kil_what() != KIL_KICKS || (!MFX_NOKLINK && kil_link_n() && fx_ty(kil_link_n() - 1u)))
            return 0;
        /* fall through */
    case BKF_X2: case BKF_X4: case BKF_TRI: return no_kick_why();
    case BKF_SCH: case BKF_PLY: return bp < PL_PATS && pl_empty(&set2.pl[bp], &set2.plx[bp]) ? WY_BSQ : 0;
    case BKF_CHS: return kx2.chaos[0] || kx2.chaos[1] || kx2.chaos[2] ? 0 : WY_CHS;   /* ([1] MATH: a style's, heard) */
    case BKF_BRC: return set2.bc[2] == BC_EV_OFF ? WY_SHR2 : !set2.bc[1] || set2.bc[1] > BC_MAX[1] ? WY_SHR : 0;
    case BKF_BMX: return bmx_lv(0u) == 50u && bmx_lv(1u) == 50u && bmx_lv(2u) == 50u ? WY_BMX : 0;
    case BKF_KDR: case BKF_KSN: case BKF_KHH: case BKF_KCP: case BKF_SNR: case BKF_HAT: case BKF_CLP: {
        uint32_t d = f == BKF_KDR ? 3u : (uint32_t)f - (f < BKF_KDR ? BKF_SNR : BKF_KSN);   /* (PV_SNARE PV_HAT PV_CLAP; 3 the three) */
        float v = d < 3u ? perc_voice(d)->level : perc_voice(0u)->level + perc_voice(1u)->level + perc_voice(2u)->level;
        return LB_CUT_DRUMS || (set.perc.volume > 0.005f && v > 0.005f) ? 0 : WY_DRUMS;
    }
#if LB_FX2
    case BKF_ARP: {
        const char *w = ov_why(e);
        return set.ovl_pad & 32u ? WY_ARP : w == WY_ARP0 ? WY_ARP2 : w;
    }
#else
    case BKF_ARP: return set.ovl_pad & 32u ? WY_ARP : ov_amt(e) ? 0 : WY_ARP2;
#endif
#if LB_TRK
    case BKF_TRK: return kbrk_hold ? WY_KBR : 0;
#endif
    case BKF_MOT: return !LB_CUT_MOTION && mo_of() ? 0 : WY_MOT;
    default: return 0;
    }
}
static const held_t HELD[] = {
    {HK_SLICE, hk_slice_name, hk_slice_value, hk_slice_turn, 0},
    {HK_16, hk_16_name, hk_16_value, hk_16_turn, 0},
    {BKF_KIL, pad_knob_name, pad_knob_value, hk_kil_turn, pad_mute_why},
    {BKF_X2, pad_knob_name, pad_knob_value, hk_x2_turn, pad_mute_why},   /* (X4 and TRI too) */
    {0xFFu, pad_knob_name, pad_knob_value, pad_knob_turn, pad_mute_why},   /* (every other black key: pads.c PAD_KNOB) */
};
static const held_t *held_at(int f)
{
    uint32_t i, q = f >= HK_16 ? HK_16 : f >= HK_SLICE ? HK_SLICE : f >= (int)BKF_X2 && f <= (int)BKF_TRI ? (uint32_t)BKF_X2 : (uint32_t)f;
    for (i = 0; i < sizeof HELD / sizeof HELD[0] - 1u && HELD[i].f != q; i++)
        ;
    return &HELD[i];
}
/* the n-th of the keys held that may have knobs, -1 none; foot: whose cards are up (a white key's after KEY_SHOW_MS or a turn, a black
 * one's with its picture or in its place), else whose knobs turn */
static int held_nth(uint32_t n, int foot)
{
    int w;
#if LB_MYK
    if (n - 2u > 1u && my_free())        /* (MY KEYS' PERFORM: PERFORM's four, whatever white key is down) */
        return -1;
#endif
    if (foot && ui.lfo_hold)             /* (LFO held: K1-K4 are the four levels, whatever key is down: no card of the key's) */
        return -1;
    if (n < 2u)
        return !n && ui.x2_focus ? (int)BKF_X2 + (ui.x2_focus - 1) % 3 : n && ui.kil_focus ? (int)BKF_KIL : -1;
    if (n == 2u)
#if LB_MYK                               /* (28 Dec 2026: a MY KEYS key that is ONE KICK: its knobs on KICKS, ASSIGN and SETTINGS alone, PERFORM's four stay) */
        return k16_down && (kick_keys_page() || (pg_row() == R_MY && !my_pf())) ? HK_16 : -1;
#else
        return k16_down ? HK_16 : -1;
#endif
    w = foot ? ui.shown - 100 : key_tuned();
    if (n == 3u)
        return w >= 0 ? HK_SLICE + w : -1;
#if LB_MYK
    if (ui.pad_focus < 0 && my_hset())   /* (MY KEYS, SETTINGS, a BLACK KEYS key in hand: its function's four, as while it is held) */
        return (int)my_bk(my_hand);
#endif
    return !foot ? ui.pad_focus : ui.shown < 100 ? (int)foot_pad() : -1;
}
static int held_key(int foot)            /* the one key held, -1 none */
{
    uint32_t n;
    int f = -1;
    for (n = 0; n < 5u && f < 0; n++)
        f = held_nth(n, foot);
    return f;
}
static int held_knob(uint32_t k, int foot)   /* the key held that has knob k, -1: the page's */
{
    uint32_t n;
    for (n = 0; n < 5u; n++) {
        int f = held_nth(n, foot);
        if (f >= 0 && held_at(f)->name(f, (int)k))
            return f;
    }
    return -1;
}
static void held_press(uint32_t kdn, uint32_t now)   /* (the keys just pressed: input's in main.c until 24 Dec 2026). (3 Dec 2026, FLEXOR: "quand
                                          * je maintiens la touche noire ... utiliser le knob K1 ... où que je sois ... tous les paramètres où
                                          * c'est pertinent"): the keys a press switches, held: their settings on the knobs (bk_more_*) */
{
    static const uint8_t HF[21u + 4u * LB_KM2] = {BKF_DST, BKF_DRV, BKF_SDR, BKF_XSB, BKF_PEQ, BKF_SPL, BKF_BRC, BKF_SCH, BKF_PLY,
                                   BKF_BTM, BKF_HRM, BKF_SCR, BKF_SCK, BKF_DPL, BKF_WRK, BKF_DEN, BKF_PNC,
                                   BKF_GRT, BKF_CLK, BKF_BMX, BKF_MEQ
#if LB_KM2
                                   , BKF_MOD, BKF_AIR, BKF_CRK, BKF_RSB
#endif
                                   };
    uint32_t i;
    for (i = 0; i < 21u + 4u * LB_KM2; i++)
        if (kdn & PAD_BIT(HF[i])) {
            ui.pad_focus = (int8_t)HF[i];
            ui.pad_since = now;
            ui.redraw |= RG_FOOT;
        }
#if LB_MYK
    for (i = 0; i < 27u; i++)            /* (a black key that does nothing says why, once a press; MY KEYS' white ones too) */
        if (kdn >> (i < 11u ? BK[i] : WK[i - 11u]) & 1u && (i < 11u || my_bf[i - 11u])) {
            int f = i < 11u ? (int)bk_fn_shown(i) : my_bf[i - 11u] - 1;
#else
    for (i = 0; i < 11u; i++)            /* (a black key that does nothing says why, once a press) */
        if (kdn >> BK[i] & 1u) {
            int f = (int)bk_fn_shown(i);
#endif
            const char *w = held_at(f)->why(f);
            if (w) {
                foot_say(w);
                ui.msg_until = 0u;       /* (and no DRIVE ON over it: what it switched isn't heard) */
                ui.redraw |= RG_HEAD;    /* (28 Dec 2026: stopped, nothing else took away what a knob had just said there) */
            }
        }
}
static int held_turn(int k, int32_t d)   /* (knob k turned: 1 a key held had it; 0 the page's) */
{
    int f = held_knob((uint32_t)(k - EN_K1), 0);
    if (f < 0)
        return 0;
#if LB_MYK
    if (!bk_knobs_held() && my_hset()) {   /* (MY KEYS, SETTINGS, nothing down: a LATCH put on there holds nothing by itself) */
        uint8_t h = kick_hold, x = kick_x2, b = kbrk_hold, rs = dx.rs, *o = &kpx_at(set.kslot)->xoff2, m = *o;
        uint32_t c = bk_card(f, k - EN_K1);
        if (c)                           /* (28 Dec 2026: nor does a turn switch on what its key has off, as it does with a finger on it: CHAOS, BRK SEQ, their
                                          * page's own turn; the kick's modes and ROLL SUB, put back) */
            (void)on_page(c, d);
        else
            held_at(f)->turn(f, k - EN_K1, d);
        kick_hold = h, kick_x2 = x, kbrk_hold = b, *o = m;
        if (dx.rs == RS_ON)
            dx.rs = rs;
        return 1;
    }
#endif
    held_at(f)->turn(f, k - EN_K1, d);
    return 1;
}
static int held_foot(uint32_t i, char *t)   /* (the foot's card i: 1 a key's held, drawn; 0 the page's; t: room for its value) */
{
    int f = held_knob(i, 1);
    if (f < 0)
        return 0;
    t[0] = 0;
    held_at(f)->value(f, (int)i, t);
    fc_dim = bk_card(f, (int)i) && on_page(bk_card(f, (int)i), 0);   /* (nothing can move there: grey, as on its page) */
    foot_card(i, held_at(f)->name(f, (int)i), C_HI, t, -1.0f, 0);
    fc_dim = 0u;
    return 1;
}
#ifdef PLAT_HOST
/* (host.c CMD[]) hcard K2 NAME: the card K2 shows of the key held (- : the page's own); hcard K2 NAME=VALUE; spaces as _ */
static int hk_cmd(const char *cmd, const char *a, const char *b)
{
    char t[48] = "-";
    uint32_t i;
    int f, bad;
    if (strcmp(cmd, "hcard"))
        return 0;
    i = (uint32_t)(a[0] ? a[1] - '1' : 0) & 3u;
    f = held_knob(i, 1);
    if (f >= 0) {
        char v[32] = "";
        held_at(f)->value(f, (int)i, v);
        snprintf(t, sizeof t, strchr(b, '=') ? "%s=%s" : "%s", held_at(f)->name(f, (int)i), v);
    }
    for (i = 0; t[i]; i++)
        t[i] = t[i] == ' ' ? '_' : t[i];
    bad = strcmp(t, b) != 0;
    host_fails += bad;
    printf("%s hcard %s %s%s%s\n", bad ? "FAIL" : "  ok", a, t, bad ? ", expected " : "", bad ? b : "");
    return 1;
}
#endif
