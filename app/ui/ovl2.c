/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: ARP's second sixteen, what the app keeps of them (26 Dec 2026, LB_FX2: the CUSTOM BLACK's alone; the list, dsp/ovl2.h; their tab, ui/ovl.c).
 * An effect's number is saved in a nibble wherever one is (an ARP key's, the one touched last, YOURS's put aside): O2_KEEP(place, e) gives the nibble
 * to write, O2_NUM(place, nibble) the effect it stands for. Without LB_FX2 all of it is what was there before, and nothing here makes any code.
 * (Part of app.c's unity: before ui/pads.c.) */
#if LB_FX2
/* SAVED in kx2.wk's row WK_SPLIT, sixteen words of 0.9.71's release that nobody has read since, and that every firmware's SAVE, the backup and the
 * VST keep whole. Word i: bits 0-5 effect 16 + i's AMOUNT / 2 + 1, 6-7 its TAKES, 8-9 its K3 as it was (below; bits 0-5 at 0: the three as the list starts them);
 * 10-14 an effect's number - 15, for place i: 0-10 the ARP keys', 11 the one touched last, 12-14 YOURS's put aside (ky_layout); 0: no number past 15.
 * Word 15's: EFFECTS 2's own LATCH, 0 off (27 Dec 2026: off to start, whatever EFFECTS' is: a SUB DROP, an ECHO OUT are held).
 * Bit 15 (WK_SET: a white key's settings, from an older save or from RESET, KEYS AND KNOBS: wk_fill): the whole word 0.
 * A number past 15 leaves its low four bits in the nibble: a firmware without them plays the first sixteen's on the same white key; and the number
 * here counts only while that nibble hasn't been changed there */
#define O2_LAST 11u
#define O2_YOURS 12u
#define O2_LATCH 15u
#define O2_ROW(id, name, lab, amt, takes, k3, made, place, ...) {amt, takes, k3, made, place},
static const struct { uint8_t amt, takes, k3, made, place; } O2[] = {OVL2_LIST(O2_ROW)};
#define O2_F4(n, w, ...) {#n, w, {__VA_ARGS__}},
static const struct { const char *n; uint8_t w, four[4]; } O2_FOUR[F4_N] = {{0}, OVL2_FOURS(O2_F4)};   /* (K3's lists) */
static const char *const O2_WORD[] = {OVL2_WORDS};
#define O2_PL(id, m) [(id) - 16u] = (uint16_t)(m),
static const uint16_t O2_PLACE[OVL_N - 16u] = {OVL2_PLACES(O2_PL)};
static int ov_there(uint32_t e) { return e < OVL_N && OVL_NAME[e]; }   /* (its line may be an empty place) */
static uint32_t o2_word(uint32_t i)
{
    uint32_t w = kx2.wk[WK_SPLIT][i & 15u];
    return w & WK_SET ? 0u : w;
}
/* K3 is saved twice: its place in kfxm.o2k (1 + it), and in the two bits the nearest of the four VERSION 27 knew, which is all an older firmware reads */
static uint32_t o2_get(uint32_t e, uint32_t f)   /* effect e's AMOUNT (f 0), TAKES (1), K3 (2: its place) */
{
    uint32_t w = o2_word(e), a = (w & 63u) - 1u, k = kfxm.o2k[e & 15u] - 1u;
    if (a > 50u)
        return f == 0u ? O2[e - 16u].amt : f == 1u ? O2[e - 16u].takes : O2_FOUR[O2[e - 16u].k3 >> 2].four[O2[e - 16u].k3 & 3u];
    if (f < 2u)
        return f ? w >> 6 & 3u : 2u * a;
    return k < 16u && O2_PLACE[e - 16u] >> k & 1u ? k : O2_FOUR[O2[e - 16u].k3 >> 2].four[w >> 8 & 3u];
}
static void o2_set(uint32_t e, uint32_t f, uint32_t v)
{
    uint32_t x[3] = {o2_get(e, 0u), o2_get(e, 1u), o2_get(e, 2u)}, i, n = 0u, d, far = 99u;
    x[f] = v;
    for (i = 0; i < 4u; i++) {
        d = O2_FOUR[O2[e - 16u].k3 >> 2].four[i];
        d = d > x[2] ? d - x[2] : x[2] - d;
        if (d < far)
            far = d, n = i;
    }
    kfxm.o2k[e & 15u] = (uint8_t)(1u + x[2]);
    kx2.wk[WK_SPLIT][e & 15u] = (uint16_t)((o2_word(e) & 0x7C00u) | (x[0] / 2u + 1u) | x[1] << 6 | n << 8);
}
static uint32_t o2_keep(uint32_t i, uint32_t e)
{
    kx2.wk[WK_SPLIT][i & 15u] = (uint16_t)((o2_word(i) & 0x3FFu) | (e > 15u ? e - 15u : 0u) << 10);
    return e & 15u;
}
static uint32_t o2_latch(void) { return o2_word(O2_LATCH) >> 10; }
static uint32_t o2_num(uint32_t i, uint32_t n)
{
    uint32_t e = 15u + (o2_word(i) >> 10);
    return e > 15u && (e & 15u) == n && ov_there(e) ? e : n;
}
static uint32_t ov_amt(uint32_t e) { return e > 15u ? o2_get(e, 0u) : set.ovl_amt[e]; }   /* AMOUNT, 0..100, of any of the thirty-two */
static void ov_amt_put(uint32_t e, int32_t v)
{
    if (e > 15u)
        o2_set(e, 0u, (uint32_t)v);
    else
        set.ovl_amt[e] = (uint8_t)v;
}
static uint32_t o2_only(uint32_t e)      /* 0, or the one it always takes, by where it is made (TAKES's 1 BREAK, 2 KICK) */
{
    uint32_t m = e > 15u ? O2[e - 16u].made : 0u;
    return m == O2_BREAK ? 1u : m == O2_KICK ? 2u : 0u;
}
#define O2_BD (1u << OV_DOUBLE | 1u << OV_SWAP)   /* (saved, their BREAK has the drums with it: app.c TK_SAVED) */
static uint32_t o2_route(uint32_t e) { return o2_only(e) ? o2_only(e) : O2_BD >> e & 1u ? TK_SAVED(o2_get(e, 1u)) : o2_get(e, 1u); }   /* (app.c arp_route's, past 15) */
static void o2_route_set(uint32_t e, uint32_t r) { o2_set(e, 1u, O2_BD >> e & 1u ? TK_SAVED(r) : r); }
static void o2_k3_turn(uint32_t e, int32_t d)
{
    int32_t k = (int32_t)o2_get(e, 2u), w = d > 0 != (e == OV_TCUT) ? 1 : -1, n = k;   /* (TAIL CUT's from NOW on, longer to the right) */
    do
        n += w;
    while (n >= 0 && n < 16 && !(O2_PLACE[e - 16u] >> n & 1u));
    o2_set(e, 2u, (uint32_t)(n < 0 || n > 15 ? k : n));
}
static const char *o2_four(uint32_t e, uint32_t name)   /* K3's name, its word (0: none) */
{
    uint32_t l = O2[e - 16u].k3 >> 2;
    return name || !l ? O2_FOUR[l].n : O2_WORD[O2_FOUR[l].w + o2_get(e, 2u)];
}
static uint32_t ovl_next(uint32_t e, int32_t d)   /* the next effect, round the thirty-two */
{
    do
        e = (e + (d > 0 ? 1u : OVL_N - 1u)) % OVL_N;
    while (!ov_there(e));
    return e;
}
/* those on the echo's line (dsp/keep.c): one at a time, the one pressed last; let go, another still held is pressed again. on: every effect's (ovl_push) */
static uint32_t o2_cur, o2_was;          /* (the one that has the line, 0 none; those on the time before) */
static void o2_line(uint32_t on, uint32_t lat)
{
    static uint32_t n;                   /* (the presses, so that the same one again is heard) */
    uint32_t e, cur = o2_cur, nw = on & ~o2_was & OVL_ECHO;
    o2_was = on;
    ov_stay = lat;
    if (nw || !(on >> cur & 1u)) {
        nw = nw ? nw : on & OVL_ECHO;
        for (cur = 0u, e = 16u; e < OVL_N; e++)
            if (nw >> e & 1u)
                cur = e;
        n += cur != 0u;
    }
    o2_cur = cur;
    e = cur ? cur : o2_num(O2_LAST, set.ovl_pad & 15u);   /* (at rest the line hears what the one in hand takes: pressed, it plays at once. One that
                                          * takes something else than the one before starts once the line has heard a piece of it) */
    if (OVL_ECHO >> e & 1u)
        keep_takes(o2_route(e) == TK_BD ? 3u : (3u - o2_route(e)) % 3u);   /* (its 0 ALL, 1 KICK, 2 BREAK, 3 BRK+DRUMS) */
    if (!cur) {
        keep_key(0u, 0u, 0u, 0u);
        return;
    }
    keep_key(O2[cur - 16u].place, o2_get(cur, 0u), o2_get(cur, 2u) + (lat >> cur & 1u ? KP_STAY : 0u), n & 255u);
}
static uint32_t o2_hush(void)            /* those that are not heard though on: over on their 1, or waiting for the line, which another has */
{
    uint32_t c = 1u << o2_cur, m = OVL_ECHO & ~c;
    return m | (keep_over() ? OVL_ECHO & c : 0u) | (uint32_t)kx.done << OV_SDROP | (uint32_t)kx.tdone << OV_TCUT;
}
#define O2_KEEP(i, e) o2_keep(i, e)
#define O2_NUM(i, n) o2_num(i, n)
#define O2_K3_NAME(e, of16) ((e) > 15u ? o2_four(e, 1u) : (of16))
#define O2_K3_TEXT(e, of16) ((e) > 15u ? o2_four(e, 0u) : (of16))
#define O2_K1_NAME(e) (OVL_LEN >> (e) & 1u ? "LENGTH" : "AMOUNT")
#else
#define O2_KEEP(i, e) (e)
#define O2_NUM(i, n) (n)
#define O2_K3_NAME(e, of16) (of16)
#define O2_K3_TEXT(e, of16) (of16)
#define O2_K1_NAME(e) "AMOUNT"
#define ov_amt(e) set.ovl_amt[e]
#define ov_amt_put(e, v) (set.ovl_amt[e] = (uint8_t)(v))
#define ovl_next(e, d) (((e) + ((d) > 0 ? 1u : 15u)) & 15u)   /* (the next effect, round) */
#endif
/* the effect touched last: K1 its amount (0.9.27, FLEXOR: the ARP key's own, one effect for both: touched on the page, the key plays it; turned on the
 * key's K1, the page tunes it) */
#if LB_FX2
static uint32_t ovl_last_get(void) { return o2_num(O2_LAST, set.ovl_pad & 15u); }
static void ovl_last_put(uint32_t e) { set.ovl_pad = (uint8_t)((set.ovl_pad & ~15u) | o2_keep(O2_LAST, e)); }
#define ovl_last ovl_last_get()
#else
#define ovl_last (set.ovl_pad & 15u)
#define ovl_last_put(e) (set.ovl_pad = (uint8_t)((set.ovl_pad & ~15u) | (e)))
#endif
