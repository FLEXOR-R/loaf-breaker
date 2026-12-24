/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: the knob functions (SK_*): what SEL + K1-K4, REC + K1-K4, HOME's K4, a black key held and a MOTION turn; their values, their
 * bars, the styles and PRESET 1-4. (Part of app.c's unity: included by track.c, where this code was until 24 Dec 2026.) */

/* ---- KNOB: the SEL + knob functions, each its settings (K1 its amount, as SEL + its knob). Functions: 0 DUCK, 1 TERROR
 * 2, 2 COMP, 3 TERROR, 4 TERROR + (TERROR's more: no amount of its own), 5 DRIVE (the kick's INTENSITY). SEL + K1 is
 * DUCK, SEL + K3 COMP; SEL + K2 and SEL + K4 each the function KNOB gives them (LOAF BREAKER TEST: set.selk_asg) ---- */
/* LOAF BREAKER (9 Nov 2026): 9 TUNE (the kick's, SYNTH's), 10 DECAY (the SUB's), 11 REV BASS (its amount, start,
 * curve), 12 GLIDE, 13 CLEAN SUB (the round sine under the distortion), 14 MORPH (towards another kick memory) */
/* LOAF BREAKER (10 Nov 2026, early next gen): 15 PITCH DROP (SYNTH's DROP, its TIME), 16 RUMBLE (its amount, its
 * time), 17 PUNCH (MACRO's), 18 DRUM FLT (the drums' filter, HOME's K3), 19 HOLD (SYNTH's), 20 KICK FX (the
 * kick's two FX slots' mix) */
#if LB_KM2                                /* (22 Dec 2026, MOTEUR 2: DARK / RAW, the SUB mode's COLOUR, AIR, ROLL SUB, each
                                          * live: k2_*, kick2.c) */
#define SK_N 38u
#define SK_K2 34u
static uint32_t sk_k2(uint32_t f, int i)   /* (knob i of function f, one of MOTEUR 2's: its K2_*; 0 not one: SCREAM's HIT,
                                          * FADE, TAME; PUNCH its mode's DEPTH while one is on) */
{
    return f >= SK_K2 ? (i ? K2_N : f == SK_K2 ? K2_DARK : f == SK_K2 + 1u ? K2_COL : f == SK_K2 + 2u ? K2_AIR : K2_ROLL)
         : f == 1u && i ? K2_SC0 + (uint32_t)i - 1u : f == 17u && !i && k2_mode(1u) ? K2_P0 : 0u;
}
#else
#define SK_N 34u
#endif
                                         /* (0.9.62, FLEXOR: 21 SUB DRV, the SUB layer's DRIVE gain; 0.9.85, FLEXOR: "les db+
                                          * et db- des trois fréquences du pre-eq ainsi que les low freq, med freq, high
                                          * freq ... sculpter les kicks en direct ou grâce à une motion": 22-24 PRE LOW, MID,
                                          * HIGH (their gains), 25-27 their frequencies, 28 BRK FLT (the break's DJ filter)) */
#define SK_PRE 22u                       /* (the first PRE EQ function: 22 + b a gain, 25 + b a frequency) */
#define SK_BFLT 28u
#define SK_PREQ 31u                      /* (0.9.94, FLEXOR: "mid q low q et high q sur les knobs aussi": 31 + b the PRE
                                          * EQ band's Q; SEL + K reaches them by the codes of DUCK, COMP and TUNE, which no
                                          * knob could be given any more (SK_CODE)) */
#define SK_GATE 30u                      /* (0.9.86, FLEXOR: "les options gate, Break Filter, et drum filter doivent être des knob assignables aussi": HOME's K1 GATE) */
#define SK_XO 29u                        /* (0.9.86, FLEXOR: "un knob assign pour l'XFREQ de l'onglet xsub": SUB SPLIT's X FREQ) */
static uint8_t xo_key;                  /* (9 Dec 2026: SK_XO turned by the XSB key held: OFF reachable) */
/* (LOAF BREAKER, 10 Nov 2026: on the screen TERROR is DISTO, TERROR 2 SCREAM, TERROR + DISTO +, its settings D+ ..: names
 * a newcomer reads; the code keeps TERROR's) */
static const char *const SK_NAME[SK_N] = {"DUCK", "SCREAM", "COMP", "DISTO", "DISTO +", "DRIVE", "D+ TYPE",
                                          "D+ SCREECH", "D+ TAIL", "TUNE", "DECAY", "REV BASS", "GLIDE", "CLEAN SUB",
                                          "MORPH", "PITCH DROP", "RUMBLE", "PUNCH", "DRUM FLT", "HOLD", "KICK FX", "SUB DRIVE",
                                          "PRE LOW", "PRE MID", "PRE HIGH", "PRE LO FREQ", "PRE MID FREQ", "PRE HI FREQ",
                                          "BRK FLT", "XSUB FREQ", "GATE", "PRE LOW Q", "PRE MID Q", "PRE HIGH Q"
#if LB_KM2
                                          , "DARK RAW", "COLOUR", "AIR", "ROLL SUB"
#endif
                                          };
static const char *const SK_SHORT[SK_N] = {"DUCK", "SCREAM", "COMP", "DISTO", "D+ DRIVE", "DRIVE", "D+ TYPE", "SCRCH",
                                           "D+ TAIL", "TUNE", "DECAY", "REV B", "GLIDE", "C SUB", "MORPH", "P DROP",
                                           "RUMBLE", "PUNCH", "D FLT", "HOLD", "K FX", "SUB DRV", "P LOW",
                                           "P MID", "P HIGH", "P LO F", "P MID F", "P HI F", "B FLT", "X FREQ", "GATE",
                                           "P LO Q", "P MID Q", "P HI Q"
#if LB_KM2
                                           , LB_KICKER ? "DARK" : "DARK RAW", "COLOUR", "AIR", "ROLL SUB"
#endif
                                           };
/* (18 Dec 2026, for room: each name once in SKN_NAME, SK_KNOB's cells a byte each, SKN_*) */
enum { SKN_AMOUNT, SKN_ATTACK, SKN_RELEASE, SKN_DUCKS, SKN_SUB, SKN_SCREAM, SKN_PUSH, SKN_RATIO, SKN_FIZZ,
       SKN_SUSTAIN, SKN_DRIVE, SKN_TYPE, SKN_SCREECH, SKN_TAIL, SKN_EMPTY, SKN_SEMITONES, SKN_SUB_DECAY, SKN_START,
       SKN_CURVE, SKN_TIME, SKN_TO_KICK, SKN_FILTER, SKN_HOLD, SKN_FX_1_MIX, SKN_FX_2_MIX, SKN_GAIN, SKN_FREQ,
       SKN_GATE, SKN_Q,
#if LB_KM2
       SKN_HIT, SKN_FADE, SKN_TAME,
#endif
       SKN_N };
static const char *const SKN_NAME[SKN_N] = {"AMOUNT", "ATTACK", "RELEASE", "DUCKS", "SUB", "SCREAM", "PUSH", "RATIO",
                                            "FIZZ", "SUSTAIN", "DRIVE", "TYPE", "SCREECH", "TAIL", "", "SEMITONES",
                                            "SUB DECAY", "START", "CURVE", "TIME", "TO KICK", "FILTER", "HOLD",
                                            "FX 1 MIX", "FX 2 MIX", "GAIN", "FREQ", "GATE", "Q"
#if LB_KM2
                                            , "HIT", "FADE", "TAME"
#endif
                                            };
static const uint8_t SK_KNOB[SK_N][4] = {{SKN_AMOUNT, SKN_ATTACK, SKN_RELEASE, SKN_DUCKS},
#if LB_KM2                                /* (22 Dec 2026: SCREAM's HIT, FADE, TAME) */
                                         {SKN_AMOUNT, SKN_HIT, SKN_FADE, SKN_TAME},
#else
                                         {SKN_AMOUNT, SKN_SUB, SKN_SCREAM, SKN_PUSH},
#endif
                                         {SKN_AMOUNT, SKN_RATIO, SKN_ATTACK, SKN_RELEASE},
                                         {SKN_AMOUNT, SKN_SUB, SKN_FIZZ, SKN_SUSTAIN},
                                         {SKN_DRIVE, SKN_TYPE, SKN_SCREECH, SKN_TAIL},
                                         {SKN_AMOUNT, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_TYPE, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_SCREECH, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_TAIL, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_SEMITONES, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_SUB_DECAY, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_AMOUNT, SKN_START, SKN_CURVE, SKN_EMPTY},
                                         {SKN_TIME, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_AMOUNT, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_AMOUNT, SKN_TO_KICK, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_AMOUNT, SKN_TIME, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_AMOUNT, SKN_TIME, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_AMOUNT, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_FILTER, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_HOLD, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_FX_1_MIX, SKN_FX_2_MIX, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_GAIN, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_GAIN, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_GAIN, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_GAIN, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_FREQ, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_FREQ, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_FREQ, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_FILTER, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_FREQ, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_GATE, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_Q, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_Q, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_Q, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY}
#if LB_KM2
                                         , {SKN_AMOUNT, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_AMOUNT, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_AMOUNT, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY},
                                         {SKN_AMOUNT, SKN_EMPTY, SKN_EMPTY, SKN_EMPTY}
#endif
                                         };
/* what a SEL + knob can be given (KNOB, PRESETS), in that order: its code 1..15 is its place + 1 (0: the knob's own) */
#define SK_CODES (LB_KM2 ? 35u : 31u)                     /* (codes past 15: selk_hi's fifth bit; 0.9.62 SUB DRIVE, 22; 0.9.85 the PRE EQ's
                                          * six and BRK FLT, 23-29: the fifth bit holds them, 31 at most) */
static const uint8_t SK_CODE[SK_CODES] = {31u, 1u, 32u, 3u, 4u, 6u, 7u, 8u, 5u, 33u, 10u, 11u, 12u, 13u, 14u, 15u, 16u,
                                          17u, 18u, 19u, 20u, 21u, 22u, 23u, 24u, 25u, 26u, 27u, 28u, 29u, 30u
#if LB_KM2
                                          , 34u, 35u, 36u, 37u
#endif
                                          };   /* (code 31, the last a knob's five bits hold) */
static const uint8_t SK_OWN[4] = {5u, 1u, 7u, 3u};   /* K1 DRIVE, K2 TERROR 2, K3 T+ SCREECH, K4 TERROR (LOAF BREAKER:
                                          * DUCK and COMP no more: the MIXER's MASTER has them) */
static const char *sk_short(uint32_t f) { return SK_SHORT[f % SK_N]; }
/* (0.9.86, FLEXOR: "un onglet K4 dans arp pour assigner au K4 sur la page HOME un Knob assign en particulier"): HOME's
 * K4 turns a knob function, ARP › HOME K4 picks it; kx2.rsv[HK4_RSV]: HK4_TAG | 1 + SK_* (untagged, an older save: DECAY,
 * the SUB's, as HOME's K4 always was) */
static int sk_live(uint32_t f);
static int sk_brk(uint32_t f)            /* (a knob function the edition has: LOAF BREAKER BREAK v2, 19 Dec 2026, FLEXOR:
                                          * "enlève tout ce qui sert au kick": HOME's alone, GATE, BRK FLT, DRUM FLT) */
{
    return !LB_NOKICK || f == SK_GATE || f == SK_BFLT || f == 18u;
}
#define HK4_RSV 0u
#define HK4_TAG 0xA0u
static uint32_t home_k4(void)
{
    uint32_t v = kx2.rsv[HK4_RSV];
    if (set2.hk4 && set2.hk4 <= SK_N && sk_live(set2.hk4 - 1u))   /* (0.9.95: set2's whole byte, any function) */
        return set2.hk4 - 1u;
    if ((v & 0xE0u) == 0xC0u && (v & 0x1Fu) < 3u)   /* (0.9.94: the PRE Qs, past the five bits: 0xC0 | Q's band) */
        return SK_PREQ + (v & 0x1Fu);
    return (v & 0xE0u) == HK4_TAG && (v & 0x1Fu) && (v & 0x1Fu) <= 31u && sk_live((v & 0x1Fu) - 1u) ? (v & 0x1Fu) - 1u : 10u;
}
static void home_k4_set(uint32_t f)
{
    kx2.rsv[HK4_RSV] = (uint8_t)(LB_KM2 && f >= 34u ? HK4_TAG | 11u : f >= SK_PREQ ? 0xC0u | (f - SK_PREQ) : HK4_TAG | ((f + 1u) & 0x1Fu));   /* (an older
                                          * firmware's) */
    set2.hk4 = (uint8_t)(f + 1u);
    set_dirty = 1u;
}   /* (EDIT KICK's KNOBS) */
static const char *sk_kname(uint32_t f, int i) { return SKN_NAME[SK_KNOB[f % SK_N][i & 3]]; }
/* LOAF BREAKER: KNOBS' STYLE: the four functions a style gives SEL + K1..K4 (SK_* indexes) */
#define KSTYLES 9u
static const char *const KSTYLE_NAME[KSTYLES] = {"TERROR", "EARLY NEXT GEN", "HARDCORE", "NEW SCHOOL", "RAWSTYLE",
                                                 "INDUSTRIAL", "FRENCHCORE", "LIVE BUILD", "FLEXOR"};   /* (0.9.62:
                                          * FLEXOR's, last before PRESET 1-4: DRIVE, D+ TYPE, SUB DRIVE, DISTO) */
/* (FLEXOR's rule: a style with DRIVE has it on K1, one with TERROR has it on K4) */
static const uint8_t KSTYLE[KSTYLES][4] = {{5u, 1u, 7u, 3u}, {15u, 16u, 17u, 18u}, {5u, 17u, 10u, 3u}, {5u, 13u, 6u, 3u},
                                           {11u, 12u, 15u, 8u}, {7u, 6u, 10u, 20u}, {5u, 10u, 1u, 15u},
                                           {18u, 14u, 16u, 19u}, {5u, 6u, 21u, 3u}};   /* (no TUNE: not a knob's; FLEXOR
                                          * last) */
static uint8_t kstyle_at;                /* (the style picked last: where turning goes on from) */
static int sk_live(uint32_t f) { return f != 0u && f != 2u && f != 9u; }   /* (a function a SEL + knob may have;
                                          * LOAF BREAKER: TUNE no more, SYNTH +'s K4 has it; a knob given it before: its
                                          * own again) */
static uint32_t sk_code(uint32_t knob)   /* the knob's code, 0 its own */
{
    uint8_t b = knob == 1u || knob == 3u ? set.selk_asg : set.selk_asg2;
    return (knob >= 2u ? b >> 4 : b & 15u) | (uint32_t)(set.selk_hi >> (knob & 3u) & 1u) << 4 |
           (uint32_t)(set2.skx[knob & 3u] & 7u) << 5;   /* (0.9.95: set2's three bits more, codes to 255) */
}
static void sk_code_set(uint32_t kn, uint32_t code)   /* (LOAF BREAKER: its code, the fifth bit in selk_hi) */
{
    uint8_t *b = kn == 1u || kn == 3u ? &set.selk_asg : &set.selk_asg2;
    uint32_t sh = kn >= 2u ? 4u : 0u;
    *b = (uint8_t)((*b & ~(15u << sh)) | (code & 15u) << sh);
    set.selk_hi = (uint8_t)((set.selk_hi & ~(1u << (kn & 3u))) | (code >> 4 & 1u) << (kn & 3u));
    set2.skx[kn & 3u] = (uint8_t)(code >> 5 & 7u);
}
static uint32_t selk_fn(uint32_t knob)   /* the function SEL + K1..K4 turns */
{
    uint32_t c = sk_code(knob & 3u);
#if LB_NOKICK                             /* (LOAF BREAKER BREAK: a kick's function never: HOME's three) */
    static const uint8_t HF[4] = {SK_GATE, SK_BFLT, 18u, SK_BFLT};
    uint32_t f = c && c <= SK_CODES && sk_live(SK_CODE[c - 1u]) ? SK_CODE[c - 1u] : SK_OWN[knob & 3u];
    return sk_brk(f) ? f : HF[knob & 3u];
#endif
    return c && c <= SK_CODES && sk_live(SK_CODE[c - 1u]) ? SK_CODE[c - 1u] : SK_OWN[knob & 3u];
}
static uint8_t *sk_byte(uint32_t f, int i)   /* a setting's byte (the TERRORs': the kick's, int8 -50..50) */
{
    kick_t *k = &set.kick;
    static uint8_t *const DUCKB[3] = {&set.duck, &set.duck_att, &set.duck_rel};
    static uint8_t *const COMPB[4] = {&set.comp, &set.comp_ratio, &set.comp_att, &set.comp_rel};
    if (f == 0u)
        return i < 3 ? DUCKB[i] : &set.duck_what;
    if (f == 2u)
        return COMPB[i & 3];
    if (f == 4u)
        return i == 0 ? &KICK_T_DRIVE(k) : i == 1 ? &KICK_T_TYPE(k) : i == 2 ? &KICK_T_SCREECH(k) : &KICK_T_TAIL(k);
    if (i == 0)
        return kick_hc(k, f == 1u ? 2 : 1);
    if (f == 1u)
        return i == 1 ? &KICK_T2_SUB(k) : i == 2 ? &KICK_T2_SCREAM(k) : &KICK_T2_PUSH(k);
    return i == 1 ? &KICK_T_SUB(k) : i == 2 ? &KICK_T_FIZZ(k) : &KICK_T_SUS(k);
}
static int sk_signed(uint32_t f, int i)  /* a setting -50 .. +50 (int8) */
{
    return (f == 1u || f == 3u) ? i > 0 : f == 4u && (i == 0 || i == 3);
}
static void selk_value(uint32_t f, int i, char *t)
{
    uint8_t v;
    int32_t sv;
    t[0] = 0;
#if LB_KM2                                /* (22 Dec 2026: MOTEUR 2's, and SCREAM's HIT, FADE, TAME) */
    if (sk_k2(f, i)) {
        k2_value(sk_k2(f, i), t);
        return;
    }
#endif
    if (f >= SK_PRE) {                   /* (0.9.85: the PRE EQ's gains and frequencies, BRK FLT; 0.9.86 X FREQ) */
        const kick_px_t *x = kpx_at(set.kslot);
        uint32_t b = (f - SK_PRE) % 3u;
        if (i)
            return;
        if (f >= SK_PREQ)                /* (0.9.94: a band's Q) */
            hundredths_text(kpx_qv(x, f - SK_PREQ), t);
        else if (f == SK_GATE) {
            if (!set.gate || set.gate >= 100u)
                text_cat(t, "OFF");
            else {
                int_text(set.gate, t);
                text_cat(t, "%");
            }
        } else if (f == SK_XO) {
            if (!x->xo)
                text_cat(t, "OFF");
            else {
                if (x->xoff & 1u)        /* (muted by the XSB key: its frequency still shown, M before it) */
                    text_cat(t, "M ");
                hz_text(40.0f + 5.0f * (float)(x->xo - 1u), t + text_n(t));
            }
        } else if (f == SK_BFLT)
            brk_flt_text(t);
        else if (f >= SK_PRE + 3u)
            hz_text(kpx_hz(x, b), t);
        else {
            if (x->eq_g[b] > 0)
                text_cat(t, "+");
            int_text(x->eq_g[b], t + (x->eq_g[b] > 0 ? 1 : 0));
            text_cat(t, " DB");
        }
        return;
    }
    if (f >= 15u) {                      /* LOAF BREAKER: PITCH DROP, RUMBLE, PUNCH, DRUM FLT, HOLD, KICK FX */
        if (f == 15u && i < 2)
            ks_text(i ? KS_TIME : KS_DROP, t);
        else if (f == 16u && i < 2)
            ks_text(i ? KS_RTIME : KS_RUMBLE, t);
        else if (f == 17u && i == 0)
            pct_text(kick_macro_value(1), t);
        else if (f == 18u && i == 0)
            kick_flt_text(t);
        else if (f == 19u && i == 0)
            ks_text(KS_HOLD, t);
        else if (f == 20u && i < 2)
            pct_text(set.kfx[i].mix, t);
        else if (f == 21u && i == 0) {   /* (0.9.62: SUB DRIVE's gain; 0.9.66: shown whether SDR has it on or not, OFF
                                          * after it while the SUB's effect isn't DRIVE) */
            pct_text(set.kick.l[KL_SUB].fa, t);
            if (set.kick.l[KL_SUB].fx != KFX_DRIVE || subfx_off)
                text_cat(t, " OFF");
        }
        return;
    }
    if (f >= 9u) {                       /* LOAF BREAKER: TUNE, DECAY, REV BASS, GLIDE, CLEAN SUB, MORPH */
        int32_t x = f == 9u ? set.ksyn[KS_TUNE] : 0;
        if (f == 9u && i == 0) {
            if (x > 0)
                text_cat(t, "+");
            int_text(x, t + (x > 0 ? 1 : 0));
            text_cat(t, " ST");
        } else if (f == 10u && i == 0) {
            int_text((int32_t)(kick_decay_ms(KL_SUB, set.kick.l[KL_SUB].decay) + 0.5f), t);
            text_cat(t, " MS");
        } else if (f == 11u && i < 3) {
            int_text(set.kbass[1 + i], t);
            text_cat(t, "%");
        } else if (f == 12u && i == 0) {
            int_text((int32_t)((float)set.kbass[0] * (float)set.kbass[0] * 0.04f + 0.5f), t);
            text_cat(t, " MS");
        } else if (f == 13u && i == 0) {
            int_text(set.csub, t);
            text_cat(t, "%");
        } else if (f == 14u && i == 0) {
            int_text(set.kmorph, t);
            text_cat(t, "%");
        } else if (f == 14u && i == 1) {
            text_cat(t, "KICK ");
            int_text((int32_t)(set.kmorph_to % KICK_MEMS) + 1, t + 5);
        }
        return;
    }
    if (f >= 6u) {                       /* (T+ TYPE, SCREECH, TAIL alone: TERROR +'s) */
        if (i == 0)
            selk_value(4u, (int)(f - 5u), t);
        return;
    }
    if (f == 5u) {                       /* DRIVE: the kick's INTENSITY */
        if (i == 0)
            pct_text(set.kick.intensity, t);
        return;
    }
    v = *sk_byte(f, i);
    sv = (int8_t)v;
    if (f == 4u && i == 1)               /* (9 Dec 2026: the place in DISTO's wavetable, kick.c dt_pos) */
        wv_pos_text(dt_table(), (int32_t)dt_pos(), t);
    else if (f == 4u && i == 2) {        /* SCREECH: its band */
        if (!v)
            text_cat(t, "OFF");
        else {
            int_text((int32_t)(500.0f * brk_exp2f_c((float)v * 0.0332f) + 0.5f), t);
            text_cat(t, " HZ");
        }
    } else if (sk_signed(f, i) && !(i == 1 || (f == 1u && i == 2))) {
        if (sv > 0)
            text_cat(t, "+");
        int_text(sv, t + (sv > 0 ? 1 : 0));
    } else if (i == 0) {                 /* the amount */
        if (!v)
            text_cat(t, "OFF");
        else if (f == 2u) {              /* COMP: its threshold */
            tenths_text(-(int32_t)v * 36 / 10, t);
            text_cat(t, " DB");
        } else {
            int_text(v, t);
            text_cat(t, "%");
        }
    } else if (f == 0u)
        if (i == 3)
            text_cat(t, v == 1u ? "BOTH" : v == 2u ? "PERC" : "BREAK");   /* (0.9.64: PERC; "+ DRUMS" for BOTH
                                          * before) */
        else
            ms_text(i == 1 ? att_ms(v) : rel_ms(v), t);
    else if (f == 2u) {
        if (i == 1) {
            float r = COMP_RATIO[v & 7u];
            if (r < 2.0f)
                text_cat(t, "1.5");
            else
                int_text((int32_t)r, t);
            text_cat(t, ":1");
        } else
            ms_text(i == 2 ? att_ms(v) : rel_ms(v), t);
    } else {                             /* SUB, SCREAM: about their frequency */
        int_text((int32_t)((i == 1 ? 110.0f * brk_exp2f_c((float)sv * 0.024f) : 620.0f * brk_exp2f_c((float)sv * 0.04f)) + 0.5f), t);
        text_cat(t, " HZ");
    }
}
static float sk_norm(uint32_t f, int i)  /* a setting 0..1, as its bar */
{
    uint8_t v;
#if LB_KM2
    if (sk_k2(f, i))
        return k2_norm(sk_k2(f, i));
#endif
    if (f >= SK_PRE) {                   /* (0.9.85: the PRE EQ's, BRK FLT) */
        const kick_px_t *x = kpx_at(set.kslot);
        uint32_t b = (f - SK_PRE) % 3u;
        return i ? 0.0f : f >= SK_PREQ ? (float)(*kpx_q((kick_px_t *)x, f - SK_PREQ) + 8) * 0.05f : f == SK_GATE ? (set.gate && set.gate < 100u ? (float)set.gate * 0.01f : 1.0f) : f == SK_XO ? (float)x->xo / (float)KICK_XO_N : f == SK_BFLT ? (set.fx.dj + 1.0f) * 0.5f :
               f >= SK_PRE + 3u ? (float)(x->eq_f[b] - KPX_FLO[b]) / (float)(KPX_FHI[b] - KPX_FLO[b]) :
               (float)(x->eq_g[b] + KICK_PX_DB) * (1.0f / (2.0f * KICK_PX_DB));
    }
    if (f >= 15u)                        /* (LOAF BREAKER: PITCH DROP .. KICK FX) */
        return f == 15u ? (i < 2 ? ks_normj(i ? KS_TIME : KS_DROP) : 0.0f) :
               f == 16u ? (i < 2 ? ks_normj(i ? KS_RTIME : KS_RUMBLE) : 0.0f) :
               f == 17u ? (i ? 0.0f : kick_macro_value(1)) :
               f == 18u ? (i ? 0.0f : ((float)set.kick_dj + 100.0f) * 0.005f) :
               f == 19u ? (i ? 0.0f : ks_normj(KS_HOLD)) :
               f == 21u ? (i || set.kick.l[KL_SUB].fx != KFX_DRIVE ? 0.0f : set.kick.l[KL_SUB].fa) :
               (i < 2 ? set.kfx[i].mix : 0.0f);
    if (f >= 9u)                         /* (LOAF BREAKER: TUNE .. MORPH) */
        return f == 9u ? (i ? 0.0f : ((float)set.ksyn[KS_TUNE] + 12.0f) * (1.0f / 24.0f)) :
               f == 10u ? (i ? 0.0f : set.kick.l[KL_SUB].decay) :
               f == 11u ? (i < 3 ? (float)set.kbass[1 + i] * 0.01f : 0.0f) :
               f == 12u ? (i ? 0.0f : (float)set.kbass[0] * 0.01f) :
               f == 13u ? (i ? 0.0f : (float)set.csub * 0.01f) :
               i == 0 ? (float)set.kmorph * 0.01f : i == 1 ? (float)(set.kmorph_to % KICK_MEMS) * (1.0f / (float)(KICK_MEMS - 1u)) : 0.0f;
    if (f >= 6u)
        return i == 0 ? sk_norm(4u, (int)(f - 5u)) : 0.0f;
    if (f == 5u)
        return i == 0 ? set.kick.intensity : 0.0f;
    v = *sk_byte(f, i);
    if (sk_signed(f, i))
        return ((float)(int8_t)v + 50.0f) * 0.01f;
    if (f == 4u && i == 1)
        return (float)dt_pos() / (float)KICK_WV_POS;
    if ((f == 0u && i == 3))             /* (BREAK, PERC, BOTH: left to right) */
        return v == 1u ? 1.0f : v == 2u ? 0.5f : 0.0f;
    if (f == 2u && i == 1)
        return (float)(v & 7u) * (1.0f / 7.0f);
    return (float)v * 0.01f;
}
/* turned: SEL + its knob (i 0), on KNOB, or on EDIT KICK's TERROR parts */
static uint8_t sk_quiet;                 /* (LOAF BREAKER: a preset putting values back: nothing said) */
static void sk_off_t(uint32_t f, int i, int32_t d) { selk_turn(f, i, d); }
static void sk_off_v(uint32_t f, int i, char *t) { selk_value(f, i, t); }
static uint8_t sk_home;                 /* (17 Dec 2026, FLEXOR: SUB DECAY on HOME K4 twice as fast (2.5 until 18 Dec), both ways:
                                         * set by main.c knob_turn round its call) */

#if LB_KM2
static int32_t sk_top(uint32_t f, int i) { return !sk_quiet && ((f == 1u && !i) || (f == 4u && i == 2)) ? 60 : 100; }
#endif
static void selk_turn(uint32_t f, int i, int32_t d)
{
    char t[16], n[20];
#if LB_KM2
    uint32_t cs0 = set.csub;             /* (CLEAN SUB before this turn: its repair below) */
#endif
#if LB_KM2                                /* (22 Dec 2026: MOTEUR 2's, their own say and safety at OFF) */
    if (sk_k2(f, i)) {
        k2_turn(sk_k2(f, i), d);
        return;
    }
#endif
    if (f != 18u && f != SK_BFLT && !sk_quiet && off_turn(f, f, i, d, sk_off_t, sk_off_v))
        return;                          /* (4 Dec 2026: back from OFF, its value; the filters' OFF is their middle) */
    if (f == 18u) {                      /* LOAF BREAKER: DRUM FLT: HOME K3's own (its say, its change) */
        if (i == 0)
            kick_flt_turn(d);
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    }
    if (f == SK_GATE) {                  /* (0.9.86: GATE, HOME's K1: 5 % a detent, OFF at the top) */
        if (i == 0) {
            set.gate = (uint8_t)clamp((int32_t)(set.gate ? set.gate : 100u) + d * 5, 5, 100);
            if (!sk_quiet) {
                if (set.gate >= 100u)
                    app_say("GATE", "OFF");
                else
                    say_int("GATE", set.gate, "%");
            }
            changed();
        }
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    }
    if (f == SK_BFLT) {                  /* (0.9.85: BRK FLT, HOME's break filter: its say, its change) */
        if (i == 0)
            brk_flt_turn(d);
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    }
    if (f >= SK_PRE) {                   /* (0.9.85: the PRE EQ's gains, 1 dB a detent, and frequencies, a semitone) */
        kick_px_t *x = kpx_at(set.kslot);
        uint32_t b = (f - SK_PRE) % 3u;
        if (i)
            return;
        if (f >= SK_PREQ) {              /* (0.9.94: a band's Q, a step a detent, -8 .. 12 as its page) */
            int8_t *q = kpx_q(x, f - SK_PREQ);
            *q = (int8_t)clamp((int32_t)*q + d, -8, 12);
        } else if (f == SK_XO)           /* (29 Nov 2026, FLEXOR: "si le paramètre xfreq est assigné à un knob, il
                                          * fonctionne dépendamment du mute ou du unmute": the knob the frequency
                                          * alone, 40 .. 300 Hz, never OFF, never the XSB key's mute; the KICK menu's X
                                          * FREQ still both) */
        {
            x->xo = xo_key ? xo_turn(x->xo, d)   /* (9 Dec 2026, FLEXOR: "mettre à 0 (off) le xsub sur la touche
                                          * noire": the XSB key held, its K1 down to OFF too, after X FREQ's pause at
                                          * 40 Hz; up from OFF 40 Hz) */
                           : (uint8_t)clamp((int32_t)x->xo + d, 1, (int32_t)KICK_XO_N);
            if (!x->xo)                  /* (OFF: muted too; K1 back to 40 Hz, the key brings it back) */
                x->xoff |= 1u;
        } else if (f >= SK_PRE + 3u)
            x->eq_f[b] = (int8_t)clamp((int32_t)x->eq_f[b] + d, KPX_FLO[b], KPX_FHI[b]);
        else
            x->eq_g[b] = (int8_t)clamp((int32_t)x->eq_g[b] + d, -KICK_PX_DB, KICK_PX_DB);
    } else if (f >= 15u) {               /* LOAF BREAKER: PITCH DROP, RUMBLE, PUNCH, HOLD, KICK FX */
        if ((f == 15u || f == 16u) && i < 2)
            ks_add(f == 15u ? (i ? KS_TIME : KS_DROP) : (i ? KS_RTIME : KS_RUMBLE), d);
        else if (f == 17u && i == 0) {
            uint32_t j;
            for (j = 0; j < KM_N; j++)
                *kick_macro(1, j) = knob_f(*kick_macro(1, j), d, 0.02f, 0.0f, 1.0f);
        } else if (f == 19u && i == 0)
            ks_add(KS_HOLD, d);
        else if (f == 20u && i < 2)
            set.kfx[i].mix = knob_f(set.kfx[i].mix, d, 0.02f, 0.0f, 1.0f);
        else if (f == 21u && i == 0) {   /* (0.9.62, FLEXOR: SUB DRIVE's gain; 0.9.66, FLEXOR: "indépendant du switch
                                          * on-off": the gain alone, SDR switches it on and off) */
            kick_layer_t *l = &set.kick.l[KL_SUB];
            l->fa = knob_f(l->fa, d, 0.02f, 0.0f, 1.0f);
        } else
            return;
    } else if (f >= 9u) {                /* LOAF BREAKER: TUNE, DECAY, REV BASS, GLIDE, CLEAN SUB, MORPH */
        if (f == 9u && i == 0)
            set.ksyn[KS_TUNE] = (int8_t)clamp((int32_t)set.ksyn[KS_TUNE] + (d > 0 ? 1 : -1), -12, 12);
        else if (f == 10u && i == 0)
            set.kick.l[KL_SUB].decay = knob_f(set.kick.l[KL_SUB].decay, d, sk_home ? 0.04f : 0.02f, 0.0f, 1.0f);
        else if (f == 11u && i < 3)
            set.kbass[1 + i] = (uint8_t)clamp((int32_t)set.kbass[1 + i] + d * 2, 0, 100);
        else if (f == 12u && i == 0)
            set.kbass[0] = (uint8_t)clamp((int32_t)set.kbass[0] + d * 2, 0, 100);
        else if (f == 13u && i == 0)
            set.csub = (uint8_t)clamp((int32_t)set.csub + d * 2, 0, 100);
        else if (f == 14u && i == 0)
            set.kmorph = (uint8_t)clamp((int32_t)set.kmorph + d * 2, 0, 100);
        else if (f == 14u && i == 1)
            set.kmorph_to = (uint8_t)clamp((int32_t)(set.kmorph_to % KICK_MEMS) + (d > 0 ? 1 : -1), 0, KICK_MEMS - 1);
        else
            return;
    } else if (f >= 6u) {                /* (T+ TYPE, SCREECH, TAIL alone) */
        if (i == 0)
            selk_turn(4u, (int)(f - 5u), d);
        return;
    } else if (f == 5u) {                /* DRIVE */
        if (i)
            return;
        set.kick.intensity = knob_f(set.kick.intensity, d, 0.02f, 0.0f, 1.0f);
    } else {
        uint8_t *b = sk_byte(f, i);
        if (sk_signed(f, i))
            *b = (uint8_t)(int8_t)clamp((int32_t)(int8_t)*b + d * 2, -50, 50);
        else if (f == 4u && i == 1) {    /* (9 Dec 2026: a curve of DISTO's wavetable a detent, its table kept; WT's
                                          * POSITION goes between them) */
            int32_t p = (int32_t)dt_pos();
            p = d > 0 ? (p / 10 + 1) * 10 : (p + 9) / 10 * 10 - 10;
            if (dt_table())              /* (fewer: a kick saved on another table: TYPE turned, D+'s nearest of the nine) */
                p = (int32_t)KICK_T_TYPE(&set.kick) * 10;
            dt_set(0u, (uint32_t)clamp(p, 0, (int32_t)KICK_WV_POS));
        }
        else if (f == 0u && i == 3) {    /* (0.9.64, FLEXOR: BREAK, PERC, BOTH; stored 0, 2, 1: an older save's 1
                                          * stays BOTH) */
            static const uint8_t POS[3] = {0u, 2u, 1u};   /* (its place from its code, and back: the same) */
            *b = POS[clamp((int32_t)POS[*b % 3u] + (d > 0 ? 1 : -1), 0, 2)];
        }
        else if (f == 2u && i == 1)
            *b = (uint8_t)clamp((int32_t)*b + (d > 0 ? 1 : -1), 0, 7);
        else
#if LB_KM2                                /* (22 Dec 2026, FLEXOR's: SCREAM stops at 60, SCREECH too; a value saved past it
                                          * stays, and only comes down) */
            *b = (uint8_t)clamp((int32_t)*b + d * 2, 0, sk_top(f, i) > *b ? sk_top(f, i) : *b);
#else
            *b = (uint8_t)clamp((int32_t)*b + d * 2, 0, 100);
#endif
    }
#if LB_KM2                                /* (22 Dec 2026: two knobs repaired, D+ TAIL that did nothing and CLEAN SUB that took the
                                          * sub away under a SUB SPLIT: once turned on a kick; until then as it was saved) */
    if (sk_quiet)                        /* (a hand's turn alone: a motion, a preset saved before as they were; 23 Dec 2026,
                                          * D+ TAIL and CLEAN SUB too: such a motion changed the kick at its first PLAY) */
        ;
    else if (f == 4u && i == 3) {
        uint8_t *b = sk_byte(f, i);
        if ((int8_t)*b > 0)              /* (over 0 it does nothing: D+ TAIL ends there) */
            *b = 0u;
        k2_cur()->fix |= KICK_FIX_TAIL;
    } else if (f == 13u) {               /* (24 Dec 2026: as it leaves 0 alone, as SCREAM: a kick that uses it already keeps
                                          * its sound; its first detent made it 3 to 8 dB louder, and turning back didn't
                                          * undo it) */
        if (!cs0 && set.csub)
            k2_cur()->fix |= KICK_FIX_CSUB;
    } else if (f == 1u && !i)
        k2_scream();
#endif
    if (!sk_quiet) {
        selk_value(f, i, t);
        n[0] = 0;
        text_cat(n, SK_NAME[f % SK_N]);
        if (i || f == 4u) {
            text_cat(n, " ");
            text_cat(n, SKN_NAME[SK_KNOB[f % SK_N][i & 3]]);
        }
        app_say(n, t);
    }
    if (f == 0u || f == 2u)              /* (DUCK, COMP: the mix's; KICK FX the chain's; the rest the kick's alone) */
        changed();
    else if (f == 20u)
        changed_fx();
    else
        changed_kick();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
/* PRESETS on KNOB: what SEL + the knob picked does (DUCK, TERROR 2, COMP, TERROR, T+ DRIVE, T+ TYPE, T+ SCREECH,
 * T+ TAIL, DRIVE), any of the four */
static void selk_assign_k(uint32_t kn, int32_t d)   /* (ENV KNOB's knob, or EDIT KICK's K SET's) */
{
    static const uint8_t QAT[3] = {0u, 2u, 9u};   /* (0.9.94: the PRE Qs' places in SK_CODE, DUCK's, COMP's and TUNE's
                                          * old: this list walks them last, the others' order as before) */
    uint32_t f, c, p = 0u, k, j, n_ = SK_CODES - 3u;
    char n[12] = "SEL + K";
    kn &= 3u;
    f = selk_fn(kn);
    for (k = 0; k < SK_CODES; k++)       /* (where it is in the list now: p, 0 .. SK_CODES - 4) */
        if (SK_CODE[k] == f)
            for (j = 0, p = 0; j < SK_CODES; j++)
                if (j == k)
                    break;
                else if (j != 0u && j != 2u && j != 9u)
                    p++;
    if (f >= SK_PREQ && (!LB_KM2 || f < SK_PREQ + 3u))
        p = n_ + (f - SK_PREQ);
    p = (uint32_t)clamp((int32_t)p + (d > 0 ? 1 : -1), 0, (int32_t)SK_CODES - 1);
    if (p >= n_)
        c = QAT[p - n_];
    else
        for (c = 1u, j = 0; c < SK_CODES; c++)
            if (c != 2u && c != 9u && j++ == p)
                break;
    sk_code_set(kn, c + 1u);
    n[7] = (char)('1' + kn);
    n[8] = 0;
    app_say(n, SK_NAME[selk_fn(kn)]);
    changed();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}

/* LOAF BREAKER: after the eight styles, PRESET 1-4: FLEXOR's own, the four knobs' functions and their values, the same
 * for every kick (steps.kpre); PRESETS onto one: the kick playing takes it; SAVE there: the kick's four knobs into it */
#define KPRESETS 4u
static const char *const KPRE_NAME[KPRESETS] = {"PRESET 1", "PRESET 2", "PRESET 3", "PRESET 4"};
static void sk_set_norm(uint32_t f, float want)   /* a knob's function to a value (0..1), turned there quietly */
{
    uint32_t n;
    float was = sk_norm(f, 0), now;
    sk_quiet = 1u;
    for (n = 0; n < 600u && (was < want - 0.004f || was > want + 0.004f); n++) {
        int32_t d = was < want ? 1 : -1;
        selk_turn(f, 0, d);
        now = sk_norm(f, 0);
        if (now == was || (d > 0 ? now > want : now < want)) {   /* (stuck, or past it: the nearer of the two) */
            if (now != was && (d > 0 ? now - want > want - was : want - now > was - want))
                selk_turn(f, 0, -d);
            break;
        }
        was = now;
    }
    sk_quiet = 0u;
}
static const char *kstyle_name(void)    /* the style the four knobs have now, or CUSTOM */
{ return "";
    static const char *const EMPTY[KPRESETS] = {"PRESET 1 (EMPTY)", "PRESET 2 (EMPTY)", "PRESET 3 (EMPTY)",
                                                "PRESET 4 (EMPTY)"};
    uint32_t s, k;
    if (kstyle_at >= KSTYLES) {          /* (LOAF BREAKER: the PRESET n picked first, its knobs still as it gave them) */
        const uint8_t *p = steps.kpre[kstyle_at - KSTYLES];
        for (k = 0; k < 4u && sk_code(k) == p[k]; k++)
            ;
        if (!p[8])
            return EMPTY[kstyle_at - KSTYLES];
        if (k == 4u)
            return KPRE_NAME[kstyle_at - KSTYLES];
    }
    for (s = 0; s < KSTYLES; s++) {
        for (k = 0; k < 4u && selk_fn(k) == KSTYLE[s][k]; k++)
            ;
        if (k == 4u)
            return KSTYLE_NAME[s];
    }
    for (s = 0; s < KPRESETS; s++) {     /* (LOAF BREAKER: a preset's four functions) */
        for (k = 0; k < 4u && steps.kpre[s][8] && sk_code(k) == steps.kpre[s][k]; k++)
            ;
        if (k == 4u)
            return KPRE_NAME[s];
    }
    return "CUSTOM";
}
static uint8_t kcust[9], kleft[9];      /* the knobs as FLEXOR had them before PRESETS turned; as PRESETS left them */
static void kpre_take(uint8_t *p)        /* the four knobs now: codes, values (0..200), 1 */
{
    uint32_t k;
    for (k = 0; k < 4u; k++) {
        float v = sk_norm(selk_fn(k), 0);
        p[k] = (uint8_t)sk_code(k);
        p[4 + k] = (uint8_t)(v < 0.0f ? 0.0f : v > 1.0f ? 200.0f : v * 200.0f + 0.5f);
    }
    p[8] = 1u;
}
static void kpre_put(const uint8_t *p)   /* the kick playing takes them */
{
    uint32_t k;
    for (k = 0; k < 4u; k++)
        sk_code_set(k, p[k]);
    for (k = 0; k < 4u; k++)
        sk_set_norm(selk_fn(k), (float)p[4 + k] * 0.005f);
    changed();
}
static void kstyle_turn(int32_t d)
{ return;
    uint32_t k, c;
    uint8_t now[9];
    kpre_take(now);                      /* (changed since PRESETS last turned: those are FLEXOR's knobs, kept for an
                                          * empty PRESET n, so that SAVE there stores them) */
    for (k = 0; k < 8u && now[k] == kleft[k]; k++)
        ;
    if (k < 8u)
        for (k = 0; k < 9u; k++)
            kcust[k] = now[k];
    kstyle_at = (uint8_t)((kstyle_at + (d > 0 ? 1u : KSTYLES + KPRESETS - 1u)) % (KSTYLES + KPRESETS));
    if (kstyle_at >= KSTYLES) {          /* (LOAF BREAKER: PRESET 1-4: stored, its knobs; empty, FLEXOR's own back) */
        const uint8_t *p = steps.kpre[kstyle_at - KSTYLES];
        kpre_put(p[8] ? p : kcust);
        app_say(p[8] ? "STYLE" : KPRE_NAME[kstyle_at - KSTYLES], p[8] ? KPRE_NAME[kstyle_at - KSTYLES] : "EMPTY: SAVE STORES");
    } else {
        for (k = 0; k < 4u; k++) {       /* (each knob: the function's code, its place in SK_CODE + 1) */
            for (c = 0; c < SK_CODES && SK_CODE[c] != KSTYLE[kstyle_at][k]; c++)
                ;
            sk_code_set(k, c + 1u);
        }
        app_say("STYLE", KSTYLE_NAME[kstyle_at]);
    }
    kpre_take(kleft);
    set_dirty = 1u;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static int kpre_store(void)              /* LOAF BREAKER: SAVE on STYLE, PRESET n picked: the four knobs into it; 0 not */
{
    uint8_t *p = steps.kpre[(uint32_t)(kstyle_at - KSTYLES) % KPRESETS];
    if (KCUT(KP_STYLE) || ui.page != PG_KICK || KPN(KP_STYLE) || kstyle_at < KSTYLES)   /* (STYLE out: never) */
        return 0;
    kpre_take(p);
    return 1;
}
