/* SPDX-License-Identifier: MPL-2.0 */
/* perchit.c: THE SNARE AND THE HAT, ANY OF ANY BREAK'S (27 Dec 2026, FLEXOR: "que je puisse choisir tous les snares présents dans mes breaks dans le snare
 * lab, par exemple break 1 puis un autre setting avec snare 1,2 3 etc"; "que les snares et hh soient des instruments que je peux choisir"; inside ui/perc.c,
 * the CUSTOM BLACK's). A drum's memory names a break and which of its snares (PX_HIT); the hit itself is taken out of the bank here, coded into bh_d
 * and played as a sample, whatever break plays.
 * Taking it: a slot's samples can only be read from a bar's start, that bar whole beside them. The break playing: from its own samples, at once. Another:
 * its bars are read one after the other over the second half of pcm_a while the first bar plays (or stopped), as a gapless change leaves it (brk_guard,
 * wr: a slice asked there meanwhile plays a bar earlier, never silence), then that half is written again by the glide's own second stage. */
#if LB_BIG                               /* (the VST's breaks: 44.1 kHz) */
#define BH_SN 12288u
#define BH_HH 8192u
#else
#define BH_SN 6144u                      /* (samples kept, 22 kHz: 279 ms; the hat 186) */
#define BH_HH 4096u
#endif
#define BH_N(v) ((v) ? BH_HH : BH_SN)
static uint8_t bh_d[(BH_SN + BH_HH) / 2u];
static struct {
    uint16_t key[2], want;               /* (the hit in bh_d: 1 + its break << 8 | which; the one on its way) */
    uint8_t n[2];                        /* (how many its break has) */
    uint8_t v, bar, bars, off, cnt;      /* (the one on its way: its drum, the bar read, what was found so far; off 1: the drum let go, 2: nothing read yet) */
    uint32_t mark, at, tot;              /* (of its samples coded so far, of how many) */
    adpcm_state_t st;
    uint8_t six;
} bh;
static uint32_t bh_key(uint32_t v)       /* (what drum v asks for; 0 nothing) */
{
    const uint8_t *x = perc_x(v);
    return perc_hb(v) ? (uint32_t)x[PX_DTIME] << 8 | x[PX_PRE] : 0u;
}
static uint32_t bh_n(uint32_t v)         /* (how many snares the break in hand has; 0 not known yet) */
{
    return v < 2u && bh.key[v] >> 8 == perc_x(v)[PX_DTIME] ? bh.n[v] : 0u;
}
static void bh_stale(void) { bh.key[0] = bh.key[1] = 0u; }
static const bank_slot_t *bh_slot(uint32_t want, const uint8_t **bk)
{
    uint32_t i = (want >> 8) - 1u;
    const bank_slot_t *s = i < n_breaks ? slot_of(i, bk) : 0;
    return s && s->bars && s->len / s->bars <= SP_MID ? s : 0;
}
static void bh_code(const int16_t *p, uint32_t n)   /* n samples more, the last 256 of all fading out */
{
    uint8_t *o = bh_d + (bh.v ? BH_SN / 2u : 0u);
    for (; n && bh.at < bh.tot; n--, p++) {
        uint32_t l = bh.tot - bh.at;
        adpcm_put(&bh.st, o, bh.at++, l < 256u ? *p * (int32_t)l / 256 : *p);
    }
}
static int bh_bar(const bank_slot_t *s, const int16_t *p)   /* the bar bh.bar of its break, at p: its snares counted, the one asked taken. 0: not yet */
{
    static const uint8_t ROLE[2] = {1u << BRK_ROLE_SNARE, 1u << BRK_ROLE_HAT};
    brk_break_t t;
    uint32_t f = bar_from(s, bh.bar), lb = s->len / s->bars, j, j0 = s->nslices * bh.bar / s->bars, on = bh.tot;
    if (bh.off != 1u) {                     /* (what may still play from there let go, a block or two before it is written over) */
        perc_set_sample(PERC_VOICES + bh.v, 0, 0u, 0u);
        bh.mark = brk_renders();
        bh.off = 1u;
    }
    if (brk_renders() - bh.mark < 2u)
        return 0;
    memset(&t, 0, sizeof t);
    t.pcm = p;
    t.len = lb;
    t.rate = s->rate;
    t.bars = 1u;
    t.nslices = s->nslices * (bh.bar + 1u) / s->bars - j0;
    for (j = 0; j < t.nslices; j++)
        t.slice[j] = slot_cut(s, j0 + j) > f ? slot_cut(s, j0 + j) - f : 0u;
    t.slice[j] = lb;
#if LB_BIG
    {
        extern uint8_t brk_roles_half;
        uint8_t w = brk_roles_half;
        brk_roles_half = 1u;
        brk_auto_roles(&t);
        brk_roles_half = w;
    }
#else
    brk_auto_roles(&t);
#endif
    if (on)
        bh_code(p, lb);
    for (j = 0; j < t.nslices; j++)
        if (t.roles[j] & ROLE[bh.v]) {
            if (bh.cnt == (bh.want & 255u)) {
                const int16_t *q = p + t.slice[j];
                uint32_t m = lb - t.slice[j], w = m < 24u ? m : 24u;
                bh.tot = s->len - f - t.slice[j];
                bh.tot = bh.tot < BH_N(bh.v) ? bh.tot : BH_N(bh.v);
                bh.st = (adpcm_state_t){0};
                bh.at = 0u;
                bh_code(q, w);           /* (its first samples twice: the coder's step already theirs as it begins) */
                bh.six = bh.st.index;
                bh.st.pred = 0;
                bh.at = 0u;
                bh_code(q, m);
            }
            bh.cnt++;
        }
    bh.bar++;
    return 1;
}
static void bh_done(const bank_slot_t *s)
{
    uint32_t v = bh.v;
    bh.key[v] = bh.want;
    bh.n[v] = bh.cnt;
    if (bh.tot)
        perc_set_sample(PERC_VOICES + v, bh_d + (v ? BH_SN / 2u : 0u), bh.tot, s->rate | (uint32_t)bh.six << 16);
    else if (bh.cnt && bh_key(v) == bh.want)   /* (past its last: the last) */
        perc_x(v)[PX_PRE] = (uint8_t)(bh.cnt - 1u);
    pw_sig = 1u;                         /* (its picture again) */
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void bh_step(void)                /* gl.stage 4, a frame: a bar in, then the next, then the break's own second bar again */
{
    const uint8_t *bk = 0;
    const bank_slot_t *s = bh_slot(bh.want, &bk);
    if (bar_a.i < bar_a.end || brk_renders() - bh.mark < 2u)
        return;                          /* (28 Dec 2026: nothing written there before two renders have seen wr: perc.c lets go of what still sounds from it) */
    if (s && bh.off < 2u && !bh_bar(s, pcm_a + SP_MID))
        return;
    bh.off &= 1u;
    if (s && bh.bar < s->bars) {         /* (its next bar, over pcm_a's second half) */
        bar_set(&bar_a, bk, s, bar_from(s, bh.bar), s->len / s->bars, pcm_a + SP_MID, 1);
        return;
    }
    if (s)
        bh_done(s);
    else
        bh.key[bh.v] = bh.want;          /* (gone meanwhile) */
    gl.stage = 2u;                       /* (glide_ahead: its second bar, over what was there) */
    gl.in = 1u;
    if (gl.sp)
        split_tail_begin();
    else if ((s = slot_of(set.brk, &bk)) != 0) {
        uint32_t f = bar_from(s, 1u);
        bar_set(&bar_a, bk, s, f, s->len - f, pcm_mid(s->len) + f, 0);
    }
}
static void bh_poll(void)                /* (main.c break_poll, nothing on its way) */
{
    const brk_break_t *c = brk_get_break();
    const uint8_t *bk;
    const bank_slot_t *s;
    brk_status_t st;
    uint32_t v = bh_key(0u) && bh_key(0u) != bh.key[0] ? 0u : 1u, k = bh_key(v);
    if (!k || k == bh.key[v] || post_st || spv_on || !c || c->wr || brk_swap_waiting())
        return;
    s = bh_slot(k, &bk);
    if (!s) {                            /* (a break that isn't there any more: no hit) */
        perc_set_sample(PERC_VOICES + v, 0, 0u, 0u);
        bh.key[v] = (uint16_t)k;
        bh.n[v] = 0u;
        return;
    }
    if (bh.want != k || bh.v != v || bh.bar) {
        bh.v = (uint8_t)v;
        bh.want = (uint16_t)k;
        bh.bar = bh.off = bh.cnt = 0u;
        bh.tot = 0u;
    }
    if ((k >> 8) - 1u == set.brk && !c->split && c->len == s->len && c->pcm == pcm_mid(s->len)) {   /* (it plays: its own samples) */
        while (bh.bar < s->bars)
            if (!bh_bar(s, c->pcm + bar_from(s, bh.bar)))
                return;
        bh_done(s);
        return;
    }
    if (c->bars != 2u || c->pcm + (c->split ? c->slice[c->split] : c->len / 2u) != pcm_a + SP_MID)
        return;                          /* (a break of another shape plays: once another does) */
    brk_status(&st);
    if (st.playing && (st.step < 1 || st.step > 9))
        return;                          /* (its first bar, with time enough before the second) */
    gl.d = (brk_break_t *)c;
    gl.brk = set.brk;
    gl.len = c->len;
    gl.mid = (uint32_t)(pcm_a + SP_MID - c->pcm);
    gl.sp = c->split != 0u;
    gl.in = 0u;
    gl.left = GL_CHUNK;
    gl.d->wr = glide_wr(gl.mid);
    brk_guard(0, (int32_t)gl.mid);
    bh.mark = brk_renders();
    bh.off = 2u;
    bar_a.i = bar_a.end;
    gl.stage = 4u;
}
/* its page, BREAK, after SOUND: the break (OFF: the drum as it was), which of its snares, DECAY, LEVEL */
static void bh_name(uint32_t v, char *t)   /* AMEN10 SN 3 */
{
    const char *n = break_name((uint32_t)perc_x(v)[PX_DTIME] - 1u);
    uint32_t k;
    for (k = 0; n[k] && n[k] != ' '; k++)
        t[k] = n[k];
    t[k] = 0;
    cat_num(t, v ? " HH " : " SN ", perc_x(v)[PX_PRE] + 1, 0);
}
static void bh_value(uint32_t v, uint32_t f, char *t)
{
    if (!perc_hb(v))
        text_cat(t, f == DF_HBRK ? "OFF" : "-");
    else if (f == DF_HBRK)
        text_cat(t, break_name((uint32_t)perc_x(v)[PX_DTIME] - 1u));
    else if (bh.key[v] == bh_key(v) && !bh.n[v])   /* (looked for: its break has none) */
        text_cat(t, "NONE");
    else {
        num_cat(perc_x(v)[PX_PRE] + 1, t);
        if (bh_n(v)) {
            cat_num(t, "/", (int32_t)bh_n(v), 0);
        }
    }
}
static float bh_norm(uint32_t v, uint32_t f)
{
    uint32_t n = bh_n(v);
    return !perc_hb(v) ? 0.0f : f == DF_HBRK ? (float)perc_x(v)[PX_DTIME] / (float)n_breaks : n > 1u ? (float)perc_x(v)[PX_PRE] / (float)(n - 1u) : 0.0f;
}
static void bh_turn(uint32_t v, uint32_t f, int32_t d)
{
    uint8_t *x = perc_x(v);
    uint32_t a = perc_hb(v) ? x[PX_DTIME] : 0u, b;
    if (f == DF_HIT) {
        if (a)
            u8_by(&x[PX_PRE], d, 0, bh_n(v) ? (int32_t)bh_n(v) - 1 : 31);
        return;
    }
    b = (uint32_t)clamp((int32_t)a + d, 0, (int32_t)n_breaks);
    if (a == b)
        return;
    if (!a) {                            /* (a hit as recorded; the drum there was: SOUND's OWN) */
        if (!dr_own[v].kept)
            drum_get(v, &dr_own[v].d);
        dr_own[v].kept = 1u;
        pp_put(perc_voice(v), x, v, 0u);
        memset(lab_cur(v), 0, PL_N);
        x[PX_RSV] = PX_HIT;
    }
    if (b) {
        x[PX_DTIME] = (uint8_t)b;
        x[PX_PRE] = 0u;
    } else if (dr_own[v].kept && dr_own[v].d.x[PX_RSV] != PX_HIT) {
        drum_put(v, &dr_own[v].d);
        dr_own[v].kept = 0u;
    } else
        pp_put(perc_voice(v), x, v, PBK_N + PERC_DEF[v]);   /* (it was a hit when the page opened: the 909) */
}
