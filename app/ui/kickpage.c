/* SPDX-License-Identifier: MPL-2.0 */
/* kickpage.c (24 Dec 2026): EDIT's KICK, its door (ui/page.h, D_KP). (Part of app.c's unity: included at kick.c's end.) Seven tabs, the
 * twenty-five parts of the plan (evo SPEC 2.2) and five more while the kick uses them. Nothing of a sound is kept or worked out here. A card
 * is an ADDRESS, {old part, its knob}: the number the Studio, the VST and the notes know that setting by. Its word, its value, its bar and
 * its turn are the functions' of before, asked with the screen's bytes put on that part and given back after (ka_name .. ka_turn). What is
 * new is where each one stands (KN), the word of those that weren't plain (KW), and MORE (MR_*), which walks what has no page of its own */
static void kick_clip(void);             /* (main.c, kkeys.c) */
static int drum_hear_key(uint32_t i);
static void drum_hear(uint32_t i);
enum { KD_SOUND, KD_MAKE, KD_LEVEL, KD_MORE, KD_HIT, KD_PUNCH, KD_TOK, KD_SUB, KD_PITCH, KD_SHAPE, KD_BASS, KD_GRIT, KD_TAIL, KD_END,
       KD_GATE, KD_STACK, KD_DRIVE, KD_DISTO, KD_SCREAM, KD_HARM, KD_WRECK, KD_XSUB, KD_LAST, KD_WAVE, KD_DENV, KD_PRE, KD_MID,
#if LB_KEQ_TY
       KD_MTY,                           /* (27 Dec 2026: what each of the MID EQ's bands is) */
#endif
       KD_EQ, KD_FX1, KD_FX2, KD_N };
#define K_(p, k) (uint8_t)((p) * 4u + (k) - 1u)   /* the old part p's knob k, 1..4 */
enum { K_NO = 0xFFu, K_BAND = 0xFEu, K_SET = 0xFDu, K_METER = 0xFCu, K_CORE2 = 0xFBu, K_O = 0xF7u };
                                         /* no card; the band an EQ's page has in hand; MORE's setting; the CUSTOMs' METER and 2ND CORE, which are
                                          * no part's; from K_O the four knobs MOTEUR 2 took, still heard: SCREAM's three of before HIT, FADE and
                                          * TAME (17.2 .. 17.4), the SUB's TONE where a type has COLOUR (1.4) */
#if LB_KM3
enum { K_EVO = 0xD0u, K_LCH, K_MOVE };   /* (27 Dec 2026, the second round's cards, kick_src_t's evo lch mov, no old part's: ka_in gives MOTEUR
                                          * 2's id for it, k2_new) */
#endif
#if LB_KEQ_TY
enum { K_MT = 0xD3u };                   /* (the same day: .. 0xD6, MID TYPE's four, no old part's: here alone, mt_*) */
#endif
#define K_TABLE (uint8_t)(LB_CUT_WT ? 0xFFu : K_(46, 4))   /* (WAVE's TABLE: the CUSTOMs have CLASSIC alone, no card) */
static const uint8_t KN[KD_N][4] = {
    {K_(32, 1), K_(32, 2), K_(32, 3), K_(32, 4)},   /* SOUND */
    {K_(51, 1), K_(51, 2), K_(51, 3), K_(51, 4)},   /* MAKE */
    {K_(48, 1), K_(48, 2), K_(48, 3), K_(48, 4)},   /* LEVEL */
    {K_SET, K_NO, K_NO, K_NO},                      /* MORE: MR_K */
    {K_(7, 1), K_(7, 2), K_(7, 3), K_(7, 4)},       /* HIT */
    {K_(3, 1), K_(3, 2), K_(3, 3), K_(4, 2)},       /* PUNCH (a mode's fourth: 3.4) */
    {K_(33, 1), K_(33, 2), K_(33, 3), K_(33, 4)},   /* TOK */
    {K_(1, 1), K_(1, 2), K_(1, 3), K_(1, 4)},       /* SUB */
    {K_(18, 1), K_(18, 2), K_(28, 2), K_(19, 4)},   /* PITCH */
    {K_(18, 3), K_(18, 4), K_(19, 3), K_NO},        /* SHAPE */
    {K_(19, 1), K_(19, 2), K_(20, 2), K_(20, 3)},   /* BASS */
    {K_(5, 1), K_(5, 2), K_(5, 3), K_(5, 4)},       /* GRIT */
    {K_(28, 1), K_(29, 4), K_(29, 3), K_(1, 3)},    /* TAIL */
#if LB_K4_MOVE
    {K_(28, 4), K_(29, 1), K_(29, 2), K_MOVE},      /* END */
#else
    {K_(28, 4), K_(29, 1), K_(29, 2), K_NO},        /* END */
#endif
    {K_(34, 1), K_(34, 2), K_(34, 3), K_(34, 4)},   /* GATE */
    {K_(30, 1), K_(30, 2), K_(30, 3), K_(30, 4)},   /* STACK */
    {K_(9, 4), K_(16, 2), K_(2, 2), K_(15, 1)},     /* DRIVE */
    {K_(16, 1), K_(15, 2), K_(15, 3), K_(16, 3)},   /* DISTO */
    {K_(17, 1), K_(17, 2), K_(17, 3), K_(17, 4)},   /* SCREAM */
    {K_(44, 1), K_(44, 2), K_(44, 3), K_(44, 4)},   /* HARM */
    {K_(39, 1), K_(39, 2), K_(39, 3), K_(39, 4)},   /* WRECK */
    {K_(37, 1), K_(37, 2), K_(37, 3), K_(37, 4)},   /* XSUB */
#if LB_KM3
    {K_(50, 4), K_LCH, K_EVO, K_(50, 1)},           /* LAST (its CLIP's PUSH and OUT: MORE, CLIP) */
#else
    {K_(50, 4), K_(50, 1), K_(50, 2), K_(50, 3)},   /* LAST */
#endif
    {K_(46, 1), K_(46, 2), K_(46, 3), K_TABLE},     /* WAVE */
    {K_(45, 1), K_(45, 2), K_(45, 3), K_(45, 4)},   /* DRIVE ENV */
    {K_(35, 1), K_(35, 2), K_(35, 3), K_BAND},      /* PRE EQ: LOW's; MID 36, HIGH 38 */
    {K_(49, 2), K_(49, 3), K_(49, 4), K_(49, 1)},   /* MID EQ */
#if LB_KEQ_TY
    {K_MT, K_MT + 1u, K_MT + 2u, K_MT + 3u},        /* MID TYPE */
#endif
    {K_(40, 1), K_(40, 2), K_(40, 3), K_BAND},      /* KICK EQ: LOW's; MID 41, HIGH 42; ALL: its LEVEL, 40.4 */
    {K_(13, 1), K_(13, 2), K_(13, 3), K_(13, 4)}, {K_(14, 1), K_(14, 2), K_(14, 3), K_(14, 4)}};   /* FX1, FX2 */
/* the words that weren't plain, by their address, and what the header says of those cards; every other keeps its own (KN_KICK, which the
 * Studio and the VST read too) */
static const uint8_t KW_A[] = {K_(51, 3), K_(34, 1), K_(9, 4), K_(15, 1), K_(15, 2), K_(16, 1), K_(46, 2), K_(16, 4), K_(37, 2),
                               K_(37, 3), K_(37, 4), K_(47, 4), K_(16, 2), K_(16, 3), K_O, K_O + 1u, K_O + 2u, K_O + 3u};
static const char *const KW[] = {"TONE", "GATE", "DRIVE", "DISTO", "KEEP SUB", "GAIN", "GAIN", "D+ TAIL", "LEVEL", "DIRT", "DECAY",
                                 "HQ 2X", "TYPE", "SCREECH", "KEEP SUB", "FROM", "PUSH", "TONE"};
_Static_assert(sizeof KW / sizeof KW[0] == sizeof KW_A, "KW: a word an address");
static const char *const KQ_BAND[4] = {"LOW", "MID", "HIGH", "ALL"};
                                         /* (kq_b, kick.c: the band in hand, not saved: PRE EQ's 0..2, KICK EQ's 0..3; MID EQ's is me_band) */

/* MORE: the settings with no page of their own, in this order; those the kick uses come first */
enum { MR_GRIT, MR_STACK, MR_DENV, MR_TOK, MR_WAVE, MR_SFX, MR_GFX, MR_HFX, MR_PFX, MR_SUS, MR_PITCH, MR_REV, MR_PUNCH, MR_CLEAN,
#if LB_KM3
       MR_CLIP,
#endif
       MR_SCR, MR_SUB,
#if LAY_CPU
       MR_SYS, MR_METER,                 /* (the CUSTOMs') */
#endif
       MR_N };
static const uint8_t MR_K[MR_N][4] = {   /* its knobs; its own page while it is in use (0: none) */
    {K_(5, 1), K_(5, 3), K_(5, 4), KD_GRIT}, {K_(30, 1), K_(30, 2), K_(30, 3), KD_STACK}, {K_(45, 1), K_(45, 2), K_(45, 3), KD_DENV},
    {K_(33, 1), K_(33, 3), K_(33, 4), KD_TOK}, {K_(46, 1), K_(46, 3), K_TABLE, KD_WAVE}, {K_(2, 1), K_(2, 2), K_(2, 4), 0u},
    {K_(6, 1), K_(6, 2), K_(6, 4), 0u}, {K_(8, 1), K_(8, 2), K_(8, 4), 0u}, {K_(4, 1), K_(4, 2), K_(4, 4), 0u},
    {K_(15, 4), K_(16, 4), K_NO, 0u}, {K_(28, 3), K_(20, 1), K_NO, 0u}, {K_(20, 4), K_NO, K_NO, 0u}, {K_(3, 4), K_NO, K_NO, 0u},
    {K_(26, 1), K_(26, 2), K_(26, 3), 0u},
#if LB_KM3
    {K_(50, 1), K_(50, 2), K_(50, 3), 0u},
#endif
    {K_O, K_O + 1u, K_O + 2u, 0u}, {K_O + 3u, K_NO, K_NO, 0u},
#if LAY_CPU
    {K_(47, 4), K_(47, 2), K_(47, 1), 0u}, {K_METER, K_CORE2, K_NO, 0u},
#endif
};
#if LAY_CPU && !LB_HQ
#define hq_on() 0                        /* (LOAF BREAKER GK: its kick is GABBERKIX's) */
#endif
static uint8_t mr_at, mr_k;              /* the one in hand; the kick it was picked on, + 1 */
static uint32_t kp_addr(uint32_t p, uint32_t k)
{
    uint32_t a = KN[p][k];
    if (p == KD_MORE && k)
        return MR_K[mr_at][k - 1u];
    if (p == KD_PUNCH && k == 3u && k2_mode(1u))
        return K_(3, 4);
    if (p == KD_PRE && k < 3u)
        return a + (kq_b[0] == 2u ? 3u : kq_b[0]) * 4u;
    if (p == KD_EQ && k < 3u)
        return kq_b[1] < 3u ? a + kq_b[1] * 4u : k ? K_NO : K_(40, 4);
    return a;
}
/* where the KICK's screen is, for ui/page.c, and to go there: ui.ksect its tab of the seven (R_KP + it), ui.kpos[] the part each was left
 * on; ksect past them: no tab, an old part shown by its number (a scenario's), the page and the knobs of before */
static uint32_t kp_where(uint32_t *q)
{
    *q = ui.ksect < 7u ? ui.kpos[ui.ksect] : 0u;
    return ui.ksect;
}
static void kp_go(uint32_t s, uint32_t q)   /* (the bytes alone, nothing said) */
{
    uint32_t p = ROW[R_KP + s].first + q, a = kp_addr(p, 0u);
    /* the old part whose bytes the picture, AUTO GAIN, the CPU page's co_touch read: K1's; but DISTO + and FX1, FX2, whose pages draw
     * something else than the kick, and MORE. (XSUB keeps its own: where it crosses, FLEXOR's ask of 0.9.82) */
    (void)kp_by_number(p == KD_MORE ? (LAY_CPU && mr_at > MR_SUB ? KP_PART_CPU : KP_PART_PRESET) : p == KD_DISTO ? 15u :
#if LB_KEQ_TY
                       p == KD_MTY ? KP_PART_MEQ :
#endif
                       p >= KD_FX1 ? 44u : a >> 2);
    ui.page = PG_KICK;
    ui.ksect = (uint8_t)s;
    ui.kpos[s] = (uint8_t)q;
}
static void kick_part_set(uint32_t p)    /* the screen on old part p: the page that has its four knobs as they were, else by its number */
{
#if LB_NOKICK                             /* (LOAF BREAKER BREAK: no kick menu) */
    (void)p; return;
#endif
    uint32_t s, q, k, a = K_(p, 1);
    for (s = 0; s < 7u; s++)
        for (q = 0; q < ROW[R_KP + s].n; q++) {
            const uint8_t *n = KN[ROW[R_KP + s].first + q];
            for (k = 0; k < 4u && n[k] == a + k; k++)
                ;
            if (k == 4u) {
                kp_go(s, q);
                page_say();
                return;
            }
        }
    (void)kp_by_number(p);
    page_say();
}

static int mr_dead(uint32_t i)           /* (a layer's effect, the 909 PUNCH's TONE: nothing to work on while a mode has the layer; the SUB's
                                          * TONE: the 909 has it on its page, SAW DEEP and REESE don't read it) */
{
    return (i == MR_HFX && k2_mode(2u)) || ((i == MR_PFX || i == MR_PUNCH) && k2_mode(1u)) || (i == MR_SUB && k2_mode(0u) < KSM_GROWL);
}
static int mr_grit(void)                 /* the GRIT, but for the one a ready kick brings and nobody hears, its four values as they came */
{
    static const uint8_t P[6] = {8u, 1u, 2u, 9u, 10u, 11u};   /* 909 DRIVE TECHNO EARLY HC GABBER MILLENNIUM DOOMCORE */
    const kick_layer_t *l = &set.kick.l[KL_GRIT];
    kick_t k;
    uint32_t i;
    if (l->level < 0.005f)
        return 0;
    for (i = 0; i < sizeof P; i++) {
        k = set.kick;
        kick_preset(&k, P[i]);
        if (!memcmp(&k.l[KL_GRIT], l, 4u * sizeof(float)))   /* (its LEVEL PITCH DECAY TONE, the first four of kick_layer_t) */
            return 0;
    }
    return 1;
}
static int mr_on(uint32_t i)             /* is it in use, on the kick playing? */
{
    static const uint8_t Y[4] = {KL_SUB, KL_GRIT, KL_CLICK, KL_PUNCH};
    const kick_t *k = &set.kick;
    const kick_layer_t *l = &k->l[i == MR_SUB ? KL_SUB : Y[(i - MR_SFX) & 3u]];   /* (its layer: at LEVEL 0 nothing of it is heard) */
    const kick_wv_t *w = kwv_now();
    if (mr_dead(i))
        return 0;
    switch (i) {
    case MR_GRIT: return mr_grit();
    case MR_STACK: return klab.cur.src != 0u;
    case MR_DENV: return set2.kps[ks_now()].de[0] != 0u;
    case MR_TOK: return kx2_now()->tok != 0u;
    case MR_WAVE: return dt_table() || dt_pos() % 10u || (KICK_WV_ON(w) && w->scan);   /* (a table, or between two of TYPE's curves) */
    case MR_SFX: case MR_PFX: if (l->fx == KFX_DRIVE) return 0;   /* (their DRIVE has its card: DRIVE, PUNCH) */
    /* fall through */
    case MR_GFX: case MR_HFX: return l->level >= 0.005f && l->fx != KFX_OFF && l->wet >= 0.005f;
    case MR_SUS: return KICK_T_SUS(k) || KICK_T_TAIL(k);
    case MR_PITCH: return klab.cur.curve || set.kbass[0];
    case MR_REV: return set.kbass[1] && set.kbass[3] != 50u;
    case MR_PUNCH: case MR_SUB: return l->level >= 0.005f && brk_fabsf(l->tone - 0.5f) > 0.005f;
    case MR_CLEAN: return set.csub || set.kmorph;
#if LB_KM3
    case MR_CLIP: return kme_now()->clip != 0u;
#endif
    case MR_SCR: return KICK_TERROR2(k) && (KICK_T2_SUB(k) || KICK_T2_SCREAM(k) || KICK_T2_PUSH(k));
#if LAY_CPU
    case MR_SYS: return co_mask() || hq_on();
    case MR_METER: return ui.meter_on;
#endif
    default: return 0;
    }
}
static uint32_t mr_ord(uint8_t *o)       /* their order now: in use, then the others (the CUSTOMs' SYSTEM and METER at the right end, on or
                                          * not: HQ 2X turned on moved SYSTEM among the first, METER was no more one step after); how many */
{
    uint32_t n = 0u, i, u;
    for (u = 2u; u--; )
        for (i = 0; i < MR_N; i++)
            if (!mr_dead(i) && (uint32_t)(i <= MR_SUB && mr_on(i)) == u)
                o[n++] = (uint8_t)i;
    return n;
}
static void mr_walk(int32_t d)           /* K1: the next one, its name and its sentence said. It writes nothing */
{
    uint8_t o[MR_N];
    uint32_t n = mr_ord(o), i = 0u;
    while (i < n - 1u && o[i] != mr_at)
        i++;
    mr_at = o[clamp((int32_t)i + d, 0, (int32_t)n - 1)];
    kp_go(0u, KD_MORE);                  /* (the picture's: SYSTEM has the CPU's figures) */
    ui.msg_until = 0u;                   /* (what the knob turned before was saying: over, as page_say) */
    head_say(MR_NAME[mr_at], MR_K[mr_at][3] ? KP_SAY[MR_K[mr_at][3]] : MR_SAY[mr_at - MR_SFX], 3500u);
}

/* an address asked, as its old part answers: the screen's bytes on it, then back */
static int ka_in(pos_t *w, uint32_t a)   /* (.. its knob, 0..3; ka_out after) */
{
    pos_get(w);
    k2_old = (uint8_t)(a - K_O < 4u);    /* (one that MOTEUR 2 took: as if it had not) */
#if LB_KM3
    if (a >= K_EVO && a <= K_MOVE)       /* (k2_id says it; on any part) */
        k2_new = (uint8_t)(K2_EVO + a - K_EVO), a = K_(28, 4);
#endif
    a = !k2_old ? a : a == K_O + 3u ? K_(1, 4) : a - K_O + K_(17, 2);
    (void)kp_by_number(a >> 2);
    return (int)(a & 3u);
}
static void ka_out(const pos_t *w)
{
    k2_old = 0u;
#if LB_KM3
    k2_new = 0u;
#endif
    pos_put(w);
}
static const char *ka_name(uint32_t a)
{
    pos_t w;
    int i = ka_in(&w, a);
    const char *n = IS_KFX() ? fx_param_name(fx_foc(), i) : kick_knob_name(i);
    ka_out(&w);
    return n && n[0] ? n : 0;
}
static void ka_value(uint32_t a, char *t)
{
    pos_t w;
    int i;
    if (a == K_(37, 1) && kpx_now()->xo) {   /* (X FREQ held off by its key: what comes back, as every other card) */
        t[0] = 0;
        hz_text(35.0f + 5.0f * (float)kpx_now()->xo, t);
        return;
    }
    i = ka_in(&w, a);
    if (IS_KFX())
        fx_value(fx_foc(), i, t);
    else
        kick_value(i, t);
    ka_out(&w);
}
static float ka_norm(uint32_t a)
{
    pos_t w;
    int i = ka_in(&w, a);
    const brk_fxslot_t *s = fx_sl(fx_foc());
    float v;
    if (!IS_KFX())
        v = kick_knob_f(i);
    else if (!s->type || (s->type == FXT_DRIVE && i == 1))
        v = -1.0f;
    else {
        v = i == 3 ? s->mix : s->p[s->type == FXT_DRIVE && i == 2 ? 1 : i];   /* (as main.c foot_norm: DRIVE's three as LFO's) */
        if (s->type == FXT_EQ ? i < 3 : s->type == FXT_FLANGER && i == 2)
            foot_bip = 1u;               /* (EQ's gains, FEEDBK: both ways, as every such card of EDIT: 25 Dec 2026) */
    }
    ka_out(&w);
    return v;
}
static void ka_turn(uint32_t a, int32_t d)
{
    pos_t w;
    int i = ka_in(&w, a);
    if (IS_KFX())
        fx_knob_turn(fx_foc(), i, d);
    else
        kick_knob_turn(i, d);
    ka_out(&w);
}

/* a layer's own effect as a DRIVE on a card of its own: SUB DRIVE (DRIVE), the PUNCH's (PUNCH). Its EFFECT and its WET stand in MORE */
static kick_layer_t *ld_at(uint32_t p, uint32_t a)
{
    return p == KD_DRIVE && a == K_(2, 2) ? &set.kick.l[KL_SUB] : p == KD_PUNCH && a == K_(4, 2) ? &set.kick.l[KL_PUNCH] : 0;
}
static int ld_on(const kick_layer_t *l) { return l->fx == KFX_DRIVE && l->wet >= 0.005f; }   /* (WET at 0: silent, so it reads OFF) */
static void ld_turn(kick_layer_t *l, int32_t d)
{
    uint32_t y = (uint32_t)(l - set.kick.l);
    if (!ld_on(l)) {
        if (d < 0)
            return;
        if (l->fx != KFX_DRIVE) {        /* (the effect that was there remembered, DRIVE as it was left, as EFFECT's wheel does) */
            kfx_mem_put(y, l);
            l->fx = KFX_DRIVE;
            if (!kfx_mem_get(y, l))
                l->fb = 0.5f, l->wet = 1.0f;
        }
        if (l->wet < 0.005f)
            l->wet = 1.0f;
        l->fa = 0.0f;
    }
    f1_pct(&l->fa, d);
    if (d < 0 && l->fa <= 0.0f)
        l->fx = KFX_OFF;
}

/* the door */
static int kp_here(uint32_t p)           /* (the five stages: while the kick uses them) */
{
    uint32_t i;
    for (i = 0; i <= MR_WAVE; i++)
        if (MR_K[i][3] == p)
            return mr_on(i);
    return 1;
}
static void kp_in(uint32_t p)            /* (MORE on another kick: on the first one it uses) */
{
    uint8_t o[MR_N];
    if (p != KD_MORE || mr_k == set.kslot + 1u)
        return;
    mr_k = (uint8_t)(set.kslot + 1u);
    (void)mr_ord(o);
    mr_at = o[0];
    kp_go(0u, KD_MORE);
}
static uint32_t kw_at(uint32_t a)        /* (its place in KW; past the last: none) */
{
    uint32_t i;
    for (i = 0; i < sizeof KW_A && KW_A[i] != a; i++)
        ;
    return i;
}
static const char *kw_name(uint32_t a)   /* an address's word: ours, or its own */
{
    uint32_t i = kw_at(a);
    return i < sizeof KW_A ? KW[i] : ka_name(a);
}
static const char *kp_name(uint32_t p, uint32_t k)
{
    uint32_t a = kp_addr(p, k);
    if (a == K_NO)
        return 0;
    if (a == K_SET)
        return "SETTING";
#if LAY_CPU
    if (a == K_METER || a == K_CORE2)
        return a == K_METER ? "METER" : "2ND CORE";
#endif
#if LB_KEQ_TY
    if (p == KD_MTY)
        return MT_BAND[k];
#endif
    if (p >= KD_PRE && p <= KD_EQ)
        return a == K_(40, 4) ? "LEVEL" : KQ_NAME[k];
    if (ld_at(p, a))
        return p == KD_DRIVE ? "SUB DRIVE" : "DRIVE";
    return kw_name(a);
}
/* three cards show what is heard, not their own setting: the SUB's PITCH once a NOTE is set, and it turns that note (kp_turn); the 909 PUNCH's
 * and the GRIT's in MODE CLEAN, which puts them an octave over the SUB (dsp/kick.c kc_make): that decides, they don't turn */
static int kp_clean(uint32_t a) { return klab.cur.mode == KTM_CLEAN && ((a == K_(3, 2) && !k2_mode(1u)) || a == K_(5, 2)); }
static float kp_sub_hz(void) { return klab.cur.note ? k2_note_hz() : kick_pitch_hz(KL_SUB, set.kick.l[KL_SUB].pitch); }
/* WHAT IS OFF (24 Dec 2026, evo SPEC 2.2). FLEXOR plays a kick bare and dressed, its stages taken off and put back on black keys: which are off is
 * part of the kick, and nothing said it. A line a stage: its key's function and that key's bit (set.selk_hi's 0x0n, kx2.px's xoff 0x1n, xoff2
 * 0x2n: heard only where a key of the layout does it, but PEQ's and XSB's), its bit on 0.9.138's CPU page (KICK_CO_*, 0: none), the cards it
 * takes out: from here, so many, twice. Its own page says it (kp_over), the others name it. Its cards turn as ever, and the key's switch stays
 * as the hand left it (25 Dec 2026); what no key can put back on, a turn does (of_on) */
#if LB_KEQ_TY
#define MT_4 K_MT, 4
#else
#define MT_4 0, 0
#endif
static const uint8_t OF[][7] = {
    {BKF_DRV, 0x05, 0, K_(9, 4), 1, 0, 0}, {BKF_DST, 0x04, KICK_CO_DISTO, K_(15, 1), 7, K_(46, 1), 4},
    {BKF_PEQ, 0x11, KICK_CO_PREEQ, K_(35, 1), 8, K_(38, 1), 4}, {BKF_XSB, 0x10, KICK_CO_XSUB, K_(37, 1), 4, 0, 0},
    {BKF_MEQ, 0x24, 0, K_(49, 2), 3, MT_4}, {BKF_DPL, 0x15, 0, K_(16, 1), 4, K_(46, 1), 4},
    {BKF_SCK, 0x14, KICK_CO_SCREECH, K_(16, 3), 1, 0, 0}, {BKF_SCR, 0x13, KICK_CO_SCREAM, K_(17, 1), 4, K_O, 3},
    {BKF_HRM, 0x12, KICK_CO_HARM, K_(44, 1), 4, 0, 0}, {BKF_WRK, 0x16, KICK_CO_WRECK, K_(39, 1), 4, 0, 0},
    {BKF_DEN, 0x20, KICK_CO_DENV, K_(45, 1), 4, 0, 0}, {BKF_SUB, 0x06, 0, K_(2, 1), 4, 0, 0},
    {BKF_PNC, 0x21, 0, K_(3, 1), 8, K_(32, 3), 1}, {BKF_GRT, 0x22, 0, K_(5, 1), 8, 0, 0},
    {BKF_CLK, 0x23, 0, K_(7, 1), 8, K_(32, 4), 1}, {BKF_MOD, 0x25, 0, K_(32, 2), 3, 0, 0},
    {0, 0, KICK_CO_RUMBLE, K_(19, 1), 2, 0, 0}, {0, 0, KICK_CO_ASYM, K_(19, 3), 1, 0, 0}, {0, 0, KICK_CO_TFILT, K_(29, 1), 2, 0, 0},
    {0, 0, KICK_CO_SPLIT, K_(28, 1), 1, K_(29, 4), 1}, {0, 0, KICK_CO_CSUB, K_(26, 1), 1, 0, 0}, {0, 0, KICK_CO_STACK, K_(30, 1), 4, 0, 0},
    {0, 0, KICK_CO_N, K_(13, 1), 4, 0, 0}, {0, 0, KICK_CO_N + 1, K_(14, 1), 4, 0, 0},   /* (FX1, FX2: 0.9.138's SEL + FX on their page) */
    {0, 0, KICK_CO_LFX, K_(2, 1), 4, K_(4, 1), 4}, {0, 0, KICK_CO_LFX, K_(6, 1), 4, K_(8, 1), 4}};
#define OF_N (sizeof OF / sizeof OF[0])
static uint8_t *of_at(uint32_t i)
{
    kick_px_t *x = kpx_now();
    return OF[i][1] < 0x10u ? &set.selk_hi : OF[i][1] < 0x20u ? &x->xoff : &x->xoff2;
}
static uint32_t of_by(uint32_t i)        /* 0: it plays; 1 a key of the player's holds it off; 2 no key can put it back: 0.9.138's CPU page, PEQ's or
                                          * XSB's switch without its key, the kick's own effect off: any of its cards turned does */
{
    const uint8_t *o = OF[i];
    const brk_fxslot_t *s = &set.kfx[(o[2] - KICK_CO_N) & 1u];
    if (o[2] >= KICK_CO_N)
        return s->type && !s->on ? 2u : 0u;
    if (o[1] && *of_at(i) >> (o[1] & 7u) & 1u && (o[1] >> 1 == 8u || bk_has(o[0])))
        return bk_has(o[0]) ? 1u : 2u;
    return o[2] && co_off(o[2]) && (o[2] != KICK_CO_SPLIT || klab.cur.mode == KTM_SPLIT) ? 2u : 0u;
}
static int of_has(uint32_t i, uint32_t a)   /* (MOD: a mode's own knobs, wherever they are) */
{
    const uint8_t *o = OF[i];
    return a - o[3] < o[4] || a - o[5] < o[6] ||
           (o[0] == BKF_MOD && ((a == K_(1, 4) && k2_mode(0u)) || (a - K_(3, 1) < 4u && k2_mode(1u)) || (a - K_(7, 1) < 4u && k2_mode(2u))));
}
static uint32_t of_a(uint32_t a)         /* what holds that card off: its line of OF[], + 1; 0 nothing */
{
    uint32_t i;
    for (i = 0; i < OF_N && !(of_has(i, a) && of_by(i)); i++)
        ;
    return i < OF_N ? i + 1u : 0u;
}
static void of_on(uint32_t a)            /* that card turned, here or by the Studio: what no key can put back on, on again (the kick's effects:
                                          * fx_knob_turn) */
{
    uint32_t i;
    for (i = 0; i < OF_N; i++)
        if (of_has(i, a)) {
            if (OF[i][2] && co_off(OF[i][2]))
                co_put(co_mask() & ~(1u << (OF[i][2] - 1u)));
            if (OF[i][1] >> 1 == 8u && !bk_has(OF[i][0]))
                *of_at(i) &= (uint8_t)~(1u << (OF[i][1] & 7u));
        }
}
static void of_say(uint32_t i, char *t)
{
    const uint8_t *o = OF[i];
    text_cat(t, o[1] ? BKF_NAME[o[0]] : o[2] >= KICK_CO_N ? KP_PART[KD_FX1 + o[2] - KICK_CO_N] : CO_NAME[o[2]]);
}   /* (its key's name, by whichever hand) */
/* THE CARDS THAT AREN'T HEARD: {from this address, so many, because of this one}. While that one is at 0 or OFF nothing they do is heard (each
 * turned both ways and its samples compared, 24 Dec 2026): they turn, and the header says NOT HEARD: DISTO IS OFF. SCREAM's HIT, FADE and
 * TAME, and D+ TAIL, are heard with SCREAM and DISTO at OFF: never here */
static const uint8_t KF[][3] = {
    {K_(7, 2), 3, K_(7, 1)}, {K_(3, 2), 3, K_(3, 1)}, {K_(5, 2), 3, K_(5, 1)}, {K_(33, 2), 3, K_(33, 1)},   /* HIT PUNCH GRIT TOK */
    {K_(37, 2), 3, K_(37, 1)}, {K_(39, 2), 3, K_(39, 1)}, {K_(39, 2), 2, K_(39, 4)}, {K_(34, 2), 2, K_(34, 1)},   /* XSUB WRECK GATE */
    {K_(15, 2), 3, K_(15, 1)}, {K_(16, 1), 3, K_(15, 1)}, {K_(46, 1), 4, K_(15, 1)},   /* KEEP SUB FIZZ SUSTAIN, GAIN TYPE SCREECH, WAVE */
    {K_(19, 2), 1, K_(19, 1)}, {K_(20, 3), 2, K_(20, 2)}, {K_(29, 2), 1, K_(29, 1)}, {K_(50, 2), 2, K_(50, 1)},   /* BASS, END, LAST */
#if LB_KM3
    {K_EVO, 2, K_(50, 4)},               /* LAST's EVOLVE and TYPE */
#endif
    {K_(30, 2), 3, K_(30, 1)}, {K_(45, 2), 3, K_(45, 1)}, {K_(26, 3), 1, K_(26, 2)},   /* STACK, DRIVE ENV, TO KICK */
    {K_(2, 1), 4, K_(1, 1)}, {K_(4, 1), 4, K_(3, 1)}, {K_(6, 1), 4, K_(5, 1)}, {K_(8, 1), 4, K_(7, 1)},   /* a layer's effect: its layer, */
    {K_(2, 2), 3, K_(2, 1)}, {K_(4, 2), 3, K_(4, 1)}, {K_(6, 2), 3, K_(6, 1)}, {K_(8, 2), 3, K_(8, 1)},   /* .. then its EFFECT */
    {K_O, 3, K_(17, 1)},                 /* SCREAM's three of before: its AMOUNT */
    {K_(35, 2), 2, K_(35, 1)}, {K_(36, 2), 2, K_(36, 1)}, {K_(38, 2), 2, K_(38, 1)}, {K_(49, 3), 2, K_(49, 2)},   /* the EQs */
    {K_(40, 2), 2, K_(40, 1)}, {K_(41, 2), 2, K_(41, 1)}, {K_(42, 2), 2, K_(42, 1)}};
/* MORPH (MORE, CLEAN), which plays another kick's in their place (kick_now): at 100 % all it has, its layers, DRIVE, DISTOs and SYNTH; from
 * 50 % a layer's effect where the two kicks' differ. Under that its half is heard */
static int kp_morph(uint32_t a)
{
    const kick_t *o = kmem_at(set.kmorph_to % KICK_MEMS);
    if (set.kmorph > 99u)
        return (a - K_(1, 1) < 36u && !(a == K_(1, 2) && klab.cur.note)) || (a - K_(15, 1) < 9u && a != K_(16, 2)) ||
               a - K_(18, 1) < 8u || a == K_(46, 2) || a - K_O < 4u;
    return set.kmorph > 49u && a - K_(2, 1) < 28u && !(a & 4u) && o->l[(a >> 3) - 1u].fx != set.kick.l[(a >> 3) - 1u].fx;
}
/* and with MORPH on, what is at 0 here may come from there: a layer's LEVEL or EFFECT, DISTO, SCREAM's AMOUNT, the RUMBLE */
static int kp_there(uint32_t a)
{
    const kick_t *o = kmem_at(set.kmorph_to % KICK_MEMS);
    return set.kmorph && (a == K_(15, 1) ? KICK_TERROR(o) != 0u : a == K_(17, 1) ? KICK_TERROR2(o) != 0u :
                          a == K_(19, 1) ? ksmem_at(set.kmorph_to % KICK_MEMS)[KS_RUMBLE] > 0 : a - K_(1, 1) >= 32u ? 0 :
                          a & 4u ? o->l[a >> 3].level > 0.0f : o->l[(a >> 3) - 1u].fx != KFX_OFF);
}
static const char *kp_wait(uint32_t p, uint32_t k)
{
    static char o[32];                   /* (OFF BY THE DST KEY; MORPH PLAYS KICK 12) */
    char t[24];
    uint32_t a = kp_addr(p, k), i;
    if (a >= K_CORE2)
        return 0;
    /* what decides in its place, first. DROP, TIME, the fall's CURVE: the PUNCH an 808 at DEPTH 100 %, the SUB falls as it does (dsp/kick.c
     * punch_make); not of the PUNCH's DRIVE, which CLEAN leaves */
    if ((a - K_(18, 1) < 2u || a == K_(28, 3)) && k2_mode(1u) == KPM_808 && k2_cur()->p[0] > 99u && !ko2_off(KO2_PNC, BKF_PNC) &&
        !ko2_off(KO2_MOD, BKF_MOD))
        return K_808;
    if (kp_clean(a))
        return K_CLEAN;
#if LAY_CPU
    if (a == K_(47, 2) && co_stage() == KICK_CO_VOICE)
        return K_VOICE;                  /* (SYSTEM's ON / OFF: the voice itself has none) */
#endif
    if (((a - K_(46, 1) < 4u && a != K_(46, 2)) || a == K_(16, 2)) && klab.cur.src && !co_off(KICK_CO_STACK) && KICK_TERROR(kmem_at(klab.cur.src - 1u)))
        return 0;                        /* (the WAVE is heard in STACK's attack, by that kick's own DISTO) */
    if ((i = of_a(a)) != 0) {
        if (of_by(i - 1u) > 1u)
            return 0;                    /* (its turn puts it back on) */
        o[0] = 0;
        text_cat(o, OFF_BY);
        of_say(i - 1u, o);
        text_cat(o, OFF_KEY);
        return nh(o);
    }
    if (kp_morph(a)) {
        o[0] = t[0] = 0;
        ka_value(K_(26, 3), t);
        cat_two(o, NH_MORPH, t);
        return nh(o);
    }
    if (a == K_(20, 1)) {                /* (GLIDE: from a step's note to the next one's) */
        for (i = 0; i < 64u; i++)
            if (kick_note(pat_now(), i))
                return 0;
        return nh(NH_NOTE);
    }
    /* (28 Dec 2026) REV BASS's swell is in the kick's own voice: in CLEAN it falls as the SUB does: nothing of it with a SUB over (-40 dB) by two
     * thirds of the beat, HOLD's 5 ms a step in it. A longer one still masks some of it: heard */
    if (a == K_(20, 2) && klab.cur.mode == KTM_CLEAN &&
        (kick_decay_ms(KL_SUB, set.kick.l[KL_SUB].decay) + (float)(set.ksyn[KS_HOLD] * 5)) * (float)set.tempo_x10 < 400000.0f)
        return nh(NH_RBTAIL);
    if (ld_at(p, a)) {
        if (p == KD_DRIVE)
            return 0;
        a = K_(3, 2);
    }
#if LB_KEQ_TY
    if (a - K_(49, 3) < 2u && kick_me_ty(kme_at(set.kslot), me_band & 3u) == KICK_ME_PHASE)
        return 0;                        /* (a PHASE does its work at 0 DB) */
#endif
    for (i = 0; i < sizeof KF / sizeof KF[0]; i++)
        if (a - KF[i][0] < KF[i][1]) {
            ka_value(KF[i][2], t);
            if ((!off_is(t) && !(t[0] == '0' && (t[1] == '%' || t[1] == ' '))) || kp_there(KF[i][2]))   /* (OFF, 0%, 0 DB) */
                continue;
            a = KF[i][2];                /* (in MORE a layer's LEVEL is not always in sight: the layer's name, then) */
            return nh_off(p >= KD_PRE ? KQ_NAME[0] : p == KD_MORE && a < K_(8, 1) && (a & 7u) == 4u && a != MR_K[mr_at][0] ?
                          KICK_LAYER_NAME[a >> 3] : a == K_(17, 1) ? KP_PART[KD_SCREAM] : kw_name(a), t);
        }
    return 0;
}
static void kp_value(uint32_t p, uint32_t k, char *t)
{
    uint32_t a = kp_addr(p, k);
    const kick_layer_t *l = ld_at(p, a);
    t[0] = 0;
    if (a == K_SET)
        text_cat(t, MR_NAME[mr_at]);
    else if (a == K_BAND)
        text_cat(t, KQ_BAND[kq_b[p == KD_EQ]]);
    else if (a == K_(49, 1))
        int_text(me_band + 1, t);
#if LB_KEQ_TY
    else if (p == KD_MTY)
        text_cat(t, MT_KIND[0][kick_me_ty(kme_at(set.kslot), k)]);
#endif
#if LAY_CPU
    else if (a == K_METER || a == K_CORE2 || a == K_(47, 4))
        text_cat(t, on_off((a == K_METER ? ui.meter_on : a == K_CORE2 ? !set2.cpu1 : hq_on())));
#endif
    else if (l && l->fx != KFX_OFF && l->fx != KFX_DRIVE)
        text_cat(t, KICK_FX_NAME[l->fx % KICK_FX]);   /* (another effect is in its place: MORE has it) */
    else if (l ? !ld_on(l) : a == K_(9, 4) && set.kick.intensity < 0.005f)
        text_cat(t, "OFF");
    else if (a == K_(1, 2)) {            /* (its Hz, and their note) */
        float f = kp_sub_hz();
        hz_text(f, t);
        if (f > 1.0f) {                  /* (a damaged save's can be no number at all: no note, then) */
            text_cat(t, " ");
            note_name((int32_t)(12.0f * brk_log2f_c(f * (1.0f / 130.8128f)) + 60.5f) - 60, t + text_n(t));
        }
    } else if (kp_clean(a))
        hz_text(2.0f * kp_sub_hz(), t);
    else
        ka_value(a, t);
}
static float kp_norm(uint32_t p, uint32_t k)
{
    static const uint8_t MID[] = {K_(18, 1), K_(18, 3), K_(18, 4), K_(19, 4), K_(44, 1), K_(44, 2), K_(44, 3), K_(44, 4), K_(35, 1),
                                  K_(36, 1), K_(38, 1), K_(49, 2), K_(40, 1), K_(41, 1), K_(42, 1), K_(40, 4), K_(51, 3), K_(46, 3),
                                  K_(15, 3), K_(16, 1), K_(46, 2), K_(15, 4),
#if LB_KM3
                                  K_EVO,
#endif
                                  K_O + 2u};
    uint32_t a = kp_addr(p, k), i;
    const kick_layer_t *l = ld_at(p, a);
    for (i = 0; i < sizeof MID; i++)
        if (MID[i] == a)
            foot_bip = 1u;               /* (both ways: its bar from the middle, none at 0) */
    if (a == K_SET || a == K_METER || a == K_CORE2 || a == K_(51, 4) || kp_clean(a))   /* (DICE: a throw after another, no end) */
        return -1.0f;
    if (a == K_(1, 2) && klab.cur.note)
        a = K_(28, 2);                   /* (PITCH with a NOTE set: that note's) */
#if LB_KEQ_TY
    if (p == KD_MTY)
        return (float)kick_me_ty(kme_at(set.kslot), k) * (1.0f / (float)(KICK_ME_N - 1));
#endif
    if (a == K_BAND)
        return (float)kq_b[p == KD_EQ] / (p == KD_EQ ? 3.0f : 2.0f);
    if (a == K_(16, 4))
        return brk_c01(2.0f * ka_norm(a));   /* (D+ TAIL ends at 0: selk.c) */
    return l && !ld_on(l) ? 0.0f : ka_norm(a);
}
static void kp_turn(uint32_t p, uint32_t k, int32_t d)
{
    static const uint8_t WR_W[] = {KICK_WR_OFF, KICK_WR_GAB2, KICK_WR_DESK, KICK_WR_TAPE, KICK_WR_BITS, KICK_WR_DECIM, KICK_WR_DIODE,
                                   KICK_WR_STAGES};   /* (SUB OCT, RING, BIAS and the first GABBER: only where a save has them) */
    uint32_t a = kp_addr(p, k);
    kick_layer_t *l = ld_at(p, a);
    char t[16];
    if (a == K_SET) {
        mr_walk(d);
        return;
    }
#if LAY_CPU
    if (a == K_METER) {                  /* (the load once a second in the header, on every page; not saved) */
        ui.meter_on = d > 0;
        app_say("METER", ui.meter_on ? "ON: CPU, IMG, FR" : "OFF");
        ui.redraw |= RG_HEAD;
        return;
    }
    if (a == K_CORE2) {
        cpu2_turn(d);
        return;
    }
#endif
#if LB_KEQ_TY
    if (p == KD_MTY) {                   /* (its band in hand with it: the picture's, MID EQ's next) */
        kick_me_t *m = kme_at(set.kslot);
        uint32_t n = (uint32_t)clamp((int32_t)kick_me_ty(m, k) + (d > 0 ? 1 : -1), 0, LB_KEQ_PHASE ? KICK_ME_PHASE : KICK_ME_CLIP);
        if (!LB_KEQ_CLIP && n == (uint32_t)KICK_ME_CLIP)
            n = d > 0 ? KICK_ME_PHASE : KICK_ME_BELL;
        me_band = (uint8_t)k;
        m->ty = (uint8_t)((m->ty & ~(3u << 2u * k)) | n << 2u * k);
        set_dirty = 1u;
        changed_kick();
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        app_say(MT_KIND[0][n], MT_KIND[1][n]);
        return;
    }
#endif
    if (a == K_BAND) {
        uint8_t *b = &kq_b[p == KD_EQ];
        u8_by(b, d, 0, p == KD_EQ ? 3 : 2);
        kp_go(R_KFX - 1u - R_KP, p - KD_PRE);   /* (the picture's band) */
    } else if (a == K_(1, 2) && klab.cur.note) {   /* (25 Dec 2026: the SUB's PITCH with a NOTE set turns that note, a semitone a detent, as
                                          * NOTE's own card on BODY, PITCH; OFF is that card's) */
        if (d > 0 || klab.cur.note > 1u)
            ka_turn(K_(28, 2), d);
    } else if (of_on(a), l || a == K_(39, 1)) {
        if (l)
            ld_turn(l, d);
        else
            wr_type(wheel_step(set2.kwr[ks_now()].type, d, WR_W, sizeof WR_W));
        dirty();
        changed_kick();
    } else {
        ka_turn(a, d);
        if (kw_at(a) == sizeof KW_A)
            return;                      /* (said, by its own word) */
    }
    kp_value(p, k, t);
    app_say(kp_name(p, k), t);
}
static int kp_new(void) { return !k2_mode(0u) && !k2_mode(1u) && !k2_mode(2u); }   /* (909, 909, CLICK: every kick of an older save) */
static int kp_presets(int32_t d)         /* PRESETS: the kick; on FX1 and FX2 the effect (SEL + PRESETS the kick there: main.c enc_one) */
{
    uint32_t p = pg_part();
    if (p >= KD_FX1) {
        pos_t w;
        pos_get(&w);
        (void)kp_by_number(KN[p][0] >> 2);
        fx_type_turn(d);
        pos_put(&w);
    } else
        kick_mem_turn(d);
    return 1;
}
static int kp_white(uint32_t i, uint32_t down)   /* stopped: 1 the kick, 2 3 4 the drums, to hear them; else the slices */
{
    if (i == PG_ASK || !drum_hear_key(i))
        return 0;
    if (down)
        drum_hear(i);
    return 1;
}
static int kp_copy(void)
{
    kick_clip();
    return 1;
}
static int kp_clear(void)                /* SEL + REC: an EQ's band flat, an effect as it came; within 4 s the same press takes it back. A
                                          * whole kick, never: no undo covers it */
{
    static struct { uint8_t k, a; uint32_t t; int8_t v; float f; } u;
    uint32_t p = pg_part(), a = kp_addr(p, 0u), b = kq_b[0];
#if LB_KEQ_TY
    static uint8_t ty;                   /* (what the band was, an EQ again with its DB) */
    kick_me_t *m = kme_at(set.kslot);
    p = p == KD_MTY ? KD_MID : p;
#endif
    if (p >= KD_FX1) {
        pos_t w;
        pos_get(&w);
        (void)kp_by_number(a >> 2);
        fx_reset();
        pos_put(&w);
    } else if (p >= KD_PRE) {
        int8_t *g = p == KD_PRE ? &kpx_now()->eq_g[b] : p == KD_MID ? &kme_now()->g[me_band & 3u] : 0;
        float *f = &set.keq[kq_b[1] < 3u ? KEQ_G[kq_b[1]] : 7u];
        uint8_t id = (uint8_t)(p == KD_MID ? me_band : a);   /* (which band of which EQ) */
        int back = u.t && u.k == set.kslot + 1u && u.a == id && plat_ms() - u.t < 4000u;
        char t[16];
        if (!back) {
            u.k = (uint8_t)(set.kslot + 1u);
            u.a = id;
            u.v = g ? *g : 0;
            u.f = *f;
#if LB_KEQ_TY
            ty = m->ty;
#endif
        }
#if LB_KEQ_TY
        if (p == KD_MID)
            m->ty = (uint8_t)((m->ty & ~(3u << 2u * (me_band & 3u))) | (back ? ty & 3u << 2u * (me_band & 3u) : 0u));
#endif
        if (g)
            *g = back ? u.v : 0;
        else
            *f = back ? u.f : 0.5f;
        u.t = back ? 0u : plat_ms() | 1u;
        kp_value(p, 0u, t);
        app_say(back ? t : "FLAT", back ? "BACK" : CLR_BTN ": UNDO");
        dirty();
        changed_kick_bf();
    } else
        foot_say(K_WHOLE);
    return 1;
}
static const char *kp_words(void)        /* beside KICK n on the picture: FX1's and FX2's effect, what a mode is while its knob is turned */
{
    uint32_t p = pg_part();
    const char *w = 0;
    if (p >= KD_FX1) {
        p = fx_ty(BRK_FX_SLOTS + p - KD_FX1);
        return p ? BRK_FXT_NAME[p] : "OFF: TURN PRESETS";
    }
#if LB_KM2
    w = k2_words();
#endif
#if LB_AG
    if (lu_page())
        w = ag_words();
#endif
    return w ? w : "";
}
static void kp_over(void)                /* over the picture: what is off, one short line beside KICK n (under it where words stand there): OFF: DRV DST
                                          * PEQ; on a page whose card it takes out, in the middle, by which hand */
{
    char t[64];
    const felucca_font_t *f = &FONT_XS;
    uint32_t i, k, by, own = 0u, p = pg_part();
    int32_t x = 12 + w_b("KICK 10"), y = kp_words()[0] ? 15 : 0, w = y ? 228 : 190 - x;
    t[0] = 0;
    for (k = 4u; k--; )
        if ((by = of_a(KO_ON ? kick_part() * 4u + k : kp_addr(p, k))))
            own = by;
    if (own) {
        by = of_by(own - 1u);
        text_cat(t, by == 1u ? OFF_BY : K_OFF);
        if (by == 1u) {
            of_say(own - 1u, t);
            text_cat(t, OFF_KEY);
        }
        i = (uint32_t)w_b(t) + 12u;
        i = i > 232u ? 232u : i;
        box_in(120 - (int32_t)i / 2, 78, (int32_t)i, 20, t, C_BLACK, C_WHITE, 2u);
        t[0] = 0;
    }
    for (i = k = 0u; i < OF_N; i++) {
        uint32_t n = text_n(t);
        if (!(by = of_by(i)) || (i == OF_N - 1u && by == 2u))   /* (LAYER FX has two lines) */
            continue;
        text_cat(t, k++ ? " " : "OFF: ");
        of_say(i, t);
        if (w_t(t) > w - 12) {   /* (no room for one more) */
            t[n] = 0;
            text_cat(t, "..");
            break;
        }
    }
    if (!k)
        return;
    if (text_w(f, t) > w)
        f = &FONT_T;
    if (y)
        cv_rect(4, y, text_w(f, t) + 4, 13, C_BLACK);   /* (two rows under the letters, as over them: they stood on the kick's picture) */
    cv_text(y ? 6 : x, y ? y - 1 : 4, f, t, C_AMB);
}
static void kp_draw(const brk_status_t *st, uint32_t now)
{
    (void)now;
    draw_kick(st);
}

static const page_t KP_DOOR = {.say = KP_SAY, .part = KP_PART, .here = kp_here, .in = kp_in, .name = kp_name, .value = kp_value, .norm = kp_norm, .wait = kp_wait, .turn = kp_turn,
    .presets = kp_presets, .white = kp_white, .clear = kp_clear, .copy = kp_copy, .draw = kp_draw};

/* AN OLD PART BY ITS NUMBER (PG_NONE: kp_by_number, no tab of the seven): a scenario's `kick_part N`, the VST's pages, with its four knobs as
 * they were. The FM-1 passes through one unseen, between two lines of ka_in and ka_out, of ed_enter and ed_leave, and never shows it */
#ifdef PLAT_HOST
static const char *ko_name(uint32_t p, uint32_t k)
{
    const char *w = ui.page == PG_KEQ ? KEQ_NAME[ui.keq_part & 1u][k] : ui.page == PG_KICK ? kick_knob_name((int)k) : "";
    (void)p;
    return w[0] ? w : 0;                 /* (a part whose page is out: no card, nothing turned) */
}
static void ko_value(uint32_t p, uint32_t k, char *t)
{
    (void)p;
    ui.page == PG_KEQ ? keq_value((int)k, t) : kick_value((int)k, t);
}
static float ko_norm(uint32_t p, uint32_t k)
{
    float v = ui.page == PG_KEQ ? set.keq[(ui.keq_part & 1u) * 4u + k] : kick_knob_f((int)k);
    (void)p;
    foot_bip = 0u;
    return v;
}
static void ko_turn(uint32_t p, uint32_t k, int32_t d)
{
    (void)p;
    ui.page == PG_KEQ ? keq_turn((int)k, d) : kick_knob_turn((int)k, d);
}
static int ko_none(int32_t d) { (void)d; return 1; }
static void ko_draw(const brk_status_t *st, uint32_t now)
{
    (void)now;
#if LB_BIG
    if (ui.page == PG_KEQ) {
        draw_keq();
        return;
    }
#endif
    draw_kick(st);
}
static const page_t KO_DOOR = {.name = ko_name, .value = ko_value, .norm = ko_norm, .turn = ko_turn, .presets = ko_none, .algo = ko_none,
    .white = kp_white, .draw = ko_draw};
#else
static const char *ko_name(uint32_t p, uint32_t k) { (void)p; (void)k; return 0; }
static const page_t KO_DOOR = {.name = ko_name, .draw = kp_draw};
#endif

#ifdef PLAT_HOST
/* (ui/host.c CMD[], PROBE[]) `kpall`: a kick with every stage on, each setting off its ends, so that every card is heard; `more NAME`: MORE's
 * K1 on that setting (its spaces _); `kpsame LINE.PART.KNOB PART.KNOB`: that card turned one detent each way, against that knob of that old
 * part shown by its number (the ones the Studio turns): from the same settings, every byte of what is saved the same, and moved; `card K2
 * NAME=VALUE` (or -: no card): that card of the page shown; `waits K2 WORDS`: it is grey: the foot's words, and turned nothing moves
 * (-: it turns, and what is saved moves); `nh K2 WORDS`: it turns, and the header says its name, its value, NOT HEARD: WORDS (-: it is heard,
 * the header says nothing of the kind); `pic keep|same|other`: the kick's picture, in time, as it was drawn last; `kpreach`: every setting
 * of this kick, on any old part, that isn't at its start: a page of the row or a setting of MORE's turns it (the same bytes move); `use
 * GRIT,TOK` (or -): MORE's settings in use, all of them and in this order; `kpbars`: each card's bar follows it */
static int host_fails;                   /* (host.c's) */
static void enc_one(int k, int32_t d, uint32_t btn);
static void pg_go(uint32_t r, uint32_t p);
static uint32_t pg_find(const char *w);
static const char *knob_name(int k);
static void knob_value(int k, char *t);
static const char *page_why(uint32_t k);
static uint32_t kp_sum(void)             /* (what is saved, but AUTO GAIN's readings) */
{
    static __typeof__(kls) k;
    uint32_t i;
    k = kls;
    for (i = 0; i < KICK_MEMS; i++)
        memset(k.s.kps[i].old + 3, 0, 3u);
    return sig_of(&set, sizeof set) * 3u ^ sig_of(&k, sizeof k) * 5u ^ sig_of(&kx2, sizeof kx2) * 7u ^ sig_of(&kfxm, sizeof kfxm) * 11u ^
           sig_of(&dx, sizeof dx) * 13u ^ sig_of(&kmo, sizeof kmo) * 17u;
}
static uint32_t all_sum(void) { return kp_sum() ^ sig_of(&pats, sizeof pats) * 19u ^ sig_of(&steps, sizeof steps) * 23u; }
static const struct { const char *n; void *p; uint32_t len; } S[8] = {   /* (what is saved) */
    {"set", &set, sizeof set}, {"kls", &kls, sizeof kls}, {"kx2", &kx2, sizeof kx2}, {"pats", &pats, sizeof pats},
    {"steps", &steps, sizeof steps}, {"kmo", &kmo, sizeof kmo}, {"dx", &dx, sizeof dx}, {"kfxm", &kfxm, sizeof kfxm}};
static uint8_t kept[8][65536];
static void kp_keep(void) { for (uint32_t i = 0; i < 8u; i++) memcpy(kept[i], S[i].p, S[i].len); }
static void kp_back(void) { for (uint32_t i = 0; i < 8u; i++) memcpy(S[i].p, kept[i], S[i].len); }
static uint32_t kp_ear(void)             /* the kick in hand as it sounds, stopped: two hits half a second apart by the render's own voice, its KICK EQ and
                                          * GLUE's LAST after it (not its two effects): the samples' signature */
{
    static const uint16_t AT[1] = {0u};
    float b[256], st[LB_K4_TEAR ? 24 : LB_KM3 ? 19 : 16] = {0.0f};
    uint32_t h = 0u, i;
    kick_apply();
    kick_pitches(0);                     /* (what app_render gives with each block: its own arrays, gone with it) */
    kick_speed(0);
    kick_set_beat((float)BRK_SR * 600.0f / (float)(set.tempo_x10 ? set.tempo_x10 : 1200u));
    memset(kick_rum_line, 0, KICK_RUM_LEN * sizeof kick_rum_line[0]);
    kick_gone();
    for (i = 0; i < 172u; i++) {
        kick_render(b, 256u, AT, i % 86u ? 0u : 1u);
        brk_fx_kick_eq_on(b, 256u, st);
#if LB_KM2
        kick_last_on(b, 256u, st + 10, brk_fx_kick_eq_gain(), AT, i % 86u ? 0u : 1u);
#endif
        h = h * 33u ^ sig_of(b, sizeof b);
    }
    kick_gone();
    return h;
}
static int kp_moved(void) { for (uint32_t i = 0; i < 8u; i++) if (memcmp(kept[i], S[i].p, S[i].len)) return 1; return 0; }
static uint8_t drop_ppick;               /* (scene.c's) */
static int kp_cmd(const char *cmd, const char *a, const char *b)
{
    static uint8_t was[8][65536], now[8][65536];
    uint32_t i, j;
    if (!strcmp(cmd, "kpall")) {
        kick_ps_t *h = &set2.kps[ks_now()];
        kick_wr_t *w = &set2.kwr[ks_now()];
        kick_x2_t *x = kx2_now();
        kick_px_t *q = kpx_now();
        kick_me_t *m = kme_now();
        for (i = 0; i < KICK_LAYERS; i++) {
            kick_layer_t *l = &set.kick.l[i];
            l->level = l->pitch = l->decay = l->tone = l->fa = l->fb = l->wet = 0.5f;
            l->fx = KFX_DRIVE;
        }
        set.kick.intensity = 0.5f;
        KICK_TERROR(&set.kick) = 50u;
        KICK_TERROR2(&set.kick) = 50u;
        KICK_T_SCREECH(&set.kick) = 50u;
        set.kbass[0] = set.kbass[1] = set.kbass[2] = set.kbass[3] = 40u;
        for (i = 0; i < KS_N; i++)
            set.ksyn[i] = 10;
        klab.cur.src = 9u;
        klab.cur.cross = klab.cur.fade = 10u;
        klab.cur.mode = 2u;
        klab.cur.amt = klab.cur.drive = 40u;
        klab.cur.filt = klab.cur.ftime = 20u;
        klab.cur.end = 20u;
        klab.cur.note = 10u;
        set.csub = 50u;
        set.kmorph = 40u;                /* (from 50 the other kick's effects play in place of the layers' own: kp_morph) */
        w->type = KICK_WR_TAPE;
        w->amt = w->tone = w->mix = 50u;
        memset(h->hm, 40, sizeof h->hm);
        h->de[0] = 1u;
        h->de[1] = h->de[2] = 40u;
        x->tok = x->gate = 50u;
        q->xo = 40u;
        for (i = 0; i < 3u; i++)
            q->eq_g[i] = 6;
        for (i = 0; i < 4u; i++)
            m->g[i] = 6;
        m->clip = KICK_GL_HARD;
        m->push = 10u;
        *kwv_now() = (kick_wv_t){35u, KICK_WV_TAG | 1u, 20, 0u};
#if LB_AG
        ag_ps(set.kslot)->old[4] = (uint8_t)-3;
#endif
        for (i = 0; i < 8u; i++)
            set.keq[i] = 0.6f;
        kick_note_set(pat_now(), 1u, 3);   /* (GLIDE waits for one) */
        kick_send();
        ui.redraw = RG_ALL;
        return 1;
    }
    if (!strcmp(cmd, "more")) {
        char t[16];
        for (i = 0; a[i] && i < 15u; i++)
            t[i] = a[i] == '_' ? ' ' : a[i];
        t[i] = 0;
        pg_go(R_KP, KD_MORE);
        for (i = 0; i < MR_N; i++)
            enc_one(EN_K1, -1, 0u);
        for (i = 0; i < MR_N && strcmp(MR_NAME[mr_at], t); i++)
            enc_one(EN_K1, 1, 0u);
        host_fails += i == MR_N;
        printf("%s more %s\n", i == MR_N ? "FAIL" : "  ok", t);
        return 1;
    }
    if (!strcmp(cmd, "kpbars")) {        /* kpbars: kpall's kick, each card of the thirty parts and of MORE's settings to its right, then to its left end:
                                          * its value has moved, and its bar with it (or it has none); one that goes as far under 0 as over has it from the middle */
        uint32_t s, q, m, bad = 0u, n = 0u;
        for (s = 0; s < 7u; s++)
            for (q = m = 0; q < ROW[R_KP + s].n; m = ROW[R_KP + s].first + q == KD_MORE && m + 1u < MR_N ? m + 1u : 0u, q += !m)
                for (j = 0; j < 4u; j++) {
                    char t[3][24] = {"", "", ""};
                    float v[3];
                    uint32_t bip = 0u, p = ROW[R_KP + s].first + q;
                    const char *w;
                    (void)kp_cmd("kpall", "", "");
                    pg_go(R_KP + s, p);
                    if (p == KD_MORE)
                        mr_at = (uint8_t)m;
                    if ((p == KD_MORE && !j) || !(w = kp_name(p, j)))
                        continue;
                    for (i = 0; i < 3u; i++) {   /* (as it is, then to its right end, then to its left one) */
                        if (i)
                            enc_one(EN_K1 + (int)j, i > 1u ? -100 : 24, 0u);
                        foot_bip = 0u;
                        v[i] = kp_norm(p, j);
                        bip |= foot_bip & 1u;
                        kp_value(p, j, t[i]);
                    }
                    foot_bip = 0u;
                    n++;
                    if ((strcmp(t[0], t[1]) && v[0] == v[1] && v[0] >= 0.0f) || (!bip && v[2] == 0.0f && v[0] < 0.6f && t[1][0] == '+' && t[2][0] == '-')) {
                        bad++;
                        printf("  kpbars %s %s: %s %s %s, bar %.2f %.2f %.2f\n", p == KD_MORE ? MR_NAME[m] : KP_PART[p], w, t[0], t[1], t[2], (double)v[0],
                               (double)v[1], (double)v[2]);
                    }
                }
        host_fails += bad != 0u || !n;
        printf("%s kpbars: %u cards, %u with a bar that doesn't follow\n", bad || !n ? "FAIL" : "  ok", (unsigned)n, (unsigned)bad);
        return 1;
    }
    if (!strcmp(cmd, "offs")) {          /* offs DST,PEQ 13 (or - -): what is off, as the line over the picture names it; the cards of the page
                                          * shown that it takes out: lit, they turn */
        char t[160] = "", d[5] = "";
        int bad;
        for (i = 0; i < OF_N; i++)
            if (of_by(i)) {
                if (t[0])
                    text_cat(t, ",");
                of_say(i, t);
            }
        for (i = 0; t[i]; i++)
            t[i] = t[i] == ' ' ? '_' : t[i];
        for (i = 0; i < 4u; i++)
            if (kp_name(pg_part(), i) && of_a(kp_addr(pg_part(), i)) && !page_wait(i))
                d[strlen(d)] = (char)('1' + i);
        bad = strcmp(t[0] ? t : "-", a) != 0 || (b[0] && strcmp(d[0] ? d : "-", b));
        host_fails += bad;
        printf("%s offs %s %s%s%s%s%s\n", bad ? "FAIL" : "  ok", t[0] ? t : "-", d[0] ? d : "-", bad ? ", expected " : "", bad ? a : "",
               bad ? " " : "", bad ? b : "");
        return 1;
    }
    if (!strcmp(cmd, "coff")) {          /* coff HARM 1: 0.9.138's CPU page switches that stage off (0: on), as a save has it */
        char t[16] = "";
        if (a[0] == 'F' && a[1] == 'X' && (a[2] == '1' || a[2] == '2')) {   /* (coff FX1 1: that effect of the kick's, as 0.9.138's SEL + FX, the Studio's switch) */
            set.kfx[a[2] - '1'].on = b[0] != '1';
            changed_kick();
            ui.redraw |= RG_ALL;
            return 1;
        }
        for (i = 1; i < KICK_CO_N; i++) {
            snprintf(t, sizeof t, "%s", CO_NAME[i]);
            for (j = 0; t[j]; j++)
                t[j] = t[j] == ' ' ? '_' : t[j];
            if (!strcmp(t, a))
                break;
        }
        host_fails += i == KICK_CO_N;
        if (i < KICK_CO_N)
            co_put(b[0] == '1' ? co_mask() | 1u << (i - 1u) : co_mask() & ~(1u << (i - 1u)));
        changed_kick();
        ui.redraw |= RG_ALL;
        return 1;
    }
    if (!strcmp(cmd, "use")) {
        char t[160] = "";
        uint8_t o[MR_N];
        uint32_t n = mr_ord(o);
        int bad;
        for (i = 0; i < n && mr_on(o[i]); i++)
            snprintf(t + strlen(t), sizeof t - strlen(t), "%s%s", i ? "," : "", MR_NAME[o[i]]);
        for (i = 0; t[i]; i++)
            t[i] = t[i] == ' ' ? '_' : t[i];
        bad = strcmp(t[0] ? t : "-", a) != 0;
        host_fails += bad;
        printf("%s use %s%s%s\n", bad ? "FAIL" : "  ok", t[0] ? t : "-", bad ? ", expected " : "", bad ? a : "");
        return 1;
    }
#if LB_KM2
    if (!strcmp(cmd, "kpreach")) {
        static char v0[2][208][24];
        static uint32_t sig[512];
        static __typeof__(ui) u;
        uint32_t h0, n = 0u, bad = 0u, tot = 0u, bands[3] = {kq_b[0], kq_b[1], me_band};
        char t[48];
        int d;
        u = ui;
        kp_keep();
        for (i = 0; i < MK_N; i++) {     /* (a kick made of nothing: as mkput none) */
            uint8_t *q = mk_live(MK[i].st & 15u) + MK[i].off;
            if (MK[i].st & MK_F)
                *(float *)(void *)q = MK[i].st & MK_MID ? 0.5f : 0.0f;
            else
                *q = MK[i].st & MK_MID ? 50u : 0u;
        }
        for (j = 0; j < 2u; j++) {       /* (nothing's, and a new kick's) */
            for (i = 0; i < 208u; i++)
                if (memset(v0[j][i], 0, 24u), ka_name(i))
                    ka_value(i, v0[j][i]);
            kick_preset(&set.kick, 0u);
            set.kbass[3] = 50u;
        }
        kp_back();
        h0 = kp_sum();
        for (d = -1; d <= 1; d += 2) {
            for (i = 0; i < KD_N; i++) {
                uint32_t k, b, m = i == KD_PRE ? 3u : i == KD_MID || i == KD_EQ ? 4u : i == KD_MORE ? MR_N : 1u;
                for (b = 0; b < m; b++)
                    for (k = 0; k < 4u && kp_here(i); k++) {
                        if (i == KD_MORE && (mr_dead(b) || !k))
                            continue;
                        kq_b[0] = kq_b[1] = me_band = (uint8_t)b;
                        mr_at = i == KD_MORE ? (uint8_t)b : mr_at;
                        if (!kp_name(i, k) || kp_addr(i, k) == K_BAND || kp_addr(i, k) >= K_CORE2)
                            continue;
                        kp_turn(i, k, d);
                        if (kp_sum() != h0 && n < 512u)
                            sig[n++] = kp_sum();
                        kp_back();
                    }
            }
        }
        for (i = 0; i < 208u; i++) {
            char w[24] = "";
            uint32_t p = i >> 2, m = 0u, seen = 0u;
            /* (MACRO's three, MAKE's two: wheels over the layers' and over the whole kick; WRECK's TYPE, WAVE's POSITION: TYPE's cards show
             * them, a detent of theirs goes further; a layer under a mode; the GRIT a ready kick brings; the SUB's PITCH under a NOTE, which
             * its card turns) */
            if (!ka_name(i) || (p == 9u && (i & 3u) < 3u) || (p == 51u && (i & 3u) < 2u) || i == K_(39, 1) || i == K_(46, 1) ||
                (k2_mode(1u) && p == 4u) || (k2_mode(2u) && p == 8u) || (p == 5u && !mr_grit()) || (i == K_(1, 2) && klab.cur.note))
                continue;
            ka_value(i, w);
            if (!strcmp(w, v0[0][i]) || !strcmp(w, v0[1][i]))
                continue;
            if (p < 9u && p && !(p & 1u) && (i & 3u) == 2u) {   /* (.. a layer's effect's second knob: hidden by the plan, evo SPEC 5, the
                                          * Studio turns it; said when it isn't as the effect comes) */
                if (strcmp(w, "50%"))
                    printf("  .. kpreach: KICK %u, old part %u.3 %s %s: hidden, the Studio has it\n", set.kslot + 1u, p, ka_name(i), w);
                continue;
            }
            for (d = -1; d <= 1; d += 2) {
                ka_turn(i, d);
                if (kp_sum() != h0)
                    for (m++, j = 0; j < n; j++)
                        if (sig[j] == kp_sum()) {
                            seen++;
                            break;
                        }
                kp_back();
            }
            tot++;
            if (m && !seen) {
                printf("FAIL kpreach: KICK %u, old part %u.%u %s %s is on no page\n", set.kslot + 1u, p, (i & 3u) + 1u, ka_name(i), w);
                bad++;
            }
        }
        kp_back();
        kq_b[0] = (uint8_t)bands[0], kq_b[1] = (uint8_t)bands[1], me_band = (uint8_t)bands[2];
        ui = u;
        kick_send();
        host_fails += bad;
        snprintf(t, sizeof t, "KICK %u, %u settings", set.kslot + 1u, tot);
        printf("%s kpreach %s\n", bad ? "FAIL" : "  ok", t);
        return 1;
    }
#endif
    if (!strcmp(cmd, "kpkick")) {        /* (a kick by its number; all that is saved put aside, and back: out/next/s2a waits.py) */
        kick_mem_go((uint32_t)atoi(a) - 1u);
        return 1;
    }
    if (!strcmp(cmd, "kpkeep") || !strcmp(cmd, "kpback")) {
        if (cmd[2] == 'k')
            kp_keep();
        else
            kp_back();
        changed();
        kick_send();
        return 1;
    }
    if (!strcmp(cmd, "kpraw")) {         /* kpraw K2 N: that card's knob turned, and what is said of it (a sweep of the cards, their samples) */
        const char *w = page_why((uint32_t)(a[1] - '1'));
        printf("RAW %u %s=%s%s\n", pg_part(), kp_name(pg_part(), (uint32_t)(a[1] - '1')) ? kp_name(pg_part(), (uint32_t)(a[1] - '1')) : "-",
               nh_is(w) ? NOT_HEARD : "", w ? w : "-");
        (void)page_turn((uint32_t)(a[1] - '1'), atoi(b));
        return 1;
    }
    if (!strcmp(cmd, "pic")) {
        static uint32_t h0;
        uint32_t h = sig_of(kv_rgb, sizeof kv_rgb);
        int bad = a[0] == 's' ? h != h0 : a[0] == 'o' ? h == h0 : 0;
        if (a[0] == 'k')
            h0 = h;
        host_fails += bad;
        printf("%s pic %s\n", bad ? "FAIL" : "  ok", a);
        return 1;
    }
    if (!strcmp(cmd, "ear")) {           /* ear keep: the KICK in hand as it sounds now (kp_ear); ear same, ear other WHAT: the same samples since, or not */
        static uint32_t was_;
        uint32_t h = kp_ear();
        int bad = strcmp(a, "keep") && (h == was_) == !strcmp(a, "other");
        if (!strcmp(a, "keep"))
            was_ = h;
        host_fails += bad;
        printf("%s ear %s %s\n", bad ? "FAIL" : "  ok", a, b);
        return 1;
    }
    if (!strcmp(cmd, "nh")) {            /* (any page's card, not the KICK's alone) */
        uint32_t k = (uint32_t)(a[0] ? a[1] - '1' : 9), h = all_sum(), m = 0u, bad = 0u;
        const char *n = k < 4u ? knob_name((int)k) : 0;
        char t[80] = "-", v[64];
        if (!n || !n[0] || page_wait(k))
            bad = 1u;                    /* (no card, or grey) */
        for (i = 0; i < 2u && !bad; i++) {   /* (both ways: at one of its ends too) */
            int nhd;
            enc_one(EN_K1 + (int)k, i ? -1 : 1, 0u);
            m |= h ^ all_sum();
            nhd = head_ttl && plat_ms() < head_until && ui.msg_until <= plat_ms() && !strncmp(head_l[1], NOT_HEARD, sizeof NOT_HEARD - 1u);
            snprintf(t, sizeof t, "%s", nhd ? head_l[1] + sizeof NOT_HEARD - 1u : "-");
            snprintf(v, sizeof v, "%s  ", knob_name((int)k));
            knob_value((int)k, v + strlen(v));
            if (nhd && strcmp(v, head_l[0]))
                bad = 2u;                /* (the header's first line: the knob, and its value as its card has it) */
            for (j = 0; t[j]; j++)
                t[j] = t[j] == ' ' ? '_' : t[j];
            if (strcmp(t, b))
                bad = 4u;
        }
        if (!bad && !m)
            bad = 8u;                    /* (nothing moved) */
        host_fails += bad != 0u;
        printf("%s nh %s %s%s%s", bad ? "FAIL" : "  ok", a, t, bad ? ", expected " : "", bad ? b : "");
        printf(bad ? " (%s)\n" : "\n", bad == 1u ? "no card, or grey" : bad == 2u ? head_l[0] : bad == 8u ? "nothing moved" : "");
        return 1;
    }
    if (!strcmp(cmd, "bpfill")) {        /* bpfill N: BP1 .. BPN have a kick on their first step (an empty one is passed over by PRESETS) */
        for (i = 0; i < (uint32_t)atoi(a) && i < PL_PATS; i++)
            set2.pl[i].st[0][0] |= 1u;
        poly_push();
        return 1;
    }
    if (!strcmp(cmd, "turnto")) {        /* turnto K3 VALUE: that knob a detent at a time, up, until its card says VALUE (its spaces _); turnto
                                          * PRESET NAME, on BRK SEQ: the wheel to a pattern, a ready one, a chain (BP2, AMEN_CUT, B1, THE_BREAK):
                                          * for what comes after, whatever the order (26 Dec 2026) */
        char v[32] = "-", w[32] = "";
        int up = 1;                      /* (at the knob's end: back down) */
        for (i = 0; i < 200u; i++) {
            v[0] = 0;
            if (a[0] == 'A')             /* (turnto ALGO S2, on PATTERN: that row, by ALGORITHM; PATTERN: its P row) */
                snprintf(v, sizeof v, ui.seqv == SV_SCENE ? "PATTERN" : "%c%u", ("BBKKKKSSSSHHHHCCCC")[ui.seq_lane % NSEQL], (unsigned)SL_BAR[ui.seq_lane % NSEQL] + 1u);
            else if (a[0] != 'P')
                knob_value(a[1] - '1', v);
            else if (!drop_ppick && !MS_NOCHAIN && !MS_NOBCH && (bch_pend >= 0 || bch_run >= 0))
                chain_name(v, 1, (uint32_t)(bch_pend >= 0 ? bch_pend : bch_run));
            else
                pl_name(drop_ppick ? drop_ppick - 1u : pl_next != PL_SAME ? pl_next : pl_in(), v);   /* (in a build: the drop's) */
            for (j = 0; v[j]; j++)
                v[j] = v[j] == ' ' ? '_' : v[j];
            if (!strcmp(v, b))
                break;
            up = strcmp(v, w) ? up : -up;
            memcpy(w, v, sizeof w);
            enc_one(a[0] == 'A' ? EN_ALGO : a[0] == 'P' ? EN_PRESET : EN_K1 + (a[1] - '1'), up, 0u);
        }
        host_fails += i == 200u;
        printf("%s turnto %s %s\n", i == 200u ? "FAIL" : "  ok", a, v);
        return 1;
    }
    if (!strcmp(cmd, "card") || !strcmp(cmd, "waits")) {
        uint32_t k = (uint32_t)(a[0] ? a[1] - '1' : 9);
        const char *n = k < 4u ? knob_name((int)k) : 0;
        char t[48] = "-", v[32] = "";
        int bad = !n;
        if (n && cmd[0] == 'w') {
            const char *w = page_wait((int)k);
            uint32_t h = all_sum(), m = 0u;
            snprintf(t, sizeof t, "%s", w ? w : "-");
            for (i = 0; i < 3u; i++) {   /* (both ways) */
                enc_one(EN_K1 + (int)k, i ? -1 : 1, 0u);
                m |= h ^ all_sum();
            }
            bad |= (w != 0) == (m != 0u);
        } else if (n && n[0]) {
            knob_value((int)k, v);
            snprintf(t, sizeof t, "%s=%s", n, v);
        }
        for (i = 0; t[i]; i++)
            t[i] = t[i] == ' ' ? '_' : t[i];
        bad |= strcmp(t, b) != 0;
        host_fails += bad;
        printf("%s %s %s %s%s%s\n", bad ? "FAIL" : "  ok", cmd, a, t, bad ? ", expected " : "", bad ? b : "");
        return 1;
    }
    if (strcmp(cmd, "kpsame"))
        return 0;
    {
        char l[16];
        const char *e = strchr(a, '.');
        uint32_t r, p = 0u, k = 0u, o = 0u, ok = 0u, moved = 0u, bad = 0u;
        int d;
        snprintf(l, sizeof l, "%.*s", (int)(e ? e - a : 0), a);
        r = pg_find(l);
        if (e)
            sscanf(e, ".%u.%u", &p, &k);
        sscanf(b, "%u.%u", &o, &ok);
        if (r == PG_NONE || !k || !ok) {
            printf("FAIL kpsame: %s %s?\n", a, b);
            host_fails++;
            return 1;
        }
        p = p < ROW[r].n ? p : ROW[r].n - 1u;   /* (EQ.9: its row's last) */
        for (i = 0; i < 8u; i++)
            memcpy(was[i], S[i].p, S[i].len);
        for (d = -1; d <= 1; d += 2) {
#if LB_KM2
            mk_forget(set.kslot);        /* (MAKE's wheels remember what they made: not saved) */
#endif
            pg_go(r, ROW[r].first + p);
            enc_one(EN_K1 + (int)k - 1, d, 0u);
            for (i = 0; i < 8u; i++) {
                moved |= memcmp(S[i].p, was[i], S[i].len) != 0;
                memcpy(now[i], S[i].p, S[i].len);
                memcpy(S[i].p, was[i], S[i].len);
            }
#if LB_KM2
            mk_forget(set.kslot);
#endif
            (void)kp_by_number(o);
            enc_one(EN_K1 + (int)ok - 1, d, 0u);
            for (i = 0; i < 8u; i++) {
                const uint8_t *v = S[i].p;
                for (j = 0; j < S[i].len && v[j] == now[i][j]; j++)
                    ;
                if (j < S[i].len) {
                    printf("     %+d: %s byte %u: %u, the old part's %u, was %u\n", d, S[i].n, j, now[i][j], v[j], was[i][j]);
                    bad = 1u;
                }
                memcpy(S[i].p, was[i], S[i].len);
            }
        }
        bad |= moved ? 0u : 2u;
        pg_go(r, ROW[r].first + p);
        kick_send();
        host_fails += bad != 0u;
        printf("%s kpsame %s %s%s\n", bad ? "FAIL" : "  ok", a, b, bad & 2u ? ": nothing moved" : "");
        return 1;
    }
}
static int kp_probe(const char *name, int *v)   /* mrat: MORE's setting, its place in MR_*; kqb0, kqb1: PRE EQ's, KICK EQ's band */
{
    if (!strcmp(name, "mrat"))
        return *v = mr_at, 1;
    if (!strcmp(name, "kdim"))           /* (MORE: the setting shown isn't one the kick uses) */
        return *v = pg_part() == KD_MORE && !mr_on(mr_at), 1;
    if (!strncmp(name, "kmid", 4u) && name[4] >= '0' && name[4] <= '3') {   /* (that card's bar, %, + 1000 from its middle) */
        float f = (foot_bip = 0u, kp_norm(pg_part(), (uint32_t)(name[4] - '0')));
        *v = (f < 0.0f ? -1 : (int)(f * 100.0f + 0.5f)) + (foot_bip & 1u ? 1000 : 0);
        foot_bip = 0u;
        return 1;
    }
    if (!strncmp(name, "kqb", 3u) && (name[3] == '0' || name[3] == '1'))
        return *v = kq_b[name[3] - '0'], 1;
    if (!strncmp(name, "kfxt", 4u) || !strncmp(name, "kfxp", 4u)) {   /* (its FX1's, FX2's effect; its first knob, %) */
        const brk_fxslot_t *f = &set.kfx[name[4] == '1'];
        return *v = name[3] == 't' ? f->type : (int)(f->p[0] * 100.0f + 0.5f), 1;
    }
    if ((!strncmp(name, "lfx", 3u) || !strncmp(name, "lfa", 3u)) && name[3] >= '0' && name[3] <= '3') {   /* (a layer's) */
        const kick_layer_t *l = &set.kick.l[name[3] - '0'];
        return *v = name[2] == 'x' ? l->fx : (int)(l->fa * 100.0f + 0.5f), 1;
    }
    return 0;
}
#endif
