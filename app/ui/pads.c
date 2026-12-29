/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the black-key pads: their own settings (K1-K4 while held) and their animations. (Part of app.c's unity:
 * included there in order.) */

/* -------------------------------------------------- the pads' own settings --- */
static void ovl_push(void);              /* (ovl.c) */
#define TK_BDN "BRK+DRUMS"               /* (28 Dec 2026, FLEXOR: "une option break + drums": the break, the snare, the hat and the clap, never the kick) */
#define TK_KDN "KICK+DRUMS"
static const char *const THRU_NAME[4] = {"ALL", "BREAK", TK_KDN, TK_BDN};   /* VINYL's THRU (its KICK has always slowed the drums too) */
static const char *const ARP_THRU[4] = {"ALL", "BREAK", "KICK", TK_BDN};   /* (0.9.29, FLEXOR: what an ARP effect takes: 0 the whole mix,
                                          * 1 the break, 2 the kick: EFFECTS' K2 TAKES) */
static uint32_t tk_turn(uint32_t code, int32_t d, uint32_t lo)   /* a TK_* turned: BREAK, BRK+DRUMS, KICK, ALL (lo 1, a place skipped: no BRK+DRUMS) */
{
    static const uint8_t AT[4] = {TK_BRK, TK_BD, TK_KICK, TK_ALL}, POS[4] = {3u, 0u, 2u, 1u};
    int32_t p = by_one((int32_t)POS[code & 3u], d, 3);
    if (lo && p == 1)
        p = d > 0 ? 2 : 0;
    return AT[p];
}
static void arp_thru_turn(uint32_t e, int32_t d)   /* BREAK, KICK, ALL in that order (FLEXOR); 0.9.50, FLEXOR: each
                                          * effect its own (app.c arp_route), saved */
{
#if LB_NOKICK                             /* (LOAF BREAKER BREAK v2: no kick: BREAK, THRU) */
    uint32_t c = d > 0 ? 0u : 1u;
#else
#if LB_FX2
    uint32_t c = tk_turn(arp_route(e), d, e == OV_TCUT);   /* (TAIL CUT: the break's slices, the kick's tails; the drums have theirs) */
#else
    uint32_t c = tk_turn(arp_route(e), d, 0u);
#endif
#endif
    arp_route_set(e, c);
}
/* LOAF BREAKER (0.9.45, FLEXOR): every black key set to ARP is its own: its effect and its LATCH, several sounding at
 * once (THRU, ON / OFF, RATE, SWEEP and each effect's amount shared). Kept in rsv2 (v0.52's fills' bytes), tagged
 * ARPK_TAG in rsv2[0]: rsv2[1..6] an effect a nibble, key j's at 1 + j / 2 (even j the low nibble), the LATCH bits of
 * keys 0-7 in rsv2[7], of keys 8-10 in rsv2[6]'s bits 4-6. Untagged (an older save, a reset): every key ovl_pad's
 * (bits 0-3 the effect, bit 4 LATCH), as when there was one ARP for all */
#define ARPK_TAG 0xA7u
static uint16_t arp_held, arp_lat;       /* (bit j: ARP key j held; switched on, LATCH) */
static uint8_t arp_foc;                  /* the ARP key touched last: its knobs, the OVERLAY page's touches */
static uint32_t arpk_fx(uint32_t j)
{
    j %= 11u;
    if (set.rsv2[0] != ARPK_TAG)
        return ovl_last;
    return O2_NUM(j, (uint32_t)(set.rsv2[1u + j / 2u] >> (j & 1u ? 4 : 0)) & 15u);
}
static uint32_t arpk_latch(uint32_t j)
{
    j %= 11u;
    if (arpk_fx(j) == OV_RISE)
        return 0u;                       /* (0.9.95, FLEXOR: RISE never latches: RETURN instead) */
    if (set.rsv2[0] != ARPK_TAG)
        return (uint32_t)(set.ovl_pad >> 4) & 1u;
    return j < 8u ? (uint32_t)(set.rsv2[7] >> j) & 1u : (uint32_t)(set.rsv2[6] >> (j - 4u)) & 1u;
}
static void arpk_own(void)               /* (untagged: each key takes ovl_pad's, then its own) */
{
    uint32_t e = set.ovl_pad & 15u, l = (uint32_t)(set.ovl_pad >> 4) & 1u, i;
    if (set.rsv2[0] == ARPK_TAG)
        return;
    set.rsv2[0] = ARPK_TAG;
    for (i = 1u; i <= 5u; i++)
        set.rsv2[i] = (uint8_t)(e | e << 4);
    set.rsv2[6] = (uint8_t)(e | (l ? 0x70u : 0u));
    set.rsv2[7] = l ? 0xFFu : 0u;
#if LB_FX2
    for (e = ovl_last, i = 0; i < 11u; i++)
        (void)o2_keep(i, e);
#endif
}
static void arpk_set_fx(uint32_t j, uint32_t e)
{
    uint8_t *b;
    j %= 11u;
    arpk_own();
#if LB_FX2
    (void)o2_keep(j, e);                 /* (its number, past 15) */
#endif
    b = &set.rsv2[1u + j / 2u];
    *b = (uint8_t)(j & 1u ? (*b & 0x0Fu) | (e & 15u) << 4 : (*b & 0xF0u) | (e & 15u));
}
static void arpk_set_latch(uint32_t j, int on)
{
    uint8_t *b, m;
    j %= 11u;
    arpk_own();
    b = j < 8u ? &set.rsv2[7] : &set.rsv2[6];
    m = (uint8_t)(1u << (j < 8u ? j : j - 4u));
    u8_bit(b, m, on);
}
static int arpk_on(uint32_t j)           /* (ARP key j sounding its effect; 28 Dec 2026: ARP on whichever layer: bk_fn, the key's plain one once
                                          * it is up, let go of an effect latched with SEL or REC) */
{
    j %= 11u;
    return ((arp_held | arp_lat) >> j & 1u) && !(set.ovl_pad & 32u) && bk_does(j, BKF_ARP);   /* (bit 5: K3 OFF) */
}
static uint32_t arpk_count(void)         /* (the ARP keys in the layout) */
{
    uint32_t j, n = 0u;
    for (j = 0; j < 11u; j++)
        n += bk_fn(j) == BKF_ARP;
    return n;
}
static uint32_t bk_down(uint32_t j, uint32_t f)   /* (28 Dec 2026: key j, function f's touched last; let go while another key of f is held: that one) */
{
    uint32_t i;
    if (!(ui.keys >> BK[j] & 1u))
        for (i = 0; i < 11u; i++)
            if (ui.keys >> BK[i] & 1u && bk_fn(i) == f)
                return i;
    return j;
}
static uint32_t arpk_focus(void)         /* (the ARP key its knobs turn: bk_down; none yet, or no longer ARP: the layout's first) */
{
    uint32_t j;
    if (bk_fn(arp_foc % 11u) != BKF_ARP)
        for (j = 0; j < 11u; j++)
            if (bk_fn(j) == BKF_ARP) {
                arp_foc = (uint8_t)j;
                break;
            }
    return bk_down(arp_foc % 11u, BKF_ARP);
}
/* (8 Dec 2026, FLEXOR: "une touche noire qui me permette de changer la hauteur des notes pour jouer une autre note,
 * donc avec un latch ou pas, et avec des notes assignables ... plusieurs black keys avec ... plusieurs notes différentes.
 * Tout comme je peux mettre plusieurs harpes"): NTE, each key its own NOTE (-24..+24 semitones), TARGET (the kick's
 * hits, the breaks' PITCH, both) and LATCH (app.c ntk_*, set2.nte). Held: its note while held; LATCH: a press on, the
 * same key again off, another latched key takes over. Several at once: the one pressed last sounds (a key held over a
 * latched one, then the latched one again when let go) */
static uint16_t nte_held, nte_lat;       /* (bit j: NTE key j held without LATCH; the one latched on) */
static uint8_t nte_foc, nte_cur = 0xFFu; /* the NTE key touched last (its knobs: ntk_focus); the one sounding (0xFF none) */
static uint32_t ntk_focus(void) { return bk_down(nte_foc, BKF_NTE); }
static uint32_t nte_ord[11], nte_cnt;    /* (the presses' order: the last held sounds) */
static void nte_text(uint32_t j, char *t)   /* (its NOTE: +7 ST) */
{
    int32_t n = ntk_note(j);
    t[0] = n > 0 ? '+' : 0;
    int_text(n, t + (n > 0));
    text_cat(t, " ST");
}
static int ntk_on(uint32_t j) { return nte_cur == j % 11u; }
static void ntk_key(uint32_t j, int dn)
{
    uint16_t b;
    j %= 11u;
    b = (uint16_t)(1u << j);
    if (!dn) {
        nte_held &= (uint16_t)~b;
        return;
    }
    nte_foc = (uint8_t)j;
    nte_ord[j] = ++nte_cnt;
    if (ntk_latch(j))
        nte_lat = nte_lat & b ? 0u : b;   /* (one latched at a time: a press on, again off) */
    else
        nte_held |= b;
}
static void nte_poll(void)               /* (each frame: the key sounding, its note on the kick and the break) */
{
    uint32_t j, cur = 0xFFu, best = 0u;
    for (j = 0; j < 11u; j++) {
        if (!bk_does(j, BKF_NTE))      /* (on any layer: its LATCH can always be undone) */
            nte_held &= (uint16_t)~(1u << j), nte_lat &= (uint16_t)~(1u << j);
        if (nte_held >> j & 1u && nte_ord[j] >= best)
            best = nte_ord[j], cur = j;
    }
    if (cur == 0xFFu && nte_lat)
        for (j = 0; j < 11u; j++)
            if (nte_lat >> j & 1u)
                cur = j;
    {
        int32_t n = cur == 0xFFu ? 0 : ntk_note(cur);
        uint32_t t = cur == 0xFFu ? NT_KICK : ntk_tgt(cur);
        float kf = n && t != NT_BREAK ? brk_exp2f((float)n * (1.0f / 12.0f)) : 1.0f;
        int8_t bs = (int8_t)(t != NT_KICK ? n : 0);
        if (cur != nte_cur)
            ui.redraw |= RG_BLOCKS;
        nte_cur = (uint8_t)cur;
        if (kf != nte_kf)
            nte_kf = kf;
        if (bs != nte_bs) {
            nte_bs = bs;
            brk_pitch((float)(set.pitch + nte_bs));
        }
    }
}
static const char *const NT_NAME[NT_N] = {"KICK", "BREAK", "BOTH"};
static int ovl_pad_on(void);
/* LOAF BREAKER: the three roll pads' THRU (MIX › SENDS K4 since 0.9.40, FLEXOR: their K2 the break's filter, to roll
 * and filter at once; K2 0.245-0.9.39; set.pads.rsv[0]): 0 BREAK (the roll as ever), 1 KICK (the kick rolled
 * at the pad's rate, the break left alone), 2 BRK+KICK; 28 Dec 2026: 3 BRK+DRUMS, 4 ALL, roll_tk. kroll: the pad rolling the kick (app.c's render), droll the drums */
static void drum_latch(uint32_t d);      /* (main.c) */
static const char *const ROLL_THRU_NAME[5] = {"BREAK", "KICK", "BRK+KICK", TK_BDN, "ALL"};
static uint8_t roll_held = 0xFFu;        /* the roll pad held (0xFF none) */
static uint8_t roll_dn;                  /* (those down, a bit each) */
static int8_t build_stut = -1;           /* (a build's break roll: the roll pad it holds, -1 none) */
static uint32_t roll_th(void) { return MFX_NOROLLTHRU ? 0u : roll_tk(); }
static void roll_put(int32_t pad)        /* (28 Dec 2026: the engine has one bit a pad: on while a finger rolls the break with it, or a build does: neither ends the other's) */
{
    brk_pad(pad, pad == build_stut || (roll_dn >> pad & 1u && roll_th() != 1u));
}
static void roll_ask(void)               /* (the kick's roll, the drums') */
{
    const uint32_t th = roll_th(), q = roll_dn ? roll_held + 1u : 0u;
    kroll = (uint8_t)(th && th != 3u ? q : 0u);
    droll = (uint8_t)(th > 2u ? q : 0u);
}
static void roll_thru_now(void)          /* (THRU turned while a roll pad is held: at once) */
{
    uint32_t p;
    if (roll_held > PAD_ROLL32)
        return;
    for (p = 0; p <= PAD_ROLL32; p++)
        roll_put((int32_t)p);
    roll_ask();
}
static void roll_thru_turn(int32_t d)
{
#if MFX_NOROLLTHRU
    (void)d; (void)ROLL_THRU_NAME;
    return;
#endif
    static const uint8_t AT[5] = {0u, 3u, 1u, 2u, 4u}, POS[5] = {0u, 2u, 3u, 1u, 4u};   /* (as the others' wheels) */
    set.pads.rsv[0] = AT[by_one((int32_t)POS[roll_tk()], d, 4)];
    roll_thru_now();
    app_say("ROLL", ROLL_THRU_NAME[roll_tk()]);
}
/* (29 Dec 2026, FLEXOR: "une option pour traiter les drums comme le break pour les black keys (gate, dub, roll etc)") one switch for every black key of the
 * break: GATE DUB REVERSE FREEZE HALF RANDOM (kd_opt, dsp/drum_keys.h), and the roll keys', VINYL's and FILTER's own choices go with it where they took the
 * break without the drums, or with them; what else they were given (KICK, DRUMS, ALL) stays */
#define KD_KEY(f) (LB_KD && ((f) == PAD_GATE || (f) == PAD_DUB || (f) == PAD_REVERSE || (f) == PAD_FREEZE || (f) == PAD_HALF || (f) == PAD_RANDOM))
static const char *kdo_text(void) { return kd_opt() ? TK_BDN : "BREAK"; }
static void kdo_turn(int32_t d)
{
    const uint32_t on = d > 0, r = roll_tk(), f = bk_fthru(), v = set.vinyl & 3u;
    (void)rl_at(0u);
    kx2.rsv[RL_RSV] = (uint8_t)((kx2.rsv[RL_RSV] & ~2u) | on << 1);
    set.pads.rsv[0] = (uint8_t)(on ? (r == 0u ? 3u : r == 2u ? 4u : r) : r == 3u ? 0u : r == 4u ? 2u : r);
    roll_thru_now();
    if (f == (on ? 0u : 2u))
        set.bkeys.bk[BK_FTHRU] = (uint8_t)(0xC0u | (on ? 2u : 0u));
    if (v == (on ? TK_BRK : TK_BD))
        set.vinyl = (uint8_t)((set.vinyl & ~3u) | (on ? TK_BD : TK_BRK));
    app_say("BLACK KEYS", kdo_text());
}
static void roll_key(uint32_t pad, int down)   /* a roll pad down or up, through its THRU */
{
    if (down) {
        roll_dn |= (uint8_t)(1u << pad);
        roll_held = (uint8_t)pad;
    } else {
        roll_dn &= (uint8_t)~(1u << pad);
        if (roll_held == pad)            /* (28 Dec 2026: the fastest of those still held takes the kick back, as the break) */
            roll_held = (uint8_t)(roll_dn > 3u ? PAD_ROLL32 : roll_dn ? roll_dn >> 1 : 0xFFu);
    }
    roll_put((int32_t)pad);
    roll_ask();
}
/* (6 Dec 2026, FLEXOR: "un paramètre K2 sur les touches noires roll pour régler quand le roll s'active ... next grid (le
 * roll sera effectif sur le prochain step)") each roll key's START, its K2 (BRK FLT there 0.9.40-0.9.126): turned in
 * RS_ORD's order NOW, NEXT GRID (the start: as ever), NEXT 1/8, NEXT BEAT; set.pads.rsv[1] (brk.h BRK_RS_*) */
static const char *const RS_NAME[BRK_RS_N] = {"NEXT GRID", "NOW", "NEXT 1/8", "NEXT BEAT"};
static const uint8_t RS_ORD[BRK_RS_N] = {BRK_RS_NOW, BRK_RS_GRID, BRK_RS_8TH, BRK_RS_BEAT};
static uint32_t roll_start_of(uint32_t pad)
{
#if MFX_NORSTART
    (void)pad;
    return BRK_RS_GRID;
#endif
    uint32_t r = set.pads.rsv[1];
    return pad <= PAD_ROLL32 && (r & 0xC0u) == BRK_RS_TAG ? r >> (2u * pad) & 3u : BRK_RS_GRID;
}
static void roll_start_turn(uint32_t pad, int32_t d)
{
#if MFX_NORSTART
    (void)pad; (void)d; (void)RS_ORD;
    return;
#endif
    uint32_t r = (set.pads.rsv[1] & 0xC0u) == BRK_RS_TAG ? set.pads.rsv[1] : BRK_RS_TAG, cur = roll_start_of(pad), o = 0u;
    while (o < BRK_RS_N - 1u && RS_ORD[o] != cur)
        o++;
    o = (uint32_t)by_one((int32_t)o, d, (int32_t)BRK_RS_N - 1);
    r = (r & ~(3u << (2u * pad))) | (uint32_t)RS_ORD[o] << (2u * pad);
    set.pads.rsv[1] = (uint8_t)(BRK_RS_TAG | (r & 0x3Fu));
}
static int roll_lit(uint32_t pad) { return !MFX_NOROLLTHRU && roll_held == pad && kroll; }   /* (its light, rolling the kick alone) */
/* (0.9.49) black key j's function as the lights and the strip show it: SEL held or locked, its SEL KEYS function
 * where it has one */
static uint32_t rec_mod(void);           /* (0.9.93: REC held or locked as SEL, REC MODE BLACK KEYS: main.c) */
/* a black key plays layer p (1 SEL's, 2 REC's): held or locked (s: SEL is). Neither: the one ARP's KEYS shows (25 Dec 2026: on its parts SEL + and
 * REC + a key played its plain function, not the one just chosen for it) */
#if LB_BK4
static uint8_t b4_two;                   /* (SEL and REC both under a finger, neither locked: the fourth row, p 3, and no other: main.c input) */
#endif
static int bk_layer(uint32_t p, int s)
{
    int r = (int)rec_mod();
#if LB_BK4
    if (b4_two || (p == 3u && (s || r)))
        return b4_two && p == 3u;
#endif
    return s || r ? (p == 1u ? s : r) : pg_row() == R_KY && pg_part() == p;
}
static uint32_t bk_fn_shown(uint32_t j)
{
    int s = ui.sel_raw || ui.sel_lock;
#if LB_BK4
    if (bk_layer(3u, s))
        return b4_fn(j) ? b4_fn(j) - 1u : bk_fn(j);
#endif
    if (bk_layer(1u, s) && selb_fn(j))
        return selb_fn(j) - 1u;
    return bk_layer(2u, s) && recb_fn(j) ? recb_fn(j) - 1u : bk_fn(j);   /* (0.9.93: REC held or locked, its REC layer's) */
}
static uint8_t half_lat;                 /* LOAF BREAKER: HALF SPEED latched on (its LATCH: K3) */
static uint16_t pad_latched;             /* (0.9.26: REVERSE, FREEZE, GATE, RANDOM latched on, bit by pad) */
static const char *const FTHRU_NAME[4] = {"BREAK", "DRUMS", TK_BDN, "ALL"};
/* what K1-K4 tune while a pad is held, by pad (brk.h PAD_*); 0: that knob does nothing for it */
/* (18 Dec 2026, for room: each name once in PK_NAME, PAD_KNOB's cells a byte each, PK_*) */
enum { PK__, PK_RATE, PK_START, PK_DECAY, PK_SPEED, PK_LATCH, PK_LENGTH, PK_PITCH, PK_M_TEMPO, PK_THRU,
       PK_STOP, PK_SPIN_UP, PK_AMOUNT, PK_TARGET, PK_RESO, PK_TIME, PK_FEEDBACK, PK_TONE, PK_MIX, PK_EFFECT, PK_MUTES,
       PK_LINK_FX, PK_LINK_TO, PK_DISTO, PK_DRIVE, PK_SUB_DRIVE, PK_MODE, PK_REVERB, PK_SEED, PK_CHAOS, PK_ROLLS,
       PK_BREAK_B, PK_BARS, PK_B_PITCH, PK_X_FREQ, PK_PRE_LOW, PK_PRE_MID, PK_PRE_HIGH, PK_MOVE, PK_EVERY,
       PK_WHERE, PK_PATTERN, PK_PICK, PK_VARY, PK_GAPS, PK_BREAK_TIME, PK_2ND, PK_3RD, PK_4TH, PK_5TH, PK_SCREAM,
       PK_SCREECH, PK_D_TAIL, PK_TYPE, PK_DEPTH, PK_LEVEL, PK_KICK, PK_SNARE, PK_HAT,
       PK_WHEN, PK_NOTE, PK_BAND, PK_GAIN, PK_FREQ,
#if LB_KM2
       PK_SUB, PK_PUNCH, PK_HIT, PK_AIR, PK_ROLL_SUB,
#endif
       PK_N };
static const char *const PK_NAME[PK_N] = {0, "RATE", "START", "DECAY", "SPEED", "LATCH", "LENGTH",
                                          "PITCH", "M. TEMPO", "THRU", "STOP", "SPIN UP", "AMOUNT", "TARGET", "RESO",
                                          "TIME", "FEEDBACK", "TONE", "MIX", "EFFECT", "MUTES", "LINK FX", "LINK TO",
                                          "DISTO", "DRIVE", "SUB DRIVE", "MODE", "REVERB", "SEED", "CHAOS", "ROLLS",
                                          "BREAK B", "BARS", "B PITCH", "X FREQ", "PRE LOW", "PRE MID",
                                          "PRE HIGH", "FILL", "EVERY", "LANDS", "PATTERN", "PICK", "VARY", "GAPS",
                                          "BREAK TIME", "2ND", "3RD", "4TH", "5TH", "SCREAM", "SCREECH",
                                          "D+ TAIL", "TYPE", "DEPTH", "LEVEL", "KICK", "SNARE", "HAT",
                                          "WHEN", "NOTE", "BAND", "GAIN", "FREQ"
#if LB_KM2
                                          , "SUB", "PUNCH", "HIT", "AIR", "ROLL SUB"
#endif
                                          };
static const uint8_t PAD_KNOB[BKF_N][4] = {   /* (LOAF BREAKER: by function, app.c BKF_*) */
    {PK_RATE, PK_START, PK__, PK_DECAY}, {PK_RATE, PK_START, PK__, PK_DECAY}, {PK_RATE, PK_START, PK__, PK_DECAY},   /* (24 Dec
                                              * 2026: K3 the page's own, HOME's DRUM FLT, as on the other keys that don't need it) */
    {PK_SPEED, PK__, PK__, PK_LATCH}, {PK_LENGTH, PK_PITCH, PK__, PK_LATCH}, {PK_SPEED, PK_M_TEMPO, PK__, PK_LATCH},
    {PK_THRU, PK_LATCH, PK_STOP, PK_SPIN_UP}, {PK_RATE, PK_LENGTH, PK__, PK_LATCH},
    {PK_AMOUNT, PK_PITCH, PK__, PK_LATCH},
    {PK_TARGET, PK_RESO, PK_SPEED, PK_THRU},   /* (0.9.26, FLEXOR: K4 LATCH on the keys with a knob free; FILTER's K4
                                              * THRU: BREAK, DRUMS, BOTH) */
    {PK_TIME, PK_FEEDBACK, PK_TONE, PK_MIX},   /* (DUB: CHOPPAH's; a DELAY in the chain: its own, fx_param_name) */
    {PK_EFFECT, PK_AMOUNT, PK__, PK_LATCH},   /* (the ARP key's: pad_knob_name) */
    /* (KIL: K2 MUTES KICKS / DRUMS / ALL, 0.9.85; 0.9.80, FLEXOR: "le kill n'a pas de latch": its K1 LATCH named, shown
     * and turned as the other keys', held.c's kil_focus the same) */
    {PK_LATCH, PK_MUTES, PK_LINK_FX, PK_LINK_TO},
    /* (DST, SUB, DRV: a press each; 3 Dec 2026, FLEXOR: held, the setting they switch on K1: DISTO, DRIVE; bk_more_*,
     * held.c) */
    {PK_DISTO, PK__, PK__, PK__}, {PK__, PK__, PK__, PK__}, {PK_DRIVE, PK__, PK__, PK__},
#if LB_KM2                                /* (22 Dec 2026, FLEXOR: "si c'est configurable et modifiable": K2 ROLL SUB, the
                                          * low end kept while the kicks run) */
    {PK_LATCH, PK_ROLL_SUB, PK__, PK__}, {PK_LATCH, PK_ROLL_SUB, PK__, PK__}, {PK_LATCH, PK_ROLL_SUB, PK__, PK__},
#else
    {PK_LATCH, PK__, PK__, PK__}, {PK_LATCH, PK__, PK__, PK__},
    {PK_LATCH, PK__, PK__, PK__},              /* (X2, X4, TRI: their K1 LATCH, as KIL's) */
#endif
    {PK_SUB_DRIVE, PK__, PK__, PK__},          /* (SDR: a press each; held, K1 SUB DRIVE) */
    {PK_MODE, PK_TIME, PK_REVERB, PK_LATCH},   /* (0.9.58: KILL BREAK) */
    /* (0.9.76: CHS, a press each; 0.9.95, FLEXOR: K1 LATCH (OFF: CHAOS while held), K2 SEED, another variation; 3 Dec
     * 2026, K3 CHAOS's AMOUNT, K4 ROLLS) */
    {PK_LATCH, PK_SEED, PK_CHAOS, PK_ROLLS},
    /* (0.9.78: SPL, a press each; 3 Dec 2026, held: HOME › SPLIT's B and bars; 24 Dec 2026, the bars one knob, B PITCH) */
    {PK_BREAK_B, PK_BARS, PK__, PK_B_PITCH},
    /* (0.9.81: KCK SNR HAT CLP, a hit each press) */
    {PK__, PK__, PK__, PK__}, {PK__, PK__, PK__, PK__}, {PK__, PK__, PK__, PK__}, {PK__, PK__, PK__, PK__},
    {PK_X_FREQ, PK__, PK__, PK__},             /* (0.9.86: XSB, a press each; held, K1 its X FREQ, 40-300 Hz) */
    {PK__, PK__, PK__, PK__},                  /* (0.9.86: MOT, a press each) */
    {PK_PRE_LOW, PK_PRE_MID, PK__, PK_PRE_HIGH},   /* (0.9.93: PEQ, a press each; held, the three bands' DB) */
    {PK_LATCH, PK__, PK__, PK__}, {PK_LATCH, PK__, PK__, PK__}, {PK_LATCH, PK__, PK__, PK__},
    {PK_LATCH, PK__, PK__, PK__},
    /* (3 Dec 2026, FLEXOR: "quand je maintiens la touche noire de move de shred ... changer les moves de shred"): SHR
     * held, HOME › SHRED's MOVE and EVERY */
    {PK_MOVE, PK_EVERY, PK__, PK_WHERE},
    {PK_PATTERN, PK_PICK, PK_VARY, PK_GAPS}, {PK_PATTERN, PK_PICK, PK_VARY, PK_GAPS},
    {PK_BREAK_TIME, PK__, PK__, PK__},
    /* (4 Dec 2026: HRM held, the four HARMONICS; SCR SCREAM's AMOUNT; SCK SCREECH; D+ GAIN, TYPE, D+ TAIL (K3
     * the page's); WRK TYPE, AMOUNT, MIX; MBD LOW, MID, HIGH; DEN MODE, DEPTH, TIME; PNC GRT CLK the layer's LEVEL) */
    {PK_2ND, PK_3RD, PK_4TH, PK_5TH},
    {PK_SCREAM, PK__, PK__, PK__}, {PK_SCREECH, PK__, PK__, PK__}, {PK_GAIN, PK_TYPE, PK__, PK_D_TAIL},
    {PK_TYPE, PK_AMOUNT, PK__, PK_MIX}, {PK__, PK__, PK__, PK__}, {PK_MODE, PK_DEPTH, PK__, PK_TIME},
    {PK_LEVEL, PK__, PK__, PK__}, {PK_LEVEL, PK__, PK__, PK__}, {PK_LEVEL, PK__, PK__, PK__},
    {PK_KICK, PK_SNARE, PK_HAT, PK_WHEN},
    {PK_NOTE, PK_TARGET, PK__, PK_LATCH},   /* (8 Dec 2026, FLEXOR: NTE held, its own NOTE, TARGET, LATCH; K3 the
                                            * page's) */
    {PK_BAND, PK_GAIN, PK__, PK_FREQ}
#if LB_KM2                                /* (22 Dec 2026: MOD held, how SUB, PUNCH and HIT are made; AIR's amount, LATCH) */
    , {PK_SUB, PK_PUNCH, PK__, PK_HIT}, {PK_AIR, PK__, PK__, PK_LATCH},
    {PK_AMOUNT, PK_LENGTH, PK__, PK_LATCH},   /* (CRACK) */
    {PK_ROLL_SUB, PK__, PK__, PK__}      /* (23 Dec 2026: RSB) */
#endif
#if LB_MYK
    , {PK__, PK__, PK__, PK__}, {PK__, PK__, PK__, PK__}   /* (none; MYK: a switch) */
#endif
    };   /* (20 Dec 2026: MEQ held, the MID EQ's BAND, its GAIN and FREQ; K3 the page's) */
/* (5 Dec 2026, FLEXOR: BMX held, MIX › BRK MIX's four) (4 Dec 2026: BTM held, K1 NORMAL / HALF / HALF FAST) (SCH, BSQ
 * held: BRK SEQ's pattern (BP1-BP16, its presets, round) and its MIX) (0.9.96: KDR KSN KHH KCP, a press each; 1 Dec
 * 2026, FLEXOR: K1 LATCH, OFF: off while held) (KIL, X2: their LATCH, held.c; DST, SUB, DRV: a press each) */
static const char *const FRZ_LEN_NAME[4] = {"SLICE", "1/2", "1/4", "1/8"};

/* LOAF BREAKER: the ARP key's knobs: K1 EFFECT, K2 its AMOUNT, K3 RATE (CHOP, GATE, PAN) or SWEEP (DIVE, RISE), the page's on the others,
 * K4 LATCH (RISE: RETURN). (Its MORE, FX pressed while it is held, went on 24 Dec 2026: THRU is TAKES on ARP, EFFECTS; a key saved OFF
 * there, set.ovl_pad bit 5, stays OFF until its K1 or K2 is turned: that detent says ON and does no more) */
static int ovl_time_kind(uint32_t e)     /* 1 RATE, 2 SWEEP, 0 none */
{
#if LB_FX2
    if (e > 15u)                         /* (3: its own, one of its list's four: ui/ovl2.c) */
        return O2[e - 16u].k3 ? 3 : 0;
#endif
    return e == OV_CHOP || e == OV_GATE || e == OV_PAN ? 1 : e == OV_DIVE || e == OV_RISE ? 2 : 0;
}
#if LB_VIS                               /* (27 Dec 2026: effect e's K3 in a word, 0 none: the cards' three places, the pictures') */
static __attribute__((noinline)) const char *ov_k3t(uint32_t e)
{
    int k = ovl_time_kind(e);
#if LB_FX2
    if (k == 3)
        return o2_four(e, 0u);
#endif
    return k == 1 ? OVL_RATE_NAME[set.ovl_rate & 3u] : k == 2 ? OVL_SWEEP_NAME[set.ovl_sweep & 3u] : 0;
}
#undef O2_K3_TEXT
#define O2_K3_TEXT(e, of16) ov_k3t(e)
#endif
/* LOAF BREAKER (0.9.95, FLEXOR: "quand j'utilise le rise et que je le relâche je veux un fondu paramétrable sur le
 * retour, enlève le latch de rise et remplace le par un sweep dans l'autre sens"): RISE never latches; its K4 is
 * RETURN, the sweep back down once let go: CUT (as before, 5 ms) or 1/4 BAR .. 2 BARS, as SWEEP's. set.ovl_sweep
 * bits 0-1 the SWEEP, bits 4-6 RETURN (0 CUT: an older save's) */
/* (1 Dec 2026, FLEXOR: "pour le sweep back, mettre un cut possible plus bas, style 1/8 ou 1/16"): codes 5 1/16 and 6
 * 1/8 (1..4 as saved before), turned in RET_ORD's order: CUT 1/16 1/8 1/4 BAR .. 2 BARS */
static const uint8_t RET_ORD[7] = {0u, 5u, 6u, 1u, 2u, 3u, 4u};
static uint32_t rise_ret(void) { uint32_t r = set.ovl_sweep >> 4 & 7u; return r > 6u ? 4u : r; }
static const char *rise_ret_name(void)
{
    uint32_t r = rise_ret();
    return r == 5u ? "1/16" : r == 6u ? "1/8" : r ? OVL_SWEEP_NAME[r - 1u] : "CUT";
}
static void rise_ret_turn(int32_t d)
{
    uint32_t r = rise_ret(), at = 0u;
    while (at < 6u && RET_ORD[at] != r)
        at++;
    r = RET_ORD[by_one((int32_t)at, d, 6)];
    set.ovl_sweep = (uint8_t)((set.ovl_sweep & ~0x70u) | r << 4);
}
static void sweep_turn(int32_t d)        /* (SWEEP alone: RETURN's bits kept) */
{
    set.ovl_sweep = (uint8_t)((set.ovl_sweep & ~3u) | (uint32_t)by_one((int32_t)(set.ovl_sweep & 3u), d, 3));
}
/* LOAF BREAKER (FLEXOR, 11 Nov 2026): BEGINNER's pads have their knobs as EXPERT's (0.232; 0.224-0.231 none but the
 * ARP key's K1, K2); the DST and SUB keys do nothing there (main.c) */
static const char *pad_knob_name(int pad, int k)
{
    if (pad < 0 || pad >= (int)BKF_N)
        return 0;
    if (pad == PAD_DUB && delay_slot() >= 0)   /* (a DELAY in the chain: the pad throws into it, its settings) */
        return fx_param_name((uint32_t)delay_slot(), k)[0] ? fx_param_name((uint32_t)delay_slot(), k) : 0;
    if (pad == BKF_ARP) {
        uint32_t e = arpk_fx(arpk_focus());
#if LB_FX2
        if (k == 1)
            return O2_K1_NAME(e);
#endif
        if (k == 2) {
            int tk = ovl_time_kind(e);
            return O2_K3_NAME(e, tk == 1 ? "RATE" : tk ? "SWEEP" : 0);
        }
        if (k == 3 && e == OV_RISE)
            return "RETURN";             /* (0.9.95: RISE's sweep back, no LATCH) */
    }
    if (pad == BKF_KBR && k == 1 && kb_mode() == KB_BAR)
        return "ECHO";                   /* (0.9.60: BAR END's K2, its echo) */
    return PK_NAME[PAD_KNOB[pad][k & 3]];
}
/* -1..1 as the DJ filter's frequency: "LP 340HZ" / "HP 1.2K" */
static void dj_text_k(float dj, char *t, uint32_t kind)
{
    t[0] = 0;
    text_cat(t, dj > 0.0f ? "HP " : "LP ");
    hz_text(brk_fx_brk_hz(dj, kind), t + 3);   /* (0.9.97: its kind's, MIX › FILTERS) */
}
static void dj_text(float dj, char *t) { dj_text_k(dj, t, set2.bft % BRK_DFTS); }

/* LOAF BREAKER: HOME's two filters, K2 the break's and K3 the drums' (SEQ's K2 and the roll pads' the same), work
 * alike: from OFF at the centre, left a low-pass, right a high-pass; away from OFF 2 % a detent, the first already heard; back towards OFF 4 % a detent (out faster
 * than in), OFF once past the first. Back at OFF it holds: turning on the same way stays OFF until the knob rests half a
 * second (no sliding into the other kind); the other way, at once. u: + right of OFF, - left; s_right, s_left: the
 * first detent's place; lk: that knob's hold */
typedef struct { uint32_t t; int8_t dir; } flt_lock_t;
static flt_lock_t lock_brk, lock_drum;
static float flt_turn(float u, int32_t d, float s_right, float s_left, flt_lock_t *lk)
{
    uint32_t now = plat_ms();
    if (u > -0.001f && u < 0.001f) {
        if (lk->dir && (d > 0) == (lk->dir > 0) && now - lk->t < 500u) {   /* still turning on past OFF: held */
            lk->t = now;
            return 0.0f;
        }
        lk->dir = 0;
        u = d > 0 ? s_right + 0.02f * (float)(d - 1) : -(s_left + 0.02f * (float)(-d - 1));
    } else if (u > 0.0f) {
        u += (d > 0 ? 0.02f : 0.04f) * (float)d;
        if (u < s_right - 0.001f) {
            u = 0.0f;
            lk->dir = -1;
            lk->t = now;
        }
    } else {
        u += (d < 0 ? 0.02f : 0.04f) * (float)d;
        if (u > -(s_left - 0.001f)) {
            u = 0.0f;
            lk->dir = 1;
            lk->t = now;
        }
    }
    return brk_clampf(u, -1.0f, 1.0f);
}

/* the drums' (set.kick_dj, -100 low-pass .. 100 high-pass): right the high-pass from 55 Hz, left the low-pass from
 * 7.6 kHz */
static void kick_flt_text(char *t)
{
    t[0] = 0;
    text_cat(t, set.kick_dj > 0 ? "HP " : set.kick_dj < 0 ? "LP " : "OFF");
    if (set.kick_dj)
        hz_text(brk_fx_drum_hz((float)set.kick_dj * 0.01f, dft_kind()), t + 3);   /* (0.9.67: its kind's) */
}

static uint8_t kdj_quiet;                /* (0.9.64: the drums' filter turned while KIL had the kicks quiet) */
static void kick_flt_turn(int32_t d)
{
    char t[16];
    if (kick_hold)
        kdj_quiet = 1u;
    if (dft_kind() == BRK_DFT_SMOOTH)
        d *= 2;                          /* (0.9.68, FLEXOR: SMOOTH not reactive enough, a detent two) */
    float v = flt_turn((float)set.kick_dj * 0.01f, d, 0.02f, 0.16f, &lock_drum);
    set.kick_dj = (int8_t)(int32_t)(v * 100.0f + (v < 0.0f ? -0.5f : 0.5f));
    changed();
    kick_flt_text(t);
    app_say("DRUM FILTER", t);
}

/* (0.9.50, FLEXOR: the kicks back on with KIL, the drums' filter OFF at once: never a drop filtered by mistake;
 * 0.9.64, FLEXOR: SYSTEM › EFFECTS K4 KICK SWITCH: SMART keeps it when it was turned while the kicks were quiet, the
 * kicks brought back into it; FLT OFF as before; FLT KEEP never) */
/* (0.9.85) KIL's K2 MUTES: KICKS, DRUMS, ALL, a detent a step, stopping at the ends */
static void kil_what_turn(int32_t d)
{
    int32_t w = (int32_t)kil_what() + (d > 0 ? 1 : -1);
    w = w < KIL_KICKS ? KIL_KICKS : w > KIL_ALL ? KIL_ALL : w;
    set.half_mt_off = (uint8_t)((set.half_mt_off & 0x3Fu) | (uint32_t)w << 6);
    dirty();
    app_say("KIL MUTES", KIL_NAME[w]);
    ui.redraw |= RG_FOOT;
}
/* (3 Dec 2026, FLEXOR: "link to fx1, 2, 3 ou 4 ... quand je coupe le kick ... ça coupe l'égaliseur qui était sur le
 * break, afin de ... avoir des basses sur les breaks"): KIL's K3 LINK TO, OFF / FX1-FX4: that slot of the chain bypassed
 * while KIL holds the kicks out (app.c fx_apply), back with them */
static void kil_lfx_turn(int32_t d)      /* (5 Dec 2026, FLEXOR: "sur K3 ... link effect ... éteindre, allumer"): KIL's K3
                                          * LINK FX: OFF the linked slot bypassed while the kicks are out (as before), ON
                                          * on while they are out and bypassed while they play */
{
    u8_bit(&set2.kil_link, KIL_LON, d);
    dirty();
    app_say("KIL LINK FX", set2.kil_link & KIL_LON ? "ON: FX ON, KICKS OUT" : "OFF: FX OFF, KICKS OUT");
    ui.redraw |= RG_FOOT;
}
static void kil_link_text(char *t)       /* (OFF, or the slot and what is in it: FX1 EQ, FX4 EMPTY) */
{
    uint32_t v = kil_link_n();
    t[0] = 0;
    if (!v) {
        text_cat(t, "OFF");
        return;
    }
    text_cat(t, "FX1 ");
    t[2] = (char)('0' + v);
    text_cat(t, fxt_nm(fx_ty(v - 1u)));
}
static void kil_link_turn(int32_t d)
{
    int32_t v = (int32_t)kil_link_n() + (d > 0 ? 1 : -1);
    char t[24];
    v = v < 0 ? 0 : v > (int32_t)BRK_FX_SLOTS ? (int32_t)BRK_FX_SLOTS : v;
    set2.kil_link = (uint8_t)((set2.kil_link & KIL_LON) | (uint32_t)v);
    dirty();
    kil_link_text(t);
    app_say("KIL LINK TO", t);
    ui.redraw |= RG_FOOT;
}
static void kil_back_flt(void)
{
    uint32_t m = ksw_mode(), q = kdj_quiet;
    kdj_quiet = 0u;
    if (!set.kick_dj || m == KSW_KEEP || (m == KSW_SMART && q))
        return;
    set.kick_dj = 0;
    lock_drum.dir = 0;
    changed();
}

/* the break's (set.fx.dj, -1 low-pass .. 1 high-pass): left the low-pass from 7.6 kHz, right the high-pass from
 * 110 Hz (as the drums': low-pass left, high-pass right) */
static void brk_flt_text(char *t)
{
    if (set.fx.dj < -0.01f || set.fx.dj > 0.01f)
        dj_text(set.fx.dj, t);
    else {
        t[0] = 0;
        text_cat(t, "OFF");
    }
}

static void brk_flt_turn(int32_t d)
{
    char t[16];
    set.fx.dj = flt_turn(set.fx.dj, d, 0.3f, 0.16f, &lock_brk);   /* (left the low-pass, right the high-pass) */
    changed();
    brk_flt_text(t);
    app_say("BREAK FILTER", t);          /* (its card is BRK FLT, beside DRUM FLT's DRUM FILTER) */
}

/* the roll's decay: "DOWN 20%" each repeat quieter, "UP 20%" a swell, "OFF" */
static void roll_decay_text(float dc, char *t)
{
    char v[8];
    t[0] = 0;
    if (dc > -0.01f && dc < 0.01f) {
        text_cat(t, "OFF");
        return;
    }
    text_cat(t, dc > 0.0f ? "DOWN " : "UP ");
    pct_text(dc > 0.0f ? dc : -dc, v);
    text_cat(t, v);
}

static int bk_more(int pad, int k);      /* (3 Dec 2026: the black keys whose held knobs are another page's settings:
                                          * main.c, after every page) */
static void bk_more_value(int pad, int k, char *t);
static void bk_more_turn(int pad, int k, int32_t d);
static void pad_knob_value(int pad, int k, char *t)
{
    const brk_padset_t *p = &set.pads;
    const brk_fx_t *f = &set.fx;
    t[0] = 0;
    if (bk_more(pad, k)) {
        bk_more_value(pad, k, t);
        return;
    }
    switch (pad <= PAD_ROLL32 ? 0 : pad) {
    case 0:
        if (k == 0) text_cat(t, BRK_ROLL_DIV_NAME[p->roll_div[pad] % BRK_ROLL_DIVS]);
        else if (k == 1) text_cat(t, RS_NAME[roll_start_of((uint32_t)pad)]);   /* (6 Dec 2026: K2 START; DECAY on K4) */
        else roll_decay_text(p->roll_decay, t);
        break;
    case BKF_KBR: {                      /* (0.9.58: KILL BREAK: MODE, its fade's TIME, BAR END's REVERB, LATCH) */
        static const char *const KM[KB_N] = {"FADE", "CUT", "BAR END", "END FADE"}, *const KT[KB_TIMES] = {"1/16", "1/8", "1/4",
                                                                                               "1/2", "1 BAR", "2 BARS"};
        if (k == 0)
            text_cat(t, KM[kb_mode()]);
        else if (k == 1 && kb_mode() == KB_BAR) {   /* (0.9.60: ECHO, its time) */
            static const char *const KE[KB_ECHOS] = {"OFF", "1/8", "3/16", "1/4", "3/8"};
            text_cat(t, KE[kb_echo()]);
        } else if (k == 1)
            text_cat(t, kb_mode() == KB_FADE || kb_mode() == KB_ENDF ? KT[kb_time()] : "-");
        else if (k == 2) {
            if (kb_mode() != KB_BAR)
                text_cat(t, "-");
            else
                pct_text((float)kb_rev() * 0.01f, t);
        } else
            text_cat(t, on_off(kb_latch()));
        break;
    }
#if !(MFX_PADOFF >> 3 & 1)   /* REVERSE */
    case PAD_REVERSE: if (k == 3) goto lat; times_text(p->rev_speed, t); break;
#endif
#if !(MFX_PADOFF >> 5 & 1)   /* HALF */
    case PAD_HALF:                       /* (GLOUPI BREAKS: K2 its master tempo) */
        if (k == 0) times_text(p->half_speed, t);
        else if (k == 1) text_cat(t, on_off(!(set.half_mt_off & 1u)));
        else if (k == 3) text_cat(t, on_off(set.half_mt_off & 2u));   /* (LOAF BREAKER: K4 LATCH; K3 until
                                          * 3 Dec 2026, FLEXOR: K3 left to the page, HOME's DRUM FLT) */
        break;
#endif
#if !(MFX_PADOFF >> 6 & 1)   /* TAPESTOP */
    case PAD_TAPESTOP:                   /* (LOAF BREAKER: the VINYL BREAK; 0.9.45, FLEXOR: K1 THRU, K2 HOME's break
                                          * filter (as the rolls') until 0.9.63, its LATCH since (FLEXOR), K3 STOP, K4
                                          * SPIN UP) */
        if (k == 0) { text_cat(t, THRU_NAME[set.vinyl & 3u]); break; }
        if (k == 1) goto lat;
        signed_tenths(k == 3 ? p->spin_steps : p->stop_beats, k == 3 ? " ST" : " BT", t);
        if (t[0] == '+') t[0] = ' ';
        break;
#endif
#if !(MFX_PADOFF >> 7 & 1)   /* GATE */
    case PAD_GATE:
        if (k == 3) goto lat;
        if (k == 0) text_cat(t, BRK_GATE_DIV_NAME[p->gate_div % BRK_GATE_DIVS]);
        else pct_text(p->gate_len, t);
        break;
#endif
#if !(MFX_PADOFF >> 8 & 1)   /* RANDOM */
    case PAD_RANDOM:
        if (k == 3) goto lat;
        if (k == 0) pct_text(p->rnd_amount, t);
        else { num_unit((int32_t)p->rnd_pitch, t, "ST"); }
        break;
#endif
#if !(MFX_PADOFF >> 9 & 1)   /* FILTER */
    case PAD_FILTER:
        if (k == 0) dj_text_k(f->flt_target, t, BRK_DFT_CLASSIC);   /* (the FILTER pad's throw: CLASSIC as ever) */
        else if (k == 1) pct_text(f->flt_res, t);
        else if (k == 2) pct_text(f->flt_speed, t);
        else text_cat(t, FTHRU_NAME[bk_fthru()]);
        break;
#endif
#if !(MFX_PADOFF >> 4 & 1)   /* FREEZE */
    case PAD_FREEZE:                     /* (LOAF BREAKER, 11 Nov 2026: CHOPPAH's, back) */
        if (k == 3) goto lat;
        if (k == 0) text_cat(t, FRZ_LEN_NAME[p->frz_len & 3u]);
        else signed_tenths(p->frz_pitch, "ST", t);
        break;
#endif
#if !(MFX_PADOFF >> 10 & 1)   /* DUB */
    case PAD_DUB:                        /* with a DELAY in the chain, the pad throws into it: its settings */
        if (delay_slot() >= 0) fx_value((uint32_t)delay_slot(), k, t);
        else if (k == 0) text_cat(t, BRK_DUB_DIV_NAME[f->dub_div % BRK_DUB_DIVS]);
        else pct_text(k == 1 ? f->dub_fb : k == 2 ? f->dub_tone : f->dub_mix, t);
        break;
#endif
    case BKF_ARP: {                      /* the ARP key held last's */
        uint32_t e = arpk_fx(arpk_focus());
        if (k == 0)
            text_cat(t, OVL_NAME[e]);
        else if (k == 1) {
            num_unit(ov_amt(e), t, "%");
        } else if (k == 2)
            text_cat(t, O2_K3_TEXT(e, ovl_time_kind(e) == 1 ? OVL_RATE_NAME[set.ovl_rate & 3u] : OVL_SWEEP_NAME[set.ovl_sweep & 3u]));
        else if (e == OV_RISE)
            text_cat(t, rise_ret_name());
        else
            text_cat(t, on_off(arpk_latch(arpk_focus())));
        break;
    }
    case BKF_NTE: {                      /* (8 Dec 2026: the NTE key touched last's) */
        uint32_t j = ntk_focus();
        if (k == 0)
            nte_text(j, t);
        else
            text_cat(t, k == 1 ? NT_NAME[ntk_tgt(j)] : on_off(ntk_latch(j)));
        break;
    }
    case BKF_KIL:                        /* (0.9.80: K1 LATCH: on, the kicks stay out at a press; 0.9.85: K2 MUTES) */
        if (k == 2)                      /* (5 Dec 2026: K3 LINK FX) */
            text_cat(t, on_off(set2.kil_link & KIL_LON));
        else if (k == 3)                 /* (3 Dec 2026: K4 LINK TO) */
            kil_link_text(t);
        else
            text_cat(t, k == 1 ? KIL_NAME[kil_what()] : on_off(set.half_mt_off & 4u));
        break;
    case BKF_X2: case BKF_X4: case BKF_TRI:   /* (K1 LATCH: half_mt_off bits 3-5 are LATCH OFF) */
        text_cat(t, on_off(!(set.half_mt_off & (8u << (pad - BKF_X2)))));
        break;
    case BKF_KDR: case BKF_KSN: case BKF_KHH: case BKF_KCP:   /* (1 Dec 2026: K1 LATCH) */
        text_cat(t, on_off(!(KDR_LAT_OFF((uint32_t)pad - BKF_KDR))));
        break;
    case BKF_CHS:                        /* (0.9.95: K1 LATCH, K2 SEED) */
        if (k == 1)
            int_text(kx2.ch_tag == CH_TAG ? kx2.chaos[3] : 0, t);
        else
            text_cat(t, on_off(!(set2.ch[4] & 1u)));
        break;
    default: break;
    }
    return;
lat:                                     /* (K4 LATCH: ON, OFF) */
    text_cat(t, on_off(bk_lat() >> lat_bit((uint32_t)pad) & 1u));
}

static const uint8_t FT_AT[4] = {0u, 2u, 1u, 3u}, FT_POS[4] = {0u, 2u, 1u, 3u};   /* (the FILTER key's THRU: BREAK, BRK+DRUMS, DRUMS, ALL) */

static void pad_knob_turn(int pad, int k, int32_t d)
{
    brk_padset_t *p = &set.pads;
    brk_fx_t *f = &set.fx;
    char t[16];
    if (pad < 0 || pad >= (int)BKF_N || k < 0 || k > 3 || !pad_knob_name(pad, k))
        return;
    if (bk_more(pad, k)) {
        bk_more_turn(pad, k, d);
        return;
    }
    switch (pad <= PAD_ROLL32 ? 0 : pad) {
    case 0:
        if (k == 0) {                    /* (RATE: longest to shortest, the triplets last: BRK_ROLL_ORDER) */
            int32_t o = 0;
            while (o < (int32_t)BRK_ROLL_DIVS - 1 && BRK_ROLL_ORDER[o] != p->roll_div[pad] % BRK_ROLL_DIVS)
                o++;
            p->roll_div[pad] = BRK_ROLL_ORDER[clamp(o + d, 0, BRK_ROLL_DIVS - 1)];
        }
        else if (k == 1) {               /* (6 Dec 2026, FLEXOR: K2 START, when the roll begins) */
            roll_start_turn((uint32_t)pad, d);
        }
        else p->roll_decay = knob_f(p->roll_decay, d, 0.02f, -0.9f, 0.9f);
        break;
    case BKF_KBR:                        /* (0.9.58: KILL BREAK) */
        if (k == 0)
            kb_put((uint32_t)by_one((int32_t)kb_mode(), d, KB_N - 1), kb_latch(), kb_time(), kb_rev());
        else if (k == 1 && kb_mode() == KB_BAR)   /* (0.9.60: BAR END's ECHO) */
            kb_echo_put((uint32_t)by_one((int32_t)kb_echo(), d, KB_ECHOS - 1));
        else if (k == 1)
            kb_put(kb_mode(), kb_latch(), (uint32_t)by_one((int32_t)kb_time(), d, KB_TIMES - 1), kb_rev());
        else if (k == 2)
            kb_put(kb_mode(), kb_latch(), kb_time(), (uint32_t)c100((int32_t)kb_rev() + d * 5));
        else
            kb_put(kb_mode(), d > 0 ? 1u : 0u, kb_time(), kb_rev());
        kbrk_mode = (uint8_t)kb_mode();
        kbrk_t16 = KB_T16[kb_time()];
        kbrk_rev = (uint8_t)kb_rev();
        kbrk_echo = (uint8_t)(kb_mode() == KB_BAR ? kb_echo() : 0u);
        break;
#if !(MFX_PADOFF >> 3 & 1)   /* REVERSE */
    case PAD_REVERSE:
        if (k == 3) goto lat;
        p->rev_speed = knob_f(p->rev_speed, d, 0.05f, 0.5f, 2.0f);
        break;
#endif
#if !(MFX_PADOFF >> 5 & 1)   /* HALF */
    case PAD_HALF:                       /* GLOUPI BREAKS: K2 MASTER TEMPO, right on (the pitch kept), left off */
        if (k == 0) p->half_speed = knob_f(p->half_speed, d, 0.05f, 0.25f, 0.75f);
        else if (k == 1) set.half_mt_off = (uint8_t)((set.half_mt_off & ~1u) | (d < 0 ? 1u : 0u));
        else if (k == 3) {               /* LOAF BREAKER: K4 LATCH, right on (held now: it stays on), left off */
            u8_bit(&set.half_mt_off, 2u, d);
            half_lat = (uint8_t)(d > 0 && ui.pad_focus == PAD_HALF);
        }
        break;
#endif
#if !(MFX_PADOFF >> 6 & 1)   /* TAPESTOP */
    case PAD_TAPESTOP:                   /* (0.9.45, FLEXOR: K1 THRU, K2 the break's filter (0.9.64, FLEXOR: its LATCH),
                                          * K3 STOP, K4 SPIN UP) */
        if (k == 1)
            goto lat;
        if (k == 2)                      /* (LOAF BREAKER: to 16 beats, a beat a detent past 4) */
            p->stop_beats = knob_f(p->stop_beats, d, p->stop_beats > 4.0f || (p->stop_beats > 3.9f && d > 0) ? 1.0f
                                                                                                             : 0.25f,
                                   0.25f, 16.0f);
        else if (k == 3) p->spin_steps = knob_f(p->spin_steps, d, 0.25f, 0.25f, 8.0f);
        else set.vinyl = (uint8_t)tk_turn(set.vinyl, d, 0u);
        break;
#endif
#if !(MFX_PADOFF >> 7 & 1)   /* GATE */
    case PAD_GATE:
        if (k == 3) goto lat;
        if (k == 0) u8_by(&p->gate_div, d, 0, BRK_GATE_DIVS - 1);
        else p->gate_len = knob_f(p->gate_len, d, 0.05f, 0.1f, 0.9f);
        break;
#endif
#if !(MFX_PADOFF >> 8 & 1)   /* RANDOM */
    case PAD_RANDOM:
        if (k == 3) goto lat;
        if (k == 0) f1_by(&p->rnd_amount, d, 0.05f);
        else p->rnd_pitch = knob_f(p->rnd_pitch, d, 1.0f, 0.0f, 12.0f);
        break;
#endif
#if !(MFX_PADOFF >> 9 & 1)   /* FILTER */
    case PAD_FILTER:
        if (k == 0) f->flt_target = knob_f(f->flt_target, d, 0.04f, -1.0f, 1.0f);
        else if (k == 1) f->flt_res = knob_f(f->flt_res, d, 0.02f, 0.0f, 0.95f);
        else if (k == 2) f1_pct(&f->flt_speed, d);
        else                             /* (0.9.26: K4 THRU, left to right BREAK, DRUMS, BOTH) */
            set.bkeys.bk[BK_FTHRU] = (uint8_t)(0xC0u | FT_AT[by_one((int32_t)FT_POS[bk_fthru()], d, 3)]);
        break;
#endif
#if !(MFX_PADOFF >> 4 & 1)   /* FREEZE */
    case PAD_FREEZE:
        if (k == 3) goto lat;
        if (k == 0) u8_by(&p->frz_len, d, 0, 3);
        else p->frz_pitch = knob_f(p->frz_pitch, d, 1.0f, -12.0f, 12.0f);
        break;
#endif
#if !(MFX_PADOFF >> 10 & 1)   /* DUB */
    case PAD_DUB:
        if (delay_slot() >= 0) {         /* the DELAY slot's own settings */
            fx_knob_turn((uint32_t)delay_slot(), k, d);
            return;
        }
        if (k == 0) u8_by(&f->dub_div, d, 0, BRK_DUB_DIVS - 1);
        else if (k == 1) f->dub_fb = knob_f(f->dub_fb, d, 0.02f, 0.0f, 0.95f);
        else if (k == 2) f1_pct(&f->dub_tone, d);
        else f1_pct(&f->dub_mix, d);
        break;
#endif
    case BKF_ARP:                        /* GLOUPI BREAKS: the ARP key. K1 which OVERLAY effect (the ARP page's
                                          * settings: amount, rate, sweep), K2 THRU, K3 ON / OFF, K4 LATCH */
        {
            uint32_t e = arpk_fx(arpk_focus());  /* (0.9.45: the ARP key held last's own) */
            int tk = ovl_time_kind(e), dir = d > 0 ? 1 : -1;
            if (set.ovl_pad & 32u && k < 2) {   /* (saved OFF: this detent has it back, no more) */
                set.ovl_pad &= (uint8_t)~32u;
                dirty();
                ovl_push();
                app_say("ARP", "ON");
                return;
            }
            if (k == 0) {                /* K1 the effect (the EFFECTS page's follows it: ovl_last) */
                e = ovl_next(e, d);
                arpk_set_fx(arpk_focus(), e);
                ovl_last_put(e);
            }
            else if (k == 1)             /* K2 its amount */
                ov_amt_put(e, by_pct((int32_t)ov_amt(e), d));
            else if (k == 2) {           /* K3 its time: RATE or SWEEP, as the effect has */
#if LB_FX2
                if (tk == 3)
                    o2_k3_turn(e, d);
                else
#endif
                if (tk == 1)
                    u8_by(&set.ovl_rate, dir, 0, 3);
                else if (tk == 2)
                    sweep_turn(dir);
                else
                    return;
            } else if (e == OV_RISE)     /* (0.9.95: RISE's K4 RETURN) */
                rise_ret_turn(d);
            else {                       /* K4 LATCH, right on (each press on or off), left off */
                arpk_set_latch(arpk_focus(), d > 0);
                if (d < 0)
                    arp_lat &= (uint16_t)~(1u << arpk_focus());   /* (latched on: off with it) */
            }
            dirty();
        }
        ovl_push();
        ui.redraw |= RG_FOOT;
        ui.redraw |= RG_BLOCKS;
        break;
    case BKF_NTE: {                      /* (8 Dec 2026: K1 NOTE a semitone a detent, K2 TARGET, K4 LATCH right on, left
                                          * off) */
        uint32_t j = ntk_focus();
        if (k == 0)
            ntk_set(j, ntk_note(j) + (d > 0 ? 1 : -1), ntk_tgt(j));
        else if (k == 1)
            ntk_set(j, ntk_note(j), (uint32_t)by_one((int32_t)ntk_tgt(j), d, NT_N - 1));
        else {
            ntk_set_latch(j, d > 0);
            if (d < 0)
                nte_lat &= (uint16_t)~(1u << j);
            else if (nte_held >> j & 1u) {   /* (held now: latched on as it is let go) */
                nte_held &= (uint16_t)~(1u << j);
                nte_lat = (uint16_t)(1u << j);
            }
        }
        dirty();
        ui.redraw |= RG_FOOT;
        break;
    }
    case BKF_KIL:                        /* (0.9.80: K1 LATCH, right on (held now: the kicks stay out), left off; as
                                          * held.c's kil_focus) */
        if (k == 2) {                    /* (5 Dec 2026: K3 LINK FX) */
            { if (!MFX_NOKLINK) kil_lfx_turn(d); }
            break;
        }
        if (k == 3) {
            { if (!MFX_NOKLINK) kil_link_turn(d); }
            break;
        }
        if (k == 1)
            { if (!MFX_NOKILW) kil_what_turn(d); }
        else {
            u8_bit(&set.half_mt_off, 4u, d);
            if (d > 0 && ui.kil_focus)
                kick_hold = 1u;
        }
        dirty();
        ui.redraw |= RG_FOOT;
        break;
    case BKF_KDR: case BKF_KSN: case BKF_KHH: case BKF_KCP:   /* (1 Dec 2026, FLEXOR: "un latch contextuel": K1
                                          * LATCH right on (a press off, the next back), left off (off while held);
                                          * set2.ch[4] bits 2-5) */
        if (k == 0) {
            uint32_t b = 4u << ((uint32_t)pad - BKF_KDR);
            u8_bit(&set2.ch[4], b, d <= 0);
            drum_latch((uint32_t)pad - BKF_KDR);
            dirty();
            ui.redraw |= RG_FOOT;
        }
        break;
    case BKF_CHS:                        /* (0.9.95: K1 LATCH right on, left off (CHAOS while held); K2 SEED) */
        if (kx2.ch_tag != CH_TAG) {
            kx2.ch_tag = CH_TAG;
            memset(kx2.chaos, 0, sizeof kx2.chaos);
        }
        if (k == 1) {
            u8_by(&kx2.chaos[3], d, 0, 99);
            chaos_push();
        } else if (k == 0)
            u8_bit(&set2.ch[4], 1u, d <= 0);
        dirty_bf();
        break;
    case BKF_X2: case BKF_X4: case BKF_TRI: {   /* (K1 LATCH, right on, left off; as held.c's x2_focus) */
        uint8_t lb = (uint8_t)(8u << (pad - BKF_X2));
        u8_bit(&set.half_mt_off, lb, d <= 0);
        if (d > 0 && ui.x2_focus == (uint8_t)(pad - BKF_X2 + 1))
            kick_x2 = (uint8_t)(kick_x2 | 1u << (pad - BKF_X2));
        dirty();
        ui.redraw |= RG_FOOT;
        break;
    }
    default: break;
    }
    if (0) {
lat:                                     /* (0.9.26: K4 LATCH, right on (held now: it stays on), left off; as HALF's) */
        bk_lat_put(d > 0 ? bk_lat() | 1u << lat_bit((uint32_t)pad) : bk_lat() & ~(1u << lat_bit((uint32_t)pad)));
        if (d > 0 && ui.pad_focus == pad)
            pad_latched |= (uint16_t)(1u << pad);
    }
    pad_knob_value(pad, k, t);
    app_say(pad_knob_name(pad, k), t);
    changed();
}

/* ---------------------------------------------------------- pad animations --- */
#define C_ICE RGB(150, 220, 255)
#define C_DUB RGB(120, 230, 160)         /* (assign.c) */
#define FX_H 104                         /* a held key's picture (black or white): 240 x 104, PERFORM's wave's rows, in the middle of those the page has */
#define FX_MID (FX_H / 2)                /* its wave's centre line and its height each side, as PERFORM's (cdj.c) */
#define FX_HM (FX_H / 2 - 4)
#define FX_PB (FX_H / 2)                 /* drawn in two bands (the canvas holds 60 rows) */
#define FX_SY 58                         /* (the pictures that are no wave: their middle, in the 96 rows they were drawn for, 4 lower) */
#define FX_BAND 48                       /* VINYL BREAK's bands */

static uint32_t fx_hash(uint32_t x)      /* a stable pseudo-random number from x (the screen's dice) */
{
    x ^= x >> 16;
    x *= 0x7FEB352Du;
    x ^= x >> 15;
    x *= 0x846CA68Bu;
    return x ^ (x >> 16);
}

static void fx_disc(int32_t cx, int32_t cy, int32_t r, uint16_t c)   /* LOAF BREAKER: a filled disc */
{
    int32_t dy, w = r;
    for (dy = 0; dy <= r; dy++) {
        while (w * w + dy * dy > r * r)
            w--;
        cv_hl(cx - w, cy - dy, 2 * w + 1, c);
        cv_hl(cx - w, cy + dy, 2 * w + 1, c);
    }
}

/* (25 Dec 2026, FLEXOR: "Les waveform grisées doivent être dans le même format que la waveform du mode perform") the break's wave in a held
 * key's picture: wave_f's columns, PERFORM's own: its colours, its height, as many pixels a 16th as its ZOOM says; nothing grey */
static float fx_cpx(void) { return (float)CDJ_Z[set.wzoom % CDJ_ZN] * (1.0f / 12.0f); }   /* (columns a pixel) */
static float fx_cms(void) { return (float)set.tempo_x10 * (1.0f / 10000.0f); }            /* (columns a millisecond, at the tempo) */
static int32_t fx_scol(int32_t s)        /* slice s's first column */
{
    const brk_break_t *b = brk_get_break();
    return b && b->len && s >= 0 && s <= (int32_t)b->nslices ? (int32_t)(b->slice[s] * WVF_N / b->len) : 0;
}
static void fx_wcol(int32_t x, float c, uint32_t g)   /* column c of the break (round its two bars) at x, g of 256 of its height */
{
    int32_t k = (int32_t)c % (int32_t)WVF_N;
    wave_full(x, FX_MID, FX_HM, wave_f[k < 0 ? k + (int32_t)WVF_N : k], g);
}
static int32_t fx_label(int32_t x, const char *t, uint16_t c)   /* words over a wave: on black, as PERFORM's bar and beat; x < 0: from the right
                                          * edge; the x after them */
{
    int32_t w = w_xs(t) + 6;
    x = x < 0 ? 240 + x - w : x;
    box_in(x, 4, w, 16, t, C_BLACK, c, 0u);
    return x + w;
}

/* the held pad's picture: what it does to the break, moving with it, and its settings. Out from 24 to 25 Dec 2026, a place the reorganisation
 * had saved (FLEXOR: "On a perdu en chemin les effets visuels des touches noires"): the keys that had one have it again; the others, a name
 * alone on black before, leave the page as it is */
#if LB_VIS
/* A PICTURE FOR THE KEYS THAT HAD NONE (27 Dec 2026, FLEXOR: "rajouter des visuels sur les effets de touche noires quand c'est pertinent"): which one, and when.
 * A switch or a played key: only while what it switches is on and does something (held.c pad_mute_why), 300 ms after its own press (a tap leaves the page as it
 * is), and not over its own page, which says more; KILL BREAK's CUT is over before that. GATE, RANDOM, ARP at once unless they LATCH (a switch then). VP_*,
 * | 16 not now; 0 none of these. 28 Dec 2026, FLEXOR: "pour triolet, 2x kick et 4x kick c'est pas utile je préfère la
 * waveform", then their page: X2 X4 TRI SPL CHS SHR BSQ have none any more (VP_SEQ to VP_FILL: a line here gives one back) */
enum { VP_SEQ = 1, VP_CHS, VP_SPL, VP_FILL, VP_BTM, VP_KBR, VP_PAD, VP_KCK, VP_ARP, VIS_N = 6 };   /* (to VP_FILL: dsp/brk.c brk_look's) */
static const uint8_t VIS_K[VIS_N][3] = {{BKF_KBR, VP_KBR, 255u}, {BKF_BTM, VP_BTM, 255u}, {BKF_AIR, VP_KCK, 255u},
    {PAD_GATE, VP_PAD, 255u}, {PAD_RANDOM, VP_PAD, 255u}, {BKF_ARP, VP_ARP, 255u}};
/* A WHITE key held that plays one of ARP's thirty-two (EFFECTS, EFFECTS 2, MY KEYS) has the picture a black key's has (28 Dec 2026, FLEXOR: "Pourquoi il n'y a pas
 * d'effets visuels pour les effets 2 de ARP ? Il me faudrait la même chose pour ceux la"): after 300 ms, a tap leaves the page; the cards stay the page's */
#define VIS_WH 99                        /* (ui.shown: that picture, no black key's) */
static uint8_t vw_k[16], vw_i;           /* (1 + the effect each white key down plays; the one pressed last) */
static uint32_t vw_t;
static uint8_t fx_wh;                    /* (the picture being drawn: 1 + a white key's effect, 0 a black key's) */
static void vw_press(uint32_t i, uint32_t e) { vw_k[i & 15u] = (uint8_t)(e + 1u), vw_i = i & 15u, vw_t = plat_ms(); }
static uint32_t vis_t[VIS_N];            /* (when each went down: another key tapped meanwhile moves ui.pad_since) */
static int8_t fx_rnd[16];                /* (RANDOM: the slice heard at each step, -1 none yet) */
BRK_COLD static void vis_press(uint32_t kdn, uint32_t now)
{
    uint32_t i;
    for (i = 0; i < VIS_N; i++)
        if (kdn & PAD_BIT(VIS_K[i][0]))
            vis_t[i] = now;
    if (kdn & PAD_BIT(PAD_RANDOM))
        memset(fx_rnd, -1, sizeof fx_rnd);
}
static int bkf_lit(uint32_t f, const brk_status_t *st);
static const char *pad_mute_why(int f);  /* (held.c) */
static int32_t fx_from;                  /* (the break's column as the key went down: main.c) */
BRK_COLD static uint32_t vis_of(int pad)
{
    uint32_t i, v;
    int no;
    for (i = 0; i < VIS_N && pad != VIS_K[i][0]; i++)
        ;
    if (i >= VIS_N)
        return 0u;
    v = VIS_K[i][1], no = plat_ms() - vis_t[i] < 300u;
    if (v == VP_ARP)
        no = no && ui.shown != pad && arpk_latch(arpk_focus());
    else if (v == VP_PAD)
        no = bk_lat() >> lat_bit((uint32_t)pad) & 1u && (no || !(pad_latched >> pad & 1u));
    else
        no = no || pg_row() == VIS_K[i][2] || (v != VP_FILL && !bkf_lit((uint32_t)pad, 0)) || pad_mute_why(pad) ||
             ((v == VP_FILL || v == VP_KBR) && !playing_now()) || (v == VP_KBR && kb_mode() == KB_CUT);
    return v | (no ? 16u : 0u);
}
#endif
static int pad_pic(int pad)
{
#if LB_VIS
    const uint32_t v = vis_of(pad);
    if (v)
        return v < 16u;
#endif
    return pad <= PAD_ROLL32 ? rv_mode() != RV_WAVE : pad < (int)BRK_NPADS || pad == BKF_ARP || pad == BKF_KBR || (MFX_LAY && pad == BKF_BMX);
}
static uint32_t pic_end(void) { return pg_lay() & LY_CARDS ? 206u : 192u; }   /* (the rows a key's picture has: from pg_top to there) */
static uint32_t fx_top(void) { return (pg_top() + pic_end() - FX_H) / 2u; }
#if MFX_LAY
static void bmx_faders(int32_t FY, int32_t FH, uint32_t on);
#endif
/* the three that are no PAD_*: KILL BREAK its shape (0.9.58: the break's level falling as its MODE says), BRK MIX its three faders, an ARP key
 * its effect, big, lit while on (a function of their own: the switch below stays the pads', a short table) */
static __attribute__((noinline)) void draw_fx_key(int pad)
{
#if !LB_VIS                               /* (KILL BREAK's box, ARP's: fx_bar_of draws them) */
    int32_t i;
    if (pad == BKF_KBR) {
        static const char *const KD[KB_N] = {"THE BREAK FADES OUT", "THE BREAK CUT AT ONCE", "OUT AT THE BAR'S END,",
                                             "TO ITS LOOP'S END, THEN FADES OUT"};
        uint32_t kbm = kb_mode();
        for (i = 0; i < 200; i++) {      /* (its level over time: down the ramp, the step, or at the bar's end) */
            int32_t h = kbm == KB_FADE ? 24 - i * 24 / 200 : kbm == KB_CUT ? (i < 20 ? 24 : 0) : kbm == KB_ENDF
                        ? (i < 100 ? 24 : 24 - (i - 100) * 24 / 100) : (i < 150 ? 24 : 0);
            cv_vl(20 + i, FX_SY + 6 - h, h > 0 ? h : 1, h > 0 ? C_HI : C_LINE);
        }
        if (kbm == KB_BAR)                /* (the reverb's tail after it) */
            for (i = 150; i < 220; i++)
                cv_vl(20 + i, FX_SY + 6 - (220 - i) / 7, (220 - i) / 7 + 1, C_DIM);
        cv_xs(20, FX_SY + 11, KD[kbm], C_GRAY);
        if (kbm == KB_BAR)
            cv_xs(20, FX_SY + 22, kb_echo() ? "ITS LAST 8TH INTO THE ECHO AND REVERB" : "ITS LAST 8TH INTO THE REVERB", C_GRAY);
        cv_right(234, 2, &FONT_XS, kbrk_hold ? "OUT" : "BACK",
                kbrk_hold ? C_HI : C_GRAY);
    } else
#endif
    if (pad == BKF_BMX) {
        const char *w = BMX_ACT_NAME[bmx_act()];
        bmx_faders(22, 70, (uint32_t)bmx_heard());
        cv_right(234, 2, &FONT_XS, w, bmx_act() ? C_WHITE : C_GRAY);
    }
#if !LB_VIS
    else if (pad == BKF_ARP) {
        uint32_t e = arpk_fx(arpk_focus());
        int on = arpk_on(arpk_focus());
        const char *n = OVL_NAME[e];
        cv_rect(6, 30, 228, 40, on ? C_HI : C_BLOCK);
        cv_mid(38, &FONT_B, n, on ? C_BLACK : C_GRAY);
        cv_rect(6, 72, 228, 3, C_BLOCK); /* (LOAF BREAKER: its amount) */
        cv_rect(6, 72, (int32_t)ov_amt(e) * 228 / 100, 3, on ? C_HI : C_GRAY);
        cv_xs(6, 78, set.ovl_pad & 32u ? WY_ARP
                                 : arpk_latch(arpk_focus()) && e != OV_RISE ? "LATCH: EACH PRESS ON OR OFF" : "ON WHILE HELD", C_GRAY);
        if (arpk_count() > 1u) {         /* (0.9.45: several ARP keys: which one, each its own effect) */
            char k[12] = "KEY ";
            int_text((int32_t)arpk_focus() + 1, k + 4);
            cv_right(234, 16, &FONT_XS, k, C_HI);
        }
    }
#endif
}
#if LB_FX2 || LB_VIS
/* A BLACK KEY HELD, ITS PICTURE (27 Dec 2026: EFFECTS 2; LB_VIS: ARP's first sixteen, the kick's keys, the break's): one bar of the break, 15 px a
 * 16th, as the key makes it, the white line where it is in the bar. Its colours, its height: PERFORM's; a kick (four a bar where the kick's own effects are
 * drawn) the same way, all lows. One loop, fx_bar: a case each, a column is a fx_px_t */
enum { FP_REP, FP_RUSH, FP_UP, FP_BAR, FP_HALF, FP_GRAIN, FP_ZIG, FP_SPIN, FP_ECHO, FP_DBL, FP_FOL, FP_SWAP, FP_THROW, FP_RTAIL, FP_TCUT, FP_CLIMB,
       FP_FALL, FP_KCK, FP_BRK, FP_OV = 32 };   /* (LB_VIS: FP_KCK fx_kk, FP_BRK fx_bb, FP_OV + e fx_ov) */
typedef struct {
    int32_t c, kick, low;                /* the break's column; the px since a kick began (-1 the break), its lows alone from the low-th on */
    int32_t mid, y, y2;                  /* its middle; a white line's rows (0 none): its pitch, its way, a cutoff */
    uint32_t g, mark;                    /* its height, of 256; a line at the foot: the key acts there */
    uint8_t v[4];                        /* its lows, mids, highs, peak */
} fx_px_t;
static __attribute__((noinline)) void fx_line(int32_t x, int32_t e, int32_t y)   /* (from x to e; a run of columns at once) */
{
    if (y)
        cv_rect(x, y - 1, e - x, 4, C_BLACK), cv_rect(x, y, e - x, 2, C_WHITE);
}
#if LB_VIS
/* ARP'S FIRST SIXTEEN: column x of the bar as effect e leaves it, from what dsp/ovl.c does with AMOUNT, RATE, SWEEP; t: the px since it came on, there. The
 * filters (DIVE RISE RADIO LOW CUT, JET's notch): the colour is what is left, the line the cutoff, 20 Hz at the bottom, 18 kHz at the top. RING, CRUSH and LO-FI
 * are drawn larger than they are, a column being 6 ms */
static __attribute__((noinline)) int32_t fx_sn(int32_t n) { return (int32_t)(256.0f * brk_sin_turns((float)n * (1.0f / 240.0f))); }   /* (n 240ths of a turn) */
static __attribute__((noinline)) void fx_ov(uint32_t e, int32_t x, int32_t t, fx_px_t *o)
{
    const int32_t a = set.ovl_amt[e], w = 60 << (set.ovl_sweep & 3u), div = x << (set.ovl_rate & 3u);
    int32_t lo = 0, hi = 75, h = o->v[3], m = -1, a0 = 1, a1 = 0, i;
    t = clamp(t, 0, w);
    switch (e) {                         /* (lo, hi: what passes) */
    case OV_DIVE: m = hi = 74 - t * (1500 + 41 * a) / (100 * w); break;
    case OV_RISE: m = lo = t * (2250 + 41 * a) / (100 * w); break;
    case OV_LCUT: m = lo = 12 + a / 5; break;
    case OV_RADIO: m = hi = 90 - a * 35 / 100, lo = 90 - hi, o->y2 = 98 - lo; break;
    case OV_JET: m = (int32_t)(7.5f * brk_log2f_c(2822.4f / (276.0f + (float)fx_sn(x)))); break;
    case OV_CRUSH: t = 8 + a * a / 225, h = (h + t / 2) / t * t; break;
    case OV_DIST: h = h * (10 + 3 * a) / (10 + (3 * a * h >> 8)); break;
    case OV_SMASH: h += (220 * h / (h + 5) - h) * a / 100; break;
    case OV_RING: t = fx_sn(x * (833 + a * a) / 333), h = h * (t < 0 ? -t : t) >> 8; break;
    case OV_CHOP: case OV_GATE: h = (div << (e == OV_GATE)) / 30 & 1 ? h * (100 - a) / 100 : h; break;
    case OV_DUCK: t = 60 - x % 60, h -= h * a * (t * t * t / 2160) / 10000; break;
    case OV_PAN: h = h * 100 / (100 + a), o->mid += h * a * fx_sn(div) / 136000; break;   /* (left up, right down) */
    default: break;
    }
    for (i = 0; i < 3; i++) {
        const int32_t f = 13 + 25 * i;   /* (the bands' middles, about 70 Hz, 700 Hz, 6 kHz: 7.5 px an octave, as the line) */
        int32_t q = o->v[i];
        a0 += q;
        if (e <= OV_RADIO || e == OV_LCUT)
            q = q * clamp(8 + (hi - f < f - lo ? hi - f : f - lo), 0, 16) >> 4;
        else if (e == OV_JET)
            q -= q * clamp(16 - (f > m ? f - m : m - f), 0, 16) * a / 1600;
        else if (e == OV_BOOM && !i)
            q += q * a / 32;
        a1 += q;
        o->v[i] = (uint8_t)clamp(q, 0, 255);
    }
    h = h * a1 / a0;                     /* (what is taken out is heard less than it weighs) */
    o->v[3] = (uint8_t)clamp(a1 < a0 ? h * (2 * a0 - a1) / a0 : h, 0, 255);
    o->y = m < 0 ? 0 : 98 - m;
}
/* THE KICK'S KEYS, X2 X4 TRI, AIR: the bar's kicks as they come with the key (KICK KEYS' rhythm, KIL, the others held too), the break where none sounds; those
 * an ARP effect takes too */
typedef struct { uint32_t w; int32_t n, air, hit, end, low, cnt; } fx_kk_t;
static void kk_set(fx_kk_t *s, const brk_status_t *st)
{
    const uint32_t x2 = kick_x2, tri = x2 & 4u || kick_rtri, kk = kick_rcn ? kick_rch[kick_rci % KK_CN] : kick_rhy,
                   own = drum_now[DR_KICK][st->bar64 < 0 ? 0u : (uint32_t)st->bar64 >> 4 & 3u];
    uint32_t w = own && x2 & 3u ? own | (x2 & 2u ? 0xFFFFu : 0x5555u) : own;
    w = kick_rmode == 2u ? w | kk : kk || kick_rmode == 1u ? kk : w;   /* (KICK KEYS: its rhythm instead, or added) */
    s->w = kick_hold && kil_what() != KIL_DRUMS ? 0u : tri ? 0xFFFu : w;
    s->n = tri ? 20 : 15, s->air = k2_air ? k2_air : k2_at(set.kslot)->air, s->hit = -240, s->end = s->cnt = 0, s->low = 9;
}
static void fx_kk(fx_kk_t *s, int32_t x, fx_px_t *o)
{
    const int32_t was = x - s->hit, air = s->air;
    if (!(x % s->n) && s->w >> x / s->n & 1u) {
        /* AIR: the kick's end, half its beat at 100; in a roll (off the beat, close behind another; the next as far) a hole, its share of the beat
         * cubed (kick.c live_make). ROLL SUB: a roll's lows sooner */
        s->hit = x, s->end = 60 - air / 3, s->low = 9, s->cnt++;
        if (was < 38 && x % 60) {
            s->low = 9 - (int32_t)k2_roll() / 16;
            if (air)
                s->end = was - was * was * was / 60 * air / 6000 - air / 25;
        }
    }
    o->low = s->low;
    if (x - s->hit < s->end)
        o->kick = x - s->hit, o->g = 256u;
}
/* THE BREAK, its keys' and under the ARP effects and the kicks: the bar at the tempo (at BREAK TIME HALF eight of the break's steps in it, at DOUBLE its
 * thirty-two; SPLIT: the whole loop; KILL BREAK's END FADE: the loop, then its fade), each step from
 * the slice that really plays there, as it plays: backwards, rolled, cut (dsp/brk.c brk_look). At the foot a line where the key acts: CHAOS's hits, BRK SEQ's,
 * FILL's move where it lands, SPLIT's break B, RANDOM's picks as they were heard, the bar round */
static uint32_t bt_mode(void);
static uint32_t bt_bpos(uint32_t p);
typedef struct { brk_step_t q[32]; uint32_t bits, tail; int32_t z, off, i, sl, c0, v0, per, pe, cut, stop, dir, out, fade; } fx_bb_t;
BRK_COLD static int32_t bb_set(fx_bb_t *s, int pad, uint32_t what, int32_t bar, const brk_status_t *st)   /* (bar: the bar's place, px; back: the white line's) */
{
    const uint32_t bt = bt_mode(), at = st->playing && st->step >= 0 ? (uint32_t)st->step & 31u : 0u, tp = st->playing ? st->pat_pos : 0u, kbm = kb_mode();
    const int endf = what == VP_KBR && kbm == KB_ENDF, loop = endf || what == VP_SPL;
    const int32_t z = endf ? 5 : loop || bt == 3u ? 4 : bt ? 1 : 2, P = 960 / z;   /* (the break's columns, 15 a step, in two pixels; the loop's pixels) */
    const int32_t now = st->playing ? (int32_t)(((float)at + st->phase) * 30.0f) / z : 0;   /* (where it plays, pixels of the loop) */
    int32_t head = loop ? now : bar;
    memset(s, 0, sizeof *s);
    s->z = z, s->i = s->sl = -1, s->cut = 480, s->dir = 1, s->out = 240, s->fade = 1, s->tail = 256u;
    s->bits = brk_look(what, at, bt == 3u ? 2u * tp + (st->phase16 >= 0.5f) : bt_bpos(tp), tp, s->q);
    s->off = loop ? 0 : (now - bar + 96007) / 15 * 15;   /* (the loop's pixel at the bar's 1: on a 16th) */
    if (pad == PAD_RANDOM && st->step >= 0)
        fx_rnd[at & 15u] = (int8_t)st->slice;
    if (what == VP_KBR) {                /* (out from the press, the bar's end or the loop's, over its TIME; BAR END's REVERB after it) */
        const int32_t w = !endf ? 15 : bt == 3u ? 12 : bt ? 3 : 6, p = endf ? P : 240, at0 = kbm == KB_FADE ? now : head;   /* (w px a 16th) */
        int32_t x = at0 - (int32_t)((float)(plat_ms() - vis_t[0]) * fx_cms() * (float)w * (1.0f / 15.0f)) + 96000;
        s->out = kbm == KB_FADE ? 60 : endf ? P : 180;
        s->fade = kbm == KB_BAR ? 60 : KB_T16[kb_time()] * w;
        if (kbm != KB_FADE)
            x = (x / p + 1) * p;
        if (kbm == KB_BAR)
            s->tail = kb_rev();
        head = 96000 + at0 - x + s->out;   /* (gone at the right once it is out) */
        if (!endf)
            s->off += bar - head;
    }
    s->off = (s->off % P + P) % P;
    return head;
}
BRK_COLD static void fx_bb(fx_bb_t *s, int pad, int32_t x, fx_px_t *o)
{
    static const uint8_t RP[BRK_SROLL_N] = {0u, 60u, 45u, 30u, 23u, 20u, 15u, 10u, 8u, 4u};   /* (a ROLL's hit, 15 a 16th) */
    const int32_t X = (s->off + x) * s->z / 2, y = X / 15;   /* (its column of the loop, its step) */
    const uint32_t gd = set.pads.gate_div % BRK_GATE_DIVS;
    int32_t a;
    while (s->i < y) {                   /* (the step begins: another hit, or the one before rings on) */
        const brk_step_t *e = &s->q[++s->i & 31];
        const int32_t r = pad == PAD_RANDOM ? fx_rnd[s->i & 15] : -1;
        int32_t n = e->on ? e->slice : s->sl;
        int hit = e->on != 0u;
        if (r >= 0 && r != n)
            n = r, hit = 1, s->bits |= 1u << (s->i & 31);
        if (!hit)
            continue;
        s->sl = n, s->v0 = s->i * 15, s->dir = e->flags & STEP_REVERSE ? -1 : 1, s->c0 = fx_scol(n + (s->dir < 0)), s->stop = e->on & 2;
        s->per = RP[e->rsv[0] % BRK_SROLL_N], s->pe = 480;
        if (!s->per && e->ratchet > 1u)
            s->per = 15 / (int32_t)e->ratchet, s->pe = 15;
        s->cut = n < 0 ? 0 : e->flags & STEP_CUT ? 7 : 480;   /* (a quarter of an 8th) */
    }
    a = X - s->v0;
    a = s->per && a < s->pe ? a % s->per : a;
    a = s->stop ? a < 120 ? a - a * a / 240 : s->cut : a;   /* (a tape stop: half a bar) */
    if (a >= s->cut || (pad == PAD_GATE && (s->off + x) * 2 % (60 / s->z << !gd) % (60 >> gd) >= (int32_t)((float)(60 >> gd) * set.pads.gate_len)))   /* (GATE
                                          * again from each step of the break's, at 1/8 every other: brk.c gate_pos; at DOUBLE it may never close) */
        o->g = 0u;
    else if (x >= s->out)
        o->g = x - s->out >= s->fade ? 0u : s->tail * (uint32_t)(s->fade - x + s->out) / (uint32_t)s->fade;
    o->c = s->c0 + s->dir * a;
    o->mark = s->bits >> (y & 31) & 1u && X % 15;
}
#endif
/* k the FP_*; p its piece, its period (px), the way for the kick's, a VP_* (FP_BRK); back: how many kicks (FP_KCK) */
static __attribute__((noinline)) uint32_t fx_bar(uint32_t k, int32_t p, int pad, const brk_status_t *st)
{
#if LB_VIS
    const int32_t from = fx_from;
    const uint32_t e = k - FP_OV;
    const int32_t am = set.ovl_amt[e & 15u];
    const int thru = k >= FP_OV && arp_route(e) == 2u, heard = k >= FP_KCK || k == FP_BAR;   /* (it TAKES the KICK alone; drawn over the break as it plays) */
    fx_bb_t bb;
    fx_kk_t kk = {0};
#else
    static int32_t from;                 /* (the break's column as the key went down) */
#endif
#if LB_VIS
    int32_t head = st->bar16 < 0 || !st->playing ? 0 : (int32_t)(((float)st->bar16 + st->phase16) * 15.0f);   /* (the tempo's 16ths, BREAK TIME or not) */
#else
    int32_t head = st->step < 0 ? 0 : (int32_t)(((float)(st->step & 15) + st->phase) * 15.0f);
#endif
    int32_t x, b0 = st->step < 0 ? 0 : (st->step & 16) * 15, n = p > 0 ? p : 60, hit = -240, y = 0, yx = 0, y2 = 0, mx = 0;   /* (the line's run, the mark's) */
    uint32_t mark = 0u;
    const brk_break_t *b = brk_get_break();
#if LB_FX2
    const float len = k == FP_DBL && ovl_am[OV_DOUBLE] < 100u ? brk_exp2f_c(0.03f * (float)ovl_am[OV_DOUBLE] - 3.0f) :
                      k == FP_FOL && ovl_am[OV_FOLLOW] < 100u ? brk_exp2f_c(0.04f * (float)ovl_am[OV_FOLLOW] - 4.0f) : 1.0f;   /* (their LENGTH) */
#endif
#if LB_VIS
    const int32_t on = (int32_t)(ovl_since(e) / (441000u / set.tempo_x10)) - head;   /* (px since the ARP effect came on, at x 0) */
    if (thru || k == FP_KCK)
        kk_set(&kk, st);
    if (heard)
        head = bb_set(&bb, pad, k == FP_BRK ? (uint32_t)p : 0u, head, st);
#else
    (void)pad;
    if (plat_ms() - ui.pad_since < 50u)
        from = fx_scol(st->slice >= 0 ? st->slice : 0);
#endif
    for (x = 0; x < 240; x++) {
        int32_t u = x % n, q = x / n, up = q * n / 3, bow = x * x / 768;
        fx_px_t o = {from + u, -1, 9, FX_MID, 0, 0, 256u, 0u, {0u}};
        uint32_t a;
        switch (k) {
        case FP_BAR: o.c = b0 + x; break;   /* (LB_VIS: below, as it plays) */
#if LB_FX2
        case FP_RUSH: a = (uint32_t)(u < n / 2 ? n / 8 : u < n * 3 / 4 ? n / 16 : n / 32), o.c = from + (int32_t)((uint32_t)u % (a > 3u ? a : 3u)); break;   /* (shorter and shorter) */
        case FP_UP: o.y = 98 - up; break;
        case FP_DBL: {                   /* (the loop's eighths, 30 px, as many in a beat as dsp/ovl.c dbl_n says and from dbl_at, each cut where the next begins) */
            const int32_t j = x / 60 * 4, h = (int32_t)dbl_n((uint32_t)j), i = x % 60 * h / 30;
            u = x % 60 - i * 30 / h, u = p == 3 ? u % 15 : u;
            o.c = (p < 2 ? 0 : b0) + (int32_t)dbl_at((uint32_t)j) * 15 + i * 30 + u;
            o.g = (float)u >= len * (p == 3 ? 15.0f : 30.0f / (float)h) && (h > 1 || p == 3) ? 0u : o.g;
            break;
        }
        case FP_FOL:                     /* (the break, and a kick on each of its own: brk.c brk_fol_roles; + CUT: over at its next hit) */
            o.c = b0 + x, u = o.c % 30;
            a = b && o.c / 30 < (int32_t)BRK_MAX_SLICES ? b->roles[o.c / 30] >> 4 & 3u : 0u;
            hit = (u == 0 && a & 1u) || (u == 15 && a & 2u) ? x : !u && p ? -240 : hit;
            o.kick = (float)(x - hit) < 60.0f * len ? x - hit : -1;
            break;
        case FP_HALF: o.c = b0 + q * n + u / 2; break;
        case FP_GRAIN: o.c = b0 + q * n / 2 + u; break;
        case FP_ZIG: u = u < n / 2 ? u : n - u, o.c = from + u * 2, o.y = 90 - u * 160 / n; break;   /* (forwards and back, the hand's line over it) */
        case FP_SPIN: o.c = from - x * (320 - x) / 80, o.g = (uint32_t)(256 - x); break;   /* (backwards, fast, then slower and gone) */
        case FP_THROW: o.g = u > 14 ? 0u : o.g;   /* (a hit of it, again and again, each lower) */
            /* fall through */
        case FP_ECHO: o.g >>= (uint32_t)(q * (n + 20) / 60); break;
        case FP_SWAP: o.kick = q & 1 ? -1 : x % 60, o.c = b0 + x; break;
        case FP_RTAIL: u = x % 60, o.kick = 60 - u <= (n < 48 ? n : 48) ? 60 - u : u; break;
        case FP_TCUT:                    /* (what was cut: its outline) */
            u = x % 60, o.kick = u;
            if (u > 15)
                u = (62 - u) * (62 - u) / 75, cv_rect(x, FX_MID - u, 1, 1, C_GRAY), cv_rect(x, FX_MID + u, 1, 1, C_GRAY), o.g = 0u;
            break;
        case FP_CLIMB: o.kick = x % 60, o.y = p < 0 ? 24 + up : 84 - up; break;
        case FP_FALL: o.kick = x % 60, o.y = p < 0 ? 98 - bow : 24 + bow; break;
#endif
        default: break;
        }
#if LB_VIS
        if (heard) {
            /* (LO-FI: each sample held, a block; OCTAVE: each 16th from its start, slower) */
            const int32_t back = k == FP_OV + OV_LOFI ? x % (1 + am / 33) : k == FP_OV + OV_OCT ? x % 15 * am / (100 + am) : 0;
            o.g = 0u;
            if (!thru)
                o.g = 256u, fx_bb(&bb, pad, x - back, &o);
            if (thru || k == FP_KCK)
                fx_kk(&kk, x, &o);
            if (o.kick >= 0)
                o.kick = back < o.kick ? o.kick - back : 0;
        }
#endif
        if (o.kick >= 0) {
            const int32_t j = o.kick;
            a = (uint32_t)((62 - j) * (62 - j)) / 15u;
            o.v[0] = 255u, o.v[1] = j < o.low ? 150u : 24u, o.v[2] = j < 3 ? 190u : 0u, o.v[3] = (uint8_t)(a > 255u ? 255u : a);
        } else
            memcpy(o.v, wave_f[(uint32_t)(o.c + (int32_t)WVF_N * 4) % WVF_N], 4u);
#if LB_VIS
        if (k >= FP_OV)
            fx_ov(e, x, on + x, &o);
#endif
        if (o.g < 8u || o.v[3] < 6u)     /* (silence: its middle) */
            cv_hl(x, FX_MID, 1, C_GRAY);
        wave_full(x, o.mid, FX_HM, o.v, o.g);
        if (o.y != y)
            fx_line(yx, x, y), yx = x, y = o.y;
        if (o.mark != mark) {
            if (mark)
                cv_rect(mx, FX_H - 4, x - mx, 4, C_AMB);
            mx = x, mark = o.mark;
        }
        y2 = o.y2;
    }
    fx_line(yx, 240, y), fx_line(0, 240, y2);
    if (mark)
        cv_rect(mx, FX_H - 4, 240 - mx, 4, C_AMB);
    if (LB_VIS ? st->playing : st->step >= 0)
        cv_rect(head, 0, 2, FX_H, C_WHITE);
#if LB_VIS
    return (uint32_t)kk.cnt;
#else
    return 0u;
#endif
}
static int fx_bar_of(int pad, const brk_status_t *st)   /* the key held's: 1 drawn, 0 not one of these */
{
#if LB_FX2
    static const uint8_t K2[16] = {FP_REP, FP_RUSH, FP_UP, FP_DBL, FP_HALF, FP_GRAIN, FP_ZIG, FP_SPIN, FP_ECHO, FP_FOL, FP_SWAP, FP_THROW, FP_RTAIL,
        FP_TCUT, FP_CLIMB, FP_FALL};
#endif
    const char *n, *w = 0;
    uint32_t e, k;
    int32_t p;
#if LB_VIS
    char t[24] = "";                     /* (a break's name: SPLIT's) */
    const uint32_t v = vis_of(pad) & 15u;
    if (v && v != VP_ARP) {
        k = v == VP_KCK ? FP_KCK : FP_BRK, p = (int32_t)v, n = BKF_LONG[pad], w = t;
        pad_knob_value(pad, v == VP_CHS ? 2 : 0, t);
    } else
#endif
    {
#if LB_VIS
        e = fx_wh ? fx_wh - 1u : arpk_fx(arpk_focus());
        if (pad != BKF_ARP)
            return 0;
        n = OVL_NAME[e], w = ov_k3t(e), k = FP_OV + e, p = 0;
        if (e == OV_OCT)
            int_text(-12 * (int32_t)set.ovl_amt[e] / 100, t), text_cat(t, " ST"), w = t;
#if LB_FX2
        if (e > 15u)
            k = K2[e - 16u], p = KP_48[o2_get(e, 2u)] * 5 / 4;   /* (its piece, 15 px a 16th) */
#endif
        if (!fx_wh && !arpk_on(arpk_focus()))      /* (LATCH, pressed off: the bar as it plays) */
            k = FP_BAR;
#if LB_FX2
        else
#endif
#else
        e = pad == BKF_ARP ? arpk_fx(arpk_focus()) : 0u;
        if (e < 16u)
            return 0;
        n = OVL_NAME[e], w = o2_four(e, 0u), k = K2[e - 16u], p = KP_48[o2_get(e, 2u)] * 5 / 4;
#endif
#if LB_FX2
        if ((LB_VIS || arpk_on(arpk_focus())) && k != FP_BAR && o2_hush() >> e & 1u)
            k = FP_BAR, w = OV_OVER;     /* (it has ended: the bar as it plays) */
        else if (k == FP_DBL || k == FP_FOL)
            p = (int32_t)o2_get(e, 2u);
        else if (k == FP_CLIMB || k == FP_FALL)
            p = o2_get(e, 2u) > (k == FP_FALL ? 3u : 1u) ? -1 : 0;
#endif
    }
    fx_bar(k, p, pad, st);
    if (cv_oy)                           /* (the second band: no words there) */
        return 1;
    (void)fx_label(1, n, C_HI);
    if (w)
        (void)fx_label(-1, w, LB_VIS && pad == BKF_SPL ? C_AMB : C_WHITE);   /* (B's name, the colour of its line) */
    return 1;
}
#endif
static void draw_pic_band(int pad, const brk_status_t *st, uint32_t now, int32_t top)
{
    static const uint8_t RS12[BRK_ROLL_DIVS] = {48u, 24u, 12u, 6u, 3u, 16u, 8u, 4u, 72u, 36u, 18u};   /* (a roll's hit, 12ths of a 16th: brk.c ROLL_STEPS) */
#if LB_VIS
    const int32_t from = fx_from;
#else
    static int32_t from;                 /* (the break's column when REV or HLF was pressed) */
#endif
    const brk_padset_t *p = &set.pads;
    const brk_fx_t *f = &set.fx;
    char t[24];
    int32_t i, s = st->slice >= 0 ? st->slice : 0;
    uint32_t held = now - ui.pad_since;
    float cpx = fx_cpx(), spx = 15.0f / cpx;   /* (pixels a 16th) */
    int wave = pad <= PAD_FREEZE || pad == PAD_HALF || pad == PAD_DUB;
    cv_new(FX_PB);
#if LB_FX2 || LB_VIS
    cv_oy = -top;
    if (fx_bar_of(pad, st)) {
        cv_oy = 0;
        cv_put(fx_top() + (uint32_t)top);
        return;
    }
#endif
    cv_oy = (wave ? 0 : 4) - top;        /* (this band's rows of the picture) */
    t[0] = 0;
    if (pad <= PAD_ROLL32 && roll_tk())  /* (LOAF BREAKER: what it rolls, but the break alone) */
        cat_two(t, ROLL_THRU_NAME[roll_tk()], " ");
    text_cat(t, pad <= PAD_ROLL32 ? "ROLL" : BKF_LONG[pad]);
    if (pad <= PAD_ROLL32) {
        cat_two(t, " ", BRK_ROLL_DIV_NAME[p->roll_div[pad] % BRK_ROLL_DIVS]);
    }
    if (!wave)
        cv_text(6, 0, &FONT_B, t, C_HI);
#if !LB_VIS
    if (held < 50u)
        from = fx_scol(s);
#endif
    draw_fx_key(pad);
    switch (pad <= PAD_ROLL32 ? 0 : pad) {
    case 0: {                            /* ROLL: the caught slice from its start again and again, each hit as long as the RATE says, fading or
                                          * swelling, the one playing over a white bar */
        float w = (float)RS12[p->roll_div[pad] % BRK_ROLL_DIVS] * (1.0f / 12.0f) * spx, g = (float)(p->roll_level ? p->roll_level : 100u) * 2.56f, x0 = 0.0f;
        int32_t n = (int32_t)(240.0f / w), c0 = fx_scol(st->roll_slice >= 0 ? st->roll_slice : s), cur = (int32_t)st->roll_n % (n > 0 ? n : 1);
        for (i = 0; x0 < 240.0f; i++, x0 += w) {
            int32_t x, a = (int32_t)(x0 + 0.5f), z = (int32_t)(x0 + w + 0.5f);
            for (x = a; x < z && x < 240; x++)
                fx_wcol(x, (float)c0 + (float)(x - a) * cpx, (uint32_t)g);
            if (i == cur)
                cv_rect(a, FX_H - 4, z - a, 4, C_WHITE);
            g = p->roll_decay >= 0.0f ? g * (1.0f - p->roll_decay) : g + (256.0f - g) * -p->roll_decay;
            if (g < 5.0f)
                g = 5.0f;
        }
        fx_label(1, t, C_HI);
        num_unit((int32_t)st->roll_n, t, " HITS");
        fx_label(-1, t, C_WHITE);
        break;
    }
#if !(MFX_PADOFF >> 3 & 1)   /* REVERSE */
    case PAD_REVERSE: {                  /* REVERSE: the break running backwards past a fixed playhead, chevrons */
        float at = (float)(from + 4 * (int32_t)WVF_N) - (float)(held % 60000u) * fx_cms() * p->rev_speed;
        for (i = 0; i < 240; i++)
            fx_wcol(i, at - (float)(i - 120) * cpx, 256u);
        cv_rect(119, 0, 3, FX_H, C_WHITE);
        for (i = 0; i < 4; i++) {        /* two chevrons pointing left, sliding, on the wave itself: their dark edge, then the white (26 Dec 2026, FLEXOR:
                                          * "un gros carré noir tout moche"; "du blanc un petit peu détouré") */
            int32_t cx = 32 + (i & 1) * 24 + 8 - (int32_t)(held / 60u % 11u), o = i < 2 ? 2 : 0, r;
            for (r = 0; r < 13; r++)
                cv_rect(cx + r - o, FX_MID - r - 1 - o, 5 + 2 * o, 2 + 2 * o, o ? C_BLACK : C_WHITE),
                cv_rect(cx + r - o, FX_MID + r - 1 - o, 5 + 2 * o, 2 + 2 * o, o ? C_BLACK : C_WHITE);
        }
        fx_label(1, t, C_HI);
        break;
    }
#endif
#if !(MFX_PADOFF >> 5 & 1)   /* HALF */
    case PAD_HALF: {                     /* HALF SPEED: the break stretched, coming in at the right as slowly as it plays */
        float at = (float)from + (float)(held % 600000u) * fx_cms() * p->half_speed;
        for (i = 0; i < 240; i++)
            fx_wcol(i, at - (float)(239 - i) * cpx * p->half_speed, 256u);
        cv_rect(237, 0, 3, FX_H, C_WHITE);
        fx_label(1, t, C_HI);
        times_text(p->half_speed, t);
        fx_label(-6, t, C_WHITE);
        break;
    }
#endif
#if !(MFX_PADOFF >> 7 & 1) && !LB_VIS   /* GATE: fx_bar */
    case PAD_GATE: {                     /* GATE: the bar's gates, open part lit, the one playing bright */
        int32_t cells = 8 << (p->gate_div % BRK_GATE_DIVS), w = 236 / cells, curc;
        float pos = (float)(st->step < 0 ? 0 : st->step % 16) + st->phase;
        curc = (int32_t)(pos * (float)cells / 16.0f) % cells;
        for (i = 0; i < cells; i++) {
            int32_t open = (int32_t)((float)(w - 1) * p->gate_len);
            cv_rect(2 + i * w, 34, w - 1, 48, C_BLOCK);
            cv_rect(2 + i * w, 34, open < 1 ? 1 : open, 48, i == curc ? (st->gate > 0.5f ? C_WHITE : C_HI) : C_AMB);
        }
        break;
    }
#endif
#if !(MFX_PADOFF >> 8 & 1) && !LB_VIS   /* RANDOM: fx_bar */
    case PAD_RANDOM: {                   /* RANDOM: dice over the slices, the one sounding big */
        uint32_t seed = (uint32_t)(st->step + 1) * 2654435761u;
        for (i = 0; i < 16; i++) {
            int32_t x = 120 + (i % 8) * 15, y = 30 + (i / 8) * 32;
            uint32_t r = fx_hash(seed + (uint32_t)i);
            cv_rect(x, y, 13, 28, i == s ? C_HI : (r & 3u) == 0u ? C_GRAY : C_BLOCK);
        }
        int_text(s + 1, t);
        cv_text2(20, 30, &FONT_B, t, C_WHITE);
        if (p->rnd_pitch > 0.0f)
            cv_t(20, 72, "+ PITCH", C_AMB);
        break;
    }
#endif
#if !(MFX_PADOFF >> 9 & 1)   /* FILTER */
    case PAD_FILTER: {                   /* FILTER: the response curve, its cutoff sliding to the target */
        float dj = brk_fx_dj_now(), xc = dj > 0.0f ? dj * 220.0f + 10.0f : (1.0f + dj) * 220.0f + 10.0f;
        float res = f->flt_res;
        for (i = 0; i < 240; i++) {
            float x = (float)i, d = dj > 0.0f ? xc - x : x - xc, y;
            y = d < 0.0f ? 1.0f : 1.0f / (1.0f + d * d * 0.004f);   /* past the cutoff: falls away */
            if (d > -12.0f && d < 12.0f)
                y += res * 0.8f * (1.0f - brk_absf(d) / 12.0f);     /* the resonance's bump */
            {
                int32_t h = (int32_t)(y * 34.0f);
                cv_vl(i, 92 - h, h, i % 2 ? C_AMB : C_HI);
            }
        }
        cv_rect((int32_t)xc, 22, 2, 72, C_WHITE);
        dj_text(dj, t);
        cv_right(234, 2, &FONT_XS, t, C_WHITE);
        break;
    }
#endif
#if !(MFX_PADOFF >> 4 & 1)   /* FREEZE */
    case PAD_FREEZE: {                   /* FREEZE: the slice's loop again and again, the one playing framed, a cursor going through it, frost */
        int32_t c0 = fx_scol(s), cw = fx_scol(s + 1) - c0, x, a, z, cur;
        float w, x0 = 0.0f, ph;
        cw = cw > 0 ? cw : 30;
        w = (float)cw / cpx / (float)(1u << (p->frz_len & 3u));
        for (; x0 < 240.0f; x0 += w)
            for (a = (int32_t)(x0 + 0.5f), z = (int32_t)(x0 + w + 0.5f), x = a; x < z && x < 240; x++)
                fx_wcol(x, (float)c0 + (float)(x - a) * cpx, 256u);
        for (i = 0; i < 24; i++) {       /* (dots that twinkle) */
            uint32_t r = fx_hash((uint32_t)i * 977u + held / 180u);
            cv_rect((int32_t)(r % 236u), 2 + (int32_t)((r >> 8) % 98u), 2, 2, (r >> 20) & 1u ? C_WHITE : C_ICE);
        }
        ph = (float)held * fx_cms() / cpx;   /* (where it is, in pixels, round the whole cells there are) */
        cur = (int32_t)(ph / w);
        ph -= (float)cur * w;
        i = (int32_t)(240.0f / w);
        x0 = (float)(cur % (i > 0 ? i : 1)) * w;
        a = (int32_t)(x0 + 0.5f), z = (int32_t)(x0 + w + 0.5f);
        cv_rect(a, 0, z - a, 2, C_WHITE);
        cv_rect(a, FX_H - 2, z - a, 2, C_WHITE);
        cv_vl(a, 0, FX_H, C_WHITE);
        cv_vl(z - 1, 0, FX_H, C_WHITE);
        cv_rect((int32_t)(x0 + ph), 2, 2, FX_H - 4, C_HI);
        fx_label(1, t, C_HI);
        break;
    }
#endif
#if !(MFX_PADOFF >> 10 & 1)   /* DUB */
    case PAD_DUB: {                      /* DUB: the slice's echoes marching out, as far apart as TIME says, each one lower */
        static const uint8_t SP[BRK_DUB_DIVS] = {2, 3, 4, 6};
        float w = (float)SP[f->dub_div % BRK_DUB_DIVS] * spx, per = (float)SP[f->dub_div % BRK_DUB_DIVS] * 15.0f / fx_cms(), ph = 0.0f, g = 256.0f;
        int32_t c0 = fx_scol(s), n = (int32_t)((float)(fx_scol(s + 1) - c0) / cpx), x;
        ph = (float)held / per;
        ph = (ph - (float)(int32_t)ph) * w;
        n = n > 0 ? n : 1;
        n = n > (int32_t)w - 2 ? (int32_t)w - 2 : n;
        for (; ph < 240.0f && g > 4.0f; ph += w, g *= f->dub_fb)
            for (x = 0; x < n; x++)
                if ((int32_t)ph + x < 240)
                    fx_wcol((int32_t)ph + x, (float)c0 + (float)x * cpx, (uint32_t)g);
        fx_label(1, t, C_HI);
        break;
    }
#endif
    default: break;
    }
    cv_oy = 0;
    cv_put(fx_top() + (uint32_t)top);
}

/* LOAF BREAKER (0.9.30, FLEXOR: "le plateau géant décalé", the start-up picture's face on its label): VINYL BREAK held,
 * a Technics platter over the wave and the middle (screen rows 44-187), to the left, cut by the screen: its rim's four
 * rows of strobe dots (the 33's lit: still at full speed, the others creeping; all racing back as it slows), the record,
 * its grooves, the face turning with it; the speed and its semitones in a column on the right. main.c leaves the wave
 * alone meanwhile and draws it again when it goes */
#define VN_CX 70
#define VN_CY 72                         /* (its picture's rows: screen 44 + y) */
#define VN_R 110
static float vn_rows[4];                 /* each strobe row's drift, in dots */
static void vn_circle(int32_t r, float off, int32_t step, uint16_t c, int32_t top, int32_t sz)   /* dots round a circle */
{
    int32_t n = r * 6283 / (step * 1000), d;
    float cs, sn, cd = brk_sin_turns(0.25f + 1.0f / (float)n), sd = brk_sin_turns(1.0f / (float)n), t;
    cs = brk_sin_turns(0.25f + off / (float)n);
    sn = brk_sin_turns(off / (float)n);
    for (d = 0; d < n; d++) {
        int32_t y = VN_CY + (int32_t)((float)r * sn);
        if (y >= top - 2 && y < top + FX_BAND + 2)
            cv_rect(VN_CX + (int32_t)((float)r * cs), y, sz, sz, c);
        t = cs * cd - sn * sd;           /* (the next dot: turned by one step) */
        sn = sn * cd + cs * sd;
        cs = t;
    }
}
static __attribute__((noinline)) void face_decode(uint8_t *face)   /* VINYL BREAK's face, two pixels a byte (27 Dec 2026: its
                                          * reader's 2.6 KB in the canvas, not on the stack: fm1.toml main_stack) */
{
    ac_t a;
    uint32_t i;
    const uint8_t *c = 0;
    _Static_assert(sizeof(ac_mem_t) <= CV_MAX * 2u, "the face's reader in the canvas");
    lcd_sync();                          /* (the panel may still be reading the last strip) */
    ac_open(&a, (ac_mem_t *)(void *)cv_px, FACE_AC);   /* (nothing drawn yet: the canvas for its reader) */
    for (i = 0; i < FACE_N * FACE_N; i++) {
        if (!(i % FACE_N))
            c = ac_row(&a, i / FACE_N, FACE_N);
        face[i >> 1] = (uint8_t)(face[i >> 1] << 4 | c[i % FACE_N]);
    }
}
static __attribute__((noinline)) void vn_band(const brk_status_t *st, const uint8_t *face, int32_t top)
{
    float tape = st->tape, ca = brk_sin_turns(0.25f - ui.reel), sa = brk_sin_turns(-ui.reel);
    int32_t r, x, y;
    char t[16];
    cv_new(FX_BAND);
    cv_oy = -top;
    fx_disc(VN_CX, VN_CY, VN_R + 2, C_BLOCK);
    for (r = 0; r < 4; r++)
        vn_circle(VN_R - 2 - r * 4, vn_rows[r], 4, r == 1 ? C_HI : C_GRAY, top, 2);
    fx_disc(VN_CX, VN_CY, VN_R - 18, C_DIM);   /* the mat's edge, the record, its grooves */
    fx_disc(VN_CX, VN_CY, VN_R - 21, C_BLACK);
    for (r = VN_R - 25; r > 40; r -= 5)
        vn_circle(r, 0.0f, 3, C_LINE, top, 1);
    fx_disc(VN_CX, VN_CY, 36, C_HI);     /* the label: the face, turning with the record */
    for (y = VN_CY - 32; y < VN_CY + 32; y++) {
        if (y < top || y >= top + FX_BAND)
            continue;
        for (x = -32; x < 32; x++) {
            int32_t dy = y - VN_CY, sx = (int32_t)(ca * (float)x - sa * (float)dy) + 32,
                    sy = (int32_t)(sa * (float)x + ca * (float)dy) + 32;
            uint32_t v;
            if ((uint32_t)sx >= FACE_N || (uint32_t)sy >= FACE_N)
                continue;
            v = face[((uint32_t)sy * FACE_N + (uint32_t)sx) >> 1];
            v = sx & 1 ? v & 15u : v >> 4;
            if (v)
                cv_pset(VN_CX + x, y, (uint16_t)((v * 2u) << 11 | (v * 4u) << 5 | v * 2u));
        }
    }
    fx_disc(VN_CX, VN_CY, 2, C_BLACK);
    cv_rect(VN_CX + (int32_t)(68.0f * brk_sin_turns(0.25f + ui.reel * 3.0f)) - 1,
            VN_CY + (int32_t)(68.0f * brk_sin_turns(ui.reel * 3.0f)) - 1, 3, 3, C_WHITE);   /* a glint in the grooves */
    cv_rect(178, 0, 62, VN_CY * 2, C_BLACK);   /* the column: the speed, its semitones, the record, THRU */
    cv_vl(178, 0, VN_CY * 2, C_LINE);
    num_unit((int32_t)(tape * 100.0f + 0.5f), t, "%");
    cv_text2(236 - text2_w(&FONT_B, t), 6, &FONT_B, t, tape < 0.02f ? C_HI : C_WHITE);
    t[0] = 0;
    if (tape > 0.004f)
        signed_tenths(12.0f * brk_log2f(tape), " ST", t);
    else
        text_cat(t, "STOP");
    cv_right(236, 40, &FONT_B, t, C_HI);
    cv_right(236, 112, &FONT_XS, "33 1/3 RPM", C_GRAY);
    cv_right(236, 126, &FONT_XS, THRU_NAME[set.vinyl & 3u], C_GRAY);
    cv_oy = 0;
    cv_put(44u + (uint32_t)top);
}
static __attribute__((noinline)) void draw_vinyl(const brk_status_t *st, uint32_t now)   /* (noinline: its face's 2 KB out of
                                          * app_frame's frame) */
{
    uint8_t face[FACE_N * FACE_N / 2u];
    static const float CREEP[4] = {0.6f, 0.0f, -0.5f, 1.1f};   /* (the 45's, 50 / 60 Hz rows creep; the 33's still) */
    static uint32_t last;
    float dt = (float)(now - last > 100u ? 33u : now - last) * 0.001f;
    int32_t r;
    last = now;
    for (r = 0; r < 4; r++) {
        vn_rows[r] += (CREEP[r] * st->tape - (1.0f - st->tape) * 24.0f) * dt;
        if (vn_rows[r] < -1000.0f || vn_rows[r] > 1000.0f)
            vn_rows[r] = 0.0f;
    }
    face_decode(face);                   /* (FACE_AC, 634 B; once a drawing, not once a band: 27 Dec 2026) */
    for (r = 0; r < 3; r++)
        vn_band(st, face, r * FX_BAND);
}

/* (drawn in two bands of FX_PB rows: the canvas is 60 rows) */
static void draw_fx(int pad, const brk_status_t *st, uint32_t now)
{
    if (pad == PAD_TAPESTOP && !LB_CUT_VINYL && !(MFX_PADOFF >> 6 & 1)) {   /* (the CUSTOM without its picture: the slice's, as the others) */
        draw_vinyl(st, now);
        return;
    }
#if LB_VIS
    if (pad == VIS_WH) {
        fx_wh = vw_k[vw_i], pad = BKF_ARP;
        if (!fx_wh)                      /* (let go since) */
            return;
    }
#endif
    draw_pic_band(pad, st, now, 0);
    draw_pic_band(pad, st, now, FX_PB);
#if LB_VIS
    fx_wh = 0u;
#endif
}

/* GLOUPI BREAKS: the ARP black key (BKF_ARP; LOAF BREAKER, 11 Nov 2026: DUB back beside it): an OVERLAY effect, held
 * or switched on, over what the ARP page has on, with the ARP page's settings (ovl.c); 0.9.45: each ARP key its own
 * (arpk_*, above). On: any of them */
static int ovl_pad_on(void)
{
    uint32_t j;
    for (j = 0; j < 11u; j++)
        if (arpk_on(j))
            return 1;
    return 0;
}


/* LOAF BREAKER (11 Nov 2026): a black key's function lit: a pad on (or rolling the kick), the ARP key's effect on,
 * the kicks held quiet, the DISTO switch on, its SUB FX switch on (0.244's BEGINNER restrictions gone: FLEXOR) */
static int mo_off(void);               /* (0.9.86: track.c, the MOT key) */
static int bkf_lit(uint32_t f, const brk_status_t *st)
{
    if (f < BRK_NPADS)
        return (int)((st->pads >> f) & 1u) || roll_lit(f);
#if LB_MYK
    if (f == BKF_MYK)                    /* (the white keys MY KEYS' in place of the slices) */
        return my_all();
#endif
    if (f == BKF_ARP)
        return ovl_pad_on();
    if (f == BKF_KIL)
        return kick_hold != 0u;
    if (f == BKF_DST)                    /* (the switch on, even with the DISTO at 0 %: 0.268, FLEXOR) */
        return !terror_off;
    if (f == BKF_DRV)                    /* (0.9.43: the DRIVE switch on, even at 0 %) */
        return !drive_off;
    if (f == BKF_X2)                     /* (0.9.48: the kicks doubled) */
        return (kick_x2 & 1u) != 0u;
    if (f == BKF_X4)                     /* (0.9.55: on every step) */
        return (kick_x2 & 2u) != 0u;
    if (f == BKF_TRI)                    /* (0.9.55: in triplets) */
        return (kick_x2 & 4u) != 0u;
    if (f == BKF_KBR)                    /* (0.9.58: KILL BREAK, the break out) */
        return kbrk_hold != 0u;
    if (f >= BKF_KCK && f <= BKF_CLP)    /* (0.9.81: a drum's key, lit while held) */
        return (ui.keys & PAD_BIT(f)) != 0u;
    if (f == BKF_BRC)                    /* (29 Nov 2026: lit while its move plays) */
        return brk_bcore_moving() != 0u;
    if (f == BKF_SCH)                    /* (29 Nov 2026: lit while HOME › BRKCORE's SCHEME is heard) */
        return poly_heard();             /* (1 Dec 2026: the schemes POLY's presets, SCH its switch as PLY) */
    if (f == BKF_BTM)                    /* (4 Dec 2026: lit while BREAK TIME is not NORMAL) */
        return (set.bkeys.bk[BK_BHALF] & 3u) != 0u;   /* (13 Dec 2026: DOUBLE, 2, too) */
    if (f == BKF_NTE)                    /* (8 Dec 2026: lit while one of them sounds; by key: ntk_on) */
        return nte_cur != 0xFFu;
    if (f == BKF_BMX)                    /* (5 Dec 2026: lit while BREAK MIX is on, ACTIVE not OFF) */
        return bmx_act() != 0u;
    if (f == BKF_PLY)                    /* (1 Dec 2026: lit while HOME › POLY is heard) */
        return poly_heard();
    if (f >= BKF_KDR && f <= BKF_KCP)    /* (0.9.96: lit while its drums are off: KDR all three) */
        return f == BKF_KDR ? drum_mute == KDR_ALL : (drum_mute & KDR_BIT[f - BKF_KSN]) != 0u;
    if (f == BKF_MOT)                    /* (0.9.86: the motions played) */
        return !mo_off();
    if (f >= BKF_HRM && f <= BKF_CLK) {   /* (4 Dec 2026: the sculpting keys, lit while what they switch is heard) */
        const kick_px_t *x = kpx_now();
        const kick_ps_t *p = &set2.kps[ks_now()];
        const kick_t *k = &set.kick;
        switch (f) {
        case BKF_HRM: return !(x->xoff & KO_HRM) && (p->hm[0] || p->hm[1] || p->hm[2] || p->hm[3]);
        case BKF_SCR: return !(x->xoff & KO_SCR) && KICK_TERROR2(k);
        case BKF_SCK: return !(x->xoff & (KO_SCK | KO_DPL)) && KICK_T_SCREECH(k);
        case BKF_DPL: return !(x->xoff & KO_DPL) && (KICK_T_DRIVE(k) || dt_pos() || dt_table() || kwv_now()->scan || KICK_T_SCREECH(k) || KICK_T_TAIL(k));
        case BKF_WRK: return !(x->xoff & KO_WRK) && set2.kwr[ks_now()].type && set2.kwr[ks_now()].mix;
        case BKF_MBD: return 0;          /* (MB DRIVE out on 9 Dec 2026: a key still set to it does nothing) */
        case BKF_DEN: return !(x->xoff2 & KO2_DEN) && p->de[0];
        default:
#if LB_KM2                                /* (22 Dec 2026: PUNCH or HIT a mode: its own level) */
        {
            const kick_src_t *s = k2_now();
            if (f != BKF_GRT && !(x->xoff2 & KO2_MOD) && (f == BKF_PNC ? s->punch : s->hit))
                return !(x->xoff2 & (KO2_PNC << (f - BKF_PNC))) && (f == BKF_PNC ? s->p[0] : s->h[0]);
        }
#endif
            return !(x->xoff2 & (KO2_PNC << (f - BKF_PNC))) && k->l[KL_PUNCH + (f - BKF_PNC)].level > 0.0f;
        }
    }
#if LB_KM2
    if (f == BKF_MOD) {                  /* (22 Dec 2026: a mode of SUB, PUNCH or HIT heard) */
        const kick_src_t *s = k2_now();
        return !(kpx_now()->xoff2 & KO2_MOD) && (s->sub || s->punch || s->hit);
    }
    if (f == BKF_AIR)
        return k2_air != 0u;
    if (f == BKF_CRK)
        return k2_crk != 0u;
    if (f == BKF_RSB)
        return k2_roll() != 0u;
#endif
    if (f == BKF_MEQ) {                  /* (20 Dec 2026: the kick's MID EQ heard: a band's GAIN set, not switched off) */
        const kick_px_t *x = kpx_now();
        const kick_me_t *m = kme_now();
#if LB_KEQ_TY
        if (m->ty)
            return !(x->xoff2 & KO2_MEQ);
#endif
        return !(x->xoff2 & KO2_MEQ) && (m->g[0] || m->g[1] || m->g[2] || m->g[3]);
    }
    if (f == BKF_PEQ) {                  /* (0.9.93: the kick's PRE EQ heard: a band set, not switched off) */
        const kick_px_t *x = kpx_now();
        return !(x->xoff & 2u) && (x->eq_g[0] || x->eq_g[1] || x->eq_g[2]);
    }
    if (f == BKF_XSB)                    /* (0.9.86: the kick's SUB SPLIT heard: an X FREQ, not switched off) */
        return kpx_now()->xo && !(kpx_now()->xoff & 1u);
    if (f == BKF_SPL)                    /* (0.9.78: the break playing's SPLIT on) */
        return split_on() != 0u;
    if (f == BKF_CHS)                    /* (0.9.76: CHAOS heard: the switch on and something set) */
        return !chaos_off && kx2.ch_tag == CH_TAG && (kx2.chaos[0] || kx2.chaos[1] || kx2.chaos[2]);
    if (f == BKF_SDR)                    /* (0.9.57: SUB DRIVE, the SUB layer's effect DRIVE, heard) */
        return set.kick.l[KL_SUB].fx == KFX_DRIVE && !subfx_off;
    return !subfx_off;                   /* (0.9.43: SUB, the SUB FX switch on, even with no effect set) */
}
