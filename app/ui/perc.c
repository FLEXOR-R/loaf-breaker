/* SPDX-License-Identifier: MPL-2.0 */
/* EDIT's DRUMS: SNARE, HAT, CLAP, two parts each (SPEC 2.2; plan D's sounds, 23 Dec 2026; part of app.c's unity). SOUND: SOUND, DRIVE, DECAY,
 * LEVEL; SHAPE: TUNE, TONE (the synthetic hat's NOISE), SNAP (CUT, SPREAD), DIRT (the hat: OH DECAY). PRESETS the KIT 1-10: the three drums'
 * memories together (one of them alone: the Studio's SEQ, perc_mem_turn) */
#define PP_PRESET_PAGE 0u
#define DR_PN (LAY_NO_LABPG ? 2u : 10u + LB_BHIT)  /* (a drum's parts, page.c ROW: SOUND, SHAPE; with the LABs' pages SPACE and theirs, perclab.c) */
static uint32_t perc_pg(void) { return DRF_SHAPE ? ui.ppage % DR_PN : 0u; }

/* (LB_BHIT: the snare's and the hat's second part is BREAK, ui/perchit.c; DR_Q: a part's place without it, BREAK 10) */
#if LB_BHIT
#define DR_Q(p) ((p) / DR_PN > 1u || !((p) % DR_PN) ? (p) % DR_PN : (p) % DR_PN == 1u ? 10u : (p) % DR_PN - 1u)
#else
#define DR_Q(p) ((p) % DR_PN)
#endif

typedef struct {
    const char *name;
    uint8_t p[6];                        /* level, tune, decay, tone, snap, drive (0..100) */
    uint8_t x[4];                        /* PX_DROP .. PX_LIFT, with the FX it was chosen with (SMASH: twice the drive, the
                                          * tail lifted; BITS) worked in */
} ppre_t;
#if DRF_XPRE && DRF_SYN
static const ppre_t PP_SN[] = {
    {"SHRAPNEL", {85, 64, 31, 80, 45, 86}, {74, 18, DIRT_FOLD, 35}},
    {"GRINDER", {85, 38, 50, 45, 50, 86}, {44, 55, DIRT_HARD, 55}},
    {"PISTON", {85, 34, 40, 35, 35, 100}, {77, 49, DIRT_BITS, 55}},
    {"CONCRETE", {85, 19, 56, 10, 30, 69}, {30, 60, DIRT_BITS, 95}},
    {"BUNKER", {85, 29, 73, 10, 45, 69}, {30, 64, DIRT_BITS, 100}},
    {"SHRAP CRUSH", {85, 64, 31, 80, 75, 86}, {53, 18, DIRT_BITS, 55}},
    {"GRIND CRUSH", {85, 38, 50, 45, 65, 86}, {30, 55, DIRT_BITS, 75}},
    {"CONCR SMASH", {85, 19, 56, 10, 30, 69}, {30, 60, DIRT_SOFT, 95}},
    {"GABBER BITS", {85, 55, 45, 60, 75, 85}, {0, 0, DIRT_BITS, 0}},
    {"DNB TIGHT", {100, 46, 30, 75, 80, 30}, {40, 15, DIRT_SOFT, 30}},
    {"ROLLER", {82, 50, 34, 85, 90, 45}, {55, 10, DIRT_HARD, 45}},
    {"DNB FAT", {82, 38, 50, 62, 68, 25}, {30, 25, DIRT_SOFT, 40}},
    {"AMEN SNAP", {100, 62, 26, 90, 85, 20}, {20, 8, DIRT_SOFT, 20}},
    {"CROSS", {58, 40, 45, 70, 75, 75}, {60, 20, DIRT_HARD, 55}},
    {"CROSS FOLD", {64, 42, 40, 80, 72, 65}, {50, 18, DIRT_FOLD, 50}},
    {"CROSS SMASH", {68, 44, 38, 78, 80, 62}, {50, 14, DIRT_HARD, 65}}};
static const ppre_t PP_CP[] = {
    {"BUNKER CLAP", {80, 20, 70, 30, 50, 89}, {0, 0, DIRT_HARD, 100}},
    {"FURNACE CLAP", {80, 30, 60, 35, 60, 69}, {0, 0, DIRT_FOLD, 85}},
    {"DNB CLAP", {73, 52, 30, 70, 30, 30}, {0, 0, DIRT_SOFT, 30}},
    {"CROSS CLAP", {47, 45, 40, 65, 40, 60}, {0, 0, DIRT_HARD, 50}}};
static const ppre_t PP_HH[] = {
    {"DNB HAT", {83, 80, 12, 85, 82, 10}, {0, 0, DIRT_SOFT, 0}},
    {"DNB METAL", {100, 75, 15, 40, 75, 5}, {0, 0, DIRT_SOFT, 0}},
    {"CROSS HAT", {30, 78, 14, 80, 80, 50}, {0, 0, DIRT_HARD, 20}}};
static const struct { const ppre_t *p; uint32_t n; } PP_X[3] = {{PP_SN, 16u}, {PP_HH, 3u}, {PP_CP, 4u}};
#define PP_XN(v) PP_X[(v) % 3u].n
#else
#define PP_XN(v) 0u
#endif
#define PBK_N (DRF_BRK ? 4u : 0u)         /* (BREAK 1..4: the hits of its role in the break playing, round) */
#if DRF_BANK
#define PSY_N PERC_BANK_N(v)
#else
#define PSY_N (DRF_SYN ? PERC_PRESETS : 0u)
#endif
static int perc_smp(uint32_t v) { return perc_x(v)[PX_RSV] == PX_SAMPLE && kit_has >> (v % 3u) & 1u; }
#if LB_BHIT
static int perc_hb(uint32_t v) { return v < 2u && perc_x(v)[PX_RSV] == PX_HIT; }
#else
#define perc_hb(v) 0
#endif
static int perc_brk(uint32_t v) { return perc_x(v)[PX_RSV] == PX_BREAK || perc_hb(v) || (!DRF_SYN && !DRF_BANK && !perc_smp(v)); }
static uint32_t pp_n(uint32_t v) { return PBK_N + PSY_N + PP_XN(v) + (DRF_SMP ? kit_has >> (v % 3u) & 1u : 0u); }
static uint32_t pp_at(uint32_t v)        /* (the wheel's place of the SOUND playing) */
{
    const uint8_t *x = perc_x(v);
    return perc_hb(v) ? 0u : perc_brk(v) ? (uint32_t)(x[PX_PRE] - PP_BRK) % 4u : perc_smp(v) ? pp_n(v) - 1u
           : PSY_N ? PBK_N + (x[PX_PRE] < PSY_N + PP_XN(v) ? x[PX_PRE] : 0u) : 0u;
}
static const char *pp_name(uint32_t v, uint32_t n)
{
    static char t[13];
    if (n < PBK_N) {
        memcpy(t, "BREAK 1", 8);
        t[6] = (char)('1' + n);
        return t;
    }
    n -= PBK_N;
#if DRF_BANK
    if (n < PSY_N)
        return perc_bank_name(v, n);
#endif
#if DRF_SYN
    if (n < PSY_N)
        return PERC_PRESET_NAME[v % 3u][n];
#if DRF_XPRE
    if (n - PSY_N < PP_XN(v))
        return PP_X[v % 3u].p[n - PSY_N].name;
#endif
#endif
    kit_name(v, t);
    return t;
}
#if LB_BHIT
static void bh_name(uint32_t v, char *t);   /* (perchit.c) */
#endif
static const char *pp_now(uint32_t v)    /* (the SOUND playing; one the SNARE LAB's MAKE made has PX_PRE 0xFE) */
{
#if LB_BHIT
    static char t[20];
    if (perc_hb(v)) {
        bh_name(v, t);
        return t;
    }
#endif
    return perc_x(v)[PX_PRE] == 0xFEu && !perc_smp(v) ? "MADE" : pp_name(v, pp_at(v));
}
static void pp_put(perc_voice_t *pv, uint8_t *x, uint32_t v, uint32_t n)   /* a drum's memory: the wheel's n-th SOUND */
{
    static const uint8_t SP[6] = {85, 50, 35, 50, 50, 0};   /* (a hit or a sample: as recorded, dry) */
    float *P = (float *)(void *)pv;
    const uint8_t *p = SP;
    uint32_t j;
    memset(x, 0, PX_N);
    if (n < PBK_N) {
        x[PX_RSV] = PX_BREAK;
        x[PX_PRE] = (uint8_t)(PP_BRK + n);
    } else {
        n -= PBK_N;
        x[PX_PRE] = (uint8_t)n;
#if DRF_BANK
        if (n >= PSY_N)
#endif
#if DRF_SYN
        if (n < PSY_N) {
            perc_preset(pv, v, n);
            return;
        }
#if DRF_XPRE
        if (n - PSY_N < PP_XN(v)) {
            const ppre_t *e = &PP_X[v % 3u].p[n - PSY_N];
            p = e->p;
            memcpy(x, e->x, 4u);
        } else
#endif
#endif
            x[PX_RSV] = PX_SAMPLE;
    }
    for (j = 0; j < 6u; j++)
        P[j] = (float)p[j] * 0.01f;
    if (x[PX_RSV] == PX_SAMPLE)
        P[2] = 1.0f;
}
#if DRF_XPRE && DRF_SYN && DRF_BRK
/* the ten KITS a new FM-1 (and RESET DRUMS) begins with: the snare, the hat, the clap, each the wheel's n-th SOUND, and its LEVEL there: as they
 * come they stand up to 13 dB apart; so, each within 2 dB of its like in the nine others (host.c `kitlevels`; a sound changed: its LEVEL again) */
static const uint8_t KITS[PERC_MEMS][3] = {
    {4, 4, 5},                           /* 1 909 */
    {0, 0, 0},                           /* 2 BREAK: the snare, the hat, the ghost of the break playing */
    {7, 7, 7},                           /* 3 GABBER */
    {5, 5, 4},                           /* 4 808 */
    {19, 8, 10},                         /* 5 DNB */
    {23, 10, 11},                        /* 6 CROSS */
    {8, 9, 8},                           /* 7 SHRAPNEL */
    {11, 7, 9},                          /* 8 CONCRETE */
    {20, 8, 6},                          /* 9 AMEN SNAP */
    {16, 9, 7}};                         /* 10 GABBER BITS */
static const uint8_t KITL[PERC_MEMS][3] = {{80, 60, 70}, {100, 43, 100}, {37, 24, 48}, {91, 100, 74}, {81, 78, 63}, {54, 37, 39}, {69, 100, 44},
                                           {70, 24, 54}, {93, 78, 82}, {28, 100, 48}};
static void drum_kits(void)
{
    uint32_t v, m;
    for (v = 0; v < 3u; v++) {
        for (m = 0; m < PERC_MEMS; m++) {
            pp_put(perc_mem(v, m), perc_xm(v, m), v, KITS[m][v]);
            perc_mem(v, m)->level = (float)KITL[m][v] * 0.01f;
        }
        *perc_voice(v) = *perc_mem(v, *perc_slot(v) % PERC_MEMS);
    }
}
#endif
static float perc_dms(uint32_t v, float d)   /* (its decay, ms: a sample's fade, or its length) */
{
    if (!DRF_SYN || perc_smp(v) || perc_brk(v)) {
        const kit_ent_t *e = kit_ent(v);
        float f = perc_sample_ms(d);
        return f > 0.0f ? f : e && perc_smp(v) ? (float)e->len * 1000.0f / (float)e->rate : 400.0f;
    }
    return perc_decay_ms(v, d);
}

/* SOUND's wheel (SPEC 2.2, as the kick's PRESET): OWN, then pp_name's, an end each side. OWN is the drum as it was when the wheel left it, to the
 * last byte, kept until that drum's page opens again or another memory is in hand: one detent too many never loses a drum */
typedef struct { perc_voice_t v; uint8_t x[PX_N], lab[PL_N]; } drum_t;   /* (a drum whole, as a save holds it) */
static void drum_get(uint32_t v, drum_t *o)
{
    o->v = *perc_voice(v);
    memcpy(o->x, perc_x(v), PX_N);
    memcpy(o->lab, lab_cur(v), PL_N);
}
static void drum_put(uint32_t v, const drum_t *o)
{
    *perc_voice(v) = o->v;
    memcpy(perc_x(v), o->x, PX_N);
    memcpy(lab_cur(v), o->lab, PL_N);
}
static void drum_name(uint32_t v, uint32_t m, char *t)   /* SNARE 3 */
{
    t[0] = 0;
    text_cat(t, PERC_VOICE_NAME[v]);
    text_cat(t, " ");
    num_cat((int32_t)m + 1, t);
}
static struct { drum_t d; uint8_t kept; } dr_own[3];
static void perc_go(uint32_t v, uint32_t m)   /* (the drum's memory m in hand, the one left put away) */
{
    uint8_t *s = perc_slot(v);
    *perc_mem(v, *s) = *perc_voice(v);
    *s = (uint8_t)(m % PERC_MEMS);
    *perc_voice(v) = *perc_mem(v, *s);
    dr_own[v].kept = 0u;
}
static uint32_t perc_next(uint32_t v, int32_t d) { return *perc_slot(v) % PERC_MEMS + (d > 0 ? 1u : PERC_MEMS - 1u); }
/* A DRUM TURNED IS HEARD (25 Dec 2026): a new FM-1 has no pattern written, and its snare's knobs were silent. While it plays and the pattern in hand has no
 * step of this drum, a hand's turn on its page plays it once, 80 ms after the last detent (each 250 ms of a long turn). Stopped: white keys 2 to 4 */
#ifdef PLAT_HOST
static uint32_t dr_heard;                /* (how many so far: the tests) */
#endif
static uint32_t dr_due, dr_due0;         /* (when, 0 none; the first detent's) */
static uint32_t dr_wrote(uint32_t v)     /* (the pattern in hand has a step of it) */
{
    uint32_t i, pk = 0u;
    for (i = 0; i < drum_bars(pat_now(), v + 1u); i++)
        pk |= drum_bar(pat_now(), v + 1u, i);
    return pk;
}
static void dr_hear(void)
{
    uint32_t n = plat_ms();
    if (!LAY_HEAR || !playing_now() || dr_wrote(ui.pvoice % 3u))
        return;
    if (!dr_due)
        dr_due0 = n;
    dr_due = n + 80u;
    if ((int32_t)(dr_due - dr_due0) > 250)
        dr_due = dr_due0 + 250u;
    dr_due |= 1u;
}
static void dr_hear_poll(void)
{
    if (!dr_due || (int32_t)(plat_ms() - dr_due) < 0)
        return;
    dr_due = 0u;
    if (ROW[pg_row()].door == D_DR && playing_now()) {
        perc_hit(ui.pvoice % 3u);
#ifdef PLAT_HOST
        dr_heard++;
#endif
    }
}
static void perc_mem_turn(uint32_t v, int32_t d)
{
    char t[4];
    v %= 3u;
    perc_go(v, perc_next(v, d));
    int_text((int32_t)*perc_slot(v) + 1, t);
    app_say(PERC_VOICE_NAME[v], t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    changed();
}
static void dr_lab(uint32_t v)           /* (a drum made in a LAB of 0.9.138 says what it plays, once a power-on) */
{
    static uint32_t said;
    uint32_t b = 1u << (v * PERC_MEMS + *perc_slot(v) % PERC_MEMS), j, any = 0u;
    for (j = 0; j < PL_N; j++)
        any |= lab_cur(v)[j];
    if (LAY_NO_LABPG && any && !(said & b) && !perc_smp(v) && !perc_brk(v)) {
        said |= b;
        foot_say(DR_LAB);
    }
}
static int perc_kit_turn(int32_t d)      /* PRESETS: the KIT, the three drums' memories of that number */
{
    uint32_t v, n = perc_next(ui.pvoice % 3u, d);
    char t[4];
    for (v = 0; v < 3u; v++)
        perc_go(v, n);
    int_text((int32_t)(n % PERC_MEMS) + 1, t);
    app_say("KIT", t);
    dr_hear();
    dr_lab(ui.pvoice % 3u);
    changed();
    return 1;
}

#if !LAY_NO_LABPG && !LB_CUT_DRUMS
#define DR_ISLAB(p) (DR_Q(p) > 2u && DR_Q(p) != 10u)   /* (and DR_PN 3 + n: the LAB's page n) */
#include "perclab.c"
#else
#define DR_ISLAB(p) 0
#define lab_np(v) 0u
#define lab_name(v, pg, k) 0
#define lab_value(v, pg, k, t) (void)0
#define lab_norm(v, pg, k) 0.0f
#define lab_turn(v, pg, k, d) (void)0
#endif

/* THE DOOR: SNARE 0 1, HAT 2 3, CLAP 4 5. A card is a function, DF_*: perc_voice_t's six by their place, its extras (perc_x: DROP, TIME,
 * DIRT, LIFT, ROOM) by theirs, the open hat's two, the wheel. The Studio's numbers: 0 to 3 are 0.9.138's four parts, their knobs where they were
 * (dr_old, ui/studio.c ed_enter), these two pages have DR_NUM + 0, + 1 */
enum { DF_LEVEL, DF_TUNE, DF_DECAY, DF_TONE, DF_SNAP, DF_DRIVE, DF_X, DF_DROP = DF_X, DF_TIME, DF_DIRT, DF_LIFT, DF_ROOM, DF_OHD, DF_OHL,
       DF_SOUND,
#if LB_BHIT
       DF_HBRK, DF_HIT,                  /* (perchit.c's) */
#endif
       DF_NO };
#define DR_NUM 11u
static uint8_t dr_old;                   /* (a number of before is asked: 1 + it) */
static uint32_t dr_f(uint32_t p, uint32_t k)
{
#if LB_BHIT
    static const uint8_t H[4] = {DF_HBRK, DF_HIT, DF_DECAY, DF_LEVEL};
    if (!dr_old && DR_Q(p) == 10u)
        return H[k & 3u];
#endif
    static const uint8_t F[6][4] = {{DF_SOUND, DF_DRIVE, DF_DECAY, DF_LEVEL}, {DF_TUNE, DF_TONE, DF_SNAP, DF_DIRT},
                                    {DF_LEVEL, DF_TUNE, DF_DECAY, DF_TONE}, {DF_SNAP, DF_DRIVE, DF_SOUND, DF_DIRT},   /* (.. 0.9.138's) */
                                    {DF_DROP, DF_TIME, DF_LIFT, LAY_NO_ROOM ? DF_NO : DF_ROOM}, {DF_SOUND, DF_NO, DF_LEVEL, DF_DECAY}};
    uint32_t v = p / DR_PN, f = F[dr_old ? dr_old + 1u : !LAY_NO_LABPG && DR_Q(p) == 2u ? 4u : DR_Q(p) & 1u][k & 3u];
    if (v == PV_HAT && (f == DF_DROP || f == DF_TIME || (f == DF_DIRT && !dr_old && LAY_NO_LABPG)))   /* (ROOM has it, with the LABs' pages) */
        return f == DF_TIME ? DF_OHL : DF_OHD;
    return f < DF_DIRT && f >= DF_X && (v || perc_smp(v) || perc_brk(v)) ? DF_NO : f;   /* (DROP, TIME: the synthetic snare's) */
}
static uint8_t *dr_b(uint32_t p, uint32_t f) { return f < DF_OHD ? &perc_x(p / DR_PN)[f - DF_X] : f == DF_OHD ? &set2.ohd : &set2.ohl; }
static uint32_t dr_i(uint32_t p, uint32_t f)   /* (a byte's value) */
{
    return f == DF_OHD ? oh_dec() : f == DF_OHL ? oh_lvl() : f == DF_DIRT ? *dr_b(p, f) % DIRT_N : *dr_b(p, f);
}
#if LB_BHIT
static uint8_t post_st;                  /* (main.c) */
static uint32_t pw_sig;
#include "perchit.c"
#endif
static uint32_t dr_at(uint32_t v) { return dr_own[v].kept || dr_old ? 1u + pp_at(v) : 0u; }   /* (the wheel's place, 0 OWN; none by a number of before) */
static const char *dr_name(uint32_t p, uint32_t k)
{
    static const char *const N[DF_NO + 1] = {"LEVEL", "TUNE", "DECAY", "TONE", "SNAP", "DRIVE", "DROP", "TIME", "DIRT", "LIFT", "ROOM", "OH DECAY",
                                             "OH LEVEL", "SOUND",
#if LB_BHIT
                                             "BREAK", "SNARE",
#endif
                                             0};
    uint32_t v = p / DR_PN, f = dr_f(p, k);
    int smp = perc_smp(v) || perc_brk(v);
    if (DR_ISLAB(p))
        return lab_name(v, DR_Q(p) - 3u, k);
#if LB_BHIT
    if (f == DF_HIT && v)
        return "HAT";
#endif
    if (f == DF_SNAP)                    /* (the synthesis's alone: a hit, a sample: no card) */
        return smp ? 0 : v == PV_HAT ? "CUT" : v == PV_CLAP ? "SPREAD" : N[f];
    return f == DF_TONE && v == PV_HAT && !smp ? "NOISE" : f == DF_SOUND && dr_old ? "PRESET" : N[f];
}
static float dr_norm(uint32_t p, uint32_t k)
{
    uint32_t v = p / DR_PN, f = dr_f(p, k);
    if (DR_ISLAB(p))
        return lab_norm(v, DR_Q(p) - 3u, k);
    if (f == DF_NO)
        return -1.0f;
#if LB_BHIT
    if (f == DF_HBRK || f == DF_HIT)
        return bh_norm(v, f);
#endif
    if (f == DF_SOUND)
        return (float)dr_at(v) / (float)pp_n(v);
    if (f >= DF_X)
        return (float)dr_i(p, f) / (f == DF_DIRT ? (float)(DIRT_N - 1u) : 100.0f);
    if ((f == DF_TUNE || f == DF_TONE) && (perc_smp(v) || perc_brk(v)))   /* (as recorded in the middle) */
        foot_bip = 1u;
    return ((float *)(void *)perc_voice(v))[f];
}
static void dr_value(uint32_t p, uint32_t k, char *t)
{
    uint32_t v = p / DR_PN, f = dr_f(p, k), b = f >= DF_X && f < DF_SOUND ? dr_i(p, f) : 0u;
    int smp = perc_smp(v) || perc_brk(v);
    uint8_t bip = foot_bip;              /* (dr_norm's, the card's own to say) */
    float x = dr_norm(p, k), ms = 0.0f;
    int32_t n;
    foot_bip = bip;
    t[0] = 0;
    if (DR_ISLAB(p)) {
        lab_value(v, DR_Q(p) - 3u, k, t);
        return;
    }
#if LB_BHIT
    if (f == DF_HBRK || f == DF_HIT) {
        bh_value(v, f, t);
        return;
    }
#endif
    if (f == DF_SOUND)
        text_cat(t, dr_at(v) ? pp_now(v) : "OWN");
    else if (f == DF_DIRT)
        text_cat(t, DIRT_NAME[b]);
    else if (f == DF_DECAY || f == DF_OHD) {
        if (smp && perc_sample_ms(x) <= 0.0f)
            text_cat(t, "FULL");
        else
            ms = perc_dms(v, x);
    } else if (f >= DF_X && f < DF_OHD && !b)
        text_cat(t, "OFF");
    else if (f == DF_DROP) {             /* (x1.7 .. x6, the body's start over its note) */
        text_cat(t, "X");
        tenths_text((int32_t)(17.0f + 0.43f * (float)b + 0.5f), t + 1);
    } else if (f == DF_TIME)
        ms = 3.0f * brk_exp2f_c((float)b * (1.0f / 18.0f));
    else if (f == DF_TUNE && !smp)
        hz_text(perc_tune_hz(v, x), t);
    else if (smp && (f == DF_TUNE || f == DF_TONE)) {   /* (semitones, +-12; left darker, right thinner) */
        n = (int32_t)((x - 0.5f) * (f == DF_TUNE ? 24.0f : 200.0f) + (x < 0.5f ? -0.5f : 0.5f));
        text_cat(t, f == DF_TUNE ? n > 0 ? "+" : "" : n < -4 ? "DARK " : n > 4 ? "THIN " : "OPEN");
        if (f == DF_TUNE || n < -4 || n > 4)
            num_cat(f == DF_TONE && n < 0 ? -n : n, t);
        text_cat(t, f == DF_TUNE ? " ST" : "");
    } else if (f < DF_NO)
        pct_text(x, t);
    if (ms > 0.0f) {
        num_cat((int32_t)(ms + 0.5f), t);
        text_cat(t, " MS");
    }
}
static void dr_turn(uint32_t p, uint32_t k, int32_t d)
{
    uint32_t v = p / DR_PN, f = dr_f(p, k);
    char t[16];
    if (DR_ISLAB(p)) {
        lab_turn(v, DR_Q(p) - 3u, k, d);
        dr_hear();
        return;
    }
#if LB_BHIT
    if (f == DF_HBRK || f == DF_HIT)
        bh_turn(v, f, d);
    else
#endif
    if (f < DF_X)
        ((float *)(void *)perc_voice(v))[f] = knob_f(((float *)(void *)perc_voice(v))[f], d, 0.02f, 0.0f, 1.0f);
    else if (f < DF_SOUND) {
        int32_t n = (int32_t)dr_i(p, f);
        n = f == DF_DIRT ? clamp(n + d, 0, DIRT_N - 1) : clamp(n + 2 * d, 0, 100);
        *dr_b(p, f) = (uint8_t)(n + (f >= DF_OHD));   /* (the open hat's two: 1 + theirs, 0 a save that has none) */
    } else {
        uint32_t at = dr_at(v), n = (uint32_t)clamp((int32_t)at + d, dr_old != 0u, (int32_t)pp_n(v));
        if (n != at) {
            if (!dr_own[v].kept)
                drum_get(v, &dr_own[v].d);
            dr_own[v].kept = n != 0u;
            if (n) {
                pp_put(perc_voice(v), perc_x(v), v, n - 1u);
                memset(lab_cur(v), 0, PL_N);   /* (a sound as it comes: no LAB's of the one before) */
            } else
                drum_put(v, &dr_own[v].d);
        }
    }
    dr_open = f == DF_OHD;
    dr_value(p, k, t);
    app_say(dr_name(p, k), t);
    changed();
    dr_hear();
}
#define perc_knob_f(i) dr_norm(ui.pvoice % 3u * DR_PN + perc_pg(), (uint32_t)(i))   /* (the VST's core names it) */

/* the picture: one hit, its lows, mids and highs in colour (kv_rgb, the kick's: never on the screen together), its
 * DECAY marked; its name, its SOUND; at the foot the four drums */
#define PW_W 232u
#define PW_MID 66
#define PW_AMP 48
static uint32_t pw_sig = 1u, pw_ms = 300u, pw_job_sig, pw_job_ms;
static uint8_t pw_job;
static void pw_poll(void)
{
    uint32_t t0 = plat_ms();
    dr_hear_poll();
    if (!pw_job)
        return;
    if (ui.page != PG_PERC) {
        pw_job = 0u;
        return;
    }
    while (!perc_pic_step(256u))
        if (plat_ms() - t0 >= KV_BUDGET_MS)
            return;
    pw_job = 0u;
    pw_sig = pw_job_sig;
    pw_ms = pw_job_ms;
    memcpy(kv_rgb, kv_rgb_n, sizeof kv_rgb);
    kv_sig = 0u;
    ui.redraw |= RG_BLOCKS;
}
static void perc_picture(int32_t top)
{
    uint32_t v = ui.pvoice % 3u, i, pk = 1u;
    float dms = perc_dms(v, perc_voice(v)->decay);
    int32_t dx = 4 + (int32_t)(dms / (float)pw_ms * (float)PW_W), y;
    char t[24];
    cv_oy = -top;
    cv_rect(4, PW_MID, PW_W, 1, C_LINE);
    for (i = 0; i < PW_W; i++)
        pk = kv_rgb[i][3] > pk ? kv_rgb[i][3] : pk;
    for (i = 0; i < PW_W; i++) {
        const uint8_t *c = kv_rgb[i];
        uint32_t h = (uint32_t)c[3] * (uint32_t)PW_AMP / pk;
        if (h && (c[0] | c[1] | c[2]))
            wave_col(4 + (int32_t)i, PW_MID, (int32_t)h, c[0], c[1], c[2], 120u + (uint32_t)c[3] * 135u / pk, ws_style(), 1);
    }
    if (dx < 4 + (int32_t)PW_W)
        for (y = 18; y < PW_MID + PW_AMP; y += 4)
            cv_rect(dx, y, 1, 2, C_AMB);
    drum_name(v, *perc_slot(v), t);
    cv_text(6, 2, &FONT_B, t, C_WHITE);
    t[0] = 0;
    text_cat(t, pp_now(v));
    cv_text(234 - text_w(&FONT_XS, t), 4, &FONT_XS, t, C_AMB);
    if (!dr_wrote(v)) {                  /* (what is turned here is heard once, and isn't in this pattern: NO SNARE IN P1: SEQ, under the wave) */
        t[0] = 0;
        text_cat(t, "NO ");
        text_cat(t, PERC_VOICE_NAME[v]);
        text_cat(t, DR_INP);
        int_text((int32_t)pat_cur() + 1, t + text_n(t));
        text_cat(t, WY_KICK2);
        cv_text(4, 114, &FONT_XS, t, C_HI);
    }
    cv_oy = 0;
}
static void draw_perc(const brk_status_t *st)
{
    uint32_t v = ui.pvoice % 3u, top, end = pg_end() - 44u, sig;
    drum_t d;
    drum_get(v, &d);
    sig = sig_of(&d, sizeof d) ^ (v | kit_has << 2 | ez_idx() << 5 | (uint32_t)set.brk << 8) * 2654435761u;
    if (kv_sig)
        pw_sig = sig + 1u;
    if (sig != pw_sig && !pw_job) {
        pw_job = 1u;
        pw_job_sig = sig;
        pw_job_ms = ez_idx() ? EZ_MS[ez_idx()] : v == 1u ? 200u : 400u;   /* (a time of its own, twice it when longer: DECAY turned down is
                                          * a shorter wave; it was 1.4 times the decay, the same width whatever it was) */
        while (pw_job_ms < 900u && !ez_idx() && (float)pw_job_ms < 1.15f * perc_dms(v, perc_voice(v)->decay))
            pw_job_ms = pw_job_ms * 2u < 900u ? pw_job_ms * 2u : 900u;
        lu_cancel();
        perc_pic_start(v, perc_voice(v), kv_rgb_n, PW_W, pw_job_ms);
        pw_poll();
    }
    (void)st;
    for (top = 0; top < end; top += 60u) {   /* (over the lower row, SOUND and SHAPE) */
        cv_begin(240, end - top < 60u ? end - top : 60u, C_BLACK);
        perc_picture((int32_t)top);
        cv_blit(0, 44u + top);
    }
}

#if LB_CUT_DRUMS
static const page_t DR_DOOR = {.name = no_name, .draw = no_draw};   /* (the CUSTOMs: no snare, no hat, no clap; EDIT is KICK, BREAK) */
#else
static void dr_in(uint32_t p)            /* (page.c pg_seen: ui.pgr is the line shown before, + 1: from another one, the drum as found is OWN) */
{
    if (ui.pgr != R_SN + 1u + p / DR_PN)
        dr_own[p / DR_PN].kept = 0u;
    dr_lab(p / DR_PN);
}
static void perc_clip(void);             /* (main.c: SEL + ARP) */
static int8_t clip_pv;
static int dr_copy(void)
{
    perc_clip();
    if (clip_pv < 0)                     /* (pasted: another drum in hand) */
        dr_own[ui.pvoice % 3u].kept = 0u;
    return 1;
}
static int dr_clear(void)
{
    foot_say(DR_WHOLE);
    return 1;
}
static void dr_draw(const brk_status_t *st, uint32_t now)
{
    (void)now;
    draw_perc(st);
}
static const page_t DR_DOOR = {
#if !LAY_NO_LABPG
    .say = LP_SAY, .part = LP_PART, .wait = lp_wait,
#else
    .say = DR_SAY, .part = DR_PART,
#endif
    .in = dr_in, .name = dr_name, .value = dr_value, .norm = dr_norm, .turn = dr_turn, .presets = perc_kit_turn,
    .white = kp_white, .clear = dr_clear, .copy = dr_copy, .draw = dr_draw};
#endif
#if defined(PLAT_HOST) && !LB_CUT_DRUMS
static float kweight(const float *x, uint32_t n, float *st)   /* (BS.1770's two filters at 44.1 kHz, st 4 floats: the squares' sum) */
{
    float e = 0.0f, y, z;
    uint32_t i;
    for (i = 0; i < n; i++) {
        y = 1.5308412f * x[i] + st[0];
        st[0] = -2.6509800f * x[i] + 1.6636551f * y + st[1];
        st[1] = 1.1690791f * x[i] - 0.7125954f * y;
        z = y + st[2];
        st[2] = -2.0f * y + 1.9891697f * z + st[3];
        st[3] = y - 0.9891991f * z;
        e += z * z;
    }
    return e;
}
static int dr_cmd(const char *cmd, const char *a, const char *b)
{
    if (!strcmp(cmd, "drold")) {         /* drold V.PART.K.D NAME=VALUE: what 0.9.138's part 0-3 of drum V has on its knob K (1-4), turned D first, as
                                          * the Studio asks it (spaces as _) */
        int v = 0, p = 0, k = 1, d = 0, bad;
        char t[48], w[24];
        const char *n;
        uint32_t i;
        sscanf(a, "%d.%d.%d.%d", &v, &p, &k, &d);
        dr_old = (uint8_t)(p + 1);
        if (d)
            dr_turn((uint32_t)v * DR_PN, (uint32_t)k - 1u, d);
        n = dr_name((uint32_t)v * DR_PN, (uint32_t)k - 1u);
        dr_value((uint32_t)v * DR_PN, (uint32_t)k - 1u, w);
        dr_old = 0u;
        snprintf(t, sizeof t, "%s%s%s", n ? n : "-", n ? "=" : "", n ? w : "");
        for (i = 0; t[i]; i++)
            t[i] = t[i] == ' ' ? '_' : t[i];
        bad = strcmp(t, b) != 0;
        host_fails += bad;
        printf("%s drold %s %s%s%s\n", bad ? "FAIL" : "  ok", a, t, bad ? ", expected " : "", bad ? b : "");
        return 1;
    }
    if (!strcmp(cmd, "kitlevels")) {     /* kitlevels [R [NAMES]]: the ten kits' drums, each heard four times by the drums' own render, over 200 ms, as
                                          * BS.1770 weighs them (dB); R: over the kits, each drum's loudest and quietest within R dB */
        static const char *const PV[3] = {"snare", "hat", "clap"};
        uint32_t v, m, i, j, was[3];
        float lo[3] = {99.0f, 99.0f, 99.0f}, hi[3] = {-99.0f, -99.0f, -99.0f};
        for (v = 0; v < 3u; v++)
            *perc_mem(v, was[v] = *perc_slot(v)) = *perc_voice(v);
        for (m = 0; m < PERC_MEMS; m++) {
            printf("  KIT %2u", m + 1u);
            for (v = 0; v < 3u; v++) {
                float x[APP_BLOCK], st[4] = {0}, e = 0.0f, l;
                uint32_t s = *perc_slot(v);
                *perc_slot(v) = (uint8_t)m;
                *perc_voice(v) = *perc_mem(v, m);
                perc_apply();
                for (j = 0; j < 4u; j++) {
                    perc_hit(v);
                    for (i = 0; i < 172u; i++) {      /* (a second: its end silent) */
                        perc_render(x, APP_BLOCK, 0, 0, 0u);
                        l = kweight(x, APP_BLOCK, st);
                        e += i < 34u ? l : 0.0f;
                    }
                }
                l = 3.0103f * brk_log2f(e / (4.0f * 34.0f * (float)APP_BLOCK) + 1e-12f) - 0.691f;
                lo[v] = l < lo[v] ? l : lo[v];
                hi[v] = l > hi[v] ? l : hi[v];
                printf("  %s %6.2f %-12s", PV[v], (double)l, pp_name(v, pp_at(v)));
                *perc_slot(v) = (uint8_t)s;
            }
            printf("\n");
        }
        for (v = 0; v < 3u; v++) {
            *perc_voice(v) = *perc_mem(v, was[v]);
            i = a[0] && hi[v] - lo[v] > (float)atof(a);
            host_fails += i;
            printf("%s kitlevels %s: %.2f dB from the quietest to the loudest\n", i ? "FAIL" : "  ok", PV[v], (double)(hi[v] - lo[v]));
        }
        perc_apply();
        return 1;
    }
    if (!strcmp(cmd, "drsum")) {         /* drsum keep|same: every byte that is the drums' (their memories, the ones in hand, their extras, their LABs) */
        static uint32_t was;
        uint32_t v, h = sig_of(set.pslot, sizeof set.pslot) ^ sig_of(set2.slab, (uint32_t)(set2.bc - set2.slab[0])) * 3u ^ set2.ohd * 77u ^ set2.ohl * 7u;
        int bad;
        for (v = 0; v < 3u; v++) {
            uint32_t m;
            h = h * 31u ^ sig_of(perc_voice(v), sizeof(perc_voice_t));
            for (m = 0; m < PERC_MEMS; m++)
                h = h * 31u ^ sig_of(m == *perc_slot(v) ? perc_voice(v) : perc_mem(v, m), sizeof(perc_voice_t)) ^ sig_of(perc_xm(v, m), PX_N) * 5u;
        }
        bad = strcmp(a, "keep") && h != was;
        if (!strcmp(a, "keep"))
            was = h;
        host_fails += bad;
        printf("%s drums %s\n", bad ? "FAIL" : "  ok", a);
        return 1;
    }
    if (!strcmp(cmd, "drlab")) {         /* drlab V N: drum V's memory in hand (0 snare, 1 hat, 2 clap) has a LAB in it, as a save of 0.9.138 may: its
                                          * twenty-four bytes N; 254: its MAKE made it */
        memset(lab_cur((uint32_t)atoi(a) % 3u), atoi(b), PL_N);
        if (atoi(b) == 254)
            perc_x((uint32_t)atoi(a) % 3u)[PX_PRE] = 254u;
        return 1;
    }
    return 0;
}
static int dr_probe(const char *name, int *v)   /* psn, phh, pcp: the memory each drum has in hand, 1-10; pown: SOUND's wheel is on OWN; plab: the
                                          * first byte of its LAB */
{
    if (!strcmp(name, "dheard"))         /* (drums heard by a turn alone, a pattern without them playing) */
        return *v = (int)dr_heard, 1;
#if LB_BHIT                              /* (bhkey: the hit kept of the drum shown, 1 + its break * 256 + which; bhn: how many its break has; bhsum: its samples) */
    {
        uint32_t w = ui.pvoice % 2u;
        if (!strcmp(name, "bhkey"))
            return *v = bh.key[w], 1;
        if (!strcmp(name, "bhn"))
            return *v = bh.n[w], 1;
        if (!strcmp(name, "bhsum"))
            return *v = (int)(sig_of(bh_d + (w ? BH_SN / 2u : 0u), BH_N(w) / 2u) & 0xFFFFFFu), 1;
        if (!strcmp(name, "bhat"))
            return *v = (int)bh.at, 1;
    }
#endif
    static const char *const N[5] = {"psn", "phh", "pcp", "pown", "plab"};
    uint32_t i;
    for (i = 0; i < 5u; i++)
        if (!strcmp(name, N[i]))
            return *v = i < 3u ? *perc_slot(i) + 1 : i == 3u ? !dr_own[ui.pvoice % 3u].kept : *lab_cur(ui.pvoice % 3u), 1;
    return 0;
}
#endif
