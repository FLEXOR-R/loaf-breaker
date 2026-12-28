// SPDX-License-Identifier: MPL-2.0
/* LOAF BREAKER: the search of tools/alike.py (never in the firmware, never in a build: run by hand). For each break, the runs that make it shortest
 * once coded (tools/prep_breaks.py, CODED): from which sample on, how far back it has a place that sounds alike. The same whole numbers
 * as the coder's, tried on: BEAM ways of going on side by side, each at the price of its nibbles, GRID samples at
 * a time; at each step the place goes on, or becomes the break's own last moves, or one of the CAND places most like what comes (the sound
 * whitened, so that its highs count as much as its lows).
 *   in: how many breaks, the 129 points of the curve, then for each break its samples, a byte a nibble (32-bit numbers, little-endian)
 *   out: a line a break: FROM:BACK .., without what the coder does by itself (the first 32 samples, then its own last moves); then the curve that
 *   would make these breaks shortest, a line (alike.py --curve) */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
enum { BEAM = 32, CAND = 16, GRID = 32, BLOCK = 256, OWN = 4, FAR = 53000, BINS = 128, LEAST = 2, NW = 7 };
static const int8_t ADJ[8] = {-1, -1, -1, -1, 2, 4, 6, 8};
static const int16_t STEP[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230,
    253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327,
    3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
typedef struct {
    int n, nruns;
    uint8_t *nib;
    int16_t *x;                                   /* the samples */
    float *w;                                     /* and whitened */
    int *cand, *from, *back;                      /* CAND places a BLOCK; the runs */
} brk_t;
typedef struct { int32_t w[NW], d0, d1, q0, q1, ix, e1, e2; } model_t;
typedef struct { model_t m; float cost; int back, was; } way_t;
static float cost[BINS + 1][BINS + 1];            /* a nibble's bits, by where the curve's cell of it begins and ends */
static uint32_t count[BINS + 1][BINS + 1];

static int bin(int32_t t)
{
    t >>= 19;
    return t < 0 ? 0 : t > BINS ? BINS : t;
}
static float step(model_t *m, const brk_t *b, int i, int back, uint32_t (*h)[BINS + 1])   /* (one nibble: its bits; counted in h) */
{
    const int16_t *x = b->x, *f = x + i - back;
    int32_t st = STEP[m->ix], pr = i ? x[i - 1] : 0, v[NW] = {0}, n = b->nib[i], y = n & 8 ? 15 - n : 8 + n, q = 2 * y - 15, e, k, inv, t, dq, lo, hi, g;
    uint32_t p = 0;
    v[0] = m->d0, v[1] = m->d1, v[2] = pr;
    if (back)
        v[3] = f[0] - f[-1], v[4] = f[1] - f[0], v[5] = f[-1] - f[-2], v[6] = f[-2] - f[-3];
    for (k = 0; k < NW; k++)
        p += (uint32_t)m->w[k] * (uint32_t)v[k];
    e = (int32_t)p >> 15;
    k = 2 * st;
    e = e > k ? k : e < -k ? -k : e;
    inv = (1 << 30) / (m->e1 * 3 + m->e2 * 8 + k);
    t = (BINS / 2 << 19) - e * inv;
    dq = st * inv >> 2;
    lo = y ? bin(t + (y - 8) * dq) : 0;
    hi = y < 15 ? bin(t + (y - 7) * dq) : BINS;
    m->d1 = m->d0;
    m->d0 = x[i] - pr;
    e = m->d0 - e;
    g = (int32_t)((int64_t)e * inv >> 18);
    g = 2 * (g > 64 ? 64 : g < -64 ? -64 : g);
    e = abs(e);
    m->e1 += e - (m->e1 >> 5);
    m->e2 += e - (m->e2 >> 2);
    m->w[0] += g * m->q0;
    m->w[1] += g * m->q1 >> 1;
    for (k = 2; k < NW; k++)
        m->w[k] += (k > 2 && k < 6 ? 4 : 1) * (v[k] < 0 ? -g : g);
    m->q1 = m->q0, m->q0 = q;
    m->ix += ADJ[n & 7];
    m->ix = m->ix < 0 ? 0 : m->ix > 88 ? 88 : m->ix;
    if (h)
        h[lo][hi]++;
    return cost[lo][hi];
}
static int CURVE[BINS + 1];
static double bell[BINS];                         /* (the same, bin by bin) */
static void curve(void)                           /* the curve that makes what was counted shortest: each cell's count shared out over its bins, again and again */
{
    static double got[BINS];
    int a, z, i, turn;
    double sum, all;
    for (turn = 0; turn < 60; turn++) {
        for (i = 0; i < BINS; i++)
            got[i] = 0.01;
        for (a = 0; a <= BINS; a++)
            for (z = a + 1; z <= BINS; z++)
                if (count[a][z]) {
                    for (sum = 0, i = a; i < z; i++)
                        sum += bell[i];
                    for (i = a; i < z; i++)
                        got[i] += count[a][z] * bell[i] / sum;
                }
        for (i = 0; i < BINS; i++)
            bell[i] = got[i] + got[BINS - 1 - i];
    }
    for (all = 0, i = 0; i < BINS; i++)
        all += bell[i];
    for (sum = 0, i = 0; i <= BINS; i++) {
        CURVE[i] = (int)(sum / all * (4096 - 16 * LEAST) + 0.5);
        if (i < BINS)
            sum += bell[i];
    }
}
static void prices(void)
{
    int a, z;
    for (a = 0; a <= BINS; a++)
        for (z = a; z <= BINS; z++)
            cost[a][z] = 12 - log2f((float)(CURVE[z] - CURVE[a] + LEAST));
}
static void play(brk_t *b)                        /* the samples (dsp/adpcm.c) */
{
    int i, ix = 0, p = 0;
    for (i = 0; i < b->n; i++) {
        int c = b->nib[i], st = STEP[ix], d = (st >> 3) + (c & 4 ? st : 0) + (c & 2 ? st >> 1 : 0) + (c & 1 ? st >> 2 : 0);
        p += c & 8 ? -d : d;
        b->x[i] = (int16_t)(p = p > 32767 ? 32767 : p < -32768 ? -32768 : p);
        ix += ADJ[c & 7];
        ix = ix < 0 ? 0 : ix > 88 ? 88 : ix;
    }
}
static void whiten(brk_t *b)                      /* (what eight samples before don't tell, 1,024 at a time) */
{
    int a, i, j, k;
    for (a = 0; a < b->n; a += 1024) {
        int from = a > 256 ? a - 256 : 0, to = a + 1024 < b->n ? a + 1024 : b->n;
        double r[9], c[9] = {0}, was[9], e;
        for (j = 0; j < 9; j++)
            for (r[j] = 0, i = from + j; i < to; i++)
                r[j] += (double)b->x[i] * b->x[i - j];
        e = r[0] = r[0] * 1.0001 + 1;
        for (k = 1; k <= 8; k++) {
            double g = r[k];
            for (j = 1; j < k; j++)
                g -= c[j] * r[k - j];
            memcpy(was, c, sizeof c);
            c[k] = g /= e;
            for (j = 1; j < k; j++)
                c[j] = was[j] - g * was[k - j];
            e *= 1 - g * g;
        }
        for (i = a; i < to; i++) {
            double y = b->x[i];
            for (j = 1; j <= 8 && j <= i; j++)
                y -= c[j] * b->x[i - j];
            b->w[i] = (float)y;
        }
    }
}
static void look(brk_t *b)                        /* the places most like each BLOCK, 512 samples long and 1,536 */
{
    float *like = malloc(sizeof *like * (size_t)b->n);
    double *sum = calloc((size_t)b->n + 1, sizeof *sum);
    int k, i, o, t;
    for (i = 0; i < b->n; i++)
        sum[i + 1] = sum[i] + (double)b->w[i] * b->w[i];
    for (k = 0; k * BLOCK < b->n; k++) {
        int a = k * BLOCK, end = b->n, lo = (a > FAR ? a - FAR : 0) + 3, got = 0, wide;
        int *c = b->cand + k * CAND;
        for (wide = 0; wide < 2; wide++) {
            int len = wide ? 1536 : 512;
            len = a + len > end ? end - a : len;
            if (len < 64 || a - lo < 70)
                continue;
            for (o = lo; o <= a - 32; o++) {
                const float *p = b->w + a, *q = b->w + o;
                float s = 0;
                for (i = 0; i < len; i++)
                    s += p[i] * q[i];
                like[o] = s * s / (float)(sum[o + len] - sum[o] + 1);
            }
            for (t = 0; t < CAND / 2; t++) {
                int best = -1, j;
                float v = 0;
                for (o = lo; o <= a - 32; o++)
                    if (like[o] > v)
                        v = like[best = o];
                if (best < 0)
                    break;
                for (j = 0; j < got && c[j] != a - best; j++)
                    ;
                if (j == got)
                    c[got++] = a - best;
                like[best] = 0;
            }
        }
    }
    free(like);
    free(sum);
}
static void search(brk_t *b)
{
    static way_t now[BEAM], next[BEAM * (CAND + 2)];
    int steps = b->n / GRID + 8, g = 0, i = 0, n = 1, k, a, c;
    int *at = malloc(sizeof *at * (size_t)steps), *back = malloc(sizeof *back * (size_t)(steps * BEAM));
    uint8_t *was = malloc((size_t)(steps * BEAM));
    memset(now, 0, sizeof now);
    while (i < b->n) {
        int m = 0, e;
        const int *cd = b->cand + i / BLOCK * CAND;
        char used[BEAM * (CAND + 2)] = {0};
        way_t keep[BEAM];
        e = i + GRID;
        e = e > b->n ? b->n : e;
        for (a = 0; a < n; a++) {
            int tried[CAND + 2], nt = 0;
            for (c = -2; c < CAND; c++) {
                int l = !i ? 0 : c == -2 ? now[a].back : c == -1 ? OWN : cd[c], j;
                way_t *w;
                if (!i ? c > -2 : l < 3 || i - l - 3 < 0 || l > FAR)
                    continue;
                for (j = 0; j < nt && tried[j] != l; j++)
                    ;
                if (j < nt)
                    continue;
                tried[nt++] = l;
                w = &next[m++];
                *w = now[a];
                w->was = a;
                w->back = l;
                w->cost += l == now[a].back ? 0.0f : 24.0f;   /* (a run's three bytes) */
                for (j = i; j < e; j++)
                    w->cost += step(&w->m, b, j, l, 0);
            }
        }
        for (n = 0; n < BEAM; n++) {     /* (the best, two of a place at most) */
            int best = -1, same = 0;
            for (k = 0; k < m; k++)
                if (!used[k] && (best < 0 || next[k].cost < next[best].cost))
                    best = k;
            if (best < 0)
                break;
            used[best] = 1;
            for (k = 0; k < n; k++)
                same += keep[k].back == next[best].back;
            if (same >= 2) {
                n--;
                continue;
            }
            keep[n] = next[best];
            was[g * BEAM + n] = (uint8_t)next[best].was;
            back[g * BEAM + n] = next[best].back;
        }
        memcpy(now, keep, sizeof keep[0] * (size_t)n);
        at[g++] = i;
        i = e;
    }
    for (a = 0, k = g - 1; k >= 0; k--) {        /* (the cheapest way, from its end) */
        int w = was[k * BEAM + a];
        back[k * BEAM] = back[k * BEAM + a];
        a = w;
    }
    for (b->nruns = k = 0; k < g; k++)
        if (!k || back[k * BEAM] != b->back[b->nruns - 1]) {
            b->from[b->nruns] = at[k];
            b->back[b->nruns++] = back[k * BEAM];
        }
    free(at);
    free(back);
    free(was);
}
static uint32_t in32(void)
{
    uint32_t v = 0;
    if (fread(&v, 4, 1, stdin) != 1)
        exit(1);
    return v;
}
int main(void)
{
    int n = (int)in32(), k, i, j;
    brk_t *b = calloc((size_t)n, sizeof *b);
    for (i = 0; i <= BINS; i++)
        CURVE[i] = (int)in32();
    for (i = 0; i < BINS; i++)
        bell[i] = CURVE[i + 1] - CURVE[i] + 0.5;
    prices();
    for (k = 0; k < n; k++) {
        brk_t *s = &b[k];
        model_t m = {{0}, 0, 0, 0, 0, 0, 0, 0};
        size_t z;
        double bits = 0;
        s->n = (int)in32();
        z = (size_t)s->n;
        s->nib = malloc(z);
        s->x = calloc(z + 8, 2);
        s->w = calloc(z + 8, sizeof *s->w);
        s->cand = calloc((z / BLOCK + 1) * CAND, sizeof *s->cand);
        s->from = malloc((z / GRID + 8) * sizeof *s->from);
        s->back = malloc((z / GRID + 8) * sizeof *s->back);
        if (fread(s->nib, 1, z, stdin) != z)
            return 1;
        play(s);
        whiten(s);
        look(s);
        search(s);
        for (j = 0; j < s->nruns; j++)
            for (i = s->from[j]; i < (j + 1 < s->nruns ? s->from[j + 1] : s->n); i++)
                bits += (double)step(&m, s, i, s->back[j], count);
        for (j = 1; j < s->nruns; j++)
            if (!(s->from[j] == GRID && s->back[j] == OWN))
                printf("%d:%d ", s->from[j], s->back[j]);
        printf("\n");
        fprintf(stderr, "%d of %d: %d samples, %.0f B\n", k + 1, n, s->n, bits / 8 + 3 * s->nruns + 4);
        free(s->nib), free(s->x), free(s->w), free(s->cand), free(s->from), free(s->back);
    }
    curve();
    for (i = 0; i <= BINS; i++)
        printf("%d%s", CURVE[i], i < BINS ? ", " : "\n");
    return 0;
}
