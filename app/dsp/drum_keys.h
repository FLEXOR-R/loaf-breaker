/* SPDX-License-Identifier: MPL-2.0 */
/* THE BLACK KEYS OF THE BREAK ON THE SNARE, THE HAT AND THE CLAP (29 Dec 2026, FLEXOR: "une option pour traiter les drums comme le break pour les black
 * keys (gate, dub, roll etc)"). ROLL, VINYL, FILTER and ARP had theirs (28 Dec); here GATE, DUB, REVERSE, FREEZE, HALF SPEED, RANDOM, one switch for the
 * six (app.c kd_opt). The drums are made as they play, there is no record of them to cut: each key does to their hits what it does to the break's slices.
 *   GATE     the engine's own gate, sample for sample (brk_gate_to)
 *   DUB      thrown into the same echo, the send opening and shutting as the break's
 *   REVERSE  each 16th's hits come backwards and end where the 16th does, as a slice does: made a 16th ahead, unheard, kept, read from the end
 *   FREEZE   what hit in the slice that plays goes round with it, as long as LENGTH says
 *   HALF     the pattern crawls on at SPEED from where it is, back on the grid let go; MASTER TEMPO off, the drums lower too
 *   RANDOM   AMOUNT is the chance that a 16th plays another one of the pattern
 * Their PITCHes (FREEZE, RANDOM) and REVERSE's SPEED are the break's alone. A build's roll is left alone. (Part of app.c, before pub_job) */
#define KD_S 2304                        /* a 16th kept: every other sample at 144 BPM and over, 8 bits (their square: near nothing, fine steps) */
#define KD_ON(pad) (kd.down >> (pad) & 1u)
static struct {
    uint32_t down;                       /* the keys down that count */
    uint32_t ix, rng;                    /* the last 16th begun; the dice */
    float since, pos;                    /* the samples since; HALF: where the pattern is, in 16ths, below 0 not held */
    int32_t age, at[4];                  /* FREEZE: the samples since the slice began; its hits */
    uint8_t who[4], nh, froz;
    uint8_t rev;                         /* REVERSE is on (till the end of the 16th it is let go in) */
    float dub;                           /* the send */
} kd = {.pos = -1.0f, .rng = 0x9E3779B9u};
static int8_t kv_b[KD_S] PLAT_POOL;      /* REVERSE's record: one 16th is read from its end while the next is written where it was read */
static struct {
    int32_t o, d, ro, rd;                /* where what is written begins and which way it goes; what is read */
    int32_t wc, rc, t, len, dv, c;       /* how many of each; the samples since the 16th began, its length; how many samples make one, those had */
    int32_t j, q;                        /* the one read, and how far to it */
    float acc, a, z, df, lx;             /* the one being made; the one read, the one after it; a jump taken out; the last sample out */
    uint32_t n;                          /* this block's 16ths: where, how long (0: the last is over) */
    uint16_t at[4];
    int32_t ln[4];
    float inv;                           /* (1 / dv) */
    uint8_t on;
} kv = {.dv = 1, .inv = 1.0f};

static float kd_len(uint32_t ix, float s16)   /* 16th ix's samples, with the SWING */
{
    float sw = brk_clampf((float)set.swing * 0.01f, 0.5f, 0.75f);
    return 2.0f * s16 * (ix & 1u ? 1.0f - sw : sw);
}
static void kd_cell(uint32_t at, float len)   /* a 16th (or what goes round) begins there */
{
    if (!kd.rev || kv.n >= 4u)
        return;
    kv.at[kv.n] = (uint16_t)at;
    kv.ln[kv.n++] = KD_ON(PAD_REVERSE) ? (int32_t)len : 0;
    kd.rev = (uint8_t)KD_ON(PAD_REVERSE);
}
static uint32_t kd_src(uint32_t ix)      /* which 16th of the pattern the drums play on 16th ix */
{
    if (KD_ON(PAD_RANDOM) && brk_randf(&kd.rng) < set.pads.rnd_amount)
        return brk_rand(&kd.rng) >> 9 & 63u;
    return (ix + (kd.rev && KD_ON(PAD_REVERSE))) & 63u;
}
static uint32_t kd_bits(uint32_t ix)     /* the drums of the pattern's 16th ix: who */
{
    const pat_t *pp = &pats.p[set.pattern % NPAT];
    uint32_t d, w = 0u;
    for (d = DR_SNARE; d < NDRUMS; d++)
        w |= (uint32_t)(drum_now[d][ix >> 4 & 3u] >> (ix & 15u) & 1u) << (d - 1u);
    if (w >> (DR_HAT - 1u) & 1u && hat_open(set.pattern, ((ix >> 4 & 3u) % drum_bars(pp, DR_HAT)) * 16u + (ix & 15u)))
        w |= 1u << PV_STAB;
    return w;
}
/* the block begins: which keys count; REVERSE pressed: what is left of this 16th makes the next one's hits */
static __attribute__((noinline)) void kd_begin(phits_t *ph, uint32_t p, uint32_t play, float s16)
{
    uint32_t w;
    kd.down = play ? p : 0u;
    kv.n = 0u;
    if (!play) {
        if (kd.rev) {                    /* (hits made for a 16th that never comes) */
            kd_cell(0u, 0.0f);
            perc_hush();
        }
        kd.pos = -1.0f;
        kd.froz = kd.nh = 0u;
        return;
    }
    if (KD_ON(PAD_REVERSE) && !kd.rev) {
        float left = kd_len(kd.ix, s16) - kd.since;
        kd.rev = 1u;
        kd_cell(0u, left > 64.0f ? left : 64.0f);
        w = kd_bits(kd_src(kd.ix));
        if (w)
            ph_put(ph, 0u, w);
    }
}
/* the block's hits, once the pattern's are known: FREEZE's and HALF's in their place; where the 16ths begin, for REVERSE */
static __attribute__((noinline)) void kd_hits(phits_t *ph, const uint16_t *off, const uint8_t *idx, uint32_t ne, uint32_t m, float s16)
{
    const brk_break_t *b = brk_get_break();
    const uint32_t bt = set.bkeys.bk[BK_BHALF] & 3u;
    uint32_t k, w, sp = b && b->nslices ? b->bars * 16u / b->nslices : 1u;
    float half = KD_ON(PAD_HALF) ? brk_clampf(set.pads.half_speed, 0.25f, 0.75f) : 1.0f;
    sp = sp ? sp : 1u;                   /* (a slice's 16ths) */
    sp = bt & 1u ? 2u * sp : bt == 2u && sp > 1u ? sp / 2u : sp;
    if (KD_ON(PAD_FREEZE)) {
        int32_t per = (int32_t)((float)sp * s16 / half) >> (set.pads.frz_len & 3u), t0;
        per = per > 64 ? per : 64;
        t0 = kd.age % per;
        kd.froz = 1u;
        ph->n = 0u;
        for (k = 0; k < kd.nh; k++) {
            int32_t t = kd.at[k] - t0;
            if (kd.at[k] < per)
                for (t = t < 0 ? t + per : t; t < (int32_t)m; t += per)
                    ph_put(ph, (uint32_t)t, kd.who[k]);
        }
        for (t0 = t0 ? per - t0 : 0; t0 < (int32_t)m && !krd.on; t0 += per)
            kd_cell((uint32_t)t0, (float)per);
    } else {
        if (kd.froz)
            kd.froz = kd.nh = 0u;
        if (KD_ON(PAD_HALF)) {
            const float v = half / s16;
            float t;
            if (kd.pos < 0.0f) {
                float x = kd.since / kd_len(kd.ix, s16);
                kd.pos = (float)kd.ix + (x < 0.999f ? x : 0.999f);
            }
            w = (uint32_t)kd.pos + 1u;
            t = ((float)w - kd.pos) / v;   /* (the samples to its next 16th: one a block at most) */
            ph->n = 0u;
            if (t < (float)m) {
                if (!krd.on)
                    kd_cell((uint32_t)t, 1.0f / v);
                w = kd_bits(kd_src(w & 63u));
                if (w)
                    ph_put(ph, (uint32_t)t, w);
            }
            kd.pos += (float)m * v;
            kd.pos -= kd.pos >= 64.0f ? 64.0f : 0.0f;
        } else {
            kd.pos = -1.0f;
            for (k = 0; k < ne && !krd.on; k++)   /* (a roll: its repeats are the pieces, kd_rolls) */
                kd_cell(off[k], kd_len(idx[k], s16));
        }
        for (k = 0; k < ne; k++)
            if (!(idx[k] % sp)) {
                kd.age = -(int32_t)off[k];
                kd.nh = 0u;
            }
        for (k = 0; k < ph->n; k++) {
            int32_t t = (int32_t)ph->at[k] + kd.age;
            if (t >= 0 && kd.nh < 4u) {
                kd.at[kd.nh] = t;
                kd.who[kd.nh++] = ph->who[k];
            }
        }
    }
    kd.age = kd.age < 0x3FFFFFFF ? kd.age + (int32_t)m : kd.age;
    if (ne) {
        kd.ix = idx[ne - 1u];
        kd.since = (float)(m - off[ne - 1u]);
    } else
        kd.since += (float)m;
}
static void kd_rolls(const uint16_t *at, uint32_t n)
{
    uint32_t k;
    for (k = 0; k < n && krd.on; k++)
        kd_cell(at[k], (float)kr_per(&krd));
}
static float kd_sqrt(float x)            /* (to a thousandth: kept as its root, read back as its square) */
{
    union { float f; uint32_t u; } v;
    if (x < 1e-6f)
        return 0.0f;
    v.f = x;
    v.u = 0x1FBD1DF5u + (v.u >> 1);
    return 0.5f * (v.f + x / v.f);
}
static int32_t kv_at(int32_t i) { return i < 0 ? i + KD_S : i >= KD_S ? i - KD_S : i; }
/* REVERSE on what the drums made (the second core's, after perc_render) */
static __attribute__((noinline)) void kd_rev(float *x, uint32_t m)
{
    uint32_t i, h = 0u;
    if (!kv.on && !kv.n && brk_absf(kv.df) < 1e-5f) {
        kv.lx = x[m - 1u];
        kv.df = 0.0f;
        return;
    }
    for (i = 0; i < m; i++) {
        for (; h < kv.n && kv.at[h] <= i; h++) {
            const int32_t len = kv.ln[h], dv = (len > 0 ? len - 1 : 0) / (KD_S - 3) + 1, n = (len > 0 ? len - 1 : 0) / dv + 1;
            if (len <= 0) {              /* (let go: they are heard as they come) */
                kv.on = 0u;
                kv.df = kv.lx - x[i];
                continue;
            }
            if (!kv.on) {
                kv.on = 1u;
                kv.o = kv.wc = 0;
                kv.d = 1;
                kv.df = kv.lx;
            }
            kv.rc = kv.dv == dv ? kv.wc : 0;
            kv.ro = kv.o;
            kv.rd = kv.d;
            kv.o = kv_at(kv.ro + kv.rd * n);
            kv.d = -kv.rd;
            kv.dv = dv;
            kv.inv = 1.0f / (float)dv;
            kv.len = len;
            kv.wc = kv.t = kv.c = 0;
            kv.acc = kv.a = kv.z = 0.0f;
            kv.j = n;                    /* (one past the first to read) */
            kv.q = (len - 1) % dv - dv;  /* (below 0: read it) */
        }
        if (kv.on) {
            const float in = x[i];
            float y = 0.0f;
            if (kv.t < kv.len) {
                const int32_t r = kv.len - 1 - kv.t;
                if (kv.q < 0) {
                    kv.q += kv.dv;
                    kv.j--;
                    kv.z = kv.a;
                    kv.a = 0.0f;
                    if (kv.j < kv.rc) {
                        const float c = (float)kv_b[kv_at(kv.ro + kv.rd * kv.j)] * (1.0f / 90.0f);
                        kv.a = c * brk_absf(c);
                    }
                }
                y = kv.a + (kv.z - kv.a) * (float)kv.q * kv.inv;
                kv.q--;
                y *= kv.t < 64 ? (float)kv.t * (1.0f / 64.0f) : 1.0f;
                y *= r < 32 ? (float)r * (1.0f / 32.0f) : 1.0f;
            }
            kv.acc += in;
            if (++kv.c >= kv.dv) {
                float a = kv.acc * kv.inv, c = kd_sqrt(brk_absf(a)) * 90.0f;
                c = c < 127.0f ? c : 127.0f;
                if (kv.wc < KD_S - 3)
                    kv_b[kv_at(kv.o + kv.d * kv.wc)] = (int8_t)(a < 0.0f ? -c - 0.5f : c + 0.5f), kv.wc++;
                kv.c = 0;
                kv.acc = 0.0f;
            }
            kv.t++;
            x[i] = y;
        }
        x[i] += kv.df;
        kv.df *= 0.98f;
        kv.lx = x[i];
    }
}
/* what the drums made, through REVERSE and the GATE key (0: it is open) */
static void kd_made(float *x, uint32_t m, const float *gate)
{
    uint32_t i;
    kd_rev(x, m);
    for (i = 0; gate && i < m; i++)
        x[i] *= gate[i];
}
/* the drums into the DUB key's echo, with the break's throws */
static __attribute__((noinline)) void kd_dub(float *echo, const float *x, uint32_t m)
{
    const float to = KD_ON(PAD_DUB) ? 1.0f : 0.0f;
    uint32_t i;
    if (to == 0.0f && kd.dub < 1e-4f) {
        kd.dub = 0.0f;
        return;
    }
    for (i = 0; i < m; i++) {
        kd.dub += (to - kd.dub) * 0.002f;   /* (dsp/brk_fx.c dub_send's) */
        echo[i] += x[i] * kd.dub;
    }
}
