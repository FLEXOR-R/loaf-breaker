/* SPDX-License-Identifier: MPL-2.0 */
/* perc_lab.inc: the LABs' and the ROOM's code (perc_lab.h says why it is here), inside perc.c */
#if !LAY_NO_LAB
static volatile uint8_t p_l[3][PL_N];
BRK_COLD void perc_set_lab(uint32_t voice, const uint8_t *l)
{
    uint32_t j;
    for (j = 0; j < PL_N; j++)
        p_l[voice % 3u][j] = l[j];
    p_gen++;
}
static float lab_x(const volatile uint8_t *l, uint32_t j) { return brk_exp2f_c((float)(int8_t)l[j] * 0.04f); }
static uint32_t lab_u(const volatile uint8_t *l, uint32_t j) { return l[j] > 100u ? 100u : l[j]; }   /* (a byte the pages gave 0..100, read no
                                          * further: past it these made the drum not a number, for good) */
static float lab_ms(float ms) { return brk_exp2f_c(-1.4427f / (ms * 0.001f * (float)BRK_SR)); }
/* every LAB's: CRACK (crack, its tone, its time, at l[cr]), the GATE (gate, fade, hold, curve at l[g]) */
BRK_COLD static void lab_common(lab_c_t *c, const volatile uint8_t *l, uint32_t cr, uint32_t g, float ms)
{
    float hz = 1000.0f * brk_exp2f_c((float)l[cr + 1u] * 0.03585f);
    c->cr_amt = (float)l[cr] * 0.08f;
    c->cr_hp = onepole(hz * 0.7f);
    c->cr_lp = onepole(brk_clampf(hz * 1.6f, 1000.0f, 19000.0f));
    c->cr_dec = lab_ms(brk_exp2f_c((float)l[cr + 2u] * 0.049f));
    c->rim_dec = brk_exp2f_c(-1.4427f / (0.008f * (float)BRK_SR));
    c->curve = (uint8_t)(l[g + 3u] % SNC_N);
    c->hold = (uint32_t)((float)l[g + 2u] * 0.0012f * (float)BRK_SR);
    c->lin = 1.0f / (ms * 0.0006f * (float)BRK_SR + 1.0f);
    c->sgate = l[g] ? (uint32_t)(15.0f * brk_exp2f_c((float)l[g] * 0.05f) * 0.001f * (float)BRK_SR) : 0u;
    c->gstep = 1.0f / ((1.0f + (float)l[g + 1u] * 0.8f) * 0.001f * (float)BRK_SR);
}
BRK_COLD static void lab_make(uint32_t voice, pc_t *p, float ms, float tone)   /* (after pc_make's own: all 0, nothing) */
{
    static const float HAT_DT[6] = {-3.0f, 2.0f, -1.0f, 3.0f, -2.0f, 1.0f};
    const volatile uint8_t *l = p_l[voice];
    lab_c_t *c = &p->l;
    float hz = p->f * (float)BRK_SR, w;
    uint32_t k;
    for (k = 0; k < PL_N; k++)
        c->on |= l[k];
    if (!c->on)
        return;
    if (voice == PV_SNARE) {
        lab_common(c, l, SNL_CRACK, SNL_GATE, ms * lab_x(l, SNL_NDEC));
        w = (float)(int8_t)l[SNL_WIDTH] * 0.025f;
        p->dec = decay_factor(ms * 0.55f * lab_x(l, SNL_BDEC));
        p->dec2 = decay_factor(ms * lab_x(l, SNL_NDEC));
        p->hpk = onepole(brk_clampf(700.0f * brk_exp2f_c(tone * 2.2f - w), 60.0f, 12000.0f));
        p->lpk = onepole(brk_clampf(3500.0f * brk_exp2f_c(tone * 1.5f + w), 300.0f, 18000.0f));
        c->rim = (float)l[SNL_RIM] * 0.02f;
        c->rim_f = p->f * 6.3f;
        c->wave = (uint8_t)(l[SNL_WAVE] % SNW_N);
        c->ratio = 1.62f * brk_exp2f_c((float)(int8_t)l[SNL_RATIO] * (1.0f / 12.0f));
        c->bm = brk_clampf(0.4f + (float)(int8_t)l[SNL_BMIX] * 0.008f, 0.0f, 0.8f);
        c->b1 = 1.0f - c->bm;
        c->ring = (float)l[SNL_RING] * 0.01f;
        c->rf = 6.2832f * 150.0f * brk_exp2f_c((float)lab_u(l, SNL_RHZ) * 0.0332f) / (float)BRK_SR;
        c->l_on = l[SNL_CLAP] != 0u;
        if (c->l_on) {                   /* (its clap, as the CLAP's voice makes one) */
            hz = perc_tune_hz(PV_CLAP, (float)l[SNL_CTUNE] * 0.01f);
            c->l_lvl = (float)l[SNL_CLAP] * 0.01f;
            c->l_hpk = onepole(hz * 0.6f);
            c->l_lpk = onepole(brk_clampf(hz * (1.2f + 1.5f * ((float)l[SNL_CTONE2] * 0.01f)), 100.0f, 19000.0f));
            c->l_sp = (4.0f + 14.0f * (float)l[SNL_CSPRD] * 0.01f) * 0.001f * (float)BRK_SR;
            c->l_dec = decay_factor(perc_decay_ms(PV_CLAP, (float)l[SNL_CDEC] * 0.01f));
            c->l_dec2 = decay_factor(14.0f);
            c->l_nb = (float)((l[SNL_CBURST] ? l[SNL_CBURST] % 9u : 4u) - 1u);
            c->l_del = (uint32_t)((float)(l[SNL_CDEL] > 40u ? 40u : l[SNL_CDEL]) * 0.001f * (float)BRK_SR);
            c->glue = (uint8_t)(l[SNL_GLUE] & 1u);
        }
    } else if (voice == PV_HAT) {
        float sp = 1.0f + (float)(int8_t)l[HHL_SPREAD] * 0.01f, dt = (float)l[HHL_DETUNE] * 0.0004f;
        lab_common(c, l, HHL_CRACK, HHL_GATE, ms);
        c->wave = (uint8_t)(l[HHL_WAVE] % HHW_N);
        c->hv = l[HHL_VOICES] ? (l[HHL_VOICES] < 2u ? 2u : l[HHL_VOICES] > 6u ? 6u : l[HHL_VOICES]) : 6u;
        for (k = 0; k < 6u; k++)
            c->hdf[k] = p->f * (brk_exp2f_c(brk_log2f_c(HAT_RATIO[k]) * sp) * (1.0f + dt * HAT_DT[k])) * 2.0f;
        c->hinv = 1.0f / (float)c->hv;
        c->band = l[HHL_BAND] != 0u;
        c->rf = 6.2832f * (1500.0f * brk_exp2f_c((float)lab_u(l, HHL_BAND) * 0.022f)) / (float)BRK_SR;
        c->hq = 1.4f - 1.3f * (float)lab_u(l, HHL_RESO) * 0.01f;
        c->hlpk = l[HHL_LPF] ? onepole(18000.0f * brk_exp2f_c(-(float)l[HHL_LPF] * 0.0275f)) : 1.0f;
        c->grit = l[HHL_GRIT] ? 1u + l[HHL_GRIT] / 10u : 0u;
        c->rim = (float)l[HHL_PING] * 0.015f;
        c->rim_f = p->f * 9.0f;
        c->shim = (float)l[HHL_SHIM] * 0.01f;
        c->am = 4.0f * brk_exp2f_c((float)l[HHL_RATE] * 0.04f) / (float)BRK_SR;
        c->swp = (float)lab_u(l, HHL_SWEEP) * 0.0075f;   /* (the cut down to a quarter of its frequency on the hit) */
        c->ttk = -brk_log2f_c(1.0f - (p->hpk < 0.9f ? p->hpk : 0.9f));   /* (the cut's pole as a frequency: hk = 1 - 2^-w) */
        c->hk0 = 1.0f - brk_exp2f_c(-(c->ttk < 3.3f ? c->ttk : 3.3f));
        c->swd = lab_ms(5.0f + 1.95f * (float)l[HHL_SWTIME]);
    } else {
        lab_common(c, l, CPL_CRACK, CPL_GATE, ms);
        w = (float)(int8_t)l[CPL_WIDTH] * 0.025f;
        p->hpk = onepole(brk_clampf(hz * 0.6f * brk_exp2f_c(-w), 60.0f, 12000.0f));
        p->lpk = onepole(brk_clampf(hz * (1.2f + 1.5f * tone) * brk_exp2f_c(w), 200.0f, 18000.0f));
        p->dec2 = decay_factor(14.0f * lab_x(l, CPL_BDEC));
        c->l_nb = (float)((l[CPL_BURST] ? (l[CPL_BURST] > 8u ? 8u : l[CPL_BURST]) : 4u) - 1u);
        c->shape = (uint8_t)(l[CPL_SHAPE] % CPS_N);
        c->gapk = c->shape == CPS_TIGHT ? 0.72f : c->shape == CPS_LOOSE ? 1.3f : 1.0f;
        c->first = brk_exp2f_c((float)(int8_t)l[CPL_FIRST] * 0.02f);
        c->crr = (float)lab_u(l, CPL_RESO) * 0.01f;
        c->rf = 6.2832f * brk_clampf(hz, 200.0f, 7000.0f) / (float)BRK_SR;
        c->hq = 1.4f - 1.2f * c->crr;
        c->b2 = (float)l[CPL_B2MIX] * 0.012f * (l[CPL_BAND2] != 0u);
        w = 500.0f * brk_exp2f_c((float)l[CPL_BAND2] * 0.038f);
        c->b2hp = onepole(w * 0.7f);
        c->b2lp = onepole(brk_clampf(w * 1.5f, 300.0f, 18000.0f));
        c->rim = (float)l[CPL_SLAP] * 0.015f;
        c->rim_f = brk_clampf(hz, 200.0f, 7000.0f) * 0.35f / (float)BRK_SR;
        c->thl = (float)l[CPL_THUMP] * 0.012f;
        c->thf = 60.0f * brk_exp2f_c((float)l[CPL_THTUNE] * 0.0232f) / (float)BRK_SR;
        c->thd = decay_factor(10.0f * brk_exp2f_c((float)l[CPL_THDEC] * 0.049f));
        c->ttk = l[CPL_TTONE] ? onepole(12000.0f * brk_exp2f_c(-(float)l[CPL_TTONE] * 0.05f)) : 1.0f;
    }
}
static void lab_hit0(lab_v_t *l, uint32_t lon)   /* (a hit: at each, its settings may change while it sounds) */
{
    *l = (lab_v_t){.ce = 1.0f, .re = 1.0f, .gg = 1.0f, .lpe = 1.0f, .le = 1.0f, .a2 = 1.0f, .lw = 0xFFFFFFFFu, .lon = (uint8_t)lon};
}
BRK_COLD static float lab_sin(float p) { return brk_sin_turns(p); }   /* (all this built for size: calls, not copies) */
/* CRACK and a knock (RIM, PING, SLAP) on the hit, onto x; the envelope e held, falling as CURVE says; the GATE (its gain, 0: the hit over) */
BRK_COLD static float lab_hit(lab_v_t *v, const lab_c_t *c, float n, float x)
{
    if (v->ce > 1e-5f) {
        v->chp += (n - v->chp) * c->cr_hp;
        v->clp += ((n - v->chp) - v->clp) * c->cr_lp;
        x += v->clp * v->ce * c->cr_amt;
        v->ce *= c->cr_dec;
    }
    if (c->rim > 0.0f && v->re > 1e-5f) {
        x += soft(4.0f * lab_sin(v->rph)) * v->re * c->rim;
        v->rph += c->rim_f;
        if (v->rph >= 1.0f)
            v->rph -= 1.0f;
        v->re *= c->rim_dec;
    }
    return x;
}
BRK_COLD static void lab_fall(const lab_v_t *v, const lab_c_t *c, float *e, float k)
{
    if (v->t < c->hold) {
        if (c->curve == SNC_SWELL)
            *e = 0.25f + 0.75f * (float)v->t / (float)c->hold;
    } else if (c->curve == SNC_LINEAR)
        *e = *e > c->lin ? *e - c->lin : 0.0f;
    else
        *e *= c->curve == SNC_SWELL ? k * k : k;
}
BRK_COLD static float lab_gate(pv_t *p, const lab_c_t *c)
{
    lab_v_t *v = &p->l;
    if (c->sgate && v->t >= c->sgate) {
        v->gg -= c->gstep;
        if (v->gg <= 0.0f) {
            v->gg = 0.0f;
            p->env = p->env2 = p->pe = v->ce = v->re = v->le = 0.0f;
            v->lon = 0u;
        }
    }
    v->t++;
    return v->gg;
}
BRK_COLD static float lay_tick(lab_v_t *v, const lab_c_t *c)   /* the snare's own clap, as clap_tick, after its delay */
{
    float n, x;
    if (v->lw == 0xFFFFFFFFu)
        v->lw = c->l_del;
    if (v->lw) {
        v->lw--;
        return 0.0f;
    }
    n = noise();
    v->lhp += (n - v->lhp) * c->l_hpk;
    v->llp += ((n - v->lhp) - v->llp) * c->l_lpk;
    if (v->lph1 < c->l_nb) {
        v->lph0 += 1.0f;
        if (v->lph0 >= c->l_sp) {
            v->lph0 = 0.0f;
            v->lph1 += 1.0f;
            v->lpe = 0.7f;
        }
        x = v->llp * v->lpe;
    } else {
        float t = 0.5f * v->le;
        x = v->llp * (v->lpe > t ? v->lpe : t);
        v->le *= c->l_dec;
        if (v->le < 1e-5f && v->lpe < 1e-5f)
            v->lon = 0u;
    }
    v->lpe *= c->l_dec2;
    return x * 2.5f * c->l_lvl;
}
BRK_COLD static float sn_wave(float p, uint32_t w, float pe)
{
    if (w == SNW_TRI) {
        float q = p + 0.25f;
        q -= (float)(int32_t)q;
        return 4.0f * brk_absf(q - 0.5f) - 1.0f;
    }
    if (w == SNW_SQUARE)
        return soft(5.0f * lab_sin(p)) * 1.2f;
    if (w == SNW_FM)
        return lab_sin(p + (0.12f + 0.3f * pe) * lab_sin(p * 2.0f));
    return lab_sin(p);
}
/* the snare: its body (WAVE, the second's pitch), its noise (RING, its fall), CRACK, RIM, its clap, the GATE */
BRK_COLD static float snare_lab_tick(pv_t *p, const pc_t *q)
{
    lab_v_t *v = &p->l;
    const lab_c_t *c = &q->l;
    float b = 0.0f, n = noise(), x, w = 1.0f + q->depth * p->pe, nz;
    if (p->env > 1e-6f) {
        b = c->b1 * sn_wave(p->ph[0], c->wave, p->pe) + c->bm * sn_wave(p->ph[1], c->wave, p->pe);
        p->ph[0] += q->f * w;
        p->ph[1] += q->f * c->ratio * w;
        if (p->ph[0] >= 1.0f)
            p->ph[0] -= 1.0f;
        if (p->ph[1] >= 1.0f)
            p->ph[1] -= (float)(int32_t)p->ph[1];
    }
    p->pe *= q->kpe;
    p->hp1 += (n - p->hp1) * q->hpk;
    p->lp += ((n - p->hp1) - p->lp) * q->lpk;
    nz = p->lp * p->env2;
    x = b * p->env * q->body + nz * (q->noise + q->crack * 2.0f * p->pe * p->pe);
    if (c->ring > 0.0f) {                /* (RING: a resonance the noise rings, s1 its low, s2 its band) */
        v->s1 += c->rf * v->s2;
        v->s2 += c->rf * (nz - v->s1 - 0.06f * v->s2);
        x += v->s2 * c->ring * 1.2f;
    }
    x = lab_hit(v, c, n, x);
    p->env *= q->dec;
    lab_fall(v, c, &p->env2, q->dec2);
    v->lx = 0.0f;
    if (v->lon) {                        /* (its clap: in the drive with it, or clean beside it) */
        float l = lay_tick(v, c);
        if (c->glue)
            v->lx = l * 2.0f;
        else
            x += l;
    }
    w = lab_gate(p, c);
    v->lx *= w;
    p->on = p->env > 1e-5f || p->env2 > 1e-5f || v->lon;
    return x * w;
}
/* the hat: its oscillators (WAVE, SPREAD, DETUNE, VOICES), its noise (GRIT), the cut swept (SWEEP), BAND, LPF, CRACK and PING, the tremolo (SHIM), the
 * fall and the GATE */
BRK_COLD static float hat_lab_tick(pv_t *p, const pc_t *q)
{
    lab_v_t *v = &p->l;
    const lab_c_t *c = &q->l;
    float m = 0.0f, x, h, n, hk = q->hpk, s[6];
    uint32_t k, nv = c->hv;
    for (k = 0; k < nv; k++) {
        p->ph[k] += c->hdf[k];
        if (p->ph[k] >= 1.0f)
            p->ph[k] -= (float)(int32_t)p->ph[k];
        s[k] = p->ph[k] < 0.5f ? 1.0f : -1.0f;
    }
    if (c->wave == HHW_RING) {
        for (k = 0; k + 1u < nv; k++)
            m += s[k] * s[k + 1u];
        m += s[nv - 1u] * s[0];
    } else
        for (k = 0; k < nv; k++)
            m += c->wave == HHW_PULSE ? p->ph[k] < 0.25f ? 1.5f : -0.5f : c->wave == HHW_TRI ? 4.0f * brk_absf(p->ph[k] - 0.5f) - 1.0f : s[k];
    m *= c->hinv;
    if (c->grit) {                       /* (GRIT: the noise held a few samples) */
        if (!v->q1) {
            v->a1 = noise();
            v->q1 = c->grit;
        }
        v->q1--;
        n = v->a1 * 1.5f;
    } else
        n = noise();
    x = m * q->body + n * q->noise;
    if (c->swp > 0.0f) {                 /* (SWEEP: the cut lower on the hit, rising to its own: a zip) */
        if (v->a2 > 1e-4f) {
            float w = c->ttk * (1.0f - c->swp * v->a2);
            hk = 1.0f - brk_exp2f(-(w < 3.3f ? w : 3.3f));
            v->a2 *= c->swd;
        } else
            hk = c->hk0;
    }
    p->hp1 += (x - p->hp1) * hk;
    h = x - p->hp1;
    p->hp2 += (h - p->hp2) * hk;
    h -= p->hp2;
    if (c->band) {
        v->s1 += c->rf * v->s2;
        v->s2 += c->rf * (h - v->s1 - c->hq * v->s2);
        h = v->s2 * c->hq * 5.0f;
    }
    if (c->hlpk < 1.0f) {
        p->lp += (h - p->lp) * c->hlpk;
        h = p->lp;
    }
    x = h * 2.5f + lab_hit(v, c, n, 0.0f);
    if (c->shim > 0.0f) {
        v->a3 += c->am;
        if (v->a3 >= 1.0f)
            v->a3 -= 1.0f;
        x *= 1.0f - c->shim * (0.5f + 0.5f * lab_sin(v->a3));
    }
    x *= p->env;
    lab_fall(v, c, &p->env, q->dec);
    if (p->env < 1e-5f && v->ce < 1e-5f && (c->rim <= 0.0f || v->re < 1e-5f))   /* (no knock: 0.9.138 waited for it for ever, the voice never quiet) */
        v->lon = 0u;
    x *= lab_gate(p, c);
    p->on = p->env > 1e-5f || v->lon;
    return x;
}
/* the clap: its bursts (BURSTS, SHAPE, BDEC, FIRST), its band (WIDTH, RESO, BAND2), CRACK and SLAP, THUMP, the tail (TTONE, HOLD, CURVE), the GATE */
BRK_COLD static float clap_lab_tick(pv_t *p, const pc_t *q)
{
    lab_v_t *v = &p->l;
    const lab_c_t *c = &q->l;
    float n = noise(), x, nz;
    p->hp1 += (n - p->hp1) * q->hpk;
    p->lp += ((n - p->hp1) - p->lp) * q->lpk;
    nz = p->lp;
    if (c->crr > 0.0f) {                 /* (RESO: a peak at the band's note) */
        v->s1 += c->rf * v->s2;
        v->s2 += c->rf * (n - v->s1 - c->hq * v->s2);
        nz = nz * (1.0f - 0.5f * c->crr) + v->s2 * c->hq * c->crr * 0.6f;
    }
    if (c->b2 > 0.0f) {                  /* (BAND2) */
        v->a3 += (n - v->a3) * c->b2hp;
        v->a4 += ((n - v->a3) - v->a4) * c->b2lp;
        nz += v->a4 * c->b2;
    }
    if (!v->t) {
        p->pe = c->first;                /* (FIRST: the first burst's level) */
        p->ph[2] = q->crack;
    }
    if (p->ph[1] < c->l_nb) {
        p->ph[0] += 1.0f;
        if (p->ph[0] >= p->ph[2]) {
            p->ph[0] = 0.0f;
            p->ph[1] += 1.0f;
            p->pe = 0.7f;
            if (c->shape == CPS_HUMAN)   /* (SHAPE: HUMAN uneven, TIGHT, LOOSE each gap shorter, longer) */
                p->ph[2] = q->crack * (0.6f + 0.8f * (0.5f + 0.5f * noise()));
            else
                p->ph[2] *= c->gapk;
        }
        x = nz * p->pe;
    } else {                             /* (the tail, its tone darker with TTONE) */
        float t = 0.5f * p->env, tl = nz;
        if (c->ttk < 1.0f) {
            v->a1 += (nz - v->a1) * c->ttk;
            tl = v->a1;
        }
        x = p->pe > t ? nz * p->pe : tl * t;
        lab_fall(v, c, &p->env, q->dec);
    }
    p->pe *= q->dec2;
    x = x * q->noise + lab_hit(v, c, n, 0.0f);
    if (c->thl > 0.0f && v->le > 1e-5f) {   /* (THUMP: a low sine under it) */
        x += lab_sin(v->lph0) * v->le * c->thl;
        v->lph0 += c->thf;
        if (v->lph0 >= 1.0f)
            v->lph0 -= 1.0f;
        v->le *= c->thd;
    }
    if (p->ph[1] >= c->l_nb && p->env < 1e-5f && p->pe < 1e-5f && v->ce < 1e-5f && (c->rim <= 0.0f || v->re < 1e-5f) && (c->thl <= 0.0f || v->le < 1e-5f))
        v->lon = 0u;
    x *= lab_gate(p, c);
    p->on = p->env > 1e-5f || p->pe > 1e-5f || v->lon || p->ph[1] < (c->l_nb < 3.0f ? c->l_nb : 3.0f);   /* (a GATE shorter than the bursts: the
                                          * dice of the noise go on, as they did) */
    return x;
}
BRK_COLD static void lab_run(uint32_t k, pv_t *v, const pc_t *c, float *out, uint32_t n)   /* (VOICE_RUN's, the snare's clean clap past its drive) */
{
    uint32_t i;
    for (i = 0; i < n && (v->on || brk_absf(v->declick) > 1e-6f || v->last != 0.0f); i++) {
        float x = 0.0f;
        if (v->on) {
            x = voice_out(v, c, k == PV_SNARE ? snare_lab_tick(v, c) : k == PV_CLAP ? clap_lab_tick(v, c) : hat_lab_tick(v, c));
            if (k == PV_SNARE)
                x += v->l.lx * c->lvl;
        }
        v->last = x;
        out[i] += x + v->declick;
        v->declick *= 0.985f;
    }
}
#endif

#if !LAY_NO_ROOM
/* the drums' short room (Schroeder: four combs, two allpasses; 16-bit lines), gated: open for the longest hit's PX_ROOM length, then closed in ~6 ms.
 * Its lines in the SRAM's top (BRK_SPARE), out of the budget */
#define RM_C 4u
static const uint16_t RM_CL[RM_C] = {557u, 617u, 691u, 751u}, RM_AL[2] = {225u, 76u};
static int16_t rm_c[RM_C][751] BRK_SPARE, rm_a[2][225] BRK_SPARE;
static float rm_f[RM_C], rm_g, rm_s[256];   /* (rm_s: a block's sends) */
static uint32_t rm_open;
static uint16_t rm_cp[RM_C], rm_ap[2];
BRK_COLD static void room_init(void)     /* (the simulator's reboot: whatever the last run left) */
{
    uint32_t k;
    for (k = 0; k < RM_C * 751u; k++)
        (&rm_c[0][0])[k] = 0;
    for (k = 0; k < 450u; k++)
        (&rm_a[0][0])[k] = 0;
    rm_g = 0.0f;
    rm_open = 0u;
}
BRK_COLD static float room_tick(float in)
{
    float s = 0.0f;
    uint32_t k;
    for (k = 0; k < RM_C; k++) {
        float o = (float)rm_c[k][rm_cp[k]] * (1.0f / 8192.0f);
        rm_f[k] += (o - rm_f[k]) * 0.6f;
        rm_c[k][rm_cp[k]] = (int16_t)brk_clampf((in + rm_f[k] * 0.82f) * 8192.0f, -32767.0f, 32767.0f);
        if (++rm_cp[k] >= RM_CL[k])
            rm_cp[k] = 0u;
        s += o;
    }
    for (k = 0; k < 2u; k++) {
        float o = (float)rm_a[k][rm_ap[k]] * (1.0f / 8192.0f), w = s + o * 0.5f;
        rm_a[k][rm_ap[k]] = (int16_t)brk_clampf(w * 8192.0f, -32767.0f, 32767.0f);
        if (++rm_ap[k] >= RM_AL[k])
            rm_ap[k] = 0u;
        s = o - w * 0.5f;
    }
    rm_g = rm_open ? 1.0f : rm_g * 0.9962f;
    if (rm_open)
        rm_open--;
    return s * rm_g * 2.2f;
}
/* a voice with a ROOM, from `at` in the block: as voice_run, its samples sent too (its declick isn't) */
BRK_COLD static void room_voice(uint32_t k, pv_t *v, const pc_t *c, float *out, uint32_t at, uint32_t n)
{
    float d = v->declick;
    while (n) {
        float x[32];
        uint32_t i, m = n < 32u ? n : 32u;
        for (i = 0; i < m; i++)
            x[i] = 0.0f;
        v->declick = 0.0f;
        voice_run(k, v, c, x, m);
        for (i = 0; i < m; i++, at++) {
            out[at] += x[i] + d;
            rm_s[at] += x[i] * c->room;
            d *= 0.985f;
        }
        n -= m;
    }
    v->declick = d;
}
/* the block's: the hits open it, each for its length */
BRK_COLD static void room_run(float *out, uint32_t n, const uint16_t *at, const uint8_t *who, uint32_t nh, const pc_t *c)
{
    uint32_t i, j, k;
    for (i = j = 0u; i < n; i++) {
        for (; j < nh && at[j] <= i; j++)
            for (k = 0; k < 3u; k++) {
                const pc_t *ck = &c[k == PV_HAT && who[j] >> PV_STAB & 1u ? PV_STAB : k];
                if (who[j] >> k & 1u && ck->room > 0.0f && ck->gate > rm_open)
                    rm_open = ck->gate;
            }
        if (rm_s[i] != 0.0f || rm_open || rm_g > 1e-4f)
            out[i] += room_tick(rm_s[i] * 0.25f);
        rm_s[i] = 0.0f;
    }
}
#endif
