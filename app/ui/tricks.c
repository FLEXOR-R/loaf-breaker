/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER CUSTOM: HOME's TRICKS (26 Dec 2026, FLEXOR: "une page avec le même principe [que ROLLS], mais avec ... tout ce qui est pitch dive, gate
 * chop ... les avoir sur un menu où je peux les jouer avec les touches blanches ... choisir que sur telle touche j'ai un fill et sur telle touche je
 * peux mettre un tape stop, sur l'autre un drill burst ... et les régler individuellement"): each white key a little effect on the break (dsp brk.h
 * BRK_TRICK), the kick playing on. The key in hand, the one pressed last, has the four knobs, held or not: K1 EFFECT, K2 its own setting, K3 START,
 * K4 PLAYS. (The same day, FLEXOR: "le paramètre par défaut c'est [ONCE dans PLAYS] ... une des options pour que ... ça se déclenche à la fin du
 * break": ONCE to start, START's BAR END and BREAK END, the FILL's LANDS.) One is heard at a time: the key pressed last, then the highest still held, then the latched one. (Part of app.c's unity: included by
 * main.c; LB_TRICKS, the CUSTOMs' alone) */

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
static int8_t ts_last, ts_sent = -1, ts_lat = -1, ts_set = -1;   /* the key in hand; the one the engine was given, the latched one, the one whose own
                                          * setting the pads have (-1 none) */
static uint8_t ts_n;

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
static uint8_t *tkk_b(void) { return (uint8_t *)&kx2 + offsetof(kx2_t, rsv4); }
static uint32_t tkk_cfg(uint32_t j)
{
    const uint8_t *b = tkk_b(), *p = b + j * 11u / 8u;
    uint32_t x = (p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16) >> (j * 11u & 7u) & 2047u, e = x / 90u + 1u, v = x / 18u % 5u, s = x / 3u % 6u, k = ts_kind(e);
    if (b[15] >> 1 != TK_TAG || e >= BRK_TK_N || (k < 5u && v > TS_MAX[k]))
        return ts_first(TS_BK + j);
    return e | v << 5 | (s & 3u) << 8 | x % 3u << 10 | s >> 2 << 12;
}
static void tkk_put(uint32_t j, uint32_t c)
{
    uint32_t a[11], i, t;
    uint8_t *b = tkk_b();
    for (i = 0; i < 11u; i++) {
        t = i == j ? c : tkk_cfg(i);
        a[i] = (((t & 31u) - 1u) * 5u + (t >> 5 & 7u) % 5u) * 18u + ts_start(t) * 3u + ts_plays(t);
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
static void ts_pads(brk_padset_t *p)     /* (the black keys' settings as the engine has them: the trick's own over them while it is there) */
{
    static const float RS[5] = {0.5f, 0.75f, 1.0f, 1.5f, 2.0f}, HS[5] = {0.25f, 0.33f, 0.5f, 0.67f, 0.75f}, RP[5] = {0.0f, 3.0f, 5.0f, 7.0f, 12.0f};
    uint32_t c = ts_set < 0 ? 0u : ts_cfg((uint32_t)ts_set), v = (c >> 5 & 7u) % 5u;
    if ((c & 31u) == BRK_TK_REV)
        p->rev_speed = RS[v];
    else if ((c & 31u) == BRK_TK_FRZ)
        p->frz_len = (uint8_t)v;
    else if ((c & 31u) == BRK_TK_HALF)
        p->half_speed = HS[v];
    else if ((c & 31u) == BRK_TK_RND)
        p->rnd_pitch = RP[v], p->rnd_amount = 1.0f;
}
static void ts_padset(void)
{
    brk_padset_t p = set.pads;
    ts_pads(&p);
    brk_padset(&p);
}
#ifndef TS_LOOK
#define TS_LOOK 2                        /* (LAB: 0 the tiles as they were, 1 their names with a colour a family, 2 KICKS' eight by two: a sign, four letters) */
#endif
#ifndef TS_LAB
#define TS_LAB 1                         /* (LAB: a second press: now; LATCH off while it waits: nothing; a ONCE over a held or a latched one plays) */
#endif
#ifndef TS_STRIP
#define TS_STRIP 1                       /* (LAB: the two bars, the trick in its place) */
#endif
#ifndef TS_ALL
#define TS_ALL 1                         /* (LAB: ALGORITHM past key 16, ALL: START and PLAYS of the sixteen, turned together, each from where it is) */
#endif
static uint8_t ts_now;                   /* (the key pressed again while it waited: on the next 1/16) */
static uint32_t ts_word(uint32_t i)      /* key i's word, as the engine wants it, without its number */
{
    static const uint8_t L[5] = {0u, 2u, 4u, 8u, 16u}, G[6] = {1u, 2u, 4u, 16u, BRK_TK_BAREND, BRK_TK_LOOPEND};
    uint32_t c = ts_cfg(i), e = c & 31u;
    return BRK_TRICK(e, e < BRK_TK_REV ? L[(c >> 5 & 7u) % 5u] : 0u, G[ts_start(c) % 6u], ts_plays(c) == 1u, 0u);
}
static void ts_send(int32_t i)           /* key i to the engine; -1: let go; -2: let go, and nothing waits any more */
{
    uint32_t w = i < 0 ? 0u : ts_word((uint32_t)i);
    ts_sent = (int8_t)(i < 0 ? -1 : i);
    if (i >= 0) {
        ts_set = (int8_t)i;
        ts_padset();
        if (ts_now)
            w = (w & ~(31u << 14)) | 1u << 14 | ((w & 255u) >= BRK_TK_REV ? 4u << 8 : 0u);
        w |= ((uint32_t)i & 15u) << 20 | (uint32_t)i >> 4 << 31;   /* (its key: bits 20-23, and 31 past the sixteen) */
    }
    if (i != -1)
        ts_n++, w |= (ts_n & 127u) << 24 | (ts_n & 127u ? 0u : 1u << 24);   /* (never the same word twice, never 0) */
    ts_now = 0u;
    brk_trick(w);
}
static int32_t ts_who(uint32_t w) { return w ? (int32_t)((w >> 20 & 15u) | w >> 31 << 4) : -1; }
static int32_t ts_on(int32_t *next)      /* the key heard, the one waiting; -1 none */
{
    uint32_t n, w = brk_trick_on(&n);
    *next = ts_who(n);
    return ts_who(w);
}
static void ts_poll(uint32_t keys)       /* (each pass, after the white keys) */
{
    static int8_t was[2] = {-1, -1};
    int32_t a = ts_sent, h, n;
    uint32_t i;
    for (i = 0; i < 16u; i++)
        if (!(keys >> WK[i] & 1u))
            ts_dn &= ~(1u << i);
#if LB_TRK
    for (i = 0; i < 11u; i++)
        if (!(keys >> BK[i] & 1u))
            ts_dn &= ~((1u << TS_BK) << i);
#endif
    if (!playing_now())
        ts_lat = -1;                     /* (STOP: the latched one too) */
    if (a >= 0 && !(ts_dn >> a & 1u) && a != ts_lat && !(TS_LAB && ts_plays(ts_cfg((uint32_t)a)) == 1u && playing_now() && (ts_on(&n) == a || n == a))) {
        for (a = LB_TRK ? 26 : 15; a >= 0 && !(ts_dn >> a & 1u && ts_plays(ts_cfg((uint32_t)a)) != 2u); a--)
            ;
        ts_send(a >= 0 ? a : ts_lat);
    }
#if TS_STRIP
    {                                    /* (the strip: its line moves, about 30 times a second) */
        static uint32_t t;
        if (pg_row() == R_TS && playing_now() && plat_ms() - t >= 33u) {
            t = plat_ms();
            ui.redraw |= RG_WAVE;
        }
    }
#endif
    h = ts_on(&n);
    if (h != was[0] || n != was[1]) {
        was[0] = (int8_t)h;
        was[1] = (int8_t)n;
        ui.redraw |= LB_TRK ? RG_BLOCKS | RG_FOOT : RG_BLOCKS;
    }
    h = ts_sent >= 0 ? ts_sent : n >= 0 ? n : h;
    if (h != ts_set) {                   /* (over: the black keys have their own settings again) */
        ts_set = (int8_t)h;
        ts_padset();
    }
}

/* its door */
static const char *ts_kname(uint32_t i, uint32_t k)   /* key i's four, the page's or a TRK black key's: their names, their values, their turns */
{
    uint32_t q = ts_kind(ts_cfg(i) & 31u);
    return !k ? "EFFECT" : k == 1u ? (q < 5u ? TS_SET[q] : 0) : k == 2u ? "START" : "PLAYS";
}
static const char *ts_name(uint32_t p, uint32_t k) { (void)p; return TS_ALL && ts_last > 15 && k < 2u ? 0 : ts_kname((uint32_t)ts_last, k); }
static void ts_kvalue(uint32_t i, uint32_t k, char *t)
{
    uint32_t c = ts_cfg(i), q = ts_kind(c & 31u);
    text_cat(t, !k ? TS_NAME[c & 31u] : k == 1u ? (q < 5u ? TS_VAL[q][(c >> 5 & 7u) % 5u] : "") : k == 2u ? TS_START[ts_start(c) % 6u] : TS_PLAYS[ts_plays(c) % 3u]);
}
static void ts_value(uint32_t p, uint32_t k, char *t)
{
    uint32_t i = ts_last > 15 ? 0u : (uint32_t)ts_last, j, c = ts_cfg(i);
    (void)p;
    for (j = 0; TS_ALL && ts_last > 15 && j < 16u; j++)
        if (k == 2u ? ts_start(ts_cfg(j)) != ts_start(c) : ts_plays(ts_cfg(j)) != ts_plays(c)) {
            text_cat(t, "MIXED");
            return;
        }
    ts_kvalue(i, k, t);
}
static void ts_said(uint32_t i)          /* (the header: KEY 8 TAPE STOP) */
{
    char t[8] = "KEY ";
    int_text((int32_t)(i < TS_BK ? i : i - TS_BK) + 1, t + 4);
    app_say(t, TS_NAME[ts_cfg(i) & 31u]);
}
static void ts_kturn(uint32_t i, uint32_t k, int32_t d)
{
    static const char *const ST[6] = {"ON THE NEXT 1/16", "ON THE NEXT 1/8", "ON THE NEXT BEAT", "ON THE NEXT BAR",
        "IT ENDS WITH THE BAR", "IT ENDS WITH THE BREAK"};
    static const char *const PL[3] = {"WHILE THE KEY IS HELD", "ONE PRESS, ONE TIME", "A PRESS ON, A PRESS OFF"};
    uint32_t c = ts_cfg(i), was = c, q = ts_kind(c & 31u);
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
        if (ts_sent == (int8_t)i)        /* (it is playing: as it is now, from its next START) */
            ts_send((int32_t)i);
    }
    if (!k)
        ts_said(i);
    else if (k > 1u)
        app_say(k == 2u ? "START" : "PLAYS", k == 2u ? ST[ts_start(c) % 6u] : PL[ts_plays(c) % 3u]);
    ui.redraw |= RG_BLOCKS | RG_FOOT | (TS_STRIP ? RG_WAVE : 0);
}
static void ts_turn(uint32_t p, uint32_t k, int32_t d)
{
    uint32_t i;
    char t[16] = "";
    if (!TS_ALL || ts_last < 16) {
        ts_kturn((uint32_t)ts_last, k, d);
        return;
    }
    if (k < 2u)
        return;
    for (i = 0; i < 16u; i++)
        ts_kturn(i, k, d);
    ts_value(p, k, t);
    app_say("ALL KEYS", t);
}
static int ts_algo(int32_t d)            /* (the key in hand, nothing played, as ARP's EFFECTS) */
{
    ts_last = (int8_t)(((uint32_t)ts_last + (d > 0 ? 1u : 15u + TS_ALL)) % (16u + TS_ALL));
    if (TS_ALL && ts_last > 15)
        app_say("ALL KEYS", "TOGETHER");
    else
        ts_said((uint32_t)ts_last);
    ui.redraw |= RG_BLOCKS | RG_FOOT | (TS_STRIP ? RG_WAVE : 0);
    return 1;
}
static void ts_press(uint32_t i)         /* key i pressed, the page's or a TRK black key */
{
    uint32_t c = ts_cfg(i), at = ts_start(c);
    int32_t n;
    (void)ts_on(&n);
    if (ts_plays(c) == 2u && playing_now()) {   /* (LATCH) */
        int off = ts_lat == (int8_t)i;
        ts_lat = (int8_t)(off ? -1 : (int8_t)i);
        if (!off)
            ts_send((int32_t)i);         /* (off: ts_poll lets it go, or goes on with a key held) */
        else if (TS_LAB && n == (int32_t)i)
            ts_send(-2);                 /* (it waited: not any more) */
        app_say(TS_NAME[c & 31u], off ? "OFF" : "LATCHED");
    } else {
        int again = TS_LAB && n == (int32_t)i && at > 3u && playing_now();   /* (pressed again while it waits: now, as DROP's second press: sooner) */
        ts_now = (uint8_t)again;
        ts_dn |= 1u << i;
        ts_send((int32_t)i);
        app_say(TS_NAME[c & 31u], !playing_now() ? "PRESS PLAY" : again ? "NOW" : TS_LAB && at > 3u ? TS_START[at % 6u] : "");
    }
    ui.redraw |= RG_BLOCKS | RG_FOOT | (TS_STRIP ? RG_WAVE : 0);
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
static uint32_t tkk_fx(uint32_t j) { return ts_cfg(TS_BK + j % 11u) & 31u; }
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
    if (ts_lat >= (int8_t)TS_BK)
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
    uint32_t m = 0x5555FFFFu, dark = plat_ms() / (TS_LAB ? 62u : 125u) & 1u;
    kk_ref = 0xAAAAu;
    if (TS_LAB && h < 0)
        dark = st->bar16 >= 0 ? (uint32_t)st->bar16 >> 1 & 1u : 0u;   /* (it waits: on the beat; heard: fast) */
    h = h >= 0 ? h : n;
    if (h >= 0 && h < 16) {
        kk_act = (int8_t)h;
        m = (m & ~((1u << 16) << h)) | 1u << h | (dark ? 0u : (1u << 16) << h);
    }
    return m;
}
#if TS_STRIP
/* THE STRIP (LAB, 27 Dec 2026): the break's two bars as they will sound: the trick heard, waiting or in hand drawn where it plays, on the break's own
 * wave; the white line where the loop is now, steady whatever BRK SEQ and CHAOS play */
typedef struct { int16_t a, z; uint8_t e, how; } ts_pl_t;   /* its first 16th, the one after its last (the same: no place of its own); its effect; 0 in hand, 1 waiting, 2 heard */
static ts_pl_t ts_place(uint32_t w, uint32_t how, int32_t s, int32_t N)
{
    ts_pl_t p = {0, 0, (uint8_t)(w & 255u), (uint8_t)how};
    uint32_t q, g = w >> 14 & 31u;
    int32_t l = (int32_t)brk_trick_len(w, &q), t = s + 1 < N ? s + 1 : 0, a = t, z;
    int end = g >= BRK_TK_BAREND, tail = p.e >= BRK_TK_REV && !end && !(w >> 8 & 63u);
    if (how == 2u) {
        a = s - (int32_t)q > 0 ? s - (int32_t)q : 0;
        z = !(w >> 19 & 1u) && !end ? s + 1 : tail ? (a & ~15) + 16 : a + l;   /* (HELD, LATCH: as far as it has gone) */
    } else if (end) {
        int32_t b = g == BRK_TK_LOOPEND ? N : 16;
        z = t / b * b + b;
        if (z - t < l && z - t < 2)      /* (too late for this one: brk.c tk_now) */
            z = z % N + b, t = 0;
        a = z - l > t ? z - l : t;       /* (pressed inside its place: what is left of it) */
    } else if (how || g == 16u) {
        a = (s / (int32_t)g + 1) * (int32_t)g % N;
        z = tail ? (a & ~15) + 16 : a + l;
    } else
        return p;                        /* (it begins under the finger) */
    p.a = (int16_t)a;
    p.z = (int16_t)(z < N ? z : N);
    return p;
}
static int32_t ts_col(uint32_t e, int32_t u, int32_t L, int32_t from, int32_t here, uint32_t *g, int32_t *y)
{                                        /* px u of the L of trick e (15 a 16th): the break's column (from: what it repeats; here: where it is), how tall of 256, its pitch's row 1..43, 0 none */
    int32_t v = 15, k = u / 30, m = L / 30 > 1 ? L / 30 - 1 : 1, c = here - u;   /* (v: the length it begins again at, c: from where) */
    switch (e) {
    case BRK_TK_SRUSH: case BRK_TK_KRUSH: v = u < L / 2 ? L / 4 : u < L * 3 / 4 ? L / 8 : L / 12, c = from; break;
    case BRK_TK_FRZ: v = 6; break;
    case BRK_TK_LOOP: v = 30; break;
    case BRK_TK_RISE: v = 30, *y = 37 - k * 32 / m; break;
    case BRK_TK_DIVE: v = 30, *y = 5 + k * 32 / m; break;
    case BRK_TK_OCT: *y = u / 15 & 1 ? 10 : 33; break;
    case BRK_TK_STOP: *y = 5 + u * u / L * 32 / L; return here - u * u / (2 * L);
    case BRK_TK_CHOP: *g = u % 15 < 8 ? 256u : 0u; return here;
    case BRK_TK_STABS: *g = u % 30 < 14 ? 256u : 0u, v = 30, c = from; break;
    case BRK_TK_RSNR: *g = (uint32_t)(u * u / L * 256 / L); return from + (L - u) / 2;
    case BRK_TK_SHUF: case BRK_TK_RND: c = (int32_t)(fx_hash((uint32_t)(u / 15) + 7u) & 31u) * 15; break;
    case BRK_TK_REV: return here - 2 * u;
    case BRK_TK_HALF: return here - u / 2;
    case BRK_TK_DUB: *g = 256u >> u / 45 % 4, v = 45; break;
    case BRK_TK_78: return u;            /* (the break from its 1) */
    default: break;
    }
    v = v > 4 ? v : 4;
    if (u % v < 2)
        *g = 0u;                         /* (where it begins again: a cut) */
    return c + u % v;
}
static void ts_strip(const brk_status_t *st)
{
    const brk_break_t *b = brk_get_break();
    int32_t n, h = ts_on(&n), x, k, N = (int32_t)pat_len(), s = st->step < 0 ? 0 : st->step, from[2] = {0, 0},
            now = (int32_t)(((float)s + (st->step < 0 ? 0.0f : st->phase)) * 240.0f / (float)N);
    uint32_t w[2], ss = SS_WS[strip_style()];
    ts_pl_t p[2];
    w[0] = brk_trick_on(&w[1]);
    if (!w[0] && !w[1])
        w[1] = ts_last > 15 ? 0u : ts_word((uint32_t)ts_last);
    cv_begin(240, 44, C_BLACK);
    for (k = 0; k < 2; k++) {
        uint16_t c;
        p[k] = ts_place(w[k], !w[k] ? 0u : k ? n >= 0 : 2u, s, N);
        if (!w[k])
            p[k].z = p[k].a;
        if (p[k].z <= p[k].a)
            continue;
        {                                /* (what it repeats: the snare's, the kick's, or where it begins) */
            uint32_t e = p[k].e, r = e == BRK_TK_SRUSH || e == BRK_TK_STABS || e == BRK_TK_RSNR ? 1u << BRK_ROLE_SNARE : e == BRK_TK_KRUSH ? 1u << BRK_ROLE_KICK : 0u;
            from[k] = p[k].a * (int32_t)WVF_N / N;
            for (x = 0; r && b && x < (int32_t)b->nslices; x++)
                if (b->roles[x] & r) {
                    from[k] = fx_scol(x);
                    break;
                }
        }
        c = p[k].how == 2u ? C_HI : p[k].how ? st->bar16 >= 0 && st->bar16 & 2 ? C_DIM : C_AMB : C_DIM;
        cv_rect(p[k].a * 240 / N, 0, (p[k].z - p[k].a) * 240 / N, 44, c);
        cv_rect(p[k].a * 240 / N, 3, (p[k].z - p[k].a) * 240 / N, 38, p[k].how ? C_LINE : C_BLACK);
    }
    for (k = 1; k < N / 4; k++)
        cv_rect(k * 960 / N, 5, 1, 34, k % 4 ? C_LINE : C_DIM);
    if (b && b->len)
        for (x = 0; x < 240; x++) {
            int32_t c = x * (int32_t)WVF_N / 240, y = 0;
            uint32_t g = 0u, br = 255u;
            const uint8_t *v;
            for (k = 1; k >= 0; k--)
                if (p[k].z > p[k].a && x >= p[k].a * 240 / N && x < p[k].z * 240 / N) {
                    g = 256u;
                    c = ts_col(p[k].e, (x * N - p[k].a * 240) / 16, (p[k].z - p[k].a) * 15, from[k], c, &g, &y);
                    if (p[k].how == 2u && x < now)
                        g = g * 3u / 5u;   /* (behind the line: played) */
                    br = p[k].how ? 255u : 230u;
                    if (!g)
                        g = 1u;
                }
            v = wave_f[(uint32_t)(c + (int32_t)WVF_N * 4) % WVF_N];
            if (g)
                wave_col(x, 22, (int32_t)((uint32_t)v[3] * 17u * g / (255u * 256u)), v[0], v[1], v[2], br, ss, 0);
            else
                wave_col(x, 22, wave_b[x][0] * 3 / 4, wave_b[x][1], wave_b[x][2], wave_b[x][3], (p[0].how && p[0].z > p[0].a) || (p[1].how && p[1].z > p[1].a) ? 100u : 170u, ss, 0);
            if (y)
                cv_rect(x, y - 1, 1, 4, C_BLACK), cv_rect(x, y, 1, 2, br > 240u ? C_WHITE : C_GRAY);
        }
    if (st->step >= 0)
        cv_rect(now < 1 ? 0 : now - 1, 0, 2, 44, C_WHITE);
    for (k = 0; k < 2; k++)
        if (p[k].how && (p[k].z - p[k].a) * 240 / N >= 26) {   /* (what comes, in the four letters of the keys: over the line) */
            const char *t = TK_LAB[p[k].e - 1u];
            int32_t tw = text_w(&FONT_T, t) + 4;
            cv_rect(p[k].a * 240 / N, 0, tw, 11, p[k].how == 2u ? C_HI : C_AMB);
            text_in(p[k].a * 240 / N, 0, tw, 11, t, C_BLACK, 0, 0);
        }
    cv_blit(0, 44);
}
#endif
#if TS_LOOK
static uint16_t ts_fam(uint32_t e)       /* a colour a family, BRK SEQ's: hits, pitch, cuts, the break turned */
{
    return e <= BRK_TK_LOOP ? DR_COL[1] : e <= BRK_TK_STOP ? DR_COL[2] : e <= BRK_TK_78 ? DR_COL[0] : RGB(120, 220, 110);
}
#endif
#if TS_LOOK == 2
/* a trick's sign: eleven bars of 2 px, each its bottom (low four bits) and its top (high four), of ten */
static const uint8_t TS_SIGN[BRK_TK_N - 1u][11] = {
    {0xA0, 0, 0, 0, 0xA0, 0, 0, 0xA0, 0, 0xA0, 0xA0},                          /* SNARE RUSH: closer and closer */
    {0x70, 0x70, 0, 0, 0x70, 0x70, 0, 0x70, 0, 0x70, 0x70},                    /* KICK RUSH */
    {0xA0, 0, 0x50, 0, 0xA0, 0, 0x50, 0, 0xA0, 0, 0x50},                       /* DRILL BURST */
    {0xA0, 0x60, 0x30, 0, 0xA0, 0x60, 0x30, 0, 0xA0, 0x60, 0x30},              /* SLICE LOOP: the same, three times */
    {0x20, 0x20, 0x20, 0x53, 0x53, 0x53, 0x75, 0x75, 0xA8, 0xA8, 0xA8},        /* PITCH RISE: steps up */
    {0xA8, 0xA8, 0xA8, 0x75, 0x75, 0x53, 0x53, 0x53, 0x20, 0x20, 0x20},        /* PITCH DIVE: steps down */
    {0x41, 0x41, 0, 0x96, 0x96, 0, 0x41, 0x41, 0, 0x96, 0x96},                 /* OCTAVES: low, high */
    {0xA0, 0xA0, 0x90, 0x80, 0x60, 0x50, 0x40, 0x30, 0x20, 0x10, 0x10},        /* TAPE STOP: down to nothing */
    {0xA0, 0xA0, 0, 0xA0, 0xA0, 0, 0xA0, 0xA0, 0, 0xA0, 0xA0},                 /* GATE CHOP: holes */
    {0xA0, 0x50, 0, 0, 0, 0, 0xA0, 0x50, 0, 0, 0},                             /* STABS: two hits, silence */
    {0x10, 0x10, 0x20, 0x30, 0x40, 0x50, 0x70, 0xA0, 0, 0, 0},                 /* REV SNARE: it swells, cut */
    {0xA0, 0x60, 0x80, 0x60, 0xA0, 0x60, 0x80, 0, 0, 0xA0, 0x60},              /* 7/8 BAR: the 1 too soon */
    {0x40, 0x40, 0, 0xA5, 0xA5, 0, 0x72, 0x72, 0, 0xA7, 0xA7},                 /* SHUFFLE: out of order */
    {0x64, 0x73, 0x82, 0x91, 0xA0, 0x64, 0x73, 0x82, 0x91, 0xA0, 0},           /* REVERSE: back */
    {0xA0, 0x73, 0x73, 0x73, 0x73, 0x73, 0x73, 0x73, 0x73, 0x73, 0x73},        /* FREEZE: held */
    {0xA0, 0xA0, 0x80, 0x80, 0x60, 0x60, 0, 0xA0, 0xA0, 0x80, 0x80},           /* HALF SPEED: twice as wide */
    {0x42, 0, 0x96, 0, 0x31, 0, 0xA8, 0, 0x64, 0, 0x20},                       /* RANDOM */
    {0xA0, 0xA0, 0, 0x70, 0x70, 0, 0x40, 0x40, 0, 0x20, 0x20},                 /* DUB: again, lower */
};
/* the picture, KICKS' eight by two: a sign in its family's colour, its four letters, its key; H or L when it is HELD or LATCH; comes: purple, on the beat;
 * heard: lit */
static void ts_draw(const brk_status_t *st, uint32_t now)
{
    int32_t n, h = ts_on(&n);
    uint32_t band, i, j;
    char t[4];
    (void)now;
    for (band = 0; band < 2u; band++) {
        cv_begin(240, 52, C_BLACK);
        for (i = band * 8u; i < band * 8u + 8u; i++) {
            int32_t x = 1 + (int32_t)(i & 7u) * 30;
            uint32_t c = ts_cfg(i), e = c & 31u;
            int lit = h == (int32_t)i, wait = n == (int32_t)i, sel = ts_last == (int8_t)i || ts_last > 15, on = lit || (wait && !(st->bar16 >= 0 && st->bar16 & 2)), lat = ts_lat == (int8_t)i;
            uint16_t gr = lit ? C_HI : on ? C_AMB : i & 1u ? C_LINE : C_BLOCK, ink = on ? C_BLACK : ts_fam(e);
            cv_rect(x, 0, 28, 50, lit ? C_HI : wait || lat ? C_AMB : sel ? C_WHITE : gr);
            cv_rect(x + 2, 2, 24, 46, gr);
            for (j = 0; j < 11u; j++) {
                uint32_t v = TS_SIGN[e - 1u][j], lo = v & 15u, hi = v >> 4;
                if (hi)
                    cv_rect(x + 3 + (int32_t)j * 2, 24 - (int32_t)hi * 2, 2, (int32_t)(hi - lo) * 2, ink);
            }
            text_in(x + 1, 25, 26, 11, TK_LAB[e - 1u], on ? C_BLACK : C_WHITE, 0, 0);
            t[0] = 0;
            int_text((int32_t)i + 1, t);
            text_in(x + 2, 37, 14, 11, t, on ? C_BLACK : C_GRAY, 0, 1);
            if (ts_plays(c) != 1u)
                text_in(x + 15, 37, 10, 11, ts_plays(c) ? "L" : "H", on ? C_BLACK : C_AMB, 0, 0);
        }
        cv_blit(0, 88u + band * 52u);
    }
}
#else
/* the picture: ARP's sixteen tiles: the effect, how it plays or its own setting when a hand changed it, its key, a lighter ground where the white key is lit (FLEXOR, 26 Dec 2026); heard lit, waiting or latched amber round it, in hand white */
static void ts_draw(const brk_status_t *st, uint32_t now)
{
    int32_t n, h = ts_on(&n);
    uint32_t band, i;
    char t[4];
    (void)st, (void)now;
    for (band = 0; band < 2u; band++) {
        cv_begin(240, 52, C_BLACK);
        for (i = band * 8u; i < band * 8u + 8u; i++) {
            int32_t x = 1 + (int32_t)(i % 4u) * 60, y = (int32_t)((i / 4u) & 1u) * 26;
            uint32_t c = ts_cfg(i), q = ts_kind(c & 31u);
            int lit = h == (int32_t)i, sel = ts_last == (int8_t)i || ts_last > 15, am = n == (int32_t)i || ts_lat == (int8_t)i;
#if TS_LOOK == 1
            int on = lit || (n == (int32_t)i && !(st->bar16 >= 0 && st->bar16 & 2));
            uint16_t gr = lit ? C_HI : on ? C_AMB : i & 1u ? C_LINE : C_BLOCK;
            cv_rect(x, y, 57, 24, lit ? C_HI : am ? C_AMB : sel ? C_WHITE : gr);
            cv_rect(x + 1, y + 1, 55, 22, gr);
            cv_rect(x + 2, y + 2, 3, 20, on ? C_BLACK : ts_fam(c & 31u));
            t[0] = 0;
            int_text((int32_t)i + 1, t);
            text_fit(&FONT_T, x + 5, y + 1, 51, 12, TS_NAME[c & 31u], on ? C_BLACK : C_WHITE, 1);
            text_in(x + 38, y + 13, 18, 8, t, on ? C_BLACK : C_GRAY, 0, 0);
            if (ts_plays(c) != 1u || (q < 5u && (c >> 5 & 7u) != TS_DEF[q]))
                text_in(x + 5, y + 13, 33, 8, ts_plays(c) != 1u ? TS_PLAYS[ts_plays(c) % 3u] : TS_VAL[q][(c >> 5 & 7u) % 5u], on ? C_BLACK : C_AMB, 0, 1);
            continue;
#endif
            cv_rect(x, y, 57, 24, lit ? C_HI : am ? C_AMB : sel ? C_WHITE : C_LINE);
            cv_rect(x + 1, y + 1, 55, 22, lit ? C_HI : i & 1u ? C_LINE : C_BLOCK);   /* (the lit white keys' a little lighter: ts_lit's) */
            t[0] = 0;
            int_text((int32_t)i + 1, t);
            text_in(x + 1, y + 1, 55, 12, TS_NAME[c & 31u], lit ? C_BLACK : sel ? C_WHITE : C_GRAY, 1, 1);
            text_in(x + 38, y + 13, 18, 8, t, lit ? C_BLACK : i & 1u ? C_GRAY : C_DIM, 0, 0);
            if (ts_plays(c) != 1u || (q < 5u && (c >> 5 & 7u) != TS_DEF[q]))   /* (as it comes: its name alone) */
                text_in(x + 1, y + 13, 36, 8, ts_plays(c) != 1u ? TS_PLAYS[ts_plays(c) % 3u] : TS_VAL[q][(c >> 5 & 7u) % 5u], lit ? C_BLACK : C_AMB, 0, 1);
        }
        cv_blit(0, 88u + band * 52u);
    }
}
#endif
static const page_t TS_DOOR = {.say = TS_SAY, .name = ts_name, .value = ts_value, .turn = ts_turn, .algo = ts_algo, .white = ts_white, .lit = ts_lit,
    .draw = ts_draw};
#ifdef PLAT_HOST
static int ts_probe(const char *name, int *v)   /* (host.c PROBE[]) tkon, tknext: the key heard, the one waiting, 1..16, 0 none, 17..27 a black key's; tkfx its effect (BRK_TK_*) */
{
    int32_t n, h = ts_on(&n);
    if (!strcmp(name, "tkon"))
        *v = h + 1;
    else if (!strcmp(name, "tknext"))
        *v = n + 1;
    else if (!strcmp(name, "tkfx"))
        *v = h < 0 ? 0 : (int)(ts_cfg((uint32_t)h) & 31u);
    else
        return 0;
    return 1;
}
#endif
