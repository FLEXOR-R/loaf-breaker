/* SPDX-License-Identifier: MPL-2.0 */
/* ARP's second sixteen, those on the kick's hits and what they ask of its voice (LB_FX2): SWAP, TAIL CUT, CLIMB, SUB DROP. (Part of app.c, before
 * app_render) */
typedef struct { uint32_t need, t, len, u; float spb; } kx_land_t;   /* what ends on a 1: how many 1s to go, the samples since it began, till it ends; the 16ths from a 1 to the next (8: the half bar's too); the beat they are counted in */
static struct {
    uint32_t ix, h, gap, run;                 /* the last 16th begun; the samples since the last kick, those between it and the one before, how many short ones on end */
    float f;                             /* CLIMB: the last kick's factor */
    uint32_t up;                         /* .. its steps */
    uint8_t cw, dw, tw, tk, tdone;       /* CLIMB, SUB DROP, TAIL CUT held the block before; TAIL CUT's K3 as it counts, it is over */
    uint8_t one, shut, done, late, k, amt;   /* SUB DROP: its kick sounds; quiet till the next kick; over till it is pressed again; begun in a tail; its K3, its AMOUNT + 1 */
    uint32_t miss;                       /* .. the samples since the last kick it kept back, */
    float mpm;                           /* .. and that one's note */
    uint32_t r, at;                      /* .. the samples since it bends; where the next kick begins in this block (APP_BLOCK: not in it) */
    kx_land_t dl, tl;                    /* SUB DROP's end, TAIL CUT's */
    float g, lv, z1, z2, px, py, df;     /* its low-pass; the last sample in, out; what is left of the jump at the next kick */
} kx = {.dl = {.len = 1u, .spb = 1.0f}, .h = 1u << 20, .miss = 1u << 20, .f = 1.0f, .g = 1.0f, .lv = 1.0f};
/* half half bars from the one playing, 0 as 2 (its last 16th: the next one: an early finger) */
static void kx_land(kx_land_t *l, uint32_t half, float spb)
{
    const uint32_t u = half == 1u ? 8u : 16u, ix = kx.ix & (u - 1u);
    l->u = u;
    l->need = (half > 1u ? half >> 1 : 1u) + (ix > u - 2u);
    l->len = (uint32_t)(spb * 0.25f * (float)(u * l->need - ix));
    l->t = 0u;
    l->spb = spb;
}
/* (28 Dec 2026: the tempo turned under it: as far on its way as it was, so that it ends on the 1; it was there a second before, and silent till the 1) */
static __attribute__((noinline)) void kx_tempo(kx_land_t *l, float spb)
{
    float k = spb / l->spb;
    if (k == 1.0f || l->t >= l->len)
        return;
    l->t = (uint32_t)((float)l->t * k + 0.5f);
    l->len = (uint32_t)((float)l->len * k + 0.5f);
    l->spb = spb;
}
/* a block more; one: the 1s in it (1 the bar's, 2 its half's): 1 when it ends there (or, stopped, when no 1 comes; playing, the 1s alone: the tempo can be
 * turned meanwhile) */
static uint32_t kx_landed(kx_land_t *l, uint32_t one, float spb)
{
    l->need -= (l->u == 8u ? one : one & 1u) && l->need;
    return !l->need || (kp_off && (float)l->t > (float)l->len + spb);
}
static float kx_least(float cut, float x)   /* the shorter of two cuts (0: none yet), some 11 ms at least */
{
    x = x > 500.0f ? x : 500.0f;
    return cut <= 0.0f || x < cut ? x : cut;
}
/* the kicks of this block (at, their notes pm), before the voice makes them: how many are left. kil: KIL holds the kicks */
static __attribute__((noinline)) uint32_t kx_hits(uint16_t *at, float *pm, uint32_t n, uint32_t m, float spb, uint32_t kil)
{
    static uint32_t seen;
    uint32_t c = ovl_live(OV_CLIMB, LV_KICK), d = ovl_live(OV_SDROP, LV_KICK), a = ovl_live(OV_TCUT, LV_ANY), k, i, one = 0u,
             hand = kick_hits() != seen;
    float cut = 0.0f, u, gap;
    seen = kick_hits();
#if LB_TRICKS
    i = brk_trick_on(&k);
#if LB_MYK
    if (i && !(i >> 31) && (i >> 30 ? my_kick(i >> 20 & 15u) : ts_kick(i >> 20 & 15u))) {   /* (HOME > MY KEYS: that key's own) */
#else
    if (i && !(i >> 31) && ts_kick(i >> 20 & 15u)) {   /* (HOME > TRICKS, KICK OUT: no kick, no tail under a white key's trick, till the next hit after it) */
#endif
        n = hand = 0u;                   /* (a hand's, by MIDI, the same: it was heard for a block, a tick) */
        kx.shut |= !kx.one;
    }
#endif
    for (i = 0u; i < kp_ne; i++) {
        kx.ix = kp_ix[i] & 15u;
        one |= kx.ix & 7u ? 0u : kx.ix ? 2u : 1u;   /* (the 1 is in this block, the half bar) */
    }
    kx_tempo(&kx.dl, spb);
    kx_tempo(&kx.tl, spb);
    /* SUB DROP: one kick, its tail held and bent, no other till it lands, on the 1 after its bars (latched: till it is let go). Pressed just after a
     * kick: that one. KIL ends it. Let go a little late on a beat: that beat's kick, kept back, comes at once, or there was none before the next */
    if (!d)
        kx.done = 0u;
    if (kx.one) {
        if (kil || (d && kx_landed(&kx.dl, one, spb) && !(ov_stay >> OV_SDROP & 1u)))
            kx.done = 1u;                /* (landed: the kick of the 1 is the pattern's) */
        else if (d) {
            for (i = 0u; i < n; i++)
                kx.miss = 0u - at[i], kx.mpm = pm[i];
            n = 0u;
        } else if (!n && !hand && (float)kx.miss < 0.4f * spb) {
            at[0] = 0u;
            pm[0] = kx.mpm;
            n = 1u;
        }
        if (kx.done || (!d && (n || hand))) {   /* (let go: it stays till the next kick, its own or a hand's) */
            kx.one = 0u;
            kx.shut = 1u;
        }
    } else if (d && !kx.done && !kil && (n || (!kx.dw && !kx.shut && (float)kx.h < 0.2f * spb && kick_rings()))) {
        kx.late = !n;
        k = ovl_k3(OV_SDROP) & 7u;       /* (DOWN 4, 2, 1, 1/2, UP 1/2, 1, 2, 4) */
        kx.k = k > 3u ? 2u : 0u;
        kx_land(&kx.dl, k > 3u ? 1u << (k - 4u) : 8u >> k, spb);
        kx.r = 0u;
        kx.one = 1u;
        n = n != 0u;
    }
    kx.miss = !kx.one || (kx.miss > 1u << 20 && kx.miss < 1u << 30) ? 1u << 20 : kx.miss + m;
    kx.dw = d != 0u;
    kx.at = hand ? 0u : n ? at[0] : APP_BLOCK;
    /* CLIMB: each kick a step from the last (K3), two octaves up at most, one down; AMOUNT how much of all that. Pressed just after a kick: that one is the
     * first; let go: the kick that sounds goes home, so the 1 is in tune */
    if (hand)
        kx.f = 1.0f;
    k = ovl_k3(OV_CLIMB);
    for (i = c && !kx.cw && !n && (float)kx.h < 0.2f * spb ? 0u : 1u; i <= n && c; i++) {
        float s = (float)(++kx.up * (1u + (k & 1u))), top = k & 2u ? 12.0f : 24.0f;
        s = (s < top ? s : top) * 0.01f * (float)(c - 1u);
        kx.f = brk_exp2f_c((k & 2u ? -s : s) * (1.0f / 12.0f));
        if (i)
            pm[i - 1u] *= kx.f;
        else
            kick_bend(kx.f);
    }
    if (!c) {
        if (kx.f != 1.0f)
            kick_bend(1.0f / kx.f);
        kx.f = 1.0f;
        kx.up = 0u;
    }
    kx.cw = c != 0u;
    /* TAIL CUT: at once, or little by little over half a bar .. 8 bars (K3), and over on the 1. How much of it is left: a sixteenth at 100, of a beat, or of a
     * roll's own gap */
    k = KP_48[ovl_k3(OV_TCUT)] / 96u;    /* (in half bars, 0 NOW) */
    if (!a)
        kx.tdone = 0u;
    else if (!kx.tw || k != kx.tk)
        kx_land(&kx.tl, k, spb);
    else if (k && kx_landed(&kx.tl, one, spb) && !(ov_stay >> OV_TCUT & 1u))
        kx.tdone = 1u;
    kx.tw = a != 0u;
    kx.tk = (uint8_t)k;
    u = !k || kx.tl.t >= kx.tl.len ? 1.0f : (float)kx.tl.t / (float)kx.tl.len;
    kx.tl.t += m;
    u = a && !kx.tdone ? brk_exp2f_c(-0.04f * (float)(a - 1u) * u) : 1.0f;
    ovl_cut = k && kx.tl.need == 1u && (kx.ix & (kx.tl.u - 1u)) == kx.tl.u - 1u && !(ov_stay >> OV_TCUT & 1u) ? 1.0f : u;   /* (the break's slice of the 1 begins before this is asked again) */
    for (i = 0u; i < n; i++) {
        kx.gap = kx.h + at[i];
        kx.run = (float)kx.gap < 0.4f * spb ? kx.run + 1u : 0u;
        kx.h = 0u - at[i];
    }
    kx.h = (hand ? 0u : kx.h) + m;
    gap = kx.run > (kx.ix ? 0u : 5u) ? (float)kx.gap : spb;   /* (the 1 after a run of 16ths: a beat's) */
    if (ovl_live(OV_TCUT, LV_KICK) && !kx.tdone)
        cut = kx_least(cut, u * 0.8f * gap);
    if (ovl_live(OV_FOLLOW, LV_KICK) && ovl_am[OV_FOLLOW] < 100u)   /* (FOLLOW's and DOUBLE's LENGTH: how much is left of each) */
        cut = kx_least(cut, brk_exp2f_c(0.04f * (float)ovl_am[OV_FOLLOW] - 4.0f) * 0.8f * gap);
    i = ovl_k3(OV_DOUBLE) == 3u ? 4u : dbl_n(kx.ix);
    if (ovl_live(OV_DOUBLE, LV_KICK) && ovl_am[OV_DOUBLE] < 100u && i > 1u) {
        spb /= (float)i;
        cut = kx_least(cut, brk_exp2f_c(0.03f * (float)ovl_am[OV_DOUBLE] - 3.0f) * ((float)kx.gap < spb ? (float)kx.gap : spb));
        spb *= (float)i;
    }
    if (ovl_live(OV_THROW, LV_KICK) && (cut <= 0.0f || cut > 0.25f * spb))   /* (DUB ALL: a 16th) */
        cut = 0.25f * spb;
    if (kx.one) {                        /* (K3: DOWN, UP, over half a bar .. 4 bars; AMOUNT: how far, two octaves at 100; the bend in over 50 ms: the attack is the kick's) */
        float w = 0.24f * (float)((kx.amt = d ? (uint8_t)d : kx.amt) - 1u), r = (float)kx.r * (1.0f / 2205.0f);
        u = 1.0f - (float)kx.dl.t / (float)kx.dl.len;
        u = u > 0.0f ? u : 0.0f;
        cut = kx.late ? -2.0f : -1.0f;
        kick_held(cut, brk_exp2f_c((kx.k & 2u ? w * (1.0f - u) : w * u * u - 4.0f * (1.0f - u)) * (r < 1.0f ? r : 1.0f) * (1.0f / 12.0f)));
        kx.dl.t += m;
        kx.r += m;
    } else
        kick_held(cut, 1.0f);
    return n;
}
/* FOLLOW: the break's own kicks in this block (brk.c brk_fol_roles) are the kick's, at the last one's note; + CUT: every other hit of the break ends the tail that sounds */
static __attribute__((noinline)) uint32_t kx_follow(uint16_t *at, float *pm, uint32_t n, float note)
{
    uint16_t o[8];
    uint8_t r[8];
    uint32_t i, j, h = krl.on ? 0u : brk_hit_events(o, r, 8u);   /* (a KICK ROLL plays: that) */
    for (i = 0; i < h; i++)
        if (r[i] & 16u) {
            for (j = 0; j < n && at[j] != o[i]; j++)
                ;
            if (j == n && n < 8u) {
                pm[n] = note;
                at[n++] = o[i];
            }
        } else if (ovl_k3(OV_FOLLOW))
            kick_choke(o[i]);
    return n;
}
/* DOUBLE: the 16th pos, at off: each lane it takes plays the pattern's steps dbl_at gives, evenly in it, in with the HITS due. A bit each lane it has: their own
 * step isn't played. The kick's: HOME > KICKS's rhythm as its K2 says (krm, kmo; hq's who 1: KIL leaves those; 2: DOUBLE's, dropped once it is let go); none while a KICK ROLL (krp) or FOLLOW plays it */
static __attribute__((noinline)) uint32_t dbl_hits(uint32_t pos, int32_t off, uint32_t krp, uint32_t krm, uint32_t kmo, float *note)
{
    const pat_t *pp = &pats.p[set.pattern % NPAT];
    const uint32_t n = dbl_n(pos), at = dbl_at(pos);
    const int32_t len = (int32_t)((float)BRK_SR * 0.3f * (float)(pos & 1u ? 100u - set.swing : set.swing) / (brk_get_tempo() * (float)n));
    uint32_t d, j, took = 0u;
    for (d = 0; d < NDRUMS; d++) {
        if (!ovl_live(OV_DOUBLE, d == DR_KICK ? LV_KICK : LV_BREAK) || (d == DR_KICK && (krp || ovl_live(OV_FOLLOW, LV_KICK))))
            continue;
        took |= 1u << d;
        for (j = 0; j < n; j++) {
            const uint32_t p = (at + j) & 63u, s = p & 15u, si = (p >> 4) % drum_bars(pp, d) * 16u + s, key = d == DR_KICK ? krm >> s & 1u : 0u;
            uint32_t on = drum_now[d][p >> 4] >> s & 1u, w = d == DR_KICK ? 2u | (key && kmo != 3u) : 1u << (d - 1u) | (d == DR_HAT && hat_open(set.pattern, si) ? 1u << PV_STAB : 0u);
            const int32_t t = off + (int32_t)j * len;
            float f = 1.0f;
            if (d == DR_KICK) {
                on = kmo == 1u || (krm && kmo != 2u) ? 0u : on;
                if (on)
                    *note = kick_note(pp, si) ? brk_exp2f_c((float)kick_note(pp, si) * (1.0f / 12.0f)) : 1.0f;
                f = *note;
            }
            if (on ? step_hit(set.pattern, d, si, t, len, d == DR_KICK, (uint8_t)w, f) : (int)key)
                hq_push(t, d == DR_KICK, (uint8_t)w, f);
        }
    }
    return took;
}
/* SWAP: the kick alone, then the break alone (who 0 the break and the drums, 1 the kick), by K3. The break's turn is brought up near the kick's level, 6 dB
 * at most: under it, it was a hole */
static float sw_g[2] = {1.0f, 1.0f}, sw_p, sw_pk;   /* (their gains; the turn, 5 ms ahead, where the next block begins; the break's peak) */
static float sw_off;                     /* (the beats gone by since STOP) */
static float sw_d(void) { uint32_t x = KP_48[ovl_k3(OV_SWAP)]; return x ? 48.0f / (float)x : 1.0f; }   /* (its turns a beat) */
static __attribute__((noinline)) void kx_swap(float *l, float *r, uint32_t m, float beat, float spb, uint32_t who)
{
    uint32_t i, a = ovl_live(OV_SWAP, who ? LV_KICK : LV_BREAK);
    float g = sw_g[who], d = sw_d(), p, lo = 1.0f - 0.01f * (float)(a - 1u), up = 1.0f;
    p = (beat + 256.0f - ((float)m - 220.0f) / spb) * d;   /* (5 ms ahead: open where the beat is) */
    d /= spb;
    if (!kp_off)
        sw_off = 0.0f;
    else if (sw_off < 4.0f) {            /* (STOP: the turn it was in stays while what sounds dies away, it was chopped) */
        p = sw_p;
        d = 0.0f;
        sw_off += who ? (float)m / spb : 0.0f;
    }
    sw_p = p + d * (float)m;
    if (!a && g == 1.0f) {
        sw_pk = who ? sw_pk : 0.0f;
        return;
    }
    if (!who) {
        sw_pk = meter(l, m, sw_pk * 1.0115f);   /* (its peak held a second or so) */
        up = 0.7f * meter_kick;
        up = a && ovl_live(OV_SWAP, LV_KICK) && up > sw_pk ? up < 2.0f * sw_pk ? up / sw_pk : 2.0f : 1.0f;
        up = 1.0f + (up - 1.0f) * (1.0f - lo);
    }
    for (i = 0; i < m; i++, p += d) {
        g += brk_clampf((!a ? 1.0f : ((uint32_t)p & 1u) == who ? lo * lo : up) - g, -1.0f / 220.0f, 1.0f / 220.0f);
        l[i] *= g;
        r[i] *= g;
    }
    sw_g[who] = g;
}
/* the kicks SWAP doesn't let one hear don't push the break down: a bit each of at; *lo the push that is left to them (AMOUNT). Asked before kx_swap */
static uint32_t kx_duck(const uint16_t *at, uint32_t n, float spb, float *lo)
{
    uint32_t i, x = 0u, a = ovl_live(OV_SWAP, LV_KICK);
    float d = sw_d() / spb;
    *lo = 1.0f - 0.01f * (float)(a - 1u);
    *lo *= *lo;
    for (i = 0; a && i < n; i++)
        x |= ((uint32_t)(sw_p + (float)at[i] * d) & 1u) << i;
    return x;
}
/* the kick made: SUB DROP's dirt closes as it falls, then it is out; the next kick opens it again on its own sample, what was heard before fading under it
 * as the voice's own does */
static __attribute__((noinline)) void kx_out(float *x, uint32_t m)
{
    uint32_t i = 0u;
    float u = (float)kx.dl.t / (float)kx.dl.len, g, o, d;
    if (kx.one || kx.shut) {
        uint32_t e = kx.shut && kx.at < m ? kx.at : m;
        u = u < 1.0f ? 1.0f - u : 0.0f;
        g = kx.k & 2u ? 1.0f : 0.023f * brk_exp2f_c(6.0f * u);   /* (160 Hz up to 10 kHz) */
        g = g < 1.0f ? g : 1.0f;
        o = !kx.shut && u > 0.0f ? 1.0f : 0.0f;
        d = !kx.shut ? 0.0006f : 0.004f;
        for (; i < e; i++) {
            kx.px = x[i];
            kx.g += (g - kx.g) * 0.03f;
            kx.lv += (o - kx.lv) * d;
            kx.z1 += (x[i] - kx.z1) * kx.g;
            kx.z2 += (kx.z1 - kx.z2) * kx.g;
            x[i] = kx.py = kx.z2 * kx.lv;
        }
        if (e == m)
            return;
        kx.shut = 0u;
        kx.g = kx.lv = 1.0f;
        kx.df = kx.py - kx.px;
    }
    if (kx.df != 0.0f) {
        for (; i < m; i++) {
            x[i] += kx.df;
            kx.df *= 0.985f;
        }
        if (brk_absf(kx.df) < 1e-4f)
            kx.df = 0.0f;
    }
}
