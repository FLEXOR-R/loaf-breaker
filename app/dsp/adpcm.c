/* SPDX-License-Identifier: MPL-2.0 */
/* IMA ADPCM decoder (adpcm.h), from the IMA/DVI ADPCM recommendation (1992). */
#include "adpcm.h"
#if LB_BHIT
#include "brk_math.h"
#endif

static const int8_t INDEX_ADJ[16] = {-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8};
static const int16_t STEP[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97,
    107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
    876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871,
    5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623,
    27086, 29794, 32767};

static inline int16_t nibble(adpcm_state_t *st, uint32_t code)
{
    int32_t step = STEP[st->index], diff = step >> 3, p = st->pred, idx = (int32_t)st->index + INDEX_ADJ[code];
    if (code & 4u)
        diff += step;
    if (code & 2u)
        diff += step >> 1;
    if (code & 1u)
        diff += step >> 2;
    p += (code & 8u) ? -diff : diff;
    st->pred = (int16_t)(p > 32767 ? 32767 : p < -32768 ? -32768 : p);
    st->index = (uint8_t)(idx < 0 ? 0 : idx > 88 ? 88 : idx);
    return st->pred;
}

void adpcm_decode(adpcm_state_t *st, const uint8_t *src, int16_t *dst, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++)
        dst[i] = nibble(st, (i & 1u) ? (uint32_t)(src[i >> 1] >> 4) : (uint32_t)(src[i >> 1] & 15u));
}

int16_t adpcm_at(adpcm_state_t *st, const uint8_t *src, uint32_t i)
{
    return nibble(st, (i & 1u) ? (uint32_t)(src[i >> 1] >> 4) : (uint32_t)(src[i >> 1] & 15u));
}

#if LB_BHIT
BRK_COLD void adpcm_put(adpcm_state_t *st, uint8_t *dst, uint32_t i, int32_t x)
{
    int32_t step = STEP[st->index], d = x - st->pred;
    uint32_t c = 0u, k;
    if (d < 0) {
        c = 8u;
        d = -d;
    }
    for (k = 4u; k; k >>= 1, step >>= 1)
        if (d >= step) {
            c |= k;
            d -= step;
        }
    dst[i >> 1] = (uint8_t)(i & 1u ? (dst[i >> 1] & 15u) | c << 4 : c);
    (void)nibble(st, c);
}
#endif

/* (17 Dec 2026) adpcm_read's plain loop: the state in registers, the clamps as the FM-1's compiler likes them (smin / smax, the index
 * never under -1: its sign as a mask), the same arithmetic as nibble's (pi32v2: 34 instructions a sample; adpcm_decode 41) */
static void rd_plain(adpcm_reader_t *g, int16_t *dst, uint32_t n)
{
    int32_t pr = g->s[0], ix = g->index;
    const uint8_t *p = g->p;
    uint32_t m = g->x;
    do {
        int32_t st = STEP[ix], df = st >> 3;
        uint32_t c = *p;
        if (m) {
            c >>= 4;
            p++;
        } else
            c &= 15u;
        m ^= 1u;
        if (c & 4u)
            df += st;
        if (c & 2u)
            df += st >> 1;
        if (c & 1u)
            df += st >> 2;
        pr += (c & 8u) ? -df : df;
        pr = pr > 32767 ? 32767 : pr;
        pr = pr < -32768 ? -32768 : pr;
        ix += INDEX_ADJ[c];
        ix &= ~(ix >> 31);               /* (0 when -1, its only value under 0) */
        ix = ix > 88 ? 88 : ix;
        *dst++ = (int16_t)pr;
    } while (--n);
    g->s[0] = (int16_t)pr;
    g->index = (uint8_t)ix;
    g->x = m;
    g->p = p;
}
/* (26 Dec 2026) and the coded one's (tools/prep_breaks.py CODED tells the whole of it, and writes with the same whole numbers: any change
 * here is one there). Sums and products as uint32_t: they wrap the same on every machine. pi32v2: 178 instructions a sample, 21 of them
 * beside another; the main loop's alone (a break change, 12,288 samples a frame: app.c GL_CHUNK), never the audio's */
static const int16_t NOWHERE[16];        /* (a bar's first samples: no place, no moves) */
static __attribute__((noinline)) void rd_coded(adpcm_reader_t *g, const uint8_t *tab, int16_t *dst, uint32_t n)
{
    uint32_t w0 = (uint32_t)g->w[0], w1 = (uint32_t)g->w[1], w2 = (uint32_t)g->w[2], w3 = (uint32_t)g->w[3], w4 = (uint32_t)g->w[4];
    uint32_t w5 = (uint32_t)g->w[5], x = g->x, lag = g->lag, left = g->left;
    int32_t pr = g->s[0], d0 = pr - g->s[1], d1 = g->s[1] - g->s[2], q0 = g->q[0], q1 = g->q[1], ix = g->index, er = g->err;
    const uint16_t *p = (const uint16_t *)(const void *)g->p;
    while (n) {
        const int16_t *f;
        int32_t a, b;
        uint32_t k;
        if (!left) {                     /* (a run begins: its samples, its place) */
            left = *p++;
            lag = *p++;
        }
        k = n < left ? n : left;
        n -= k;
        left -= k;
        f = lag ? dst - lag : NOWHERE + 2;
        a = f[0] - f[-1];                /* (the place's move there, the one before it b, the one after c) */
        b = f[-1] - f[-2];
        do {
            int32_t st = STEP[ix], df = st >> 3, q = 1, c = f[1] - f[0], e, r, m;
            const uint8_t *t;
            uint32_t v = x & 255u, lo;
            f++;
            /* the guess, 1.5 steps at most, then r: in 56ths of a step */
            e = (int32_t)(w0 * (uint32_t)d0 + w1 * (uint32_t)d1 + w2 * (uint32_t)pr + w3 * (uint32_t)a + w4 * (uint32_t)c + w5 * (uint32_t)b) >> 14;
            m = st + (st >> 1);
            e = e > m ? m : e;
            e = e < -m ? -m : e;
            r = (e * STEP[88 - ix]) >> 12;
            m = r >> 31;
            /* the odds: 16 bytes, by the guess's size (12) and how the last ones did (4) */
            e = er >> 5;
            e = e > 3 ? 3 : e;
            t = tab + (((r ^ m) - m) * 2 & ~15) + e * 192;
            /* the nibble, its sign the guess's when it is under 8 */
            if (v >= t[8]) {
                t += 8;
                m = ~m;
            }
            if (v >= t[4]) {
                t += 4;
                df += st;
                q += 8;
            }
            if (v >= t[2]) {
                t += 2;
                df += st >> 1;
                q += 4;
            }
            if (v >= t[1]) {
                t++;
                df += st >> 2;
                q += 2;
            }
            lo = t[0];
            x = (uint32_t)(uint8_t)(t[1] - lo) * (x >> 8) + v - lo;
            if (x < 65536u)
                x = x << 16 | *p++;
            ix += q > 8 ? q - 7 : -1;
            ix &= ~(ix >> 31);
            ix = ix > 88 ? 88 : ix;
            /* what it was over the guess: the weights learn */
            q = (q ^ m) - m;
            r = 7 * q - r;
            er += ((r < 0 ? -r : r) * 4 - er) >> 5;
            w0 += (uint32_t)(r * q0);
            w1 += (uint32_t)(r * q1);
            e = pr >> 31;
            w2 += (uint32_t)((r ^ e) - e);
            r *= 4;
            e = a >> 31;
            w3 += (uint32_t)((r ^ e) - e);
            e = c >> 31;
            w4 += (uint32_t)((r ^ e) - e);
            e = b >> 31;
            w5 += (uint32_t)((r ^ e) - e);
            b = a;
            a = c;
            q1 = q0;
            q0 = q;
            d1 = d0;
            d0 = pr;
            pr += (df ^ m) - m;
            pr = pr > 32767 ? 32767 : pr;
            pr = pr < -32768 ? -32768 : pr;
            d0 = pr - d0;
            *dst++ = (int16_t)pr;
        } while (--k);
    }
    g->w[0] = (int16_t)w0;
    g->w[1] = (int16_t)w1;
    g->w[2] = (int16_t)w2;
    g->w[3] = (int16_t)w3;
    g->w[4] = (int16_t)w4;
    g->w[5] = (int16_t)w5;
    g->x = x;
    g->lag = (uint16_t)lag;
    g->left = (uint16_t)left;
    g->s[0] = (int16_t)pr;
    g->s[1] = (int16_t)(pr -= d0);
    g->s[2] = (int16_t)(pr - d1);
    g->q[0] = (int8_t)q0;
    g->q[1] = (int8_t)q1;
    g->index = (uint8_t)ix;
    g->err = (int16_t)er;
    g->p = (const uint8_t *)p;
}
void adpcm_read(adpcm_reader_t *r, const uint8_t *tab, int16_t *dst, uint32_t n)
{
    int16_t tmp[32];
    if (dst) {
        if (r->x > 1u)
            rd_coded(r, tab, dst, n);
        else if (n)
            rd_plain(r, dst, n);
        return;
    }
    while (n) {                          /* (decoded and let go: 32 at a time) */
        uint32_t k = n < 32u ? n : 32u;
        rd_plain(r, tmp, k);
        n -= k;
    }
}
