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
static void rd_plain(adpcm_reader_t *g, uint32_t n)
{
    int32_t pr = g->s[0], ix = g->index;
    int16_t *d = g->d;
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
        *d++ = (int16_t)pr;
    } while (--n);
    g->s[0] = pr;
    g->index = (uint8_t)ix;
    g->x = m;
    g->p = p;
    g->d = d;
}
/* (27 Dec 2026) and the coded one's (tools/prep_breaks.py CODED tells the whole of it, and writes with the same whole numbers: any change
 * here is one there and in tools/alike.c). Sums and products as uint32_t: they wrap the same on every machine. pi32v2: 252 instructions a
 * sample, one of them a division, 29 beside another (26 Dec: 178, 22); the main loop's alone (a break change, 12,288 samples a frame: app.c GL_CHUNK), never the audio's.
 * ADPCM_CURVE: how far under a place a sample falls, in 4096ths (32 of them left out, 2 for each cell of its own), 16 steps of it for the error to expect */
const uint16_t ADPCM_CURVE[129] = {
    0, 7, 8, 8, 9, 10, 11, 13, 15, 16, 19, 22, 23, 26, 29, 34, 38, 42, 46, 49, 58, 64, 72, 79, 89, 97, 106, 118, 136, 149, 164, 181, 198, 219, 241,
    264, 295, 320, 350, 384, 416, 449, 492, 537, 585, 630, 678, 736, 792, 850, 917, 979, 1047, 1115, 1194, 1261, 1336, 1417, 1503, 1589, 1668, 1760,
    1842, 1922, 2032, 2142, 2222, 2304, 2396, 2475, 2561, 2647, 2728, 2803, 2870, 2949, 3017, 3085, 3147, 3214, 3272, 3328, 3386, 3434, 3479, 3527,
    3572, 3615, 3648, 3680, 3714, 3744, 3769, 3800, 3823, 3845, 3866, 3883, 3900, 3915, 3928, 3946, 3958, 3967, 3975, 3985, 3992, 4000, 4006, 4015,
    4018, 4022, 4026, 4030, 4035, 4038, 4041, 4042, 4045, 4048, 4049, 4051, 4053, 4054, 4055, 4056, 4056, 4057, 4064};
#define TRY(k, by)                       /* (v from this bound on? then its half of the cells, else the other; t: the next bound's place) */ \
    z = t >> 19;                                                                                                                            \
    z = z > 0 ? z : 0;                                                                                                                      \
    z = z < 128 ? z : 128;                                                                                                                  \
    r = ADPCM_CURVE[z] + q + (k);                                                                                                                 \
    if (v >= r) {                                                                                                                           \
        lo = r;                                                                                                                             \
        q += (k);                                                                                                                           \
        t += (by);                                                                                                                          \
    } else {                                                                                                                                \
        hi = r;                                                                                                                             \
        t -= (by);                                                                                                                          \
    }
static __attribute__((noinline)) void rd_coded(adpcm_reader_t *g, uint32_t n)   /* n: no further than g->hi */
{
    uint32_t w0 = (uint32_t)g->w[0], w1 = (uint32_t)g->w[1], w2 = (uint32_t)g->w[2], w3 = (uint32_t)g->w[3], w4 = (uint32_t)g->w[4];
    uint32_t w5 = (uint32_t)g->w[5], w6 = (uint32_t)g->w[6], x = g->x;
    int32_t pr = g->s[0], d0 = g->s[1], d1 = g->s[2], q0 = g->q[0], q1 = g->q[1], ix = g->index, e1 = g->e1, e2 = g->e2;
    const uint16_t *p = (const uint16_t *)(const void *)g->p;
    int16_t *d = g->d;
    while (n) {
        int16_t *f;
        int32_t s[4], a, b, bb, i;
        uint32_t k = g->left;
        if (!k) {                        /* (a run begins: its samples, its place) */
            k = ((x & 255u) + 1u) * 32u;
            x >>= 8;
            if (x < 65536u)
                x = x << 16 | *p++;
            g->lag = *p++;
        }
        g->left = (uint16_t)k;
        /* f: the place's next sample; the turn at hi, as the writing's */
        f = d + 1 - g->lag;
        f = f < g->lo ? f + (g->hi - g->lo) : f >= g->hi ? g->lo : f;
        k = k < n ? k : n;
        k = k < (uint32_t)(g->hi - f) ? k : (uint32_t)(g->hi - f);
        for (i = 0; i < 4; i++) {
            const int16_t *t = f - 1 - i;
            t = t < g->lo ? t + (g->hi - g->lo) : t;
            s[i] = g->lag ? *t : 0;
        }
        if (!g->lag)                     /* (the first: no place, nothing there yet) */
            for (i = 0; i < (int32_t)k; i++)
                f[i] = 0;
        i = s[0];
        a = i - s[1];                    /* (its move there, the one before it b, the one before that bb, the one after c) */
        b = s[1] - s[2];
        bb = s[2] - s[3];
        n -= k;
        g->left = (uint16_t)(g->left - k);
        do {
            int32_t st = STEP[ix], df = st >> 3, c = *f - i, v = (int32_t)(x & 4095u), q = 0, lo = 0, hi = 4096, e, r, z, t, by, inv;
            i = *f++;
            /* the guess, two steps at most, and what one over the error to expect is */
            e = (int32_t)(w0 * (uint32_t)d0 + w1 * (uint32_t)d1 + w2 * (uint32_t)pr + w3 * (uint32_t)a + w4 * (uint32_t)c + w5 * (uint32_t)b +
                          w6 * (uint32_t)bb) >> 15;
            r = 2 * st;
            e = e > r ? r : e;
            e = e < -r ? -r : e;
            inv = (1 << 30) / (e1 * 3 + e2 * 8 + r);
            /* the nibble: which of the sixteen cells round the guess v is in, by halves */
            t = (64 << 19) - e * inv;
            by = st * inv >> 2;
            TRY(16, by * 4)
            TRY(8, by * 2)
            TRY(4, by)
            TRY(2, 0)
            x = (uint32_t)(hi - lo) * (x >> 12) + (uint32_t)(v - lo);
            if (x < 65536u)
                x = x << 16 | *p++;
            q -= 15;                     /* (its move, in eighths of the step) */
            r = q >> 31;
            z = (q ^ r) >> 1;
            if (z & 4)
                df += st;
            if (z & 2)
                df += st >> 1;
            if (z & 1)
                df += st >> 2;
            ix += INDEX_ADJ[z];
            ix &= ~(ix >> 31);
            ix = ix > 88 ? 88 : ix;
            d1 = d0;
            d0 = pr;
            pr += (df ^ r) - r;
            pr = pr > 32767 ? 32767 : pr;
            pr = pr < -32768 ? -32768 : pr;
            *d++ = (int16_t)pr;
            /* what it was over the guess: the errors to expect, the weights learn */
            r = d0 >> 31;
            d0 = pr - d0;
            e = d0 - e;
            z = (int32_t)((int64_t)e * inv >> 18);
            z = z > 64 ? 64 : z;
            z = z < -64 ? -64 : z;
            e = e < 0 ? -e : e;
            e1 += e - (e1 >> 5);
            e2 += e - (e2 >> 2);
            z *= 2;
            w0 += (uint32_t)(z * q0);
            w1 += (uint32_t)(z * q1 >> 1);
            w2 += (uint32_t)((z ^ r) - r);
            r = bb >> 31;
            w6 += (uint32_t)((z ^ r) - r);
            z *= 4;
            r = a >> 31;
            w3 += (uint32_t)((z ^ r) - r);
            r = c >> 31;
            w4 += (uint32_t)((z ^ r) - r);
            r = b >> 31;
            w5 += (uint32_t)((z ^ r) - r);
            bb = b;
            b = a;
            a = c;
            q1 = q0;
            q0 = q;
        } while (--k);
    }
    g->w[0] = (int32_t)w0;
    g->w[1] = (int32_t)w1;
    g->w[2] = (int32_t)w2;
    g->w[3] = (int32_t)w3;
    g->w[4] = (int32_t)w4;
    g->w[5] = (int32_t)w5;
    g->w[6] = (int32_t)w6;
    g->x = x;
    g->s[0] = pr;
    g->s[1] = d0;
    g->s[2] = d1;
    g->q[0] = (int8_t)q0;
    g->q[1] = (int8_t)q1;
    g->index = (uint8_t)ix;
    g->e1 = e1;
    g->e2 = e2;
    g->p = (const uint8_t *)p;
    g->d = d;
}
void adpcm_read(adpcm_reader_t *r, uint32_t n)
{
    while (n) {
        uint32_t k;
        if (r->d >= r->hi)
            r->d = r->lo;
        k = (uint32_t)(r->hi - r->d);
        k = k < n ? k : n;
        n -= k;
        if (r->x > 1u)
            rd_coded(r, k);
        else
            rd_plain(r, k);
    }
}
