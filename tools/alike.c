// SPDX-License-Identifier: MPL-2.0
/* LOAF BREAKER: the search of tools/alike.py (never in the firmware, never in a build: run by hand). For each break, the runs that make it shortest
 * once coded (tools/prep_breaks.py, CODED): from which sample on, how far back its own bar has a place that sounds alike. The same whole numbers
 * as the coder's, tried on: BEAM ways of going on side by side, each at the price of its nibbles in the odds of the breaks given, GRID samples at
 * a time; at each step the place goes on, or becomes the break's own last moves, or one of the CAND places most like what comes (the sound
 * whitened, so that its highs count as much as its lows).
 *   in: how many breaks, then for each its samples, its second bar's first (0: one bar), a byte a nibble (32-bit numbers, little-endian)
 *   out: a line a break: FROM:BACK .., without what the coder does by itself (a bar's first 8 samples, then its own last moves) */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
enum { BEAM = 48, CAND = 12, GRID = 64, BLOCK = 256, ROWS = 48, HEAD = 8, OWN = 4, PASSES = 4 };
static const int8_t ADJ[8] = {-1, -1, -1, -1, 2, 4, 6, 8};
static const int16_t STEP[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230,
    253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327,
    3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
typedef struct {
    int n, mid, nruns;
    uint8_t *nib;
    int16_t *x;                                   /* the samples */
    float *w;                                     /* and whitened */
    int *cand, *from, *back;                      /* CAND places a BLOCK; the runs */
} brk_t;
typedef struct { int32_t w[6], d0, d1, q0, q1, ix, er; } model_t;
typedef struct { model_t m; float cost; int back, was; } way_t;
static float cost[ROWS * 16];
static uint32_t count[ROWS * 16];

static float step(model_t *m, const brk_t *b, int i, int back, uint32_t *h)   /* (one nibble: its bits; counted in h) */
{
    const int16_t *x = b->x, *f = x + i - back;
    int32_t st = STEP[m->ix], pr = i ? x[i - 1] : 0, a = 0, c = 0, d = 0, e, r, s, z, q, row, n = b->nib[i], y;
    if (back)
        a = f[0] - f[-1], c = f[1] - f[0], d = f[-1] - f[-2];
    e = (int32_t)((uint32_t)m->w[0] * (uint32_t)m->d0 + (uint32_t)m->w[1] * (uint32_t)m->d1 + (uint32_t)m->w[2] * (uint32_t)pr + (uint32_t)m->w[3] * (uint32_t)a +
                  (uint32_t)m->w[4] * (uint32_t)c + (uint32_t)m->w[5] * (uint32_t)d) >> 14;
    z = st + (st >> 1);
    e = e > z ? z : e < -z ? -z : e;
    r = (e * STEP[88 - m->ix]) >> 12;
    z = m->er >> 5;
    row = 12 * (z > 3 ? 3 : z) + (abs(r) >> 3);
    y = row * 16 + (r < 0 ? n ^ 8 : n);
    q = (n & 7) * 2 + 1;
    q = n & 8 ? -q : q;
    r = 7 * q - r;
    m->er += (abs(r) * 4 - m->er) >> 5;
    m->w[0] += r * m->q0;
    m->w[1] += r * m->q1;
    m->w[2] += pr < 0 ? -r : r;
    for (s = 0; s < 3; s++)
        m->w[3 + s] += 4 * ((s == 0 ? a : s == 1 ? c : d) < 0 ? -r : r);
    m->q1 = m->q0, m->q0 = q, m->d1 = m->d0, m->d0 = x[i] - pr;
    m->ix += ADJ[n & 7];
    m->ix = m->ix < 0 ? 0 : m->ix > 88 ? 88 : m->ix;
    if (h)
        h[y]++;
    return cost[y];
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
        int a = k * BLOCK, bar = b->mid && a >= b->mid ? b->mid : 0, end = bar || !b->mid ? b->n : b->mid, got = 0, wide;
        int *c = b->cand + k * CAND;
        for (wide = 0; wide < 2; wide++) {
            int len = wide ? 1536 : 512;
            len = a + len > end ? end - a : len;
            if (len < 64 || a - bar < 70)
                continue;
            for (o = bar + 2; o <= a - 32; o++) {
                const float *p = b->w + a, *q = b->w + o;
                float s = 0;
                for (i = 0; i < len; i++)
                    s += p[i] * q[i];
                like[o] = s * s / (float)(sum[o + len] - sum[o] + 1);
            }
            for (t = 0; t < CAND / 2; t++) {
                int best = -1, j;
                float v = 0;
                for (o = bar + 2; o <= a - 32; o++)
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
        int bar = b->mid && i >= b->mid ? b->mid : 0, end = bar || !b->mid ? b->n : b->mid, m = 0, e;
        const int *cd = b->cand + i / BLOCK * CAND;
        char used[BEAM * (CAND + 2)] = {0};
        way_t keep[BEAM];
        e = i == bar ? i + HEAD : i == bar + HEAD ? bar + GRID : i + GRID;
        e = e > end ? end : e;
        for (a = 0; a < n; a++) {
            int tried[CAND + 2], nt = 0;
            for (c = -2; c < CAND; c++) {
                int l = i == bar ? 0 : c == -2 ? now[a].back : c == -1 ? OWN : cd[c], j;
                way_t *w;
                if (i == bar ? c > -2 : l < 2 || i - l - 2 < bar)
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
                w->cost += i == bar || l == now[a].back ? 0.0f : 32.0f;   /* (a run's two words) */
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
        if (!k || back[k * BEAM] != b->back[b->nruns - 1] || at[k] == b->mid) {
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
    int n = (int)in32(), k, i, j, pass;
    brk_t *b = calloc((size_t)n, sizeof *b);
    for (k = 0; k < n; k++) {
        brk_t *s = &b[k];
        size_t z;
        s->n = (int)in32();
        s->mid = (int)in32();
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
    }
    for (i = 0; i < ROWS * 16; i++)
        cost[i] = 4;
    for (pass = 0; pass < PASSES; pass++) {
        memset(count, 0, sizeof count);
        for (k = 0; k < n; k++) {
            model_t m = {{0}, 0, 0, 0, 0, 0, 0};
            search(&b[k]);
            for (j = 0; j < b[k].nruns; j++)
                for (i = b[k].from[j]; i < (j + 1 < b[k].nruns ? b[k].from[j + 1] : b[k].n); i++)
                    step(&m, &b[k], i, b[k].back[j], count);
        }
        for (k = 0; k < ROWS; k++) {
            double t = 0;
            for (i = 0; i < 16; i++)
                t += count[k * 16 + i];
            for (i = 0; i < 16; i++)
                cost[k * 16 + i] = t > 0 ? (float)-log2((count[k * 16 + i] + 0.3) / (t + 4.8)) : 4;
        }
        fprintf(stderr, "pass %d of %d\n", pass + 1, PASSES);
    }
    for (k = 0; k < n; k++) {
        for (j = 0; j < b[k].nruns; j++) {
            int f = b[k].from[j], bar = b[k].mid && f >= b[k].mid ? b[k].mid : 0;
            if (f != bar && !(f == bar + HEAD && b[k].back[j] == OWN))
                printf("%d:%d ", f, b[k].back[j]);
        }
        printf("\n");
    }
    return 0;
}
