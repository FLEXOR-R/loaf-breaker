/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: HOME's KICKS: the white keys play the kick in a rhythm (KICK KEYS), key 16, the banks, LATCH, CHAIN. (Part of app.c's unity:
 * included by main.c, where this code was until 24 Dec 2026.) */

static int drum_hear_key(uint32_t i)    /* (white key i plays a drum to hear it: the KICK menu, the drums' pages, stopped) */
{
    return i >= DR_UI0 && i < NDR_UI && (ui.page == PG_KICK || KEQ_PG || IS_KFX() || IS_PERC) && !playing_now();   /* (NDR_UI: the
                                          * CUSTOM has no snare, hat or clap: its keys 2-4 play slices) */
}
static void drum_hear(uint32_t i)        /* (it does: the drum once, its name said) */
{
    if (i == DR_HAT && dr_open && IS_PERC)
        midi_ohat();                     /* (OH DECAY was turned last: the open hat is what is wanted) */
    else
        midi_drum(i);
    app_say("PLAY", DRUM_NAME[i]);
    ui.aud_t = plat_ms();
    ui.aud_d = (uint8_t)i;
    ui.redraw |= RG_BLOCKS;
}
/* (18 Dec 2026, a TEST, issue #10, a player: "make the kick page like the home page but ... the kicks play when a key
 * is held down"; FLEXOR: "avec K2 ... quand on est sur Kick dans Home, activer ou non la fonction pour remplacer le
 * séquenceur"): HOME's last tab KICKS, K2 KICK KEYS (kk_mode) on: playing, white keys 1-15 held play the kicks in a
 * rhythm (app.c KR_MASK; from the next 16th, as a roll; several held: the last pressed, then the highest), REPLACE the
 * pattern's kicks while held, KEYS ONLY the pattern's kicks out on this tab, ADD on top of them; key 16 one kick at
 * once (stopped, every key one kick). OFF: the keys the slices, as PERFORM. The black keys as everywhere */
static int on_kicks(void) { return ui.page == PG_HOME && ON_HKICK; }
#if LB_NOBRK                             /* (LOAF KICKER: wherever the keys would play slices, they play the kicks; the
                                          * KICK menu and the drums' pages stopped hear the drums first, as ever) */
static int kick_keys_page(void)
{
    return on_kicks() ||
           (slices_page() && !((ui.page == PG_KICK || KEQ_PG || IS_KFX() || IS_PERC) && !playing_now()));
}
#else
static uint8_t bw_kk;                    /* (LFO held over KICKS: its page is only borrowed, main.c bw_before) */
static int kick_keys_page(void) { return kk_mode && (on_kicks() || (bw_kk && ui.page == PG_MIX)); }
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
        q = (uint32_t)by_one((int32_t)q, d, 3);
    else if (n == 1u)
        r = (uint32_t)by_one((int32_t)r, d, 3);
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
    dirty();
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
static void kick_keys_poll(uint32_t keys)   /* (each frame, after the white keys: the rhythm held, or none) */
{
    uint32_t i, pl = playing_now(), on = kick_keys_page() && pl;
    int32_t r;
    {
        uint8_t dn = (uint8_t)((kick_keys_page() && keys >> WK[15] & 1u && ui.pgw[15] == R_KK + 1u) MY_K16);
        if (dn != k16_down) {
            k16_down = dn;
            ui.redraw |= RG_FOOT;
        }
        k16_push();
    }
    if (kr_lat >= 0 && (!pl || !kk_lat)) {   /* (LATCH: STOP or LATCH OFF end it; KICK KEYS OFF: it waits, back on it plays again,
                                          * 24 Dec 2026) */
        kr_lat = -1;
        ui.redraw |= RG_BLOCKS;
    }
    if (!on || kk_lat || kr_key < 0 || !(keys >> WK[kr_key] & 1u)) {
        kr_key = -1;
        if (on && !kk_lat)               /* (LATCH: the keys pressed latch, held ones play nothing more) */
            for (i = 0; i < 15u; i++)
                if (keys >> WK[i] & 1u && ui.pgw[i] == R_KK + 1u)   /* (28 Dec 2026: pressed on KICKS: one held from another page stays that page's) */
                    kr_key = (int8_t)i;
    }
    kkb_fix();                           /* (18 Dec 2026: the banks, BASE + 4) */
#if LB_MYK
    if (my_rhy())                        /* (HOME › MY KEYS: a rhythm of its, over ours) */
        return;
#endif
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
    r = !kk_mode ? -1 : kr_key >= 0 ? kr_key : kr_lat;
    kick_rhy = (uint16_t)(r < 0 ? 0u : kr_mask((uint32_t)r));
    kick_rtri = (uint8_t)(r >= 0 && kr_tri((uint32_t)r));
    kick_rmode = (uint8_t)(on || r >= 0 ? (kk_rkil() ? 3u : kk_mode - 1u) : 0u);   /* (a latched rhythm on every page; R KILL: 3) */
}

#define KICK_KILLED (kick_hold && kil_what() != KIL_DRUMS)
static void kk_press(uint32_t i)         /* white key i pressed, KICK KEYS on: 1-15 a rhythm (playing: while held, or latched, or in the
                                          * chain; stopped: one kick), 16 the kick once */
{
    if (i == 15u && !(ui.rec && playing_now())) {   /* (key 16: the kick once, on its TIMING, its PITCH; REC playing: written into the lane as
                                          * ever) */
        uint32_t q = k16_cfg() & 3u;
        k16_n++;
        app_say("KICK", !playing_now() || !q ? "ONE SHOT" : q == 1u ? "ONE SHOT ON 1/16" : q == 2u ? "ONE SHOT ON 1/8" : "ONE SHOT ON THE BEAT");
        ui.aud_t = plat_ms();
        ui.aud_d = 0u;
    } else if (kk_mode == 4u && i < 15u) {   /* (18 Dec 2026, CHAIN: the key joins the chain, or leaves it) */
        uint32_t j, f = KK_CN;
        for (j = 0; j < kk_cn; j++)
            if (kk_chn[j] == (int8_t)i)
                f = j;
        if (f < KK_CN) {
            for (j = f; j + 1u < kk_cn; j++)
                kk_chn[j] = kk_chn[j + 1u];
            kk_cn--;
            app_say("CHAIN", kk_cn ? "KEY OUT" : "EMPTY");
        } else if (kk_cn < KK_CN) {
            kk_chn[kk_cn++] = (int8_t)i;
            app_say(kk_cn == 1u ? "CHAIN FROM" : "CHAIN THEN", kr_name_s(i));
        } else
            app_say("CHAIN", "FULL: 4 KEYS");
    } else if (i == 15u || !playing_now()) {
        if (!LB_KRK || i == 15u || !KICK_KILLED)
            midi_drum(DR_KICK);
        app_say("KICK", i == 15u ? "ONE SHOT" : kr_name_s(i));
        ui.aud_t = plat_ms();            /* (its card lit, as the keys stopped) */
        ui.aud_d = 0u;
    } else if (kk_lat) {                 /* (18 Dec 2026, LATCH: the key latches, the same again unlatches) */
        kr_lat = (int8_t)(kr_lat == (int8_t)i ? -1 : (int8_t)i);
        app_say(kr_lat < 0 ? "KICKS" : "KICKS LATCHED", kr_lat < 0 ? "UNLATCHED" : kr_name_s(i));
    } else {
        kr_key = (int8_t)i;
        app_say("KICKS", kr_name_s(i));
    }
#if LB_MYK
    if (i < 15u && playing_now() && my_rhythm() >= 0)   /* (28 Dec 2026: MY KEYS' is over ours: what is heard) */
        app_say(T_MYKEYS, "ITS RHYTHM PLAYS");
#endif
    ui.redraw |= RG_BLOCKS;
}
static uint32_t kk_lights(void)          /* the sixteen's lights, KICK KEYS on (page.h `lit`): REPLACE and R KILL 1 3 5 .. 15 lit as marks to find
                                          * a key by, 2 4 .. 16 off, the glow and all (18 Dec 2026, FLEXOR: "un effet 1-2, 1-2"); CHAIN its
                                          * keys; the key playing (held, latched, the chain's) lit, blinking where others are lit too */
{
    uint32_t i, m = 0u;
    int32_t a = kr_key >= 0 ? kr_key : kr_lat;
    if (kk_mode == 4u) {
        for (i = 0; i < kk_cn; i++)
            m |= 1u << kk_chn[i];
        a = kick_rcn ? kk_chn[kick_rci % kick_rcn] : -1;
    } else if (kk_mode == 1u) {
        kk_ref = 0x5555u;
        m = 0xAAAAFFFFu;
    }
    if (a >= 0 && a < 16) {
        kk_act = (int8_t)a;
        m &= ~((1u | 1u << 16) << a);
        m |= ((kk_mode == 1u || kk_mode == 4u) && !(plat_ms() / 125u & 1u) ? 1u | 1u << 16 : 1u) << a;
    }
    return m;
}

/* KICKS' door (ui/page.h): K1 LATCH, K2 KICK KEYS, K3 and K4 PERFORM's; the white keys the rhythms, OFF the slices; SEL + HOME its three views */
static const char *kd_name(uint32_t p, uint32_t k) { (void)p; return k > 1u ? home_name(k) : k ? "KICK KEYS" : "LATCH"; }
static void kd_value(uint32_t p, uint32_t k, char *t)
{
    (void)p;
    if (k > 1u)
        home_value(k, t);
    else
        text_cat(t, !k ? (on_off(kk_lat)) : kk_rkil() ? "R KILL" : KK_NAME[kk_mode % 5u]);
}
static float kd_norm(uint32_t p, uint32_t k) { (void)p; return k > 1u ? home_norm(k) : -1.0f; }
static const char *kd_wait(uint32_t p, uint32_t k)   /* (LATCH: OFF, the keys are slices; CHAIN, a key stays in by itself) */
{
    (void)p;
    return k || (kk_mode && kk_mode != 4u) ? 0 : kk_mode ? KK_KEEPS : nh(NH_KK);
}
static void kd_turn(uint32_t p, uint32_t k, int32_t d)
{
    (void)p;
    if (k > 1u)
        home_turn(k, d);
    else if (!k) {                       /* (18 Dec 2026, FLEXOR: the white keys' rhythms kept; not saved) */
        kk_lat = (uint8_t)(d > 0);
        app_say("LATCH", kk_lat ? "ON: A KEY KEEPS PLAYING" : "OFF: WHILE HELD");
    } else {                             /* (FLEXOR: OFF, REPLACE, R KILL, ADD, KEYS ONLY, CHAIN) */
        int32_t at = 0;
        uint32_t c = kk_rkil() ? 5u : kk_mode;
        while (at < (int32_t)sizeof KK_ORD - 1 && KK_ORD[at] != c)
            at++;
        kx2.kkb_rsv[0] = (uint8_t)(KKM_TAG | KK_ORD[clamp(at + d, LB_NOBRK ? 1 : 0, (int32_t)sizeof KK_ORD - 1)]);
        app_say("KICK KEYS",
                kk_rkil() ? "R KILL: KIL MUTES KEYS" : kk_mode == 1u ? "REPLACE WHILE HELD" : kk_mode == 2u ? "KEYS ONLY, NO SEQ" :
                kk_mode == 3u ? "ADDED TO THE SEQ" : kk_mode == 4u ? "CHAIN: 4 KEYS, BAR EACH" : "OFF: THE SLICES");
        changed();
    }
}
static int kd_white(uint32_t i, uint32_t down)
{
    if (!kick_keys_page())
        return 0;
    if (down && i < 16u)                 /* (SEL held too: 24 Dec 2026) */
        kk_press(i);
    return 1;
}
static uint32_t kd_lit(const brk_status_t *st)
{
    return kick_keys_page() ? kk_lights() : st->slice >= 0 && st->slice < 16 ? 1u << st->slice : 0u;
}
static int kd_view(void)
{
    kkv_put(pl_v16(), (kkv_view() + 1u) % KKV_N);
    app_say("KICKS VIEW", KKV_NAME[kkv_view()]);
    dirty();
    return 1;
}
static void kd_draw(const brk_status_t *st, uint32_t now)
{
    (void)now;
#ifdef PLAT_HOST
    home_n++;
#endif
    if (kkv_view())
        draw_kkscroll(st, ui.keys);
    else
        draw_kkeys(st, ui.keys);
}
static const page_t KK_DOOR = {.say = KK_SAY, .name = kd_name, .value = kd_value, .norm = kd_norm, .wait = kd_wait, .turn = kd_turn,
    .white = kd_white, .lit = kd_lit, .view = kd_view, .draw = kd_draw};
#ifdef PLAT_HOST
static int home_probe(const char *name, int *v)   /* (host.c PROBE[]) klatch the key latched, 1-15; krhy, krmode the rhythm the render has, how it
                                          * goes with the pattern's kicks (0 in their place, 1 alone, 2 added, 3 R KILL); hdraw
                                          * the times HOME's picture was drawn since asked last, in tens, hdraw0 0: counted from here */
{
    if (!strcmp(name, "klatch"))
        *v = kr_lat + 1;
    else if (!strcmp(name, "krhy"))
        *v = kick_rhy;
    else if (!strcmp(name, "krmode"))
        *v = kick_rmode;
    else if (!strcmp(name, "hdraw") || !strcmp(name, "hdraw0"))
        *v = name[5] ? 0 : home_n / 10, home_n = 0;
    else
        return 0;
    return 1;
}
static int home_cmd(const char *cmd, const char *a, const char *b)   /* (host.c CMD[]) rollthru 0 BREAK, 1 KICK, 2 BOTH: the rolls' THRU: a save
                                          * keeps it, no page has it since 24 Dec 2026 */
{
    (void)b;
    if (strcmp(cmd, "rollthru"))
        return 0;
    while (atoi(a) % 3 != (int)(set.pads.rsv[0] % 3u))
        roll_thru_turn(atoi(a) % 3 - (int32_t)(set.pads.rsv[0] % 3u));
    return 1;
}
#endif
