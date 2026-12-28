/* SPDX-License-Identifier: MPL-2.0 */
#include "keep.h"
#include "brk.h"
#include "brk_math.h"
#if LB_FX2
#define FD 96                            /* a seam: 2 ms, the piece before running on under the new one */
#ifndef DUCK_E
#define DUCK_E 0.7f                      /* (THROW: how far back) */
#endif
#define FO 88                            /* the way out, as long */
#ifndef KEEP_NO
#define KEEP_NO 8352u                    /* (REVERSE, FALL and HOLD left out: in reserve) */
#endif
#define HAS(k) (!(KEEP_NO >> (k) & 1u))
#define B(k) (1u << (k))
#define IN(m) (((m) & ~KEEP_NO) >> kind & 1u)
#define LATE(b) ((float)(b) < 0.2f * spb)
#define RP(k) ((k) == KP_REPEAT || (HAS(14) && (k) == KP_RUP))
#define LANDS (B(KP_ECHO) | B(KP_SCRATCH) | B(KP_HALF) | B(KP_RUP))   /* (these too are over on the 1, the finger still down; latched, not) */
/* (what a key pressed over a REPEAT does to its loop, at once; the others begin again from what comes in) */
#define KOVER ((B(KP_REPEAT) | B(KP_RUSH) | B(KP_MIRROR) | B(KP_HALF) | B(KP_REVERSE) | B(KP_ECHO)) & ~KEEP_NO)
const uint16_t KP_48[KP_DIVS] = {1536, 768, 384, 192, 96, 48, 36, 24, 16, 12, 8, 6, 4, 3, 2, 0};
static volatile uint32_t p_key, p_takes;
static int16_t *ln;
static int32_t N;                        /* its samples */
static uint32_t takes;
static struct {
    int32_t w, ok;                       /* where it writes; what it has heard without a gap, samples */
    int32_t since;                       /* samples since the last even 16th */
    uint32_t ix;                         /* that 16th's place */
    uint32_t key, seen;                  /* the effect on (0 none), the word last obeyed */
    uint8_t rec, live, end, spin;        /* it writes; the head is on what comes in; over, fading; the level follows the speed */
    uint8_t off, did;                    /* the transport was stopped; it ended by itself, its key still there */
    float spb, pk;                       /* the beat's samples, the block before; stopped: how loud what it hides still is */
    float g;                             /* its share: 0 what plays .. 1 */
    float a, v, dv;                      /* the head: its place, its speed, how that moves a sample */
    float b, bv;                         /* the one before it, for a seam */
    int32_t xf, left;                    /* the seam's and the piece's samples left */
    int32_t run, land, way;              /* samples since the press; till it ends by itself, of how many */
    int32_t from, len, p0;               /* what is kept: where it begins, how much of it goes round, its place in the bar */
    int32_t loop;                        /* REVERSE, HALF, MIRROR over a REPEAT: its loop, that long, is what they read (0: what comes in) */
    int32_t dir, turn;                   /* REVERSE: which way along the line; what is left to turn round. 0 ECHO, 2 the others */
    float k, lp;                         /* ECHO's repeat, its low-pass */
    float top;                           /* its share at most (AMOUNT, those that have no other use for it) */
    float e, de;                         /* MIRROR's level, how it moves a sample: down on the way there, up on the way back; THROW: how much of what plays goes in */
    uint8_t thr;                         /* THROW: 1 what plays goes in, 2 let go, dying away */
    float hp, z1, z2;                    /* RUSH's high-pass (z1: REVERSE's rounding too) */
    float yl, df;                        /* REV TAIL, SCRATCH: the last sample out; what is left of the jump K3 turned under the finger made */
    uint8_t old;                         /* TAKES was turned with some of the line written: no gap in it since */
    uint8_t jump;                        /* .. there is one now */
    float sat, env;                      /* what gives back the level the lows took with them (RUSH, HALF); THROW: how loud what plays is */
} s;
typedef struct { int32_t q, unit, d, n; } grid_t;   /* a piece, the unit it is counted in, where in that unit now; the unit's 16ths (0: anywhere) */
BRK_COLD void keep_buffer(int16_t *p, uint32_t n)
{
    N = 0;
    s.key = 0u;
    s.w = s.ok = 0;
    s.g = 0.0f;
    ln = p;
    N = p ? (int32_t)n : 0;
}
BRK_COLD void keep_key(uint32_t kind, uint32_t amt, uint32_t div, uint32_t count) { p_key = kind ? kind | amt << 8 | ((div & 127u) < KP_DIVS ? div : 0u) << 16 | count << 24 : 0u; }
BRK_COLD void keep_takes(uint32_t t) { p_takes = t; }
BRK_COLD uint32_t keep_on(void) { return s.key || s.g > 0.0f || p_key; }
BRK_COLD uint32_t keep_over(void)        /* (the word first: a key just pressed is never the one that ended) */
{
    uint32_t w = *(volatile uint32_t *)&s.seen;
    return !((w ^ p_key) & 0xFF0000FFu) && *(volatile uint8_t *)&s.did;
}
BRK_COLD float keep_share(void) { return HAS(12) && s.thr ? 0.0f : s.g; }
BRK_COLD uint32_t keep_block(void)
{
    if (!s.key && s.g <= 0.0f && p_takes != takes) {
        takes = p_takes;
        s.old = s.ok >= (int32_t)BRK_SR * 7 / 100;
        s.ok = 0;
    }
    return takes;
}
static int32_t wr(int32_t i) { i %= N; return i < 0 ? i + N : i; }
static int16_t i16(float x) { return (int16_t)(x > 32767.0f ? 32767.0f : x < -32767.0f ? -32767.0f : x); }
/* the line at a place: on a sample, that sample, else between four */
static float rd(float p)
{
    int32_t i = (int32_t)p;
    float f = p - (float)i, a, b, c, d;
    if (f == 0.0f)
        return (float)ln[i];
    a = (float)ln[i ? i - 1 : N - 1];
    b = (float)ln[i];
    c = (float)ln[i + 1 < N ? i + 1 : 0];
    d = (float)ln[i + 2 < N ? i + 2 : i + 2 - N];
    return (((0.5f * (d - a) + 1.5f * (b - c)) * f + (a - 2.5f * b + 2.0f * c - 0.5f * d)) * f + 0.5f * (c - a)) * f + b;
}
/* the head goes there, at that speed; the one before runs on under it for 2 ms */
BRK_COLD static void go(int32_t to, float v)
{
    s.b = s.live ? (float)s.w : s.a;     /* (what comes in: the line where it writes) */
    s.bv = s.live ? 1.0f : s.v;
    s.jump |= s.xf > 0;                  /* (a seam cut short) */
    s.xf = s.run ? FD : 0;               /* (the first: s.g brings it in) */
    s.a = (float)wr(to);
    s.v = v;
    s.live = 0u;
}
/* AMOUNT is its share, for those that have no other use for it (turned under the finger, at once) */
BRK_COLD static void top_of(uint32_t w)
{
    uint32_t kind = w & 255u;
    s.top = IN(B(KP_REPEAT) | B(KP_HALF) | B(KP_REVERSE) | B(KP_STRETCH) | B(KP_SPIN) | B(KP_HOLD)) ? (float)(w >> 8 & 255u) * 0.01f : 1.0f;
}
BRK_COLD static int32_t span(uint32_t x, float spb) { return (int32_t)((float)x * spb * (1.0f / 48.0f) + 0.5f); }   /* 48ths of a beat, in samples */
/* SCRATCH: how long ago its hit was: this beat's when it is well past; else the one before's, or, where the line can't reach that far (under 110
 * BPM), what came half a beat before, or a quarter */
BRK_COLD static int32_t hit_ago(float spb)
{
    int32_t b = span(48u, spb), o = span(s.ix % 4u * 12u, spb) + s.since;
    if (o >= b * 7 / 16 || (o + b >= N - 8 && o >= b / 4))
        return o;
    while (o + b >= N - 8)
        b /= 2;
    return o + b;
}
BRK_COLD static void grid(uint32_t w, float spb, grid_t *g)
{
    uint32_t kind = w & 255u, x = KP_48[w >> 16 & 15u], u;
    int32_t room = N - 4 * FD;
    if (HAS(7) && kind == KP_FALL)
        x = 12u;                         /* (its time is how long it falls, its pieces 16ths) */
    if (IN(B(KP_HALF) | B(KP_MIRROR)))
        room *= 2;
    if (IN(B(KP_RUSH) | B(KP_SPIN) | B(KP_SCRATCH)))
        room = 1 << 30;                  /* (RUSH: its pieces are what must fit, rush_q; the two others go as far back as there is) */
    while (span(x, spb) > room)          /* (more than the line holds) */
        x /= 2u;
    u = RP(kind) ? 192u : kind == KP_STRETCH ? 48u : x == 16u || x == 8u || x == 36u ? 48u : x < 12u ? 12u : x;   /* (triplets, a dotted eighth: by the beat) */
    u = IN(B(KP_HOLD) | B(KP_THROW)) ? 0u : IN(B(KP_ECHO)) && u < 48u ? 48u : u;
    g->q = span(x, spb);
    g->unit = span(u, spb);
    g->n = (int32_t)u / 12;
    g->d = u ? (span(s.ix % (uint32_t)g->n * 12u, spb) + s.since) % g->unit : 0;
}
/* RUSH's first pieces: beats, or quarters of a way shorter than a bar; what the line holds */
BRK_COLD static int32_t rush_q(int32_t way, float spb)
{
    int32_t q = way / 4, b = span(48u, spb);
    q = q > b ? b : q;
    while (q > N - 4 * FD)
        q /= 2;
    return q;
}
#if HAS(6)
/* ECHO, THROW: what a round leaves of the one before, by AMOUNT; the shorter the round the more, so that each time is worth playing */
BRK_COLD static float echo_k(int32_t q, float spb, float *slow)
{
    float a = (float)(s.key >> 8 & 255u) * 0.01f;
    *slow = 0.4f + 0.6f * (float)q / spb;
    return brk_exp2f_c((s.thr ? 1.27f * a - 1.5f : 0.79f * a - 0.86f) * *slow);
}
BRK_COLD static void echo_on(float spb)  /* from here on what is read is written back, quieter */
{
    float t;
    s.a = (float)(int32_t)s.a;
    s.lp = (float)ln[(int32_t)s.a];
    s.thr = HAS(12) && (s.key & 255u) == KP_THROW;
    s.k = echo_k(s.len, spb, &t);
    s.z1 = 1.0f;
    s.dir = 0;
    s.rec = 0u;
}
#endif
/* a piece ends, or the first begins, somewhere in its middle if need be (e): the next one's head, and how long it has */
BRK_COLD static void piece(float spb)
{
    uint32_t kind = s.key & 255u, first = !s.run;
    float amt = (float)(s.key >> 8 & 255u) * 0.01f, t, v;
    int32_t q, d, e, j, sh = 0;
    grid_t g;
    if (s.loop) {                        /* from where it is in that loop: backwards, half as fast, there and back */
        q = s.loop;
        e = q - s.left % q;
        if (e > q - FD)                  /* (near its end: the next, so much before its time) */
            e -= q;
        s.left = q - e;
        if (kind == KP_HALF) {
            s.left += q;
            go(s.from + e / 2, 0.5f);
        } else if ((HAS(5) && kind == KP_REVERSE) || s.v > 0.0f)
            go(s.from + s.left - 1, -1.0f);
        else
            go(s.from + e, 1.0f);
        return;
    }
    grid(s.key, spb, &g);
    q = g.q;
    d = g.d;
    if (IN(B(KP_RUSH))) {  /* quarters of the way, eighths .. thirty-seconds */
        const int32_t bars = (float)s.way > 9.0f * spb ? 4 : (float)s.way > 5.0f * spb ? 2 : 1;   /* (2 BARS, 4 BARS: beats till half of it is left, eighths till a quarter .. ) */
        g.unit = s.way;                  /* (the way it is on) */
        q = rush_q(s.way, spb);
        if (!first && q > s.len)         /* (over a REPEAT: its loop at most) */
            q = s.len;
        while (s.land <= q * 2 * bars + 32 && q > s.way / (32 * bars) + 1 && q > (int32_t)(spb * 0.0625f) + 1)
            q /= 2;                      /* (over a bar: 1/4 1/4 1/8 1/8 1/16 1/16 and four 1/32) */
        d = s.way - s.land;
    }
    if (RP(kind) && !first) {
        d -= s.p0;                       /* (from the kept piece's own beginning: it falls where it fell, whatever TIME is turned to) */
        d = d < 0 ? d + g.unit : d;
    }
    if (!first && g.unit && g.unit - d < FD) {   /* (a sample or two before its time) */
        sh = g.unit - d;
        d = 0;
    }
    e = d % q;
    if (!first && q - e < FD) {          /* (the same) */
        sh = q - e;
        e = 0;
        d += sh;
    }
    if (e < 0)
        e = 0;
    j = d / q;                           /* (which piece of its unit) */
    s.left = q - e + sh;
    if (IN(B(KP_MIRROR) | B(KP_SCRATCH))) {
        s.jump = !first && q != s.len;   /* (K3 turned: its next piece begins elsewhere) */
        s.len = q;
    }
    switch (kind) {
    case KP_REPEAT:
    case KP_RUP:
    case KP_RUSH:
        if (first) {
            int32_t b = RP(kind) ? d % span(48u, spb) : 0;
            s.live = !(b > e && LATE(b) && b <= s.ok);   /* (a little late on a beat, past its first short piece: that one all the same, it has the hit) */
            if (s.live) {
                if (e > s.ok) {
                    e = 0;
                    s.left = q;
                }
                b = e;
            }
            s.from = wr(s.w - b);
            s.p0 = g.d - b;
        }
        s.len = q;
        v = 1.0f;
        j = wr(s.w - s.from);            /* (what is kept) */
        if (!first && kind != KP_RUSH) {
            const int32_t all = s.rec ? N : j - 4 * FD - 4;   /* (the tempo turned down, a beat can be longer than what was kept: that, then silence, not the old sound after it) */
            const int hush = s.e < 0.001f;
            const float was = s.e;
            int32_t h;
            float m = 1.0f;
            s.e = 1.0f;
            s.de = 0.0f;
#if HAS(14)
            if (kind == KP_RUP) {
                /* (each repeat higher: a quarter of a semitone at 0, one at 50, four at 100; never past what is written) */
                h = (s.run - e + q / 2) / q; /* (which repeat, the same in all its parts) */
                m = (all < (int32_t)spb ? (float)all : spb) / (float)q;
                t = brk_exp2f_c(4.0f * amt - 2.0f) * (float)h;
                t = brk_exp2f_c((t < 24.0f ? t : 24.0f) * (1.0f / 12.0f));
                m = m < (float)h + 0.9f ? m : (float)h + 0.9f;
                v = t < m ? t : m;
                s.e = brk_exp2f_c((v - 1.0f) * -0.17f);   /* (its lows go, its highs don't: 1 dB an octave taken off) */
                if (m < 1.5f)            /* (a beat: all there is of it, so the higher the shorter, and silence up to the next) */
                    v = t < 2.0f ? t : 2.0f;
            }
#endif
            h = (int32_t)((float)(all < q ? all : q) / v) - FD;
            if (m < 1.5f && (h < q - 2 * FD || all < q)) {
                h = h < q - 2 * FD ? h : q - 2 * FD - 8;
                if (e < h)
                    s.left = h - e;
                else if (!hush) {
                    e = h;               /* (from the level it has, wherever the tempo put it) */
                    s.left = FD;
                    s.e = was;
                    s.de = was / (float)-FD;
                } else
                    s.e = 0.0f;
                e = (int32_t)((float)e * v);
            }
            if (hush && s.e > 0.0f) {    /* (out of the silence, in half a millisecond) */
                s.left = 24;
                s.de = s.e / 24.0f;
                s.e = 0.0f;
            }
        }
        /* (on the 1, a sample or two past what is written yet: what comes in, not what was there before) */
        if (s.rec && !first && e >= j && e < j + 64)
            e = j - 1;
        if (!first || !s.live)           /* (once, so that the seam is from what sounded) */
            go(s.from + e, v);
        if (s.de > 0.0f)
            s.xf = 0;                    /* (out of the silence: nothing under it) */
#if HAS(2)
        t = amt * (1.0f - (float)s.land / (float)(s.way + 1));   /* (how far along) */
        if (kind == KP_RUSH) {
            s.hp = t > 0.1f ? 0.0043f * brk_exp2f_c(7.0f * t) : 0.0f;   /* (30 Hz up to 3.8 kHz) */
            s.sat = t > 0.25f ? 1.0f : 4.0f * t;
            s.e = 1.0f + 0.5f * s.sat;   /* (the lows gone, the rest comes up: a build doesn't fall away) */
        }
#endif
        break;
#if HAS(3)
    case KP_MIRROR:                      /* forwards, backwards: two halves */
        amt *= 2.0f - amt;
        if (e < q / 2 - 32 || s.ok + 64 < e) {   /* (TIME turned: the way there not heard, what comes in up to the next) */
            if (!first && !s.live) {
                go(s.w, 1.0f);
                s.b = (float)wr((int32_t)s.b + 1);
                s.bv = 0.0f;             /* (the way back ends on the first sample of the way there: held, no further) */
            }
            s.jump |= s.live;            /* (the way there, twice on end) */
            s.live = s.rec = 1u;
            s.de = -2.0f * amt / (float)q;
            s.e = 1.0f + s.de * (float)(e < q / 2 - 32 ? e : 0);
            s.left = (e < q / 2 - 32 ? q / 2 : q) - e + sh;
        } else {
            j = e > q / 2 ? 2 * (e - q / 2) : 0;
            go(s.w - 1 - j, -1.0f);
            j = s.ok - j;                /* (the tempo turned: never past the first sample of the way there) */
            if (s.left > j + 2)
                s.left = j;
            s.left -= 3;                 /* (never as far as the sample or two before the hit) */
            if (!first)
                s.xf = 0;                /* (it turns round on the spot) */
            s.de = 2.0f * amt / (float)q;
            s.e = 1.0f - s.de * (float)(q - e);
            s.rec = 0u;
        }
        break;
#endif
#if HAS(4)
    case KP_HALF:
        go(s.w - e + e / 2 - 2, 0.5f);
        break;
#endif
#if HAS(7)
    case KP_FALL:                        /* each 16th on its time, slower than the last */
        t = (float)s.run / (float)span(KP_48[s.key >> 16 & 15u], spb);
        go(s.w - 2, brk_exp2f_c(-(1.0f + amt) * (t < 1.0f ? t : 1.0f)));
        break;
#endif
#if HAS(8)
    case KP_STRETCH:                     /* the beat's first quarter by grains, each heard four times on the way */
        if (first || !j)
            s.from = wr(s.w - d);
        go(s.from + j * q / 4 + e, 1.0f);   /* (its first: what comes in, as it is written) */
        break;
#endif
#if HAS(5)
    case KP_REVERSE:                     /* in its place: a sample read, what comes in written there; one way, then back */
        if (first) {
            s.turn = e;                  /* (late: what came since the unit began is to be turned round, below) */
            s.from = s.w - e;
            s.a = (float)wr(s.from - 1 - e);
            s.dir = -1;
        } else {
            s.a = (float)wr((int32_t)s.a - s.dir);
            s.dir = -s.dir;
        }
        s.rec = 0u;
        break;
#endif
#if HAS(6)
    case KP_THROW:                       /* (ECHO under what plays, which goes on into it) */
    case KP_ECHO:                        /* what was just heard goes round, quieter; over a REPEAT, its loop */
        if (!first && s.len == s.way && (q - s.way) * 8 < q) {   /* (the tempo turned, not K3: the same round, a longer beat ends in silence) */
            for (j = ln[wr(s.from + s.len - 1)]; s.len < q; s.len++) {
                j = j * 15 / 16;
                ln[wr(s.from + s.len)] = (int16_t)j;
            }
            s.len = q;
        } else if (first || (s.way && q != s.way)) {
            int32_t b = span(48u, spb);
            s.len = q;                   /* (it writes no more: what came just before the press) */
            if (first || wr(s.w - s.from) < q) {
                j = !first || kind != KP_ECHO ? q : d >= q && s.ok >= d + 4 ? d : d < q / 2 && s.ok > d + b ? d + b : q;   /* ECHO: the beat's first piece, the
                                          * one with the hit in it: this beat's if it was heard, or the last one's */
                s.from = wr(s.w - j);
                s.p0 = d - j;
            }
        }
        s.way = q;
        e = kind == KP_ECHO && s.len == q && (first || KP_48[s.key >> 16 & 15u] != 36u) ? (d - s.p0) % q : 0;   /* (where it falls in the beat; 3/16 goes round on its own) */
        e = e < FD || q - e < FD ? 0 : e;
        s.left = s.len - e;
        s.a = (float)wr(s.from + e);
        if (first)
            echo_on(spb);
        s.k = echo_k(s.len, spb, &t);
        break;
#endif
#if HAS(13)
    case KP_HOLD:                        /* what was just heard, back and forth */
        if (first) {
            s.len = s.ok - 4;
            s.a = (float)wr(s.w - 1);
        }
        if (s.v > 0.0f)                  /* (its time turned: from its end alone, no jump) */
            s.way = q < s.len ? q : s.len;
        s.v = -s.v;
        s.left = s.way;
        s.live = s.rec = 0u;
        break;
#endif
#if HAS(11)
    case KP_SCRATCH: {                   /* the beat before's hit under a hand, there and back in q: at its fastest on the hit, both ways */
        float V = 1.0f + 3.0f * amt, x;
        if (first) {
            int32_t o = hit_ago(spb);
            o = o < s.ok ? o : s.ok;
            s.from = wr(s.w - o);
            s.k = (float)(o - 8) * 4.0f; /* (as far as it was heard) */
        }
        x = s.k / (float)q;
        V = V < x ? V : x;
        s.dv = -2.0f * V / (float)q;
        x = (float)e;
        t = s.a;
        s.a = (float)s.from + (V + 0.5f * s.dv * x) * x;
        s.a -= s.a >= (float)N ? (float)N : 0.0f;
        t = brk_fabsf(s.a - t);
        if (!first && t > 24.0f && t < (float)N - 24.0f)
            s.jump = 1u;                 /* (the tempo turned: not back on the hit when the beat came) */
        s.v = V + s.dv * x;
        s.live = s.rec = 0u;
        s.spin = 1u;
        break;
    }
#endif
#if HAS(10)
    case KP_SPIN: {                      /* thrown back, slower and slower, till it lands (its one piece) */
        float l = (float)s.land, m = (float)s.ok - 600.0f;
        m = (m < 2.0f * l ? m : 2.0f * l) / l;
        go(s.w - 3, -2.0f * m);          /* (between four samples: the last must be written) */
        s.dv = 2.0f * m / l;
        s.rec = 0u;
        s.spin = 1u;
        s.left = 1 << 30;
        break;
    }
#endif
    default:
        break;
    }
    if (s.left < 1)
        s.left = 1;
}
/* over on the 1 (LANDS) */
BRK_COLD static void landing(uint32_t w, float spb)
{
    uint32_t kind = w & 255u;
    if (IN(LANDS) && !(w & (uint32_t)KP_STAY << 16)) {
        s.land = span(192u, spb) - span(s.ix % 16u * 12u, spb) - s.since;
        if (s.land < (int32_t)BRK_SR * 7 / 100)   /* (pressed just before the 1: it counts for the bar that comes) */
            s.land += span(192u, spb);
    }
}
/* RUSH: K3 turned under the finger: to the end of the bar, the half, the quarter it is in now */
BRK_COLD static void other_way(uint32_t w, float spb)
{
    int32_t b = span(48u, spb), k = wr(s.w - s.from);
    grid_t g;
    grid(w, spb, &g);
    s.way = g.q;
    s.land = g.q - g.d % g.q;
    if (s.land < (int32_t)BRK_SR * 7 / 100)
        s.land += g.q;
    k = k < b ? k : b;                   /* (longer: its pieces too, as far as was kept) */
    s.len = s.len > k ? s.len : k;
}
/* the transport stopped with everything hidden (ECHO): what still sounds under it, l and r before it: 1 it has died away, 2 a hand plays something, 0 not yet */
BRK_COLD static uint32_t under(const float *l, const float *r, uint32_t n)
{
    float p = 0.0f, was = s.pk;
    uint32_t i;
    for (i = 0; i < n; i++) {
        float x = brk_fabsf(l[i] + r[i]) * 0.5f;
        p = x > p ? x : p;
    }
    s.pk = p > was * 0.9f ? p : was * 0.9f;   /* (held some 40 ms: a sub's half wave is no hit) */
    return p > 0.02f && p > was * 1.6f ? 2u : s.pk < 0.003f;
}
/* a key: is it time? Where in its unit the finger falls; near the end of a piece, the next one's. loop: over a REPEAT, whose loop goes on, at once */
BRK_COLD static void key(uint32_t w, float spb, uint32_t now, uint32_t loop)
{
    uint32_t kind = w & 255u, way = IN(B(KP_RUSH) | B(KP_SPIN));
    int32_t e, b, b4, near, need;
    grid_t g;
    grid(w, spb, &g);
    e = g.d % g.q;
    b = RP(kind) ? g.d % span(48u, spb) : 0;
    b4 = IN(B(KP_RUSH)) ? rush_q(g.q, spb) : g.q;
    near = b4;
    near = near / 2 < (int32_t)BRK_SR * 7 / 100 ? near / 2 : (int32_t)BRK_SR * 7 / 100;
    if (kind == KP_SPIN && g.q - e < g.q * 3 / 8)
        e -= g.q;                        /* (too short a way: to the next) */
    need = IN(B(KP_STRETCH)) ? g.d : IN(B(KP_RUSH)) ? e % b4 : kind == KP_SPIN ? 4000 : e;
    if (IN(B(KP_REVERSE) | B(KP_HOLD)))
        need += g.q;
    if (kind == KP_SCRATCH)
        need = hit_ago(spb);
    if (kind == KP_ECHO)
        need = g.q;
    if (kind == KP_HALF)
        need = e / 2 + 4;                /* (it is read from half as far) */
    if (kind == KP_MIRROR && s.old && s.ok < e && e < (int32_t)BRK_SR * 7 / 100)
        s.ok = e + 4;                    /* (a little late: the piece's first moments are in the line, whatever it was hearing; not if another effect had it) */
    if (RP(kind) && s.ok < need + 4 && now)
        need = -4;                       /* (it has heard nothing yet: the piece that begins on this 16th) */
    else if (RP(kind) && !loop && (float)b > 0.84f * spb)
        return;                          /* (just before a beat: its hit, not the end of the tail before it) */
    else if (g.n && kind != KP_ECHO && !(b && LATE(b)) && b4 - e % b4 < near && (!loop || way))
        return;
    if (s.ok < need + 4 && !loop)
        return;
    s.seen = s.key = w;
    s.end = s.live = s.spin = s.thr = s.did = 0u;
    s.pk = 1.0f;
    top_of(w);
    s.e = 1.0f;
    s.de = 0.0f;
    s.dir = 2;
    s.turn = 0;
    s.dv = s.hp = s.z1 = s.z2 = s.env = s.df = 0.0f;
    s.sat = kind == KP_HALF ? 1.0f : 0.0f;   /* (an octave down, half of it is under what is heard: it bites instead) */
    s.loop = loop && IN(B(KP_REVERSE) | B(KP_HALF) | B(KP_MIRROR)) ? s.len : 0;
    if (!loop) {
        s.rec = 1u;
        s.g = 0.0f;
        s.v = 1.0f;
        s.a = (float)s.w;
        s.xf = s.run = 0;
    }
    s.way = g.q;
    s.land = way ? g.q - e : 1 << 30;
    landing(w, spb);
    piece(spb);
}
/* nothing held: it hears */
static __attribute__((noinline)) void hear(const float *l, const float *r, int32_t n)
{
    int32_t i, w = s.w;
    for (i = 0; i < n; i++) {
        ln[w] = i16((l[i] + r[i]) * 8192.0f);
        if (++w >= N)
            w = 0;
    }
    s.w = w;
}
/* the block up to the next thing that happens */
static __attribute__((noinline)) void seg(float *l, float *r, int32_t n)
{
    int32_t i, w = s.w;
    const float up = 1.0f / 16384.0f, NF = (float)N;
    const float top = s.end || !s.key ? 0.0f : s.top, st = s.end || !s.key ? 1.0f / (float)FO : 1.0f / 64.0f;   /* (its share, and how fast) */
    float g = s.g;
#if HAS(5) || HAS(6)
    if (s.dir != 2) {                    /* REVERSE, ECHO: read and written in one place */
        const int32_t dir = s.dir ? s.dir : 1, rev = s.dir != 0;
        const float k = s.k, in = 0.15f + 0.007f * (float)(s.key >> 8 & 255u), on = s.thr == 1u ? 1.0f : 0.0f, dk = DUCK_E, fr = s.dir || s.run >= s.len ? 1.0f : s.thr ? 0.0f : s.k;   /* (the first round: THROW's nothing of before the press, ECHO's an echo already) */
        const uint32_t thr = s.thr;
        float lp = s.lp, z = s.z1, z2 = s.z2, env = s.env, e = s.e;
        int32_t a = (int32_t)s.a, lf = s.left;
        for (i = 0; i < n; i++, lf--) {
            float y = (float)ln[a] * fr, x = (l[i] + r[i]) * 8192.0f, av = 0.0f;
            z += ((lf > 48 ? 1.0f : 0.0f) - z) * 0.08f;   /* (the pieces' ends rounded off, 1 ms) */
            if (!rev) {
                lp += (y - lp) * 0.45f;
                x = lp * k;
                z2 += (y - z2) * 0.018f; /* (heard without their lows, 130 Hz: the kick is gone at once, or stands clear of them) */
                y -= z2;
                if (HAS(12) && thr) {
                    float v = (l[i] + r[i]) * 0.5f;
                    e += (on - e) * 0.01f;   /* (28 Dec 2026: let go, what goes in fades, 2 ms: cut dead, a click came round) */
                    x += v * 16384.0f * in * e;
                    av = v = brk_fabsf(v);
                    env += (v - env) * (v > env ? 0.02f : 0.0006f);
                    v = 1.0f - dk * env;
                    y *= v > 0.0f ? v : 0.0f;   /* (it stands back while the music is loud, and fills its holes) */
                } else
                    y = brk_clampf(y, -15565.0f, 15565.0f);   /* (0.95: never over what the last limiter lets by) */
            }
            ln[a] = i16(x);
            a += dir;
            a = a < 0 ? a + N : a >= N ? a - N : a;
            y *= up * z;
            if (HAS(12) && thr && av + brk_fabsf(y) > 0.8f) {   /* (nor the two together: the limiter would hold the next beats down) */
                float h = brk_fabsf(l[i]), v = brk_fabsf(r[i]);
                h = 0.95f - (h > v ? h : v);
                h = h > 0.0f ? h : 0.0f;
                y = brk_clampf(y, -h, h);
            }
            if (g != top)
                g = g < top - st ? g + st : g > top + st ? g - st : top;
            l[i] += (y - (HAS(12) && thr ? 0.0f : l[i])) * g;
            r[i] += (y - (HAS(12) && thr ? 0.0f : r[i])) * g;
        }
        s.z2 = z2;
        s.env = env;
        s.e = e;
        s.a = (float)a;
        s.lp = lp;
        s.z1 = z;
        s.g = g;
        return;
    }
#endif
    {
        const float hp = s.hp, bv = s.bv, xd = s.xf ? 1.0f / (float)FD : 0.0f, dv = s.dv;
        float z1 = s.z1, z2 = s.z2, p = s.a, v = s.v, b = s.b, xs = (float)s.xf * (1.0f / (float)FD);
        const float de = s.de, sat = s.sat;
        float en = s.e, df = s.df, yl = s.yl;
        uint32_t jump = s.jump;
        const uint32_t rec = s.rec, live = s.live, spin = s.spin;
        for (i = 0; i < n; i++) {
            float x = (l[i] + r[i]) * 8192.0f, y;
            if (rec) {
                ln[w] = i16(x);
                if (++w >= N)
                    w = 0;
            }
            if (live)
                y = x;
            else {
                y = rd(p);
                p += v;
                v += dv;
                if (p < 0.0f)
                    p += NF;
                if (p >= NF)
                    p -= NF;
#if HAS(10) || HAS(11)
                if (spin) {              /* (a record's: quieter the slower it goes) */
                    float av = brk_fabsf(v);
                    y *= av > 1.0f ? 1.0f : av;
                }
#endif
            }
            if (xs > 0.0f) {
                y += (rd(b) - y) * xs;
                xs -= xd;
                b += bv;
                if (b < 0.0f)
                    b += NF;
                if (b >= NF)
                    b -= NF;
            }
#if HAS(2)
            if (hp > 0.0f) {
                z1 += (y - z1) * hp;
                y -= z1;
                z2 += (y - z2) * hp;
                y -= z2;
            }
#endif
            y *= up * en;
            en += de;
            if (sat > 0.0f) {
                x = brk_clampf(y, -1.0f, 1.0f);
                y = brk_clampf(y + sat * ((1.425f - 0.475f * x * x) * x - y), -0.95f, 0.95f);   /* (never over what the limiter lets by) */
            }
            if (jump)
                df = yl - y;
            jump = 0u;
            y += df;                     /* (from the last sample out to where it is now, in 2 ms) */
            df *= 0.96f;
            yl = y;
            if (g != top)
                g = g < top - st ? g + st : g > top + st ? g - st : top;
            l[i] += (y - l[i]) * g;
            r[i] += (y - r[i]) * g;
        }
        s.jump = 0u;
        s.df = brk_fabsf(df) < 0.0001f ? 0.0f : df;
        s.yl = yl;
        s.e = en;
        s.z1 = z1;
        s.z2 = z2;
        s.a = p;
        s.v = v;
        s.b = b;
        s.g = g;
        s.w = w;
    }
}
BRK_COLD void keep_run(float *l, float *r, uint32_t n, const uint16_t *at, const uint8_t *idx, uint32_t ne, float spb, uint32_t deaf)
{
    uint32_t e = 0u, w = p_key, over = 0u;
    const int32_t s16 = (int32_t)(spb * 0.25f);
    int32_t i = 0;
    if (!N)
        return;
    if (!w)
        s.seen = s.did = 0u;
    if (w && s.seen && !s.key && !((w ^ s.seen) >> 24))
        s.seen = w;                      /* (over, its knobs turned under the finger: not again till it is pressed again) */
    if (deaf & 2u && s.key && !s.thr) {  /* (STOP: what goes round stops too) */
        over = (s.key & 255u) == KP_ECHO;
        if (over && !s.off) {            /* (it hides what still sounds: it goes on, let go or not, till it has died away: it would come back. No 1 to end on) */
            s.land = (int32_t)BRK_SR * 4;
            s.pk = 1.0f;
        }
        over = over ? under(l, r, n) : 2u;
        s.end |= over > 1u || (over && !w);   /* (an echo held dies away by itself) */
        over = 0u;
    }
    if (s.off > (deaf & 2u)) {           /* (PLAY: the silence before it is nobody's past, and an echo held begins again) */
        s.seen = s.did = 0u;             /* (a key held since before: it begins now) */
        s.ok = 4;
        s.end = 1u;
    }
    s.off = deaf & 2u;
    if (s.key && spb != s.spb) {         /* (another tempo: what ends on a beat still does) */
        float k = spb / s.spb;
        s.p0 = (int32_t)((float)s.p0 * k + 0.5f);   /* (and what goes round stays on its beat) */
        if (s.land < 1 << 30)
            s.land = (int32_t)((float)s.land * k + 0.5f);
        if ((s.key & 255u) == KP_RUSH)
            s.way = (int32_t)((float)s.way * k + 0.5f);
    }
    s.spb = spb;
#if HAS(5)
    for (i = 0; i < 1024 && s.turn > 0; i++) {   /* (REVERSE pressed late: 1,024 samples a block, long before its head comes back there) */
        s.turn--;
        ln[wr(s.from - 1 - s.turn)] = ln[wr(s.from + s.turn)];
    }
    i = 0;
#endif
    if (s.key && w && !s.end && !((w ^ s.key) & 255u)) {
        if ((w ^ s.key) & 0x7F0000u && (s.key & 255u) == KP_RUSH && !s.off)
            other_way(w, spb);
        if ((w ^ s.key) >> 23 && (w & 255u) != KP_RUSH && (w & 255u) != KP_SPIN) {   /* (pressed again before it had died, or latched: its own end, not the last one's) */
            s.land = 1 << 30;
            landing(w, spb);
        }
        s.key = s.seen = w, s.thr = s.thr != 0u, top_of(w);   /* (turned under the finger, or another key of the same: from the next piece, with what is kept) */
    }
    over = !s.end && !s.live && w != s.key && KOVER >> (w & 255u) & 1u && ((s.key & 255u) == KP_REPEAT || (s.key && s.loop && (w & 255u) != KP_ECHO));
    if (over && !s.xf) {                 /* (over a REPEAT: its loop is what plays that way, from here; not inside a seam) */
#if HAS(6)
        if ((w & 255u) == KP_ECHO) {     /* (it goes round, quieter) */
            s.key = s.seen = w;
            s.way = 0;
            echo_on(spb);
            landing(w, spb);
        } else
#endif
            key(w, spb, 0u, 1u);
    }
    while (i < (int32_t)n) {
        int32_t m = (int32_t)n - i;
        const uint32_t kind = s.key & 255u, now = e < ne && (int32_t)at[e] <= i;
        if (now) {
            uint32_t x = idx[e++];
            if (!(x & 1u) || ((s.ix + 1u) & 63u) != x) {   /* (SWING moves the odd 16ths: the even ones count) */
                s.ix = x;
                s.since = 0;
            }
            if (!(RP(kind) && s.de > 0.0f) && ((s.left < 64 && !IN(B(KP_ECHO) | B(KP_THROW) | B(KP_HOLD))) || ((RP(kind) || s.loop) && !(x & 15u) && !s.xf)))
                s.left = 0;              /* (the pattern's 16ths, to the sample; a bar begins the loop again; a rise out of the silence goes to its end) */
        }
        if (e < ne && (int32_t)at[e] - i < m)
            m = (int32_t)at[e] - i;
        if (s.key && s.end && s.g <= 0.0f) {
            s.key = 0u;
            if (!s.rec)
                s.ok = 0;                /* (it had stopped hearing: from here again) */
            s.dir = 2;
        }
        if (HAS(12) && s.thr && !w) {               /* THROW let go: nothing more goes in, it rings on; another key: at once */
            if (s.thr == 1u)
{
                float t;
                echo_k(s.len, spb, &t);
                s.land = (int32_t)((float)(s.len * (8 + (int32_t)(s.key >> 8 & 255u) / 4)) / t);
            }
            s.thr = 2u;
        } else if (s.key && w != s.key && !s.end && !over) {   /* let go: at once early in a 16th, else so that the next one is the pattern's; another key: at once */
            int32_t u = s.since % s16, o = s16 - FO - 2 - u;
            if (!w && s.off && (s.key & 255u) == KP_ECHO)
                ;                        /* (stopped: above) */
            else if (w || s.g < s.top || u < s16 / 2 || o <= 0)
                s.end = 1u;
            else if (o < m)
                m = o;
        }
        if (w && w != s.seen && !s.key && !(deaf & ((w & 255u) == KP_ECHO ? 1u : 3u)))
            key(w, spb, now, 0u);
        if (s.key && !s.end) {
            int32_t o = s.land - FO;     /* (some end by themselves, on the pattern's next beat, half or bar) */
            if (o <= 0)
                s.end = s.did = 1u;
            else {
                m = o < m ? o : m;
                if (s.left <= 0)
                    piece(spb);
                m = s.left < m ? s.left : m;
                if (!s.dir && s.run < s.len && s.len - s.run < m)
                    m = s.len - s.run;   /* (an echo's first round is quieter as it is heard, seg's fr: to the sample) */
            }
            if (s.rec && (s.loop || (B(KP_REPEAT) | B(KP_RUP) | B(KP_RUSH)) >> (s.key & 255u) & 1u)) {   /* (a beat of it or its piece, and a seam two octaves up, no more;
                                          * 28 Dec 2026: never over the 4 ms before it, which the seams of what goes backwards read) */
                int32_t need = (s.len > (int32_t)spb ? s.len : (int32_t)spb) + 4 * FD + 4, j = wr(s.w - s.from);
                need = need > j + s.xf ? need : j + s.xf;   /* (the tempo turned up, a beat is shorter: a seam begun goes to its end) */
                need = (need < N - 8 - 2 * FD ? need : N - 8 - 2 * FD) - j;
                if (need <= 0)
                    s.rec = 0u;
                else
                    m = need < m ? need : m;
            }
        }
        if (s.key && s.end && s.dir == 2 && s.v < 0.0f && !s.dv) {   /* (28 Dec 2026: REV TAIL let go as its way back ends: it stays on that sample) */
            if (s.left > 0)
                m = s.left < m ? s.left : m;
            else
                s.v = 0.0f;
        }
        if (s.key || s.g > 0.0f)
            seg(l + i, r + i, m);
        else if (!(deaf & 1u))           /* (an echo has the line: the clock alone) */
            hear(l + i, r + i, m);
        i += m;
        s.since += s.since < 1 << 24 ? m : 0;
        if (s.key) {
            s.run += m;
            s.land -= s.land < 1 << 30 ? m : 0;
            s.left -= m;
            s.xf = s.xf > m ? s.xf - m : 0;
        }
        s.ok = s.ok + m > N ? N : s.ok + m;
        if (deaf & 1u || (s.key && !s.rec))
            s.ok = s.old = 0;
    }
}
#endif
