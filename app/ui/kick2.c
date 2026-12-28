/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER, MOTEUR 2's pages (22 Dec 2026, FLEXOR: "différents modes de punch ... différents modes de kick ... pouvoir
 * changer ... comment fonctionne le sub, comment est-ce que c'est généré à la base ... qui gardent aussi les sonorités de
 * base ... pas brouillon"). (Part of app.c's unity: kick.c includes it, the CUSTOMs' alone, LB_KM2.)
 * The menu opens on P: K1 PRESET, then how each of the kick's three sources is MADE: K2 SUB, K3 PUNCH, K4 HIT; at the
 * left end the kick as it always was (909, 909, CLICK). A mode's own knobs are on the pages those layers always had:
 * BODY's SUB K4 COLOUR, ATTACK's PUNCH and CLICK K1-K4. P's second part, MAKE: K1 BASE, K2 DIRT, K3 DARK / RAW, K4 DICE
 * (make2.c). The rest sits on knobs that had nothing, or next to nothing, to do: SCREAM K2-K4 HIT FADE TAME, GLUE K4 LAST,
 * TAIL's END left of OFF AIR, its GATE K4 ROLL SUB.
 * Each knob is an id (K2_*): its name, its value, its bar and its turn are the same wherever it is met (its page, MIX, a
 * black key held, SEL + a knob). Each kick its own (app.c k2_at) */

/* (their ids, K2_*: kick.c, before BEGINNER's pages) */
static const char *const K2_NAME[K2_N] = {"", "SUB", "PUNCH", "HIT", "BASE", "DIRT", "DARK RAW", "DICE", "COLOUR", "DEPTH",
                                          "HEIGHT", "TIME", "", "LEVEL", "PITCH", "LENGTH", "DUCK", "HIT", "FADE", "TAME", "LAST",
                                          "ROLL SUB", "AIR", "END",
#if LB_KM3
                                          "EVOLVE", "TYPE", "MOVE",
#endif
};
#define K2_MODES 12u                     /* (the longest of the three lists) */
static const uint8_t K2_MN[3] = {KSM_N, KPM_N, KHM_N};
_Static_assert(KSM_N <= K2_MODES && KPM_N <= K2_MODES && KHM_N <= K2_MODES, "K2_MODES");
/* THEIR NAMES, a list a line: changed here and nowhere else (24 Dec 2026, FLEXOR: plain words a hardcore producer uses for a sound; working
 * names until they say; MAKE's: tools/make_kicks.json's first lines). What is saved is their place, never moved */
static const char *const K2_MODE[3][K2_MODES] = {
    {"909", "SAW", "DEEP", "REESE", "GROWL", "MOTOR", "GRAVEL", "PITCH DN", "PITCH UP", "MOTOR UP", "CRACKLE", "GRIND"},
    {"909", "808", "WOOD", "WHIP", "STAIRS", "RIP", "DOUBLE"},
    {"CLICK", "KNOCK", "SNAP", "BRK KICK", "BRK SNR"}};
/* what is heard, in the picture's few words (22 letters at most; no image: no engine, no block of wood) */
static const char *const K2_SAY[3][K2_MODES] = {
    {"THE 909'S ROUND SUB", "FATTER, WITH AN EDGE", "AN OCTAVE UNDER IT", "TWO SUBS OUT OF TUNE", "IT GROWLS UNDERNEATH",
     "A SUB IN PULSES", "ROUGH AND BROKEN UP", "FALLS AT EACH STEP", "CLIMBS AT EACH STEP", "PULSES THAT SPEED UP",
     "SCATTERED KNOCKS", "TWO DIRTS, BY TURNS"},
    {"THE 909'S THUMP", "A LONG BEND DOWN", "A SHORT LOW TONE", "FROM VERY HIGH, FAST", "DOWN IN STEPS",
     "ROUGH ON THE HIT", "TWICE, LIKE A FLAM"},
    {"THE CLICK, IN THE DIRT", "A KNOCK ON TOP", "A DRY SNAP ON TOP", "THE BREAK'S KICK", "THE BREAK'S SNARE"}};
#if LB_KM3
/* (27 and 28 Dec 2026, the second and third rounds) two knobs that pick a sound in a list, a detent each: LAST's TYPE (lch, dsp/kick.h KLC_*) and
 * MOVE, TAIL's END K4 (mov, KICK_MV + KMV_*, kick.c mv_over): the byte saved, its name, what is heard. A byte that is no line's (another
 * firmware's, one taken out: app/lb_custom.h) is the list's first */
enum { K2_LX = 2 + LB_K4_TORN + LB_K4_RIPS, K2_LN = K2_LX + LB_K4_MOVE + 2 * LB_K4_SLAM + 2 * LB_K4_STROKES + LB_K4_SWELL + LB_K4_332 };   /* (MOVE's
                                          * first line; how many) */
static const struct { const char *name, *say; uint32_t v; } K2_LIST[K2_LN] = {
    {"ROUND", "THE LOWS PUSH IT", KLC_ROUND},
    {"PULSE", "BREATHES WITH THE SUB", KLC_PULSE},
#if LB_K4_TORN
    {"TORN", "STICKS, THEN JUMPS", KLC_TORN},
#endif
#if LB_K4_RIPS
    {"RIPS", "CRACKS UP TO THE NEXT", KLC_RIPS},
#endif
#if LB_K4_MOVE
    {"OFF", "THE KICK AS IT WAS", 0u},
#endif
#if LB_K4_SLAM
    {"SLAM 1/2", "DIRT GONE, THEN BACK", KICK_MV + KMV_SLAM},
    {"SLAM 3/4", "DIRT GONE, BACK LATER", KICK_MV + KMV_SLAM + 1u},
#endif
#if LB_K4_STROKES
    {"STROKES 3", "THREE HITS OF DIRT", KICK_MV + KMV_STROKES},
    {"STROKES 4", "FOUR HITS OF DIRT", KICK_MV + KMV_STROKES + 1u},
#endif
#if LB_K4_SWELL
    {"SWELL", "THE SUB BREAKS UP", KICK_MV + KMV_SWELL},
#endif
#if LB_K4_332
    {"3+3+2", "TWO BLOWS, UNEVEN", KICK_MV + KMV_332},
#endif
};
#define K2_LISTS(id) ((id) == K2_LCH || (LB_K4_MOVE && (id) == K2_MOVE))
#if LB_K4_SLAM
static int k2_late(uint32_t v);          /* (kick.c: SLAM's dirt comes back after the kick has ended) */
#else
#define k2_late(v) 0
#endif
static uint8_t *k2_lb(uint32_t id) { kick_src_t *s = k2_at(set.kslot); return LB_K4_MOVE && id == K2_MOVE ? &s->mov : &s->lch; }
static uint32_t k2_line(uint32_t id)
{
    uint32_t i, e, a = LB_K4_MOVE && id == K2_MOVE ? K2_LX : 0u;
    for (i = a, e = a ? K2_LN : K2_LX; i < e; i++)
        if (K2_LIST[i].v == *k2_lb(id))
            return i;
    return a;
}
#endif
/* a mode's knobs as it is first picked: COLOUR; DEPTH HEIGHT TIME own; LEVEL PITCH LENGTH own */
static const uint8_t K2_ST[3][K2_MODES][4] = {
    {{0u, 0u, 0u, 0u}, {50u}, {50u}, {50u}, {25u}, {35u}, {50u}, {35u}, {35u}, {14u}, {46u}, {35u}},
    {{0u, 0u, 0u, 0u}, {100u, 50u, 50u, 50u}, {100u, 50u, 50u, 50u}, {100u, 50u, 50u, 50u}, {100u, 50u, 50u, 50u},
     {100u, 50u, 50u, 50u}, {100u, 50u, 50u, 50u}},
    {{0u, 0u, 0u, 0u}, {70u, 50u, 50u, 50u}, {70u, 50u, 50u, 50u}, {70u, 50u, 50u, 50u}, {70u, 50u, 50u, 50u}}};
static const char *const K2_POWN[KPM_N] = {"", "HANG", "FALL", "BODY", "FLOORS", "GRAIN", "BODY"};   /* (PUNCH's K4) */

static kick_src_t *k2_cur(void) { return k2_at(set.kslot); }
static uint8_t *k2_modep(kick_src_t *s, uint32_t w) { return w == 0u ? &s->sub : w == 1u ? &s->punch : &s->hit; }
static uint32_t k2_mode(uint32_t w)      /* (the kick playing's mode of source w: 0 SUB, 1 PUNCH, 2 HIT) */
{
    uint32_t m = *k2_modep(k2_cur(), w);
    return m < K2_MN[w] ? m : 0u;
}
static void mk_value(uint32_t id, char *t);   /* (make2.c) */
static float mk_norm(uint32_t id);
static void mk_turn(uint32_t id, int32_t d);
static uint32_t mk_dices(void);
static void k2_val_in(uint32_t id, uint8_t i, char *t);
static uint8_t k2_offz;                  /* (TAIL's K4: AIR turned down to nothing last) */
static uint8_t sk_quiet;                 /* (selk.c: a preset, a motion putting a knob back: nothing said, no safety) */
static uint8_t k2_foc;                   /* (P: the mode turned last, 1 + w: its few words on the picture; 0 PRESET) */
static uint8_t k2_old;                   /* (24 Dec 2026: the knob asked for is the one MOTEUR 2's took the place of: MORE's
                                          * SCREAM and SUB, kickpage.c ka_in) */
#if LB_KM3
static uint8_t k2_new;                   /* (27 Dec 2026: the knob asked for is this id, on no old part: EVOLVE, TYPE, MOVE: kickpage.c ka_in) */
#endif
static uint32_t k2_id(int i)             /* the id of knob i on the page shown; 0 none of MOTEUR 2's */
{
    if (k2_old)
        return K2__;
#if LB_KM3
    if (k2_new)
        return k2_new;
#endif
    switch (ui.kpage) {
    case KP_PRESET: if (KCUT(KP_PRESET)) break; return i ? K2_MSUB + (uint32_t)i - 1u : K2__;
    case KP_MAKE: if (KCUT(KP_MAKE)) break; return K2_BASE + (uint32_t)i;
    case KP_LAYER: if (KCUT(KP_LAYER)) break;
        if (ui.klayer == KL_SUB)
            return i == 3 && k2_mode(0u) ? K2_COL : K2__;
        if (ui.klayer == KL_PUNCH)
            return k2_mode(1u) ? K2_P0 + (uint32_t)i : K2__;
        return ui.klayer == KL_CLICK && k2_mode(2u) ? K2_H0 + (uint32_t)i : K2__;
    case KP_MIX: if (KCUT(KP_MIX)) break; return i == 1 && k2_mode(1u) ? K2_P0 : i == 3 && k2_mode(2u) ? K2_H0 : K2__;
    case KP_MACRO: if (KCUT(KP_MACRO)) break; return i == 1 && k2_mode(1u) ? K2_P0 : K2__;
    case KP_GLUE: if (KCUT(KP_GLUE)) break; return i == 3 ? K2_LAST : K2__;
    case KP_GATE: if (KCUT(KP_GATE)) break; return i == 3 ? K2_ROLL : K2__;
    case KP_TAIL: if (KCUT(KP_TAIL)) break; return i == 3 ? K2_END : K2__;
    default: return K2__;
    }
    return K2__;                         /* (a page that is gone) */
}
static uint8_t *k2_byte(uint32_t id)     /* (a 0..100 setting's byte; the modes, BASE, DIRT, DARK / RAW, DICE, END: none) */
{
    kick_src_t *s = k2_cur();
    if (id >= K2_P0 && id <= K2_P3)
        return &s->p[id - K2_P0];
    if (id >= K2_H0 && id <= K2_H3)
        return &s->h[id - K2_H0];
    if (id >= K2_SC0 && id <= K2_SC2)
        return &s->sc[id - K2_SC0];
    return id == K2_COL ? &s->col : id == K2_LAST ? &s->last : id == K2_ROLL ? &s->roll : id == K2_AIR ? &s->air : 0;
}
#if LB_KM3
/* EVOLVE (LAST's K3; dsp/kick.c la_out_of) goes both ways from an OFF in its middle, -100 .. 100, 2 a detent, a moment there: right LAST comes in
 * along the tail, left it is the hit's alone */
static int32_t k2_evo(void) { int32_t v = (int8_t)k2_at(set.kslot)->evo; return v < -100 || v > 100 ? 0 : v; }   /* (past them: another firmware's) */
#define K2_STOPS(id) ((id) == K2_END || (id) == K2_EVO)     /* (a turn stops at their OFF) */
#else
#define K2_STOPS(id) ((id) == K2_END)
#endif
static const char *k2_name(uint32_t id)
{
    if (id == K2_P0 && (KPQ(KP_MIX) || KPQ(KP_MACRO) || ui.kpage == KP_OUT))
        return "PUNCH";
    if (id == K2_H0 && (KPQ(KP_MIX) || ui.kpage == KP_OUT))
        return "HIT";
    if (id == K2_P3)
        return K2_POWN[k2_mode(1u)];
    if (id == K2_END && k2_cur()->air)
        return "AIR";
    return K2_NAME[id < K2_N ? id : 0u];
}
static float k2_note_hz(void)            /* (the SUB's note: LAB's NOTE or its PITCH, TUNE) */
{
    return (klab.cur.note ? kick_lab_ms(KLM_NOTE, klab.cur.note) : kick_pitch_hz(KL_SUB, set.kick.l[KL_SUB].pitch)) *
           brk_exp2f_c((float)set.ksyn[KS_TUNE] * (1.0f / 12.0f));
}
static int k2_zero(uint32_t id)          /* (0 of it is OFF) */
{
    return id == K2_LAST || id == K2_ROLL || id == K2_AIR || (id >= K2_SC0 && id <= K2_SC2) || id == K2_H0 || id == K2_H3 ||
           id == K2_P0;
}
/* MOTOR's COLOUR: its pulses in the tempo, then slower and slower (23 Dec 2026, FLEXOR; dsp kick.c tn_make, its STALL). PITCH UP's,
 * PITCH DN's and GRIND's steps the same (PITCH UP's last: each shorter than the one before; GRIND's 3+3+2, in 32nds);
 * MOTOR UP's strokes a beat (24 Dec 2026) */
static const char *const K2_MOTOR[6] = {"1/32", "1/16T", "1/16", "1/8T", "1/8", "SLOWING"};
static const char *const K2_RUN[6] = {"3", "4", "6", "2+2", "3+3", "2+2+2"};
static const uint8_t K2_MOTC[6] = {0u, 14u, 35u, 70u, 85u, 100u};   /* (their COLOUR: MAKE's MOTOR, 35, a 16th) */
static int k2_grid(void)                 /* (a SUB in the tempo: its COLOUR those six) */
{
    uint32_t m = k2_mode(0u);
    return m == KSM_MOTOR || (m >= KSM_PITCHDN && m != KSM_CRACKLE);
}
#if LB_KM3
/* (27 Dec 2026) tempo: REESE's and GRAVEL's COLOUR goes on left of its 0 %: six places in the tempo, a detent each, 1/32 at the left end
 * as MOTOR's (kick_src_t's tmp, dsp/kick.c tt_fat, tt_gravel). GRAVEL's: how long a piece is */
#define K2_TT0 4u                        /* (where one picked by hand begins: REESE 1/8T, GRAVEL 1/16) */
static int k2_tt_of(uint32_t m) { return m == KSM_REESE || m == KSM_GRAVEL; }
static int k2_tt(void) { return k2_tt_of(k2_mode(0u)); }
static uint32_t k2_tmp(void) { uint32_t g = k2_cur()->tmp; return k2_tt() && g <= KICK_TMP_N ? g : 0u; }
static const char *const K2_TT[2][KICK_TMP_N] = {{"1/32", "1/16T", "1/16", "1/8T", "1/8", "1/4"}, {"1/64", "1/32T", "1/16T", "1/16", "3+3+2", "1/8"}};
#endif
static void k2_tenths(uint32_t v, char *t)   /* ("3", "3.4") */
{
    char u[12];
    int_text((int32_t)(v / 10u), u);
    text_cat(t, u);
    if (v % 10u) {
        text_cat(t, ".");
        int_text((int32_t)(v % 10u), u);
        text_cat(t, u);
    }
}
static void k2_value(uint32_t id, char *t)
{
    kick_src_t *s = k2_cur();
    uint8_t *b = k2_byte(id);
    uint32_t v = b ? *b : 0u, m;
    char u[12];
    t[0] = 0;
    u[0] = 0;
    if (id >= K2_MSUB && id <= K2_MHIT) {
        text_cat(t, K2_MODE[id - K2_MSUB][k2_mode(id - K2_MSUB)]);
        return;
    }
    if (id >= K2_BASE && id <= K2_DICE) {
        mk_value(id, t);
        return;
    }
#if LB_KM3
    if (K2_LISTS(id)) {
        text_cat(t, K2_LIST[k2_line(id)].name);
        return;
    }
    if (id == K2_EVO) {
        int32_t n = k2_evo();
        text_cat(t, !n ? "OFF" : n > 0 ? "TAIL " : "HIT ");
        if (n)
            int_text(n < 0 ? -n : n, t + text_n(t));
        return;
    }
#endif
    if (id == K2_END) {                  /* (left of OFF, AIR: the tail over before the next kick, by a share of the gap) */
        if (s->air) {
            int_text((int32_t)s->air, t);
            text_cat(t, "%");
        } else if (klab.cur.end)
            ms_text(kick_lab_ms(KLM_END, klab.cur.end), t);
        else
            text_cat(t, "OFF");
        return;
    }
    if (!b || !k2_name(id)[0])
        return;                          /* (a knob with nothing to do shows nothing) */
    if (id == K2_COL && !k2_mode(0u)) {  /* (COLOUR on a knob of its own, the SUB the 909: it has none) */
        text_cat(t, "909");
        return;
    }
    if (!v && k2_zero(id)) {
        text_cat(t, "OFF");
        return;
    }
#if LB_KM3
    if (id == K2_COL && k2_tmp()) {
        text_cat(t, K2_TT[k2_mode(0u) == KSM_GRAVEL][k2_tmp() - 1u]);
        return;
    }
#endif
    if (id == K2_COL && k2_grid()) {
        m = kick_motor_rate(v);
        text_cat(t, k2_mode(0u) == KSM_MOTORUP ? K2_RUN[m] : m == 5u && k2_mode(0u) == KSM_PITCHUP ? "RUSH" :
                    m == 5u && k2_mode(0u) == KSM_GRIND ? "3+3+2" : K2_MOTOR[m]);
        return;
    }
    if (id == K2_COL && k2_mode(0u) == KSM_CRACKLE) {   /* (24 Dec 2026: its knocks a second) */
        k2_tenths((uint32_t)(kick_knocks(v) * 10.0f + 0.5f), t);
        text_cat(t, "/S");
        return;
    }
    m = k2_mode(1u);
    if (id >= K2_P1 && id <= K2_P3) {    /* (PUNCH's: where the note falls from, how long, its own) */
        float f = kick_punch_unit(m, id - K2_P0, v);
        if (id == K2_P1) {
            hz_text(m == KPM_808 ? k2_note_hz() * (1.0f + f) : f, t);
            return;
        }
        if (id == K2_P2 || m == KPM_808 || m == KPM_WOOD || m == KPM_RIP) {
            ms_text(f, t);
            return;
        }
        if (m == KPM_STAIRS) {
            k2_tenths((uint32_t)(f * 10.0f + 0.5f), t);
            return;
        }
        v = (uint32_t)(f + 0.5f);
    }
    if (id == K2_H1) {                   /* (the HIT's, kick.c hit_make: PITCH 18 semitones down .. up, LENGTH; DUCK a %) */
        int32_t s = (int32_t)(v * 36u + 50u) / 100 - 18;
        if (s > 0)
            text_cat(t, "+");
        int_text(s, t + (s > 0));
        text_cat(t, " ST");
        return;
    }
    if (id == K2_H2) {
        ms_text(8.0f + 0.32f * (float)v, t);
        return;
    }
    int_text((int32_t)v, u);
    text_cat(t, u);
    text_cat(t, "%");
}
static float k2_norm(uint32_t id)
{
    kick_src_t *s = k2_cur();
    uint8_t *b = k2_byte(id);
#if LB_KM3
    if (id == K2_COL && k2_tmp())        /* (a hair under 0 %: a MOTION, 0 to 1, finds COLOUR as ever and never goes in the tempo by itself) */
        return -0.003f;
#endif
    if (b)
        return (float)*b * 0.01f;
    if (id >= K2_MSUB && id <= K2_MHIT)
        return (float)k2_mode(id - K2_MSUB) / (float)(K2_MN[id - K2_MSUB] - 1u);
#if LB_KM3
    if (id == K2_LCH)
        return (float)k2_line(id) * (1.0f / (float)(K2_LX - 1));
#if LB_K4_MOVE
    if (id == K2_MOVE)
        return (float)(k2_line(id) - K2_LX) * (1.0f / (float)(K2_LN - K2_LX - 1));
#endif
#endif
    if (id >= K2_N)
        return 0.0f;                     /* (a function's empty knob) */
    if (id == K2_END)
        return s->air ? (float)s->air * 0.01f : (float)klab.cur.end * (1.0f / (float)KICK_END_MAX);
#if LB_KM3
    if (id == K2_EVO)
        return 0.5f + 0.005f * (float)k2_evo();
#endif
    return mk_norm(id);
}
/* (a mode left on this kick, its knobs kept in RAM: turned past and back, as it was; another kick, or power off: its
 * first ones) */
static struct { uint8_t k, v[3][K2_MODES][4]; uint16_t on[3]; } k2_was;
static void k2_mode_set(uint32_t w, uint32_t m)
{
    kick_src_t *s = k2_cur();
    uint8_t *mode = k2_modep(s, w), *v = w == 0u ? &s->col : w == 1u ? s->p : s->h;
    uint32_t j, n = w ? 4u : 1u, was = k2_mode(w);
    if (k2_was.k != (uint8_t)(set.kslot + 1u)) {
        memset(&k2_was, 0, sizeof k2_was);
        k2_was.k = (uint8_t)(set.kslot + 1u);
    }
    if (was)
        k2_was.on[w] |= (uint16_t)(1u << was);
    for (j = 0; j < n; j++) {
        k2_was.v[w][was][j] = v[j];
        v[j] = !m ? 0u : k2_was.on[w] >> m & 1u ? k2_was.v[w][m][j] : K2_ST[w][m][j];
    }
#if LB_KM3
    if (!w) {                            /* (its place in the tempo with its COLOUR) */
        k2_was.v[0][was][1] = s->tmp;
        s->tmp = m && k2_was.on[0] >> m & 1u ? k2_was.v[0][m][1] : 0u;
        if (k2_tt_of(m) && !(k2_was.on[0] >> m & 1u) && !sk_quiet)
            s->tmp = K2_TT0, s->col = 0u;   /* (picked by hand for the first time: in the tempo at once, as MOTOR; right of it as ever) */
    }
#endif
    *mode = (uint8_t)m;
}
static void k2_scream(void)              /* (SCREAM turned: from 12 or less, on its new travel from then on; a kick saved
                                          * past it as it was, till it comes down or its HIT, FADE or TAME is turned) */
{
    if (KICK_TERROR2(&set.kick) <= 14u)
        k2_cur()->fix |= KICK_FIX_SCREAM;
}
static void k2_turn_in(uint32_t id, uint8_t i, int32_t d)   /* (a 0..100 setting; END: AIR 5 % a detent left of OFF) */
{
    uint8_t *b = k2_byte(id);
    kick_src_t *s = k2_cur();
    (void)i;
    if (id == K2_COL && k2_grid()) {     /* (its six, a detent each) */
        *b = K2_MOTC[clamp((int32_t)kick_motor_rate(*b) + (d > 0 ? 1 : -1), 0, 5)];
        return;
    }
#if LB_KM3
    if (id == K2_COL && k2_tt() && (k2_tmp() || (d < 0 && !*b && !sk_quiet))) {   /* (tempo: a detent a place; a MOTION goes out of it at once) */
        int32_t p = sk_quiet ? 0 : clamp((int32_t)k2_tmp() + (k2_tmp() ? 0 : (int32_t)KICK_TMP_N + 1) + (d > 0 ? 1 : -1), 1, (int32_t)KICK_TMP_N + 1);
        s->tmp = p <= (int32_t)KICK_TMP_N ? (uint8_t)p : 0u;
        *b = 0u;
        return;
    }
#endif
    if (id == K2_END) {
        int32_t p = (s->air ? -(int32_t)((s->air + 4u) / 5u) : (int32_t)klab.cur.end) + d;
        k2_offz = 0u;
        if (s->air) {                    /* (AIR's side: down to OFF; an END set before AIR came, from its own knob, stays) */
            s->air = (uint8_t)(clamp(-p, 0, 20) * 5);
            k2_offz = !s->air;
        } else if (p < 0 && !klab.cur.end)
            s->air = (uint8_t)(clamp(-p, 1, 20) * 5);
        else
            klab.cur.end = (uint8_t)clamp(p, 0, (int32_t)KICK_END_MAX);   /* (never across OFF in one turn) */
        return;
    }
#if LB_KM3
    if (id == K2_EVO) {
        int32_t v = k2_evo(), n = clamp(v + d * 2, -100, 100);
        s->evo = (uint8_t)(v && (v > 0) != (n > 0) ? 0 : n);
        return;
    }
#endif
    if (id == K2_ROLL && !sk_quiet)      /* (23 Dec 2026: its own knob turned: the RSB key's word over, the kick's back) */
        dx.rs = RS_OWN;
    if (b)
        *b = (uint8_t)clamp((int32_t)*b + d * 2, 0, 100);
    if (id >= K2_SC0 && id <= K2_SC2)    /* (the three back at 0: no jump to SCREAM as it was) */
        s->fix |= KICK_FIX_SCREAM;
}
static void k2_val_in(uint32_t id, uint8_t i, char *t)
{
    (void)i;
    k2_value(id, t);
#if LB_KM3
    if (id == K2_COL && k2_tt() && !k2_tmp() && !k2_cur()->col)   /* (its 0 %, between the tempo and as ever: a moment there) */
        t[0] = 0, text_cat(t, "OFF");
#endif
    if (id == K2_DARK ? !k2_cur()->dark : id == K2_END && k2_offz)   /* (its middle, 0; AIR just down to nothing: the safety at OFF
                                          * before END's own turns) */
        t[0] = 0, text_cat(t, "OFF");
}
static void k2_turn(uint32_t id, int32_t d)
{
    char t[16];
    if (id >= K2_BASE && id <= K2_DICE) {
        mk_turn(id, d);
        k2_value(id, t);
        if (!sk_quiet)
            app_say(id == K2_DARK ? "TONE" : K2_NAME[id], id == K2_DICE && !mk_dices() ? "THE KICK AS IT WAS" : t);
    } else if (id >= K2_MSUB && id <= K2_MHIT) {
        uint32_t w = id - K2_MSUB, m = k2_mode(w);
        int32_t n = clamp((int32_t)m + (d > 0 ? 1 : -1), 0, (int32_t)K2_MN[w] - 1);
        k2_foc = (uint8_t)(1u + w);
        if ((uint32_t)n != m)
            k2_mode_set(w, (uint32_t)n);
        app_say(K2_MODE[w][n], K2_SAY[w][n]);
#if LB_KM3
    } else if (K2_LISTS(id)) {
        int32_t a = id == K2_LCH ? 0 : K2_LX, n = clamp((int32_t)k2_line(id) + (d > 0 ? 1 : -1), a, a ? K2_LN - 1 : K2_LX - 1);
        *k2_lb(id) = (uint8_t)K2_LIST[n].v;
        app_say(K2_LIST[n].name, k2_late(K2_LIST[n].v) ? "THE KICK ENDS TOO SOON" : K2_LIST[n].say);
#endif
    } else {
        if (!k2_name(id)[0])
            return;                      /* (a mode with no fourth knob, a function's empty one) */
        if (id == K2_COL && !k2_mode(0u)) {
            app_say("COLOUR", "PICK A SUB: SOUND, K2");
            return;
        }
        if (sk_quiet || !(k2_zero(id) || K2_STOPS(id) || (LB_KM3 && id == K2_COL)) || !off_turn(0x300u + id, id, 0, d, k2_turn_in, k2_val_in))
            k2_turn_in(id, 0, d);
        k2_value(id, t);
#if LB_KM3
        if (id == K2_EVO) {              /* (what it does, said with it) */
            int32_t n = k2_evo();
            if (!sk_quiet)
                app_say(t, !n ? "LAST ALL ALONG" : n > 0 ? "LAST ON THE TAIL ONLY" : "LAST ON THE HIT ONLY");
        } else if (id == K2_COL && k2_tt() && !k2_tmp() && !k2_cur()->col) {
            if (!sk_quiet)
                app_say("COLOUR 0%", "LEFT: IN THE TEMPO");
        } else
#endif
        if (!sk_quiet)
            app_say(k2_name(id), t);
    }
    set_dirty = 1u;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    changed_kick();
}
static const char *k2_words(void)        /* (the picture's few words where a mode is on or picked; 0: the page's) */
{
    if (KPQ(KP_PRESET) && k2_foc && k2_foc <= 3u)
        return K2_SAY[k2_foc - 1u][k2_mode(k2_foc - 1u)];
    if (KPQ(KP_LAYER) && ui.klayer != KL_GRIT) {
        uint32_t w = ui.klayer == KL_SUB ? 0u : ui.klayer == KL_PUNCH ? 1u : 2u;
#if LB_KM3
        if (!w && k2_tmp())
            return k2_mode(0u) == KSM_GRAVEL ? "BROKEN UP IN TIME" : "IT TURNS IN TIME";
#endif
        return k2_mode(w) ? K2_SAY[w][k2_mode(w)] : 0;
    }
    return 0;
}
static int k2_close(void)                /* (a PUNCH or HIT mode's own page, EDIT ZOOM AUTO: its hit up close, 150 ms) */
{
    return !ez_idx() && KPQ(KP_LAYER) &&
           ((ui.klayer == KL_PUNCH && k2_mode(1u)) || (ui.klayer == KL_CLICK && k2_mode(2u)));
}
/* (a black key that turns something of the kick on while it is held, or with its LATCH a press each) */
static void k2_hold(uint32_t kdn, uint32_t keys, uint32_t f, uint8_t *on, uint32_t amt, uint32_t latch, const char *say)
{
    uint32_t b = PAD_BIT(f), v = kdn & b ? (*on && latch ? 0u : amt) : *on && !latch && !(keys & b) ? 0u : *on;
    if (v == *on)
        return;
    *on = (uint8_t)v;
    app_say(BKF_LONG[f], v ? say : "OFF");
    changed_kick();
    ui.redraw |= RG_FOOT;
}
static int k2_dead(uint32_t p)           /* (a layer's effect with nothing to work on: PUNCH's, CLICK's, their mode on) */
{
    return (p == 4u && k2_mode(1u)) || (p == 8u && k2_mode(2u));
}
#ifdef PLAT_HOST
static void k2_poll(void)                /* (each frame: that page open, by its old number, as its mode comes, another kick, a black key
                                          * held: the layer's own page instead; the FM-1 has no page for it) */
{
    uint32_t p = 2u + 2u * ui.klayer;
    if (ui.page == PG_KICK && KPQ(KP_FX) && k2_dead(p))
        kick_part_set(p - 1u);
}
#endif
#include "make2.c"
