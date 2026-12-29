/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the OVERLAY page (ARP, PRD B-52; LOAF BREAKER: gone 0.1xx-0.243 for FILL, back in 0.244, FLEXOR: "the screen
 * from before with all the FX"). Each white key an effect over everything that plays (dsp/ovl.c), on while held, any
 * together; with LATCH a press switches its effect on and off (and latched ones stay on on the other pages). K1 the
 * amount of the effect touched last, K2 the rate of the ones on the beat, K3 the sweeps' length, K4 LATCH. The ARP
 * black key shares the effect touched last (0.9.27, ovl_last), and the white keys of the effects on are lit (seq.c
 * keys_lit). (Part of app.c's unity: included there in order.) */

static uint32_t ovl_held, ovl_latched;   /* bit OV_*: held down on this page; switched on (LATCH). (The one touched last: ui/ovl2.c ovl_last) */

static uint32_t ovl_pad_bits(void)       /* the ARP keys' effects on (0.9.45: each key its own) */
{
    uint32_t j, m = 0u;
    for (j = 0; j < 11u; j++)
        if (arpk_on(j))
            m |= 1u << arpk_fx(j);
#if LB_MYK
    m |= my_fxbits(0u);                  /* (HOME › MY KEYS') */
#endif
    return m;
}
static void ovl_push(void)
{
    uint32_t on = ovl_held | ovl_latched | ovl_pad_bits();
#if LB_FX2
    uint8_t a[OVL_N], k3[OVL_N - 16];
    uint32_t e, brk = 0u, kick = 0u, nod = 0u;     /* (those of the second sixteen that take the one, the other: ovl.h ovl_live) */
    for (e = 0; e < OVL_N; e++) {
        a[e] = (uint8_t)ov_amt(e);
        if (e > 15u) {
            k3[e - 16u] = (uint8_t)o2_get(e, 2u);
            brk |= (uint32_t)(o2_route(e) != TK_KICK) << e;
            kick |= (uint32_t)!(o2_route(e) & 1u) << e;
            nod |= (uint32_t)(o2_route(e) == TK_BRK) << e;
        }
    }
    o2_nodr = nod;
    ovl_set2(on & brk, on & kick, k3);
    {
        uint32_t j, lat = ovl_latched;   /* (latched: it does not land by itself) */
        for (j = 0; j < 11u; j++)
            lat |= arp_lat >> j & 1u ? 1u << arpk_fx(j) : 0u;
#if LB_MYK
        lat |= my_fxbits(1u);
#endif
        o2_line(on, lat);
    }
    ovl_set(on, a, set.ovl_rate, set.ovl_sweep);
#else
    ovl_set(on, set.ovl_amt, set.ovl_rate, set.ovl_sweep);
#endif
}
#if LB_VIS
static int vw_on(uint32_t now)           /* (each pass) a white key's effect has its picture now: held, on, over the page it was pressed for */
{
    uint32_t i, r = pg_row();
    for (i = 0; i < 16u; i++)
        if (!(ui.keys >> WK[i] & 1u))
            vw_k[i] = 0u;
    for (i = 0; i < 16u && !vw_k[vw_i]; i++)   /* (the last one let go: another still down, at once) */
        vw_i = (vw_i + 1u) & 15u;
    return vw_k[vw_i] && now - vw_t >= 300u && (r == R_OV || (LB_FX2 && r == R_OV + 1u) || r == R_MY || my_over()) &&
           (ovl_held | ovl_latched | ovl_pad_bits()) >> (vw_k[vw_i] - 1u) & 1u;
}
#endif
#if LB_FX2
static const char *no_kick_why(void);    /* (held.c) */
static uint32_t ov_heard(void) { return (ovl_held | ovl_latched | ovl_pad_bits()) & ~o2_hush(); }   /* (of those on, those that sound: the lights, the tiles) */
static int arpk_lit(uint32_t j) { return arpk_on(j) && ov_heard() >> arpk_fx(j) & 1u; }
static int ov_again(uint32_t e)          /* (latched, waiting under another on the line: a press brings it back, it isn't off) */
{
    if (!(OVL_ECHO >> e & 1u) || ov_heard() >> e & 1u)
        return 0;
    o2_was &= ~(1u << e);
    return 1;
}
static const char *ov_why(uint32_t e)    /* effect e, just pressed, does nothing: why (0: it does something) */
{
    uint32_t r = arp_route(e);
    if (!ov_amt(e) && !(OVL_AT0 >> e & 1u))
        return WY_ARP0;
    if (r == 2u)
        return kick_hold && kil_what() != KIL_DRUMS ? WY_KIL : e == OV_FOLLOW ? 0 : no_kick_why();   /* (FOLLOW: the break's own, whatever the pattern has) */
    return r == TK_BRK && kbrk_hold ? WY_KBR : 0;
}
static void ov_poll(void)                /* (each pass) RUSH, BACKSPIN latched play once: their latch goes as they end */
{
    static uint32_t was;
    uint32_t h = ov_heard(), m = OVL_ONCE & ~h, j, n = ovl_latched & m;
    ovl_latched &= ~m;
#if LB_MYK
    n |= my_fxbits(1u) & m;
    my_once(m);
#endif
    for (j = 0; j < 11u; j++)
        if (arp_lat >> j & 1u && m >> arpk_fx(j) & 1u) {
            arp_lat &= (uint16_t)~(1u << j);
            n = 1u;
        }
    if (n)
        ovl_push();
    if (h != was) {
        was = h;
        ui.redraw |= RG_BLOCKS | RG_FOOT;
    }
}
#else
#define arpk_lit(j) arpk_on(j)
#endif
static void ovl_pad_key(uint32_t j, int down)   /* GLOUPI BREAKS: the ARP black key j (0..10) down or up */
{
    uint16_t b = (uint16_t)(1u << (j % 11u));
    if (down) {                          /* (0.9.45: the key touched last: its knobs; the OVERLAY page's K1 its effect) */
        arp_foc = (uint8_t)(j % 11u);
        ovl_last_put(arpk_fx(j));
    }
    if (arpk_latch(j)) {                 /* LOAF BREAKER: K4 LATCH on: each press turns it on, or off */
#if LB_FX2
        if (down && !(arp_lat & b && ov_again(arpk_fx(j))))
#else
        if (down)
#endif
            arp_lat ^= b;
        arp_held &= (uint16_t)~b;
    } else {                             /* (off: on while held) */
        arp_held = (uint16_t)(down ? arp_held | b : arp_held & ~b);
        arp_lat &= (uint16_t)~b;         /* (0.9.95: a key turned to RISE, latched before: let go) */
        arp_lat &= (uint16_t)~b;
    }
    ovl_push();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}

/* EFFECTS (24 Dec 2026: its door): the sixteen white keys an effect each over what plays, on while held, any together; LATCH: a press on, a
 * press off. The one touched last is in hand: K1-K4 are its, ALGORITHM walks them unheard, and the ARP key touched last plays it */
#if LB_FX2
/* (26 Dec 2026) EFFECTS 2, its second part: effects 16 to 31. Each page has its own in hand: the one touched last if it is there, else the last
 * there since power-on: looking at a page changes no key */
static uint32_t ov_e(uint32_t p)
{
    static uint8_t at[2] = {0u, 16u};
    uint32_t e = ovl_last;
    if (e >> 4 == p)
        at[p] = (uint8_t)e;
    return at[p];
}
#define OV_PART pg_part()
#define OV_AT(p, i) (16u * (p) + (i))    /* (the effect of part p's white key i) */
#else
#define ov_e(p) ovl_last
#define OV_PART 0u
#define OV_AT(p, i) (i)
#endif
static void ov_hand(uint32_t e)
{
    if (!(arp_lat >> arpk_focus() & 1u))
        arpk_set_fx(arpk_focus(), e);    /* (0.9.45: the ARP key touched last plays it; 28 Dec 2026: latched, it goes on with its own) */
    ovl_last_put(e);
    dirty();
}
static int ov_white(uint32_t i, uint32_t down)
{
    uint32_t b = 1u << (i & 15u);
    if (i == PG_ASK)
        return 1;
#if LB_FX2
    b |= b << 16;                        /* (let go: whichever of the two pages it went down on) */
    if (down) {
        i = OV_AT(OV_PART, i);
        if (!ov_there(i))
            return 1;                    /* (an empty place) */
        b = 1u << i;
    }
#endif
    if (!down)
        ovl_held &= ~b;
    else {
#if LB_FX2
        const char *w = ov_why(i);
        int lat = i > 15u ? o2_latch() != 0u : set.ovl_latch && i != OV_RISE;
        ov_hand(i);
        if (w)
            foot_say(w);
#if LB_VIS
        vw_press(i, i);
#endif
        if (lat && ovl_latched & b && ov_again(i))
            ;
        else
#else
        int lat = set.ovl_latch && i != OV_RISE;   /* (0.9.95: RISE never latches) */
        ov_hand(i);
#if LB_VIS
        vw_press(i, i);
#endif
#endif
        if (lat)
            ovl_latched ^= b;
        else
            ovl_held |= b;
        app_say(OVL_NAME[i], lat ? (on_off(ovl_latched & b)) : "");
    }
    ovl_push();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    return 1;
}
#if LB_FX2
/* (27 Dec 2026, FLEXOR: "appliquer le même traitement des White keys allumées pour différencier les effets sur les touches blanches pour effets 1 et 2")
 * its lights: 2 4 .. 16 lit, 1 3 .. 15 dark, the GLOW too, an empty place always; those heard blink fast, those latched that wait (another has the
 * echo's line) on the beat */
static uint32_t kk_ref;                  /* (kkeys.c's, as leds() left them: the probes') */
static int8_t kk_act;
static uint32_t ov_lit(const brk_status_t *st)
{
    uint32_t i, e0 = OV_AT(OV_PART, 0u), on = ov_heard() >> e0, lat = ovl_latched >> e0, m = 0u,
             fast = plat_ms() / 62u & 1u, slow = st->bar16 >= 0 ? (uint32_t)st->bar16 >> 1 & 1u : plat_ms() / 250u & 1u;
    for (i = 0; i < 16u; i++) {
        uint32_t there = ov_there(e0 + i) != 0, up = on >> i & 1u ? fast : lat >> i & 1u ? slow : i & 1u;
        m |= (1u | (there && up ? 0u : 1u << 16)) << i;   /* (both bits: dark) */
        kk_ref |= (there & i) << i;
        if (on >> i & 1u)
            kk_act = (int8_t)i;
    }
    return m;
}
#else
static uint32_t ov_lit(const brk_status_t *st) { (void)st; return ovl_held | ovl_latched | ovl_pad_bits(); }
#endif
/* ------------------------------------------------ KEYS --- */
/* ARP, KEYS (24 Dec 2026: one tab for the three pages of before, its parts): what each black key does alone (PLAIN), with SEL (SEL +) and with REC
 * (REC +). Its bytes, 0.9.138's: the plain ones set.bkeys.bk[2..12] (1 + them here), SEL's kx2.selk, REC's rl_at, OCT-'s and OCT+'s set2.oct; a
 * 0 on SEL + and REC +: the key's own */
static uint32_t drum_bits(uint32_t d) { return d ? KDR_BIT[d - 1u] : KDR_ALL; }   /* (KDR KSN KHH KCP, 0 to 3) */
static void drum_out(void)               /* (28 Dec 2026: out: what the switches say, and what the keys down with LATCH OFF hold) */
{
    uint32_t d, m = drum_lat;
    for (d = 0; d < 4u; d++)
        if (drum_dn >> d & 1u)
            m |= drum_bits(d);
    drum_mute = (uint8_t)m;
}
static void drum_reach(void)             /* (28 Dec 2026: a drum switched off that no key switches any more, LATCH OFF or no key: it stayed out for good, on SAVE too) */
{
    uint32_t d, m = 0u;
    for (d = 0; d < 4u; d++)
        if (!KDR_LAT_OFF(d) && bk_has(BKF_KDR + d))
            m |= drum_bits(d);
    drum_lat &= (uint8_t)m;
}
static void bk_release_all(void)         /* (the layout has changed: whatever a key had on lets go) */
{
    uint32_t i;
    drum_dn = 0u;
    drum_reach();
    kbrk_hold = 0u;
    for (i = 0; i < BRK_NPADS; i++)
        brk_pad((int)i, 0);
    roll_held = 0xFFu;
    roll_dn = 0u;
    kroll = droll = 0u;
    half_lat = 0u;
    pad_latched = 0u;
    arp_held = arp_lat = 0u;
    ovl_push();
    kick_hold = 0u;
    ui.pad_focus = -1;
    ui.kil_focus = 0u;
    ui.x2_focus = 0u;
    kick_x2 = 0u;
#if LB_KM2
    if (k2_air | k2_crk) {               /* (22 Dec 2026: AIR, CRACK latched) */
        k2_air = k2_crk = 0u;
        changed_kick();
    }
#endif
}
static uint32_t ky_raw(uint32_t p, uint32_t j)   /* what key j does on layer p in the layout in use, as it is written: 1 + BKF_*, 0 its own
                                          * (j 11, 12: OCT-, OCT+, whose own is the pitch) */
{
#if LB_BK4
    if (p == 3u)
        return b4_fn(j);
#endif
    return p == 1u ? selb_fn(j) : p ? recb_fn(j) : j > 10u ? 0u : 1u + bk_plain(j);
}
static uint32_t ky_fn(uint32_t p, uint32_t j)    /* (and what it plays: its own the plain key's; 0: the pitch) */
{
    uint32_t f = ky_raw(p, j);
    return f ? f : ky_raw(0u, j);
}
static int ky_roll1(void) { return ky_fn(0u, 0u) - 1u <= PAD_ROLL32; }   /* (the TUTORIAL's two black keys, screen.c) */
static int ky_kil11(void) { return ky_fn(0u, 10u) == 1u + BKF_KIL; }
static uint32_t ky_j(uint32_t p) { return ui.bk_sel < (p ? 13u : 11u) ? ui.bk_sel : 0u; }   /* (the key in hand) */
static uint8_t *ky_at(uint32_t p, uint32_t j)    /* (its byte in YOURS; OCT-'s and OCT+'s are the player's own on every layout) */
{
#if LB_BK4
    if (p == 3u)
        return &kfxm.bk4[j];             /* (one row, the player's own on every layout, as OCT- and OCT+) */
#endif
    return !p ? &set.bkeys.bk[2u + j] : j > 10u ? &set2.oct[2u * p + j - 13u] : p == 1u ? &kx2.selk[j] : rl_at(j);
}
/* LOAF: the keys a new FM-1 has, and one after RESET, KEYS AND KNOBS (factory.c writes them: CHOPPAH's, KIL on the last; the CUSTOMs' FLEXOR's): YOURS,
 * whose card says LOAF while it holds them. 1 + BKF_*, the three layers, keys 1-11, OCT-, OCT+ */
#define KY_LOAFS (LB_KM2 && !LB_NOBRK && !LB_NOKICK)
#if KY_LOAFS
#define K_(f) (1u + BKF_##f)
#define P_(f) (1u + PAD_##f)
#if LB_CUSTOM
static const uint8_t KY_FACT[3][13] = {
    {P_(ROLL8), P_(ROLL16), P_(ROLL32), K_(PLY), K_(CHS), K_(TRI), K_(X4), K_(X2), K_(ARP), K_(BRC), K_(KIL), 0u, 0u},
    {P_(ROLL8), P_(ROLL16), P_(ROLL32), K_(ARP), P_(DUB), K_(ARP), P_(GATE), K_(ARP), P_(FILTER), P_(TAPESTOP), K_(KIL), K_(SPL), K_(BMX)},
    {K_(TRI), K_(X4), K_(X2), K_(AIR), K_(RSB), K_(PEQ), K_(XSB), K_(DRV), K_(DST), K_(KBR), K_(KIL), K_(SPL), K_(BMX)}};
static const uint8_t KY_ARP[4][2] = {{3u, OV_CHOP}, {5u, OV_JET}, {7u, OV_DIVE}, {8u, OV_LOFI}};   /* (its ARP keys' effects) */
#else
static const uint8_t KY_FACT[3][13] = {{P_(ROLL8), P_(ROLL16), P_(ROLL32), P_(REVERSE), P_(DUB), P_(HALF), P_(GATE), P_(RANDOM), K_(ARP),
                                        P_(TAPESTOP), K_(KIL), 0u, 0u}};
#endif
#undef K_
#undef P_
#endif
static int ky_yours(int loaf, uint32_t n)   /* YOURS's first n layers play LOAF's; 0: what they did until a hand came, CHOPPAH's keys on each */
{
    uint32_t p, j, own, f;
    for (p = 0; p < n; p++)
        for (j = 0; j < (loaf ? 13u : 11u); j++) {
            own = j > 10u ? 0u : 1u + (BK_THERE(set.bkeys.bk[2u + j]) ? set.bkeys.bk[2u + j] : BK_LAY[0][j]);
            f = !p || (p == 2u && j < 11u && !rl_ok()) ? 0u : *ky_at(p, j);   /* (rl_at tags its bytes: never on a look) */
            f = f && BK_THERE1(f) ? f : own;
#if KY_LOAFS
            own = !loaf ? 1u + BK_LAY[0][j] : KY_FACT[p][j] ? KY_FACT[p][j] : j > 10u ? 0u : KY_FACT[0][j];   /* (0: its own) */
#else
            own = loaf ? 255u : 1u + BK_LAY[0][j];
#endif
            if (f != own)
                return 0;
        }
    return 1;
}
static int ky_loaf(void)                 /* (LAYOUT's card reads LOAF) */
{
#if KY_LOAFS && LB_CUSTOM
    uint32_t i;
    for (i = 0; i < 4u; i++)
        if (arpk_fx(KY_ARP[i][0]) != KY_ARP[i][1])
            return 0;
#endif
    return LB_CUSTOM && bk_preset() == BKP_CUSTOM && ky_yours(1, 3u);
}
/* FLEXOR LAYOUT's two ARP keys have effects of their own, 5 RISE and 9 CHOP, and a key's effect is one for every layout (pads.c arpk_fx): YOURS's
 * two are put aside while it is in use and given back as it is left. (Until 24 Dec 2026 they stayed: LAYOUT walked end to end, YOURS's key 9
 * came back CHOP) */
#define FLAY_TAG 0x5Cu                   /* (kx2.rsv[52]: FLEXOR LAYOUT's own set, 0.9.78; 0x5B: 0.9.58's, key 5 RISE) */
#define FLAY_PTAG 0x9Bu                  /* (kx2.px_rsv[0], and [1] YOURS's two, a nibble each: bytes no version has written) */
#if LB_NOBRK                             /* (LOAF KICKER: key 11's ARP the BOOM) */
#define FLAY_A 10u, OV_BOOM
#define FLAY_B 10u, OV_BOOM
#define FLAY_KA 10u
#define FLAY_KB 10u
#else
#define FLAY_A 4u, OV_RISE
#define FLAY_B 8u, OV_CHOP
#define FLAY_KA 4u
#define FLAY_KB 8u
#endif
static void flexor_lay_fix(int force)    /* (0.9.58, FLEXOR: set once on an FM-1 on it and each time it is picked; changed after, they stay as changed) */
{
    if (bk_preset() != BKP_FLEXOR)
        return;
    if (!rl_ok()) {                      /* (0.9.93: its REC layer at once, where REC MODE was never set: 0.9.138 asks its bit) */
        (void)rl_at(0u);
        kx2.rsv[RL_RSV] |= 1u;
        dirty();
    }
    if (!force && kx2.rsv[52] == FLAY_TAG)
        return;
    arpk_set_fx(FLAY_A);
    arpk_set_fx(FLAY_B);
    kx2.rsv[52] = FLAY_TAG;
    dirty();
}
static void lay_fx(uint32_t n)           /* (26 Dec 2026: LOAF's and FLEXOR's ARP keys, as they are picked) */
{
    if (n == BKP_LOAF)
        arpk_set_fx(8u, OV_DIVE);
    else if (n == BKP_FLEX2) {
        arpk_set_fx(3u, OV_DIVE);
        arpk_set_fx(4u, OV_RISE);
    }
}
static int ky_all3(void) { return bk_preset() == BKP_FLEXOR || bk_preset() == BKP_FLEX2; }   /* (a ready layout that is the three layers) */
static void ky_layout(uint32_t n)        /* LAYOUT: which one is read, no more; YOURS's effects on keys 4, 5 and 9, the ready ones' ARP keys, wait in
                                          * kx2.px_rsv (FLAY_PTAG: 5 and 9 alone, until 26 Dec 2026) */
{
    uint8_t *w = kx2.px_rsv;
    if (n == bk_preset())
        return;
    if (n != BKP_CUSTOM) {
        if (w[0] != FLAY_PTAG && w[0] != FLAY_PTAG + 1u)
            w[1] = (uint8_t)(O2_KEEP(O2_YOURS, arpk_fx(FLAY_KA)) | O2_KEEP(O2_YOURS + 1u, arpk_fx(FLAY_KB)) << 4);
        if (w[0] != FLAY_PTAG + 1u)
            w[2] = (uint8_t)O2_KEEP(O2_YOURS + 2u, arpk_fx(3u));
        w[0] = FLAY_PTAG + 1u;
    } else if (w[0] == FLAY_PTAG || w[0] == FLAY_PTAG + 1u) {
        if (w[0] != FLAY_PTAG)
            arpk_set_fx(3u, O2_NUM(O2_YOURS + 2u, w[2] & 15u));
        arpk_set_fx(FLAY_KA, O2_NUM(O2_YOURS, w[1] & 15u));
        arpk_set_fx(FLAY_KB, O2_NUM(O2_YOURS + 1u, w[1] >> 4));
        w[0] = w[1] = w[2] = 0u;
    }
    set.bkeys.bk[1] = (uint8_t)n;
    flexor_lay_fix(1);
    lay_fx(n);
    bk_release_all();
    dirty();
}
static void bk_custom_of(void)           /* a ready layout edited: YOURS from here, its copy (0.9.78: FLEXOR LAYOUT's three layers) */
{
    uint32_t j, p = bk_preset();
    if (p == BKP_CUSTOM)
        return;
    for (j = 0; j < 11u; j++)
        set.bkeys.bk[2u + j] = bk_lay(p)[j];
    if (p == BKP_FLEXOR) {
        memcpy(kx2.selk, FLX_SEL, sizeof kx2.selk);
        for (j = 0; j < 11u; j++)
            *rl_at(j) = FLX_RL[j];
    } else if (p == BKP_FLEX2) {
        memset(kx2.selk, 0, sizeof kx2.selk);
        for (j = 0; rl_ok() && j < 11u; j++)
            *rl_at(j) = 0u;
    }
    memset(kx2.px_rsv, 0, 3u);           /* (its ARP keys' effects too) */
    set.bkeys.bk[1] = BKP_CUSTOM;
}
/* (26 Dec 2026, FLEXOR: "il ne faut plus qu'ils soient dans les ARP FX") an ARP key that had KICK X2, X4 or TRI, the effects of white keys 14-16 until
 * then, is that function's own black key from here, as it played; the three that took their places as a new FM-1 has them (app.c ovl_order_fix, once) */
static void ovl_kick_out(void)
{
    static const uint8_t F[3] = {BKF_X2, BKF_X4, BKF_TRI};
    uint8_t *w = kx2.px_rsv, *b;
    uint32_t j, p, e;
#if LB_FX2
    for (j = 0; j < 16u; j++)            /* (that save went through a firmware of before: its nibbles are the truth) */
        (void)o2_keep(j, 0u);
#endif
    for (j = 0; j < 11u; j++) {
        int s = w[0] == FLAY_PTAG && (j == FLAY_KA || j == FLAY_KB);   /* (YOURS's, put aside) */
        e = !s ? arpk_fx(j) : j == FLAY_KB ? w[1] >> 4 : w[1] & 15u;
        if (e < OV_OCT)
            continue;
        for (p = 0; p < 3u; p++)
            if (p < 2u || rl_ok()) {
                b = ky_at(p, j);
                if (*b == BKF_ARP + !!p)
                    *b = (uint8_t)(F[e - OV_OCT] + !!p);
            }
        if (!s)
            arpk_set_fx(j, OV_DIVE);
        else
            w[1] &= j == FLAY_KB ? 0x0Fu : 0xF0u;
    }
    if (ovl_last >= OV_OCT)
        set.ovl_pad &= (uint8_t)~15u;
    set.bkeys.bk[BK_ARPR_TAG] = ARPR_TAG;
    for (e = OV_OCT; e < 16u; e++) {
        set.ovl_amt[e] = e == OV_OCT ? 100u : 70u;
        arp_route_set(e, e == OV_OCT ? TK_BD : TK_ALL);
    }
}
/* THE FUNCTIONS OFFERED (SPEC 3.2), 1 + BKF_*: ITS OWN first (SEL +, REC +), then BREAK's, KICK's, DRUMS', K3's order and the grid's, ten a row.
 * The others (HRM SCK D+ DEN PNC GRT HIT SUB, MOT SCH MBD) play as ever on a key that has one, and K3 finds it again past the end (wheel_step) */
static const uint8_t KY_FN[] = {0u,
#if !LB_NOBRK
    1u + PAD_ROLL8, 1u + PAD_ROLL16, 1u + PAD_ROLL32, 1u + PAD_REVERSE, 1u + PAD_FREEZE, 1u + PAD_HALF, 1u + PAD_TAPESTOP, 1u + PAD_GATE,
    1u + PAD_RANDOM, 1u + PAD_FILTER, 1u + PAD_DUB, 1u + BKF_KBR, 1u + BKF_CHS, 1u + BKF_SPL, 1u + BKF_BRC, 1u + BKF_PLY, 1u + BKF_BTM,
    1u + BKF_BMX,
#endif
    1u + BKF_ARP, 1u + BKF_NTE,
#if LB_MYK
    1u + BKF_MYK,
#endif
#if !LB_NOKICK
    1u + BKF_KIL, 1u + BKF_X2, 1u + BKF_X4, 1u + BKF_TRI,
#if LB_KM2
    1u + BKF_AIR, 1u + BKF_CRK, 1u + BKF_RSB, 1u + BKF_MOD,
#endif
    1u + BKF_DRV, 1u + BKF_DST, 1u + BKF_SDR, 1u + BKF_SCR, 1u + BKF_WRK, 1u + BKF_PEQ, 1u + BKF_MEQ, 1u + BKF_XSB, 1u + BKF_KCK,
#endif
#if !LB_CUT_DRUMS                        /* (the CUSTOMs without a snare, a hat, a clap: none) */
    1u + BKF_SNR, 1u + BKF_HAT, 1u + BKF_CLP, 1u + BKF_KDR, 1u + BKF_KSN, 1u + BKF_KHH, 1u + BKF_KCP,
#endif
};
enum { KY_N = sizeof KY_FN, KY_T = LB_MYK ? 21 : 0, KY_B = LB_NOBRK ? 2 : 20 + LB_MYK, KY_K = LB_NOKICK ? 0 : LB_KM2 ? 17 : 13, KY_R = LB_CUT_DRUMS ? 4 : 5,
       KY_OWN = 10 * KY_R - 3, KY_DY = 65 / KY_R };   /* (its rows; ITS OWN's cell, three wide; a row's height) */
_Static_assert(KY_N == 1 + KY_B + KY_K + (LB_CUT_DRUMS ? 0 : 7), "the grid's three families");
static const char *const KY_FAM[KY_R] = {"BREAK", "", "KICK", ""
#if !LB_CUT_DRUMS
    , "DRUMS"
#endif
    };                                   /* (a row's: the Studio's table 6) */
#define KY_ODD(i) (KY_T && (i) == KY_T)   /* (BREAK's MYK: its two rows are full, the first cell left after KICK's) */
static uint32_t ky_cell(uint32_t i)      /* (KY_FN[i]'s: BREAK rows 0 and 1, KICK 2 and 3, DRUMS 4) */
{
    return !i ? KY_OWN : KY_ODD(i) ? 37u : i <= KY_B ? i - 1u : i <= KY_B + KY_K ? 19u + i - KY_B : 39u + i - KY_B - KY_K;
}
static uint16_t ky_col(uint32_t c) { return DR_COL[c < 20u || (KY_T && c == 37u) ? 1 : c < 40u ? 0 : 2]; }   /* (a cell's family's colour) */
#define O2_LAB(id, name, lab, ...) , lab
#if LB_FX2                                /* (27 Dec 2026: three letters, no key's own: tools/words_check.py. The public's sixteen as they were) */
static const char *const OV_A[OVL_N] = {"DIV", "RIS", "RAD", "CRU", "LFI", "DIS", "RIN", "CHP", "GTE", "DUK", "PAN", "BOM", "JET", "OCT", "SMA", "LCT"
                                     OVL2_LIST(O2_LAB)};
#else
static const char *const OV_A[OVL_N] = {"DIVE", "RISE", "RAD", "CRSH", "LOFI", "DIST", "RING", "CHOP", "GATE", "DUCK", "PAN", "BOOM", "JET",
                                         "OCT", "SMSH", "LCUT" OVL2_LIST(O2_LAB)};
#endif
static const char *bk_nm(uint32_t f, uint32_t j)   /* function f's short name, on key j: an ARP key says its effect (24 Dec 2026) */
{
    return f == BKF_ARP && j < 11u ? OV_A[arpk_fx(j)] : BKF_NAME[f];
}
static void bk_box(int32_t x, int32_t y, int32_t h, uint32_t f, uint32_t j, uint16_t c)   /* (it in a key's box, 20 wide; the public's four letters a pixel from its sides) */
{
    text_in(x - 1, y, 22, h, bk_nm(f, j), c, 0, 0);
}
static void ky_put(uint32_t p, uint32_t j, uint32_t v)   /* key j of layer p does v */
{
    if (j < 11u && (!p || ((!LB_BK4 || p < 3u) && ky_all3())))
        bk_custom_of();
    *ky_at(p, j) = (uint8_t)(p ? v : v - 1u);
    bk_release_all();
    dirty();
}
static int ky_keep(uint32_t p, uint32_t j)   /* (a ready layout's key given a function makes YOURS its copy: never over keys the player chose) */
{
    uint32_t b = bk_preset(), n = ky_all3() ? 3u : 1u;   /* (the layers it would write) */
    return j < 11u && (!LB_BK4 || p < 3u) && b != BKP_CUSTOM && (!p || n == 3u) && !ky_yours(0, n) && !ky_yours(1, n);
}
static const char *ky_wait(uint32_t p, uint32_t k) { return k == 2u && ky_keep(p, ky_j(p)) ? KY_FIRST : 0; }
static const char *ky_name(uint32_t p, uint32_t k)
{
    static const char *const N[3] = {"LAYOUT", "KEY", "FUNCTION"};
    uint32_t j = ky_j(p), f = ky_fn(p, j);
    return k < 3u ? N[k] : f && f <= 1u + PAD_ROLL32 ? "ROLLS" : f && KD_KEY(f - 1u) ? "TAKES" : j > 10u ? 0 : f == 1u + BKF_ARP ? "EFFECT" : f == 1u + BKF_NTE ? "NOTE" : 0;
}
static void ky_value(uint32_t p, uint32_t k, char *t)
{
    uint32_t j = ky_j(p), f = ky_raw(p, j);
    if (k == 1u && j < 11u) {
        int_text((int32_t)j + 1, t);
        return;
    }
    if (k == 3u && ky_fn(p, j) == 1u + BKF_NTE) {
        nte_text(j, t);
        return;
    }
    if (k == 3u && (f = ky_fn(p, j)) != 0u && KD_KEY(f - 1u)) {
        text_cat(t, kdo_text());
        return;
    }
    f = ky_raw(p, j);
    text_cat(t, !k ? (ky_loaf() ? KY_LOAF : BKP_NAME[bk_preset()]) : k == 1u ? CARD_OCT[j - 11u] :
             k == 2u ? (f ? BKF_LONG[f - 1u] : KY_ITS) : ky_fn(p, j) == 1u + BKF_ARP ? OVL_NAME[arpk_fx(j)] : ROLL_THRU_NAME[roll_tk()]);
}
/* LAYOUT's wheel (26 Dec 2026): LOAF, FLEXOR, YOURS; the CUSTOMs' LOAF is YOURS as a new one has it. One a save has and the wheel hasn't (CHOPPAH) plays on
 * and is left by the first detent, for the wheel's first */
static const uint8_t KY_W[] = {
#if !LB_CUSTOM
    BKP_LOAF,
#endif
    KY_LOAFS && !LB_CUSTOM ? BKP_FLEX2 : BKP_FLEXOR, BKP_CUSTOM};   /* (the CUSTOMs': FLEXOR's three layers, theirs) */
static int32_t ky_wat(void)              /* (where it is; -1: off it) */
{
    int32_t i = sizeof KY_W;
    while (--i >= 0 && KY_W[i] != bk_preset())
        ;
    return i;
}
#if LB_MYOPT
#define KY_OFF(v) ((v) == 1u + BKF_MYK && !MY_THERE)   /* (MY KEYS off in GLO: its black key isn't in sight) */
#else
#define KY_OFF(v) 0
#endif
static void ky_turn(uint32_t p, uint32_t k, int32_t d)
{
    uint32_t j = ky_j(p), f = ky_raw(p, j), v = f;
    if (!k)
        ky_layout(KY_W[clamp((int32_t)ky_wat() + d, 0, (int32_t)sizeof KY_W - 1)]);
    else if (k == 1u)
        ui.bk_sel = (uint8_t)clamp((int32_t)j + d, 0, p ? 12 : 10);
    else if (k == 2u) {
        const uint8_t *l = KY_FN + !p;   /* (PLAIN: no ITS OWN) */
        uint32_t n = KY_N - !p, w;
        do {                             /* (round; an ARP or an NTE key is one of the eleven) */
            w = wheel_step(v, d, l, n);
            v = w != v ? w : l[d > 0 ? 0u : n - 1u];
        } while ((j > 10u && (v == 1u + BKF_ARP || v == 1u + BKF_NTE)) || KY_OFF(v));
        ky_put(p, j, v);
    } else if ((f = ky_fn(p, j)) <= 1u + PAD_ROLL32)
        roll_thru_turn(d);
    else if (KD_KEY(f - 1u))
        kdo_turn(d);
    else if (f == 1u + BKF_NTE)
        ntk_set(j, ntk_note(j) + d, ntk_tgt(j));
    else {                               /* (0.9.45, FLEXOR: an ARP key's own effect, one for its three layers) */
        f = ovl_next(arpk_fx(j), d);
        arpk_set_fx(j, f);
        if (arpk_focus() == j)
            ovl_last_put(f);
        ovl_push();
    }
    dirty();
}
static int ky_black(uint32_t i)          /* (a black key pressed picks itself and does its job, the part shown's, pads.c bk_layer: OCT- and OCT+ where
                                          * they have one) */
{
    if (i < 11u || pg_part())
        ui.bk_sel = (uint8_t)i;
    return 0;
}
/* the picture (4 Dec 2026, FLEXOR: "une vue globale ... garder les touches noires en visuel"): the eleven keys as the FM-1 has them (3, 2, 3, 2, 1), what
 * each does on this layer, the one in hand lit (grey: its own there); that function in full, and OCT-'s and OCT+'s; then every function by
 * family, the key's lit, those on another key of the layer white */
/* (28 Dec 2026, FLEXOR: "faire ressortir ARP ... ce n'est pas un simple effet, c'est 32 effets différents": ARP's cell on a
 * colour of its own, and which of how many at the right of the line) */
static void ky_of(int32_t x, uint32_t n, uint32_t of, const char *w)   /* (x: where the line ends; no room for the word: the figures alone, or none) */
{
    char t[20] = "";
    int32_t e = pg_part() ? 147 : 236;   /* (SEL's, REC's: OCT-'s box and OCT+'s are there) */
    cat_num(t, "", (int32_t)n, " OF ");
    cat_num(t, "", (int32_t)of, "");
    x += 8 + text_w(&FONT_XS, t);
    if (x + text_w(&FONT_XS, w) <= e)
        text_cat(t, w);
    if (x <= e)
        cv_right(e, 29, &FONT_XS, t, DR_COL[3]);
}
static void ky_draw(const brk_status_t *st, uint32_t now)
{
    static const uint8_t GRP[11] = {0, 0, 0, 1, 1, 2, 2, 2, 3, 3, 4};
    uint32_t p = pg_part(), s = ky_j(p), cur = ky_raw(p, s), used[2] = {0u, 0u}, band, i, f;
    (void)st, (void)now;
    for (i = 0; i < (p ? 13u : 11u); i++)
        if (i != s && (f = ky_raw(p, i)) != 0u)
            used[(f - 1u) >> 5] |= 1u << ((f - 1u) & 31u);
    for (band = 0; band < 2u; band++) {  /* (64..123, 124..173) */
        cv_new(band ? 50u : 60u);
        cv_oy = -(int32_t)band * 60;
        for (i = 0; !band && i < (p ? 13u : 11u); i++) {
            int32_t x = i > 10u ? 152 + (int32_t)(i - 11u) * 44 : 1 + (int32_t)i * 21 + GRP[i] * 2, y = i > 10u ? 30 : 1, h = i > 10u ? 13 : 28,
                    w = i > 10u ? 43 : 20;
            uint16_t c = i == s ? C_BLACK : ky_raw(p, i) ? C_WHITE : C_GRAY;
            char t[4] = "";
            f = ky_fn(p, i);
            cv_rect(x, y, w, h, i == s ? C_HI : C_BLOCK);
            LC_LOOSE(1);                 /* (its number over its name, OCT before its own: two words a box) */
            if (i > 10u) {
                text_in(x, y, 23, h, CARD_OCT[i - 11u], i == s ? C_BLACK : C_GRAY, 0, 0);
                text_in(x + 22, y, 21, h, f ? BKF_NAME[f - 1u] : "-", c, 0, 0);
            } else {
                int_text((int32_t)i + 1, t);
                text_in(x, y, w, 14, t, i == s ? C_BLACK : C_DIM, 0, 0);
            }
            LC_LOOSE(0);
            if (i < 11u)
                bk_box(x, y + 14, 13, f - 1u, i, c);
        }
        if (!band) {                     /* (the line: its family, its name; ITS OWN and what that is) */
            char t[28] = "";
            int32_t x = 4;
            for (i = 1; i < KY_N && KY_FN[i] != cur; i++)
                ;
            if (cur && i < KY_N)
                x = cv_xs(x, 29, KY_FAM[KY_ODD(i) ? 0u : ky_cell(i) / 20u * 2u], ky_col(ky_cell(i))) + 6;
            f = ky_fn(p, s);
            if (!cur)
                text_cat(t, KY_ITS ": ");
            text_cat(t, !f ? (s > 11u ? "PITCH UP" : "PITCH DOWN") : BKF_LONG[f - 1u]);
            if (f == 1u + BKF_ARP && s < 11u) {
                cat_two(t, " ", OVL_NAME[arpk_fx(s)]);
            }
            x = cv_xs(x, 29, t, C_HI);
            if (f == 1u + BKF_ARP && s < 11u)
                ky_of(x, arpk_fx(s) + 1u, OVL_N, " EFFECTS");
        }
        for (i = !p; i < KY_N; i++) {
            uint32_t c = ky_cell(i), v = KY_FN[i];
            int32_t x = 2 + (int32_t)(c % 10u) * 23, y = 45 + (int32_t)(c / 10u) * KY_DY, w = v ? 22 : 68;
            int on = v == cur, use = v && used[(v - 1u) >> 5] >> ((v - 1u) & 31u) & 1u, many = v == 1u + BKF_ARP;
            if (KY_OFF(v) && !on)
                continue;
            cv_rect(x, y, w, KY_DY - 1, on ? C_HI : many ? RGB(96, 48, 160) : C_BLOCK);
            cv_rect(x, y, 2, KY_DY - 1, v ? ky_col(c) : C_GRAY);
            text_in(x + 1, y, w, KY_DY - 1, v ? BKF_NAME[v - 1u] : KY_ITS, on ? C_BLACK : use ? C_WHITE : many ? RGB(208, 176, 255) : C_GRAY, 0, 0);
        }
        cv_oy = 0;
        cv_put(64u + band * 60u);
    }
}
static int ky_here(uint32_t p) { return p != 2u || rec_bk(); }   /* (REC + : while REC MODE gives it a layer) */
static const page_t KY_DOOR = {.say = KY_SAY, .part = KY_PART, .here = ky_here, .name = ky_name, .value = ky_value, .wait = ky_wait, .turn = ky_turn,
    .black = ky_black, .draw = ky_draw};

static int ov_algo(int32_t d)            /* (0.9.52, FLEXOR: ALGORITHM, the effect K1-K3 tune: the next or the one before, round, nothing played) */
{
#if LB_FX2
    uint32_t p = OV_PART, e = ov_e(p);
    do                                   /* (round the page's own) */
        e = OV_AT(p, (e + (d > 0 ? 1u : 15u)) & 15u);
    while (!ov_there(e));
    ov_hand(e);
#else
    ov_hand(ovl_next(ovl_last, d));
#endif
    ovl_push();
    app_say("EFFECT", OVL_NAME[ovl_last]);
    return 1;
}
/* the effect in hand's four */
static const char *ov_name(uint32_t p, uint32_t k)
{
    int tk = ovl_time_kind(ov_e(p));
    (void)p;
    return k == 3u ? (ov_e(p) == OV_RISE ? "RETURN" : "LATCH") : k == 0u ? O2_K1_NAME(ov_e(p)) : k == 1u ? "TAKES" :
           O2_K3_NAME(ov_e(p), tk == 1 ? "RATE" : tk ? "SWEEP" : 0);
}
#if LB_FX2
#define OV_LAT(e) ((e) > 15u ? o2_latch() != 0u : set.ovl_latch)   /* (each page its own) */
#else
#define OV_LAT(e) set.ovl_latch
#endif
static void ov_value(uint32_t p, uint32_t k, char *t)
{
    (void)p;
    if (!k) {
        num_unit(ov_amt(ov_e(p)), t, " %");
        return;
    }
    text_cat(t, k == 1u ? ARP_THRU[arp_route(ov_e(p))] : k == 2u ? O2_K3_TEXT(ov_e(p), ovl_time_kind(ov_e(p)) == 1 ? OVL_RATE_NAME[set.ovl_rate & 3u] :
             OVL_SWEEP_NAME[set.ovl_sweep & 3u]) : ov_e(p) == OV_RISE ? rise_ret_name() : on_off(OV_LAT(ov_e(p))));
}
static float ov_norm(uint32_t p, uint32_t k) { (void)p; return k ? -1.0f : (float)ov_amt(ov_e(p)) * 0.01f; }
static void ov_turn(uint32_t p, uint32_t k, int32_t d)
{
    (void)p;
    if (!k)
        ov_amt_put(ov_e(p), by_pct((int32_t)ov_amt(ov_e(p)), d));
    else if (k == 1u)                    /* (0.9.50, FLEXOR: each effect its own) */
        arp_thru_turn(ov_e(p), d);
    else if (k == 2u) {
#if LB_FX2
        if (ov_e(p) > 15u)
            o2_k3_turn(ov_e(p), d);
        else
#endif
        if (ovl_time_kind(ov_e(p)) == 1)
            u8_by(&set.ovl_rate, d, 0, 3);
        else
            sweep_turn(d);
    } else if (ov_e(p) == OV_RISE)
        rise_ret_turn(d);
    else {
#if LB_FX2
        if (ov_e(p) > 15u)
            (void)o2_keep(O2_LATCH, d > 0 ? 16u : 0u);
        else
#endif
        set.ovl_latch = d > 0;
        if (d < 0)
#if LB_FX2
            ovl_latched &= ov_e(p) > 15u ? 0xFFFFu : ~0xFFFFu;
#else
            ovl_latched = 0u;            /* (back to held: what was latched lets go) */
#endif
    }
    changed();
    ovl_push();
}
/* the picture: sixteen tiles in key order, four by four: the effect's name, under it what it takes when it isn't ALL and its key's number,
 * its amount along the bottom. Sounding lit, latched amber round it, the one in hand white. (EFFECTS 2's firmware: 2 4 .. 16 on a lighter ground) */
#if LB_FX2
#define OV_ON ov_heard()
#define OV_UP(e, i) (((i) & 1u) && ov_there(e))
#define OV_WAITS lat           /* (latched, waiting for the line: its name amber too) */
#else
#define OV_UP(e, i) 0
#define OV_WAITS 0
#define OV_ON (ovl_held | ovl_latched | ovl_pad_bits())
#endif
static void ov_draw(const brk_status_t *st, uint32_t now)
{
    const uint32_t p = OV_PART;
    uint32_t band, i, on = ovl_sounding() | OV_ON;
    char t[4];
    (void)st, (void)now, (void)p;
    for (band = 0; band < 2u; band++) {
        cv_new(52);
        for (i = band * 8u; i < band * 8u + 8u; i++) {
            const uint32_t e = OV_AT(p, i);
            int32_t x = 1 + (int32_t)(i % 4u) * 60, y = (int32_t)((i / 4u) & 1u) * 26;
            int lit = on >> e & 1u, lat = ovl_latched >> e & 1u, sel = e == ov_e(p);
            const int up = OV_UP(e, i);  /* (its white key lit at rest: a lighter ground, a lighter number) */
            cv_rect(x, y, 57, 24, lit ? C_HI : lat ? C_AMB : sel ? C_WHITE : C_LINE);
            cv_rect(x + 1, y + 1, 55, 22, lit ? C_HI : up ? C_LINE : C_BLOCK);
            t[0] = 0;
            int_text((int32_t)i + 1, t);
#if LB_FX2
            if (!ov_there(e)) {          /* (an empty place: its key's number alone) */
                text_in(x + 38, y + 12, 18, 8, t, C_DIM, 0, 0);
                continue;
            }
#endif
            text_in(x + 1, y + 1, 55, 11, OVL_NAME[e], lit ? C_BLACK : OV_WAITS ? C_AMB : sel ? C_HI : C_GRAY, 1, 1);
            text_in(x + 38, y + 12, 18, 8, t, lit ? C_BLACK : up ? C_GRAY : C_DIM, 0, 0);
            if (arp_route(e))
                text_in(x + 1, y + 12, 36, 8, arp_route(e) == TK_BD ? "B+DRUMS" : ARP_THRU[arp_route(e)], lit ? C_BLACK : C_AMB, 0, 1);
            cv_rect(x + 3, y + 21, 51, 2, lit ? C_BLOCK_HI : up ? C_BLOCK : C_LINE);
            cv_rect(x + 3, y + 21, (int32_t)ov_amt(e) * 51 / 100, 2, lit ? C_BLACK : lat ? C_AMB : C_GRAY);
        }
        cv_put(88u + band * 52u);
    }
}
#if LB_FX2
static const char *ov_wait(uint32_t p, uint32_t k)   /* (made in brk.c or in kick.c: its TAKES is that one, always) */
{
    uint32_t m = k == 1u ? o2_only(ov_e(p)) : 0u;
    return m ? OV_ONLY[m - 1u] : 0;
}
#endif
static const page_t OV_DOOR = {.say = OV_SAY, .name = ov_name, .value = ov_value, .norm = ov_norm, .turn = ov_turn, .algo = ov_algo,
#if LB_FX2
    .wait = ov_wait,
#endif
    .white = ov_white, .lit = ov_lit, .draw = ov_draw};
#ifdef PLAT_HOST
/* (host.c CMD[]) foot TEXT: the line said in the cards' place, whole; foot -: none. ksw N: LFO's KICK SWITCH as a save holds it, its knob gone;
 * arpoff 1: the ARP keys switched OFF by the knob they had (set.ovl_pad bit 5); recbtn N: the REC button's function as a save of 0.9.58 to
 * 0.9.92 has it (kx2.rsv[50]); arpfx K NAME: ARP key K's effect, spaces as _. yours keep: the
 * player's three layers as they are, 37 keys and the eleven effects; yours same, yours other: they are those again, or not */
static int host_fails;                   /* (host.c's) */
static int ky_cmd(const char *cmd, const char *a, const char *b)
{
    uint32_t e;
    size_t n;
    if (!strcmp(cmd, "foot")) {
        const char *t = strstr(plat_host_line, "foot") + 4, *f = foot_l ? foot_l : "-";
        t += strspn(t, " ");
        n = strcspn(t, "\r\n#");
        while (n && t[n - 1u] == ' ')
            n--;
        n = strlen(f) != n || strncmp(f, t, n);
        host_fails += (int)n;
        printf("%s foot %s\n", n ? "FAIL" : "  ok", f);
    } else if (!strcmp(cmd, "ksw"))
        ksw_put((uint32_t)atoi(a));
    else if (!strcmp(cmd, "arpoff"))
        u8_bit(&set.ovl_pad, 32u, atoi(a));
    else if (!strcmp(cmd, "recbtn"))
        kx2.rsv[50] = (uint8_t)atoi(a);
    else if (!strcmp(cmd, "arpold"))     /* (arpold: the ARP effects' numbers as a save of 0.9.55 to VERSION 13 has them, 13-15 the kick's) */
        set.bkeys.bk[BK_ARPR_TAG] = 0x7Du;
    else if (!strcmp(cmd, "arpfx")) {
        for (e = 0; e < OVL_N; e++) {
            if (!OVL_NAME[e])            /* (an empty place of EFFECTS 2) */
                continue;
            for (n = 0; b[n] && (OVL_NAME[e][n] == ' ' ? '_' : OVL_NAME[e][n]) == b[n]; n++)
                ;
            if (!b[n] && !OVL_NAME[e][n])
                break;
        }
        host_fails += e >= OVL_N;
        arpk_set_fx((uint32_t)atoi(a) - 1u, e < OVL_N ? e : 0u);
        if (e >= OVL_N)
            printf("FAIL arpfx %s %s\n", a, b);
    } else if (!strcmp(cmd, "yours")) {
        static uint8_t was[50];
        uint8_t is[50] = {0};
        uint32_t p, j;
        for (p = 0, n = 0; p < 3u; p++)
            for (j = 0; j < (p ? 13u : 11u); j++)
                is[n++] = p == 2u && j < 11u && !rl_ok() ? 0u : *ky_at(p, j);
        for (j = 0; j < 11u; j++)
            is[n++] = (uint8_t)arpk_fx(j);
        e = !strcmp(a, "keep") ? 0u : (uint32_t)((memcmp(is, was, sizeof is) != 0) != !strcmp(a, "other"));
        if (!strcmp(a, "keep"))
            memcpy(was, is, sizeof is);
        host_fails += (int)e;
        printf("%s yours %s\n", e ? "FAIL" : "  ok", a);
    } else
        return 0;
    return 1;
}
#endif
/* (27 Dec 2026, for room: written out at four places) the black key i lit, its function being f */
static __attribute__((noinline)) int key_lit(uint32_t f, uint32_t i, const brk_status_t *st)
{
    return f == BKF_ARP ? arpk_lit(i) : f == BKF_NTE ? ntk_on(i) : bkf_lit(f, st);
}
