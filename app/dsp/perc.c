/* SPDX-License-Identifier: MPL-2.0 */
/* the drums, small (perc.h; map-drums' prototype): the same synthesis as ever, the break's own hits and the player's sample through one
 * sample voice; the LABs' and the ROOM's sound, for a save that has one, apart (perc_lab.h: a switch each) */
#define BRK_ENGINE 1
#include "perc.h"
#include "brk.h"
#include "brk_math.h"
#include "adpcm.h"
#if DRF_BANK
#include "drbank.h"
#endif
#include "perc_lab.h"

const char *const PERC_VOICE_NAME[PERC_VOICES] = {"SNARE", "HAT", "CLAP", ""};
const char *const PERC_PRESET_NAME[PERC_VOICES][PERC_PRESETS] = {{"909", "TIGHT", "FAT", "GABBER"},
                                                                 {"909 CH", "808", "909 OH", "TRASH"},
                                                                 {"808", "909", "TIGHT", "BIG"},
                                                                 {"", "", "", ""}};
const char *const DIRT_NAME[DIRT_N] = {"SOFT", "HARD", "FOLD", "BITS"};
#define decay_factor brk_decay_c
#define HAS_SMP (DRF_BRK || DRF_SMP || DRF_BANK)

BRK_INL float soft(float x) { return x / (1.0f + brk_absf(x)); }
static float onepole(float hz) { return 1.0f - brk_exp2f_c(-9.0647f * hz / (float)BRK_SR); }
BRK_COLD float perc_tune_hz(uint32_t voice, float t)
{
    t = brk_c01(t);
    return voice == PV_SNARE ? 120.0f * brk_exp2f_c(t * 1.737f) : voice == PV_CLAP ? 700.0f * brk_exp2f_c(t * 1.8f)
           : 100.0f * brk_exp2f_c(t * 3.0f);
}
BRK_COLD float perc_decay_ms(uint32_t voice, float d)
{
    d = brk_c01(d);
    return voice == PV_SNARE ? 60.0f + 640.0f * d * d : voice == PV_CLAP ? 60.0f + 840.0f * d * d
           : 15.0f + 885.0f * d * d;
}
BRK_COLD float perc_sample_ms(float d)
{
    d = brk_c01(d);
    return d >= 0.99f ? 0.0f : 30.0f + 1500.0f * d * d;
}

typedef struct {                         /* a voice sounding */
    float env, env2, pe, ph[6], hp1, hp2, lp, last, declick, lenv, lg, bits;
    uint32_t ln;
    float sa, sb, sf, sstep;             /* (a sample's: the two read between, how far, its step) */
    const int16_t *pcm;                  /* (the break's hit; 0: the player's sample) */
    uint32_t spos, slen;
    adpcm_state_t sst;
    uint8_t on, op;                      /* (sounding; the hat, hit open) */
#if !LAY_NO_LAB
    lab_v_t l;
#endif
} pv_t;
typedef struct {                         /* a voice's settings, mapped */
    float f, dec, dec2, lvl, hpk, lpk, body, noise, crack, g, make, depth, kpe, lift, sstep;
    uint32_t dirt, slen;
    const uint8_t *sdat;
    uint8_t src, pick, shp;              /* (0 the synthesis, PX_SAMPLE, PX_BREAK) */
#if LB_BHIT
    uint8_t six;                         /* (its coder's first index) */
#endif
#if !LAY_NO_LAB
    lab_c_t l;
#endif
#if !LAY_NO_ROOM
    float room;                          /* (what is sent to it; its length in samples) */
    uint32_t gate;
#endif
} pc_t;
static volatile uint32_t p_gen = 1u;
#if DRF_SMP || DRF_BANK
static const uint8_t *volatile p_sd[PS_N];
static volatile uint32_t p_sl[PS_N], p_sr[PS_N];
BRK_COLD void perc_set_sample(uint32_t voice, const uint8_t *adpcm, uint32_t len, uint32_t rate)
{
    voice %= PS_N;
    p_sd[voice] = 0;
    p_sl[voice] = len;
    p_sr[voice] = rate;
    p_sd[voice] = len && rate ? adpcm : 0;
    p_gen++;
}
#else
BRK_COLD void perc_set_sample(uint32_t voice, const uint8_t *adpcm, uint32_t len, uint32_t rate)
{
    (void)voice; (void)adpcm; (void)len; (void)rate;
}
#endif
static volatile uint8_t p_x[PERC_VOICES][PX_N];
BRK_COLD void perc_set_x(uint32_t voice, const uint8_t *x)
{
    uint32_t j;
    for (j = 0; j < PX_N; j++)
        p_x[voice % PERC_VOICES][j] = x[j];
    p_gen++;
}
static volatile perc_t p_p;
static volatile uint32_t p_hits[PERC_VOICES];
static uint32_t hits_seen[PERC_VOICES];
static pv_t pv[3];
static uint32_t rng = 0x2545F491u;
BRK_INL float noise(void)
{
    rng = rng * 1664525u + 1013904223u;
    return (float)(int32_t)rng * (1.0f / 2147483648.0f);
}

#if DRF_BANK
static const drs_t *perc_bank(uint32_t v, uint32_t i)
{
    v %= 3u;
    return v == PV_SNARE ? &DRS_SN[i % (sizeof DRS_SN / sizeof DRS_SN[0])] : v == PV_HAT ? &DRS_HH[i % (sizeof DRS_HH / sizeof DRS_HH[0])]
           : &DRS_CP[i % (sizeof DRS_CP / sizeof DRS_CP[0])];
}
BRK_COLD const char *perc_bank_name(uint32_t v, uint32_t i) { return perc_bank(v, i)->name; }
#endif
#if !LAY_NO_LAB
static void lab_make(uint32_t voice, pc_t *p, float ms, float tone);
static void lab_hit0(lab_v_t *l, uint32_t lon);
#endif
BRK_COLD static void pc_make(uint32_t voice, const perc_voice_t *s, float volume, pc_t *c)
{
    const volatile uint8_t *x = p_x[voice];
    float snap = brk_c01(s->snap), tone = brk_c01(s->tone);
    float dr = brk_c01(s->drive);
    c->lvl = brk_c01(s->level) * brk_c01(volume);
    c->g = 1.0f + 15.0f * dr * dr;
    c->make = (1.0f + c->g) / c->g;
    c->dirt = x[PX_DIRT] % DIRT_N;
    c->lift = (float)x[PX_LIFT] * 0.01f;
    c->src = 0u;
#if !LAY_NO_LAB
    c->l.on = c->l.l_on = 0u;
#endif
#if !LAY_NO_ROOM
    c->room = (float)x[PX_ROOM] * 0.01f;
    c->gate = (uint32_t)((40.0f + 5.0f * (float)x[PX_ROOM]) * 0.001f * (float)BRK_SR);
#endif
#if HAS_SMP
    c->src = x[PX_RSV] == PX_BREAK && DRF_BRK ? PX_BREAK : 0u;
#if DRF_SMP || DRF_BANK
#if LB_BHIT
    if (x[PX_RSV] == PX_HIT && voice < 2u)   /* (not there yet: nothing heard, never the synthesis) */
        c->src = PX_SAMPLE;
#endif
    if (x[PX_RSV] == PX_SAMPLE && p_sd[voice])
        c->src = PX_SAMPLE;
#endif
#if !DRF_SYN && !DRF_BANK
    if (!c->src)                         /* (no synthesis: a drum saved on it plays the break's first hit of its role) */
        c->src = DRF_BRK ? PX_BREAK : PX_SAMPLE;
#endif
#if DRF_BANK
    const drs_t *bk = c->src ? 0 : perc_bank(voice, x[PX_PRE]);
    if (bk)
        c->src = PX_SAMPLE;
#endif
    if (c->src) {
        float ms = perc_sample_ms(s->decay);
        c->pick = x[PX_RSV] == PX_BREAK ? (uint8_t)(x[PX_PRE] - PP_BRK) : 0u;
        c->sstep = (1.0f / (float)BRK_SR) * brk_exp2f_c((brk_c01(s->tune) - 0.5f) * 2.0f);
#if DRF_SMP || DRF_BANK
#if LB_BHIT
        if (x[PX_RSV] == PX_HIT && voice < 2u)
            voice += PERC_VOICES;
        c->six = (uint8_t)(p_sr[voice] >> 16);
        c->sdat = p_sd[voice];
        c->slen = c->sdat ? p_sl[voice] : 0u;
        if (c->src == PX_SAMPLE)
            c->sstep *= (float)(p_sr[voice] & 0xFFFFu);
#else
        c->sdat = p_sd[voice];
        c->slen = p_sl[voice];
        if (c->src == PX_SAMPLE)
            c->sstep *= (float)p_sr[voice];
#endif
#if DRF_BANK
        if (bk) {                        /* (a built-in one) */
            c->sdat = DRB + bk->at;
            c->slen = bk->len;
            c->sstep = (22050.0f / (float)BRK_SR) * brk_exp2f_c((brk_c01(s->tune) - 0.5f) * 2.0f);
        }
#endif
#endif
        c->dec = ms > 0.0f ? decay_factor(ms) : 1.0f;
        c->shp = tone > 0.52f;
        c->hpk = tone > 0.52f ? onepole(20.0f * brk_exp2f_c((tone - 0.52f) * 15.0f)) : 0.0f;
        c->lpk = tone < 0.48f ? onepole(400.0f * brk_exp2f_c(tone * 11.4f)) : 1.0f;
        return;
    }
#endif
#if DRF_SYN
    float ms = perc_decay_ms(voice, s->decay), t = (float)x[PX_DTIME];
    c->f = perc_tune_hz(voice, s->tune) / (float)BRK_SR;
    c->depth = 0.7f + 0.043f * (float)x[PX_DROP];
    c->kpe = x[PX_DTIME] ? brk_exp2f_c(-1.4427f / (3.0f * brk_exp2f_c(t * (1.0f / 18.0f)) * 0.001f * (float)BRK_SR)) : 0.9985f;
    if (voice == PV_SNARE) {
        c->dec = decay_factor(ms * 0.55f);
        c->dec2 = decay_factor(ms);
        c->hpk = onepole(700.0f * brk_exp2f_c(tone * 2.2f));
        c->lpk = onepole(3500.0f * brk_exp2f_c(tone * 1.5f));
        c->body = 1.0f - 0.6f * snap;
        c->noise = 0.35f + 0.85f * snap;
        c->crack = snap;
    } else if (voice == PV_CLAP) {
        float hz = c->f * (float)BRK_SR;
        c->dec = decay_factor(ms);
        c->dec2 = decay_factor(14.0f);
        c->hpk = onepole(hz * 0.6f);
        c->lpk = onepole(hz * (1.2f + 1.5f * tone));
        c->crack = (4.0f + 14.0f * snap) * 0.001f * (float)BRK_SR;
        c->noise = 2.5f;
    } else {
        c->dec = decay_factor(ms);
        c->hpk = onepole(3000.0f * brk_exp2f_c(snap * 1.74f));
        c->body = 1.0f - tone;
        c->noise = tone;
    }
#if !LAY_NO_LAB
    lab_make(voice, c, ms, tone);
#endif
#endif
}

#if DRF_BRK
/* the break's own hit: the pick-th slice the Slice Map gives this drum's role (round), from its first sample on; while
 * a gapless change still writes the new break's second bar, the same hit a bar earlier */
BRK_COLD static void brk_take(pv_t *v, uint32_t k, uint32_t pick)
{
    static const uint8_t ROLE[3] = {1u << BRK_ROLE_SNARE, 1u << BRK_ROLE_HAT, 1u << BRK_ROLE_PERC};
    const brk_break_t *b = brk_get_break();
    uint32_t s, n = 0u;
    v->on = 0u;
    if (!b || !b->pcm)
        return;
    for (s = 0; s < b->nslices; s++)
        n += (b->roles[s] & ROLE[k]) != 0u;
    if (!n)
        return;
    pick %= n;
    for (s = 0; s < b->nslices; s++)
        if (b->roles[s] & ROLE[k] && !pick--)
            break;
    if (b->wr && s >= b->nslices / 2u && b->slice[s + 1u] > (uint32_t)b->wr << BRK_WR_SH)
        s -= b->nslices / 2u;
    v->pcm = b->pcm + b->slice[s];
    v->slen = b->len - b->slice[s];
    v->sstep *= (float)b->rate;
    v->on = 1u;
}
#endif
static void pv_hit(pv_t *v, uint32_t k, const pc_t *c)
{
    uint32_t j;
    v->declick = v->last;                /* what still sounds fades out under the new hit */
    v->env = v->env2 = v->pe = 1.0f;
    for (j = 0; j < 6u; j++)
        v->ph[j] = 0.0f;
    v->on = 1u;
#if HAS_SMP
    v->sst.pred = 0;
#if LB_BHIT
    v->sst.index = c->six;
#else
    v->sst.index = 0u;
#endif
    v->spos = 0u;
    v->sa = v->sb = 0.0f;
    v->sf = 1.0f;
    v->pcm = 0;
    v->slen = c->slen;
    v->sstep = c->sstep;
#if DRF_BRK
    if (c->src == PX_BREAK)
        brk_take(v, k, c->pick);
#endif
#endif
#if !LAY_NO_LAB
    lab_hit0(&v->l, k == PV_SNARE ? c->l.l_on : c->l.on);
#endif
    (void)k;
    (void)c;
}
#if HAS_SMP
/* a sample, read at its step between two; the fade; the tone */
static float sample_tick(pv_t *v, const pc_t *c)
{
    float x;
    v->sf += v->sstep;
    while (v->sf >= 1.0f) {
        v->sf -= 1.0f;
        v->sa = v->sb;
        if (v->spos >= v->slen) {
            v->sb = 0.0f;
            v->on = v->sa != 0.0f;
        }
#if DRF_BRK
        else if (v->pcm)
            v->sb = (float)v->pcm[v->spos++] * (1.0f / 32768.0f);
#endif
#if DRF_SMP || DRF_BANK
        else if (c->sdat)
            v->sb = (float)adpcm_at(&v->sst, c->sdat, v->spos++) * (1.0f / 32768.0f);
#endif
    }
    x = (v->sa + (v->sb - v->sa) * v->sf) * v->env;
    v->env *= c->dec;
    v->on &= v->env > 1e-5f;
    v->lp += (x - v->lp) * c->lpk;
    x = v->lp;
    if (c->shp) {
        v->hp1 += (x - v->hp1) * c->hpk;
        x -= v->hp1;
    }
    return x;
}
#endif
#if DRF_SYN
static const float HAT_RATIO[6] = {1.0f, 1.4827f, 1.8003f, 2.5460f, 2.6303f, 3.8967f};
BRK_INL float snare_tick(pv_t *v, const pc_t *c)
{
    float b = 0.0f, n = noise(), x;
    if (v->env > 1e-6f) {
        b = 0.6f * brk_sin_turns(v->ph[0]) + 0.4f * brk_sin_turns(v->ph[1]);
        v->ph[0] += c->f * (1.0f + c->depth * v->pe);
        v->ph[1] += c->f * 1.62f * (1.0f + c->depth * v->pe);
        if (v->ph[0] >= 1.0f)
            v->ph[0] -= 1.0f;
        if (v->ph[1] >= 1.0f)
            v->ph[1] -= 1.0f;
    }
    v->pe *= c->kpe;
    v->hp1 += (n - v->hp1) * c->hpk;
    v->lp += ((n - v->hp1) - v->lp) * c->lpk;
    x = b * v->env * c->body + v->lp * v->env2 * (c->noise + c->crack * 2.0f * v->pe * v->pe);
    v->env *= c->dec;
    v->env2 *= c->dec2;
    v->on = v->env > 1e-5f || v->env2 > 1e-5f;
    return x;
}
BRK_INL float hat_tick(pv_t *v, const pc_t *c)
{
    float m = 0.0f, x, h;
    uint32_t k;
    for (k = 0; k < 6u; k++) {
        v->ph[k] += c->f * HAT_RATIO[k] * 2.0f;
        if (v->ph[k] >= 1.0f)
            v->ph[k] -= 1.0f;
        m += v->ph[k] < 0.5f ? 1.0f : -1.0f;
    }
    x = m * (1.0f / 6.0f) * c->body + noise() * c->noise;
    v->hp1 += (x - v->hp1) * c->hpk;
    h = x - v->hp1;
    v->hp2 += (h - v->hp2) * c->hpk;
    x = (h - v->hp2) * 2.5f * v->env;
    v->env *= c->dec;
    v->on = v->env > 1e-5f;
    return x;
}
BRK_INL float clap_tick(pv_t *v, const pc_t *c)
{
    float n = noise(), x;
    v->hp1 += (n - v->hp1) * c->hpk;
    v->lp += ((n - v->hp1) - v->lp) * c->lpk;
    if (v->ph[1] < 3.0f) {
        v->ph[0] += 1.0f;
        if (v->ph[0] >= c->crack) {
            v->ph[0] = 0.0f;
            v->ph[1] += 1.0f;
            v->pe = 0.7f;
        }
        x = v->lp * v->pe;
    } else {
        float t = 0.5f * v->env;
        x = v->lp * (v->pe > t ? v->pe : t);
        v->env *= c->dec;
        v->on = v->env > 1e-5f || v->pe > 1e-5f;
    }
    v->pe *= c->dec2;
    return x * c->noise;
}
#endif
BRK_INL float voice_out(pv_t *v, const pc_t *c, float x)
{
    float u = x * c->g, y;
#if DRF_DIRT
    if (c->dirt == DIRT_SOFT)
        y = soft(u) * c->make;
    else if (c->dirt == DIRT_HARD)
        y = brk_clampf(u, -1.0f, 1.0f);
    else if (c->dirt == DIRT_FOLD) {
        float t = 0.25f * u + 0.25f;
        t -= (float)(int32_t)(t + 1000.0f) - 1000.0f;
        y = 1.0f - 4.0f * brk_absf(t - 0.5f);
    } else {
        if (!(v->ln % 3u)) {
            float q = brk_clampf(u, -1.0f, 1.0f) * 16.0f;
            v->bits = (float)(int32_t)(q + (q < 0.0f ? -0.5f : 0.5f)) * (1.0f / 16.0f);
        }
        y = v->bits;
    }
#else
    y = soft(u) * c->make;
#endif
#if DRF_LIFT
    if (c->lift > 0.0f) {
        float a = brk_absf(y);
        v->lenv += (a - v->lenv) * (a > v->lenv ? 0.05f : 0.0008f);
        if (!(v->ln & 15u))
            v->lg = brk_clampf(brk_exp2f(c->lift * (-2.0f - brk_log2f(v->lenv + 1e-3f))), 0.3f, 6.0f);
        y *= v->lg;
    }
#endif
    v->ln++;
    return y * c->lvl;
}
/* n samples of a voice between two hits, added to out */
#define VOICE_RUN(tick)                                                                     \
    uint32_t i;                                                                             \
    for (i = 0; i < n && (v->on || brk_absf(v->declick) > 1e-6f || v->last != 0.0f); i++) { \
        float x = v->on ? voice_out(v, c, tick) : 0.0f;                                     \
        v->last = x;                                                                        \
        out[i] += x + v->declick;                                                           \
        v->declick *= 0.985f;                                                               \
    }
#if DRF_SYN
#if DRF_RAM
BRK_RAM
#else
static __attribute__((noinline))
#endif
void perc_syn_run(uint32_t k, pv_t *v, const pc_t *c, float *out, uint32_t n)
{
    VOICE_RUN(k == PV_SNARE ? snare_tick(v, c) : k == PV_CLAP ? clap_tick(v, c) : hat_tick(v, c))
}
static void (*volatile syn_run_p)(uint32_t, pv_t *, const pc_t *, float *, uint32_t) = perc_syn_run;
#endif
#if HAS_SMP
static __attribute__((noinline)) void smp_run(pv_t *v, const pc_t *c, float *out, uint32_t n)
{
    VOICE_RUN(sample_tick(v, c))
}
#endif
static void voice_run(uint32_t k, pv_t *v, const pc_t *c, float *out, uint32_t n);
#include "perc_lab.inc"
static void voice_run(uint32_t k, pv_t *v, const pc_t *c, float *out, uint32_t n)
{
#if HAS_SMP
    if (c->src) {
        smp_run(v, c, out, n);
        return;
    }
#endif
#if !LAY_NO_LAB
    if (v->l.lon && !(k == PV_SNARE ? c->l.l_on : c->l.on)) {   /* (what kept it sounding taken away under it) */
        v->l.lon = 0u;
        v->on = v->env > 1e-5f || (k == PV_SNARE ? v->env2 > 1e-5f : k == PV_CLAP && (v->pe > 1e-5f || v->ph[1] < 3.0f));
    }
    if (c->l.on) {
        lab_run(k, v, c, out, n);
        return;
    }
#endif
#if DRF_SYN
    syn_run_p(k, v, c, out, n);
#endif
    (void)k;
}

BRK_COLD void perc_init(void)
{
    uint32_t k;
    for (k = 0; k < 3u; k++) {
        pv[k].on = 0u;
        pv[k].last = pv[k].declick = 0.0f;
        pv[k].lg = 1.0f;
    }
    for (k = 0; k < PERC_VOICES; k++)
        hits_seen[k] = p_hits[k];
#if !LAY_NO_ROOM
    room_init();
#endif
}
BRK_COLD void perc_set(const perc_t *p)
{
    *(perc_t *)&p_p = *p;
    p_gen++;
}
void perc_hit(uint32_t voice)
{
    if (voice <= PV_STAB)
        p_hits[voice]++;
}
static const float *vs_sp;               /* the vinyl's speed a sample */
static uint32_t vs_ph;                   /* (16.16) */
static float vs_a, vs_b;
void perc_speed(const float *sp) { vs_sp = sp; }
static volatile uint8_t p_hush;
void perc_hush(void) { p_hush = 1u; }

static pc_t pc_c[PERC_VOICES];
static uint32_t pc_gen;
#if DRF_BRK
static const brk_break_t *hb;            /* (the break the hits sounding come from) */
#endif
BRK_COLD void perc_render(float *out, uint32_t n, const uint16_t *at, const uint8_t *who, uint32_t nat)
{
    uint16_t ta[9];
    uint8_t tw[9];
    uint32_t i, j, k, m = n, nh = 0u;
    if (pc_gen != p_gen) {
        perc_t s = *(const perc_t *)&p_p;
        pc_gen = p_gen;
        for (k = 0; k < PV_STAB; k++) {
            pc_make(k, &s.v[k], s.volume, &pc_c[k]);
#if LB_BHIT
            if (pc_c[k].src == PX_SAMPLE && !pc_c[k].sdat && pv[k].on && !pv[k].pcm) {   /* (a hit about to be written over: let go) */
                pv[k].declick = pv[k].last;
                pv[k].on = 0u;
            }
#endif
        }
        pc_make(PV_HAT, &s.v[PV_STAB], s.volume, &pc_c[PV_STAB]);   /* (the hat open) */
    }
    if (p_hush) {
        p_hush = 0u;
        for (k = 0; k < 3u; k++) {
            pv[k].on = 0u;
            pv[k].last = pv[k].declick = 0.0f;
        }
    }
    tw[0] = 0u;                          /* the keys' and MIDI's hits: now */
    ta[0] = 0u;
    for (k = 0; k <= PV_STAB; k++)
        if (p_hits[k] != hits_seen[k]) {
            hits_seen[k] = p_hits[k];
            tw[0] |= (uint8_t)(1u << k | (k == PV_STAB ? 1u << PV_HAT : 0u));
            nh = 1u;
        }
    for (i = 0; i < n; i++)
        out[i] = 0.0f;
    if (vs_sp) {                         /* the vinyl: as many of their samples as it turns, the hits on them */
        for (i = j = m = 0u; i < n; i++) {
            for (; j < nat && at[j] <= i && nh < 9u; j++) {
                ta[nh] = (uint16_t)m;
                tw[nh++] = who[j];
            }
            vs_ph += (uint32_t)(vs_sp[i] * 65536.0f);
            if (vs_ph >= 65536u) {
                vs_ph -= 65536u;
                m++;
            }
        }
    } else
        for (j = 0; j < nat && nh < 9u; j++) {
            ta[nh] = at[j];
            tw[nh++] = who[j];
        }
#if DRF_BRK
    {
        const brk_break_t *b = brk_get_break();
#if LB_BHIT                              /* (28 Dec 2026: and a hit that would read past what is written of its second bar, written over by a drum's hit read
                                          * there (ui/perchit.c) or by a change: it played the other break) */
        const int16_t *end = b != hb ? 0 : b && b->wr ? b->pcm + ((uint32_t)b->wr << BRK_WR_SH) : (const int16_t *)~(uintptr_t)1u;
        hb = b;
        for (k = 0; k < 3u; k++)
            if (pv[k].pcm && pv[k].on && pv[k].pcm + pv[k].spos + (uint32_t)((float)m * pv[k].sstep) + 2u > end) {
                pv[k].declick = pv[k].last;
                pv[k].on = 0u;
            }
#else
        if (b != hb) {                   /* (another break: the old one's hits let go, its samples being written over) */
            hb = b;
            for (k = 0; k < 3u; k++)
                if (pv[k].pcm && pv[k].on) {
                    pv[k].declick = pv[k].last;
                    pv[k].on = 0u;
                }
        }
#endif
    }
#endif
    for (k = 0; k < 3u; k++) {
        pv_t *v = &pv[k];
        for (i = j = 0u; j <= nh; j++) {
            uint32_t to = j < nh ? (ta[j] < m ? ta[j] : m) : m;
            if (j < nh && !(tw[j] >> k & 1u))
                continue;
#if !LAY_NO_ROOM
            const pc_t *c = &pc_c[k == PV_HAT && v->op ? PV_STAB : k];
            if (c->room > 0.0f)
                room_voice(k, v, c, out, i, to - i);
            else
#endif
            voice_run(k, v, &pc_c[k == PV_HAT && v->op ? PV_STAB : k], out + i, to - i);
            i = to;
            if (j < nh) {
                v->op = k == PV_HAT && tw[j] >> PV_STAB & 1u;
                pv_hit(v, k, &pc_c[v->op ? PV_STAB : k]);
            }
        }
    }
#if !LAY_NO_ROOM
    if (rm_open || rm_g > 1e-4f || pc_c[0].room > 0.0f || pc_c[1].room > 0.0f || pc_c[2].room > 0.0f)
        room_run(out, m, ta, tw, nh, pc_c);
#endif
    if (vs_sp) {                         /* (read between two of them, from the end back: in place) */
        float a = vs_b, b = m ? out[m - 1u] : vs_b, a1 = m > 1u ? out[m - 2u] : vs_b;
        uint32_t ph = vs_ph;
        for (i = n; i-- > 0u;) {
            float hi = m ? out[m - 1u] : vs_b, lo = m > 1u ? out[m - 2u] : m ? vs_b : vs_a;
            uint32_t st = (uint32_t)(vs_sp[i] * 65536.0f);
            out[i] = (lo + (hi - lo) * (float)ph * (1.0f / 65536.0f)) * (vs_sp[i] < 0.02f ? vs_sp[i] * 50.0f : 1.0f);
            if (ph < st) {
                ph += 65536u;
                m--;
            }
            ph -= st;
        }
        vs_a = a1;
        vs_b = b;
        (void)a;
    } else {
        vs_ph = 0u;
        vs_a = vs_b = out[n - 1u];
    }
}

/* the picture: a hit's bands a column, a slice at a time, in brk_pic_mem */
typedef struct {
    pc_t c;
    pv_t v;
    uint32_t voice, n, per, i, s, on, bi;
    float l1, l2, e[4], pk[4], buf[16];
    uint8_t (*col)[4];
} pp_t;
_Static_assert(sizeof(pp_t) <= sizeof brk_pic_mem, "the drums' picture's work fits brk_pic_mem");
#define pp (*(pp_t *)brk_pic_mem)
BRK_COLD void perc_pic_start(uint32_t voice, const perc_voice_t *s, uint8_t (*col)[4], uint32_t n, uint32_t ms)
{
    uint32_t i;
    for (i = 0; i < sizeof(pp_t) / 4u; i++)
        ((uint32_t *)brk_pic_mem)[i] = 0u;
    pp.voice = voice % 3u;
    pc_make(pp.voice, s, 1.0f, &pp.c);
    pp.v.lg = 1.0f;
    pv_hit(&pp.v, pp.voice, &pp.c);
    pp.n = n;
    pp.per = ms * (BRK_SR / 1000u) / (n ? n : 1u);
    pp.col = col;
    pp.on = n && pp.per;
    pp.bi = 16u;
}
BRK_COLD int perc_pic_step(uint32_t ticks)
{
    static const float G[4] = {300.0f, 380.0f, 520.0f, 255.0f};
    uint32_t j;
    while (pp.on && ticks--) {
        float x, b[4];
        if (pp.bi >= 16u) {
            for (j = 0; j < 16u; j++)
                pp.buf[j] = 0.0f;
            voice_run(pp.voice, &pp.v, &pp.c, pp.buf, 16u);
            pp.bi = 0u;
        }
        x = pp.buf[pp.bi++];
        pp.l1 += (x - pp.l1) * 0.0285f;
        pp.l2 += (x - pp.l2) * 0.356f;
        b[0] = brk_absf(pp.l1);
        b[1] = brk_absf(pp.l2 - pp.l1);
        b[2] = brk_absf(x - pp.l2);
        b[3] = brk_absf(x);
        for (j = 0; j < 4u; j++) {
            pp.e[j] = b[j] > pp.e[j] ? b[j] : pp.e[j] * 0.9985f;
            pp.pk[j] = pp.e[j] > pp.pk[j] ? pp.e[j] : pp.pk[j];
        }
        if (++pp.s < pp.per)
            continue;
        for (j = 0; j < 4u; j++) {
            pp.col[pp.i][j] = (uint8_t)brk_clampf(pp.pk[j] * G[j], 0.0f, 255.0f);
            pp.pk[j] = 0.0f;
        }
        pp.s = 0u;
        if (++pp.i >= pp.n)
            pp.on = 0u;
    }
    return !pp.on;
}
#if defined LB_BIG && LB_BIG             /* (the VST's core: the same columns in one go, its own memory: another thread asks) */
void perc_rgb(uint32_t voice, const perc_voice_t *s, uint8_t (*col)[4], uint32_t n, uint32_t ms)
{
    static const float G[4] = {300.0f, 380.0f, 520.0f, 255.0f};
    pc_t c;
    pv_t v;
    float l1 = 0.0f, l2 = 0.0f, e[4] = {0.0f, 0.0f, 0.0f, 0.0f}, buf[16], x, b[4];
    uint32_t i, j, k, bi = 16u, per = ms * (BRK_SR / 1000u) / (n ? n : 1u);
    voice %= 3u;
    for (i = 0; i < sizeof v / 4u; i++)
        ((uint32_t *)(void *)&v)[i] = 0u;
    pc_make(voice, s, 1.0f, &c);
    v.lg = 1.0f;
    pv_hit(&v, voice, &c);
    for (i = 0; i < n; i++) {
        float pk[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        for (k = 0; k < per; k++) {
            if (bi >= 16u) {
                for (j = 0; j < 16u; j++)
                    buf[j] = 0.0f;
                voice_run(voice, &v, &c, buf, 16u);
                bi = 0u;
            }
            x = buf[bi++];
            l1 += (x - l1) * 0.0285f;
            l2 += (x - l2) * 0.356f;
            b[0] = brk_absf(l1);
            b[1] = brk_absf(l2 - l1);
            b[2] = brk_absf(x - l2);
            b[3] = brk_absf(x);
            for (j = 0; j < 4u; j++) {
                e[j] = b[j] > e[j] ? b[j] : e[j] * 0.9985f;
                pk[j] = e[j] > pk[j] ? e[j] : pk[j];
            }
        }
        for (j = 0; j < 4u; j++)
            col[i][j] = (uint8_t)brk_clampf(pk[j] * G[j], 0.0f, 255.0f);
    }
}
#endif

/* the built-in sounds: level, tune, decay, tone, snap (the hat's cut, the clap's spread), drive, in hundredths (divided, not times 0.01:
 * 0.9.138's values to the last bit, which the saves and the defaults hold) */
static const uint8_t PRESET[PV_STAB][PERC_PRESETS][6] = {
    {{80, 36, 50, 60, 60, 10}, {75, 65, 20, 70, 70, 20}, {85, 25, 65, 35, 45, 30}, {85, 55, 45, 60, 75, 85}},
    {{60, 65, 25, 60, 70, 0}, {60, 35, 18, 20, 45, 10}, {55, 65, 68, 60, 70, 0}, {65, 80, 15, 85, 70, 80}},
    {{75, 35, 45, 40, 45, 10}, {75, 36, 48, 50, 43, 10}, {70, 60, 15, 55, 20, 10}, {80, 30, 65, 35, 70, 30}}};
BRK_COLD void perc_preset(perc_voice_t *v, uint32_t voice, uint32_t i)
{
    uint32_t j;
    for (j = 0; j < 6u; j++)
        ((float *)(void *)v)[j] = voice < PV_STAB ? (float)PRESET[voice][i % PERC_PRESETS][j] / 100.0f : 0.0f;
}
const uint8_t PERC_DEF[PERC_VOICES] = {0u, 0u, 1u, 0u};
BRK_COLD void perc_defaults(perc_t *p)
{
    uint32_t k;
    for (k = 0; k < PERC_VOICES; k++)
        perc_preset(&p->v[k], k, PERC_DEF[k]);
    p->volume = 0.8f;
}
