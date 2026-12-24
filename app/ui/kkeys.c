/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: HOME's KICKS: the white keys play the kick in a rhythm (KICK KEYS), key 16, the banks, LATCH, CHAIN. (Part of app.c's unity:
 * included by main.c, where this code was until 24 Dec 2026.) */

static int drum_hear_key(uint32_t i)    /* (white key i plays a drum to hear it: the KICK menu, the drums' pages, stopped) */
{
    return i >= DR_UI0 && i < NDR_UI && (ui.page == PG_KICK || KEQ_PG || IS_KFX() || IS_PERC) && !playing_now();   /* (NDR_UI: the
                                          * CUSTOM has no snare, hat or clap: its keys 2-4 play slices) */
}
/* (18 Dec 2026, a TEST, issue #10, a player: "make the kick page like the home page but ... the kicks play when a key
 * is held down"; FLEXOR: "avec K2 ... quand on est sur Kick dans Home, activer ou non la fonction pour remplacer le
 * séquenceur"): HOME's last tab KICKS, K2 KICK KEYS (kk_mode) on: playing, white keys 1-15 held play the kicks in a
 * rhythm (app.c KR_MASK; from the next 16th, as a roll; several held: the last pressed, then the highest), REPLACE the
 * pattern's kicks while held, KEYS ONLY the pattern's kicks out on this tab, ADD on top of them; key 16 one kick at
 * once (stopped, every key one kick). OFF: the keys the slices, as PERFORM. The black keys as everywhere */
#if LB_NOBRK                             /* (LOAF KICKER: wherever the keys would play slices, they play the kicks; the
                                          * KICK menu and the drums' pages stopped hear the drums first, as ever) */
static int kick_keys_page(void)
{
    return (ui.page == PG_HOME && ui.hkick) ||
           (slices_page() && !((ui.page == PG_KICK || KEQ_PG || IS_KFX() || IS_PERC) && !playing_now()));
}
#else
static int kick_keys_page(void) { return ui.page == PG_HOME && ui.hkick && kk_mode; }
#endif
static uint32_t kk_ref;                  /* (HOME › KICKS: the white keys lit as marks, bit i key i + 1; probe kkref) */
static int8_t kk_act = -1;               /* (and the one lit as playing, 0..15, -1 none; probe kkact) */
static uint32_t kk_off;                  /* (REPLACE: the keys between the marks, no glow either: FLEXOR "un effet 1-2") */
static uint8_t k16_down;                 /* (HOME › KICKS's key 16 held: its knobs, K1 TIMING, K2 REPEAT, K4 PITCH) */
static const char *const K16_KNOB[4] = {"TIMING", "REPEAT", "", "PITCH"};
static const char *const K16_Q_NAME[4] = {"FREE", "1/16", "1/8", "BEAT"};
static const char *const K16_R_NAME[4] = {"OFF", "1/4", "1/8", "1/16"};
static uint32_t k16_cfg(void)            /* (the bank played's: BASE kx2.rsv's, a bank its own) */
{
    uint32_t b = kkb_sel();
    return b ? kx2.kkb[b - 1u].k16[0] & 15u : kx2.rsv[K16_RSV] == K16_TAG ? kx2.rsv[K16_RSV + 1u] & 15u : 0u;
}
static int32_t k16_pitch(void)
{
    uint32_t b = kkb_sel();
    if (b)
        return kx2.kkb[b - 1u].k16[1] <= 24u ? (int32_t)kx2.kkb[b - 1u].k16[1] - 12 : 0;
    return kx2.rsv[K16_RSV] == K16_TAG && kx2.rsv[K16_RSV + 2u] <= 24u ? (int32_t)kx2.rsv[K16_RSV + 2u] - 12 : 0;
}
static void k16_push(void)               /* (key 16's settings to the render) */
{
    static const uint8_t Q[4] = {0u, 1u, 2u, 4u}, R[4] = {0u, 4u, 2u, 1u};
    static int32_t pw = 99;
    uint32_t c = k16_cfg();
    k16_q = Q[c & 3u];
    k16_rep = (uint8_t)(k16_down && playing_now() ? R[c >> 2 & 3u] : 0u);
    if (k16_pitch() != pw) {
        pw = k16_pitch();
        k16_pf = pw ? brk_exp2f((float)pw * (1.0f / 12.0f)) : 1.0f;
    }
}
static void k16_turn(uint32_t n, int32_t d)
{
    uint32_t c = k16_cfg(), q = c & 3u, r = c >> 2 & 3u;
    int32_t p = k16_pitch();
    if (n == 0u)
        q = (uint32_t)clamp((int32_t)q + (d > 0 ? 1 : -1), 0, 3);
    else if (n == 1u)
        r = (uint32_t)clamp((int32_t)r + (d > 0 ? 1 : -1), 0, 3);
    else
        p = clamp(p + d, -12, 12);
    if (kkb_sel()) {                     /* (18 Dec 2026: a bank's key 16) */
        kx2.kkb[kkb_sel() - 1u].k16[0] = (uint8_t)(q | r << 2);
        kx2.kkb[kkb_sel() - 1u].k16[1] = (uint8_t)(p + 12);
    } else {
        kx2.rsv[K16_RSV] = K16_TAG;
        kx2.rsv[K16_RSV + 1u] = (uint8_t)(q | r << 2);
        kx2.rsv[K16_RSV + 2u] = (uint8_t)(p + 12);
    }
    k16_push();
    if (n == 0u)
        app_say("KEY 16 TIMING", q ? K16_Q_NAME[q] : "FREE: AT ONCE");
    else if (n == 1u)
        app_say("KEY 16 REPEAT", r ? K16_R_NAME[r] : "OFF: ONE KICK");
    else {
        char t[12];
        t[0] = p > 0 ? '+' : 0;
        int_text(p, t + (p > 0));
        app_say("KEY 16 PITCH", t);
    }
    set_dirty = 1u;
    ui.redraw |= RG_FOOT;
}
static void k16_value(uint32_t n, char *t)
{
    uint32_t c = k16_cfg();
    t[0] = 0;
    if (n < 2u)
        text_cat(t, n ? K16_R_NAME[c >> 2 & 3u] : K16_Q_NAME[c & 3u]);   /* (no strcpy on the FM-1) */
    else {
        int32_t p = k16_pitch();
        t[0] = p > 0 ? '+' : 0;
        int_text(p, t + (p > 0));
    }
}
static void kk_take(uint32_t k)          /* SEL + key k on KICKS: the pattern's first kick bar its rhythm; again (or no kick
                                          * there): as built in. Kept in the bank played, BANK 1 from BASE */
{
    uint32_t m = drum_now[DR_KICK][0];
    kk_bank_t *b;
    char t[8] = "KEY ";
    kkb_fix();
    if (!kkb_sel())
        kx2.kkb_sel = 1u;
    b = &kx2.kkb[kkb_sel() - 1u];
    if (!m || (b->m[k] == m && !kr_tri(k))) {
        b->m[k] = KR_MASK[k];
        b->tri = (uint16_t)((b->tri & ~(1u << k)) | (k == 3u) << 3);
        m = 0u;
    } else {
        b->m[k] = (uint16_t)m;
        b->tri &= (uint16_t)~(1u << k);
    }
    int_text((int32_t)k + 1, t + 4);
    app_say(t, m ? "THE PATTERN'S KICKS" : "AS BUILT IN");
    set_dirty = 1u;
    ui.redraw |= RG_BLOCKS;
}
static void kick_keys_poll(uint32_t keys)   /* (each frame, after the white keys: the rhythm held, or none) */
{
    uint32_t i, pl = playing_now(), on = kick_keys_page() && pl;
    int32_t r;
    {
        uint8_t dn = (uint8_t)(kick_keys_page() && keys >> WK[15] & 1u);
        if (dn != k16_down) {
            k16_down = dn;
            ui.redraw |= RG_FOOT;
        }
        k16_push();
    }
    if (kr_lat >= 0 && (!pl || !kk_mode || !kk_lat)) {   /* (LATCH: stopped, K2 OFF or LATCH OFF end it) */
        kr_lat = -1;
        ui.redraw |= RG_BLOCKS;
    }
    if (!on || kk_lat || kr_key < 0 || !(keys >> WK[kr_key] & 1u)) {
        kr_key = -1;
        if (on && !kk_lat)               /* (LATCH: the keys pressed latch, held ones play nothing more) */
            for (i = 0; i < 15u; i++)
                if (keys >> WK[i] & 1u)
                    kr_key = (int8_t)i;
    }
    kkb_fix();                           /* (18 Dec 2026: the banks, BASE + 4) */
    if (kk_mode == 4u) {                 /* (18 Dec 2026, CHAIN: its keys a bar each, on every page; the keys held
                                          * nothing more) */
        static uint8_t was, wn;
        uint32_t n = pl ? kk_cn : 0u;
        kr_key = -1;
        kr_lat = -1;
        for (i = 0; i < kk_cn; i++)
            kick_rch[i] = (uint16_t)kr_mask((uint32_t)kk_chn[i]);
        if (n && (!was || !wn))          /* (PLAY, or a first key: from its first) */
            kick_rcg++;
        was = (uint8_t)pl;
        wn = (uint8_t)n;
        kick_rcn = (uint8_t)n;
        r = n ? kk_chn[kick_rci % n] : -1;
        kick_rhy = 0u;
        kick_rtri = (uint8_t)(r >= 0 && kr_tri((uint32_t)r));
        kick_rmode = 0u;                 /* (in place of the pattern's kicks) */
        return;
    }
    kick_rcn = 0u;
    kk_cn = 0u;                          /* (K2 off CHAIN: the chain gone) */
    r = kr_key >= 0 ? kr_key : kr_lat;
    kick_rhy = (uint16_t)(r < 0 ? 0u : kr_mask((uint32_t)r));
    kick_rtri = (uint8_t)(r >= 0 && kr_tri((uint32_t)r));
    kick_rmode = (uint8_t)(on || kr_lat >= 0 ? (kk_rkil() ? 3u : kk_mode - 1u) : 0u);   /* (a latched rhythm on every page; R KILL: 3) */
}

/* its door (ui/page.h), empty: today's code answers. S1b's to fill */
static const page_t KK_DOOR = {0};
