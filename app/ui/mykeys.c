/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER CUSTOM: HOME's MY KEYS (27 Dec 2026, FLEXOR: "une nouvelle page sur Home où je peux assigner en fait absolument n'importe lequel des
 * effets sur les white keys de n'importe quelle autre page qui joue avec les white keys"): each white key what a white key does on another page: a
 * rhythm of KICKS, one of TRICKS, an effect of EFFECTS or EFFECTS 2, a slice of PERFORM; keys of several pages together. What it plays is that page's own code:
 * a trick with the settings this key gives it, a rhythm, an effect or a slice with those it has there. The key in hand, the one pressed last (SEL held: in
 * hand, nothing played), has the knobs: ASSIGN what it is, SETTINGS all it has. SEL + REC empties it. (The same evening, FLEXOR: "je peux aussi mettre les
 * black keys dans les my keys"; "un troisième onglet qui s'appelle perform, qui me permet d'avoir les 4 knobs de perform") BLACK KEYS: the function of a black key,
 * pressed as one is (common.c bkf_mask answers for these keys too). PERFORM, the third part: PERFORM's knobs and wheels, the sixteen as they are here. (Part of app.c's unity: included by main.c;
 * LB_MYK, the CUSTOM BLACK's alone)
 * SAVED at the end of kfxm (app.c): a word a key, 0 none; bits 0-2 the page, then the rest: KICKS the rhythm 0..15, ADD, LATCH; TRICKS TRK's eleven bits,
 * KICK OUT; EFFECTS the effect of the sixteen, LATCH; SLICES the slice; BLACK KEYS 1 + BKF_* (seven bits: MY_B, app.c). Without MY_TAG, the sixteen as they start: four of each */
enum { MY_NONE, MY_KICK, MY_TRICK, MY_FX, MY_FX2, MY_SLICE, MY_BLACK, MY_SRC };
_Static_assert(MY_BLACK == MY_B, "app.c my_has");
#define MY_TS 32u                        /* (TRICKS' number for key i: MY_TS + i) */
#define MY_ADD 0x80u                     /* (KICKS') */
#define MY_LATCH(w) ((w) >> ((w) % 8u == MY_KICK ? 8 : 7) & 1u)
static const char *const MY_PAGE[MY_SRC] = {"EMPTY", T_KICKS, T_TRICKS, T_EFFECTS, T_EFFECTS2, "SLICES", "BLACK KEYS"};
static const uint8_t MY_ORD[MY_SRC] = {MY_NONE, MY_SLICE, MY_KICK, MY_TRICK, MY_FX, MY_FX2, MY_BLACK};   /* (K1's order: HOME's, then ARP's) */
static uint8_t my_hand;                  /* the key in hand */
static uint16_t my_dn, my_lat;           /* the keys down that began here, until let go; those latched (KICKS' one, the effects'; a trick's: ts_lat) */
static int8_t my_kr = -1;                /* the rhythm's key pressed last */
static uint8_t my_bf[16];                /* a black key's function down on a white key: 1 + BKF_*, from the press to the pass its release is seen in */
static uint8_t my_lk;                    /* PERFORM's part stays: ALGORITHM is the break; HOME, pressed there, frees it */
static uint32_t my_t;                    /* (when that part came) */
#define MY_STAY 1000u                    /* ms on it before it stays: a detent past it still goes on to ASSIGN (FLEXOR: "suffisamment longtemps") */
static int my_pf(void) { return pg_row() == R_MY && pg_part() == 2u; }
static int my_wave(void) { return my_lk && kfxm.myk[17] & 1u && my_pf(); }   /* (SEL + HOME there: PERFORM's long wave, not the sixteen) */
static uint32_t my_bkm(uint32_t f)       /* (common.c bkf_mask: the white keys down that do f, in the keys' bits) */
{
    uint32_t i, m = 0u;
    for (i = 0; i < 16u; i++)
        m |= (uint32_t)(my_bf[i] == f + 1u) << WK[i];
    return m;
}
static int my_all(void) { return kfxm.myk[17] >> 1 & 1u; }   /* (GLO, SETUP, WHITE KEYS: these sixteen wherever the white keys are the slices) */
static void my_all_put(int on)
{
    kfxm.myk[17] = (uint16_t)((kfxm.myk[17] & ~2u) | (on ? 2u : 0u));
    changed();
    app_say("WHITE KEYS", WHK_NAME[on != 0]);
    ui.redraw |= RG_ALL;
}
static int my_free(void)                 /* (that part up, or their place everywhere, the function down a white key's and no black key's: the knobs stay PERFORM's) */
{
    uint32_t i, a = 0u, b = 0u;
    for (i = 0; i < 16u; i++)
        a |= my_bf[i];
    for (i = 0; i < 11u; i++)
        b |= ui.keys >> BK[i] & 1u;
    return a && !b && (my_pf() || (my_all() && pg_row() != R_MY));
}
static int my_out(int held)              /* (HOME let go: out of that part, once it stays; 1: done) */
{
    if (!my_lk)
        return 0;
    if (!held && !my_pf())
        return 0;
    my_lk = 0u;
    ui.pgl[R_MY] = 0u;
    if (!held)
        pg_go(R_MY, 0u);
    return !held;
}

static uint32_t my_first(uint32_t i)
{
    static const uint8_t T[4] = {0u, 5u, 7u, 8u};   /* (TS_FIRST's: SNARE RUSH, PITCH DIVE, TAPE STOP, GATE CHOP) */
    static const uint8_t E[8] = {OV_RISE, OV_CHOP, OV_LOFI, OV_LCUT, OV_REPEAT - 16, OV_RUSH - 16, OV_SCRATCH - 16, OV_ECHO - 16};
    return i < 4u ? MY_KICK | i << 3 : i < 8u ? MY_TRICK | tk_pack(ts_first(T[i - 4u])) << 3 : (i < 12u ? MY_FX : MY_FX2) | (uint32_t)E[i - 8u] << 3;
}
static int my_offer(uint32_t f)          /* (1 + BKF_*: a function there; not ARP, NOTE nor TRICK, each black key's own, nor MY KEYS, which would take itself away: the first and the last are pages here) */
{
    return f && f <= BKF_N && f != 1u + BKF_ARP && f != 1u + BKF_NTE && f != 1u + BKF_MYK && !KY_TRK(f);
}
static uint32_t my_w(uint32_t i)
{
    uint32_t w = kfxm.myk[i & 15u], s = w & 7u;
    if (kfxm.myk[16] != MY_TAG)
        return my_first(i & 15u);
    return s >= MY_SRC || (s == MY_TRICK && !tk_open(w >> 3 & 2047u)) || (s == MY_FX2 && !ov_there(16u + (w >> 3 & 15u))) ||
        (s == MY_BLACK && !my_offer(w >> 3 & 127u)) ? 0u : w;
}
static uint32_t my_src(uint32_t i) { return my_w(i) & 7u; }
static uint32_t my_item(uint32_t i) { return my_w(i) >> 3 & 15u; }   /* (the rhythm, the slice, the effect of its page) */
static uint32_t my_bk(uint32_t i) { return (my_w(i) >> 3 & 127u) - 1u; }   /* (its BKF_*, a BLACK KEYS key) */
static uint32_t my_e(uint32_t i) { return my_item(i) + (my_src(i) == MY_FX2 ? 16u : 0u); }   /* (the effect's number) */
static int my_isfx(uint32_t i) { return my_src(i) == MY_FX || my_src(i) == MY_FX2; }
static uint32_t my_tcfg(uint32_t i)      /* (tricks.c ts_cfg: key i's trick; not one any more: any, let go) */
{
    return my_src(i) == MY_TRICK ? tk_open(my_w(i) >> 3 & 2047u) : ts_first(i & 15u);
}
static uint32_t my_kick(uint32_t i) { return my_src(i) == MY_TRICK ? my_w(i) >> 14 & 1u : 0u; }   /* (dsp/fx2_hits.h: the kick OUT under it) */
static uint32_t my_fxbits(uint32_t lat)  /* the effects on; lat: the latched alone */
{
    uint32_t i, m = 0u, on = lat ? my_lat : my_dn | my_lat;
    for (i = 0; on >> i; i++)
        if (on >> i & 1u && my_isfx(i))
            m |= 1u << my_e(i);
    return m;
}
static void my_once(uint32_t m)          /* (ov_poll: effects m played once, their latch goes) */
{
    uint32_t i;
    for (i = 0; i < 16u; i++)
        if (my_lat >> i & 1u && my_isfx(i) && m >> my_e(i) & 1u)
            my_lat &= (uint16_t)~(1u << i);
}
static int32_t my_rhythm(void)           /* the key whose rhythm plays: pressed last, the highest held, the latched one; -1 none */
{
    int32_t i, l = -1;
    if (my_kr >= 0 && my_dn >> my_kr & 1u)
        return my_kr;
    for (i = 15; i >= 0; i--)
        if (my_src((uint32_t)i) == MY_KICK && my_item((uint32_t)i) < 15u) {
            if (my_dn >> i & 1u && !MY_LATCH(my_w((uint32_t)i)))
                return i;
            l = my_lat >> i & 1u ? i : l;
        }
    return l;
}
static int my_rhy(void)                  /* (kkeys.c kick_keys_poll: a rhythm of MY KEYS is over KICKS' own, 1: the render has it) */
{
    int32_t i = playing_now() ? my_rhythm() : -1;
    if (i < 0)
        return 0;
    kick_rcn = 0u;
    kick_rhy = (uint16_t)kr_mask(my_item((uint32_t)i));
    kick_rtri = (uint8_t)kr_tri(my_item((uint32_t)i));
    kick_rmode = my_w((uint32_t)i) & MY_ADD ? 2u : 0u;
    return 1;
}
static int my_k16(void)                  /* (key 16's KICK held on one of them: its REPEAT) */
{
    uint32_t i;
    for (i = 0; i < 16u; i++)
        if (my_dn >> i & 1u && my_src(i) == MY_KICK && my_item(i) == 15u)
            return 1;
    return 0;
}
static uint32_t my_kicks(void)           /* the keys that are KICKS' */
{
    uint32_t i, m = 0u;
    for (i = 0; i < 16u; i++)
        m |= (uint32_t)(my_src(i) == MY_KICK) << i;
    return m;
}
static void my_up(uint32_t i)            /* key i let go (a trick: tricks.c ts_poll sees it) */
{
    uint32_t j, s = my_src(i), n = my_item(i);
    if (!(my_dn >> i & 1u))
        return;
    my_dn &= (uint16_t)~(1u << i);
    if (my_kr == (int8_t)i)
        my_kr = -1;                      /* (28 Dec 2026: pressed again as something else, or OFF on LATCH, it is no rhythm's key) */
    if (s == MY_SLICE) {
        for (j = 0; j < 16u; j++)
            if (my_dn >> j & 1u && my_w(j) == my_w(i))
                return;                  /* (another key holds the same slice) */
        brk_key((int)n, 0);
    } else if (my_isfx(i))
        ovl_push();
}
static void my_down(uint32_t i)          /* key i does its job */
{
    uint32_t w = my_w(i), s = w & 7u, n = my_item(i), b = 1u << i, lat = MY_LATCH(w);
    const char *y;
    if (s == MY_BLACK) {                 /* (the rest is main.c input's, as a black key's) */
        my_bf[i] = (uint8_t)(my_bk(i) + 1u);
        return;
    }
    my_dn |= (uint16_t)b;
    if (s == MY_SLICE) {
        if (ui.rec)
            rec_slice(n);
        brk_key((int)n, 1);
    } else if (s == MY_TRICK)
        ts_press(MY_TS + i);
    else if (s == MY_KICK && n == 15u)
        kk_press(15u);
    else if (s == MY_KICK) {
        if (!playing_now())
            midi_drum(DR_KICK);
        else if (lat)
            my_lat = (uint16_t)((my_lat & b ? 0u : b) | (my_lat & ~my_kicks()));   /* (one rhythm at a time) */
        else
            my_kr = (int8_t)i;
        lat = lat && playing_now() ? 1u + (my_lat >> i & 1u) : 0u;
        app_say(lat > 1u ? "KICKS LATCHED" : "KICKS", lat != 1u ? kr_name_s(n) : kk_mode && kr_lat >= 0 ? kr_name_s((uint32_t)kr_lat) : "OFF");   /* (OFF: the one latched on KICKS
                                          * is heard again, if any) */
    } else if (s) {
        uint32_t e = my_e(i);
        if ((y = ov_why(e)) != 0)
            foot_say(y);
        if (lat && e != OV_RISE) {       /* (RISE never latches) */
            my_dn &= (uint16_t)~b;
            if (!(my_lat & b && ov_again(e)))
                my_lat ^= (uint16_t)b;
        }
        ovl_push();
        app_say(OVL_NAME[e], !lat || e == OV_RISE ? "" : my_lat & b ? "LATCHED" : "OFF");
    }
}
static void my_word(uint32_t i, uint32_t w)   /* key i's word written, the others as they are */
{
    uint32_t j, a[16];
    for (j = 0; j < 16u; j++)
        a[j] = j == i ? w : my_w(j);
    for (j = 0; j < 16u; j++)
        kfxm.myk[j] = (uint16_t)a[j];
    kfxm.myk[16] = MY_TAG;
    changed();
}
static void my_put(uint32_t i, uint32_t w)   /* key i is w; held while it changes: what it was lets go, what it is begins */
{
    uint32_t dn = my_dn >> i & 1u, f = my_src(i) == MY_BLACK ? my_bk(i) : BKF_N, same = !((my_w(i) ^ w) & ((w & 7u) == MY_BLACK ? 0x3FFu : 0x7Fu));
    if (!same) {
        my_up(i);
        ts_forget(MY_TS + i);
    }
    if (!same || !MY_LATCH(w))
        my_lat &= (uint16_t)~(1u << i);
    my_word(i, w);
    if (f < BKF_N && !bk_has(f))         /* (28 Dec 2026: no key does that function any more: what it had latched lets go, as on ARP's KEYS) */
        bk_release_all();
    if (dn && !same && (w & 7u) != MY_BLACK)   /* (a function begins at the next press: the knobs would be its own) */
        my_down(i);
    ovl_push();
}
static void my_tput(uint32_t i, uint32_t c)   /* (tricks.c ts_put: key i's trick turned, its KICK as it is) */
{
    if (my_src(i) == MY_TRICK)
        my_word(i, (my_w(i) & 0x4000u) | MY_TRICK | tk_pack(c) << 3);
}
static void my_clear(void)               /* (RESET, a save from before: the sixteen as they start) */
{
    uint32_t i;
    for (i = 0; i < 16u; i++) {
        my_up(i);
        ts_forget(MY_TS + i);
    }
    my_lat = 0u;
    memset(kfxm.myk, 0, sizeof kfxm.myk);
}
static void my_poll(uint32_t keys)       /* (each pass, before KICKS' and TRICKS') */
{
    static uint32_t was;
    uint32_t i;
    for (i = 0; i < 16u; i++)
        if (!(keys >> WK[i] & 1u)) {
            my_up(i);
            if (!(ui.keys >> WK[i] & 1u))
                my_bf[i] = 0u;           /* (its release was the pass before: input's own code has seen it) */
        }
    if (!my_lk && my_pf() && plat_ms() - my_t >= MY_STAY) {
        my_lk = 1u;
        app_say(MY_LK[0], MY_LK[1]);
        ui.redraw |= RG_ALL;
    }
    if (!playing_now() && my_lat)
        my_lat &= (uint16_t)~my_kicks();          /* (STOP: the latched rhythm, as KICKS') */
    if (((uint32_t)my_dn << 16 | my_lat) != was) {
        was = (uint32_t)my_dn << 16 | my_lat;
        ui.redraw |= RG_BLOCKS | RG_FOOT;
    }
}
static int my_heard(uint32_t i, int *waits, const brk_status_t *st)   /* key i's: heard; or on and waiting (its START, another effect on the line) */
{
    int32_t n, h;
    uint32_t s = my_src(i), on = (my_dn | my_lat) >> i & 1u;
    *waits = 0;
    if (s == MY_BLACK)                   /* (as a black key: down, or on) */
        return my_bf[i] || bkf_lit(my_bk(i), st);
    if (s == MY_TRICK) {
        h = ts_on(&n);
        *waits = n == (int32_t)(MY_TS + i);
        return h == (int32_t)(MY_TS + i);
    }
    if (s == MY_KICK && my_item(i) < 15u && playing_now()) {
        *waits = on && my_rhythm() != (int32_t)i;
        return my_rhythm() == (int32_t)i;
    }
    if (on && my_isfx(i) && !(ov_heard() >> my_e(i) & 1u))
        return !(*waits = 1);
    return s && on;
}
static int my_alive(void)                /* (its tab lit from HOME's others: something of it goes on) */
{
    int32_t n, h = ts_on(&n);
    return my_lat || h >= (int32_t)MY_TS || n >= (int32_t)MY_TS || ts_lat >= (int8_t)MY_TS;
}

/* its door. ASSIGN: PAGE, what of it, the setting most turned, PLAYS. SETTINGS: all of them. A card a line: what it turns */
enum { MF_NO, MF_PAGE, MF_ITEM, MF_PLAYS, MF_T1, MF_START, MF_KOUT, MF_AMT, MF_TAKES, MF_K3, MF_SEQ, MF_TIM, MF_REP, MF_PIT, MF_S0, MF_S1, MF_S2, MF_S3 };
static int my_hset(void) { return pg_row() == R_MY && pg_part() == 1u && my_src(my_hand) == MY_BLACK; }   /* (held.c held_nth) */
static uint32_t my_f(uint32_t p, uint32_t k)
{
    static const uint8_t F[MY_SRC + 1u][2][4] = {
        {{MF_PAGE, MF_NO, MF_NO, MF_NO}, {MF_NO, MF_NO, MF_NO, MF_NO}},
        {{MF_PAGE, MF_ITEM, MF_SEQ, MF_PLAYS}, {MF_SEQ, MF_NO, MF_NO, MF_PLAYS}},
        {{MF_PAGE, MF_ITEM, MF_START, MF_PLAYS}, {MF_T1, MF_KOUT, MF_START, MF_PLAYS}},
        {{MF_PAGE, MF_ITEM, MF_AMT, MF_PLAYS}, {MF_AMT, MF_TAKES, MF_K3, MF_PLAYS}},
        {{MF_PAGE, MF_ITEM, MF_AMT, MF_PLAYS}, {MF_AMT, MF_TAKES, MF_K3, MF_PLAYS}},
        {{MF_PAGE, MF_ITEM, MF_S1, MF_S0}, {MF_S0, MF_S1, MF_S2, MF_S3}},
        {{MF_PAGE, MF_ITEM, MF_NO, MF_NO}, {MF_NO, MF_NO, MF_NO, MF_NO}},
        {{MF_PAGE, MF_ITEM, MF_PIT, MF_TIM}, {MF_TIM, MF_REP, MF_NO, MF_PIT}}};   /* (KICKS' sixteenth: one kick) */
    uint32_t s = my_src(my_hand), f;
    f = F[s == MY_KICK && my_item(my_hand) == 15u ? MY_SRC : s][p & 1u][k & 3u];
    if (f == MF_PLAYS && my_isfx(my_hand) && my_e(my_hand) == OV_RISE)
        return MF_NO;
    return f == MF_T1 && !ts_kname(MY_TS + my_hand, 1u) ? MF_NO : f;
}
static const char *my_name(uint32_t p, uint32_t k)
{
    static const char *const W[MY_SRC] = {0, "RHYTHM", "TRICK", "EFFECT", "EFFECT", "SLICE", "FUNCTION"};
    uint32_t f = my_f(p, k), e = my_e(my_hand);
    if (p == 2u)
        return home_name(k);
    switch (f) {
    case MF_NO: return 0;
    case MF_PAGE: return "PAGE";
    case MF_ITEM: return W[my_src(my_hand)];
    case MF_PLAYS: return "PLAYS";
    case MF_T1: return ts_kname(MY_TS + my_hand, 1u);
    case MF_START: return "START";
    case MF_KOUT: return "KICK";
    case MF_AMT: return O2_K1_NAME(e);
    case MF_TAKES: return "TAKES";
    case MF_K3: return O2_K3_NAME(e, ovl_time_kind(e) == 1 ? "RATE" : ovl_time_kind(e) ? "SWEEP" : 0);
    case MF_SEQ: return "PATTERN";
    case MF_TIM: return K16_KNOB[0];
    case MF_REP: return K16_KNOB[1];
    case MF_PIT: return K16_KNOB[3];
    default: return KEY_KNOB[f - MF_S0];
    }
}
static void my_value(uint32_t p, uint32_t k, char *t)
{
    uint32_t f = my_f(p, k), i = my_hand, s = my_src(i), n = my_item(i), e = my_e(i);
    t[0] = 0;
    if (p == 2u) {
        home_value(k, t);
        return;
    }
    switch (f) {
    case MF_NO: break;
    case MF_PAGE: text_cat(t, MY_PAGE[s]); break;
    case MF_ITEM:
        if (s == MY_SLICE)
            int_text((int32_t)n + 1, t);
        else if (s == MY_TRICK)
            ts_kvalue(MY_TS + i, 0u, t);
        else if (s == MY_BLACK)
            text_cat(t, BKF_LONG[my_bk(i)]);
        else
            text_cat(t, s != MY_KICK ? OVL_NAME[e] : n > 14u ? "ONE KICK" : kr_name_s(n));
        break;
    case MF_PLAYS:
        if (s == MY_TRICK)
            ts_kvalue(MY_TS + i, 3u, t);
        else
            text_cat(t, TS_PLAYS[MY_LATCH(my_w(i)) ? 2u : 0u]);
        break;
    case MF_T1: ts_kvalue(MY_TS + i, 1u, t); break;
    case MF_START: ts_kvalue(MY_TS + i, 2u, t); break;
    case MF_KOUT: text_cat(t, my_kick(i) ? "OUT" : "STAYS"); break;
    case MF_AMT:
        int_text((int32_t)ov_amt(e), t);
        text_cat(t, " %");
        break;
    case MF_TAKES: text_cat(t, ARP_THRU[arp_route(e)]); break;
    case MF_K3: text_cat(t, O2_K3_TEXT(e, ovl_time_kind(e) == 1 ? OVL_RATE_NAME[set.ovl_rate & 3u] : OVL_SWEEP_NAME[set.ovl_sweep & 3u])); break;
    case MF_SEQ: text_cat(t, my_w(i) & MY_ADD ? "PLAYS ON" : "OUT"); break;
    case MF_TIM: k16_value(0u, t); break;
    case MF_REP: k16_value(1u, t); break;
    case MF_PIT: k16_value(3u, t); break;
    default: key_knob_value((int)n, (int)(f - MF_S0), t);
    }
}
static float my_norm(uint32_t p, uint32_t k) { return p == 2u ? home_norm(k) : my_f(p, k) == MF_AMT ? (float)ov_amt(my_e(my_hand)) * 0.01f : -1.0f; }
static const char *my_wait(uint32_t p, uint32_t k)   /* (as EFFECTS 2: made in one place, its TAKES is that one, always) */
{
    uint32_t m = p < 2u && my_f(p, k) == MF_TAKES ? o2_only(my_e(my_hand)) : 0u;
    return m ? OV_ONLY[m - 1u] : 0;
}
static uint32_t my_new(uint32_t s, uint32_t i)   /* key i put on page s: that page's own key i */
{
    if (s == MY_TRICK)
        return MY_TRICK | tk_pack(ts_cfg(i)) << 3 | ts_kick(i) << 14;   /* (as it is set there) */
    if (s == MY_BLACK)                   /* (ARP's KEYS' list: the rolls, REVERSE, FREEZE ..) */
        return MY_BLACK | (uint32_t)KY_FN[1u + i] << 3;
    return s ? s | (s == MY_FX2 && !ov_there(16u + i) ? 0u : i) << 3 : 0u;
}
static void my_turn(uint32_t p, uint32_t k, int32_t d)
{
    uint32_t f = my_f(p, k), i = my_hand, w = my_w(i), s = w & 7u, n = my_item(i), e = my_e(i), j;
    if (p == 2u) {
        home_turn(k, d);
        return;
    }
    switch (f) {
    case MF_NO: return;
    case MF_PAGE:
        for (j = 0; MY_ORD[j] != s; j++)
            ;
        j = (uint32_t)clamp((int32_t)j + (d > 0 ? 1 : -1), 0, MY_SRC - 1);
        if (MY_ORD[j] != s)
            my_put(i, my_new(MY_ORD[j], i));
        break;
    case MF_ITEM:
        if (s == MY_TRICK) {
            ts_kturn(MY_TS + i, 0u, d);
            break;
        }
        if (s == MY_BLACK) {
            j = my_bk(i) + 1u;
            do {                         /* (KEYS' order, round) */
                n = wheel_step(j, d, KY_FN + 1, KY_N - 1u);
                j = n != j ? n : KY_FN[d > 0 ? 1u : KY_N - 1u];
            } while (!my_offer(j));
            my_put(i, MY_BLACK | j << 3);
            break;
        }
        do                               /* (EFFECTS 2's empty places: past them) */
            n += d > 0 ? 1u : 15u;
        while (n < 15u && s == MY_FX2 && !ov_there(16u + n));
        if (d > 0 ? n < 16u : my_item(i) > 0u) {
            n &= 15u;
            if (s != MY_FX2 || ov_there(16u + n))
                my_put(i, (w & ~0x78u) | n << 3);
        }
        break;
    case MF_PLAYS:
        if (s == MY_TRICK)
            ts_kturn(MY_TS + i, 3u, d);
        else {
            j = s == MY_KICK ? 0x100u : 0x80u;
            my_put(i, d > 0 ? w | j : w & ~j);
            app_say("PLAYS", d > 0 ? "A PRESS ON, A PRESS OFF" : "WHILE THE KEY IS HELD");
        }
        break;
    case MF_T1: ts_kturn(MY_TS + i, 1u, d); break;
    case MF_START: ts_kturn(MY_TS + i, 2u, d); break;
    case MF_KOUT:
        my_word(i, d > 0 ? w | 0x4000u : w & ~0x4000u);
        app_say("KICK", d > 0 ? "OUT UNDER THE TRICK" : "PLAYS ON");
        break;
    case MF_AMT: ov_amt_put(e, clamp((int32_t)ov_amt(e) + d * 2, 0, 100)); break;
    case MF_TAKES: arp_thru_turn(e, d); break;
    case MF_K3:
        if (e > 15u)
            o2_k3_turn(e, d);
        else if (ovl_time_kind(e) == 1)
            set.ovl_rate = (uint8_t)clamp((int32_t)set.ovl_rate + d, 0, 3);
        else
            sweep_turn(d);
        break;
    case MF_SEQ:
        my_word(i, d > 0 ? w | MY_ADD : w & ~MY_ADD);
        app_say("THE PATTERN'S KICKS", d > 0 ? "PLAY ON" : "OUT WHILE IT PLAYS");
        break;
    case MF_TIM: k16_turn(0u, d); break;
    case MF_REP: k16_turn(1u, d); break;
    case MF_PIT: k16_turn(3u, d); break;
    default: key_knob_turn((int)n, (int)(f - MF_S0), d);
    }
    changed();
    ovl_push();
    ui.redraw |= RG_BLOCKS | RG_FOOT | (playing_now() ? 0u : RG_WAVE);
}
static int my_white(uint32_t i, uint32_t down)
{
    if (i > 15u || !down)
        return 1;                        /* (a release: my_poll, whatever the page) */
    my_hand = (uint8_t)i;
    if (ui.btn >> B_SEL & 1u && pg_row() == R_MY && !my_pf()) {          /* (in hand, not played: to set it on stage) */
        char t[8] = "KEY ";
        int_text((int32_t)i + 1, t + 4);
        app_say(t, MY_PAGE[my_src(i)]);
    } else if (my_src(i))
        my_down(i);
    else
        app_say("AN EMPTY KEY", pg_row() != R_MY || my_pf() ? "" : "ASSIGN K1: ITS PAGE");
    ui.redraw |= RG_BLOCKS | RG_FOOT | RG_WAVE;
    return 1;
}
static int my_sel_rec(void)
{
    char t[8] = "KEY ";
    if (my_pf())
        return 0;                        /* (PERFORM has nothing to clear) */
    int_text((int32_t)my_hand + 1, t + 4);
    my_put(my_hand, 0u);
    app_say(t, "EMPTY");
    ui.redraw |= RG_BLOCKS | RG_FOOT | RG_WAVE;
    return 1;
}
static uint32_t my_lit(const brk_status_t *st)   /* as TRICKS': 2 4 .. 16 lit, the empty ones out; heard: fast, waiting: on the beat */
{
    uint32_t i, m = 0u, fast = plat_ms() / 62u & 1u, slow = st->bar16 >= 0 ? (uint32_t)st->bar16 >> 1 & 1u : 0u;
    kk_ref = 0u;
    for (i = 0; i < 16u; i++) {
        int w, h = my_heard(i, &w, st), b = my_src(i) == MY_BLACK;   /* (a function on: lit, off: not, as on a black key) */
        uint32_t up = b ? (my_bf[i] ? fast : (uint32_t)h) : h ? fast : w ? slow : i & 1u && my_src(i);
        if (b ? my_bf[i] != 0u : h || w)
            kk_act = (int8_t)i;
        else
            kk_ref |= up << i;
        m |= (up ? 1u : 1u << 16 | 1u) << i;
    }
    return m;
}
static uint16_t my_col(uint32_t s)       /* a colour a page */
{
    return s == MY_KICK ? DR_COL[0] : s == MY_TRICK ? DR_COL[1] : s == MY_FX ? DR_COL[2] : s == MY_FX2 ? RGB(120, 220, 110) : s == MY_BLACK ? RGB(190, 130, 255) : C_GRAY;
}
static int my_strip(void)                /* (main.c: the strip is TRICKS' stage: one of ours heard or waiting, or in hand) */
{
    int32_t n, h = ts_on(&n);
    return h >= 0 || n >= 0 || (my_src(my_hand) == MY_TRICK && !my_pf());
}
/* the picture: the sixteen, eight by two, as TRICKS: a sign in its page's colour (a rhythm its sixteen steps, a trick its own, an effect its amount, a slice its
 * wave), three letters under it, then a short line, HELD, or a whole one, LATCH; a ONCE none */
static void my_draw(const brk_status_t *st, uint32_t now)
{
    const int32_t H = (int32_t)(pg_end() - 88u) / 2;
    uint32_t band, i, j;
    (void)now;
    if (my_wave()) {
        draw_cdj(st);
        return;
    }
    for (band = 0; band < 2u; band++) {
        cv_begin(240, (uint32_t)H, C_BLACK);
        for (i = band * 8u; i < band * 8u + 8u; i++) {
            int32_t x = 1 + (int32_t)(i & 7u) * 30;
            uint32_t s = my_src(i), n = my_item(i), c;
            int wt, lit = my_heard(i, &wt, st), on = lit || wt, sel = my_hand == i && !my_pf();
            uint16_t gr = lit ? C_HI : wt ? C_AMB : i & 1u ? C_LINE : C_BLACK, ink = on ? C_BLACK : my_col(s), wh = on ? C_BLACK : C_WHITE;
            char t[4] = "";
            if (sel || gr)
                cv_rect(x, 0, 28, H - 2, sel ? C_WHITE : gr);
            if (sel)
                cv_rect(x + 2, 2, 24, H - 6, gr);
            if (s == MY_NONE) {
                int_text((int32_t)i + 1, t);
                text_in(x + 1, 12, 26, 13, t, C_DIM, 0, 0);
                continue;
            }
            if (s == MY_TRICK) {
                c = my_tcfg(i);
                ts_sign(c & 31u, x + 3, 22, 19, 17, 0, 240, ink);
                text_cat(t, TK_LAB[(c & 31u) - 1u]);
                j = ts_plays(c);
                j = j ? j == 2u ? 2u : 0u : 1u;
            } else if (s == MY_KICK) {
                if (n < 15u)
                    kr_dots(x + 3, 2, 5, n, on, lit ? kk_now(st) : -1, ink, i & 1u ? C_BLOCK : C_LINE);
                else
                    for (c = 0; c < 22u; c++)
                        cv_rect(x + 3 + (int32_t)c, 11 - (int32_t)(18u - c * 18u / 24u) / 2, 1, (int32_t)(18u - c * 18u / 24u), ink);
                t[0] = 'K';
                int_text((int32_t)n + 1, t + 1);
                j = n > 14u ? 0u : 1u + MY_LATCH(my_w(i));
            } else if (s == MY_SLICE) {
                uint32_t ns = n_slices() ? n_slices() : 16u, m = 1u;
                const uint8_t *v;
#define MY_COL(c) wave_b[(n * 22u + (c)) * 240u / (ns * 22u) % 240u]
                for (c = 0; c < 22u; c++)
                    m = MY_COL(c)[0] > m ? MY_COL(c)[0] : m;
                for (c = 0; c < 22u && n < ns; c++) {   /* (as tall as its room) */
                    v = MY_COL(c);
                    cv_rect(x + 3 + (int32_t)c, 11 - (int32_t)(v[0] * 9u / m), 1, (int32_t)(v[0] * 9u / m) * 2 + 1, ink);
                }
                t[0] = 'S';
                int_text((int32_t)n + 1, t + 1);
                j = 1u;
            } else if (s == MY_BLACK) {  /* (a black key between two white ones) */
                cv_rect(x + 3, 2, 10, 17, ink);
                cv_rect(x + 15, 2, 10, 17, ink);
                cv_rect(x + 9, 2, 10, 11, sel || gr ? gr : C_BLACK);
                cv_rect(x + 11, 2, 6, 9, ink);
                text_cat(t, BKF_NAME[my_bk(i)]);
                j = 0u;
            } else {
                int32_t a = (int32_t)ov_amt(my_e(i)) * 17 / 100;
                cv_rect(x + 3, 2, 22, 17, i & 1u ? C_BLOCK : C_LINE);
                cv_rect(x + 3, 19 - a, 22, a, ink);
                text_cat(t, OV_A[my_e(i)]);
                j = 1u + (MY_LATCH(my_w(i)) && my_e(i) != OV_RISE);
            }
            text_in(x + 1, 23, 26, 11, t, wh, 1, 0);
            if (j)
                cv_rect(x + 3, H - 6, j > 1u ? 22 : 8, 2, wh);
        }
        cv_blit(0, 88u + band * (uint32_t)H);
    }
}
static int my_here(uint32_t p) { return !my_lk || p == 2u; }   /* (PERFORM, once it stays, alone: ALGORITHM is then the break) */
static void my_in(uint32_t p) { (void)p, my_t = plat_ms(); }
static void my_load(void) { my_lk = 0u; }
static int my_view(void)                 /* (SEL + HOME: PERFORM's other view, for this part alone) */
{
    if (!my_lk || !my_pf())
        return 0;
    kfxm.myk[17] ^= 1u;
    changed();
    return 1;
}
static const page_t MY_DOOR = {.say = MY_SAY, .part = MY_PART, .here = my_here, .in = my_in, .load = my_load, .view = my_view, .name = my_name, .value = my_value, .norm = my_norm, .wait = my_wait, .turn = my_turn,
    .white = my_white, .lit = my_lit, .clear = my_sel_rec, .draw = my_draw};
#ifdef PLAT_HOST
static int my_probe(const char *name, int *v)   /* (host.c PROBE[]) mykey: the key in hand, 1..16; mysrc its page (MY_*); myitem what of it, from 1; mydn, mylat: the keys held, latched; mybk: a BLACK KEYS key's BKF_*;
                                          * mylk: PERFORM's part stays */
{
    if (!strcmp(name, "mykey"))
        *v = my_hand + 1;
    else if (!strcmp(name, "mysrc"))
        *v = (int)my_src(my_hand);
    else if (!strcmp(name, "myitem"))
        *v = my_src(my_hand) == MY_TRICK ? (int)(my_tcfg(my_hand) & 31u) : (int)my_item(my_hand) + 1;
    else if (!strcmp(name, "mydn"))
        *v = my_dn;
    else if (!strcmp(name, "mylat"))
        *v = my_lat;
    else if (!strcmp(name, "myfx"))
        *v = (int)(my_fxbits(0u) >> 1);
    else if (!strcmp(name, "mylk"))
        *v = my_lk;
    else if (!strcmp(name, "myall"))
        *v = my_all();
    else if (!strcmp(name, "mybk"))
        *v = my_src(my_hand) == MY_BLACK ? (int)my_bk(my_hand) : -1;
    else
        return 0;
    return 1;
}
#endif
