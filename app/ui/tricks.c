/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER CUSTOM: ARP's TRICKS, HOME's until 27 Dec (26 Dec 2026, FLEXOR: "une page avec le même principe [que ROLLS], mais avec ... tout ce qui est pitch dive, gate
 * chop ... les avoir sur un menu où je peux les jouer avec les touches blanches ... choisir que sur telle touche j'ai un fill et sur telle touche je
 * peux mettre un tape stop, sur l'autre un drill burst ... et les régler individuellement"): each white key a little effect on the break (dsp brk.h
 * BRK_TRICK), the kick playing on. The key in hand, the one pressed last, has the four knobs, held or not: K1 EFFECT, K2 its own setting, K3 START,
 * K4 PLAYS. (The same day, FLEXOR: "le paramètre par défaut c'est [ONCE dans PLAYS] ... une des options pour que ... ça se déclenche à la fin du
 * break": ONCE to start, START's BAR END and BREAK END, the FILL's LANDS.) One is heard at a time: the key pressed last, then the highest still held, then
 * the latched one. (27 Dec 2026, FLEXOR: "réfléchi a comment améliorer la page des tricks") What a trick is, where it will land, when it is over, read from a
 * metre away: ts_strip and ts_draw; one step past the sixteen, ALL KEYS: START and PLAYS of all, and KICK. (Part of app.c's unity: included by main.c;
 * LB_TRICKS, the CUSTOMs' alone) */

#define TS_RSV 0u                        /* kx2.rsv: TS_TAG, then 12 bits a key: effect | setting << 5 | START's low bits << 8 | PLAYS << 10; then a bit
                                          * a key, START's third (bit 12 here), [25..26]. TS_OLD, VERSION 14 and 15's: without it, HELD to start. SEL WHITE's old bytes,
                                          * which never reached 0xD0; the public firmware reads none of them and keeps them */
#define TS_TAG 0xD2u
#define TS_OLD 0xD1u
#define TS_HI (TS_RSV + 25u)
static const char *const TS_NAME[BRK_TK_N] = {"", "SNARE RUSH", "KICK RUSH", "DRILL BURST", "SLICE LOOP", "PITCH RISE", "PITCH DIVE", "OCTAVES",
    "TAPE STOP", "GATE CHOP", "STABS", "REV SNARE", "7/8 BAR", "SHUFFLE", "REVERSE", "FREEZE", "HALF SPEED", "RANDOM", "DUB"};
static const uint8_t TS_FIRST[16] = {BRK_TK_SRUSH, BRK_TK_KRUSH, BRK_TK_DRILL, BRK_TK_LOOP, BRK_TK_RISE, BRK_TK_DIVE, BRK_TK_OCT, BRK_TK_STOP, BRK_TK_CHOP,
    BRK_TK_STABS, BRK_TK_SHUF, BRK_TK_REV, BRK_TK_FRZ, BRK_TK_HALF, BRK_TK_RND, BRK_TK_DUB};
static const char *const TS_SET[5] = {"LENGTH", "SPEED", "PIECE", "SPEED", "PITCH"};   /* (K2 by ts_kind) */
static const char *const TS_VAL[5][5] = {{"AUTO", "1/8", "1/4", "1/2", "1 BAR"}, {"50 %", "75 %", "100 %", "150 %", "200 %"}, {"WHOLE", "1/2", "1/4", "1/8", ""},
    {"25 %", "33 %", "50 %", "67 %", "75 %"}, {"OFF", "3 ST", "5 ST", "7 ST", "12 ST"}};
static const uint8_t TS_MAX[5] = {4u, 4u, 3u, 4u, 4u}, TS_DEF[5] = {0u, 2u, 1u, 2u, 0u};
static const char *const TS_START[6] = {"1/16", "1/8", "BEAT", "BAR", "BAR END", "BREAK END"};
static const char *const TS_PLAYS[3] = {"HELD", "ONCE", "LATCH"};
#define TS_BK 16u                        /* (LB_TRK: past the page's sixteen, the black keys set to TRK: 16 + j, 16..26) */
static uint32_t ts_dn;                   /* the keys down, pressed on this tab, until let go; from TS_BK the TRK black keys */
static int8_t ts_last, ts_sent = -1, ts_lat = -1, ts_set = -1, ts_hrd = -1;   /* the key in hand; the one the engine was given, the latched one, the two
                                          * whose own settings the pads have: the one asked last and the one heard (-1 none) */
static uint8_t ts_n;
#if LB_MYK                               /* (27 Dec 2026: MY KEYS' sixteen after them, 32 + i, their keys down apart) */
#define TS_KEYS 48u
static uint16_t ts_dn2;
static uint32_t ts_isdn(uint32_t i) { return i > 31u ? ts_dn2 >> (i - 32u) & 1u : ts_dn >> i & 1u; }
static void ts_isup(uint32_t i, uint32_t down)
{
    if (i > 31u)
        ts_dn2 = (uint16_t)((ts_dn2 & ~(1u << (i - 32u))) | down << (i - 32u));
    else
        ts_dn = (ts_dn & ~(1u << i)) | down << i;
}
static uint32_t my_tcfg(uint32_t i);
static void my_tput(uint32_t i, uint32_t c);
#else
#define TS_KEYS (LB_TRK ? 27u : 16u)
#define ts_isdn(i) (ts_dn >> (i) & 1u)
#define ts_isup(i, down) (void)(ts_dn = (ts_dn & ~(1u << (i))) | (uint32_t)(down) << (i))
#endif

static uint32_t ts_kind(uint32_t e) { return e < BRK_TK_REV ? 0u : e == BRK_TK_DUB ? 5u : e - BRK_TK_REV + 1u; }   /* (5: no setting of its own) */
static uint32_t ts_first(uint32_t i) { uint32_t e = TS_FIRST[i & 15u], k = ts_kind(e); return e | (k < 5u ? TS_DEF[k] : 0u) << 5 | (i < TS_BK) << 10; }   /* (ONCE; a black key's: HELD) */
static uint32_t ts_start(uint32_t c) { return (c >> 8 & 3u) | (c >> 12 & 1u) << 2; }
static uint32_t ts_plays(uint32_t c) { return c >> 10 & 3u; }
#if LB_TRK
/* THE TRK BLACK KEYS (27 Dec 2026, app.c BKF_TRK): each its own trick, one for its three layers, as an ARP key its effect; key j as white key j + 1 of
 * the page starts, HELD. SAVED in sixteen bytes of kx2 in a row that no firmware reads (rsv4, selrec, rsv3: 0.9.54's KITS, 0.9.92's REC key), kept whole
 * by every SAVE and the backup: 11 bits a key, ((effect - 1) * 5 + setting) * 18 + START * 3 + PLAYS, then TK_TAG in the last seven */
#define TK_TAG 0x5Au
_Static_assert(offsetof(kx2_t, rsv3) == offsetof(kx2_t, rsv4) + 15u && 5u * 18u * (BRK_TK_N - 1u) <= 2048u, "eleven keys of eleven bits and a tag, in a row");
static uint32_t tk_pack(uint32_t c) { return (((c & 31u) - 1u) * 5u + (c >> 5 & 7u) % 5u) * 18u + ts_start(c) * 3u + ts_plays(c); }   /* (a trick and its four in eleven bits) */
static uint32_t tk_open(uint32_t x)      /* (0: not one) */
{
    uint32_t e = x / 90u + 1u, v = x / 18u % 5u, s = x / 3u % 6u, k = ts_kind(e);
    return e >= BRK_TK_N || (k < 5u && v > TS_MAX[k]) ? 0u : e | v << 5 | (s & 3u) << 8 | x % 3u << 10 | s >> 2 << 12;
}
static uint8_t *tkk_b(void) { return (uint8_t *)&kx2 + offsetof(kx2_t, rsv4); }
static uint32_t tkk_cfg(uint32_t j)
{
    const uint8_t *b = tkk_b(), *p = b + j * 11u / 8u;
    uint32_t x = (p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16) >> (j * 11u & 7u) & 2047u, c = tk_open(x);
    return b[15] >> 1 != TK_TAG || !c ? ts_first(TS_BK + j) : c;
}
static void tkk_put(uint32_t j, uint32_t c)
{
    uint32_t a[11], i;
    uint8_t *b = tkk_b();
    for (i = 0; i < 11u; i++) {
        a[i] = tk_pack(i == j ? c : tkk_cfg(i));
    }
    for (i = 0; i < 16u; i++)
        b[i] = 0u;
    for (i = 0; i < 121u; i++)
        b[i >> 3] |= (uint8_t)((a[i / 11u] >> i % 11u & 1u) << (i & 7u));
    b[15] |= TK_TAG << 1;
    changed();
}
#endif
static uint32_t ts_cfg(uint32_t i)
{
    const uint8_t *p = &kx2.rsv[TS_RSV + 1u + (i & 15u) / 2u * 3u];
    uint32_t c = i & 1u ? p[1] >> 4 | (uint32_t)p[2] << 4 : p[0] | (p[1] & 15u) << 8, k = ts_kind(c & 31u);
#if LB_MYK
    if (i >= 32u)                        /* (ui/mykeys.c) */
        return my_tcfg(i - 32u);
#endif
#if LB_TRK
    if (i >= TS_BK)
        return tkk_cfg(i - TS_BK);
#endif
    if (kx2.rsv[TS_RSV] == TS_OLD && c == (ts_first(i) & 0x3FFu))
        return ts_first(i);              /* (never turned by a hand: as it starts today) */
    if (kx2.rsv[TS_RSV] == TS_TAG)
        c |= (uint32_t)(kx2.rsv[TS_HI + (i >> 3 & 1u)] >> (i & 7u) & 1u) << 12;
    return (kx2.rsv[TS_RSV] == TS_TAG || kx2.rsv[TS_RSV] == TS_OLD) && (c & 31u) && (c & 31u) < BRK_TK_N && (k > 4u || (c >> 5 & 7u) <= TS_MAX[k]) && ts_plays(c) < 3u && ts_start(c) < 6u ? c : ts_first(i);
}
static void ts_put(uint32_t i, uint32_t c)
{
    uint32_t a[16], j;
#if LB_MYK
    if (i >= 32u) {
        my_tput(i - 32u, c);
        return;
    }
#endif
#if LB_TRK
    if (i >= TS_BK) {
        tkk_put(i - TS_BK, c);
        return;
    }
#endif
    for (j = 0; j < 16u; j++)
        a[j] = j == i ? c : ts_cfg(j);
    kx2.rsv[TS_HI] = kx2.rsv[TS_HI + 1u] = 0u;
    for (j = 0; j < 16u; j++)
        kx2.rsv[TS_HI + (j >> 3)] |= (uint8_t)((a[j] >> 12 & 1u) << (j & 7u));
    for (j = 0; j < 8u; j++) {
        uint8_t *p = &kx2.rsv[TS_RSV + 1u + j * 3u];
        p[0] = (uint8_t)a[2u * j];
        p[1] = (uint8_t)((a[2u * j] >> 8 & 15u) | (a[2u * j + 1u] & 15u) << 4);
        p[2] = (uint8_t)(a[2u * j + 1u] >> 4);
    }
    kx2.rsv[TS_RSV] = TS_TAG;
    changed();
}
static void ts_pad1(brk_padset_t *p, int32_t i)   /* (key i's own setting, over the black keys') */
{
    static const float RS[5] = {0.5f, 0.75f, 1.0f, 1.5f, 2.0f}, HS[5] = {0.25f, 0.33f, 0.5f, 0.67f, 0.75f}, RP[5] = {0.0f, 3.0f, 5.0f, 7.0f, 12.0f};
    uint32_t c = i < 0 ? 0u : ts_cfg((uint32_t)i), v = (c >> 5 & 7u) % 5u;
    if ((c & 31u) == BRK_TK_REV)
        p->rev_speed = RS[v];
    else if ((c & 31u) == BRK_TK_FRZ)
        p->frz_len = (uint8_t)v;
    else if ((c & 31u) == BRK_TK_HALF)
        p->half_speed = HS[v];
    else if ((c & 31u) == BRK_TK_RND)
        p->rnd_pitch = RP[v], p->rnd_amount = 1.0f;
}
static void ts_pads(brk_padset_t *p)     /* (the black keys' settings as the engine has them: the tricks' own over them while they are there: the one that waits, the one heard over
                                          * it; but FREEZE takes its PIECE as it begins: there the one that waits has the last word) */
{
    ts_pad1(p, ts_set);
    ts_pad1(p, ts_hrd);
    if (ts_set >= 0 && (ts_cfg((uint32_t)ts_set) & 31u) == BRK_TK_FRZ)
        ts_pad1(p, ts_set);
}
static void ts_padset(void)
{
    brk_padset_t p = set.pads;
    ts_pads(&p);
    brk_padset(&p);
}
static uint32_t ts_word(uint32_t i)      /* key i's word, as the engine wants it, without its number */
{
    static const uint8_t L[5] = {0u, 2u, 4u, 8u, 16u}, G[6] = {1u, 2u, 4u, 16u, BRK_TK_BAREND, BRK_TK_LOOPEND};
    uint32_t c = ts_cfg(i), e = c & 31u;
    return BRK_TRICK(e, e < BRK_TK_REV ? L[(c >> 5 & 7u) % 5u] : 0u, G[ts_start(c) % 6u], ts_plays(c) == 1u, 0u);
}
static uint32_t ts_hot;                  /* (until then the strip shows the key in hand's place in white: a knob or ALGORITHM just turned) */
static uint32_t ts_msg, ts_msgk;         /* (the message that says a key pressed: until when, the key) */
static uint8_t ts_one, ts_had, ts_kept;   /* (the word the engine was given plays once; it has been heard; ts_back's) */
#ifdef PLAT_HOST
static int32_t ts_seen, ts_miss;         /* (ts_watch's; a press with the word of the one before: the engine would not see it) */
#endif
static void ts_send(int32_t i)           /* key i to the engine; -1: let go; -2: let go, and nothing waits any more */
{
    uint32_t w = i < 0 ? 0u : ts_word((uint32_t)i);
    if (i >= 0 && !ts_isdn((uint32_t)i) && ts_lat != (int8_t)i)
        w |= 1u << 19;                   /* (a knob turned while it waits, its key let go: once, as it was) */
    ts_kept = ts_had = 0u;
    ts_one = (uint8_t)(w >> 19 & 1u);
    ts_sent = (int8_t)(i < 0 ? -1 : i);
    if (i >= 0) {
        ts_set = (int8_t)i;
        ts_padset();
        w |= ((uint32_t)i & 15u) << 20 | (uint32_t)i >> 4 << 31 | (uint32_t)i >> 5 << 30;   /* (its key: bits 20-23; 31 a TRK black key, 30 MY KEYS') */
    }
    if (i != -1)
        ts_n = (uint8_t)(ts_n % 63u + 1u), w |= (uint32_t)ts_n << 24;   /* (1..63: never the same word twice, never 0) */
#ifdef PLAT_HOST
    {
        static uint32_t was;
        ts_miss += i >= 0 && w == was;
        was = w;
    }
#endif
    brk_trick(w);
}
static int32_t ts_who(uint32_t w) { return w ? (int32_t)((w >> 20 & 15u) | w >> 31 << 4 | (w >> 30 & 1u) << 5) : -1; }
static int32_t ts_on(int32_t *next)      /* the key heard, the one waiting; -1 none */
{
    uint32_t n, w = brk_trick_on(&n);
    *next = ts_who(n);
    return ts_who(w);
}
static int32_t ts_else(void)             /* the one that goes on once another is let go: held, or latched; -1 none (28 Dec 2026: a ONCE has had
                                          * its one time, its finger still there or not) */
{
    int32_t a = (int32_t)TS_KEYS - 1;
    while (a >= 0 && !(ts_isdn((uint32_t)a) && !ts_plays(ts_cfg((uint32_t)a))))
        a--;
    return a >= 0 ? a : ts_lat;
}
static void ts_back(int32_t none)        /* another let go or taken back: the one held or latched under it, none (-1, -2) without. Heard all along, it goes on as it is:
                                          * sent again it began again in the middle */
{
    int32_t n, h = ts_on(&n), o = ts_else();
    if (o >= 0 && o == h && ts_start(ts_cfg((uint32_t)o)) < 4u) {
        ts_n = (uint8_t)(ts_n % 63u + 1u);
        brk_trick((uint32_t)ts_n << 24 | 1u << 19);
        ts_sent = (int8_t)o;
        ts_one = 0u;
        ts_kept = 1u;
    } else
        ts_send(o >= 0 ? o : none);
}
static int ts_alive(void)                /* (one waits, plays or is latched: TRICKS' tab lit from its row's other pages, as BRK SEQ's) */
{
    int32_t n;
#if LB_MYK                               /* (MY KEYS': its own tab) */
    int32_t h = ts_on(&n);
    return (h >= 0 && h < 32) || (n >= 0 && n < 32) || (ts_lat >= 0 && ts_lat < 32);
#else
    return ts_on(&n) >= 0 || n >= 0 || ts_lat >= 0;
#endif
}
#if LB_MYK
static void ts_forget(uint32_t i)        /* key i is another thing now: its trick over */
{
    int32_t n, h = ts_on(&n);
    ts_isup(i, 0u);
    if (ts_lat == (int8_t)i)
        ts_lat = -1;
    if (h == (int32_t)i || n == (int32_t)i || ts_sent == (int8_t)i)
        ts_back(-2);
}
#endif
/* ARP's DOUBLE plays the break: its steps go two or four a 16th, and a trick begins and ends on them (brk.c dt_play): no place is told */
#if LB_FX2
static int ts_dbl(void) { return ovl_live(OV_DOUBLE, LV_BREAK) != 0u; }
#else
#define ts_dbl() 0
#endif
#ifdef PLAT_HOST
static void ts_watch(void);
#endif
#if LB_MYK
#define TS_STAGE (pg_row() == R_TS || pg_row() == R_MY)
#else
#define TS_STAGE (pg_row() == R_TS)
#endif
static void ts_poll(uint32_t keys)       /* (each pass, after the white keys) */
{
    static uint16_t was;
    int32_t a = ts_sent, h, n;
    uint32_t i;
    for (i = 0; i < 16u; i++)
        if (!(keys >> WK[i] & 1u))
            ts_dn &= ~(1u << i);
#if LB_MYK
    for (i = 0; i < 16u; i++)
        if (!(keys >> WK[i] & 1u))
            ts_dn2 &= (uint16_t)~(1u << i);
#endif
#if LB_TRK
    for (i = 0; i < 11u; i++)
        if (!(keys >> BK[i] & 1u))
            ts_dn &= ~((1u << TS_BK) << i);
#endif
    if (!playing_now())
        ts_lat = -1;                     /* (STOP: the latched one too) */
    h = ts_on(&n);
    ts_had |= h == a;
    if (ts_kept && !playing_now())
        ts_send(a);                      /* (STOP: held on, it begins with PLAY) */
    if (a >= 0 && !ts_isdn((uint32_t)a) && a != ts_lat && !(ts_one && playing_now() && (h == a || n == a))) {   /* (a ONCE plays whole, whatever is held under it) */
        if (n == a && !ts_had && ts_else() >= 0 && ts_start(ts_cfg((uint32_t)a)) > 3u)
            ts_send(a);                  /* (HELD, let go before its end came: once all the same, over the one held) */
        else
            ts_back(-1);
        h = ts_on(&n);
    }
    if (h >= 0 && ts_sent >= 0 && h != ts_sent && !ts_isdn((uint32_t)h) && h != ts_lat && !ts_plays(ts_cfg((uint32_t)h)) &&
        ts_start(ts_cfg((uint32_t)ts_sent)) > 2u) {   /* (28 Dec 2026: HELD, let go while another waits for a BAR or an end: over at once, and that one still
                                          * comes. A BEAT or less: from one finger to the next, no hole) */
        uint32_t nw, w = brk_trick_on(&nw);
        if (!(w >> 19 & 1u) && ts_who(w) == h)
            brk_trick_end(w);
    }
    if (ts_hot && (int32_t)(plat_ms() - ts_hot) >= 0) {
        ts_hot = 0u;                     /* (stopped too: nothing else draws the strip there) */
        ui.redraw |= RG_WAVE;
    }
    if (TS_STAGE && playing_now()) {
        static uint32_t t;
        if (plat_ms() - t >= 33u) {      /* (the stage: its line moves, about 30 times a second) */
            t = plat_ms();
            ui.redraw |= RG_WAVE;
        }
        i = (uint32_t)(n >= 0 ? n : h);
        if (ui.msg_until && ui.msg_until == ts_msg && ts_msgk == i && ts_lat < 0 && (int32_t)(ts_msg - plat_ms()) < 100)
            ui.msg_until = ts_msg = plat_ms() + 100u;   /* (its name in the header until it is over; nothing else's) */
    }
    i = (uint32_t)(h * 64 + n + 65) << 2 | (uint32_t)ts_dbl() << 1 | (playing_now() != 0);
    if (i != was) {                      /* (28 Dec 2026: PLAY, STOP, DOUBLE too: the strip's line, its places) */
        was = (uint16_t)i;
        ui.redraw |= RG_BLOCKS | RG_FOOT | RG_WAVE;   /* (the foot: its tab says it, from its row's others; the strip: stopped, nothing else draws it) */
    }
    n = ts_sent >= 0 ? ts_sent : n;
    if (n != ts_set || h != ts_hrd) {    /* (over: the black keys have their own settings again) */
        ts_set = (int8_t)n;
        ts_hrd = (int8_t)h;
        ts_padset();
    }
#ifdef PLAT_HOST
    ts_watch();
#endif
}

/* its door */
static const char *ts_kname(uint32_t i, uint32_t k)   /* key i's four, the page's or a TRK black key's: their names, their values, their turns */
{
    uint32_t q = ts_kind(ts_cfg(i) & 31u);
    return !k ? "EFFECT" : k == 1u ? (q < 5u ? TS_SET[q] : 0) : k == 2u ? "START" : "PLAYS";
}
static const char *ts_name(uint32_t p, uint32_t k) { (void)p; return ts_last > 15 && k < 2u ? (k && LB_TRK ? "KICK" : 0) : ts_kname((uint32_t)ts_last, k); }
static void ts_kvalue(uint32_t i, uint32_t k, char *t)
{
    uint32_t c = ts_cfg(i), q = ts_kind(c & 31u);
    text_cat(t, !k ? TS_NAME[c & 31u] : k == 1u ? (q < 5u ? TS_VAL[q][(c >> 5 & 7u) % 5u] : "") : k == 2u ? TS_START[ts_start(c) % 6u] : TS_PLAYS[ts_plays(c) % 3u]);
}
static void ts_value(uint32_t p, uint32_t k, char *t)
{
    uint32_t i = ts_last > 15 ? 0u : (uint32_t)ts_last, j, c = ts_cfg(i);
    (void)p;
    if (ts_last > 15 && k < 2u) {
        text_cat(t, !k ? "" : ts_kick(0u) ? "OUT" : "STAYS");
        return;
    }
    for (j = 0; ts_last > 15 && j < 16u; j++)
        if (k == 2u ? ts_start(ts_cfg(j)) != ts_start(c) : ts_plays(ts_cfg(j)) != ts_plays(c)) {
            text_cat(t, "MIXED");
            return;
        }
    ts_kvalue(i, k, t);
}
static void ts_said(uint32_t i)          /* (the header: KEY 8 TAPE STOP) */
{
    char t[8] = "KEY ";
    int_text((int32_t)(i < TS_BK ? i : i - (i < 32u ? TS_BK : 32u)) + 1, t + 4);
    app_say(t, TS_NAME[ts_cfg(i) & 31u]);
}
static void ts_kturn(uint32_t i, uint32_t k, int32_t d)
{
    static const char *const ST[6] = {"ON THE NEXT 1/16", "ON THE NEXT 1/8", "ON THE NEXT BEAT", "ON THE NEXT BAR",
        "IT ENDS WITH THE BAR", "IT ENDS WITH THE BREAK"};
    static const char *const PL[3] = {"WHILE THE KEY IS HELD", "ONE PRESS, ONE TIME", "A PRESS ON, A PRESS OFF"};
    uint32_t c = ts_cfg(i), was = c, q = ts_kind(c & 31u);
    int32_t n;
    if (!k) {
        uint32_t e = (uint32_t)clamp((int32_t)(c & 31u) + d, 1, (int32_t)BRK_TK_N - 1);
        if (e != (c & 31u))
            c = (c & ~0xFFu) | e | (ts_kind(e) == q ? c & 0xE0u : (ts_kind(e) < 5u ? TS_DEF[ts_kind(e)] : 0u) << 5);   /* (another kind: that one's start) */
    } else if (k == 1u && q < 5u)
        c = (c & ~0xE0u) | (uint32_t)clamp((int32_t)(c >> 5 & 7u) + d, 0, TS_MAX[q]) << 5;
    else if (k == 2u) {
        uint32_t s = (uint32_t)clamp((int32_t)ts_start(c) + d, 0, 5);
        c = (c & ~0x1300u) | (s & 3u) << 8 | s >> 2 << 12;
    } else if (k == 3u)
        c = (c & ~0xC00u) | (uint32_t)clamp((int32_t)ts_plays(c) + d, 0, 2) << 10;
    if (c != was) {
        ts_put(i, c);
        if (ts_lat == (int8_t)i && ts_plays(c) != 2u)
            ts_lat = -1;
        (void)ts_on(&n);
        if (n == (int32_t)i || (ts_sent == (int8_t)i && !ts_one))   /* (it waits, or it goes on: as it is now; a ONCE already heard is left alone) */
            ts_send((int32_t)i);
    }
    if (!k)
        ts_said(i);
    else if (k > 1u)
        app_say(k == 2u ? "START" : "PLAYS", k == 2u ? ST[ts_start(c) % 6u] : PL[ts_plays(c) % 3u]);
    ui.redraw |= (uint8_t)(RG_BLOCKS | RG_FOOT | (playing_now() ? 0u : RG_WAVE));   /* (playing: ts_poll draws the stage) */
}
static void ts_turn(uint32_t p, uint32_t k, int32_t d)
{
    uint32_t i;
    char t[16] = "";
    if (ts_last < 16) {
        ts_hot = plat_ms() + 1200u;
        ts_kturn((uint32_t)ts_last, k, d);
        return;
    }
    if (k < 1u + !LB_TRK)
        return;
    if (k == 1u) {                       /* (dsp/fx2_hits.h kx_hits) */
        kx2.rsv[TS_KRSV] = kx2.rsv[TS_KRSV + 1u] = d > 0 ? 0xFFu : 0u;
        changed();
        app_say("KICK", d > 0 ? "OUT UNDER A TRICK" : "PLAYS ON");
        ui.redraw |= RG_FOOT;
        return;
    }
    for (i = 0; i < 16u; i++)
        ts_kturn(i, k, d);
    ts_value(p, k, t);
    app_say("ALL KEYS", t);
}
static int ts_algo(int32_t d)            /* (the key in hand, nothing played, as ARP's EFFECTS) */
{
    ts_hot = plat_ms() + 1200u;
    ts_last = (int8_t)(((uint32_t)ts_last + (d > 0 ? 1u : 16u)) % 17u);
    if (ts_last > 15)
        app_say("ALL KEYS", "TOGETHER");
    else
        ts_said((uint32_t)ts_last);
    ui.redraw |= RG_BLOCKS | RG_FOOT | RG_WAVE;
    return 1;
}
static void ts_press(uint32_t i)         /* key i pressed, the page's or a TRK black key. A key lit goes out: the latched one, the one that waits */
{
    uint32_t c = ts_cfg(i), at = ts_start(c);
    int32_t n;
    int go = playing_now();
    (void)ts_on(&n);
    if (go && (ts_lat == (int8_t)i || (n == (int32_t)i && at > 2u))) {   /* (a BEAT or less: two quick presses are two presses) */
        go = ts_lat == (int8_t)i && n >= 0 && n != (int32_t)i && ts_one;
        if (ts_lat == (int8_t)i)
            ts_lat = -1;
        if (go)
            brk_trick(0u);               /* (the latched one over, the ONCE that waits still comes) */
        else
            ts_back(-2);
        app_say(TS_NAME[c & 31u], "OFF");
    } else {
        if (go && ts_plays(c) == 2u)
            ts_lat = (int8_t)i;
        else
            ts_isup(i, 1u);
        ts_send((int32_t)i);
        app_say(TS_NAME[c & 31u], !go ? "PRESS PLAY" : ts_lat == (int8_t)i ? "LATCHED" : at > 3u ? TS_START[at % 6u] : "");
        ts_msg = ui.msg_until;
        ts_msgk = i;
#if LB_FX2
        if (kbrk_hold)                   /* (28 Dec 2026: a white key's too; a TRK black key's: held.c) */
            foot_say(WY_KBR);
#endif
    }
    ui.redraw |= RG_BLOCKS | RG_FOOT | RG_WAVE;
}
static int ts_white(uint32_t i, uint32_t down)
{
    if (i > 15u || !down)                /* (PG_ASK: they are the page's; a release: ts_poll sees it) */
        return 1;
    ts_last = (int8_t)i;
    ts_press(i);
    return 1;
}
#if LB_TRK
/* A BLACK KEY SET TO TRK: held, its trick, whatever the page; its four on the knobs (pads.c, held.c), its name on the strip (ovl.c bk_nm). As the page's
 * keys: one heard at a time, HELD, ONCE or LATCH */
static uint8_t tkk_last;                 /* (the one pressed last) */
static uint32_t tkk_foc(void)            /* the one its knobs turn: pressed last, or another still held once that one is let go */
{
    uint32_t j;
    if (!(ui.keys >> BK[tkk_last] & 1u))
        for (j = 0; j < 11u; j++)
            if (ui.keys >> BK[j] & 1u && bk_fn(j) == BKF_TRK)
                return j;
    return tkk_last;
}
static uint32_t tkk_c(uint32_t j) { return ts_cfg(TS_BK + j % 11u); }
static uint32_t tkk_fx(uint32_t j) { return tkk_c(j) & 31u; }
static const char *tkk_tname(uint32_t e) { return TS_NAME[e]; }
static int tkk_on(uint32_t j)            /* (lit: pressed, waiting for its START, or heard) */
{
    int32_t n, h = ts_on(&n), i = (int32_t)(TS_BK + j);
    return ts_sent == i || h == i || n == i;
}
static void tkk_key(uint32_t j)
{
    tkk_last = (uint8_t)j;
    ts_press(TS_BK + j);
}
static void tkk_off(void)                /* (bk_release_all: the black keys' alone) */
{
    ts_dn &= 0xFFFFu;
    if (ts_lat >= (int8_t)TS_BK && ts_lat < 32)
        ts_lat = -1;
}
static void tkk_clear(void) { memset(tkk_b(), 0, 16u); }   /* (RESET) */
static const char *tkk_name(uint32_t k) { return ts_kname(TS_BK + tkk_foc(), k); }
static void tkk_value(uint32_t j, uint32_t k, char *t) { ts_kvalue(TS_BK + j, k, t); }
static void tkk_turn(uint32_t j, uint32_t k, int32_t d) { ts_kturn(TS_BK + j, k, d); }
#endif
static uint32_t ts_lit(const brk_status_t *st)   /* KICKS' lights the other way round: 2 4 .. 16 lit, 1 3 .. 15 off (FLEXOR, 25 Dec 2026, of ROLLS); the one
                                          * heard, or waiting, blinks */
{
    int32_t n, h = ts_on(&n);
    uint32_t m = 0x5555FFFFu, up = plat_ms() / 62u & 1u;
    kk_ref = 0xAAAAu;
    if (h < 0)
        up = st->bar16 >= 0 ? (uint32_t)st->bar16 >> 1 & 1u : 0u;   /* (it waits: on the beat; heard: fast) */
    h = h >= 0 ? h : n;
    if (h >= 0 && h < 16) {
        kk_act = (int8_t)h;
        m = (m & ~((1u << 16) << h)) | 1u << h | (up ? 0u : (1u << 16) << h);
    }
    return m;
}
/* A trick's sign, the same on its key, in its place in the break and, while it goes on, over the whole strip: eleven bars, each its bottom (low four
 * bits) and its top (high four), of ten */
static const uint8_t TS_SIGN[BRK_TK_N - 1u][11] = {
    {0x30, 0x00, 0x40, 0x00, 0x60, 0x00, 0x80, 0x80, 0x00, 0xA0, 0xA0},   /* SNARE RUSH: harder, closer */
    {0x50, 0x50, 0x50, 0x00, 0x50, 0x50, 0x00, 0x50, 0x00, 0x50, 0x50},   /* KICK RUSH: low, closer and closer */
    {0xA0, 0xA0, 0x30, 0x30, 0xA0, 0xA0, 0x30, 0x30, 0xA0, 0xA0, 0x30},   /* DRILL BURST: high, low */
    {0xA0, 0x80, 0x60, 0x40, 0x20, 0x00, 0xA0, 0x80, 0x60, 0x40, 0x20},   /* SLICE LOOP: the same, again */
    {0x30, 0x30, 0x30, 0x62, 0x62, 0x62, 0x84, 0x84, 0x84, 0xA7, 0xA7},   /* PITCH RISE: steps up */
    {0xA7, 0xA7, 0x84, 0x84, 0x84, 0x62, 0x62, 0x62, 0x30, 0x30, 0x30},   /* PITCH DIVE: steps down */
    {0x40, 0x40, 0x40, 0x40, 0x40, 0x00, 0xA6, 0xA6, 0xA6, 0xA6, 0xA6},   /* OCTAVES: low, high */
    {0xA0, 0xA0, 0x90, 0x80, 0x60, 0x50, 0x40, 0x30, 0x20, 0x10, 0x10},   /* TAPE STOP: down to nothing */
    {0xA0, 0xA0, 0xA0, 0x00, 0x00, 0xA0, 0xA0, 0xA0, 0x00, 0x00, 0xA0},   /* GATE CHOP: holes */
    {0xA0, 0x60, 0x30, 0x00, 0x00, 0x00, 0xA0, 0x60, 0x30, 0x00, 0x00},   /* STABS: two hits, silence */
    {0x10, 0x10, 0x20, 0x30, 0x40, 0x50, 0x70, 0xA0, 0x00, 0x00, 0x00},   /* REV SNARE: it swells, cut */
    {0xA0, 0x60, 0x80, 0x60, 0xA0, 0x60, 0x80, 0x00, 0x00, 0xA0, 0x60},   /* 7/8 BAR: the 1 too soon */
    {0x40, 0x40, 0x40, 0x00, 0xA6, 0xA6, 0xA6, 0x00, 0x73, 0x73, 0x73},   /* SHUFFLE: out of order */
    {0x64, 0x73, 0x82, 0x91, 0xA0, 0x64, 0x73, 0x82, 0x91, 0xA0, 0x00},   /* REVERSE: back */
    {0xA0, 0xA0, 0x73, 0x73, 0x73, 0x73, 0x73, 0x73, 0x73, 0x73, 0x73},   /* FREEZE: held */
    {0xA0, 0xA0, 0x80, 0x80, 0x60, 0x60, 0x00, 0xA0, 0xA0, 0x80, 0x80},   /* HALF SPEED: twice as wide */
    {0x70, 0x30, 0xA0, 0x50, 0x20, 0x90, 0x40, 0x80, 0x30, 0xA0, 0x60},   /* RANDOM: any */
    {0xA0, 0xA0, 0x00, 0x70, 0x70, 0x00, 0x40, 0x40, 0x00, 0x20, 0x20},   /* DUB: again, lower */
};
static void ts_sign(uint32_t e, int32_t x, int32_t w, int32_t yb, int32_t H, int32_t xa, int32_t xz, uint16_t ink)   /* trick e's, w wide from x, H tall
                                          * standing on yb, only its columns from xa to xz */
{
    int32_t j, a, z;
    for (j = 0; j < 11; j++) {
        int32_t v = TS_SIGN[(e - 1u) % (BRK_TK_N - 1u)][j], lo = (v & 15) * H / 10, hi = (v >> 4) * H / 10;
        a = x + j * w / 11;
        z = x + (j + 1) * w / 11;
        a = a > xa ? a : xa;
        z = z < xz ? z : xz;
        if (hi > lo && z > a)
            cv_rect(a, yb - hi, z - a, hi - lo, ink);
    }
}
/* where word w plays in the loop of N 16ths: from its first 16th to the one after its last (brk.c tk_now's rule: one changes, so does the other); how: 0 in
 * hand, 1 waiting, 2 heard; s the 16th now, -1 stopped */
static void ts_place(uint32_t w, uint32_t how, int32_t s, int32_t N, int32_t *pa, int32_t *pz)
{
    uint32_t q, g = w >> 14 & 31u;
    int32_t l = (int32_t)brk_trick_len(w, &q), t = s + 1 < N ? s + 1 : 0, a, z, end = g >= BRK_TK_BAREND;
    if (how == 2u)
        a = s - (int32_t)q;
    else if (end) {
        int32_t b = g == BRK_TK_LOOPEND ? N : 16;
        z = t / b * b + b;
        if (z - t < l && z - t < 2)      /* (too late for this one) */
            z = z % N + b, t = 0;
        *pa = z - l > t ? z - l : t;     /* (pressed inside its place: what is left of it) */
        *pz = z;
        return;
    } else
        a = (t + (int32_t)g - 1) / (int32_t)g * (int32_t)g % N;
    *pa = a;
    *pz = (w & 255u) >= BRK_TK_REV && !end && !(w >> 8 & 63u) ? (a & ~15) + 16 : a + l;   /* (REVERSE to DUB: to the bar's end) */
}
/* THE STRIP, in the wave's 44 rows, one scale whatever is heard: the break's loop, the white line where it is. At rest the break and, where START is an
 * end, two rules over the place of the key in hand; a knob turned, that place in white with its sign. It comes: from the line to its place in the skin's
 * amber, a block a beat, its place solid; heard, that same block lit, dark behind the line; the whole strip if it goes on.
 * Under DOUBLE (28 Dec 2026) the whole strip, amber then lit, and no rules at rest */
#ifdef PLAT_HOST
static void ts_watch(void)               /* (each pass, whatever the page) does the one waiting begin, the one heard end, on the 16th ts_place says, never past the
                                          * loop's end? Probes tkseen, those seen to come, tkmiss, those elsewhere */
{
    static uint32_t w0, n0, sent, p0;
    static int32_t a0 = -1, z0 = -1, s0 = -1;
    brk_status_t st;
    int32_t N = (int32_t)pat_len(), a, z;
    uint32_t n, w = brk_trick_on(&n);
    brk_status(&st);
    if (!st.playing || st.step < 0 || st.step >= N || !st.pat_pos || st.pat_pos < p0 || ts_dbl() || (st.step != s0 && st.step != (s0 + 1) % N))
        n0 = 0u, z0 = -1;                /* (stopped, begun again, the pattern changed; DOUBLE: nothing said) */
    if (w && w != w0) {
        sent = ts_n;
        if (n0 && !((n0 ^ w) >> 20)) {
            ts_seen++;
            if (a0 % N != st.step)
                ts_miss++, printf("TRICKS: %08x begins on the 16th %d of %d, said %d\n", (unsigned)w, (int)st.step, (int)N, (int)(a0 % N));
        }
    }
    if (w0 && !w && z0 >= 0 && z0 % N != st.step)
        ts_miss++, printf("TRICKS: %08x over on the 16th %d of %d, said %d\n", (unsigned)w0, (int)st.step, (int)N, (int)(z0 % N));
    a0 = z0 = -1;
    if (n && !ts_dbl()) {
        ts_place(n, 1u, st.step, N, &a0, &z);
        ts_miss += a0 < 0 || a0 >= N || z <= a0 || (z > N && (n >> 14 & 31u) >= BRK_TK_BAREND);
    }
    if (w && !n && !ts_dbl() && (w >> 19 & 1u || ((w >> 14 & 31u) >= BRK_TK_BAREND && sent == ts_n && ts_sent >= 0)))   /* (over by itself, no hand on it since) */
        ts_place(w, 2u, st.step, N, &a, &z0);
    w0 = w;
    n0 = ts_dbl() ? 0u : n;
    s0 = st.step;
    p0 = st.pat_pos;
}
#endif
static void ts_strip(const brk_status_t *st, int32_t hand)   /* (hand: the key in hand; 16 ALL KEYS) */
{
    int32_t N = (int32_t)pat_len(), s = !st->playing ? -1 : st->step < N ? st->step : N - 1, a = 0, z = 0, x, k,   /* (a shorter break just come: its step not yet) */
            ph = s < 0 ? 0 : (int32_t)(st->phase * 240.0f), now = ((s < 0 ? 0 : s) * 240 + ph) / N;
    uint32_t nw, w = brk_trick_on(&nw), how = w ? 2u : nw ? 1u : 0u, e;
    int hot = !how && hand != 16 && ts_hot;   /* (a knob or ALGORITHM just turned) */
    w = w ? w : nw ? nw : hand == 16 ? 0u : ts_word((uint32_t)hand);
    e = w & 255u;
    if (w)
        ts_place(w, how, s, N, &a, &z);
    if (how == 2u && !(w >> 19 & 1u || (w >> 14 & 31u) >= BRK_TK_BAREND))
        a = 0, z = N, how = 3u;          /* (HELD, LATCH on the grid: it goes on, the whole strip) */
    if (ts_dbl())
        a = 0, z = how || hot ? N : 0, how += how == 2u;
    a = a * 240 / N;
    z = (z < N ? z : N) * 240 / N;
    cv_begin(240, 44, C_BLACK);
    if (how == 1u)                       /* COMING: the beats left before it, one block each, eaten by the line */
        for (k = 0; k < N / 4; k++) {
            int32_t x0 = k * 960 / N, x1 = (k + 1) * 960 / N - 4;
            for (x = x0; x < x1; x++)
                if (a > now ? x >= now && x < a : x >= now || x < a) {
                    cv_rect(x, 0, (a > now && a < x1 ? a : x1) - x, 44, (uint16_t)(C_AMB >> 1 & 0x7BEFu));   /* (half as bright) */
                    break;
                }
        }
    for (k = 1; k < N / 4 && !how; k++)
        cv_rect(k * 960 / N, 5, 1, 34, k % 4 ? C_LINE : C_DIM);
    for (x = 0; x < 240; x++) {
        const uint8_t *v = wave_b[x];
        if (how == 1u && (a > now ? x >= now && x < a : x >= now || x < a))
            cv_rect(x, 22 - v[0] * 3 / 4, 1, v[0] * 3 / 2 + 1, C_AMB);
        else
            wave_col(x, 22, v[0], v[1], v[2], v[3], how ? 70u : hot ? 100u : 185u, SS_WS[strip_style()], 0);
    }
    if (how || hot) {                    /* (in its place: solid, its sign in it) */
        cv_rect(a - 1, 0, z - a + 1, 44, C_BLACK);
        cv_rect(a, 0, z - a, 44, how > 1u ? C_HI : how ? C_AMB : C_WHITE);
        k = how == 2u && now > a ? (now < z ? now : z) : a;   /* (what is behind the line: dark) */
        cv_rect(a, 0, k - a, 44, C_LINE);
        if (z - a >= 22) {
            ts_sign(e, a + 3, z - a - 5, 39, 34, a, k, C_DIM);
            ts_sign(e, a + 3, z - a - 5, 39, 34, k, z, C_BLACK);
        }
    } else if (w && (w >> 14 & 31u) >= BRK_TK_BAREND) {   /* (at rest: where the key in hand would play) */
        cv_rect(a, 0, z - a, 3, C_WHITE);
        cv_rect(a, 41, z - a, 3, C_WHITE);
    }
    if (s >= 0) {                        /* (stopped: none, PLAY begins from the 1) */
        cv_rect(now - 2, 0, 5, 44, C_BLACK);
        cv_rect(now - 1, 0, 3, 44, C_WHITE);
    }
    if (!how)
        chain_bands();
    cv_blit(0, 44);
}
static uint16_t ts_fam(uint32_t e)       /* a colour a family, BRK SEQ's: hits, pitch, cuts, the break turned */
{
    return e <= BRK_TK_LOOP ? DR_COL[1] : e <= BRK_TK_STOP ? DR_COL[2] : e <= BRK_TK_78 ? DR_COL[0] : RGB(120, 220, 110);
}
/* the picture: the sixteen white keys, eight by two, 2 4 .. 16 on a lighter ground, as their lights (FLEXOR, 26 Dec 2026): a sign in its family's colour, the
 * three letters a TRK black key has, under them a mark at the right if it ends with the break, one in the middle too with the bar; H, L: HELD, LATCH. Coming,
 * its ground the skin's amber, heard its lit one, the others as they were; in hand (ALL KEYS: the sixteen) white round it */
static void ts_draw(const brk_status_t *st, uint32_t now)
{
    uint32_t nw, hw = brk_trick_on(&nw), band, i;
    int32_t h = ts_who(hw), n = ts_who(nw);
    (void)st, (void)now;
    for (band = 0; band < 2u; band++) {
        cv_begin(240, 52, C_BLACK);
        for (i = band * 8u; i < band * 8u + 8u; i++) {
            int32_t x = 1 + (int32_t)(i & 7u) * 30;
            uint32_t c = ts_cfg(i), g = ts_start(c);
            int lit = h == (int32_t)i, on = lit || n == (int32_t)i, sel = ts_last == (int8_t)i || ts_last > 15;
            uint32_t e = lit ? hw & 255u : c & 31u;   /* (heard: what it is, a knob turned since or not) */
            uint16_t gr = lit ? C_HI : on ? C_AMB : i & 1u ? C_LINE : C_BLACK, ink = on ? C_BLACK : ts_fam(e),
                     wh = on ? C_BLACK : C_WHITE;
            if (sel || gr)
                cv_rect(x, 0, 28, 50, sel ? C_WHITE : gr);
            if (sel)
                cv_rect(x + 2, 2, 24, 46, gr);
            ts_sign(e, x + 3, 22, 27, 24, 0, 240, ink);
            text_in(x + 1, 27, 26, 13, TK_LAB[e - 1u], wh, 1, 0);
            if (g > 3u)                  /* (it ends with the break: a mark at the right; with the bar: one in the middle too) */
                cv_rect(x + 20, 41, 5, 4, wh);
            if (g == 4u)
                cv_rect(x + 11, 41, 5, 4, wh);
            if (ts_plays(c) != 1u)
                text_in(x + 3, 38, 8, 10, ts_plays(c) ? "L" : "H", wh, 0, 0);
        }
        cv_blit(0, 88u + band * 52u);
    }
}
static const page_t TS_DOOR = {.say = TS_SAY, .name = ts_name, .value = ts_value, .turn = ts_turn, .algo = ts_algo, .white = ts_white, .lit = ts_lit,
    .draw = ts_draw};
#ifdef PLAT_HOST
static int ts_probe(const char *name, int *v)   /* (host.c PROBE[]) tkon, tknext: the key heard, the one waiting, 1..16, 0 none, 17..27 a black key's, 33..48 MY KEYS'; tkfx its effect (BRK_TK_*);
                                          * tkseen: how many were seen to come on the strip, tkmiss: begun or over elsewhere than it says; tkmsg: a message is up in the header;
                                          * tkhlf, tkrev, tkfrz: HALF SPEED's and REVERSE's speeds, FREEZE's PIECE as the pads have them, per cent, 0..3 */
{
    int32_t n, h = ts_on(&n);
    brk_padset_t p = set.pads;
    ts_pads(&p);
    if (!strcmp(name, "tkon"))
        *v = h + 1;
    else if (!strcmp(name, "tkhlf") || !strcmp(name, "tkrev"))
        *v = (int)((name[2] == 'h' ? p.half_speed : p.rev_speed) * 100.0f + 0.5f);
    else if (!strcmp(name, "tkfrz"))
        *v = p.frz_len;
    else if (!strcmp(name, "tknext"))
        *v = n + 1;
    else if (!strcmp(name, "tkfx"))
        *v = h < 0 ? 0 : (int)(ts_cfg((uint32_t)h) & 31u);
    else if (!strcmp(name, "tkseen"))
        *v = (int)ts_seen;
    else if (!strcmp(name, "tkmiss"))
        *v = (int)ts_miss;
    else if (!strcmp(name, "tkmsg"))
        *v = ui.msg_until && (int32_t)(ui.msg_until - plat_ms()) > 0;
    else
        return 0;
    return 1;
}
#endif
