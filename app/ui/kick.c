/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the KICK page (EDIT): the kick's layers, effects, macros and output. (Part of app.c's unity: included
 * there in order.) */

/* ---- the KICK page (PRD K-*): EDIT opens it, EDIT again the next sub-page. The white keys are the kick's 16
 * steps, ALGORITHM the layer, PRESETS the built-in kicks, SEL + EDIT through the FX chain or around it */
enum { KP_MIX, KP_LAYER, KP_FX, KP_MACRO, KP_OUT, KP_TERROR, KP_TMORE, KP_TERROR2, KP_SYN1, KP_SYN2, KP_BASS, KP_KNOBS,
       KP_KSET, KP_CMORPH, KP_STYLE, KP_TAIL, KP_TAIL2, KP_STACK, KP_TOOLS, KP_PRESET, KP_TOK, KP_GATE, KP_PREQ, KP_PREQ2, KP_XSUB, KP_PREQ3, KP_WRECK, KP_EQL, KP_EQM, KP_EQH, KP_MBD, KP_HARM, KP_DENV, KP_WAVE, KP_CPU, KP_LOUD, KP_MEQ, KP_GLUE,
#if LB_KM2
       KP_MAKE,                          /* (22 Dec 2026, MOTEUR 2: P's second part, kick2.c, make2.c) */
#endif
       KPAGES };   /* (KP_TOK,
                                          * KP_GATE: 0.9.45, FLEXOR's Kick Lab 2) */   /* (KP_PRESET: LOAF
                                          * BREAKER 0.253, FLEXOR: ATTACK's first part, the built-in kicks alone) */
/* LOAF BREAKER: the KICK LAB, the menu's LAB section (klab in app.c, kick.h kick_lab_t): TAIL (K1 MODE, K2 NOTE, K3
 * CURVE, K4 END), TAIL + (K1 FILTER, K2 F TIME, K3 DRIVE), STACK (K1 ATTACK, K2 CROSS, K3 FADE, K4 SOLO), TOOLS (K1
 * MUTATE, K2 A/B) */
#define KCUT(p) ((((p) < 32 ? KCM0 >> ((uint32_t)(p) & 31u) : KCM1 >> ((uint32_t)(p) & 31u))) & 1u)
#define KPQ(p) (!KCUT(p) && ui.kpage == (p))
#define KPN(p) (KCUT(p) || ui.kpage != (p))
static int klab_page(void) { return ui.kpage >= KP_TAIL && ui.kpage <= KP_TOOLS; }
static void klab_value(int i, char *t);
static float klab_norm(int i);
static void klab_turn(int i, int32_t d);
static void ab_take(void);
#if !LB_AG
static struct {                          /* (17 Dec 2026: KICK › MORE › LEVEL's, below, in RAM alone; 18 Dec 2026: one
                                          * object, in .data for lu_l1's -999, where there was room: its bytes merged
                                          * among the others' pushed a block of them 16 B on, SRAM free 16 B less) */
    uint32_t sig;                        /* lu_sig: the kick lu_l1 is of, lu_hash; 0 none */
    int16_t l1;                          /* lu_l1: tenths of LUFS; -999 not measured, or silent */
    uint16_t tx, cnt;                    /* lu_tx: the tempo measured at, x10; lu_cnt: MATCH ALL's kicks silent + 32 x
                                          * at a limit */
    uint8_t all, back, on;               /* LUALL_R: MATCH ALL's kick on it + 1, 0 none; lu_back: the kick to come back
                                          * to (a MATCH waiting: its kick); lu_on: LU_* */
} lu_st = { 0u, -999, 0u, 0u, 0u, 0u, 0u };
#define lu_sig lu_st.sig
#define lu_l1 lu_st.l1
#define lu_tx lu_st.tx
#define lu_cnt lu_st.cnt
#define lu_all lu_st.all
#ifndef CUT_LUALL
#define CUT_LUALL 0
#endif
#define LUALL_R (CUT_LUALL ? 0u : lu_st.all)
#define lu_back lu_st.back
#define lu_on lu_st.on
#else
#define LUALL_R lu_all                   /* (AUTO GAIN's kicks heard in silence, app.c) */
#endif
/* (LOAF BREAKER TEST: TERROR, TERROR +, TERROR 2 the kick's own settings of them, ENV's KNOB functions 3, 4, 1) */
static void selk_turn(uint32_t f, int i, int32_t d);
static void selk_value(uint32_t f, int i, char *t);
static float sk_norm(uint32_t f, int i);
static uint32_t selk_fn(uint32_t knob);
static const char *sk_short(uint32_t f);
static const char *sk_kname(uint32_t f, int i);
/* LOAF BREAKER: the KNOBS section: KNOBS, K1-K4 what SEL + K1..K4 turns (each function's first setting), with the
 * kick's picture; K1 SET .. K4 SET (ui.kks), that knob's function's settings, as ENV KNOB. The kick playing's (each
 * kick memory its own: steps.kx) */
static int kp_knobs(void) { return KPQ(KP_KNOBS) || KPQ(KP_KSET); }
static uint32_t kn_fn(int i) { return selk_fn(KPQ(KP_KSET) ? ui.kks & 3u : (uint32_t)(i & 3)); }
static int kn_i(int i) { return KPQ(KP_KSET) ? i : 0; }
/* LOAF BREAKER: SYNTH's CLEAN · MORPH part: K1 CLEAN SUB, K2 MORPH, K3 its TO KICK (ENV KNOB's functions 13, 14: their
 * own place, the kick's own, with no knob given them) */
static uint32_t cm_fn(int i) { return i == 0 ? 13u : 14u; }
/* LOAF BREAKER: KNOBS' STYLE part: K1-K4 each its knob's function (one at a time), PRESETS a style (TERROR, EARLY NEXT
 * GEN, HARDCORE ..) giving the four SEL + knobs their functions at once (the kick playing's); track.c has them */
static void kstyle_turn(int32_t d);
static void selk_assign_k(uint32_t kn, int32_t d);
static const char *kstyle_name(void);
static int cm_i(int i) { return i == 2 ? 1 : 0; }
static uint32_t kp_fn(void) { return KPQ(KP_TERROR) ? 3u : KPQ(KP_TMORE) ? 4u : 1u; }
static int kp_terror(void) { return ui.kpage >= KP_TERROR && ui.kpage <= KP_TERROR2; }
/* LOAF BREAKER: the kick's SYNTH (kick.h KS_*), its value as the foot shows it, as its bar, turned */
static uint32_t ks_of(int i) { return (KPQ(KP_SYN2) ? 4u : 0u) + (uint32_t)(i & 3); }
/* LOAF BREAKER TEST: the kick's BASS part: K1 GLIDE (0 .. 400 ms between two notes), K2 REV BASS (its level), K3 its
 * START (1/8 .. 5/8 of the beat), K4 its CURVE (slow .. sharp) */
static void kb_value(int i, char *t)
{
    uint32_t v = set.kbass[i & 3];
    t[0] = 0;
    if (i == 0 || i == 1) {
        if (!v) {
            text_cat(t, "OFF");
            return;
        }
        int_text(i == 0 ? (int32_t)(v * v * 4u / 100u) : (int32_t)v, t);
        text_cat(t, i == 0 ? " MS" : "%");
    } else if (i == 2) {
        int_text((int32_t)(125u + v * 5u) / 10, t);
        text_cat(t, "% BEAT");
    } else
        text_cat(t, v < 25u ? "SLOW" : v < 50u ? "SOFT" : v < 75u ? "SHARP" : "SNAP");
}
static void ks_text(uint32_t j, char *t);
static void ks_value(int i, char *t)
{
    if (KPQ(KP_BASS)) {
        kb_value(i, t);
        return;
    }
    ks_text(ks_of(i), t);
}
static void ks_text(uint32_t j, char *t)   /* (LOAF BREAKER: a SYNTH setting's value, by its KS_*: SEL + knob's too) */
{
    int32_t v = set.ksyn[j];
    t[0] = 0;
    if (j == KS_TIME || j == KS_RTIME) {
        float ms = j == KS_TIME ? 120.0f * brk_exp2f_c((float)v * 0.04f) : 2048.0f * brk_exp2f_c((float)v * 0.02f) / 44.1f;
        int_text((int32_t)(ms + 0.5f), t);
        text_cat(t, " MS");
    } else if (j == KS_HOLD && v > 0) {
        int_text(v * 5, t);
        text_cat(t, " MS");
    } else if ((j == KS_RUMBLE || j == KS_ASYM || j == KS_HOLD) && v <= 0)
        text_cat(t, j == KS_HOLD && v < 0 ? "SHORTER" : "OFF");
    else if (j == KS_RUMBLE || j == KS_ASYM) {
        int_text(v * 2, t);
        text_cat(t, "%");
    } else {
        if (v > 0)
            text_cat(t, "+");
        int_text(v, t + (v > 0 ? 1 : 0));
        if (j == KS_TUNE)
            text_cat(t, " ST");
    }
}
static float ks_normj(uint32_t j);
static float ks_norm(int i)
{
    if (KPQ(KP_BASS))
        return (float)set.kbass[i & 3] * 0.01f;
    return ks_normj(ks_of(i));
}
static float ks_normj(uint32_t j)
{
    float v = (float)set.ksyn[j];
    return j == KS_TUNE ? (v + 12.0f) / 24.0f : j == KS_RUMBLE || j == KS_ASYM ? v / 50.0f : (v + 50.0f) * 0.01f;
}
static void ks_add(uint32_t j, int32_t d);
static void ks_turn(int i, int32_t d)
{
    if (KPQ(KP_BASS)) {
        set.kbass[i & 3] = (uint8_t)clamp((int32_t)set.kbass[i & 3] + d * 2, 0, 100);
        return;
    }
    ks_add(ks_of(i), d);
}
static void ks_add(uint32_t j, int32_t d)   /* (a SYNTH setting turned, by its KS_*) */
{
    int32_t v = set.ksyn[j];
    v = j == KS_TUNE ? clamp(v + (d > 0 ? 1 : -1), -12, 12) : clamp(v + d * 2, j == KS_RUMBLE || j == KS_ASYM ? 0 : -50, 50);
    set.ksyn[j] = (int8_t)v;
}

/* LOAF BREAKER: the kick memories, KICK 1..10 (KICK's PRESETS, SEQ's SELECT): the one playing kept as it is, the next
 * as it was left (the volume kept), its knobs with it: ENV KNOB's choices, CLEAN SUB, BASS, MORPH (kx_put, kx_get) */
static uint32_t kpre_mem(uint32_t slot)  /* (0.9.2, FLEXOR: the PRESET a kick memory shows: the one it came from; never
                                          * picked, the built-in it began as: settings_defaults' order) */
{
    const kick_lab_t *l = slot % KICK_MEMS == set.kslot % KICK_MEMS ? &klab.cur : klmem_at(slot % KICK_MEMS);
    return l->pre ? (uint32_t)(l->pre - 1u) : slot % KICK_PRESETS_MEM;
}
static void kick_mem_go(uint32_t n)      /* (LOAF BREAKER: KICK n, 0..9, as above; a track item's too) */
{
    float vol = set.kick.volume;
    char t[4];
    uint32_t j;
    (*kmem_at(set.kslot % KICK_MEMS)) = set.kick;
    for (j = 0; j < KS_N; j++)           /* (LOAF BREAKER: its SYNTH with it) */
        ksmem_at(set.kslot % KICK_MEMS)[j] = set.ksyn[j];
    kx_put(set.kslot);
    kfx_put(set.kslot);                  /* (0.9.26, FLEXOR: its FX section, EQ, FX1, FX2, with it) */
    (*klmem_at(set.kslot % KICK_MEMS)) = klab.cur;   /* (LOAF BREAKER: its KICK LAB with it) */
    set.kslot = (uint8_t)(n % KICK_MEMS);
    klab.cur = (*klmem_at(set.kslot));
    set.kick = (*kmem_at(set.kslot));
    for (j = 0; j < KS_N; j++)
        set.ksyn[j] = ksmem_at(set.kslot)[j];
    kx_get(set.kslot);
    kfx_get(set.kslot);
    changed_fx();                        /* (its FX section to the engine) */
    set.kick.volume = vol;
    ui.kpreset = (uint8_t)kpre_mem(set.kslot);   /* (its PRESET: its own, 0.9.2) */
    if (!LUALL_R)                         /* (LOAF BREAKER: TOOLS' A/B: this kick as it comes; 18 Dec 2026: not MATCH
                                          * ALL's kicks nor its way back: A/B as it was) */
        ab_take();
    int_text((int32_t)set.kslot + 1, t);
    app_say("KICK", t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    changed_kick();
}
/* LOAF BREAKER (0.9.32, FLEXOR): a built-in kick's part outside kick_t, after the SYNTH and the LAB zeroed (app.c
 * kt_extra: its SYNTH, LAB, KICK EQ; 0.9.39 every preset's but ROTTERDAM's and DISTORTO's, which leave the EQ as it was) */
static void kpre_extra(uint32_t p)
{
    if (kt_extra(p, set.ksyn, &klab.cur, set.keq))
        changed_fx();
}
static void kick_fresh(void);            /* (reset.c: the kick selected as it starts, its EQs and FX slots with it) */
/* LOAF BREAKER: OUT's K4 PRESET: the built-in kicks (KICK_PRESET_ORD's round, 0.9.39), then COPY KICK 1..20: that
 * memory's kick, its SYNTH and its knobs (KNOBS, CLEAN SUB, BASS, MORPH) onto the kick selected, its volume kept.
 * ui.kpreset: a built-in's table index (< KICK_PRESETS: what kick_lab_t.pre stores, + 1), or KICK_PRESETS + n, COPY K n */
#define KPRE_N (KICK_PRESETS_ON + KICK_MEMS)   /* (the round's length) */
static uint32_t kpre_pos(uint32_t v)     /* (ui.kpreset's place in the round; DISTORTO, out of it: INDUSTRIAL's) */
{
    uint32_t j;
    if (v >= KICK_PRESETS)
        return KICK_PRESETS_ON + (v - KICK_PRESETS) % KICK_MEMS;
    for (j = 0; j < KICK_PRESETS_ON; j++)
        if (KICK_PRESET_ORD[j] == (v == KICK_PRESET_DISTORTO ? 4u : v))
            return j;
    return 0;
}
static uint32_t kpre_at(uint32_t pos)
{
    pos %= KPRE_N;
    return pos < KICK_PRESETS_ON ? KICK_PRESET_ORD[pos] : KICK_PRESETS + pos - KICK_PRESETS_ON;
}
static void kpre_text(char *t)
{
    uint32_t p = ui.kpreset;
    if (p < KICK_PRESETS) {
        text_cat(t, KICK_PRESET_NAME[p]);
        return;
    }
    text_cat(t, "COPY K");
    int_text((int32_t)((p - KICK_PRESETS) % KICK_MEMS) + 1, t + 6);
}
static void kick_copy_from(uint32_t n)    /* (0.9.26: kick memory n's everything onto the kick playing, its volume kept: COPY
                                          * K n, SEL + ARP's paste) */
{
#if LB_NOKICK                             /* (LOAF BREAKER BREAK: no kick menu) */
    (void)n; return;
#endif
    float vol = set.kick.volume;
    uint32_t j;
    set.kick = (*kmem_at(n));
    set.kick.volume = vol;
    for (j = 0; j < KS_N; j++)
        set.ksyn[j] = ksmem_at(n)[j];
    kx_get(n);
    kfx_get(n);
    klab.cur = (*klmem_at(n));
    *kx2_at(set.kslot) = *kx2_at(n);     /* (0.9.45: its TOK and TAIL GATE too) */
    *kpx_at(set.kslot) = *kpx_at(n);     /* (0.9.82: its PRE EQ and SUB SPLIT) */
    set2.kwr[set.kslot % KICK_MEMS] = set2.kwr[n % KICK_MEMS];   /* (2 Dec 2026: its WRECK) */
    *kwv_at(set.kslot) = *kwv_at(n);     /* (9 Dec 2026: its WAVE) */
    *kme_at(set.kslot) = *kme_at(n);     /* (19 Dec 2026: its MID EQ, GLUE) */
#if LB_KM2
    *k2_at(set.kslot) = *k2_at(n);       /* (22 Dec 2026: its modes, MOTEUR 2) */
    mk_forget(set.kslot);                /* (MAKE: this one its OWN now) */
#endif
    set2.kps[set.kslot % KICK_MEMS] = set2.kps[n % KICK_MEMS];   /* (and its POST EQ, MB DRIVE, HARMONICS, DRIVE ENV) */
#if LB_AG
    ag_came = 1u;                        /* (23 Dec 2026: how loud it is and THIS KICK in them: its gain at once) */
#endif
    changed_kick();
    changed_fx();
}
static int kick_pick_at_drop(int32_t d);   /* (scene.c: a build running, the kick picked for the drop) */
static void lu_all_stop(void);           /* (below: MATCH ALL stopped, back on the kick it began on) */
static void kick_mem_turn(int32_t d)
{
#if LB_NOKICK                             /* (LOAF BREAKER BREAK: no kick memory to pick) */
    (void)d; return;
#endif
    if (kick_pick_at_drop(d))
        return;
    lu_all_stop();                       /* (18 Dec 2026: a kick picked during MATCH ALL: from the one it began on) */
    kick_mem_go((set.kslot % KICK_MEMS + (d > 0 ? 1u : KICK_MEMS - 1u)) % KICK_MEMS);
}
static const char *const KPAGE_NAME[KPAGES] = {"MIX", "LAYER", "LAYER FX", "MACRO", "OUT", "DISTO", "DISTO +",
                                                "SCREAM", "SYNTH", "SYNTH +", "BASS", "KNOBS", "K SET",
                                                "CLEAN MORPH", "ASSIGN", "TAIL", "TAIL +", "STACK", "TOOLS", "PRESET",
                                                "TOK", "TAIL GATE", "PRE LOW", "PRE MID", "SUB SPLIT", "PRE HIGH",
                                                "WRECK", "LOW", "MID", "HIGH", "MB DRIVE",
                                                "HARMONICS", "DRIVE ENV", "WAVETABLE", "CPU", "LEVEL", "MID EQ", "GLUE"
#if LB_KM2
                                                , "MAKE"
#endif
                                                };
/* the kick's parts in a row, as ALGORITHM turns through them: MIX, SUB, SUB FX, PUNCH, PUNCH FX, GRIT, GRIT FX,
 * CLICK, CLICK FX, MACRO, OUT (each a sub-page, and for a layer its layer); LOAF BREAKER TEST: then EQ BANDS, EQ
 * SHAPE (the KICK EQ page), FX 1, FX 2 (the FX page on the kick's slots), TERROR, TERROR +, TERROR 2 */
#define KP_BASE (3u + 2u * KICK_LAYERS)
#define KPARTS (KP_BASE + 40u + (LB_KM2 ? 1u : 0u))       /* (LOAF BREAKER: then the LAB's TAIL, TAIL +, STACK, TOOLS; then PRESET, 0.253; TOK,
                                          * TAIL GATE, 0.9.45) */
#define KP_PART_PRESET (KP_BASE + 21u)
#define KP_PART_TOK (KP_BASE + 22u)
#define KP_PART_GATE (KP_BASE + 23u)
#define KP_PART_PREQ (KP_BASE + 24u)     /* (0.9.82, FLEXOR: DIRT's PRE EQ, PRE EQ +, SUB SPLIT, its last three) */
static int kpx_page(void) { return ui.kpage >= KP_PREQ && ui.kpage <= KP_PREQ3; }   /* (0.9.87: PRL PRM XSUB PRH) */
#define KP_PART_WRK (KP_BASE + 28u)      /* (2 Dec 2026, FLEXOR: DIST's WRECK, last) */
static int wr_page(void) { return KPQ(KP_WRECK); }
#define KP_PART_WV (KP_BASE + 35u)       /* (9 Dec 2026, FLEXOR: "une wavetable de distorsion") DIST's WAVE, last */
static int wv_page(void) { return KPQ(KP_WAVE); }   /* (D+, KP_TMORE, draws it too) */
#define KP_PART_CPU (KP_BASE + 36u)      /* (10 Dec 2026, FLEXOR: "une page pour avoir des données sur le pourcentage et
                                          * sur ce qui pèse vraiment sur le CPU") MORE's CPU, last */
static int co_page(void) { return KPQ(KP_CPU); }
#define KP_PART_LOUD (KP_BASE + 37u)     /* (17 Dec 2026, FLEXOR: "un procédé fiable pour avoir un volume similaire sur mes
                                          * kicks") MORE's LEVEL, last */
static int lu_page(void) { return KPQ(KP_LOUD); }
#define KP_PART_MEQ (KP_BASE + 38u)      /* (19 Dec 2026, FLEXOR: "le moteur de kick ultime", GABBERKIX's ideas: an EQ
                                          * between the drive and DISTO, a clip of the whole kick) DIST's MID EQ, GLUE */
#define KP_PART_GLUE (KP_BASE + 39u)
#if LB_KM2
#define KP_PART_MAKE (KP_BASE + 40u)     /* (22 Dec 2026) P's MAKE */
static int k2_dead(uint32_t p);          /* (kick2.c: a layer's effect its mode leaves nothing to do) */
#endif
static int me_page(void) { return KPQ(KP_MEQ); }
static int gl_page(void) { return KPQ(KP_GLUE); }
#define KP_PART_PS (KP_BASE + 29u)       /* (2 Dec 2026, FLEXOR: "let's go pour les 4"; "crée carrément un onglet EQ") EQ's EQ
                                          * LOW, MID, HIGH (the KICK EQ, a part a band as the PRE EQ's), DIST's MB DRIVE,
                                          * HARMONICS, DRIVE ENV (kpages KP_EQL ..) */
static int ps_page(void) { return ui.kpage >= KP_EQL && ui.kpage <= KP_DENV; }
static int po_page(void) { return ui.kpage >= KP_EQL && ui.kpage <= KP_EQH; }
static int ke_fq(void);                  /* (5 Dec 2026, FLEXOR: BEGINNER's SCULPT and EQ, their curves) */
static int wv_page(void);
static int kfq_page(void) { return me_page() || kpx_page() || po_page() || ke_fq() || wv_page() || co_page() || lu_page() || (ui.page == PG_KICK && KPQ(KP_TMORE)); }   /* (drawn in frequency; 9 Dec
                                          * 2026: WAVE, its curves, not the kick in time) */
static int kpx_part(uint32_t p) { return p >= KP_PART_PREQ && p < KP_PART_PREQ + 4u; }
static const char *const KP_MORE_NAME[11] = {"EQ BANDS", "EQ SHAPE", "FX 1", "FX 2", "DISTO", "DISTO +", "SCREAM",
                                            "SYNTH", "SYNTH +", "BASS", "KNOBS"};   /* (then K1 SET .. K4 SET: "K1 C SUB") */   /* (SYNTH, SYNTH +: ALGORITHM left from MIX) */
static uint32_t kick_part(void)
{
    if (ui.page == PG_KEQ)
        return KP_BASE + (ui.keq_part & 1u);
    if (ui.page == PG_KICK && KPQ(KP_PRESET))
        return KP_PART_PRESET;
    if (ui.page == PG_KICK && (KPQ(KP_TOK) || KPQ(KP_GATE)))
        return KPQ(KP_TOK) ? KP_PART_TOK : KP_PART_GATE;
    if (ui.page == PG_KICK && kpx_page())
        return KP_PART_PREQ + (uint32_t)(ui.kpage - KP_PREQ);
    if (ui.page == PG_KICK && wr_page())
        return KP_PART_WRK;
    if (ui.page == PG_KICK && wv_page())
        return KP_PART_WV;
    if (ui.page == PG_KICK && co_page())
        return KP_PART_CPU;
    if (ui.page == PG_KICK && lu_page())
        return KP_PART_LOUD;
    if (ui.page == PG_KICK && (me_page() || gl_page()))
        return me_page() ? KP_PART_MEQ : KP_PART_GLUE;
#if LB_KM2
    if (ui.page == PG_KICK && KPQ(KP_MAKE))
        return KP_PART_MAKE;
#endif
    if (ui.page == PG_KICK && ps_page())
        return KP_PART_PS + (uint32_t)(ui.kpage - KP_EQL);
    if (ui.page == PG_FX)
        return KP_BASE + 2u + (uint32_t)(ui.fx_focus - BRK_FX_SLOTS) % 2u;
    if (KPQ(KP_CMORPH))
        return KP_BASE + 15u;
    if (KPQ(KP_STYLE))
        return KP_BASE + 16u;
    if (klab_page())
        return KP_BASE + 17u + (uint32_t)(ui.kpage - KP_TAIL);
    if (kp_knobs())
        return KP_BASE + 10u + (KPQ(KP_KSET) ? 1u + (ui.kks & 3u) : 0u);
    if (ui.kpage >= KP_TERROR)
        return KP_BASE + 4u + (uint32_t)(ui.kpage - KP_TERROR);
    return KPQ(KP_MIX) ? 0u : KPQ(KP_MACRO) ? KP_BASE - 2u : KPQ(KP_OUT) ? KP_BASE - 1u
           : 1u + ui.klayer * 2u + (KPQ(KP_FX) ? 1u : 0u);
}
static void kick_part_name(uint32_t p, char *t)
{
#if LB_NOKICK                             /* (LOAF BREAKER BREAK: no kick menu) */
    (void)p; t[0] = 0; return;
#endif
    if (p == KP_PART_PRESET) {
        text_cat(t, "PRESET");
        return;
    }
    if (p == KP_PART_TOK || p == KP_PART_GATE) {
        text_cat(t, p == KP_PART_TOK ? "TOK" : "TAIL GATE");
        return;
    }
    if (kpx_part(p)) {
        text_cat(t, KPAGE_NAME[KP_PREQ + p - KP_PART_PREQ]);
        return;
    }
    if (p == KP_PART_WRK) {
        text_cat(t, "WRECK");
        return;
    }
    if (p == KP_PART_MEQ || p == KP_PART_GLUE) {   /* (19 Dec 2026) */
        text_cat(t, p == KP_PART_MEQ ? "MID EQ" : "GLUE");
        return;
    }
#if LB_KM2
    if (p == KP_PART_MAKE) {
        text_cat(t, "MAKE");
        return;
    }
#endif
    if (p == KP_PART_CPU) {
        text_cat(t, "CPU");
        return;
    }
    if (p == KP_PART_LOUD) {
        text_cat(t, "LEVEL");
        return;
    }
    if (p == KP_PART_WV) {
        text_cat(t, "WAVETABLE");
        return;
    }
    if (p >= KP_PART_PS && p < KP_PART_PS + 6u) {
        text_cat(t, KPAGE_NAME[KP_EQL + p - KP_PART_PS]);
        return;
    }
    if (p == KP_BASE + 15u) {
        text_cat(t, "CLEAN MORPH");
        return;
    }
    if (p == KP_BASE + 16u) {            /* (STYLE until 0.9.1: ASSIGN, FLEXOR) */
        text_cat(t, "ASSIGN");
        return;
    }
    if (p >= KP_BASE + 17u) {            /* (LOAF BREAKER: the LAB) */
        text_cat(t, KPAGE_NAME[KP_TAIL + (p - KP_BASE - 17u) % 4u]);
        return;
    }
    if (p >= KP_BASE + 11u) {            /* (K1 SET ..: the knob, its function) */
        char k[3] = {'K', (char)('1' + (p - KP_BASE - 11u) % 4u), 0};
        text_cat(t, k);
        text_cat(t, " ");
        text_cat(t, sk_short(selk_fn((p - KP_BASE - 11u) % 4u)));
        return;
    }
    if (p >= KP_BASE) {
        text_cat(t, KP_MORE_NAME[(p - KP_BASE) % 11u]);
        return;
    }
    if (p == 0u || p >= KP_BASE - 2u) {
        text_cat(t, KPAGE_NAME[p == 0u ? KP_MIX : p == KP_BASE - 2u ? KP_MACRO : KP_OUT]);
        return;
    }
    text_cat(t, KICK_LAYER_NAME[(p - 1u) / 2u]);
    if (!((p - 1u) & 1u))
        return;
    text_cat(t, " FX");
}
/* LOAF BREAKER (0.205): the KICK menu by the kick's anatomy, EDIT the next section, ALGORITHM the next part in it (a row
 * of them at the picture's foot, the one open lit). ATTACK: PRESET (0.253), CLICK, PUNCH, STACK. BODY: MIX, SUB, GRIT, SYNTH, SYNTH +,
 * MACRO, OUT. TAIL: TAIL, TAIL +, BASS, CLEAN MORPH. DIST (DIRT until 0.9.81): DISTO, DISTO +, SCREAM, the layers' effects. TONE: EQ
 * BANDS, EQ SHAPE, FX 1, FX 2. KNOBS: KNOBS, K1-K4 SET, STYLE, TOOLS. The menu opens on BODY (app_ui_init) */
#define KSECTS 9u                        /* (29 Nov 2026, FLEXOR: "un onglet uniquement préset ... si pas de place dans
                                          * les onglets de kick, mettre juste un p": P first, its PRESET alone, ATTACK
                                          * from CLICK) */
static const char *const KSECT_NAME[KSECTS] = {"P", "ATTACK", "BODY", "TAIL", "DIST", "EQ", "FX1", "FX2", "MORE"};   /* (DIST: DIRT until
                                          * 0.9.81, FLEXOR) */   /* (0.9.29,
                                          * FLEXOR: FX1 and FX2 sections of their own, ALGORITHM there their parts; the
                                          * EQ in MORE, KNOBS until then) */   /* (FX: TONE until
                                          * 0.9.1, FLEXOR) */
static const uint8_t KSECT_N[KSECTS] = {LB_KM2 ? 2u : 1u, 6u, 9u, 5u, 9u, 7u, 1u, 1u, 9u};
#define KS_EQ 5u                         /* (2 Dec 2026, FLEXOR: "un onglet EQ ... avec le pre eq et l'eq basique, en les séparant
                                          * bien": PRE L M H, then EQ L M H after a gap, KS_EQ_SPLIT their first) */
#define KS_EQ_SPLIT 3u
#define KS_EQ_SPLIT2 4u                  /* (20 Dec 2026, FLEXOR: "que les 3 EQ soient dans l'ordre du premier au dernier à
                                          * avoir effet": PRE L M H (before the drive), MID EQ (after it, before DISTO),
                                          * then the KICK EQ (after it all), a rule between each) */
static const uint8_t KSECT[KSECTS][11] = {{32u, LB_KM2 ? 51u : 0u}, {7u, 8u, 3u, 4u, 30u, 33u},   /* (0.9.87, FLEXOR: "SFX, PFX, GFX et CFX après
                                          * leur paramètre ... afin de libérer de la place dans DIST": each layer's
                                          * effect right after it, CLICK CFX PUNCH PFX here, SUB SFX GRIT GFX in BODY) */   /* (ATTACK: PRESET first, 0.253; TOK last, 0.9.45:
                                          * the parts before where they were) */
                                         {0u, 1u, 2u, 5u, 6u, 18u, 19u, 9u, 10u}, {28u, 29u, 20u, 26u, 34u},   /* (TAIL: its GATE
                                          * last, 0.9.45) */
                                        {15u, 46u, 16u, 17u, 44u, 37u, 45u, 39u, 50u}, {35u, 36u, 38u, 49u, 40u, 41u, 42u},
                                        {13u}, {14u},   /* (2 Dec 2026, FLEXOR: DIST DISTO D+ SCREAM, HARMONICS, XSUB,
                                          * DRIVE ENV, WRECK (MB DRIVE out on 9 Dec 2026, FLEXOR); EQ: PRE L M H, then the KICK EQ's EQ L M H, a gap
                                          * between; EQ B and EQ S out of MORE) */   /* (DIRT: PRE EQ,
                                          * PRE EQ +, SUB SPLIT last, 0.9.82; 0.9.87, FLEXOR: PRL PRM PRH, then XSUB) */
                                        {21u, 27u, 22u, 23u, 24u, 25u, 31u, 47u, 48u}};   /* (10 Dec 2026: CPU; 17 Dec 2026: LEVEL last) */   /* (KNOBS: KP_BASE + 10 ..; 26 CLEAN MORPH;
                                          * 0.9.29, FLEXOR: ASSIGN right after KNOBS) */
static void ksect_find(uint32_t p)       /* the part's section and place in it, kept */
{
    uint32_t s, j;
    for (s = 0; s < KSECTS; s++)
        for (j = 0; j < KSECT_N[s]; j++)
            if (KSECT[s][j] == p) {
                ui.ksect = (uint8_t)s;
                ui.kpos[s] = (uint8_t)j;
                return;
            }
}
static void kick_part_set(uint32_t p);
/* LOAF BREAKER TEST: GLO MORE's MODE BEGINNER: ALGORITHM passes over the advanced parts (each as it is, EXPERT shows
 * it again): SOUND MIX, SUB, OUT; SYNTH SYNTH; DIRT DISTO; TONE EQ BANDS, FX 1; KNOBS KNOBS, STYLE (10 Nov 2026:
 * MACRO and BASS for EXPERT too) */
#define KP_ADV ((1u << 2) | (1u << 4) | (1u << 5) | (1u << 6) | (1u << 8) | (1u << 9) | \
                (1u << 12) | (1u << 14) | (1u << 16) | (1u << 17) | (1u << 19) | (1u << 20) | (1u << 22) | (1u << 23) | \
                (1u << 24) | (1u << 25) | (1u << 26) | (1u << 29) | (1u << 31))   /* (LAB: TAIL +, TOOLS) */
#if LB_KM2                               /* (22 Dec 2026: PUNCH's and CLICK's effects, passed over while a mode is on) */
static int kp_hidden(uint32_t p) { return k2_dead(p); }
#else
static int kp_hidden(uint32_t p) { return NOVICE && p < 32u && (KP_ADV >> p & 1u); }
#endif
/* LOAF BREAKER (FLEXOR, 11 Nov 2026): BEGINNER's KICK, on OUT's part: 0.223 one page; 0.228 two; 0.229 three, FLEXOR's
 * eight picked on a checklist and MIX: KICK K1 PRESET (the built-in kicks), K2 DISTO, K3 SUB DRIVE (the SUB layer's DRIVE
 * effect, its GAIN: OFF at the left), K4 DRIVE (the kick's INTENSITY); SHAPE K1 P DROP (SYNTH's DROP), K2 DROP TIME
 * (SYNTH's TIME), K3 TAIL (the SUB's decay), K4 TAIL MODE (the LAB's: CLASSIC, CLEAN); MIX the four layers' levels, SUB,
 * PUNCH, GRIT, CLICK. EDIT again and ALGORITHM go round them (EXPERT: the menu) */
#define KP_PART_OUT 10u                  /* (OUT's part, BODY's last) */
static int kick_easy(void) { return NOVICE && ui.page == PG_KICK && ui.kpage == KP_OUT; }
enum { KE_PRESET, KE_DISTO, KE_SUBDRV, KE_DRIVE, KE_DROP, KE_DTIME, KE_TAIL, KE_TMODE, KE_LSUB, KE_LPUNCH, KE_LGRIT,
       KE_LCLICK, KE_PREL, KE_PREM, KE_PREH, KE_XSUB, KE_EQL, KE_EQM, KE_EQH, KE_EQLV, KE_SCREAM, KE_DPDRV, KE_DPTYPE,
       KE_WRECK, KE_TUNE, KE_PUNCH, KE_RUMBLE, KE_REVB, KE_N };   /* (KE_SCREAM ..: 5 Dec 2026, FLEXOR: "plus d'options
                                          * pour le kick dans le mode débutant ... (drive, etc)": DIST and TONE, the
                                          * EXPERT knob functions' own first settings, KE_SK) */   /* (KE_EQL ..: the
                                          * KICK EQ after the disto, FLEXOR the same day: "mettre quand même sur le kick les
                                          * EQ") */   /* (KE_LSUB .. KE_LCLICK: the layers' levels, in KL_*
                                          * order; 5 Dec 2026, FLEXOR: "ok pour rajouter plus d'options game changer au
                                          * kick": SCULPT, the PRE EQ's three gains and the SUB SPLIT's X FREQ) */
#if LB_KM2
enum { K2__, K2_MSUB, K2_MPUNCH, K2_MHIT, K2_BASE, K2_DIRT, K2_DARK, K2_DICE, K2_COL, K2_P0, K2_P1, K2_P2, K2_P3, K2_H0,
       K2_H1, K2_H2, K2_H3, K2_SC0, K2_SC1, K2_SC2, K2_LAST, K2_ROLL, K2_AIR, K2_END, K2_N };
/* (23 Dec 2026, MOTEUR 2 for everyone) BEGINNER's KICK, six pages, each one thing: KICK, a whole kick: K1 the built-in
 * ones, K2 its BASE, K3 its DIRT (MAKE: any base through any dirt, as loud), K4 DICE; SOUND, how it is made: K1 SUB, K2
 * PUNCH, K3 HIT, K4 DARK / RAW; SHAPE, as before; DIST, its dirt a knob each: DRIVE, DISTO, SCREAM, WRECK; EQ, MIX, as
 * before (PUNCH and HIT the mode's own level while one is on). Out, in EXPERT: SUB DRIVE, D+ DRIVE, D+ TYPE, TUNE, PUNCH's
 * function, RUMBLE, REV BASS, the PRE EQ, XSUB: the BASEs and the DIRTs have them in them */
#define KE_PAGES 6u
enum { KEP_KICK, KEP_SOUND, KEP_SHAPE, KEP_DIST, KEP_EQ, KEP_MIX, KEP_TONE = 98, KEP_SCULPT };
#define KE2(id) (0x80u | (id))           /* (a knob of MOTEUR 2's, by its id) */
static const uint8_t KEASY[KE_PAGES][4] = {{KE_PRESET, KE2(K2_BASE), KE2(K2_DIRT), KE2(K2_DICE)},
                                           {KE2(K2_MSUB), KE2(K2_MPUNCH), KE2(K2_MHIT), KE2(K2_DARK)},
                                           {KE_DROP, KE_DTIME, KE_TAIL, KE_TMODE},
                                           {KE_DRIVE, KE_DISTO, KE_SCREAM, KE_WRECK},
                                           {KE_EQL, KE_EQM, KE_EQH, KE_EQLV},
                                           {KE_LSUB, KE_LPUNCH, KE_LGRIT, KE_LCLICK}};
#else
#define KE_PAGES 7u
enum { KEP_KICK, KEP_DIST, KEP_SHAPE, KEP_TONE, KEP_SCULPT, KEP_EQ, KEP_MIX };
static const uint8_t KEASY[KE_PAGES][4] = {{KE_PRESET, KE_DISTO, KE_SUBDRV, KE_DRIVE},
                                           {KE_SCREAM, KE_DPDRV, KE_DPTYPE, KE_WRECK},
                                           {KE_DROP, KE_DTIME, KE_TAIL, KE_TMODE},
                                           {KE_TUNE, KE_PUNCH, KE_RUMBLE, KE_REVB},
                                           {KE_PREL, KE_PREM, KE_PREH, KE_XSUB}, {KE_EQL, KE_EQM, KE_EQH, KE_EQLV},
                                           {KE_LSUB, KE_LPUNCH, KE_LGRIT, KE_LCLICK}};
#endif
static const uint8_t KE_SK[8][2] = {{1u, 0u}, {4u, 0u}, {4u, 1u}, {0xFFu, 0u}, {9u, 0u}, {17u, 0u}, {16u, 0u},
                                    {11u, 0u}};   /* (KE_SCREAM ..: the knob function and its knob: SCREAM's AMOUNT,
                                          * DISTO +'s DRIVE and TYPE, WRECK (0xFF: its type, wr_*), TUNE, PUNCH, RUMBLE,
                                          * REV BASS) */
static int ke_sk(uint32_t e) { return e >= KE_SCREAM && e < KE_N; }
static const char *const KE_NAME[KE_N] = {"PRESET", "DISTO", "SUB DRIVE", "DRIVE", "P DROP", "DROP TIME", "TAIL",
                                          "TAIL MODE", "SUB", "PUNCH", "GRIT", LB_KM2 ? "HIT" : "CLICK", "PRE LOW", "PRE MID", "PRE HIGH",
                                          "XSUB", "EQ LOW", "EQ MID", "EQ HIGH", "EQ LEVEL", "SCREAM", "D+ DRIVE",
                                          "D+ TYPE", "WRECK", "TUNE", "PUNCH", "RUMBLE", "REV BASS"};
#if LB_KM2
static const char *const KE_PAGE[KE_PAGES] = {"KICK", "SOUND", "SHAPE", "DIST", "EQ", "MIX"};
#else
static const char *const KE_PAGE[KE_PAGES] = {"KICK", "DIST", "SHAPE", "TONE", "SCULPT", "EQ", "MIX"};
#endif
static uint8_t keasy_pg;                 /* (the page, KEP_*) */
static int ke_px(uint32_t e) { return e >= KE_PREL && e <= KE_EQLV; }
static int ke_fq(void) { return kick_easy() && (keasy_pg == KEP_SCULPT || keasy_pg == KEP_EQ); }   /* (SCULPT the PRE EQ's curve, EQ
                                          * the KICK EQ's: "met le graphique des eq pour la page eq et pour le pre eq") */   /* (SCULPT's and EQ's: an EXPERT page's knob) */
static uint8_t ke_kpage(uint32_t e);
static int ke_ki(uint32_t e) { return e == KE_EQLV ? 3 : 0; }   /* (the knob on it: the gains K1, the EQ's LEVEL K4) */
static uint32_t ke(int i) { return KEASY[keasy_pg % KE_PAGES][i & 3]; }
static void kick_open(void)              /* the KICK menu, at its section's part */
{
#if LB_NOKICK                             /* (LOAF BREAKER BREAK v2, 19 Dec 2026, FLEXOR: no kick, "remettre les drums ...
                                          * dans Edit, le moteur qui va avec": wherever the kick's page would open, the
                                          * drum's, the SNARE first) */
    ui.einst = (uint8_t)(ui.einst == DR_SNARE || ui.einst == DR_HAT ? ui.einst : DR_SNARE);   /* (after the CLAP, the
                                          * SNARE: EDIT round SN HH CP) */
    ui.pvoice = (uint8_t)(ui.einst - 1u);
    ui.pbig = 1u;
    ui.kclassic = 0u;
    ui.page = PG_PERC;
    ui.redraw |= RG_FOOT | RG_BLOCKS;
    return;
#endif
    uint32_t s = ui.ksect % KSECTS;
    if (NOVICE) {                    /* (BEGINNER: its two pages, OUT's part; from another page, the first) */
        if (ui.page != PG_KICK)
            keasy_pg = 0u;
        kick_part_set(KP_PART_OUT);
        return;
    }
    if (kp_hidden(KSECT[s][ui.kpos[s] % KSECT_N[s]]))
#if LB_KM2
        ui.kpos[s]--;                    /* (22 Dec 2026: PUNCH's or HIT's effect, a mode on since: its layer, just before) */
#else
        ui.kpos[s] = 0u;                 /* (BEGINNER: an advanced part left open: the section's first) */
#endif
    kick_part_set(KSECT[s][ui.kpos[s] % KSECT_N[s]]);
}
static void kick_sect_next(void)         /* EDIT on the KICK menu */
{
    if (NOVICE) {                    /* (BEGINNER: KICK, SHAPE, MIX) */
        keasy_pg = (uint8_t)((keasy_pg + 1u) % KE_PAGES);
        kick_part_set(KP_PART_OUT);
        app_say("KICK", KE_PAGE[keasy_pg % KE_PAGES]);
        return;
    }
    ui.ksect = (uint8_t)((ui.ksect + 1u) % KSECTS);
    kick_open();
}
static void kick_sect_turn(int32_t d)    /* LOAF BREAKER (0.264, FLEXOR): SELECT on the KICK menu, the tabs at the top:
                                          * its sections, either way (EDIT still the next one) */
{
#if LB_NOKICK                             /* (LOAF BREAKER BREAK: no kick menu) */
    (void)d; return;
#endif
    ui.ksect = (uint8_t)((ui.ksect + (d > 0 ? 1u : KSECTS - 1u)) % KSECTS);
    kick_open();
}
static void kick_sect_step(int32_t d)    /* ALGORITHM on it: the tabs at the bottom, its parts */
{
#if LB_NOKICK                             /* (LOAF BREAKER BREAK: no kick menu) */
    (void)d; return;
#endif
    uint32_t s = ui.ksect % KSECTS, n = KSECT_N[s], k;
    if (NOVICE) {                    /* (BEGINNER: KICK, SHAPE, MIX, either way; 0.264) */
        keasy_pg = (uint8_t)((keasy_pg + (d > 0 ? 1u : KE_PAGES - 1u)) % KE_PAGES);
        kick_part_set(KP_PART_OUT);
        app_say("KICK", KE_PAGE[keasy_pg % KE_PAGES]);
        return;
    }
    for (k = 0; k < n; k++) {            /* (BEGINNER: the advanced parts passed over) */
        ui.kpos[s] = (uint8_t)((ui.kpos[s] + (d > 0 ? 1u : n - 1u)) % n);
        if (!kp_hidden(KSECT[s][ui.kpos[s]]))
            break;
    }
    kick_open();
}
static void kick_part_set(uint32_t p)
{
#if LB_NOKICK                             /* (LOAF BREAKER BREAK: no kick menu) */
    (void)p; return;
#endif
    ksect_find(p);
    ui.page = PG_KICK;
    if (p == KP_PART_PRESET)             /* (LOAF BREAKER, 0.253: ATTACK's PRESET, the built-in kicks on K1) */
        ui.kpage = KP_PRESET;
    else if (p == KP_PART_TOK || p == KP_PART_GATE)   /* (0.9.45: ATTACK's TOK, TAIL's GATE) */
        ui.kpage = p == KP_PART_TOK ? KP_TOK : KP_GATE;
    else if (kpx_part(p))                /* (0.9.82: DIRT's PRE EQ, PRE EQ +, SUB SPLIT) */
        ui.kpage = (uint8_t)(KP_PREQ + p - KP_PART_PREQ);
    else if (p == KP_PART_WRK)           /* (2 Dec 2026: WRECK) */
        ui.kpage = KP_WRECK;
    else if (p == KP_PART_WV)            /* (9 Dec 2026: WAVE) */
        ui.kpage = KP_WAVE;
    else if (p == KP_PART_CPU)           /* (10 Dec 2026: CPU) */
        ui.kpage = KP_CPU;
    else if (p == KP_PART_LOUD)          /* (17 Dec 2026: LEVEL) */
        ui.kpage = KP_LOUD;
    else if (p == KP_PART_MEQ || p == KP_PART_GLUE)   /* (19 Dec 2026: MID EQ, GLUE) */
        ui.kpage = p == KP_PART_MEQ ? KP_MEQ : KP_GLUE;
#if LB_KM2
    else if (p == KP_PART_MAKE)          /* (22 Dec 2026) */
        ui.kpage = KP_MAKE;
#endif
    else if (p >= KP_PART_PS && p < KP_PART_PS + 6u)   /* (POST L M H, MB DRIVE, HARMONICS, DRIVE ENV) */
        ui.kpage = (uint8_t)(KP_EQL + p - KP_PART_PS);
    else if (p >= KP_BASE) {                  /* (TEST) the KICK EQ, the kick's FX slots, its TERRORs */
        uint32_t q = (p - KP_BASE) % 21u;
        if (q >= 17u)                    /* (LOAF BREAKER: the LAB) */
            ui.kpage = (uint8_t)(KP_TAIL + q - 17u);
        else if (q < 2u) {
            ui.page = PG_KEQ;
            ui.keq_part = (uint8_t)q;
        } else if (q < 4u) {
            if (ui.fx_focus < BRK_FX_SLOTS)
                ui.fx_main = ui.fx_focus;
            ui.fx_focus = (uint8_t)(BRK_FX_SLOTS + q - 2u);
            ui.fx_page = 0u;
            ui.page = PG_FX;
        } else if (q == 15u)
            ui.kpage = KP_CMORPH;
        else if (q == 16u)
            ui.kpage = KP_STYLE;
        else if (q >= 10u) {             /* (KNOBS, K1 SET .. K4 SET) */
            ui.kpage = q == 10u ? KP_KNOBS : KP_KSET;
            ui.kks = (uint8_t)((q - 11u) & 3u);
        } else
            ui.kpage = (uint8_t)(KP_TERROR + q - 4u);
    } else if (p == 0u)
        ui.kpage = KP_MIX;
    else if (p == KP_BASE - 2u)
        ui.kpage = KP_MACRO;
    else if (p == KP_BASE - 1u)
        ui.kpage = KP_OUT;
    else {
        ui.kpage = (p - 1u) & 1u ? KP_FX : KP_LAYER;
        ui.klayer = (uint8_t)((p - 1u) / 2u);
    }
    page_say();
}
/* where the KICK's screen is, for ui/page.c, and to go there: its tab of the seven (R_KP + s) and the part in it. The seven tabs' own
 * bytes, ui.ksect and ui.kpos[], once KP_DOOR is filled; until then today's nine sections stand for them, FX1 and FX2 the parts of FX,
 * MORE the fourth of PRESET, a section's parts past its tab's own its last */
static uint32_t kp_where(uint32_t *q)
{
    uint32_t s = ui.ksect;
    if (IS_KFX() && !pg_door(R_KP)->name)
        s = 6u + ui.fx_focus - BRK_FX_SLOTS;
    *q = ui.kpos[s % KSECTS];
    if (!pg_door(R_KP)->name && s >= 6u) {
        *q = s == 8u ? 3u : s - 6u;
        s = s == 8u ? 0u : 6u;
    }
    if (*q >= ROW[R_KP + s].n)
        *q = ROW[R_KP + s].n - 1u;
    return s;
}
static void kp_go(uint32_t s, uint32_t q)
{
    if (pg_door(R_KP)->name) {
        ui.page = PG_KICK;
        ui.ksect = (uint8_t)s;
        ui.kpos[s] = (uint8_t)q;
        return;
    }
    if (s == 6u || (!s && q == 3u)) {
        s = s ? s + q : 8u;
        q = 0u;
    }
    kick_part_set(KSECT[s][q < KSECT_N[s] ? q : 0u]);
}
#if LB_HQ
#define CO_K4 "HQ"                       /* (20 Dec 2026: the CPU page's K4, the CUSTOMs' HQ) */
#else
#define CO_K4 ""
#endif
static const char *const KN_KICK[KPAGES][4] = {{"SUB", "PUNCH", "GRIT", LB_KM2 ? "HIT" : "CLICK"},
                                               {"LEVEL", "PITCH", "DECAY", "TONE"},
                                               {"EFFECT", "", "", "WET"},
                                               {"SUB", "PUNCH", "GRIT", "INTENSITY"},
                                               {"VOLUME", "DISTO", "SCREAM", ""},   /* (LOAF BREAKER: OUT's K2, K3; DISTO, SCREAM: TERROR, TERROR 2 renamed) */
                                               {"AMOUNT", "SUB", "FIZZ", "SUSTAIN"},
                                               {"DRIVE", "TYPE", "SCREECH", "TAIL"},
#if LB_KM2                                /* (22 Dec 2026: how SCREAM lives with the hit, the tail, the sub) */
                                               {"AMOUNT", "HIT", "FADE", "TAME"},
#else
                                               {"AMOUNT", "SUB", "SCREAM", "PUSH"},
#endif
                                               {"DROP", "TIME", "SHAPE", "HOLD"},
                                               {"RUMBLE", "LENGTH", "ASYM", "TUNE"},
                                               {"GLIDE", "REV BASS", "START", "CURVE"},
                                               {"", "", "", ""}, {"", "", "", ""},
                                               {"CLEAN SUB", "MORPH", "TO KICK", ""}, {"K1", "K2", "K3", "K4"},
                                               {"MODE", "NOTE", "CURVE", "END"}, {"FILTER", "F TIME", "DRIVE", ""},
                                               {"ATTACK", "CROSS", "FADE", "SOLO"}, {"MUTATE", "A/B", "EDIT VIEW", "DRUM ZOOM"},
                                               {"PRESET", "", "", ""},
                                               {"LEVEL", "TYPE", "PITCH", "LENGTH"}, {"DIVISION", "LENGTH", "FADE IN", ""},
                                               {"LOW DB", "LOW FREQ", "LOW Q", "RESET"}, {"MID DB", "MID FREQ", "MID Q", "RESET"},
                                               {"X FREQ", "SUB LEVEL", "SUB DIRT", "SUB DECAY"},
                                               {"HIGH DB", "HIGH FREQ", "HIGH Q", "RESET"},
                                               {"TYPE", "AMOUNT", "TONE", "MIX"},
                                               {"LOW DB", "LOW FREQ", "LOW Q", "LEVEL"}, {"MID DB", "MID FREQ", "MID Q", "LEVEL"},
                                               {"HIGH DB", "HIGH FREQ", "HIGH Q", "LEVEL"}, {"LOW", "MID", "HIGH", "SPLIT"},
                                               {"2ND", "3RD", "4TH", "5TH"}, {"MODE", "DEPTH", "TIME", "TARGET"},
                                              {"POSITION", "DRIVE", "SCAN", "TABLE"}, {"STAGE", "ON / OFF", "GO TO", CO_K4}, {"TARGET", "MATCH", "MATCH ALL", "TRIM"},
                                              {"BAND", "GAIN", "FREQ", "Q"}, {"CLIP", "PUSH", "OUT", ""}
#if LB_KM2
                                              , {"BASE", "DIRT", "DARK RAW", "DICE"}
#endif
                                              };   /* (10 Dec 2026: CPU, its K4 empty) */   /* (2 Dec 2026: WRECK) */   /* (0.9.82: PRE
                                          * EQ LOW and MID each beside its frequency, PRE EQ + HIGH's and the MID's Q, 0.9.83,
                                          * FLEXOR;
                                          * SUB SPLIT) */   /* (KNOBS,
                                          * K SET: kick_knob_name; TOK, TAIL GATE: 0.9.45) */
/* LOAF BREAKER (0.9.45, FLEXOR's Kick Lab 2, chosen by ear): ATTACK's TOK, a short pitched attack (K1 LEVEL, K2 TYPE
 * SQUARE NOISE SINE, K3 PITCH 400 .. 4000 Hz, K4 LENGTH 2 .. 30 ms), and TAIL's GATE, the kick chopped in time from its
 * second 16th (K1 DIVISION 1/8 .. 1/32, K2 LENGTH: the part that sounds, K3 FADE IN); each kick its own (kx2) */
static const char *const TOK_TYPE[KICK_TOK_TYPES] = {"SQUARE", "NOISE", "SINE"};
static const char *const GATE_DIV[KICK_GATES] = {"OFF", "1/8", "1/12", "1/16", "1/24", "1/32"};
static int kx2_page(void) { return KPQ(KP_TOK) || KPQ(KP_GATE); }
static void kx2_value(int i, char *t)
{
    const kick_x2_t *x = kx2_at(set.kslot);
    t[0] = 0;
    if (KPQ(KP_TOK)) {
        if (i == 0) {
            if (!x->tok)
                text_cat(t, "OFF");
            else {
                int_text(x->tok, t);
                text_cat(t, "%");
            }
        } else if (i == 1)
            text_cat(t, TOK_TYPE[x->tok_type % KICK_TOK_TYPES]);
        else if (i == 2)
            hz_text(400.0f * brk_exp2f_c((float)x->tok_pitch * 0.0332193f), t);
        else {
            int_text((int32_t)(2.0f + 0.28f * (float)x->tok_len + 0.5f), t);
            text_cat(t, " MS");
        }
        return;
    }
    if (i == 0)
        text_cat(t, GATE_DIV[x->gate % KICK_GATES]);
    else if (i == 1) {
        int_text((int32_t)(10.0f + 0.8f * (float)x->gate_len + 0.5f), t);
        text_cat(t, "%");
    } else if (i == 2) {
        if (!x->gate_fade)
            text_cat(t, "OFF");
        else {
            int_text((int32_t)(20.0f + 9.8f * (float)x->gate_fade + 0.5f), t);
            text_cat(t, " MS");
        }
    }
}
static float kx2_norm(int i)
{
    const kick_x2_t *x = kx2_at(set.kslot);
    if (KPQ(KP_TOK))
        return i == 0 ? (float)x->tok * 0.01f : i == 1 ? (float)(x->tok_type % KICK_TOK_TYPES) * 0.5f
               : i == 2 ? (float)x->tok_pitch * 0.01f : (float)x->tok_len * 0.01f;
    return i == 0 ? (float)(x->gate % KICK_GATES) * 0.2f : i == 1 ? (float)x->gate_len * 0.01f
           : i == 2 ? (float)x->gate_fade * 0.01f : 0.0f;
}
static void kx2_turn(int i, int32_t d)
{
    kick_x2_t *x = kx2_at(set.kslot);
    int dir = d > 0 ? 1 : -1;
    char t[16];
    if (KPQ(KP_TOK)) {
        if (i == 0) {
            if (!x->tok && dir > 0 && !x->tok_pitch && !x->tok_len) {
                x->tok_pitch = 55u;      /* (turned on the first time: HARD 909's, ~1.4 kHz, ~15 ms) */
                x->tok_len = 45u;
            }
            x->tok = (uint8_t)clamp((int32_t)x->tok + d * 2, 0, 100);
        } else if (i == 1)
            x->tok_type = (uint8_t)clamp((int32_t)(x->tok_type % KICK_TOK_TYPES) + dir, 0, (int32_t)KICK_TOK_TYPES - 1);
        else if (i == 2)
            x->tok_pitch = (uint8_t)clamp((int32_t)x->tok_pitch + d * 2, 0, 100);
        else
            x->tok_len = (uint8_t)clamp((int32_t)x->tok_len + d * 2, 0, 100);
    } else {
        if (i == 0) {
            if (!x->gate && dir > 0 && !x->gate_len)
                x->gate_len = 55u;       /* (turned on the first time: about half of each chop sounding) */
            x->gate = (uint8_t)clamp((int32_t)(x->gate % KICK_GATES) + dir, 0, (int32_t)KICK_GATES - 1);
        } else if (i == 1)
            x->gate_len = (uint8_t)clamp((int32_t)x->gate_len + d * 2, 0, 100);
        else if (i == 2)
            x->gate_fade = (uint8_t)clamp((int32_t)x->gate_fade + d * 2, 0, 100);
        else
            return;
    }
    kx2_value(i, t);
    app_say(KN_KICK[ui.kpage % KPAGES][i], t);
    changed_kick();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
/* LOAF BREAKER (0.9.82, FLEXOR: "l'eq avant la disto (fonction très importante pour la variété des kicks) et le sub
 * séparé"): DIST's PRE EQ (K1 LOW, K2 LO FREQ, K3 MID, K4 MID FREQ), PRE EQ + (K1 HIGH, K2 HI FREQ, K3 MID Q; 0.9.83), three
 * bells on the layers before the drive and the DISTOs; SUB SPLIT (K1 X FREQ: OFF, 40 .. 300 Hz; K2 SUB LEVEL, K3 SUB
 * DIRT, K4 SUB DECAY), the lows around the dirt. Each kick its own (kx2.px, kick.h kick_px_t) */
static const float KPX_F0[3] = {80.0f, 600.0f, 3000.0f};
static const int8_t KPX_FLO[3] = {-24, -59, -87}, KPX_FHI[3] = {86, 51, 24};   /* (0.9.92, FLEXOR: "placer les 3 points
                                          * des EQ absolument où je veux": each band 20 Hz .. 12 kHz, the picture's span) */
static uint8_t kpx_rn;                   /* (0.9.92) K4 RESET: its detents so far (five right within 2 s, as MOTION's CLEAR) */
static uint32_t kpx_rt;
static float kpx_hz(const kick_px_t *x, uint32_t b) { return KPX_F0[b] * brk_exp2f_c((float)x->eq_f[b] * (1.0f / 12.0f)); }
/* (0.9.87, FLEXOR: "PRL PRM PRH comme onglets avec chacun ... DB, FREQ, et Q ... faire des pics comme je veux"; 0.9.83's
 * PRE EQ / PRE EQ + before) each band its own part: K1 its gain, K2 its frequency, K3 its Q, K4 nothing. The knob's
 * setting: KPX_G, KPX_F, KPX_Q, the band in bits 0-1; KPX_NONE nothing */
enum { KPX_G = 0x00, KPX_F = 0x10, KPX_Q = 0x20, KPX_NONE = 0x30 };
static uint32_t kpx_knob(int i)
{
    return (i & 3) == 3 ? KPX_NONE : (uint32_t)(i & 3) << 4 | (KPQ(KP_PREQ3) ? 2u : KPQ(KP_PREQ2) ? 1u : 0u);
}
static int8_t *kpx_q(kick_px_t *x, uint32_t b) { return b == 1u ? &x->eq_q : &x->eq_qe[b >> 1]; }
static float kpx_qv(const kick_px_t *x, uint32_t b)   /* (the band's Q: the MID's 1 at 0, LOW's and HIGH's 0.8) */
{
    return (b == 1u ? 1.0f : 0.8f) * brk_exp2f_c((float)*kpx_q((kick_px_t *)x, b) * 0.25f);
}
static uint8_t ke_kpage(uint32_t e)
{
    return (uint8_t)(e == KE_PREL ? KP_PREQ : e == KE_PREM ? KP_PREQ2 : e == KE_PREH ? KP_PREQ3 : e == KE_XSUB ? KP_XSUB :
                     e == KE_EQM ? KP_EQM : e == KE_EQH ? KP_EQH : KP_EQL);
}
__attribute__((noinline)) static void kpx_value(int i, char *t)
{
    const kick_px_t *x = kpx_at(set.kslot);
    t[0] = 0;
    if (KPN(KP_XSUB)) {
        uint32_t m = kpx_knob(i), b = m & 3u;
        if ((m & 0x30u) == KPX_G) {
            if (!x->eq_g[b])
                text_cat(t, "0 DB");
            else {
                if (x->eq_g[b] > 0)
                    text_cat(t, "+");
                int_text(x->eq_g[b], t + (x->eq_g[b] > 0));
                text_cat(t, " DB");
            }
        } else if ((m & 0x30u) == KPX_F)
            hz_text(kpx_hz(x, b), t);
        else if ((m & 0x30u) == KPX_Q)
            hundredths_text(kpx_qv(x, b), t);
        else if (kpx_rn && plat_ms() - kpx_rt < 2000u) {   /* (0.9.92) K4 RESET: how many more */
            int_text(5 - kpx_rn, t);
            text_cat(t, " MORE >");
        } else
            text_cat(t, "TURN 5X >");
        return;
    }
    if (i == 0) {
        if (!x->xo || x->xoff & 1u)      /* (0.9.86: XSB switched it off, its X FREQ kept) */
            text_cat(t, "OFF");
        else
            hz_text(40.0f + 5.0f * (float)(x->xo - 1u), t);
    } else if (i == 1) {
        int_text(100 + 2 * (int32_t)x->sg, t);
        text_cat(t, "%");
    } else if (i == 2) {
        if (!x->sdrv)
            text_cat(t, "CLEAN");
        else {
            int_text(x->sdrv, t);
            text_cat(t, "%");
        }
    } else {
        if (!x->sdec)
            text_cat(t, "OPEN");
        else {
            int_text((int32_t)(30.0f * brk_exp2f_c((float)x->sdec * 0.0606f) + 0.5f), t);
            text_cat(t, " MS");
        }
    }
}
static float kpx_norm(int i)
{
    const kick_px_t *x = kpx_at(set.kslot);
    if (KPN(KP_XSUB)) {
        uint32_t m = kpx_knob(i), b = m & 3u;
        return (m & 0x30u) == KPX_G ? (float)(x->eq_g[b] + KICK_PX_DB) * (1.0f / (2.0f * KICK_PX_DB))
               : (m & 0x30u) == KPX_F ? (float)(x->eq_f[b] - KPX_FLO[b]) / (float)(KPX_FHI[b] - KPX_FLO[b])
               : (m & 0x30u) == KPX_Q ? (float)(*kpx_q((kick_px_t *)x, b) + 8) * 0.05f : 0.0f;
    }
    return i == 0 ? (float)x->xo / (float)KICK_XO_N : i == 1 ? (float)(x->sg + 50) * 0.01f
           : i == 2 ? (float)x->sdrv * 0.01f : (float)x->sdec * 0.01f;
}
/* X FREQ a detent (0.9.95, FLEXOR: "une sécurité ... descendre sur 40hz rapidement sans couper"): turned down it
 * stops at 40 Hz; OFF only by a detent XO_GUARD_MS after the one before (a pause at 40, then one more): a quick turn
 * down never cuts the split. The page's X FREQ and the knob function XSUB FREQ alike. */
#define XO_GUARD_MS 300u
static uint32_t xo_last;
static uint8_t xo_turn(uint8_t xo, int32_t d)
{
    uint32_t now = plat_ms(), held = now - xo_last >= XO_GUARD_MS;
    int32_t n = (int32_t)xo + d;
    xo_last = now;
    if (d < 0 && xo >= 1u && n < 1)
        n = xo == 1u && held ? 0 : 1;    /* (at 40: OFF after a pause alone; from above: 40) */
    return (uint8_t)clamp(n, 0, (int32_t)KICK_XO_N);
}
static void kpx_turn(int i, int32_t d);
static void kpx_off_t(uint32_t c, uint8_t i, int32_t d) { (void)c; kpx_turn(i, d); }
static void kpx_off_v(uint32_t c, uint8_t i, char *t) { (void)c; kpx_value(i, t); }
__attribute__((noinline)) static void kpx_turn(int i, int32_t d)   /* (its noinline before 14d51b7 put X FREQ's
                                          * guard between them: on xo_last, ignored, a warning each device build) */
{
    kick_px_t *x = kpx_at(set.kslot);
    int dir = d > 0 ? 1 : -1;
    if (KPQ(KP_XSUB) && off_turn(200u, 0u, i, d, kpx_off_t, kpx_off_v))
        return;                          /* (4 Dec 2026: X FREQ, SUB DIRT back from OFF / CLEAN, their value) */
    char t[16];
    if (KPN(KP_XSUB)) {
        uint32_t m = kpx_knob(i), b = m & 3u;
        x->xoff &= ~2u;                  /* (0.9.93: a PRE band edited here: the PEQ switch on again) */
        if ((m & 0x30u) == KPX_G)
            x->eq_g[b] = (int8_t)clamp((int32_t)x->eq_g[b] + d, -KICK_PX_DB, KICK_PX_DB);
        else if ((m & 0x30u) == KPX_F)
            x->eq_f[b] = (int8_t)clamp((int32_t)x->eq_f[b] + d, KPX_FLO[b], KPX_FHI[b]);
        else if ((m & 0x30u) == KPX_Q)
            *kpx_q(x, b) = (int8_t)clamp((int32_t)*kpx_q(x, b) + dir, -8, 12);
        else {                           /* (0.9.92, FLEXOR: "une option reset avec 5 tours de potard") K4: five detents
                                          * right within 2 s, the band flat at its own frequency and Q */
            uint32_t now = plat_ms();
            kpx_rn = d < 0 || now - kpx_rt >= 2000u ? 0u : kpx_rn;
            kpx_rt = now;
            if (d > 0 && ++kpx_rn >= 5u) {
                x->eq_g[b] = x->eq_f[b] = *kpx_q(x, b) = 0;
                kpx_rn = 0u;
            }
        }
    } else if (i == 0) {
        x->xo = xo_turn(x->xo, d);
        x->xoff &= ~1u;                  /* (0.9.86: X FREQ turned: the XSB switch on again) */
    }
    else if (i == 1) {
        x->sg = (int8_t)clamp((int32_t)x->sg + d, -50, 50);
#if LB_KM2                                /* (22 Dec 2026: SUB LEVEL repaired, after the clip that held it: once turned on a kick) */
        k2_at(set.kslot)->fix |= KICK_FIX_SUBLVL;
#endif
    }
    else if (i == 2)
        x->sdrv = (uint8_t)clamp((int32_t)x->sdrv + d * 2, 0, 100);
    else
        x->sdec = (uint8_t)clamp((int32_t)x->sdec + d * 2, 0, 100);
    kpx_value(i, t);
    app_say(KN_KICK[ui.kpage % KPAGES][i], t);
    changed_kick();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
/* (2 Dec 2026, FLEXOR: "ok pour les distos ... n'y a il pas d'autres types de drive") DIST's WRECK: K1 TYPE, K2 AMOUNT,
 * K3 TONE (each type's colour), K4 MIX; each kick memory its own (set2.kwr, kick.h kick_wr_t); a type picked from OFF
 * starts at AMOUNT 50, TONE 50, MIX 100 */
#if LB_KM2
static const char *const WR_NAME[KICK_WR_N] = {"OFF", "DECIMATE", "BITS", "SUB OCT", "RING", "STAGES", "BIAS",
                                               "TAPE", "DIODE", "GABBER 1", "GABBER", "DESK"};   /* (MOTEUR 2: dirt: GABBER
                                          * done again, DESK; the first GABBER only on a kick saved with it) */
#else
static const char *const WR_NAME[KICK_WR_TYPES] = {"OFF", "DECIMATE", "BITS", "SUB OCT", "RING", "STAGES", "BIAS",
                                                   "TAPE", "DIODE", "GABBER"};   /* (19 Dec 2026: GABBER) */
#endif
static void wr_value(int i, char *t)
{
    const kick_wr_t *w = &set2.kwr[set.kslot % KICK_MEMS];
    t[0] = 0;
    if (i == 0) {
        text_cat(t, WR_NAME[w->type < KICK_WR_N ? w->type : 0u]);
        return;
    }
    if (!w->type) {
        text_cat(t, "-");
        return;
    }
    if (i == 1 && w->type == KICK_WR_DECIM) {   /* (its rate) */
        int_text((int32_t)(44.1f / (1.0f + (float)w->amt * (float)w->amt * 0.0031f) + 0.5f), t);
        text_cat(t, " KHZ");
    } else if (i == 1 && w->type == KICK_WR_BITS) {   /* (its bits) */
        int32_t b10 = (int32_t)(40.0f - 0.36f * (float)w->amt + 0.5f);   /* (tenths of a bit) */
        char d[3] = {'.', (char)('0' + b10 % 10), 0};
        int_text(b10 / 10, t);
        text_cat(t, d);
        text_cat(t, " BITS");
    } else if (i == 2 && w->type == KICK_WR_RING) {   /* (the ratio to the SUB's note) */
        int32_t r = (int32_t)(5.0f + 0.75f * (float)w->tone + 0.5f);
        char d[3] = {'.', (char)('0' + r % 10), 0};
        text_cat(t, "X");
        int_text(r / 10, t + 1);
        text_cat(t, d);
    } else {
        int_text((int32_t)(i == 1 ? w->amt : i == 2 ? w->tone : w->mix), t);
        text_cat(t, "%");
    }
}
static float wr_norm(int i)
{
    const kick_wr_t *w = &set2.kwr[set.kslot % KICK_MEMS];
    if (i == 0 || !w->type)
        return -1.0f;
    return (float)(i == 1 ? w->amt : i == 2 ? w->tone : w->mix) * 0.01f;
}
static void wr_turn(int i, int32_t d)
{
    kick_wr_t *w = &set2.kwr[set.kslot % KICK_MEMS];
    char t[16];
    if (i == 0) {
        uint32_t was = w->type;
        w->type = (uint8_t)clamp((int32_t)w->type + (d > 0 ? 1 : -1), 0, KICK_WR_N - 1);
#if LB_KM2
        if (w->type == KICK_WR_GABBER)   /* (MOTEUR 2: dirt: the wheel passes over the first GABBER) */
            w->type = d > 0 ? KICK_WR_GAB2 : KICK_WR_DIODE;
#endif
        if (!was && w->type) {           /* (from OFF: heard at once) */
            if (!w->amt)
                w->amt = 50u;
            if (!w->tone)
                w->tone = 50u;
            if (!w->mix)
                w->mix = 100u;
        }
    } else if (!w->type)
        return;
    else {
        uint8_t *v = i == 1 ? &w->amt : i == 2 ? &w->tone : &w->mix;
        *v = (uint8_t)clamp((int32_t)*v + d * 2, 0, 100);
    }
    wr_value(i, t);
    app_say(KN_KICK[KP_WRECK][i & 3], t);
    set_dirty = 1u;
    changed_kick();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
/* (19 Dec 2026, FLEXOR: "mélanger un petit peu les bonnes idées des deux ... le moteur de kick ultime", GABBERKIX's
 * ideas in our own code) DIST's MID EQ: four bells between the drive and DISTO (what the distortion bites on), K1 BAND,
 * K2 GAIN, K3 FREQ, K4 Q; GLUE: the whole kick pushed into a clip, K1 CLIP OFF / HARD / SOFT, K2 PUSH, K3 OUT. Each kick
 * memory its own (kfxm.kme, kick.h kick_me_t) */
static uint8_t me_band;                  /* (K1: the band K2-K4 set, 0..3) */
static const char *const ME_BAND[4] = {"LOW", "LOW MID", "HIGH MID", "HIGH"};
static const char *const GL_NAME[KICK_GL_N] = {"OFF", "HARD", "SOFT"};
static const uint16_t ME_F0U[4] = {100u, 300u, 1000u, 3000u};
static float me_hz(const kick_me_t *m, uint32_t b)
{
    return brk_clampf((float)ME_F0U[b & 3u] * brk_exp2f_c((float)m->f[b & 3u] * (1.0f / 12.0f)), 20.0f, 16000.0f);
}
static void me_dbt(int32_t v, char *t)   /* ("+6 DB") */
{
    char u[8];
    if (v > 0)
        text_cat(t, "+");
    int_text(v, u);
    text_cat(t, u);
    text_cat(t, " DB");
}
static void me_value(int i, char *t)
{
    const kick_me_t *m = kme_at(set.kslot);
    uint32_t b = me_band & 3u;
    t[0] = 0;
    if (gl_page()) {
        if (i == 0)
            text_cat(t, GL_NAME[m->clip < KICK_GL_N ? m->clip : 0u]);
        else if (i == 3 || !m->clip)
            text_cat(t, i == 3 ? "" : "-");
        else
            me_dbt(i == 1 ? (int32_t)m->push : (int32_t)m->out, t);
        return;
    }
    if (i == 0)
        text_cat(t, ME_BAND[b]);
    else if (i == 1)
        me_dbt(m->g[b], t);
    else if (i == 2) {
        float hz = me_hz(m, b);
        if (hz >= 1000.0f) {
            int32_t d = (int32_t)(hz * 0.01f + 0.5f);
            char u[3] = {'.', (char)('0' + d % 10), 0};
            int_text(d / 10, t);
            text_cat(t, u);
            text_cat(t, " KHZ");
        } else {
            int_text((int32_t)(hz + 0.5f), t);
            text_cat(t, " HZ");
        }
    } else {
        int32_t q = (int32_t)(8.0f * brk_exp2f_c((float)m->q[b] * 0.25f) + 0.5f);   /* (tenths) */
        char u[3] = {'.', (char)('0' + q % 10), 0};
        int_text(q / 10, t);
        text_cat(t, u);
    }
}
static float me_norm(int i)
{
    const kick_me_t *m = kme_at(set.kslot);
    uint32_t b = me_band & 3u;
    if (gl_page())
        return i == 0 || i == 3 || !m->clip ? -1.0f : i == 1 ? (float)m->push / 36.0f : (float)(m->out + 24) / 36.0f;
    return i == 0 ? (float)b / 3.0f : i == 1 ? (float)(m->g[b] + KICK_ME_DB) / (2.0f * KICK_ME_DB)
           : i == 2 ? (float)(m->f[b] + 36) / 72.0f : (float)(m->q[b] + 8) / 24.0f;
}
static void me_turn(int i, int32_t d)
{
    kick_me_t *m = kme_at(set.kslot);
    uint32_t b = me_band & 3u;
    char t[16];
    if (gl_page()) {
        if (i == 0) {
            uint32_t was = m->clip;
            m->clip = (uint8_t)clamp((int32_t)m->clip + (d > 0 ? 1 : -1), 0, KICK_GL_N - 1);
            if (!was && m->clip && !m->push && !m->out) {   /* (from OFF: heard at once) */
                m->push = 9u;
                m->out = -3;
            }
        } else if (i == 3 || !m->clip)
            return;
        else if (i == 1)
            m->push = (uint8_t)clamp((int32_t)m->push + d, 0, 36);
        else
            m->out = (int8_t)clamp((int32_t)m->out + d, -24, 12);
    } else if (i == 0) {
        me_band = (uint8_t)clamp((int32_t)b + (d > 0 ? 1 : -1), 0, 3);
        me_value(0, t);
        app_say("BAND", t);
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    } else if (i == 1)
        m->g[b] = (int8_t)clamp((int32_t)m->g[b] + d, -KICK_ME_DB, KICK_ME_DB);
    else if (i == 2)
        m->f[b] = (int8_t)clamp((int32_t)m->f[b] + d, -36, 36);
    else
        m->q[b] = (int8_t)clamp((int32_t)m->q[b] + d, -8, 16);
    me_value(i, t);
    app_say(KN_KICK[gl_page() ? KP_GLUE : KP_MEQ][i & 3], t);
    set_dirty = 1u;
    changed_kick();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
/* (9 Dec 2026, FLEXOR: "une wavetable de distorsion ... changerait radicalement la façon dont je peux faire des
 * kicks"; "dans la Wavetable ... tous les types de disto qu'il y a déjà dans Disto Plus ... remplacer complètement cet
 * endroit"; "plusieurs [tables] sélectionnables") WT, DISTO's shaper seen as its wavetable: K1 POSITION (the table's nine
 * curves, ten detents from one to the next: D+ TYPE goes a curve a detent), K2 DRIVE (D+ DRIVE), K3 SCAN (the position on
 * the hit, back as the pitch drop goes: the attack on one curve, the tail on another), K4 TABLE (CLASSIC: D+'s nine
 * types; FAT, FOLD, DIGITAL); DISTO's AMOUNT is how much of it is heard. Each kick memory its own (kfxm.kwv, dt_*) */
static const char *const WT_TNAME[KICK_WT_TABLES] = KICK_WT_TNAMES;
static const char *const WT_NAME[KICK_WT_TABLES * KICK_WT_CURVES] = KICK_WT_NAMES;
static void wv_pos_text(uint32_t tb, int32_t p, char *t)   /* "WARM", "WARM 40" (on to THICK) */
{
    p = clamp(p, 0, KICK_WV_POS);
    text_cat(t, WT_NAME[(tb % KICK_WT_TABLES) * KICK_WT_CURVES + (uint32_t)p / 10u]);
    if (p % 10) {
        char u[8];
        u[0] = ' ';
        int_text((p % 10) * 10, u + 1);
        text_cat(t, u);
    }
}
static void wv_value(int i, char *t)
{
    const kick_wv_t *w = kwv_at(set.kslot);
    t[0] = 0;
    if (i == 0)
        wv_pos_text(dt_table(), (int32_t)dt_pos(), t);
    else if (i == 1)
        selk_value(4u, 0, t);
    else if (i == 3)
        text_cat(t, WT_TNAME[dt_table()]);
    else if (!KICK_WV_ON(w) || !w->scan)
        text_cat(t, "OFF");
    else {                               /* (where the hit starts: "+FOLD 3") */
        text_cat(t, w->scan > 0 ? "+" : "-");
        wv_pos_text(dt_table(), clamp((int32_t)dt_pos() + w->scan, 0, KICK_WV_POS), t + 1);
    }
}
static float wv_norm(int i)
{
    const kick_wv_t *w = kwv_at(set.kslot);
    return i == 0 ? (float)dt_pos() / (float)KICK_WV_POS : i == 1 ? sk_norm(4u, 0)
           : i == 2 ? (KICK_WV_ON(w) ? ((float)w->scan + 70.0f) / 140.0f : 0.5f)
                    : KICK_WT_TABLES > 1u ? (float)dt_table() / (float)(KICK_WT_TABLES - 1u) : 0.0f;
}
static void wv_set(int i, int32_t d)
{
    kick_wv_t *w = kwv_at(set.kslot);
    if (i == 0)
        dt_set(dt_table(), (uint32_t)clamp((int32_t)dt_pos() + d, 0, KICK_WV_POS));
    else if (i == 2) {
        dt_set(dt_table(), dt_pos());
        w->scan = (int8_t)clamp((int32_t)w->scan + d, -70, 70);
    } else if (i == 3)                   /* (the same place in another table) */
        dt_set((uint32_t)clamp((int32_t)dt_table() + (d > 0 ? 1 : -1), 0, (int32_t)KICK_WT_TABLES - 1), dt_pos());
}
static void wv_off_t(uint32_t c, uint8_t i, int32_t d) { (void)c; wv_set(i, d); }
static void wv_off_v(uint32_t c, uint8_t i, char *t) { (void)c; wv_value(i, t); }
static void wv_turn(int i, int32_t d)
{
    char t[20];
    if (i == 1) {                        /* (DRIVE: D+ DRIVE, its own say) */
        selk_turn(4u, 0, d);
        return;
    }
    if (!(i == 2 && off_turn(300u, 0u, i, d, wv_off_t, wv_off_v)))   /* (SCAN: OFF's safety) */
        wv_set(i, d);
    wv_value(i, t);
    app_say(KN_KICK[KP_WAVE][i & 3], t);
    set_dirty = 1u;
    changed_kick();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}

/* (10 Dec 2026, FLEXOR: "un onglet avec une vision d'ensemble des paramètres et de leur pourcentage ... pour pouvoir en
 * éteindre un ou deux si jamais ils changent pas grand chose au son, mais que ils prennent de la place sur le CPU")
 * MORE's CPU: the kick's stages that cost, two columns of eight, each its weight (dsp kick_cost) as a bar and as a
 * share of the CPU (the kick's render measured as it plays, app.c kick_t24, shared out by the weights) or, the kick
 * quiet, of the kick; K1 STAGE, K2 ON / OFF (app.c co_*: the stage out, its settings kept, each kick its own), K3 GO TO
 * (a detent right: the stage's page); K4 nothing (ALL ON, every stage back at once, taken out the same day, FLEXOR:
 * "j'ai pas forcément envie de paramètres qui activent tout en même temps ... dangereux"). The voice itself can't be off */
static const uint8_t CO_ORD[KICK_CO_N] = {KICK_CO_VOICE, KICK_CO_DISTO, KICK_CO_SCREAM, KICK_CO_RUMBLE, KICK_CO_PREEQ,
                                          KICK_CO_XSUB, KICK_CO_LFX, KICK_CO_WRECK, KICK_CO_HARM, KICK_CO_SPLIT,
                                          KICK_CO_SCREECH, KICK_CO_TFILT, KICK_CO_CSUB, KICK_CO_ASYM, KICK_CO_DENV,
                                          KICK_CO_STACK};
static const char *const CO_NAME[KICK_CO_N] = {"VOICE", "DISTO", "SCREAM", "SCREECH", "PRE EQ", "SUB SPLIT",
                                               "HARMONICS", "WRECK", "DRIVE ENV", "RUMBLE", "CLEAN SUB", "TAIL SPLIT",
                                               "LAYER FX", "TAIL FILTER", "ASYM", "STACK"};
static uint8_t co_sel;                   /* (K1: a place in CO_ORD) */
static uint16_t co_now, co_pk;           /* the kick's render, tenths of % of the block: its mean over the last second,
                                          * its longest block (0: not heard) */
static uint32_t co_t;
static void co_poll(void)                /* (each frame, kv_poll: a second's reading) */
{
#if LB_NOKICK                             /* (LOAF BREAKER BREAK: no kick menu) */
    return;
#endif
    uint32_t now = plat_ms(), nb, t, pk;
    uint16_t a = co_now, b = co_pk;
    float blk = (float)APP_BLOCK * (float)PLAT_TICKS_PER_US * (1000000.0f / (float)BRK_SR);
    if (now - co_t < 1000u)
        return;
    nb = kick_nb;
    t = kick_t24;
    pk = kick_pk24;
    kick_nb = kick_t24 = kick_pk24 = 0u;
    if (now - co_t > 1500u || !nb || !t)   /* (a reading too old to trust, or no kick made) */
        co_now = co_pk = 0u;
    else {
        co_now = (uint16_t)brk_clampf((float)t * 1000.0f / ((float)nb * blk) + 0.5f, 1.0f, 9999.0f);
        co_pk = (uint16_t)brk_clampf((float)pk * 1000.0f / blk + 0.5f, 1.0f, 9999.0f);
    }
    co_t = now;
    {                                    /* (stopped: no reading, the shares of the kick alone) */
        brk_status_t st;
        brk_status(&st);
        if (!st.playing)
            co_now = co_pk = 0u;
    }
    if (ui.page == PG_KICK && co_page()) {   /* (a new reading, or the kick changed elsewhere: drawn again) */
        static uint32_t ct;
        uint16_t w[KICK_CO_N];
        uint32_t c = kick_cost(w) ^ co_mask() << 16;
        if (a != co_now || b != co_pk || c != ct)
            ui.redraw |= RG_BLOCKS;
        ct = c;
    }
}
static uint32_t co_stage(void) { return CO_ORD[co_sel % KICK_CO_N]; }
static void co_tenths(uint32_t v, char *t)   /* "3.4%" (tenths), "12%" from 10 % up */
{
    char u[8];
    int_text((int32_t)(v >= 100u ? (v + 5u) / 10u : v / 10u), u);
    text_cat(t, u);
    if (v < 100u) {
        char d[3] = {'.', (char)('0' + v % 10u), 0};
        text_cat(t, d);
    }
    text_cat(t, "%");
}
static void co_value(int i, char *t)
{
    uint32_t s = co_stage(), m = co_mask();
    t[0] = 0;
    if (i == 0)
        text_cat(t, CO_NAME[s]);
    else if (i == 1)
        text_cat(t, s == KICK_CO_VOICE ? "ALWAYS" : m >> (s - 1u) & 1u ? "OFF" : "ON");
    else if (i == 2)
        text_cat(t, "TURN >");
#if LB_HQ
    else if (i == 3)
        text_cat(t, hq_on() ? "2X" : "OFF");
#endif
}
static float co_norm(int i)
{
#if LB_HQ
    if (i == 3)
        return hq_on() ? 1.0f : 0.0f;
#endif
    return i == 0 ? (float)(co_sel % KICK_CO_N) / (float)(KICK_CO_N - 1u)
           : i == 1 ? (co_stage() != KICK_CO_VOICE && (co_mask() >> (co_stage() - 1u) & 1u) ? 0.0f : 1.0f) : -1.0f;
}
static void co_go(uint32_t s)            /* (K3: the stage's own page) */
{
    static const uint8_t P[KICK_CO_N] = {0u, KP_BASE + 4u, KP_BASE + 6u, KP_BASE + 5u, KP_PART_PREQ, KP_PART_PREQ + 2u,
                                         KP_PART_PS + 4u, KP_PART_WRK, KP_PART_PS + 5u, KP_BASE + 8u, KP_BASE + 15u,
                                         KP_BASE + 17u, 2u, KP_BASE + 18u, KP_BASE + 8u, KP_BASE + 19u};
    uint32_t p = P[s % KICK_CO_N], j;
    if (s == KICK_CO_LFX)                /* (the first layer with an effect) */
        for (j = 0; j < KICK_LAYERS; j++)
            if (set.kick.l[j].fx != KFX_OFF) {
                p = 2u + 2u * j;
                break;
            }
    kick_part_set(p);
}
static void co_turn(int i, int32_t d)
{
    uint32_t s = co_stage(), m = co_mask();
    char t[20];
    if (i == 3) {
#if LB_HQ
        if ((d > 0) != hq_on()) {        /* (20 Dec 2026, the CUSTOMs: K4 HQ, OFF / 2X) */
            hq_put(d > 0);
            changed_kick();
        }
        app_say("HQ", hq_on() ? "2X: DISTO + SCREAM" : "OFF: AS EVER");
        ui.redraw |= RG_BLOCKS | RG_FOOT;
#endif
        return;                          /* (K4: nothing) */
    }
    if (i == 0)
        co_sel = (uint8_t)((co_sel + KICK_CO_N + (d > 0 ? 1u : KICK_CO_N - 1u)) % KICK_CO_N);
    else if (i == 2) {
        if (d > 0)
            co_go(s);
        ui.redraw |= RG_ALL;
        return;
    } else if (i == 1) {
        if (s == KICK_CO_VOICE) {
            app_say("VOICE", "ALWAYS ON: THE KICK");
            return;
        }
        m = d > 0 ? m | 1u << (s - 1u) : m & ~(1u << (s - 1u));
        co_put(m);
        changed_kick();
    }
    co_value(i, t);
    app_say(i == 0 ? "STAGE" : CO_NAME[s], t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void co_touch(int i)              /* (a stage's own page turned: on again, as the PEQ / XSB keys' X FREQ) */
{
    uint32_t m = co_mask(), b = 0u;
    if (!m)
        return;
    switch (ui.kpage) {
    case KP_TERROR: if (KCUT(KP_TERROR)) break; case KP_WAVE: if (KCUT(KP_WAVE)) break; b = KICK_CO_DISTO; break;
    case KP_TMORE: if (KCUT(KP_TMORE)) break; b = i == 2 ? KICK_CO_SCREECH : KICK_CO_DISTO; break;
    case KP_TERROR2: if (KCUT(KP_TERROR2)) break; b = KICK_CO_SCREAM; break;
    case KP_OUT: if (KCUT(KP_OUT)) break; b = i == 1 ? KICK_CO_DISTO : i == 2 ? KICK_CO_SCREAM : 0u; break;
    case KP_PREQ: if (KCUT(KP_PREQ)) break; case KP_PREQ2: if (KCUT(KP_PREQ2)) break; case KP_PREQ3: if (KCUT(KP_PREQ3)) break; b = KICK_CO_PREEQ; break;
    case KP_XSUB: if (KCUT(KP_XSUB)) break; b = KICK_CO_XSUB; break;
    case KP_HARM: if (KCUT(KP_HARM)) break; b = KICK_CO_HARM; break;
    case KP_WRECK: if (KCUT(KP_WRECK)) break; b = KICK_CO_WRECK; break;
    case KP_DENV: if (KCUT(KP_DENV)) break; b = KICK_CO_DENV; break;
    case KP_FX: if (KCUT(KP_FX)) break; b = KICK_CO_LFX; break;
    case KP_SYN2: if (KCUT(KP_SYN2)) break; b = i == 2 ? KICK_CO_ASYM : i < 2 ? KICK_CO_RUMBLE : 0u; break;
    case KP_CMORPH: if (KCUT(KP_CMORPH)) break; b = i == 0 ? KICK_CO_CSUB : 0u; break;
    case KP_TAIL: if (KCUT(KP_TAIL)) break; b = i == 0 ? KICK_CO_SPLIT : 0u; break;
    case KP_TAIL2: if (KCUT(KP_TAIL2)) break; b = i < 2 ? KICK_CO_TFILT : 0u; break;
    case KP_STACK: if (KCUT(KP_STACK)) break; b = KICK_CO_STACK; break;
    default: break;
    }
    if (b && (m >> (b - 1u) & 1u)) {
        co_put(m & ~(1u << (b - 1u)));
        app_say(CO_NAME[b], "ON AGAIN (CPU)");
    }
}
#if LB_AG                                 /* (23 Dec 2026: MORE's LEVEL, AUTO GAIN and the twenty kicks' bars) */
static uint32_t sig_of(const void *p, uint32_t n);
#include "autogain.c"
#else
/* (17 Dec 2026, FLEXOR: "un procédé fiable pour avoir un volume similaire sur mes kicks"; "il faudrait vraiment que le
 * kick soit l'élément principal") MORE's LEVEL: the kick as heard (its voice as the engine has it, its RUMBLE too, then
 * its KICK EQ: not its FX1 / FX2 nor STACK), one hit over one beat at the tempo (a RUMBLE: the second beat, its echoes
 * fed by the first, as playing), K-weighted as the breaks' -12 LUFS are (prep_breaks.py): the same firmware, the same
 * number on every FM-1. Measured at VOLUME 1 and no TRIM (lu_l1), each time the kick changes while the page is shown;
 * (18 Dec 2026) a slice a frame, playing or not (lu_run, below: KV_BUDGET_MS as the pictures; until it is whole the
 * reading grey, MATCH waiting for it), at a tempo an outside clock's wobble leaves alone (lu_win). VOLUME and the TRIM
 * added to it as dBs (the engine's last gain). K1 TARGET, K2 MATCH (a detent right: the TRIM that puts this kick on
 * it), K3 MATCH ALL (five right, stopped, the page shown: every kick, one after the other, LUALL_R; then, or the page
 * left, PLAY, SAVE, a kick picked, back on the kick it began on), K4 TRIM by hand (half a dB) */
static uint32_t sig_of(const void *p, uint32_t n);
/* (its state: lu_st, at this file's start: lu_l1, lu_sig, lu_tx, lu_cnt, LUALL_R, lu_back, lu_on) */
#define LU_ON 1u                         /* lu_on: a measure going on (lu_run: its job and voice in brk_pic_mem) */
#define LU_BU 2u                         /* its RUMBLE's line in lb_bu_buf too */
#define LU_VW 4u                         /* in kv_px / kv_wave too (the RGB view shown: the WAVE view's, idle) */
#define LU_VR 8u                         /* in kv_rgb too (the WAVE view shown: the RGB view's, idle) */
#define LU_PEND 16u                      /* MATCH asked: done once the reading is whole */
#define LU_OLD 32u                       /* the reading not this kick's: being measured */
#define LU_ASK 64u                       /* MATCH ALL asked: begun by lu_run, where the page is the FM-1's own */
#define LU_WAIT 128u                     /* no room for its RUMBLE's line now (a group parked): once stopped */
#define LU_HYST 10u                      /* (tenths of BPM: an outside clock moving the tempo less, no new measure) */
static uint32_t lu_win(void)             /* (a beat at the tempo, in samples: 150 .. 600 ms) */
{
    uint32_t t = set.tempo_x10 ? set.tempo_x10 : 1200u, n;
    if (t != lu_tx && (!lu_tx || !ext_active() || (t > lu_tx ? t - lu_tx : lu_tx - t) >= LU_HYST))
        lu_tx = (uint16_t)t;             /* (18 Dec 2026: the clock's fit moves set.tempo_x10 a tenth or two each way:
                                          * measured again only past a BPM; its own tempo, as it is) */
    n = BRK_SR * 600u / lu_tx;
    return n < BRK_SR * 15u / 100u ? BRK_SR * 15u / 100u : n > BRK_SR * 6u / 10u ? BRK_SR * 6u / 10u : n;
}
static uint32_t lu_hash(kick_hc_t *hc, uint32_t *rl)   /* (the kick as the engine has it into hc, its KICK EQ, the beat;
                                          * *rl its RUMBLE's line, as kick_hear_make gives it) */
{
    const kick_ps_t *p = &set2.kps[set.kslot % KICK_MEMS];
    uint32_t n = lu_win();               /* (lu_tx: the beat as the render has it at that tempo, for REVERSE BASS and
                                          * TAIL GATE: settings_apply's brk_tempo, then kick_set_beat) */
    float spb = (float)BRK_SR * 60.0f / brk_clampf((float)lu_tx * 0.1f, 40.0f, 300.0f);
    return (kick_hear_make(hc, spb, rl) ^ (sig_of(set.keq, sizeof set.keq) * 3u +
            (uint32_t)(uint8_t)p->keq_q[0] * 7u + (uint32_t)(uint8_t)p->keq_q[1] * 11u + keq_flat * 13u) * 5u ^
            n * 17u) | 1u;
}
static __attribute__((noinline)) int lu_now(void)   /* (the reading whole and this kick's; 23 Dec 2026: out of line, its
                                          * 960 B of kick_hc_t no longer in kick_knob_turn's frame, the stack's deepest) */
{
    kick_hc_t hc;
    uint32_t rl;
    return lu_sig == lu_hash(&hc, &rl);
}
static int32_t lu_vol(void)              /* (VOLUME and the TRIM, tenths of dB; -999 VOLUME 0) */
{
    float v = set.kick.volume;
    if (v < 0.001f)
        return -999;
    v = 60.206f * brk_log2f_c(v);
    return (int32_t)(v < 0.0f ? v - 0.5f : v + 0.5f) + lu_trim() * 5;
}
static int32_t lu_heard(void)            /* (the kick as heard, tenths of LUFS; -999 none) */
{
    return lu_l1 <= -999 || lu_vol() <= -999 ? -999 : lu_l1 + lu_vol();
}
static void lu_tenths(int32_t v, const char *unit, char *t)   /* "-9.5 LUFS", "+2.0 DB" */
{
    char u[8];
    if (v <= -999) {
        text_cat(t, "--");
        return;
    }
    if (v < 0 || unit[2] != 'F')           /* (a sign on the LUs and dBs, on a negative LUFS) */
        text_cat(t, v < 0 ? "-" : "+");
    v = v < 0 ? -v : v;
    int_text(v / 10, u);
    text_cat(t, u);
    u[0] = '.';
    u[1] = (char)('0' + v % 10);
    u[2] = ' ';
    u[3] = 0;
    text_cat(t, u);
    text_cat(t, unit);
}
enum { LU_OK, LU_SILENT, LU_VOL0, LU_HIGH, LU_LOW };
static int lu_res(void)                  /* (MATCH on the reading, whole and this kick's: the TRIM that puts it on the
                                          * TARGET, as far as the TRIM goes; how it went. 18 Dec 2026: a silent kick
                                          * or VOLUME 0 no TRIM, the TRIM at -24 dB told too) */
{
    int32_t l = lu_l1, need, v = lu_vol();
    if (l <= -999)
        return LU_SILENT;
    if (v <= -999)
        return LU_VOL0;
    need = lu_target() - l - (v - lu_trim() * 5);   /* (tenths of dB: VOLUME's alone in v, the TRIM out) */
    need = need < 0 ? (need - 2) / 5 : (need + 2) / 5;
    lu_trim_put(need);
    changed_kick();
    return need > 24 ? LU_HIGH : need < -48 ? LU_LOW : LU_OK;
}
static void lu_say(int r)                /* (what MATCH did, as it is: two lines of 23 at most) */
{
    char t[20];
    t[0] = 0;
    if (r == LU_OK) {
        lu_tenths(lu_trim() * 5, "DB", t);
        app_say("MATCHED: TRIM", t);
    } else if (r == LU_HIGH)
        app_say("TRIM AT +12 DB", "STILL UNDER: VOLUME UP");
    else if (r == LU_LOW)
        app_say("TRIM AT -24 DB", "STILL OVER: VOLUME DOWN");
    else
        app_say("MATCH", r == LU_SILENT ? "THE KICK IS SILENT" : "KICK VOLUME AT 0");
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void lu_value(int i, char *t)
{
    t[0] = 0;
    if (i == 0)
        lu_tenths(lu_target(), "LUFS", t);
    else if (i == 1) {
        int32_t h = lu_heard();
        if (lu_on & LU_WAIT)
            text_cat(t, "AT STOP");
        else if (lu_on & (LU_PEND | LU_OLD))
            text_cat(t, "WAIT");
        else if (h <= -999)
            text_cat(t, "TURN >");
        else
            lu_tenths(h - lu_target(), "LU", t);
    } else if (i == 2) {
        if (LUALL_R) {                    /* (the kick it is on) */
            int_text(LUALL_R, t);
            text_cat(t, " OF 20");
        } else if (kpx_rn && plat_ms() - kpx_rt < 2000u) {
            int_text(5 - kpx_rn, t);
            text_cat(t, " MORE >");
        } else
            text_cat(t, "TURN 5X >");
    } else
        lu_tenths(lu_trim() * 5, "DB", t);
}
static float lu_norm(int i)
{
    return i == 0 ? (float)(lu_target() - LU_TMIN) / (float)(LU_TMAX - LU_TMIN)
           : i == 3 ? (float)(lu_trim() + 48) / 72.0f : -1.0f;
}
static void lu_turn(int i, int32_t d)
{
    char t[20];
    if (LUALL_R || (!CUT_LUALL && (lu_on & LU_ASK)))      /* (18 Dec 2026: MATCH ALL's kicks its own: the knobs wait for its end) */
        return;
    if (i == 0)
        lu_target_put(lu_target() + (d > 0 ? 5 : -5));
    else if (i == 1) {
        if (d <= 0)
            return;
        if (lu_now()) {
            lu_on &= (uint8_t)~LU_PEND;
            lu_say(lu_res());
        } else {                         /* (18 Dec 2026: the reading being measured, a slice a frame: MATCH once it
                                          * is whole, lu_done; for this kick alone, lu_back, as MATCH ALL's free) */
            lu_on |= LU_PEND;
            lu_back = (uint8_t)(set.kslot % KICK_MEMS);
            app_say("MATCH", lu_on & LU_WAIT ? "AT THE NEXT STOP" : "MEASURING ...");
            ui.redraw |= RG_BLOCKS | RG_FOOT;
        }
        return;
    } else if (i == 2) {
        uint32_t now = plat_ms();
        brk_status_t st;
        brk_status(&st);
        kpx_rn = d < 0 || now - kpx_rt >= 2000u ? 0u : kpx_rn;
        kpx_rt = now;
        if (d > 0 && st.playing) {
            kpx_rn = 0u;
            app_say("MATCH ALL", "STOP FIRST");
            return;
        }
        if (d > 0 && ++kpx_rn >= 5u) {
            kpx_rn = 0u;
            lu_on |= LU_ASK;             /* (begun by lu_run this frame: the page shown, stopped) */
            return;
        }
    } else {
        lu_on &= (uint8_t)~LU_PEND;      /* (the TRIM by hand: a MATCH waiting no longer puts its own over it) */
        lu_trim_put(lu_trim() + (d > 0 ? 1 : -1));
        changed_kick();
    }
    lu_value(i, t);
    app_say(i == 0 ? "TARGET" : i == 2 ? "MATCH ALL" : "TRIM", t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
/* the reading large, then a scale from -30 to -4 LUFS: the kick (a bar), the TARGET (a white mark), the breaks' -12
 * (grey); under it how far the kick is over the breaks and the gains in it. Grey while it is measured again */
static void lu_picture(void)
{
    int32_t h = lu_heard(), tg = lu_target(), x, y = 78;
    uint32_t old = lu_on & LU_OLD;
    char t[40];
    t[0] = 0;
    lu_tenths(h, "LUFS", t);
    text_in(0, 18, 240, 26, t, h <= -999 || old ? C_GRAY : C_WHITE, 2, 0);
    t[0] = 0;
    text_cat(t, !old ? "THE KICK AS HEARD, ONE BEAT" : lu_on & LU_WAIT ? "MEASURED AT THE NEXT STOP" : "MEASURING ...");
    text_in(0, 45, 240, 11, t, C_GRAY, 1, 0);
#define LU_X(v) (12 + ((v) - LU_TMIN) * 216 / (LU_TMAX - LU_TMIN))
    cv_rect(12, y, 216, 8, C_BLOCK);
    if (h > -999) {
        x = LU_X(h < LU_TMIN ? LU_TMIN : h > LU_TMAX ? LU_TMAX : h);
        cv_rect(12, y, x - 12, 8, old ? C_GRAY : h > tg + 5 ? C_HI : C_AMB);
    }
    x = LU_X(-120);
    cv_rect(x, y - 6, 1, 20, C_GRAY);
    text_in(x - 30, y - 17, 60, 11, "BREAKS", C_GRAY, 0, 0);
    x = LU_X(tg);
    cv_rect(x - 1, y - 6, 3, 20, C_WHITE);
    x = x - 30 < 2 ? 2 : x - 30 > 178 ? 178 : x - 30;   /* (18 Dec 2026: its name's box on the screen at either end) */
    text_in(x, y + 14, 60, 11, "TARGET", C_WHITE, 0, 0);
#undef LU_X
    t[0] = 0;
    if (h > -999) {                      /* (none: no line, not an empty one in its box) */
        text_cat(t, "OVER THE BREAKS ");
        lu_tenths(h + 120, "LU", t);
        text_in(0, 105, 240, 11, t, old ? C_GRAY : C_WHITE, 1, 0);   /* (clear of TARGET, 92 .. 102) */
    }
    t[0] = 0;
    text_cat(t, "VOLUME + TRIM ");
    lu_tenths(lu_vol(), "DB", t);
    text_in(0, 117, 240, 10, t, C_GRAY, 0, 0);
}
#endif
/* (2 Dec 2026, FLEXOR: "let's go pour les 4"; the PRE EQ "game changer": shaping what goes into the distortion and what
 * comes out of it; "crée carrément un onglet EQ ... avec tous les réglages d'une fréquence ensemble") EQ L / M / H, the
 * KICK EQ after it all (set.keq, brk_fx.c brk_fx_kick_eq: a low shelf, a bell, a high shelf), a part a band as PRE L / M
 * / H: K1 DB (-12 .. 12), K2 FREQ (LOW 40 .. 400 Hz, MID 200 Hz .. 5 kHz, HIGH 2 .. 16 kHz), K3 Q (the MID's set.keq[5],
 * the shelves' set2.kps keq_q), K4 LEVEL (the EQ's, on all three);
 * (MB DRIVE out on 9 Dec 2026, FLEXOR: "enlève le mb drive"); HARMONICS K1
 * 2ND .. K4 5TH (-100 .. 100 %); DRIVE ENV K1 MODE (OFF ATTACK TAIL), K2 DEPTH, K3 TIME, K4 TARGET (ALL DRIVE DISTO).
 * Each kick memory its own (set2.kps, kick.h kick_ps_t) */
static const char *const DE_MODE[KICK_DE_MODES] = {"OFF", "ATTACK", "TAIL"};
static const char *const DE_TGT[3] = {"ALL", "DRIVE", "DISTO"};
static kick_ps_t *ps_cur(void) { return &set2.kps[set.kslot % KICK_MEMS]; }
static const uint8_t KEQ_G[3] = {0u, 1u, 2u}, KEQ_F[3] = {4u, 3u, 6u};   /* (each band's gain and frequency in set.keq) */
static void keq_jtext(uint32_t j, char *t);
static float keq_hz(uint32_t b)          /* (band b's frequency, as brk_fx_kick_eq has it) */
{
    float v = set.keq[KEQ_F[b]];
    return b == 0u ? 40.0f * brk_exp2f(v * 3.3219f) : b == 1u ? 200.0f * brk_exp2f(v * 4.64f) : 2000.0f * brk_exp2f(v * 3.0f);
}
static float keq_qv(uint32_t b)          /* (its Q) */
{
    return b == 1u ? 0.3f * brk_exp2f(set.keq[5] * 3.737f) : 0.707f * brk_exp2f_c((float)ps_cur()->keq_q[b >> 1] * 0.25f);
}
static void ps_value(int i, char *t)
{
    const kick_ps_t *x = ps_cur();
    uint32_t b = (uint32_t)(ui.kpage - KP_EQL);
    t[0] = 0;
    i &= 3;
    if (po_page()) {
        if (i == 2)
            hundredths_text(keq_qv(b), t);
        else
            keq_jtext(i == 0 ? KEQ_G[b] : i == 1 ? KEQ_F[b] : 7u, t);
        return;
    }
    if (KPQ(KP_HARM)) {
        if (!x->hm[i])
            text_cat(t, "OFF");
        else {
            if (x->hm[i] > 0)
                text_cat(t, "+");
            int_text(x->hm[i], t + (x->hm[i] > 0));
            text_cat(t, "%");
        }
        return;
    }
    if (i == 0) {                        /* DRIVE ENV */
        text_cat(t, DE_MODE[x->de[0] < KICK_DE_MODES ? x->de[0] : 0u]);
        return;
    }
    if (!x->de[0])
        text_cat(t, "-");
    else if (i == 1) {
        int_text(x->de[1], t);
        text_cat(t, "%");
    } else if (i == 2) {
        int_text((int32_t)(10.0f * brk_exp2f_c((float)x->de[2] * 0.0664386f) + 0.5f), t);
        text_cat(t, " MS");
    } else
        text_cat(t, DE_TGT[x->de[3] < 3u ? x->de[3] : 0u]);
}
static float ps_norm(int i)
{
    const kick_ps_t *x = ps_cur();
    uint32_t b = (uint32_t)(ui.kpage - KP_EQL);
    i &= 3;
    if (po_page())
        return i == 2 ? (b == 1u ? set.keq[5] : (float)(x->keq_q[b >> 1] + 8) * 0.05f)
               : set.keq[i == 0 ? KEQ_G[b] : i == 1 ? KEQ_F[b] : 7u];
    if (KPQ(KP_HARM))
        return (float)(x->hm[i] + 100) * 0.005f;
    if (i == 0 || i == 3 || !x->de[0])
        return -1.0f;
    return (float)x->de[i] * 0.01f;
}
static void ps_turn(int i, int32_t d);
static void ps_off_t(uint32_t c, uint8_t i, int32_t d) { (void)c; ps_turn(i, d); }
static void ps_off_v(uint32_t c, uint8_t i, char *t) { (void)c; ps_value(i, t); }
static void ps_turn(int i, int32_t d)
{
    kick_ps_t *x = ps_cur();
    if (KPQ(KP_HARM) && off_turn(100u + ui.kpage, 0u, i, d, ps_off_t, ps_off_v))
        return;                          /* (4 Dec 2026: OFF / CLEAN held a moment, common.c off_turn) */
    uint32_t b = (uint32_t)(ui.kpage - KP_EQL);
    int dir = d > 0 ? 1 : -1;
    char t[16];
    i &= 3;
    if (po_page()) {                     /* (the KICK EQ's settings in set.keq, 0..1, 0.02 a detent as on its old page) */
        if (i == 2 && b != 1u)
            x->keq_q[b >> 1] = (int8_t)clamp((int32_t)x->keq_q[b >> 1] + dir, -8, 12);
        else {
            uint32_t j = i == 0 ? KEQ_G[b] : i == 1 ? KEQ_F[b] : i == 2 ? 5u : 7u;
            set.keq[j] = knob_f(set.keq[j], d, 0.02f, 0.0f, 1.0f);
        }
    } else if (KPQ(KP_HARM)) {    /* (4 Dec 2026, FLEXOR: "un petit cran de sécurité": turned across OFF it stops
                                          * there, held a moment by off_turn) */
        int32_t v = x->hm[i], n = v + d * 2;
        if ((v > 0 && n < 0) || (v < 0 && n > 0))
            n = 0;
        x->hm[i] = (int8_t)clamp(n, -100, 100);
#if LB_KM2                                /* (22 Dec 2026: repaired, the click at the kick's end: once turned on a kick) */
        k2_at(set.kslot)->fix |= KICK_FIX_HARM;
#endif
    }
    else if (i == 0) {
        uint32_t was = x->de[0];
        x->de[0] = (uint8_t)clamp((int32_t)x->de[0] + dir, 0, KICK_DE_MODES - 1);
        if (!was && x->de[0]) {          /* (from OFF: heard at once) */
            if (!x->de[1])
                x->de[1] = 50u;
            if (!x->de[2])
                x->de[2] = 50u;
        }
    } else if (!x->de[0])
        return;
    else if (i == 3)
        x->de[3] = (uint8_t)clamp((int32_t)x->de[3] + dir, 0, 2);
    else
        x->de[i] = (uint8_t)clamp((int32_t)x->de[i] + d * 2, 0, 100);
    ps_value(i, t);
    app_say(KN_KICK[ui.kpage % KPAGES][i], t);
    set_dirty = 1u;
    changed_kick();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
/* LOAF BREAKER: OUT's K2 TERROR, K3 TERROR 2 (kick.h), 0..100 each; SEL + K4 and SEL + K3 on any page (selk.c) */
static uint8_t *kick_hc(kick_t *k, int i) { return i == 2 ? &KICK_TERROR2(k) : &KICK_TERROR(k); }
static void kick_hc_text(const kick_t *k, int i, char *t)
{
    uint8_t v = *kick_hc((kick_t *)k, i);
    t[0] = 0;
    if (!v) {
        text_cat(t, "OFF");
        return;
    }
    int_text(v, t);
    text_cat(t, "%");
}
static const char *const KFX_PARAM[KICK_FX][2] = {{"", ""}, {"GAIN", "TONE"}, {"BITS", "RATE"},
                                                  {"CUTOFF", "RESO"}, {"FREQ", ""}};
/* the macros: each moves a few of the sound's settings together */
#define KM_N 3u
static float *kick_macro(int m, uint32_t j)
{
    kick_t *k = &set.kick;
    switch (m) {
    case 0:                              /* SUB: its level, its tail, its weight */
        return j == 0u ? &k->l[KL_SUB].level : j == 1u ? &k->l[KL_SUB].decay : &k->l[KL_SUB].tone;
    case 1:                              /* PUNCH: its level, its sweep, the click */
        return j == 0u ? &k->l[KL_PUNCH].level : j == 1u ? &k->l[KL_PUNCH].tone : &k->l[KL_CLICK].level;
    default:                             /* GRIT: its level, its dirt, its tail */
        return j == 0u ? &k->l[KL_GRIT].level : j == 1u ? &k->l[KL_GRIT].tone : &k->l[KL_GRIT].decay;
    }
}
static float kick_macro_value(int m)
{
    uint32_t j;
    float v = 0.0f;
    for (j = 0; j < KM_N; j++)
        v += *kick_macro(m, j);
    return v * (1.0f / (float)KM_N);
}
#if LB_KM2
#include "kick2.c"                       /* (22 Dec 2026, MOTEUR 2: the modes, MAKE) */
#endif
/* LOAF BREAKER: PRESET, the kick back to a built-in one (KICK_PRESET_ORD's round, its volume kept): its own page, OUT's
 * K4, BEGINNER's K1 (24 Dec 2026: no longer a layer's effect page's K3 when it had nothing of its own: a hand there
 * replaced the whole kick) */
static int kick_preset_knob(int i)
{
    return (KPQ(KP_PRESET) && i == 0) ||
           (ui.kpage == KP_OUT && (kick_easy() ? ke(i) == KE_PRESET : !KCUT(KP_OUT) && i == 3));   /* (LOAF BREAKER: OUT's K4;
                                          * BEGINNER: KICK's K1) */
}
/* LOAF BREAKER (0.9.71, FLEXOR): TAIL MODE CLASSIC, CLEAN, SPLIT (the body dirty, the tail a clean sine), DIRTY (the
 * dirt rising along the tail); 0.9.80, FLEXOR: CHOP (the tail chopped in a short curved fall); SPLIT's, DIRTY's and
 * CHOP's own setting on TAIL + K4 (kick_lab_t.amt), half way at first */
static const char *const KTM_NAME[KTM_N] = {"CLASSIC", "CLEAN", "SPLIT", "DIRTY", "CHOP"};
#define ktm_amt(m) ((m) == KTM_SPLIT || (m) == KTM_DIRTY || (m) == KTM_CHOP)
static void ktm_turn(kick_lab_t *l, int32_t d)
{
    uint32_t m = (uint32_t)clamp((int32_t)(l->mode % KTM_N) + (d > 0 ? 1 : -1), 0, (int32_t)KTM_N - 1);
    if (ktm_amt(m) && l->mode != m)
        l->amt = 50u;
    l->mode = (uint8_t)m;
}
static const char *kick_knob_name(int i)
{
#if LB_NOKICK                             /* (LOAF BREAKER BREAK: no kick menu) */
    (void)i; return 0;
#endif
    if (kick_preset_knob(i))
        return "PRESET";
#if LB_KM2
    if (k2_id(i))                        /* (22 Dec 2026: MOTEUR 2's) */
        return k2_name(k2_id(i));
#endif
    if (kick_easy())                     /* (BEGINNER's pages) */
        return KE_NAME[ke(i)];
    if (KPQ(KP_KNOBS))
        return sk_short(kn_fn(i));
    if (KPQ(KP_KSET))
        return sk_kname(kn_fn(i), i);
    if (KPQ(KP_FX) && i) {        /* (EFFECT OFF: nothing on K2-K4, 24 Dec 2026) */
        uint32_t f = set.kick.l[ui.klayer % KICK_LAYERS].fx % KICK_FX;
        if (i < 3 || !f)
            return KFX_PARAM[f][(i - 1) & 1];
    }
    if (KPQ(KP_TAIL2) && i == 3)   /* (0.9.71: TAIL MODE's own setting, SPLIT's or DIRTY's) */
        return klab.cur.mode == KTM_SPLIT ? "SPLIT AT" : klab.cur.mode == KTM_DIRTY ? "DIRT RISE"
             : klab.cur.mode == KTM_CHOP ? "CHOP AT" : "";
#if LB_AG
    if (lu_page())
        return lu_kname(i);
#endif
    return KN_KICK[ui.kpage % KPAGES][i];
}
static void kick_value(int i, char *t)
{
#if LB_NOKICK                             /* (LOAF BREAKER BREAK: no kick menu) */
    (void)i; t[0] = 0; return;
#endif
    const kick_t *k = &set.kick;
    const kick_layer_t *l = &k->l[ui.klayer % KICK_LAYERS];
    t[0] = 0;
#if LB_KM2
    if (k2_id(i)) {                      /* (22 Dec 2026: MOTEUR 2's) */
        k2_value(k2_id(i), t);
        return;
    }
#endif
    if (kx2_page()) {                    /* (0.9.45: TOK, TAIL GATE) */
        kx2_value(i, t);
        return;
    }
    if (kpx_page()) {                    /* (0.9.82: PRE EQ, PRE EQ +, SUB SPLIT) */
        kpx_value(i, t);
        return;
    }
    if (wr_page()) {                     /* (2 Dec 2026: WRECK) */
        wr_value(i, t);
        return;
    }
    if (me_page() || gl_page()) {        /* (19 Dec 2026: MID EQ, GLUE) */
        me_value(i, t);
        return;
    }
    if (wv_page()) {                     /* (9 Dec 2026: WAVE) */
        wv_value(i, t);
        return;
    }
    if (co_page()) {                     /* (10 Dec 2026: CPU) */
        co_value(i, t);
        return;
    }
    if (lu_page()) {                     /* (17 Dec 2026: LEVEL) */
        lu_value(i, t);
        return;
    }
    if (ps_page()) {                     /* (2 Dec 2026: POST L M H, MB DRIVE, HARMONICS, DRIVE ENV) */
        ps_value(i, t);
        return;
    }
    if (KPQ(KP_PRESET)) {         /* (LOAF BREAKER, 0.253: ATTACK's PRESET: K1 the built-in kick, alone) */
        if (i == 0)
            kpre_text(t);
        return;
    }
    if (kick_easy() && ke_px(ke(i))) {  /* (SCULPT: the EXPERT page's own K1) */
        uint8_t kp = ui.kpage;
        ui.kpage = ke_kpage(ke(i));
        if (ke(i) >= KE_EQL)
            ps_value(ke_ki(ke(i)), t);
        else
            kpx_value(0, t);
        ui.kpage = kp;
        return;
    }
    if (kick_easy() && ke_sk(ke(i))) {   /* (DIST, TONE: the knob functions' own) */
        const uint8_t *s = KE_SK[ke(i) - KE_SCREAM];
        if (s[0] == 0xFFu)
            wr_value(0, t);
        else
            selk_value(s[0], s[1], t);
        return;
    }
    if (kick_easy() && ke(i) != KE_PRESET) {   /* (BEGINNER's pages) */
        uint32_t e = ke(i);
        switch (e) {
        case KE_DISTO:
            kick_hc_text(k, 1, t);
            break;
        case KE_SUBDRV:
            if (k->l[KL_SUB].fx != KFX_DRIVE)
                text_cat(t, "OFF");
            else
                pct_text(k->l[KL_SUB].fa, t);
            break;
        case KE_DRIVE:
            pct_text(k->intensity, t);
            break;
        case KE_DROP:
            ks_text(KS_DROP, t);
            break;
        case KE_DTIME:
            ks_text(KS_TIME, t);
            break;
        case KE_TAIL:
            int_text((int32_t)(kick_decay_ms(KL_SUB, k->l[KL_SUB].decay) + 0.5f), t);
            text_cat(t, " MS");
            break;
        case KE_TMODE:
            text_cat(t, KTM_NAME[klab.cur.mode % KTM_N]);
            break;
        default:
            pct_text(k->l[(e - KE_LSUB) % KICK_LAYERS].level, t);
            break;
        }
        return;
    }
    if (klab_page()) {                   /* LOAF BREAKER: the LAB */
        klab_value(i, t);
        return;
    }
    if (kp_terror()) {                   /* the TERRORs */
        selk_value(kp_fn(), i, t);
        return;
    }
    if (kp_knobs()) {                    /* KNOBS, K SET */
        if (kick_knob_name(i)[0])
            selk_value(kn_fn(i), kn_i(i), t);
        return;
    }
    if (KPQ(KP_CMORPH)) {         /* CLEAN MORPH */
        if (i < 3)
            selk_value(cm_fn(i), cm_i(i), t);
        return;
    }
    if (KPQ(KP_STYLE)) {          /* STYLE: each knob's function */
        text_cat(t, sk_short(selk_fn((uint32_t)i)));
        return;
    }
    if (ui.kpage >= KP_SYN1 && ui.kpage <= KP_BASS) {   /* SYNTH, SYNTH + (LOAF BREAKER: and BASS) */
        ks_value(i, t);
        return;
    }
    switch (ui.kpage) {
    case KP_MIX: if (KCUT(KP_MIX)) break;
        pct_text(k->l[i].level, t);
        break;
    case KP_LAYER: if (KCUT(KP_LAYER)) break;
        if (i == 1)
            hz_text(kick_pitch_hz(ui.klayer, l->pitch), t);
        else if (i == 2) {
            int_text((int32_t)(kick_decay_ms(ui.klayer, l->decay) + 0.5f), t);
            text_cat(t, " MS");
        } else
            pct_text(i == 0 ? l->level : l->tone, t);
        break;
    case KP_FX: if (KCUT(KP_FX)) break;
        if (i == 0)
            text_cat(t, KICK_FX_NAME[l->fx % KICK_FX]);
        else if (!kick_knob_name(i)[0])
            ;
        else if (i == 3)
            pct_text(l->wet, t);
        else if (l->fx == KFX_CRUNCH && i == 1) {
            int_text((int32_t)kick_fx_bits(l->fa), t);
            text_cat(t, " BIT");
        } else if ((l->fx == KFX_FILTER || l->fx == KFX_RING) && i == 1)
            hz_text(kick_fx_hz(l->fx, l->fa), t);
        else
            pct_text(i == 1 ? l->fa : l->fb, t);
        break;
    case KP_MACRO: if (KCUT(KP_MACRO)) break;
        pct_text(i == 3 ? k->intensity : kick_macro_value(i), t);
        break;
    default:
        if (KCUT(KP_OUT)) break;
        if (kick_preset_knob(i))         /* (LOAF BREAKER: OUT's K4: the built-in kick) */
            kpre_text(t);
        else if (i == 0)
            pct_text(k->volume, t);
        else if (i <= 2)                 /* LOAF BREAKER: TERROR, TERROR 2 */
            kick_hc_text(k, i, t);
        break;
    }
}
/* LOAF BREAKER: a kick layer's effect remembered as it was left (pats.mem), each layer's each effect */
static void kfx_mem_put(uint32_t layer, const kick_layer_t *l)
{
    uint16_t *m;
    if (!l->fx || l->fx >= KICK_FX)
        return;
    m = pats.mem.kfx[layer % KICK_LAYERS][l->fx - 1u];
    m[0] = fxm_q(l->fa);
    m[1] = fxm_q(l->fb);
    m[2] = fxm_q(l->wet);
    pats.mem.kfx_ok |= (uint16_t)(1u << ((layer % KICK_LAYERS) * 4u + l->fx - 1u));
}
static int kfx_mem_get(uint32_t layer, kick_layer_t *l)
{
    const uint16_t *m;
    if (!l->fx || l->fx >= KICK_FX || !(pats.mem.kfx_ok >> ((layer % KICK_LAYERS) * 4u + l->fx - 1u) & 1u))
        return 0;
    m = pats.mem.kfx[layer % KICK_LAYERS][l->fx - 1u];
    l->fa = fxm_f(m[0]);
    l->fb = fxm_f(m[1]);
    l->wet = fxm_f(m[2]);
    return 1;
}
/* SEL clicked twice on EDIT KICK's FX part: the layer's effect back to its start (twice again within 4 s: undone) */
static struct { float fa, fb, wet; uint32_t t; uint8_t layer, fx; } kfx_undo;
static void kfx_reset(void)
{
    uint32_t ly = ui.klayer % KICK_LAYERS, now = plat_ms();
    kick_layer_t *l = &set.kick.l[ly];
    if (kfx_undo.t && now - kfx_undo.t < 4000u && kfx_undo.layer == ly && kfx_undo.fx == l->fx) {
        l->fa = kfx_undo.fa;
        l->fb = kfx_undo.fb;
        l->wet = kfx_undo.wet;
        kfx_undo.t = 0u;
        app_say(KICK_FX_NAME[l->fx % KICK_FX], "RESET UNDONE");
    } else {
        if (!l->fx) {
            app_say("KICK FX", "OFF");
            return;
        }
        kfx_undo.fa = l->fa;
        kfx_undo.fb = l->fb;
        kfx_undo.wet = l->wet;
        kfx_undo.layer = (uint8_t)ly;
        kfx_undo.fx = l->fx;
        kfx_undo.t = now | 1u;
        l->fa = l->fb = 0.5f;
        l->wet = 1.0f;
        pats.mem.kfx_ok &= (uint16_t)~(1u << (ly * 4u + l->fx - 1u));
        app_say(KICK_FX_NAME[l->fx % KICK_FX], "RESET (SEL+REC: UNDO)");
    }
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    changed_kick();
}
static void kick_knob_turn(int i, int32_t d)
{
#if LB_NOKICK                             /* (LOAF BREAKER BREAK: no kick menu) */
    (void)i; (void)d; return;
#endif
    kick_t *k = &set.kick;
    kick_layer_t *l = &k->l[ui.klayer % KICK_LAYERS];
    char t[16];
    if (LUALL_R && !lu_page())            /* (18 Dec 2026: another part's knob during MATCH ALL, the Studio's: MATCH ALL
                                          * stopped first, back on its kick, TOOLS' A/B and MUTATE with it) */
        lu_all_stop();
#if LB_KM2
    if (k2_id(i)) {                      /* (22 Dec 2026: MOTEUR 2's) */
        uint32_t id = k2_id(i);
        if (id >= K2_COL && id <= K2_H3)   /* (a mode's own knob on its page: the MOD key's switch back on, as PEQ's) */
            kpx_at(set.kslot)->xoff2 &= (uint8_t)~KO2_MOD;
        k2_turn(id, d);
        return;
    }
    k2_foc = 0u;                         /* (P: PRESET's own words) */
#endif
    if (KPQ(KP_PRESET) && i != 0)
        return;                          /* (ATTACK's PRESET: K1 alone) */
    co_touch(i);                         /* (10 Dec 2026: a stage the CPU page took out, on again) */
    if (kx2_page()) {                    /* (0.9.45: TOK, TAIL GATE) */
        kx2_turn(i, d);
        return;
    }
    if (kpx_page()) {                    /* (0.9.82: PRE EQ, PRE EQ +, SUB SPLIT) */
        kpx_turn(i, d);
        return;
    }
    if (wr_page()) {                     /* (2 Dec 2026: WRECK) */
        wr_turn(i, d);
        return;
    }
    if (me_page() || gl_page()) {        /* (19 Dec 2026: MID EQ, GLUE) */
        if (me_page() && i)              /* (20 Dec 2026: a band edited on its page, the MEQ key's switch back on, as PEQ) */
            kpx_at(set.kslot)->xoff2 &= (uint8_t)~KO2_MEQ;
        me_turn(i, d);
        return;
    }
    if (wv_page()) {                     /* (9 Dec 2026: WAVE) */
        wv_turn(i, d);
        return;
    }
    if (co_page()) {                     /* (10 Dec 2026: CPU) */
        co_turn(i, d);
        return;
    }
    if (lu_page()) {                     /* (17 Dec 2026: LEVEL) */
        lu_turn(i, d);
        return;
    }
    if (ps_page()) {                     /* (2 Dec 2026: POST L M H, MB DRIVE, HARMONICS, DRIVE ENV) */
        ps_turn(i, d);
        return;
    }
    if (kick_easy() && ke_px(ke(i))) {  /* (SCULPT: the EXPERT page's own K1, its say and its safety at OFF) */
        uint8_t kp = ui.kpage;
        ui.kpage = ke_kpage(ke(i));
        if (ke(i) >= KE_EQL)
            ps_turn(ke_ki(ke(i)), d);
        else
            kpx_turn(0, d);
        ui.kpage = kp;
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    }
    if (kick_easy() && ke_sk(ke(i))) {   /* (DIST, TONE: the knob functions' own turn, its say, its safety at OFF) */
        const uint8_t *s = KE_SK[ke(i) - KE_SCREAM];
        if (s[0] == 0xFFu) {
            char w[16];
            wr_turn(0, d);               /* (WRECK's type: from OFF, AMOUNT 50 %, MIX 100 %) */
            wr_value(0, w);
            app_say("WRECK", w);
        }
        else
            selk_turn(s[0], s[1], d);
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    }
    if (kick_easy() && ke(i) != KE_PRESET) {   /* (BEGINNER's pages) */
        char w[24];
        kick_layer_t *sub = &k->l[KL_SUB];
        uint32_t e = ke(i);
        switch (e) {
        case KE_DISTO:                   /* (OUT's K2: 2 % a detent) */
            KICK_TERROR(k) = (uint8_t)clamp((int32_t)KICK_TERROR(k) + d * 2, 0, 100);
            break;
        case KE_SUBDRV:                  /* (left to nothing: OFF; from OFF, right: on, from its least) */
            if (sub->fx != KFX_DRIVE) {
                if (d <= 0)
                    break;
                sub->fx = KFX_DRIVE;
                sub->fa = 0.0f;
                if (sub->wet < 0.05f)
                    sub->wet = 1.0f;
            }
            sub->fa = knob_f(sub->fa, d, 0.02f, 0.0f, 1.0f);
            if (d < 0 && sub->fa <= 0.0f)
                sub->fx = KFX_OFF;
            break;
        case KE_DRIVE:
            k->intensity = knob_f(k->intensity, d, 0.02f, 0.0f, 1.0f);
            break;
        case KE_DROP:
            ks_add(KS_DROP, d);
            break;
        case KE_DTIME:
            ks_add(KS_TIME, d);
            break;
        case KE_TAIL:
            sub->decay = knob_f(sub->decay, d, 0.02f, 0.0f, 1.0f);
            break;
        case KE_TMODE:                   /* (the LAB's TAIL MODE: CLASSIC, CLEAN, SPLIT, DIRTY, 0.9.71) */
            ktm_turn(&klab.cur, d);
            break;
        default: {
            kick_layer_t *l = &k->l[(e - KE_LSUB) % KICK_LAYERS];
            l->level = knob_f(l->level, d, 0.02f, 0.0f, 1.0f);
            break;
        }
        }
        kick_value(i, t);
        w[0] = 0;
        text_cat(w, "KICK ");
        text_cat(w, e == KE_DROP ? "PITCH DROP" : KE_NAME[e]);
        app_say(w, t);
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        changed_kick();
        return;
    }
    if (klab_page()) {                   /* LOAF BREAKER: the LAB */
        klab_turn(i, d);
        return;
    }
    if (kp_terror()) {                   /* the TERRORs */
        selk_turn(kp_fn(), i, d);
        return;
    }
    if (kp_knobs()) {                    /* KNOBS, K SET */
        if (kick_knob_name(i)[0])
            selk_turn(kn_fn(i), kn_i(i), d);
        return;
    }
    if (KPQ(KP_CMORPH)) {         /* CLEAN MORPH */
        if (i < 3)
            selk_turn(cm_fn(i), cm_i(i), d);
        return;
    }
    if (KPQ(KP_STYLE)) {          /* STYLE: K1-K4 each its own knob's function (PRESETS: a style) */
        selk_assign_k((uint32_t)i, d);
        return;
    }
    if (ui.kpage >= KP_SYN1 && ui.kpage <= KP_BASS) {   /* SYNTH, SYNTH + (LOAF BREAKER: and BASS) */
        char w[24];
        ks_turn(i, d);
        ks_value(i, t);
        w[0] = 0;
        text_cat(w, "KICK ");
        text_cat(w, KN_KICK[ui.kpage % KPAGES][i & 3]);
        app_say(w, t);
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        changed_kick();
        return;
    }
    if (kick_preset_knob(i)) {           /* the whole kick: every layer, its effects, INTENSITY (the kick selected,
                                          * KICK 1-10: its memory takes it); the volume and the steps kept */
        uint32_t pos = kpre_pos(ui.kpreset);
        int cp = ui.kpreset >= KICK_PRESETS;
        if (ui.kpreset == KICK_PRESET_DISTORTO && d < 0)   /* (a kick saved from DISTORTO: back to INDUSTRIAL) */
            pos++;
        ui.kpreset = (uint8_t)kpre_at(pos + (d > 0 ? 1u : KPRE_N - 1u));
        if (ui.kpreset < KICK_PRESETS) {
            uint32_t j;
            if (cp) {                    /* (24 Dec 2026: from a COPY K n: the kick as it starts first; that kick's KICK EQ
                                          * (its LEVEL, frequencies), FX1, FX2, CLEAN SUB, BASS, MORPH and switches stayed
                                          * under the built-in's name) */
                kick_fresh();
            }
#if LB_KM2
            mk_home();                   /* (22 Dec 2026: MAKE: from its own; this preset its OWN now) */
#endif
            kick_preset(k, ui.kpreset);
            for (j = 0; j < KS_N; j++)   /* (LOAF BREAKER: its SYNTH back to as it always was too) */
                set.ksyn[j] = 0;
            memset(&klab.cur, 0, sizeof klab.cur);   /* (and its KICK LAB off) */
            memset(kx2_at(set.kslot), 0, sizeof(kick_x2_t));   /* (0.9.45: its TOK and TAIL GATE off, as the LAB) */
            memset(kpx_at(set.kslot), 0, sizeof(kick_px_t));   /* (0.9.82: its PRE EQ and SUB SPLIT off) */
            memset(&set2.kwr[set.kslot % KICK_MEMS], 0, sizeof(kick_wr_t));   /* (2 Dec 2026: its WRECK off) */
            memset(kwv_at(set.kslot), 0, sizeof(kick_wv_t));   /* (9 Dec 2026: its WAVE off) */
            memset(kme_at(set.kslot), 0, sizeof(kick_me_t));   /* (19 Dec 2026: its MID EQ, GLUE off) */
#if LB_KM2
            memset(k2_at(set.kslot), 0, sizeof(kick_src_t));   /* (22 Dec 2026: its modes off, MOTEUR 2) */
#endif
            memset(&set2.kps[set.kslot % KICK_MEMS], 0, sizeof(kick_ps_t));   /* (its POST stages too) */
#if LB_AG
            ag_made(ui.kpreset);
#endif
            klab.cur.pre = (uint8_t)(ui.kpreset + 1u);   /* (the PRESET it shows, as its memory's, 0.9.2) */
            kpre_extra(ui.kpreset);
            if (KICK_TERROR(k))          /* (0.9.40, FLEXOR: a preset made with its DISTO sounds with it: the DST
                                          * switch on again; its SUB DRIVE, the SUB layer's effect, is the preset's) */
                set.selk_hi &= (uint8_t)~16u;
            if (k->intensity > 0.005f)   /* (0.9.43: and with its DRIVE: DRV on again) */
                set.selk_hi &= (uint8_t)~32u;
            if (k->l[KL_SUB].fx != KFX_OFF)   /* (0.9.43: and with its SUB FX: SUB on again) */
                set.selk_hi &= (uint8_t)~64u;
        } else {                         /* (COPY KICK n: that memory's, if it is another) */
            uint32_t n = (ui.kpreset - KICK_PRESETS) % KICK_MEMS, j;
            float vol = k->volume;
            kick_value(i, t);
            if (n == set.kslot % KICK_MEMS) {
                app_say(t, "(THIS ONE)");
                ui.redraw |= RG_FOOT;
                return;
            }
            (void)vol;
            (void)j;
            kick_copy_from(n);           /* (29 Nov 2026, FLEXOR: "si je copie le kick 12 et que j'ai des paramètres de
                                          * subsplit et de pré-EQ ... ils ne reviennent pas": SEL + ARP's whole copy,
                                          * its PRE EQ, SUB SPLIT, TOK and TAIL GATE with the rest; COPY K left them) */
            app_say(t, "ON THIS KICK");
            ui.redraw |= RG_BLOCKS | RG_FOOT;
            changed_kick();
            return;
        }
        kick_value(i, t);
        app_say("KICK PRESET", t);
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        changed_kick();
        return;
    }
    switch (ui.kpage) {
    case KP_MIX: if (KCUT(KP_MIX)) break;
        k->l[i].level = knob_f(k->l[i].level, d, 0.02f, 0.0f, 1.0f);
        break;
    case KP_LAYER: if (KCUT(KP_LAYER)) break; {
        float *p = i == 0 ? &l->level : i == 1 ? &l->pitch : i == 2 ? &l->decay : &l->tone;
        *p = knob_f(*p, d, i == 1 ? 0.01f : 0.02f, 0.0f, 1.0f);
        break;
    }
    case KP_FX: if (KCUT(KP_FX)) break;
        if (i == 0) {                    /* (LOAF BREAKER: the effect left remembered, the new one as left) */
            uint32_t f = (uint32_t)clamp((int32_t)l->fx + (d > 0 ? 1 : -1), 0, KICK_FX - 1);
            if (f == l->fx)
                break;
            kfx_mem_put(ui.klayer % KICK_LAYERS, l);
            l->fx = (uint8_t)f;
            if (!kfx_mem_get(ui.klayer % KICK_LAYERS, l)) {
                l->fa = l->fb = 0.5f;    /* (kick_preset's) */
                l->wet = 1.0f;
            }
        } else if (kick_knob_name(i)[0]) {
            float *p = i == 1 ? &l->fa : i == 2 ? &l->fb : &l->wet;
            *p = knob_f(*p, d, 0.02f, 0.0f, 1.0f);
        } else
            return;                      /* (an empty knob) */
        break;
    case KP_MACRO: if (KCUT(KP_MACRO)) break;
        if (i == 3)
            k->intensity = knob_f(k->intensity, d, 0.02f, 0.0f, 1.0f);
        else {
            uint32_t j;
            for (j = 0; j < KM_N; j++)
                *kick_macro(i, j) = knob_f(*kick_macro(i, j), d, 0.02f, 0.0f, 1.0f);
        }
        break;
    default:
        if (KCUT(KP_OUT)) break;
        if (i == 0)
            k->volume = knob_f(k->volume, d, 0.02f, 0.0f, 1.0f);
        else if (i <= 2) {               /* LOAF BREAKER: TERROR, TERROR 2, 2 % a detent */
            uint8_t *p = kick_hc(k, i);
#if LB_KM2                                /* (22 Dec 2026, FLEXOR: SCREAM to 60, as its own page) */
            *p = (uint8_t)clamp((int32_t)*p + d * 2, 0, i == 2 && *p <= 60u ? 60 : i == 2 ? *p : 100);
            if (i == 2)
                k2_scream();
#else
            *p = (uint8_t)clamp((int32_t)*p + d * 2, 0, 100);
#endif
        } else
            return;
        break;
    }
    kick_value(i, t);
    if (KPQ(KP_LAYER) || (KPQ(KP_FX) && i)) {   /* "GRIT  DECAY 240 MS" */
        char w[24];
        w[0] = 0;
        text_cat(w, kick_knob_name(i));
        text_cat(w, " ");
        text_cat(w, t);
        app_say(KICK_LAYER_NAME[ui.klayer % KICK_LAYERS], w);
    } else
        app_say(kick_knob_name(i), t);
    ui.redraw |= RG_BLOCKS;
    changed_kick();
}

/* the KICK page's strip: the kick's shape and its layers' levels; then its 16 steps (the one playing outlined),
 * what the page edits and where the kick goes */

/* EDIT's lower strip: the drums side by side (LOAF BREAKER: the clap too), each its own waveform (one hit, worked out
 * again when its sound changes), the one edited outlined, lit on its hits */
#define DW 36u                           /* a drum's waveform: its columns */
static uint32_t sig_of(const void *p, uint32_t n)
{
    uint32_t i, h = 2166136261u;
    for (i = 0; i < n; i++)
        h = (h ^ ((const uint8_t *)p)[i]) * 16777619u;
    return h;
}

/* the kick's page (EDIT): as the snare's and the hat's: its part's four settings as bars (lit), and under them the
 * four layers' levels (the one the part edits lit, amber with an effect on); then the three drums */
static float kick_knob_f(int i)          /* the part's knob i, 0..1 (as its bar) */
{
#if LB_NOKICK                             /* (LOAF BREAKER BREAK: no kick menu) */
    (void)i; return 0.0f;
#endif
    const kick_t *k = &set.kick;
    const kick_layer_t *l = &k->l[ui.klayer % KICK_LAYERS];
#if LB_KM2
    if (k2_id(i))                        /* (22 Dec 2026: MOTEUR 2's) */
        return k2_norm(k2_id(i));
#endif
    if (kx2_page())                      /* (0.9.45: TOK, TAIL GATE) */
        return kx2_norm(i);
    if (kpx_page())                      /* (0.9.82: PRE EQ, PRE EQ +, SUB SPLIT) */
        return kpx_norm(i);
    if (wr_page())                       /* (2 Dec 2026: WRECK) */
        return wr_norm(i);
    if (me_page() || gl_page())          /* (19 Dec 2026: MID EQ, GLUE) */
        return me_norm(i);
    if (wv_page())                       /* (9 Dec 2026: WAVE) */
        return wv_norm(i);
    if (co_page())                       /* (10 Dec 2026: CPU) */
        return co_norm(i);
    if (lu_page())                       /* (17 Dec 2026: LEVEL) */
        return lu_norm(i);
    if (ps_page())
        return ps_norm(i);
    if (kick_easy() && ke_px(ke(i))) {
        uint8_t kp = ui.kpage;
        float v;
        ui.kpage = ke_kpage(ke(i));
        v = ke(i) >= KE_EQL ? ps_norm(ke_ki(ke(i))) : kpx_norm(0);
        ui.kpage = kp;
        return v;
    }
    if (kick_easy() && ke_sk(ke(i))) {
        const uint8_t *s = KE_SK[ke(i) - KE_SCREAM];
        return s[0] == 0xFFu ? -1.0f : sk_norm(s[0], s[1]);
    }
    if (kick_easy() && ke(i) != KE_PRESET) {   /* (BEGINNER's pages) */
        uint32_t e = ke(i);
        switch (e) {
        case KE_DISTO:
            return (float)KICK_TERROR(k) * 0.01f;
        case KE_SUBDRV:
            return k->l[KL_SUB].fx == KFX_DRIVE ? k->l[KL_SUB].fa : 0.0f;
        case KE_DRIVE:
            return k->intensity;
        case KE_DROP:
            return ks_normj(KS_DROP);
        case KE_DTIME:
            return ks_normj(KS_TIME);
        case KE_TAIL:
            return k->l[KL_SUB].decay;
        case KE_TMODE:
            return (float)(klab.cur.mode % KTM_N) * (1.0f / (float)(KTM_N - 1u));
        default:
            return k->l[(e - KE_LSUB) % KICK_LAYERS].level;
        }
    }
    switch (ui.kpage) {
    case KP_MIX: if (KCUT(KP_MIX)) break;
        return k->l[i].level;
    case KP_LAYER: if (KCUT(KP_LAYER)) break;
        return i == 0 ? l->level : i == 1 ? l->pitch : i == 2 ? l->decay : l->tone;
    case KP_FX: if (KCUT(KP_FX)) break;
        return i == 0 ? (float)l->fx / (float)(KICK_FX - 1) : i == 1 ? l->fa : i == 2 ? l->fb : l->wet;
    case KP_MACRO: if (KCUT(KP_MACRO)) break;
        return i == 3 ? k->intensity : kick_macro_value(i);
    case KP_TERROR: if (KCUT(KP_TERROR)) break;
    case KP_TMORE: if (KCUT(KP_TMORE)) break;
    case KP_TERROR2: if (KCUT(KP_TERROR2)) break;
        return sk_norm(kp_fn(), i);
    case KP_SYN1: if (KCUT(KP_SYN1)) break;
    case KP_SYN2: if (KCUT(KP_SYN2)) break;
    case KP_BASS: if (KCUT(KP_BASS)) break;
        return ks_norm(i);
    case KP_KNOBS: if (KCUT(KP_KNOBS)) break;
    case KP_KSET: if (KCUT(KP_KSET)) break;
        return sk_norm(kn_fn(i), kn_i(i));
    case KP_CMORPH: if (KCUT(KP_CMORPH)) break;
        return i < 3 ? sk_norm(cm_fn(i), cm_i(i)) : 0.0f;
    case KP_STYLE: if (KCUT(KP_STYLE)) break;                       /* (STYLE: how far each knob's function is turned, SEL + it live) */
        return sk_norm(selk_fn((uint32_t)i), 0);
    case KP_TAIL: if (KCUT(KP_TAIL)) break;
    case KP_TAIL2: if (KCUT(KP_TAIL2)) break;
    case KP_STACK: if (KCUT(KP_STACK)) break;
    case KP_TOOLS: if (KCUT(KP_TOOLS)) break;
        return klab_norm(i);
    default:
        return i == 0 ? k->volume : i <= 2 ? (float)*kick_hc((kick_t *)k, i) * 0.01f :
               (float)kpre_pos(ui.kpreset) / (float)(KPRE_N - 1u);   /* (OUT K4: the preset, the copies) */
    }
    return 0.0f;                         /* (a page that is gone) */
}
#if LB_KM2
/* (22 Dec 2026, FLEXOR, of the knobs' useful travels: "ça permettra d'être plus précis et de moins s'éparpiller"): a knob
 * whose ends do nothing, or only spoil the kick, stops where it still serves (measured on his kick 12 and the built-ins,
 * KICK LAB's audit): lo .. hi in hundredths of its whole travel. A turn that would go past does nothing; a value saved
 * past it stays, and comes back in; its bar is that travel, its value as ever. DISTO, X FREQ, GLUE and the EQs keep
 * theirs whole (his answers); SCREAM ends at 60 (his too), SCREECH too (selk.c selk_turn, wherever they are turned) */
typedef struct { uint8_t pg, i, lo, hi; } k2_rg_t;
#define K2_LAYER(l) (0x80u | (l))        /* (the page of layer l) */
static const k2_rg_t K2_RG[] = {
    {K2_LAYER(KL_SUB), 1u, 0u, 70u},     /* PITCH: to 65 Hz (a tom past it; TUNE goes on) */
    {K2_LAYER(KL_PUNCH), 2u, 20u, 100u}, /* DECAY: from 35 ms */
    {K2_LAYER(KL_GRIT), 2u, 30u, 85u},   /* DECAY: 90 .. 584 ms */
    {KP_SYN1, 1u, 0u, 75u},              /* DROP's TIME: to 240 ms */
    {KP_STACK, 1u, 0u, 70u},             /* STACK's CROSS: to 108 ms */
    {KP_TAIL2, 1u, 30u, 100u},           /* the filter's TIME: from 55 ms */
    {KP_GATE, 1u, 25u, 90u},             /* the gate's LENGTH */
    {KP_GATE, 2u, 0u, 26u},              /* its FADE IN: to 275 ms */
    {KP_DENV, 2u, 50u, 100u}};           /* DRIVE ENV's TIME: from 100 ms */
static const k2_rg_t *k2_rg(int i)
{
    uint32_t j, pg = KPQ(KP_LAYER) ? K2_LAYER(ui.klayer) : ui.kpage;
    if (!kick_easy() && !k2_id(i))
        for (j = 0; j < sizeof K2_RG / sizeof K2_RG[0]; j++)
            if (K2_RG[j].pg == pg && K2_RG[j].i == (uint32_t)i)
                return &K2_RG[j];
    return 0;
}
static void k2_knob_turn(int i, int32_t d)   /* (a detent at a time: the Studio's slider sends its whole way at once) */
{
    const k2_rg_t *r = k2_rg(i);
    int32_t s = !r ? d : d < 0 ? -1 : 1;
    for (; d; d -= s) {
        float a = r ? kick_knob_f(i) * 100.0f : 0.0f, b;
        kick_knob_turn(i, s);
        b = r ? kick_knob_f(i) * 100.0f : 0.0f;
        if (r && ((b > (float)r->hi + 0.4f && b > a) || (b < (float)r->lo - 0.4f && b < a))) {
            kick_knob_turn(i, -s);
            break;
        }
    }
}
static float k2_knob_f(int i)
{
    const k2_rg_t *r = k2_rg(i);
    float v = kick_knob_f(i);
    return r ? brk_clampf((v * 100.0f - (float)r->lo) / (float)(r->hi - r->lo), 0.0f, 1.0f) : v;
}
#define kick_knob_turn k2_knob_turn
#define kick_knob_f k2_knob_f
#endif
/* LOAF BREAKER: the KICK menu's picture (y 44..143, no waveform of the break above it): the kick as it sounds, its
 * hit over 250 ms drawn large (its wave over its level), the SUB's pitch falling across it (amber: from where its DROP starts to its
 * note), its memory, its note and the layers' levels; under it (y 144..191) the part's four knobs as cards, their
 * values large */
#define KV_W 232u
/* (0.9.82, FLEXOR: "priorité à la forme d'onde et aux visuels ludiques", "n'affiche pas les effets des black keys",
 * "remplacer la ligne de knob du bas par les carrés et du coup leur donner un peu plus de place": on the KICK menu
 * and the drums' big view the cards are the foot (main.c draw_foot, edit_page), 48 rows from y 192; the picture
 * 148 rows (100 before), down to them) */
#define KV_PH 148u                       /* the picture's rows, y 44 .. 191 */
#define KV_CARDS 48u                     /* the cards' rows, y 192 .. 239: the foot's */
#define KV_MID 72                        /* its middle */
#define KV_AMP 52                        /* the wave's height each way (29 before) */
#define KV_BOT (KV_MID + KV_AMP)         /* its foot: the parts' tabs under it */
/* (the picture's time: a quarter of a second; LOAF BREAKER: the RGB view half a second, the tail's fall in it; GLO
 * EFFECTS K4 KICK VIEW on PART: CLICK's 50 ms, PUNCH's and STACK's 150, the TAIL section's whole second) */
static uint32_t kv_ms(void)
{
    if (ez_idx())                        /* (LOAF BREAKER: EDIT ZOOM, SYSTEM › EFFECTS: the time chosen, every part) */
        return EZ_MS[ez_idx()];
#if LB_KM2
    if (k2_close())
        return 150u;
#endif
    if (set.kfocus) {
        if ((KPQ(KP_LAYER) || KPQ(KP_FX)) && ui.klayer == KL_CLICK)
            return 50u;
        if (((KPQ(KP_LAYER) || KPQ(KP_FX)) && ui.klayer == KL_PUNCH) || KPQ(KP_STACK))
            return 150u;
        if (KPQ(KP_TAIL) || KPQ(KP_TAIL2) || KPQ(KP_BASS) || KPQ(KP_CMORPH))
            return 1000u;
    }
    return KVIEW_R == 0u ? 500u : 250u;
}
#define KV_MS kv_ms()
/* the kick the picture draws: the one playing, or (KICK VIEW PART) on a layer's page that layer alone, on STACK its
 * attack's kick */
static void kv_kick(kick_t *k)
{
    uint32_t i;
    *k = set.kick;
    if (!set.kfocus)
        return;
#if LB_KM2                               /* (22 Dec 2026: PUNCH's or the HIT's mode is in the whole kick, not in a layer) */
    if ((KPQ(KP_LAYER) && ui.klayer != KL_SUB && k2_words()))
        return;
#endif
    if (KPQ(KP_LAYER) || KPQ(KP_FX)) {
        for (i = 0; i < KICK_LAYERS; i++)
            if (i != ui.klayer % KICK_LAYERS)
                k->l[i].level = 0.0f;
    } else if (KPQ(KP_STACK) && klab.cur.src)
        *k = (*kmem_at((klab.cur.src - 1u) % KICK_MEMS));
}
static uint32_t kv_part_sig(void)        /* (what the picture shows, for its redraw) */
{
    return (set.kfocus ? (uint32_t)ui.kpage * 8u + ui.klayer + 1u + (uint32_t)klab.cur.src * 99991u : 0u) + kv_ms() * 64u;
}
static uint8_t kv_px[KV_W];              /* the hit's level, column by column */
static int8_t kv_wave[KV_W];             /* and its wave (the pitch falling: the cycles stretching) */
static uint8_t kv_rgb[KV_W][4];          /* LOAF BREAKER: or its lows, mids, highs and peak (the RGB view) */
static uint32_t kv_sig;
/* (0.9.83, FLEXOR: "optimiser tout ça à tout prix": the picture worked out a slice at a time, kick.c kick_pic_*, into
 * these, then copied over the one shown: the old one stays until the new is whole, the frames short meanwhile) */
static uint8_t kv_rgb_n[KV_W][4] PLAT_POOL, kv_px_n[KV_W] PLAT_POOL;
static int8_t kv_wave_n[KV_W] PLAT_POOL;
#if LB_KM2
static uint8_t kv_hz_n[KV_W] PLAT_POOL, kv_hz[KV_W] PLAT_POOL;   /* (22 Dec 2026, MOTEUR 2: the note as it really falls) */
#endif
static uint32_t kv_job_sig;
static uint8_t kv_job, kv_job_view;      /* (a picture being worked out; its view) */
#define KV_BUDGET_MS 3u                  /* (a frame's share of it, at most: the knobs and the tabs answered first) */
/* (18 Dec 2026) LEVEL's measure a slice a frame (lu_run, from kv_poll, as the pictures; the host: whole in a frame,
 * plat_ms standing still, but for lu_hstep), playing or not: its job and its voice in brk_pic_mem (the pictures' words:
 * one of the three at a time; a picture begun cancels it, lu_cancel, it cancels theirs as it begins, and waits while
 * one shown is worked out), its RUMBLE's line (up to 4,096 samples, cleared as it begins) in memory idle meanwhile:
 * brk_pic_mem's rest and the pictures' own (kv_*_n), then as far as it needs lb_bu_buf (the parked group's, a
 * restore's: not while a group is parked, given back as one is, lu_free_bu) and the view not shown's (kv_px / kv_wave
 * under the RGB view, kv_rgb under the WAVE view; cleared after). The kick hashed each frame: changed, measured from
 * its start; the same, the same samples whatever the frames (kick.c kick_hear) */
#if !LB_AG
typedef struct {
    uint32_t sig, n, i, k;               /* the kick measured (lu_hash); the beat's samples; how far; the second beat */
#if LB_KM2
    float e, st[13];                     /* (MOTEUR 2: dirt: and LAST's) */
#else
    float e, st[10];                     /* the beat's energy so far; the KICK EQ's and the K weighting's states */
#endif
} lu_job_t;
#define LU_JOB (((uint32_t)sizeof(lu_job_t) + 7u) & ~7u)
#endif
static uint8_t pw_job;                   /* (perc.c: the drums' picture, in the same words) */
static uint32_t pw_sig;
#if !LB_AG
#ifdef PLAT_HOST
static uint32_t lu_hstep, lu_begun, lu_clash, lu_need, lu_freed;   /* (the host: at most lu_hstep slices of 128
                                          * samples a frame, 0 no limit; the measures begun; the frames a picture's work
                                          * and the measure were in brk_pic_mem at once, 0 ever; the RUMBLE's line last
                                          * asked for, samples; the measures dropped for lb_bu_buf: the scenarios') */
#endif
static lu_job_t *lu_job(void)
{
    uint32_t b;
    return (lu_job_t *)kick_hear_room(&b);
}
static void lu_piece(kick_line_t *ln, void *p, uint32_t bytes)   /* (bytes at p, a piece of the line: int16_t aligned) */
{
    uintptr_t a = (uintptr_t)p;
    if (a & 1u) {
        a++;
        bytes = bytes ? bytes - 1u : 0u;
    }
    if (ln->np < KICK_LN_N && bytes >= 2u) {
        ln->p[ln->np] = (int16_t *)a;
        ln->n[ln->np++] = (uint16_t)(bytes >> 1);
    }
}
static uint32_t lu_have(const kick_line_t *ln)
{
    uint32_t j, n = 0u;
    for (j = 0; j < ln->np; j++)
        n += ln->n[j];
    return n;
}
static uint32_t lu_line(kick_line_t *ln, uint32_t need, uint32_t take)   /* (its RUMBLE's line in pieces, need samples:
                                          * brk_pic_mem's rest, the pictures' own, then of take's LU_BU, LU_VR or LU_VW
                                          * what it needs, in that order. Returns those taken | LU_ON; 0: too short) */
{
    uint32_t b, f = LU_ON;
    uint8_t *r = (uint8_t *)kick_hear_room(&b);
    ln->np = 0u;
    lu_piece(ln, r + LU_JOB, b > LU_JOB ? b - LU_JOB : 0u);
    lu_piece(ln, kv_rgb_n, sizeof kv_rgb_n);
    lu_piece(ln, kv_px_n, sizeof kv_px_n);
    lu_piece(ln, kv_wave_n, sizeof kv_wave_n);
    if (lu_have(ln) < need && (take & LU_BU)) {
        lu_piece(ln, lb_bu_buf, sizeof lb_bu_buf);
        f |= LU_BU;
    }
    if (lu_have(ln) < need && (take & LU_VR)) {
        lu_piece(ln, kv_rgb, sizeof kv_rgb);
        f |= LU_VR;
    } else if (lu_have(ln) < need && (take & LU_VW)) {
        lu_piece(ln, kv_px, sizeof kv_px);
        lu_piece(ln, kv_wave, sizeof kv_wave);
        f |= LU_VW;
    }
    return lu_have(ln) >= need ? f : 0u;
}
static void lu_cancel(void)              /* (the measure going on dropped, or done: what it took of the views cleared) */
{
    if (lu_on & LU_VR) {
        memset(kv_rgb, 0, sizeof kv_rgb);
        kv_sig = 0u;                     /* (the pictures in it worked out again when shown) */
        pw_sig = 1u;
    }
    if (lu_on & LU_VW) {                 /* (the WAVE view's: worked out again as it is shown, KVIEW_R's turn) */
        memset(kv_px, 0, sizeof kv_px);
        memset(kv_wave, 0, sizeof kv_wave);
    }
    lu_on &= (uint8_t)~(LU_ON | LU_BU | LU_VW | LU_VR);
}
static void lu_free_bu(void)             /* (lb_bu_buf wanted: a group parked, a restore; the measure in it dropped) */
{
    if (lu_on & LU_BU) {
#ifdef PLAT_HOST
        lu_freed++;
#endif
        lu_cancel();
    }
}
static int lu_pic_busy(void)             /* (a picture shown being worked out: kv_poll's, pw_poll's) */
{
    return (kv_job && ui.page == PG_KICK && !KCLS_R && !kfq_page()) || (pw_job && ui.page == PG_PERC && PBIG_R);
}
static void lu_all_end(const char *a, const char *b)   /* (MATCH ALL over: back on the kick it began on, TOOLS' A/B as
                                          * it was: kick_mem_go with LUALL_R still set) */
{
    lu_cancel();
    kick_mem_go(lu_back);
    kick_apply();
    lu_all = 0u;
    if (a)
        app_say(a, b);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void lu_stop_say(uint32_t n)      /* (MATCH ALL stopped, n kicks done; main.c's input() says it again after a
                                          * press or a turn that left the page, as when it is left otherwise) */
{
    char t[24];
    t[0] = 0;
    int_text((int32_t)n, t);
    text_cat(t, " OF 20 KICKS DONE");
    app_say("MATCH ALL STOPPED", t);
}
static void lu_all_stop(void)            /* (18 Dec 2026: MATCH ALL stopped before its end: the page left, PLAY, SAVE, a
                                          * kick picked, any press or turn but LEVEL's own knobs, a Studio edit; the
                                          * kicks done keep their TRIM) */
{
    uint32_t n = LUALL_R;
    if (!n)
        return;
    lu_all_end(0, 0);
    lu_stop_say(n - 1u);
}
static void lu_done(void)                /* (the reading whole and this kick's: what it was asked for) */
{
    char t[24], u[8];
    int r;
    if (lu_on & LU_PEND) {
        lu_on &= (uint8_t)~LU_PEND;
        lu_say(lu_res());
    }
    if (!LUALL_R)
        return;
    r = lu_res();                        /* (MATCH ALL: this kick on the TARGET, then the next, measured from its start) */
    if (r == LU_VOL0) {                  /* (every kick's VOLUME: none to match) */
        lu_all_end("MATCH ALL", "KICK VOLUME AT 0");
        return;
    }
    lu_cnt = (uint16_t)(lu_cnt + (r == LU_SILENT ? 1u : r == LU_HIGH || r == LU_LOW ? 32u : 0u));
    if (LUALL_R < KICK_MEMS) {
        kick_mem_go(LUALL_R);
        kick_apply();
        lu_all++;
        t[0] = 0;
        text_cat(t, "KICK ");
        int_text(LUALL_R, u);
        text_cat(t, u);
        text_cat(t, " OF 20");
        app_say("MATCH ALL", t);
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    }
    if (!lu_cnt) {
        lu_all_end("MATCH ALL", "20 KICKS ON THE TARGET");
        return;
    }
    {                                    /* (18 Dec 2026: as it went: those silent, those whose TRIM is at a limit) */
        uint32_t sn = lu_cnt & 31u, ln = lu_cnt >> 5;
        char a[24];
        a[0] = 0;
        text_cat(a, "MATCH ALL: ");
        int_text((int32_t)(KICK_MEMS - sn - ln), u);
        text_cat(a, u);
        text_cat(a, " ON TARGET");
        t[0] = 0;
        if (sn) {
            int_text((int32_t)sn, u);
            text_cat(t, u);
            text_cat(t, ln ? " SILENT, " : " SILENT");
        }
        if (ln) {
            int_text((int32_t)ln, u);
            text_cat(t, u);
            text_cat(t, sn ? " AT LIMIT" : " TRIM AT LIMIT");
        }
        lu_all_end(a, t);
    }
}
static void lu_run(void)                 /* (each frame: the page's reading, a slice further; then what it is for) */
{
#if LB_NOKICK                             /* (LOAF BREAKER BREAK: no kick menu) */
    return;
#endif
    kick_hc_t hc;
    kick_line_t ln;
    lu_job_t *jb = lu_job();
    float b[128];
    uint32_t h, rl, need, t0 = plat_ms(), m, j, f;
    int shown = ui.page == PG_KICK && lu_page();
#ifdef PLAT_HOST
    uint32_t sl = 0u;
#endif
    if (!CUT_LUALL && (lu_on & LU_ASK)) {                /* (MATCH ALL asked: begun here, where the page is the FM-1's own) */
        lu_on &= (uint8_t)~LU_ASK;
        if (!shown && NOVICE)            /* (18 Dec 2026: the Studio's, the FM-1 in BEGINNER: no LEVEL on its KICK
                                          * menu, EXPERT first) */
            easy_no("MATCH ALL");
        else if (!shown)
            app_say("MATCH ALL", "OPEN LEVEL ON THE FM-1");
        else if (playing_now())
            app_say("MATCH ALL", "STOP FIRST");
        else if (lu_vol() <= -999)       /* (18 Dec 2026: every kick's VOLUME: none to match) */
            app_say("MATCH ALL", "KICK VOLUME AT 0");
        else {
            lu_cancel();
            lu_on &= (uint8_t)~LU_PEND;
            lu_back = (uint8_t)(set.kslot % KICK_MEMS);
            lu_cnt = 0u;
            lu_all = 1u;
            kick_mem_go(0u);
            kick_apply();
            app_say("MATCH ALL", "KICK 1 OF 20");
        }
        ui.redraw |= RG_BLOCKS | RG_FOOT;
    }
    if ((lu_on & LU_PEND) && !LUALL_R && set.kslot % KICK_MEMS != lu_back)
        lu_on &= (uint8_t)~LU_PEND;      /* (18 Dec 2026: MATCH asked, then another kick picked: not for this one) */
    if (LUALL_R) {                        /* (MATCH ALL: its kicks one after the other, the page shown, stopped) */
        if (!shown || playing_now() || set.kslot % KICK_MEMS != LUALL_R - 1u) {
            lu_all_stop();               /* (the page left, PLAY, the kick changed elsewhere: back on its kick) */
            return;
        }
    } else if (!shown && !(lu_on & LU_PEND)
#if LB_KM2                                /* (22 Dec 2026: P shown, the kick its own: how loud it is, for those MAKE makes) */
               && !(ui.page == PG_KICK && (KPQ(KP_MAKE) || KPQ(KP_PRESET) ||
                                           (kick_easy() && keasy_pg <= KEP_SOUND)) && mk_own_now())
#endif
              ) {   /* (MATCH asked headless, the Studio's: measured all the same) */
        lu_cancel();
        return;
    }
    h = lu_hash(&hc, &rl);
    need = rl & KICK_HEAR_RUM ? rl & ~KICK_HEAR_RUM : 0u;
#ifdef PLAT_HOST
    lu_need = need;
#endif
    if ((lu_on & LU_ON) && jb->sig != h)
        lu_cancel();                     /* (the kick changed meanwhile: from its start) */
    if (!(lu_on & LU_ON)) {
        if (h == lu_sig) {               /* (its reading this kick's) */
            lu_on &= (uint8_t)~(LU_OLD | LU_WAIT);
            lu_done();
            return;
        }
        lu_on |= LU_OLD;
        if (lu_pic_busy())
            return;
        f = lu_line(&ln, need, (park.on ? 0u : LU_BU) | (KVIEW_R ? LU_VR : LU_VW));
        if (!f) {
            lu_on |= LU_WAIT;
            return;
        }
        lu_on = (uint8_t)((lu_on & ~LU_WAIT) | f);
        kv_job = pw_job = 0u;            /* (their words its now: worked out again when shown) */
        for (j = 0; j < ln.np; j++)
            memset(ln.p[j], 0, (uint32_t)ln.n[j] * 2u);
        kick_hear_start(rl);
        memset(jb, 0, sizeof *jb);
        jb->sig = h;
        jb->n = lu_win();
#ifdef PLAT_HOST
        lu_begun++;
#endif
    } else
        (void)lu_line(&ln, need, lu_on);   /* (the same pieces, in the same order) */
#ifdef PLAT_HOST
    lu_clash += kv_job || pw_job;        /* (a picture begun without lu_cancel: its work over the measure's) */
#endif
    for (;;) {
        if (jb->i >= jb->n) {            /* (a beat whole; a RUMBLE: the second, its echoes fed by the first, as playing) */
            if (jb->k || !kick_hear_hit())
                break;
            jb->k = 1u;
            jb->i = 0u;
            jb->e = 0.0f;
            for (j = 0; j < (uint32_t)(sizeof jb->st / sizeof jb->st[0]); j++)
                jb->st[j] = 0.0f;
        }
        if (plat_ms() - t0 >= KV_BUDGET_MS)
            return;
#ifdef PLAT_HOST
        if (lu_hstep && sl++ >= lu_hstep)
            return;
#endif
        m = jb->n - jb->i < 128u ? jb->n - jb->i : 128u;
        kick_hear(&hc, b, m, &ln);
        brk_fx_kick_eq_on(b, m, jb->st);
#if LB_KM2
        {                                /* MOTEUR 2: dirt: GLUE's LAST */
            uint16_t o = 0u;
            kick_last_on(b, m, jb->st + 10, brk_fx_kick_eq_gain(), &o, jb->i == 0u);
        }
#endif
        jb->e += brk_fx_kweight(b, m, jb->st + 6);
        jb->i += m;
    }
    {                                    /* (whole: tenths of LUFS at VOLUME 1, no TRIM; -999 silent) */
        float e = jb->e / (float)jb->n;
        int32_t l = -999;
        if (e >= 1e-10f && e < 1e30f) {
            e = (-0.691f + 3.0103f * brk_log2f_c(e)) * 10.0f;
            l = (int32_t)(e < 0.0f ? e - 0.5f : e + 0.5f);
        }
        lu_l1 = (int16_t)l;
    }
    lu_sig = h;
    lu_cancel();
    lu_on &= (uint8_t)~LU_OLD;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    lu_done();
}
static void lu_poll(void)                /* (each frame, from kv_poll: the reading grey while measured, redrawn as it
                                          * goes so) */
{
#if LB_NOKICK                             /* (LOAF BREAKER BREAK: no kick menu) */
    return;
#endif
    uint32_t o = lu_on & (LU_OLD | LU_WAIT);
    lu_run();
    if ((lu_on & (LU_OLD | LU_WAIT)) != o)
        ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void lu_reset(void)               /* (app_ui_init: none going on, no reading: measured again when shown) */
{
    lu_cancel();
    memset(&lu_st, 0, sizeof lu_st);     /* (18 Dec 2026: lu_st as a whole, so the compiler keeps it one object) */
    lu_l1 = -999;
}
#endif
static void kick_chip(uint32_t p, char *t)   /* (LOAF BREAKER: a part's name at the picture's foot, short) */
{
    if (p >= KP_BASE + 11u && p <= KP_BASE + 14u) {   /* (K1 SET ..: "K1") */
        t[0] = 'K';
        t[1] = (char)('1' + (p - KP_BASE - 11u) % 4u);
        t[2] = 0;
        return;
    }
    if (p == KP_BASE + 15u) {
        text_cat(t, "MORPH");
        return;
    }
    {                                    /* (the long ones short: "SYNTH +" SYN+, "DISTO +" D+, EQ's BANDS, SHAPE;
                                          * a layer's effect S FX .. C FX, below) */
        static const uint8_t P[23] = {KP_BASE + 8u, KP_BASE + 5u, KP_BASE + 0u, KP_BASE + 1u, KP_BASE + 18u,
                                     KP_BASE + 2u, KP_BASE + 3u, KP_PART_GATE, KP_PART_PREQ, KP_PART_PREQ + 1u,
                                     KP_PART_PREQ + 2u, KP_BASE + 4u, KP_BASE + 6u, KP_PART_PREQ + 3u, KP_PART_WRK,
                                     KP_PART_PS, KP_PART_PS + 1u, KP_PART_PS + 2u, KP_PART_PS + 3u, KP_PART_PS + 4u,
                                     KP_PART_PS + 5u, KP_PART_WV, KP_PART_MEQ};
        static const char *const S[23] = {"SYN+", "D+", "EQ B", "EQ S", "TAIL+", "FX1", "FX2", "GATE", "PRE L", "PRE M",
                                          "XSUB", "DIST", "SCR", "PRE H", "WRK", "EQ L", "EQ M", "EQ H",
                                          "MB DRV", "HARM", "ENV", "WT", "MID EQ"};   /* (20 Dec 2026: ENV, D ENV until then, so DIST's fit
                                          * with room; MID EQ, between PRE and EQ in EQ: "MID" for a day, FLEXOR: "qu'il
                                          * soit noté mid EQ ... pour un souci de cohérence") */   /* (0.9.82, FLEXOR: DIST's ten, DISTO DIST, SCREAM
                                          * SCR) */   /* (FX's: 0.9.2;
                                          * TAIL GATE's, 0.9.45) */
        uint32_t j;
        for (j = 0; j < 23u; j++)
            if (p == P[j]) {
                text_cat(t, S[j]);
                return;
            }
    }
    if (p >= 1u && p < KP_BASE - 2u && ((p - 1u) & 1u)) {   /* (a layer's effect: "SFX" .. "CFX"; "S FX" until
                                          * 0.9.81, DIST's ten parts since) */
        char l[2] = {KICK_LAYER_NAME[(p - 1u) / 2u][0], 0};
        text_cat(t, l);
        text_cat(t, "FX");
        return;
    }
    kick_part_name(p, t);
}
/* LOAF BREAKER (0.205; 0.207 a bar; 0.9.2 its own, for the FX section's EQ and FX pages too): the section's parts in a
 * row at y, as the tabs: the whole width, the one open lit (BEGINNER: those it passes over dim); the tabs' letters if
 * they fit, else smaller. The section: the open part's */
static void ksect_row(int32_t y)
{
    uint32_t open = kick_part(), s = ui.ksect % KSECTS, n, j, w = 0u, extra, gap, pad = 8u, sp = 2u;
    const felucca_font_t *f = &FONT_T;
    int32_t cx = 4;
    char c[16];
    for (j = 0; j < KSECTS * 11u; j++)   /* (the section holding the open part: the EQ and FX pages' own, FX) */
        if (j % 11u < KSECT_N[j / 11u] && KSECT[j / 11u][j % 11u] == open) {
            s = j / 11u;
            break;
        }
    n = KSECT_N[s];
    gap = s == KS_EQ ? 2u : 0u;          /* (2 Dec 2026: EQ's PRE EQ and KICK EQ apart, a rule between; 20 Dec 2026: the
                                          * MID EQ between them, a rule each side) */
    {                                    /* (20 Dec 2026, FLEXOR: "c'est pas très lisible": DIST's ten went down to no
                                          * margin, text_fit then squeezed the letters together. Now the biggest that fits
                                          * with no letter squeezed: the small letters (XS) with room, a pixel between the
                                          * tabs, the tabs' letters (T); only past all that the margins taken in) */
        static const uint8_t TRY[5][3] = {{1u, 8u, 2u}, {1u, 4u, 2u}, {1u, 4u, 1u}, {1u, 3u, 1u}, {0u, 4u, 2u}};
        uint32_t t;
        for (t = 0; t < 7u; t++) {
            uint32_t big = t < 5u ? TRY[t][0] : 0u;
            pad = t < 5u ? TRY[t][1] : t == 5u ? 3u : 0u;
            sp = t < 5u ? TRY[t][2] : 1u;
            f = big ? &FONT_XS : &FONT_T;
            for (w = sp * (n - 1u) + 6u * gap, j = 0; j < n; j++) {
                c[0] = 0;
                kick_chip(KSECT[s][j], c);
                w += (uint32_t)text_w(f, c) + pad;
            }
            if (w <= KV_W)
                break;
        }
    }
    extra = w < KV_W ? KV_W - w : 0u;
    for (j = 0; j < n; j++) {
        uint32_t p = KSECT[s][j];
        int32_t tw, sw;
        if (gap && (j == KS_EQ_SPLIT || j == KS_EQ_SPLIT2)) {   /* (the PRE EQ's tabs, the MID EQ, then the KICK
                                          * EQ's: a rule in each gap) */
            cv_rect(cx + 2, y - 1, 2, 17, C_WHITE);
            cx += 6;
        }
        c[0] = 0;
        kick_chip(p, c);
        tw = text_w(f, c);
        sw = tw + (int32_t)pad + (int32_t)(extra / n) + (j < extra % n ? 1 : 0);   /* (the room shared) */
        cv_rect(cx, y, sw, 15, p == open ? C_HI : C_BLOCK);
        text_fit(f, cx, y, sw, 15, c, p == open ? C_BLACK : kp_hidden(p) ? C_DIM : C_GRAY, 0);   /* (15 Dec
                                          * 2026: centred on their own letters) */
        cx += sw + (int32_t)sp;
    }
}
/* LOAF BREAKER (0.9.82, FLEXOR: "des visuels plus marqués ... quelque chose de visible sur le XSUB (l'endroit où ça
 * cross)"): DIRT's PRE EQ and SUB SPLIT drawn in frequency, 20 Hz .. 12 kHz across, the kick's note marked under it.
 * PRE EQ: the three bells' curve, +-18 dB, each band's point (the lit ones on); SUB SPLIT: the lows kept clean (blue)
 * and the rest going into the drive and the DISTOs (red, rough), split at X FREQ (a white line, its Hz) */
#define KPX_OCT 9.2288f                  /* (log2(12000 / 20)) */
static float kpx_fx(int32_t i) { return 20.0f * brk_exp2f_c((float)i * (KPX_OCT / (float)KV_W)); }
static int32_t kpx_x(float f) { return 4 + (int32_t)(brk_log2f_c(f * (1.0f / 20.0f)) * ((float)KV_W / KPX_OCT) + 0.5f); }
static void kpx_picture(float hz, const kick_px_t *x, int post)   /* (2 Dec 2026: post, the POST EQ's) */
{
    static const uint16_t F[] = {50u, 100u, 200u, 500u, 1000u, 2000u, 5000u, 10000u};
    static const char *const FN[] = {"50", "100", "200", "500", "1K", "2K", "5K", "10K"};
    int32_t i, mx, py = 0;
    uint32_t j;
    char t[24], u[12];
    cv_oy += 14;                         /* (0.9.82: the picture taller, this one lower) */
    for (j = 0; j < 8u; j++) {           /* the grid, its frequencies under it */
        mx = kpx_x((float)F[j]);
        for (i = 18; i < 90; i += 3)
            cv_rect(mx, i, 1, 1, C_LINE);
        cv_text(mx - text_w(&FONT_XS, FN[j]) / 2, 91, &FONT_XS, FN[j], C_DIM);
    }
    mx = kpx_x(hz);                      /* the kick's note */
    cv_rect(mx - 2, 88, 5, 2, C_AMB);
    cv_rect(mx - 1, 86, 3, 2, C_AMB);
    if (KPN(KP_XSUB)) {           /* PRE L M H: the bells' curve; EQ L M H (post): the KICK EQ's, its shelves and
                                          * bell, its LEVEL with them */
        static const char BN[3] = {'L', 'M', 'H'};
        float A[3], Q[3], F0[3], G[3];
        for (j = 0; j < 3u; j++) {
            G[j] = post ? (set.keq[KEQ_G[j]] - 0.5f) * 24.0f : (float)x->eq_g[j];
            A[j] = brk_exp2f_c(G[j] * 0.0830482f);
            Q[j] = post ? keq_qv(j) : kpx_qv(x, j);
            F0[j] = post ? keq_hz(j) : kpx_hz(x, j);
        }
        for (i = 0; i < 232; i += 4)     /* (0 dB) */
            cv_rect(4 + i, 54, 2, 1, C_LINE);
        for (i = 0; i < (int32_t)KV_W; i++) {
            float f = kpx_fx(i), db = post ? (set.keq[7] - 0.5f) * 24.0f : 0.0f;
            int32_t y;
            for (j = 0; j < 3u; j++) {
                float w, w2, nu, de, a = A[j], aq;
                if (G[j] > -0.25f && G[j] < 0.25f)
                    continue;
                w = f / F0[j];
                w2 = w * w;
                aq = a * w2 / (Q[j] * Q[j]);
                if (post && j != 1u) {   /* (a shelf: |H|^2 = A^2 (A - w^2)^2 + A w^2 / Q^2 over (1 - A w^2)^2 + ..., the
                                          * high one the other way) */
                    float lo = (a - w2) * (a - w2) + aq, hi = (1.0f - a * w2) * (1.0f - a * w2) + aq;
                    nu = a * a * (j == 0u ? lo : hi);
                    de = j == 0u ? hi : lo;
                } else {
                    w2 = (1.0f - w * w) * (1.0f - w * w);
                    nu = w2 + (w * a / Q[j]) * (w * a / Q[j]);
                    de = w2 + (w / (a * Q[j])) * (w / (a * Q[j]));
                }
                db += 3.0103f * brk_log2f_c(nu / (de > 1e-9f ? de : 1e-9f));
            }
            y = 54 - (int32_t)(brk_clampf(db, -19.0f, 19.0f) * (32.0f / 18.0f));
            if (y != 54)
                cv_rect(4 + i, y < 54 ? y : 55, 1, y < 54 ? 54 - y : y - 54, MB_DIM[post ? 2 : 1]);
            if (i) {                     /* (2 px: marked) */
                cv_line(3 + i, py, 4 + i, y, MB_COL[post ? 2 : 1]);
                cv_line(3 + i, py + 1, 4 + i, y + 1, MB_COL[post ? 2 : 1]);
            }
            py = y;
        }
        for (j = 0; j < 3u; j++) {       /* each band's point, at its gain (the open one's lit) */
            int32_t by = 54 - (int32_t)(G[j] * (32.0f / 18.0f)), on = G[j] < -0.25f || G[j] > 0.25f;
            char b[2] = {BN[j], 0};
            mx = kpx_x(F0[j]);
            cv_rect(mx - 2, by - 2, 5, 5, on ? C_WHITE : C_GRAY);
            if (!on)
                cv_rect(mx - 1, by - 1, 3, 3, C_BLACK);
            cv_text(mx - 2, by < 40 ? by + 4 : by - 11, &FONT_XS, b, on ? C_WHITE : C_GRAY);
        }
        {
            const char *w = post ? (keq_flat ? "OFF: SYSTEM > SETUP K2" : "AFTER THE DISTO >") : "> INTO THE DISTO";
            cv_text(234 - text_w(&FONT_XS, w), 18, &FONT_XS, w, post ? (keq_flat ? C_AMB : MB_COL[2]) : MB_COL[1]);
            cv_text(6, 18, &FONT_XS, post ? "KICK EQ" : "PRE EQ", post ? MB_COL[2] : MB_COL[1]);
        }
        cv_oy -= 14;
        return;
    }
    if (!x->xo) {                        /* SUB SPLIT off: the whole kick into the dirt */
        for (i = 0; i < (int32_t)KV_W; i++)
            cv_rect(4 + i, 40 + ((i * 7) % 5), 1, 48 - ((i * 7) % 5), MB_DIM[0]);
        cv_text(10, 58, &FONT_XS, "OFF: ALL OF THE KICK INTO THE DIRT", C_GRAY);
        cv_oy -= 14;
        return;
    }
    {
        float fc = 40.0f + 5.0f * (float)(x->xo - 1u), lv = (float)(100 + 2 * (int32_t)x->sg) * 0.01f;
        for (i = 0; i < (int32_t)KV_W; i++) {   /* the LR4's two sides: the lows (by SUB LEVEL), the highs, rough */
            float r = kpx_fx(i) / fc, r4 = r * r * r * r, lo = 1.0f / (1.0f + r4), hi = r4 / (1.0f + r4);
            int32_t hh = (int32_t)(hi * 32.0f), hl = (int32_t)(lo * lv * 32.0f);   /* (100 %: 32 px) */
            if (hh > 0) {
                int32_t jag = hh > 3 ? ((i * 7) % 5) - 2 : 0;   /* (the dirt: a rough edge) */
                cv_rect(4 + i, 88 - hh - jag, 1, hh + jag, MB_DIM[0]);
                cv_rect(4 + i, 88 - hh - jag, 1, 1, MB_COL[0]);
            }
            if (hl > 0) {
                hl = hl > 46 ? 46 : hl;
                cv_rect(4 + i, 88 - hl, 1, hl, MB_DIM[2]);
                cv_rect(4 + i, 88 - hl, 1, 1, MB_COL[2]);
            }
        }
        t[0] = 0;                        /* the lows: clean or driven, their fall */
        if (x->sdrv) {
            text_cat(t, "SUB DIRT ");
            int_text(x->sdrv, u);
            text_cat(t, u);
            text_cat(t, "%");
        } else
            text_cat(t, "CLEAN SUB");
        cv_text(6, 22, &FONT_XS, t, MB_COL[2]);
        if (x->sdec) {
            t[0] = 0;
            text_cat(t, "DECAY ");
            kpx_value(3, u);
            text_cat(t, u);
            cv_text(6, 32, &FONT_XS, t, MB_COL[2]);
        }
        cv_text(234 - text_w(&FONT_XS, "> DRIVE + DISTO"), 22, &FONT_XS, "> DRIVE + DISTO", MB_COL[0]);
        mx = kpx_x(fc);                  /* where it crosses: a white line, its Hz in a box beside it */
        cv_rect(mx, 16, 2, 74, C_WHITE);
        t[0] = 0;
        text_cat(t, "X ");
        u[0] = 0;
        hz_text(fc, u);
        text_cat(t, u);
        i = mx + 4 + text_w(&FONT_XS, t) > 236 ? mx - 3 - text_w(&FONT_XS, t) : mx + 4;
        cv_rect(i - 1, 73, text_w(&FONT_XS, t) + 2, 10, C_WHITE);
        cv_text(i, 72, &FONT_XS, t, C_BLACK);
    }
    cv_oy -= 14;
}


/* (9 Dec 2026) WT (and D+): left, the curve the kick goes through at DISTO's drive (in across, out up; the clean line
 * dim, the attack's curve grey where SCAN moves it, the curve white; DISTO OFF: grey); right, the table's nine curves
 * three by three, the one heard framed amber where POSITION is (the next dim while between), the table's name over the
 * curve's */
static void wv_curve(int32_t x0, int32_t y0, int32_t w, int32_t h, uint32_t tb, float pos, float g, int col)
{
    int32_t i, py = 0;
    for (i = 0; i <= w; i++) {
        float u = ((float)i * 2.0f / (float)w - 1.0f) * g, z = brk_clampf(kick_wt_at(tb, pos, u), -1.0f, 1.0f);
        int32_t y = y0 + h / 2 - (int32_t)(z * (float)(h / 2));
        if (i)
            cv_line(x0 + i - 1, py, x0 + i, y, col);
        py = y;
    }
}
static void wv_picture(void)
{
    const kick_wv_t *w = kwv_at(set.kslot);
    const kick_t *k = &set.kick;
    uint32_t tb = dt_table(), p = dt_pos();
    float t = (float)(KICK_TERROR(k) > 100u ? 100u : KICK_TERROR(k)) * 0.01f;
    float g = brk_clampf((2.0f + 60.0f * t * t) * brk_exp2f_c((float)(int8_t)KICK_T_DRIVE(k) * 0.04f), 1.0f, 40.0f);
    float pos = (float)p * 0.1f;
    int on = KICK_TERROR(k) != 0u;
    int32_t i, j, sc = KICK_WV_ON(w) ? w->scan : 0;
    char tx[24];
    for (i = 0; i <= 100; i += 4) {      /* the curve: 100 x 100 at (8, 20) */
        cv_rect(8 + i, 70, 2, 1, C_LINE);
        cv_rect(58, 20 + i, 1, 2, C_LINE);
    }
    cv_rect(7, 19, 103, 1, C_LINE);
    cv_rect(7, 121, 103, 1, C_LINE);
    cv_rect(7, 19, 1, 103, C_LINE);
    cv_rect(109, 19, 1, 103, C_LINE);
    cv_line(8, 120, 108, 20, C_DIM);     /* (clean) */
    if (sc) {
        float pa = brk_clampf(pos + (float)sc * 0.1f, 0.0f, 8.0f);
        wv_curve(8, 20, 100, 100, tb, pa, g, C_GRAY);
        cv_text(12, 22, &FONT_XS, "ATTACK", C_GRAY);
    }
    wv_curve(8, 20, 100, 100, tb, pos, g, on ? C_WHITE : C_GRAY);
    if (!on)
        cv_text(12, 110, &FONT_XS, "DISTO OFF", C_GRAY);
    for (j = 0; j < (int32_t)KICK_WT_CURVES; j++) {   /* the table: 3 x 3, 30 x 22 each */
        int32_t x0 = 122 + (j % 3) * 38, y0 = 33 + (j / 3) * 24;
        int cur = j == (int32_t)(p / 10u), nx = j == (int32_t)(p / 10u) + 1 && p % 10u;
        int col = cur ? C_AMB : nx ? C_DIM : C_LINE;
        cv_rect(x0, y0, 34, 1, col);
        cv_rect(x0, y0 + 21, 34, 1, col);
        cv_rect(x0, y0, 1, 22, col);
        cv_rect(x0 + 33, y0, 1, 22, col);
        wv_curve(x0 + 1, y0 + 1, 32, 20, tb, (float)j, 2.0f, cur ? C_WHITE : C_GRAY);
    }
    cv_text(122, 20, &FONT_XS, WT_TNAME[tb], C_GRAY);
    if (sc) {                            /* (SCAN's start, over the grid: the attack's curve) */
        uint32_t ps = (uint32_t)clamp((int32_t)p + sc, 0, KICK_WV_POS) / 10u;
        int32_t x0 = 122 + (int32_t)(ps % 3u) * 38, y0 = 33 + (int32_t)(ps / 3u) * 24;
        cv_rect(x0 + 2, y0 + 2, 3, 3, C_GRAY);
    }
    tx[0] = 0;
    wv_pos_text(tb, (int32_t)p, tx);
    cv_text(234 - text_w(&FONT_B, tx), 108, &FONT_B, tx, on ? C_AMB : C_GRAY);
}


/* (10 Dec 2026) MORE's CPU, laid out on FONT_T's own boxes (12 rows a line, its letters on rows 2..10, the longest name
 * TAIL FILTER 47 px, the longest share <0.1% 25 px), nothing over anything (FLEXOR: "les choses se chevauchent ... fais
 * ça proprement"): under the title (FONT_B, down to row 17), the reading from y 18 (the kick's share of the CPU now, its
 * longest block, the whole render's; right, what the shares are of), a rule at 31; then two columns of eight cells, 12
 * rows each from y 33 (down to 129: the parts' tabs at KV_BOT + 6 = 130), a rule between them at x 119. A cell, 114 px:
 * the name from +3 (to +50 at most), the bar +53 .. +82 (the stage's part of the kick), the share right-aligned to +111
 * (from +86 at least). K1's cell filled (C_HI, its words black); dim: not used by this kick; OFF: switched off here */
#define CO_Y0 33
#define CO_RH 12
#define CO_BX 53
#define CO_BW 29
static void co_picture(void)
{
    uint16_t w[KICK_CO_N];
    uint32_t tot = kick_cost(w), m = co_mask(), j, live = co_now != 0u;
    char t[40];
    t[0] = 0;
    if (live) {
        char u[8];
        text_cat(t, "KICK ");
        co_tenths(co_now, t);
        text_cat(t, "  PEAK ");
        co_tenths(co_pk, t);
        text_cat(t, "  ALL ");
        int_text((int32_t)plat_cpu_pct(), u);
        text_cat(t, u);
        text_cat(t, "%");
    } else
        text_cat(t, "PLAY TO MEASURE THE KICK");
    cv_text(6, 18, &FONT_T, t, live ? C_WHITE : C_GRAY);
    t[0] = 0;
    text_cat(t, live ? "% OF THE CPU" : "% OF THE KICK");
    cv_text(234 - text_w(&FONT_T, t), 18, &FONT_T, t, C_AMB);
    cv_rect(4, 31, 232, 1, C_LINE);
    cv_rect(119, CO_Y0, 1, 8 * CO_RH, C_LINE);
    for (j = 0; j < KICK_CO_N; j++) {
        uint32_t s = CO_ORD[j], off = s != KICK_CO_VOICE && (m >> (s - 1u) & 1u), v, bw;
        int32_t x0 = j < 8u ? 4 : 122, y0 = CO_Y0 + (int32_t)(j % 8u) * CO_RH;
        int sel = j == co_sel % KICK_CO_N, used = w[s] != 0u;
        if (sel)
            cv_rect(x0, y0, 114, CO_RH, C_HI);
#if LB_HQ                                 /* (20 Dec 2026: HQ on, its stages say 2X) */
        cv_text(x0 + 3, y0, &FONT_T, hq_on() && used && !off && (s == KICK_CO_DISTO || s == KICK_CO_SCREAM ||
                s == KICK_CO_SCREECH) ? (s == KICK_CO_DISTO ? "DISTO 2X" : s == KICK_CO_SCREAM ? "SCREAM 2X" : "SCREECH 2X")
                : CO_NAME[s], sel ? C_BLACK : off ? C_GRAY : used ? C_WHITE : C_DIM);
#else
        cv_text(x0 + 3, y0, &FONT_T, CO_NAME[s], sel ? C_BLACK : off ? C_GRAY : used ? C_WHITE : C_DIM);
#endif
        t[0] = 0;
        if (off)
            text_cat(t, "OFF");
        else if (!used)
            text_cat(t, "-");
        else {
            v = live ? (uint32_t)co_now * w[s] / tot : w[s] * 1000u / tot;
            if (v)
                co_tenths(v, t);
            else
                text_cat(t, "<0.1%");
        }
        cv_text(x0 + 111 - text_w(&FONT_T, t), y0, &FONT_T, t, sel ? C_BLACK : off ? C_AMB : used ? C_WHITE : C_DIM);
        cv_rect(x0 + CO_BX, y0 + 6, CO_BW, 1, sel ? C_BLACK : C_LINE);   /* (the bar's track, its letters' middle) */
        bw = tot && used && !off ? (w[s] * CO_BW + tot / 2u) / tot : 0u;
        if (bw)
            cv_rect(x0 + CO_BX, y0 + 4, (int32_t)bw, 5, sel ? C_BLACK : w[s] * 5u >= tot ? C_AMB : C_HI);
    }
}
static void me_picture(float hz)         /* (19 Dec 2026) the MID EQ's four bells, as the PRE EQ's */
{
    static const uint16_t F[] = {50u, 100u, 200u, 500u, 1000u, 2000u, 5000u, 10000u};
    static const char *const FN[] = {"50", "100", "200", "500", "1K", "2K", "5K", "10K"};
    const kick_me_t *m = kme_at(set.kslot);
    int32_t i, mx, py = 0;
    uint32_t j;
    cv_oy += 14;
    for (j = 0; j < 8u; j++) {
        mx = kpx_x((float)F[j]);
        for (i = 18; i < 90; i += 3)
            cv_rect(mx, i, 1, 1, C_LINE);
        cv_text(mx - text_w(&FONT_XS, FN[j]) / 2, 91, &FONT_XS, FN[j], C_DIM);
    }
    mx = kpx_x(hz);                      /* the kick's note */
    cv_rect(mx - 2, 88, 5, 2, C_AMB);
    cv_rect(mx - 1, 86, 3, 2, C_AMB);
    for (i = 0; i < 232; i += 4)         /* (0 dB) */
        cv_rect(4 + i, 54, 2, 1, C_LINE);
    for (i = 0; i < (int32_t)KV_W; i++) {
        int32_t y = 54 - (int32_t)(brk_clampf(kick_me_db(m, -1, kpx_fx(i)), -19.0f, 19.0f) * (32.0f / 18.0f));
        if (y != 54)
            cv_rect(4 + i, y < 54 ? y : 55, 1, y < 54 ? 54 - y : y - 54, MB_DIM[0]);
        if (i) {
            cv_line(3 + i, py, 4 + i, y, MB_COL[0]);
            cv_line(3 + i, py + 1, 4 + i, y + 1, MB_COL[0]);
        }
        py = y;
    }
    for (j = 0; j < 4u; j++) {           /* each band's point at its gain, K1's band white */
        int32_t g = m->g[j], by = 54 - (int32_t)((float)(g < -18 ? -18 : g > 18 ? 18 : g) * (32.0f / 18.0f));
        int sel = j == (me_band & 3u);
        char b[2] = {(char)('1' + j), 0};
        mx = kpx_x(me_hz(m, j));
        cv_rect(mx - 2, by - 2, 5, 5, sel ? C_WHITE : g ? C_GRAY : C_DIM);
        if (!g)
            cv_rect(mx - 1, by - 1, 3, 3, C_BLACK);
        cv_text(mx - 2, by < 40 ? by + 4 : by - 11, &FONT_XS, b, sel ? C_WHITE : C_GRAY);
    }
    cv_text(6, 18, &FONT_XS, "MID EQ", MB_COL[0]);
    cv_text(234 - text_w(&FONT_XS, "DRIVE > EQ > DISTO"), 18, &FONT_XS, "DRIVE > EQ > DISTO", MB_COL[0]);
    cv_oy -= 14;
}
static void kick_picture(int32_t top)
{
#if LB_NOKICK                             /* (LOAF BREAKER BREAK: no kick menu) */
    (void)top; return;
#endif
    uint32_t i;
    int32_t x, py = 0;
#if LB_KM2
    float hz = k2_note_hz();
#else
    const kick_t *k = &set.kick;
    float hz = (klab.cur.note ? kick_lab_ms(KLM_NOTE, klab.cur.note) : kick_pitch_hz(KL_SUB, k->l[KL_SUB].pitch)) *
               brk_exp2f_c((float)set.ksyn[KS_TUNE] * (1.0f / 12.0f));   /* (LOAF BREAKER: LAB's NOTE) */
#endif
    float drop = 2.0f * brk_exp2f_c((float)set.ksyn[KS_DROP] * 0.04f);
    float tms = 120.0f * brk_exp2f_c((float)set.ksyn[KS_TIME] * 0.04f);
    char t[32], u[8];                    /* (t: the part's words, "PRESETS: EARLY NEXT GEN": room to spare) */
    cv_oy = -top;
    if (me_page())                       /* (19 Dec 2026: MID EQ, in frequency) */
        me_picture(hz);
    else if (kpx_page() || (ke_fq() && keasy_pg == KEP_SCULPT))   /* (0.9.82: PRE EQ, SUB SPLIT: in frequency; BEGINNER's SCULPT) */
        kpx_picture(hz, kpx_at(set.kslot), 0);
    else if (po_page() || ke_fq())       /* (BEGINNER's EQ too) */                  /* (2 Dec 2026: the KICK EQ, drawn as the PRE EQ) */
        kpx_picture(hz, kpx_at(set.kslot), 1);
    else if (wv_page() || KPQ(KP_TMORE))   /* (9 Dec 2026: WT, and D+ whose TYPE is its place) */
        wv_picture();
    else if (co_page())                  /* (10 Dec 2026: CPU) */
        co_picture();
    else if (lu_page())                  /* (17 Dec 2026: LEVEL) */
        lu_picture();
    else {                               /* (the kick in time) */
    cv_rect(4, KV_MID, KV_W, 1, C_LINE);   /* (the middle; LOAF BREAKER: up, the parts' bar under it) */
    if (KVIEW_R == 0u) {                /* LOAF BREAKER: the RGB view, as rekordbox (the CDJ view's colours): each
                                          * column as tall as its peak, its lows red, mids green, highs blue */
        uint32_t pk = 1u;
        for (i = 0; i < KV_W; i++)
            pk = kv_rgb[i][3] > pk ? kv_rgb[i][3] : pk;
        for (i = 0; i < KV_W; i++) {
            const uint8_t *v = kv_rgb[i];
            uint32_t m = v[0] > v[1] ? v[0] : v[1], h = (uint32_t)v[3] * (uint32_t)KV_AMP / pk, br;
            m = v[2] > m ? v[2] : m;
            if (!m || !h)
                continue;
            br = 120u + (uint32_t)v[3] * 135u / pk;
            /* (each band against the strongest, squared in RGB: the colour saturated, a distorted kick orange, a
             * clean one red, a screech green-white; WAVE TYPE's other styles, 0.9.70) */
            wave_col(4 + (int32_t)i, KV_MID, (int32_t)h, v[0], v[1], v[2], br, ws_style(), 1);
        }
    } else
    for (i = 0; i < KV_W; i++) {         /* the hit: its level (dim, mirrored), its wave over it */
        int32_t h = kv_px[i], w = kv_wave[i];
        if (h)
            cv_rect(4 + (int32_t)i, KV_MID - h, 1, 2 * h + 1, C_BLOCK);
        if (w > 0)
            cv_rect(4 + (int32_t)i, KV_MID - w, 1, w, C_HI);
        else if (w < 0)
            cv_rect(4 + (int32_t)i, KV_MID + 1, 1, -w, C_HI);
    }
    if (kscope_hit && !(set.kfocus && (KPQ(KP_LAYER) || KPQ(KP_FX) || KPQ(KP_STACK)))) {
                                          /* LOAF BREAKER TEST: the kick as it really sounds, its last hit: white over it
                                           * (not over a layer alone, KICK VIEW PART) */
        int32_t pk = 1, v;
        for (i = 0; i < KV_W && i < KSC_W; i++) {
            v = kscope[i];
            pk = (v < 0 ? -v : v) > pk ? (v < 0 ? -v : v) : pk;
        }
        for (i = 0; i < KV_W && i < KSC_W; i++) {
            v = kscope[i] * KV_AMP / pk;
            if (v) {
                uint32_t sx = i * 250u / KV_MS;   /* (its 250 ms, on the picture's time) */
                if (sx < KV_W)
                    cv_rect(4 + (int32_t)sx, KV_MID - v, 1, 1, C_WHITE);
            }
        }
    }
#if LB_KM2
    if (k2_mode(1u) && !ko2_off(KO2_MOD, BKF_MOD))   /* (22 Dec 2026: a PUNCH mode: as it was worked out, 30 Hz
                                          * at the bottom .. 4 kHz at the top) */
        for (x = 0; x < (int32_t)KV_W; x += 2) {
            int32_t y = KV_BOT - (int32_t)kv_hz[x] * (KV_BOT - 16) / 255;
            if (x) {                     /* (a black edge: the hit's own colours are pale) */
                cv_line(2 + x, py - 1, 4 + x, y - 1, C_BLACK);
                cv_line(2 + x, py + 1, 4 + x, y + 1, C_BLACK);
                cv_line(2 + x, py, 4 + x, y, KVIEW_R == 0u ? C_WHITE : C_AMB);
            }
            py = y;
        }
    else
#endif
    for (x = 0; x < (int32_t)KV_W; x += 2) {   /* the SUB's pitch: 30 Hz at the bottom .. 1 kHz at the top, as it falls */
        float ms = (float)x * ((float)KV_MS / (float)KV_W), pe = brk_exp2f_c(-6.644f * ms / tms);
        float pl = brk_clampf(1.0f - ms / (tms * 0.5f), 0.0f, 1.0f), f;
        if (klab.cur.curve == 1u)        /* (LOAF BREAKER: LAB's CURVE: LINEAR, SNAP) */
            pe = pl;
        else if (klab.cur.curve == 2u)
            pe = 1.0f - (1.0f - pl) * (1.0f - pl) * (1.0f - pl);
        f = hz * (1.0f + drop * pe);
        int32_t y = KV_BOT - (int32_t)(brk_clampf(brk_log2f(f / 30.0f) / 5.06f, 0.0f, 1.0f) * (float)(KV_BOT - 16));
        if (x)
            cv_line(2 + x, py, 4 + x, y, KVIEW_R == 0u ? C_WHITE : C_AMB);   /* (white over the RGB) */
        py = y;
    }
    if (klab.cur.end || klab.cur.src) {  /* LOAF BREAKER: LAB's END (white) and STACK's hand-over (amber), where they
                                          * fall in the picture's 250 ms */
        uint32_t m;
        for (m = 0; m < 2u; m++) {
            float ms = m ? (klab.cur.src ? kick_lab_ms(KLM_CROSS, klab.cur.cross) : -1.0f)
                         : (klab.cur.end ? kick_lab_ms(KLM_END, klab.cur.end) : -1.0f);
            int32_t mx = 4 + (int32_t)(ms * ((float)KV_W / (float)KV_MS));
            if (ms >= 0.0f && mx < 4 + (int32_t)KV_W)
                for (x = 16; x < KV_BOT; x += 4)
                    cv_rect(mx, x, 1, 2, m ? C_AMB : C_WHITE);
        }
    }
    }                                    /* (the kick in time) */
    t[0] = 0;                            /* KICK 4, its note */
    text_cat(t, "KICK ");
    int_text((int32_t)set.kslot + 1, u);
    text_cat(t, u);
    cv_text(6, 2, &FONT_B, t, C_WHITE);
    {                                    /* LOAF BREAKER TEST: what the part is for, in a few words (K SET: the knob and
                                          * its function, "K4 TERROR": the tabs leave it no room) */
        static const char *const D[32] = {"THE 4 LAYERS' LEVELS", "THE LOW BOOM", "THE SUB'S EFFECT", "THE THUMP",
                                          "THE PUNCH'S EFFECT", "THE DIRTY LAYER", "THE GRIT'S EFFECT", "THE ATTACK",
                                          "THE CLICK'S EFFECT", "ALL LAYERS AT ONCE", "VOLUME, BUILT-IN KICKS", "",
                                          "", "", "", "FOLD DISTORTION", "THE DISTORTION'S DETAIL",
                                          "MIDS PUSHED, SUB KEPT", "PITCH DROP AND BODY", "RUMBLE, TUNE",
                                          "GLIDE, REVERSE BASS", "WHAT SEL + K1-K4 DO", "", "", "", "",
                                          "ROUND SUB, BLEND KICKS", "", "THE TAIL", "TAIL DARKER, HARDER",
                                          "ATTACK + TAIL", "MUTATE, A/B, VIEWS"};
        uint32_t p = kick_part();
        t[0] = 0;
        if (p >= KP_BASE + 11u && p <= KP_BASE + 14u)
            kick_part_name(p, t);
        else if (p == KP_BASE + 16u) {   /* (STYLE: the one the knobs have now; PRESETS picks one) */
            text_cat(t, "PRESETS: ");   /* (0.9.66: PRESETS alone there) */
            text_cat(t, kstyle_name());
        }
#if LB_KM2
        else if (kick_easy() && keasy_pg <= KEP_SOUND)   /* (a kick made; a mode's few words) */
            text_cat(t, keasy_pg == KEP_KICK ? "BASE + DIRT = A KICK" : k2_words() ? k2_words() : "HOW IT IS MADE");
#endif
        else if (kick_easy())            /* (BEGINNER's pages) */
            text_cat(t, keasy_pg == KEP_MIX ? "THE FOUR LAYERS' LEVELS" : keasy_pg == KEP_EQ ? "EQ AFTER THE DISTO"
                    : keasy_pg == KEP_SCULPT ? "EQ BEFORE THE DISTO" : keasy_pg == KEP_TONE ? "NOTE, PUNCH, RUMBLE"
                    : keasy_pg == KEP_DIST ? "MORE DIRT ON IT" : keasy_pg ? "THE PITCH DROP, THE TAIL"
                    : "PRESET, DISTO, DRIVE");
#if LB_KM2
        else if (k2_words())             /* (22 Dec 2026: the mode picked, or the layer's) */
            text_cat(t, k2_words());
        else if (p == KP_PART_MAKE)
            text_cat(t, "BASE + DIRT = A KICK");
#endif
        else if (p == KP_PART_PRESET)
            text_cat(t, "THE BUILT-IN KICKS");
        else if (kpx_part(p))            /* (0.9.82) */
            text_cat(t, p == KP_PART_PREQ + 2u ? "THE LOWS AROUND THE DIRT" : "EQ BEFORE THE DRIVE");   /* (the
                                          * MID EQ after it, before DISTO) */
        else if (p >= KP_PART_PS && p < KP_PART_PS + 3u)   /* (2 Dec 2026: the KICK EQ's bands) */
            text_cat(t, "EQ AFTER THE DISTO");
        else if (p == KP_PART_PS + 3u || p == KP_PART_PS + 4u || p == KP_PART_PS + 5u)
            text_cat(t, p == KP_PART_PS + 3u ? "EACH BAND DRIVEN" : p == KP_PART_PS + 4u ? "HARMONICS INTO THE DRIVE"
                                                                                       : "THE DRIVE IN TIME");
        else if (p == KP_PART_WV)        /* (9 Dec 2026) */
            text_cat(t, "DISTORTION WAVETABLE");
        else if (p == KP_PART_CPU)       /* (10 Dec 2026) */
            text_cat(t, "WHAT WEIGHS ON THE CPU");
        else if (p == KP_PART_LOUD)      /* (17 Dec 2026) */
#if LB_AG
            text_cat(t, ag_words());
#else
            text_cat(t, "THE KICK'S LOUDNESS");
#endif
        else if (p == KP_PART_MEQ || p == KP_PART_GLUE)   /* (19 Dec 2026) */
            text_cat(t, p == KP_PART_MEQ ? "BETWEEN DRIVE AND DISTO" : "THE WHOLE KICK CLIPPED");
        else if (p < 32u)
            text_cat(t, D[p]);
        cv_text(12 + text_w(&FONT_B, "KICK 10"), 4, &FONT_XS, t, kp_knobs() || KPQ(KP_STYLE) ? C_HI : C_GRAY);
    }
    t[0] = 0;
    int_text((int32_t)(hz + 0.5f), t);
    text_cat(t, " HZ");
    cv_text(234 - text_w(&FONT_XS, t), 4, &FONT_XS, t, C_AMB);
    if (!kfq_page() && kv_ms() != (KVIEW_R == 0u ? 500u : 250u)
#if LB_KM2
        && !k2_close()
#endif
        ) {   /* (LOAF BREAKER: KICK VIEW PART or EDIT ZOOM: the picture's
                                          * time, under the pitch: the right end, the tail's quiet) */
        uint32_t ms = kv_ms();
        t[0] = 0;
        if (ms >= 1000u) {               /* ("1.5 S") */
            int_text((int32_t)(ms / 1000u), t);
            if (ms % 1000u)
                text_cat(t, ".5");
            text_cat(t, " S");
        } else {
            int_text((int32_t)ms, t);
            text_cat(t, " MS");
        }
        cv_text(234 - text_w(&FONT_XS, t), 13, &FONT_XS, t, C_AMB);
    }
    {                                    /* LOAF BREAKER (0.205; 0.207 a bar): the section's parts at the foot, as the
                                          * tabs: the whole width, the one open lit (BEGINNER: those it passes over
                                          * dim); the tabs' letters if they fit, else smaller */
        uint32_t j;
        int32_t cx = 4, y = KV_BOT + 6;
        if (NOVICE) {                /* (BEGINNER: its pages, KICK, SHAPE, MIX, as tabs; EDIT the next) */
            for (j = 0; j < KE_PAGES; j++) {   /* (seven since 5 Dec 2026: SCULPT, EQ, DIST, TONE) */
                int32_t w = LB_KM2 ? 38 : 32, x = cx + (int32_t)j * (LB_KM2 ? 39 : 33);
                cv_rect(x, y, w, 15, j == keasy_pg ? C_HI : C_DIM);
                text_fit(&FONT_T, x, y, w, 15, KE_PAGE[j], j == keasy_pg ? C_BLACK : C_GRAY, 0);
            }
        } else
            ksect_row(y);
    }
    cv_oy = 0;
}
static void kick_cards(void)             /* the part's four knobs: its name, its value large, its bar (0.9.82: the foot,
                                          * draw_foot) */
{
#if LB_NOKICK                             /* (LOAF BREAKER BREAK: no kick menu) */
    return;
#endif
    uint32_t i;
    char t[16];
    cv_begin(240, KV_CARDS, C_BLACK);
    for (i = 0; i < 4u; i++) {
        int32_t x = 2 + (int32_t)i * 60;
        const char *n = kick_knob_name((int)i);
        t[0] = 0;
        if (n[0])
            kick_value((int)i, t);
        big_card(x, (int32_t)KV_CARDS - 2, n, t, n[0] ? kick_knob_f((int)i) : 0.0f);
        if (n[0] && KPQ(KP_STYLE)) {   /* (LOAF BREAKER: STYLE: the function's value too, by its knob's name, in
                                          * the band; too long for both, the value alone) */
            selk_value(selk_fn(i), 0, t);
            cv_rect(x + 1, 0, 54, 15, C_LINE);
            if (text_w(&FONT_XS, t) <= 34)
                cv_text(x + 3, 0, &FONT_XS, n, C_GRAY);
            cv_text(x + 53 - text_w(&FONT_XS, t), 0, &FONT_XS, t, C_WHITE);
        }
    }
    cv_blit(0, 44u + KV_PH);
}
static void draw_kick_classic(const brk_status_t *st)   /* LOAF BREAKER: the menu as it was (EDIT held: either):
                                          * the part's knobs as bars, the layers' levels, the five drums' shapes */
{
    const kick_t *k = &set.kick;
    uint32_t i;
    char t[24];
    cv_begin(240, 52, C_BLACK);
    t[0] = 0;
    text_cat(t, "KICK  ");
    kick_part_name(kick_part(), t);
    cv_text(6, 0, &FONT_XS, t, C_GRAY);
    for (i = 0; i < 4u; i++) {           /* the part's four settings */
        int32_t x = 6 + (int32_t)i * 58;
        const char *n = kick_knob_name((int)i);
        if (!n[0])
            continue;
        cv_text(x, 16, &FONT_XS, n, C_GRAY);
        cv_rect(x, 29, 52, 3, C_BLOCK);
        cv_rect(x, 29, (int32_t)(52.0f * brk_clampf(kick_knob_f((int)i), 0.0f, 1.0f) + 0.5f), 3, C_HI);
    }
    for (i = 0; i < KICK_LAYERS; i++) {  /* the layers' levels */
        int32_t x = 6 + (int32_t)i * 58;
        int lit = i == ui.klayer && (KPQ(KP_LAYER) || KPQ(KP_FX));   /* (MIX: the row above is them) */
        cv_text(x, 32, &FONT_XS, KICK_LAYER_NAME[i], lit ? C_GRAY : C_DIM);
        cv_rect(x, 47, 52, 3, C_BLOCK);
        cv_rect(x, 47, (int32_t)(52.0f * k->l[i].level + 0.5f), 3, lit ? C_HI : k->l[i].fx ? C_AMB : C_DIM);
    }
    cv_blit(0, 88);
    cv_begin(240, 52, C_BLACK);
    cv_blit(0, 140);
}
static uint32_t kv_sig_now(void)         /* (what the picture shows: the kick, its LAB, TOK, PRE EQ, the part shown) */
{
#if LB_AG
    kick_ps_t ps = set2.kps[set.kslot % KICK_MEMS];
    memset(&ps.old[3], 0, 3u);           /* (its reading, THIS KICK: nothing of them in it) */
#define KV_PS ps
#else
#define KV_PS set2.kps[set.kslot % KICK_MEMS]
#endif
    return sig_of(&set.kick, sizeof set.kick) ^ sig_of(set.ksyn, sizeof set.ksyn) ^
           (sig_of(&klab.cur, sizeof klab.cur) ^ (sig_of(kx2_at(set.kslot), sizeof(kick_x2_t)) ^
            sig_of(kpx_at(set.kslot), sizeof(kick_px_t)) * 11u) * 5u) * 3u ^ kv_part_sig() * 7u ^ (KVIEW_R + 1u) * 131u ^
           (sig_of(&set2.kwr[set.kslot % KICK_MEMS], sizeof(kick_wr_t)) ^
            sig_of(&KV_PS, sizeof(kick_ps_t)) * 13u ^
            sig_of(kwv_at(set.kslot), sizeof(kick_wv_t)) * 29u ^
#if LB_KM2
            (sig_of(k2_at(set.kslot), sizeof(kick_src_t)) + (kpx_at(set.kslot)->xoff2 & KO2_MOD)) * 41u ^
#endif
            (sig_of(kme_at(set.kslot), sizeof(kick_me_t)) +
             ((uint32_t)set.csub | (uint32_t)set.kmorph << 8 | (uint32_t)set.kmorph_to << 16)) * 37u) * 17u;
                                         /* (2 Dec 2026: WRECK, the POST stages: the picture redrawn as they turn; 24 Dec 2026:
                                          * CLEAN SUB and MORPH too, on which it stood still) */
}
static void kv_poll(void)                /* (each frame: the picture a slice further, at most KV_BUDGET_MS; whole, shown) */
{
#if LB_NOKICK                             /* (LOAF BREAKER BREAK: no kick menu) */
    return;
#endif
    uint32_t t0 = plat_ms(), i, pk = 0u;
#if LB_KM2
    k2_poll();
#endif
    co_poll();                           /* (10 Dec 2026: the CPU page's reading) */
    lu_poll();                           /* (17 Dec 2026: the LEVEL page's) */
    if (!kv_job)
        return;
    if (ui.page != PG_KICK || KCLS_R || kfq_page()) {   /* (not shown now: left, worked out again when it is) */
        kv_job = 0u;
        return;
    }
#if defined(PLAT_HOST) && !LB_AG
    lu_clash += (lu_on & LU_ON) != 0u;   /* (LEVEL's measure in brk_pic_mem meanwhile: never) */
#endif
    while (!kick_pic_step(256u))
        if (plat_ms() - t0 >= KV_BUDGET_MS)
            return;
    kv_job = 0u;
    kv_sig = kv_job_sig;
#if LB_KM2
    memcpy(kv_hz, kv_hz_n, sizeof kv_hz);
#endif
    if (kv_job_view == 0u)
        memcpy(kv_rgb, kv_rgb_n, sizeof kv_rgb);
    else {                               /* (the wave over its level, as tall as it goes) */
        for (i = 0; i < KV_W; i++)
            pk = kv_px_n[i] > pk ? kv_px_n[i] : pk;
        for (i = 0; i < KV_W; i++) {
            kv_px[i] = (uint8_t)(pk ? (uint32_t)kv_px_n[i] * (uint32_t)KV_AMP / pk : 0u);
            kv_wave[i] = (int8_t)(pk ? (int32_t)kv_wave_n[i] * KV_AMP / (int32_t)pk : 0);
        }
    }
    ui.redraw |= RG_BLOCKS;              /* (drawn: and begun again if the kick changed meanwhile) */
}
static void draw_kick(const brk_status_t *st)
{
#if LB_NOKICK                             /* (LOAF BREAKER BREAK: no kick menu) */
    (void)st; return;
#endif
    uint32_t sig = kv_sig_now(), top;
    kick_t kk;
    if (KCLS_R) {
        draw_kick_classic(st);
        return;
    }
    if (sig != kv_sig && !kv_job && !kfq_page()) {   /* (its hit again, only when it changed; one at a time: a knob
                                          * turning, the next begun as this one is whole) */
        kv_job = 1u;
        kv_job_sig = sig;
        kv_job_view = KVIEW_R == 0u ? 0u : 1u;
        kv_kick(&kk);
        lu_cancel();                     /* (18 Dec 2026: LEVEL's measure out of the pictures' words, its own begun again
                                          * when its page is back) */
        kick_pic_start(&kk, kv_job_view == 0u, kv_rgb_n, kv_px_n, kv_wave_n, KV_W, KV_MS, (uint32_t)KV_AMP);
#if LB_KM2
        kick_pic_note(kv_hz_n);
#endif
        kv_poll();                       /* (its first slice now: a quick one shown at once) */
    }
    for (top = 0; top < KV_PH; top += 60u) {   /* (y 44..167, strips of 60 rows) */
        uint32_t h = KV_PH - top < 60u ? KV_PH - top : 60u;
        cv_begin(240, h, C_BLACK);
        kick_picture((int32_t)top);
        cv_blit(0, 44u + top);
    }
}

/* LOAF BREAKER: HOME's third part, the KICK EQ: the FX chain's EQ on the kick alone (its curve drawn as the FX page
 * draws it). K1-K4: LOW, MID, HIGH, FREQ; ALGORITHM, their shape: LO FREQ, MID Q, HI FREQ, LEVEL */
static const char *const KEQ_NAME[2][4] = {{"LOW", "MID", "HIGH", "MID FREQ"}, {"LO FREQ", "MID Q", "HI FREQ", "LEVEL"}};
static void keq_value(int i, char *t) { keq_jtext((ui.keq_part & 1u) * 4u + (uint32_t)(i & 3), t); }
static void keq_jtext(uint32_t j, char *t)   /* (set.keq[j] as its page shows it) */
{
    float v = set.keq[j];
    t[0] = 0;
    if (j < 3u || j == 7u) {             /* -12 .. +12 dB, flat in the middle */
        float db = (v - 0.5f) * 24.0f;
        if (db > -0.25f && db < 0.25f)
            text_cat(t, "0 DB");
        else
            signed_tenths(db, "DB", t);
    } else if (j == 5u)
        hundredths_text(0.3f * brk_exp2f(v * 3.737f), t);
    else
        hz_text(j == 3u ? 200.0f * brk_exp2f(v * 4.64f) : j == 4u ? 40.0f * brk_exp2f(v * 3.3219f)
                                                        : 2000.0f * brk_exp2f(v * 3.0f), t);
}
static void keq_turn(int i, int32_t d)
{
    uint32_t j = (ui.keq_part & 1u) * 4u + (uint32_t)(i & 3);
    char t[16];
    set.keq[j] = knob_f(set.keq[j], d, 0.02f, 0.0f, 1.0f);
    changed_kick();
    keq_value(i, t);
    app_say(KEQ_NAME[ui.keq_part & 1u][i & 3], t);
    ui.redraw |= RG_BLOCKS;
}
#if LB_BIG                               /* (8 Dec 2026: PG_KEQ is never on the FM-1's screen: the Studio passes through it
                                          * headless, ed_leave puts the page back; the VST's core may show it) */
static void draw_keq(void)
{
    const float *k = set.keq;
    float p[4], xx[4];
    int32_t x, y, yb, py = 0;
    uint32_t j;
    char t[16];
    for (j = 0; j < 4u; j++) {
        p[j] = k[j];
        xx[j] = k[4u + j];
    }
    cv_begin(240, 52, C_BLACK);          /* (0.9.2: the curve, then the FX section's parts as its other sections') */
    for (x = 0; x < 240; x += 4)         /* 0 dB */
        cv_rect(x, 18, 2, 1, C_LINE);
    for (x = 0; x < 240; x++) {          /* the curve, as the FX page's EQ draws it */
        float in, base, v = x_plot(FXT_EQ, x, p, xx, 0u, &in, &base);
        y = 18 - (int32_t)(brk_clampf(v, -1.0f, 1.0f) * 15.0f);
        yb = 18 - (int32_t)(base * 15.0f);
        cv_rect(x, y < yb ? y : yb, 1, y < yb ? yb - y : y - yb, MB_DIM[1]);
        if (x)
            cv_line(x - 1, py, x, y, MB_COL[1]);
        py = y;
    }
    if (keq_flat)                        /* (0.9.57: left out, SYSTEM › SETUP K2) */
        cv_text(4, 1, &FONT_XS, "OFF: SYSTEM > SETUP K2 (FLAT)", C_AMB);
    ksect_row(36);
    cv_blit(0, 88);
    cv_begin(240, 52, C_BLACK);
    for (j = 0; j < 8u; j++) {           /* the eight settings, the part K1-K4 turn lit */
        int lit = (j / 4u) == (ui.keq_part & 1u);
        int32_t px = 6 + (int32_t)(j % 4u) * 58, pyy = 2 + (int32_t)(j / 4u) * 25;
        uint8_t save = ui.keq_part;
        ui.keq_part = (uint8_t)(j / 4u);
        keq_value((int)(j % 4u), t);
        ui.keq_part = save;
        cv_text(px, pyy, &FONT_XS, KEQ_NAME[j / 4u][j % 4u], lit ? C_GRAY : C_DIM);
        cv_text(px, pyy + 10, &FONT_T, t, lit ? C_WHITE : C_DIM);
    }
    cv_blit(0, 140);
}
#endif

/* LOAF BREAKER: the KICK LAB's pages (klab.cur, the kick playing's; kick.h kick_lab_t says what each does) */
static const char *const KL_CURVE[3] = {"EXP", "LINEAR", "SNAP"};
static const char *const KL_SOLO[3] = {"BOTH", "ATTACK", "TAIL"};
/* TOOLS: MUTATE (right: the kick's layers and INTENSITY moved a little at random, again and again; left: back to
 * before the first), A/B (this kick against itself as it came or was last saved: ab_take) */
static kick_t mut_from;
static uint8_t mut_n;
static uint32_t mut_rng = 0x2545F491u;
#if LB_KM2
static uint8_t ab_k[MK_OWN], ab_hi, ab_mk[4];   /* (22 Dec 2026: the whole kick, make2.c's stores; its switches; what MAKE says
                                          * of it) */
static void ab_go(int swap)              /* (the kick playing into ab_*, or the two exchanged) */
{
    mk_t *m = mk_here();
    uint8_t *p = ab_k, *q, x, was[4] = {0u, 0u, 0u, 0u};
    uint32_t s, j;
    for (s = 0; s < MS_N; s++)
        for (q = mk_live(s), j = 0; j < MK_ST[s].n; j++, p++, q++) {
            x = *p;
            *p = *q;
            if (swap)
                *q = x;
        }
    x = ab_hi;
    ab_hi = set.selk_hi & 0x70u;
    if (m) {
        was[0] = m->half[0];
        was[1] = m->half[1];
        memcpy(&was[2], &m->dice, 2u);
    }
    if (swap) {
        set.selk_hi = (uint8_t)((set.selk_hi & 0x8Fu) | x);
        if (m) {
            m->half[0] = ab_mk[0];
            m->half[1] = ab_mk[1];
            memcpy(&m->dice, &ab_mk[2], 2u);
        }
        k2_was.k = 0u;
    }
    memcpy(ab_mk, was, sizeof ab_mk);
}
#else
static kick_t ab_k;
static int8_t ab_syn[KS_N];
static kick_lab_t ab_lab;
#endif
static uint8_t ab_b;                     /* 1: B, the kick as it came, playing (A, the edited one, kept in ab_*) */
static void ab_take(void)
{
#if LB_KM2
    ab_go(0);
#else
    uint32_t j;
    ab_k = set.kick;
    for (j = 0; j < KS_N; j++)
        ab_syn[j] = set.ksyn[j];
    ab_lab = klab.cur;
#endif
    ab_b = 0u;
    mut_n = 0u;
}
static void klab_value(int i, char *t)
{
    const kick_lab_t *l = &klab.cur;
    t[0] = 0;
    switch (ui.kpage * 4 + i) {
    case KP_TAIL * 4: if (KCUT(KP_TAIL)) break;
        text_cat(t, KTM_NAME[l->mode % KTM_N]);
        break;
    case KP_TAIL * 4 + 1: if (KCUT(KP_TAIL)) break;
        if (l->note)
            note_name((int32_t)l->note + 22 - 48, t);   /* (seq.c's: 0 is C3, MIDI 48) */
        else
            text_cat(t, "FREE");
        break;
    case KP_TAIL * 4 + 2: if (KCUT(KP_TAIL)) break;
        text_cat(t, KL_CURVE[l->curve % 3u]);
        break;
    case KP_TAIL * 4 + 3: if (KCUT(KP_TAIL)) break;
        if (l->end)
            ms_text(kick_lab_ms(KLM_END, l->end), t);
        else
            text_cat(t, "OFF");
        break;
    case KP_TAIL2 * 4: if (KCUT(KP_TAIL2)) break;
        if (l->filt)
            hz_text(kick_lab_ms(KLM_FILT, l->filt), t);
        else
            text_cat(t, "OFF");
        break;
    case KP_TAIL2 * 4 + 1: if (KCUT(KP_TAIL2)) break;
        ms_text(kick_lab_ms(KLM_FTIME, l->ftime), t);
        break;
    case KP_TAIL2 * 4 + 2: if (KCUT(KP_TAIL2)) break;
        if (l->drive) {
            int_text(l->drive, t);
            text_cat(t, "%");
        } else
            text_cat(t, "OFF");
        break;
    case KP_TAIL2 * 4 + 3: if (KCUT(KP_TAIL2)) break;               /* (0.9.71: SPLIT's time, DIRTY's rise; nothing for CLASSIC, CLEAN) */
        if (ktm_amt(l->mode))
            ms_text(kick_lab_ms(l->mode == KTM_SPLIT ? KLM_SPLIT : l->mode == KTM_DIRTY ? KLM_RISE : KLM_CHOP, l->amt), t);
        break;
    case KP_STACK * 4: if (KCUT(KP_STACK)) break;
        if (l->src) {
            char u[4];
            text_cat(t, "KICK ");
            int_text(l->src, u);
            text_cat(t, u);
        } else
            text_cat(t, "OFF");
        break;
    case KP_STACK * 4 + 1: if (KCUT(KP_STACK)) break;
        ms_text(kick_lab_ms(KLM_CROSS, l->cross), t);
        break;
    case KP_STACK * 4 + 2: if (KCUT(KP_STACK)) break;
        ms_text(kick_lab_ms(KLM_FADE, l->fade), t);
        break;
    case KP_STACK * 4 + 3: if (KCUT(KP_STACK)) break;
        text_cat(t, KL_SOLO[klab_solo % 3u]);
        break;
    case KP_TOOLS * 4: if (KCUT(KP_TOOLS)) break;
        if (mut_n) {
            text_cat(t, "X");
            int_text(mut_n, t + 1);
        } else
            text_cat(t, "TURN");
        break;
    case KP_TOOLS * 4 + 1: if (KCUT(KP_TOOLS)) break;
        text_cat(t, ab_b ? "B SAVED" : "A EDIT");
        break;
    case KP_TOOLS * 4 + 2: if (KCUT(KP_TOOLS)) break;               /* (0.9.29, FLEXOR: EDIT VIEW and DRUM VIEW ZOOM here, SYSTEM › EFFECTS before) */
        text_cat(t, set.kfocus ? "PART" : "WHOLE");
        break;
    case KP_TOOLS * 4 + 3: if (KCUT(KP_TOOLS)) break;
        text_cat(t, EZ_NAME[ez_idx()]);
        break;
    default:
        break;
    }
}
static float klab_norm(int i)
{
    const kick_lab_t *l = &klab.cur;
    switch (ui.kpage * 4 + i) {
    case KP_TAIL * 4: if (KCUT(KP_TAIL)) break; return (float)(l->mode % KTM_N) * (1.0f / (float)(KTM_N - 1u));
    case KP_TAIL * 4 + 1: if (KCUT(KP_TAIL)) break; return (float)l->note * (1.0f / 24.0f);
    case KP_TAIL * 4 + 2: if (KCUT(KP_TAIL)) break; return (float)(l->curve % 3u) * 0.5f;
    case KP_TAIL * 4 + 3: if (KCUT(KP_TAIL)) break; return (float)l->end * (1.0f / (float)KICK_END_MAX);
    case KP_TAIL2 * 4: if (KCUT(KP_TAIL2)) break; return (float)l->filt * 0.01f;
    case KP_TAIL2 * 4 + 1: if (KCUT(KP_TAIL2)) break; return (float)l->ftime * 0.01f;
    case KP_TAIL2 * 4 + 2: if (KCUT(KP_TAIL2)) break; return (float)l->drive * 0.01f;
    case KP_TAIL2 * 4 + 3: if (KCUT(KP_TAIL2)) break; return ktm_amt(l->mode) ? (float)l->amt * 0.01f : 0.0f;
    case KP_STACK * 4: if (KCUT(KP_STACK)) break; return (float)l->src * 0.1f;
    case KP_STACK * 4 + 1: if (KCUT(KP_STACK)) break; return (float)l->cross * 0.01f;
    case KP_STACK * 4 + 2: if (KCUT(KP_STACK)) break; return (float)l->fade * 0.01f;
    case KP_STACK * 4 + 3: if (KCUT(KP_STACK)) break; return (float)(klab_solo % 3u) * 0.5f;
    case KP_TOOLS * 4: if (KCUT(KP_TOOLS)) break; return (float)(mut_n > 20u ? 20u : mut_n) * 0.05f;
    case KP_TOOLS * 4 + 1: if (KCUT(KP_TOOLS)) break; return (float)ab_b;
    case KP_TOOLS * 4 + 2: if (KCUT(KP_TOOLS)) break; return (float)set.kfocus;
    case KP_TOOLS * 4 + 3: if (KCUT(KP_TOOLS)) break; return (float)ez_idx() / (float)(EZ_N - 1);
    default: return 0.0f;
    }
}
static void mutate(int32_t d)
{
    kick_t *k = &set.kick;
    uint32_t i, j;
    if (d < 0) {                         /* (back to before the first) */
        float vol = k->volume;
        if (!mut_n) {
            app_say("MUTATE", "NOTHING TO UNDO");
            return;
        }
        *k = mut_from;
        k->volume = vol;
        mut_n = 0u;
        app_say("MUTATE", "UNDONE");
        return;
    }
    if (!mut_n)
        mut_from = *k;
    for (i = 0; i < KICK_LAYERS; i++)
        for (j = 0; j < 4u; j++) {       /* (level, pitch, decay, tone: +-0.04 each) */
            float *p = j == 0u ? &k->l[i].level : j == 1u ? &k->l[i].pitch : j == 2u ? &k->l[i].decay : &k->l[i].tone;
            mut_rng = mut_rng * 1664525u + 1013904223u;
            *p = brk_clampf(*p + ((float)(mut_rng >> 9) * (1.0f / 8388608.0f) - 0.5f) * 0.08f, 0.0f, 1.0f);
        }
    mut_rng = mut_rng * 1664525u + 1013904223u;
    k->intensity = brk_clampf(k->intensity + ((float)(mut_rng >> 9) * (1.0f / 8388608.0f) - 0.5f) * 0.06f, 0.0f, 1.0f);
    if (mut_n < 99u)
        mut_n++;
    {
        char t[20] = "X";                /* (16 Dec 2026, the soak's ASan: 16 overflowed from the tenth, "X10 (LEFT:
                                          * UNDO)" and its end 17 bytes) */
        int_text(mut_n, t + 1);
        text_cat(t, " (LEFT: UNDO)");
        app_say("MUTATE", t);
    }
}
static void ab_swap(void)
{
#if LB_KM2
    float vol = set.kick.volume;
    ab_go(1);
    set.kick.volume = vol;
#else
    kick_t k = set.kick;
    kick_lab_t l = klab.cur;
    float vol = set.kick.volume;
    uint32_t j;
    set.kick = ab_k;
    set.kick.volume = vol;
    ab_k = k;
    for (j = 0; j < KS_N; j++) {
        int8_t s = set.ksyn[j];
        set.ksyn[j] = ab_syn[j];
        ab_syn[j] = s;
    }
    klab.cur = ab_lab;
    ab_lab = l;
#endif
    ab_b ^= 1u;
    app_say("A/B", ab_b ? "B: AS SAVED" : "A: AS EDITED");
}
static void klab_turn(int i, int32_t d)
{
    kick_lab_t *l = &klab.cur;
    char t[16];
    int32_t s = d > 0 ? 1 : -1;
    switch (ui.kpage * 4 + i) {
    case KP_TAIL * 4: if (KCUT(KP_TAIL)) break;
        ktm_turn(l, d);
        break;
    case KP_TAIL * 4 + 1: if (KCUT(KP_TAIL)) break;
        l->note = (uint8_t)clamp((int32_t)l->note + s, 0, 24);
        break;
    case KP_TAIL * 4 + 2: if (KCUT(KP_TAIL)) break;
        l->curve = (uint8_t)clamp((int32_t)(l->curve % 3u) + s, 0, 2);
        break;
    case KP_TAIL * 4 + 3: if (KCUT(KP_TAIL)) break;
        l->end = (uint8_t)clamp((int32_t)l->end + d, 0, (int32_t)KICK_END_MAX);
        break;
    case KP_TAIL2 * 4: if (KCUT(KP_TAIL2)) break;
        if (!l->filt && d > 0 && !l->ftime)
            l->ftime = 50u;              /* (the first time: closing over ~110 ms) */
        l->filt = (uint8_t)clamp((int32_t)l->filt + d * 2, 0, 100);
        break;
    case KP_TAIL2 * 4 + 1: if (KCUT(KP_TAIL2)) break;
        l->ftime = (uint8_t)clamp((int32_t)l->ftime + d * 2, 0, 100);
        break;
    case KP_TAIL2 * 4 + 2: if (KCUT(KP_TAIL2)) break;
        l->drive = (uint8_t)clamp((int32_t)l->drive + d * 2, 0, 100);
        break;
    case KP_TAIL2 * 4 + 3: if (KCUT(KP_TAIL2)) break;
        if (ktm_amt(l->mode))
            l->amt = (uint8_t)clamp((int32_t)l->amt + d * 2, 0, 100);
        break;
    case KP_STACK * 4: if (KCUT(KP_STACK)) break;
        if (!l->src && d > 0 && !l->cross && !l->fade) {
            l->cross = 50u;              /* (the first time: handed over at ~55 ms, in ~11 ms) */
            l->fade = 40u;
        }
        l->src = (uint8_t)clamp((int32_t)l->src + s, 0, (int32_t)KICK_MEMS);
        break;
    case KP_STACK * 4 + 1: if (KCUT(KP_STACK)) break;
        l->cross = (uint8_t)clamp((int32_t)l->cross + d * 2, 0, 100);
        break;
    case KP_STACK * 4 + 2: if (KCUT(KP_STACK)) break;
        l->fade = (uint8_t)clamp((int32_t)l->fade + d * 2, 0, 100);
        break;
    case KP_STACK * 4 + 3: if (KCUT(KP_STACK)) break;
        klab_solo = (uint8_t)clamp((int32_t)(klab_solo % 3u) + s, 0, 2);
        break;
    case KP_TOOLS * 4: if (KCUT(KP_TOOLS)) break;
        mutate(d);
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        changed_kick();
        return;
    case KP_TOOLS * 4 + 1: if (KCUT(KP_TOOLS)) break;
        if ((d > 0) != (ab_b != 0u))     /* (right: B, left: A) */
            ab_swap();
        else
            app_say("A/B", ab_b ? "B: AS SAVED" : "A: AS EDITED");
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        changed_kick();
        return;
    case KP_TOOLS * 4 + 2: if (KCUT(KP_TOOLS)) break;               /* EDIT VIEW: the picture, left the WHOLE kick, right the PART edited */
        set.kfocus = d > 0 ? 1u : 0u;
        changed();
        app_say("EDIT VIEW", set.kfocus ? "THE PART EDITED" : "THE WHOLE KICK");
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    case KP_TOOLS * 4 + 3: if (KCUT(KP_TOOLS)) break;               /* DRUM VIEW ZOOM: the time EDIT's pictures show (the kick, the drums) */
        set.ezoom = (uint8_t)(EZ_TAG | (uint32_t)clamp((int32_t)ez_idx() + (d > 0 ? 1 : -1), 0, EZ_N - 1));
        changed();
        app_say("DRUM VIEW ZOOM", ez_idx() ? EZ_NAME[ez_idx()] : "AUTO: EACH PART ITS OWN");
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    default:
        return;
    }
    klab_value(i, t);
    app_say(kick_knob_name(i), t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    changed_kick();
}

/* its door (ui/page.h), empty: today's code answers. S2's to fill */
static const page_t KP_DOOR = {0};
