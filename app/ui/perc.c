/* SPDX-License-Identifier: MPL-2.0 */
/* the drums' pages, small (map-drums' prototype; part of app.c's unity). One page a drum for everybody: SOUND (the
 * break's own hits first, then the built-in ones, then the player's sample), DRIVE, DECAY, LEVEL; EXPERT's second: TUNE,
 * TONE, SNAP (the hat's CUT, the clap's SPREAD), DIRT, DRIVE's kind (the hat's OH DECAY). PRESETS the KIT 1-10: the three
 * drums' memories together (one of them alone: SEQ's lane K2) */
#define PERC_NPG (DRF_SHAPE ? 2u : 1u)
#define PP_PRESET_PAGE 0u
static const char *const PPAGE_NAME[2] = {"SOUND", "SHAPE"};
static const uint8_t PSECT_PG0[2] = {0, 1}, PSECT_NP[2] = {1, 1};
#define PSECT_NAME PPAGE_NAME
static uint32_t perc_pg(void) { return NOVICE ? 0u : ui.ppage % PERC_NPG; }
static uint32_t psects(void) { return PERC_NPG; }
static uint32_t psect_cur(void) { return perc_pg(); }
static const char *ppage_name(uint32_t v, uint32_t pg) { (void)v; return PPAGE_NAME[pg % PERC_NPG]; }
static void perc_pg_set(uint32_t pg) { ui.ppage = (uint8_t)(pg % PERC_NPG); }
static void perc_algo(int32_t d) { (void)d; perc_pg_set(perc_pg() + 1u); }
static const char *perc_kname(uint32_t v, uint32_t pg, int i)
{
    static const char *const N[8] = {"SOUND", "DRIVE", "DECAY", "LEVEL", "TUNE", "TONE", "SNAP", "DIRT"};
    static const char *const H[4] = {"TUNE", "NOISE", "CUT", "OH DECAY"};
    if (!pg || v == PV_SNARE)
        return N[pg * 4u + (uint32_t)i];
    return v == PV_HAT ? H[i] : i == 2 ? "SPREAD" : N[4 + i];
}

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
static int perc_brk(uint32_t v) { return perc_x(v)[PX_RSV] == PX_BREAK || (!DRF_SYN && !DRF_BANK && !perc_smp(v)); }
static uint32_t pp_n(uint32_t v) { return PBK_N + PSY_N + PP_XN(v) + (DRF_SMP ? kit_has >> (v % 3u) & 1u : 0u); }
static uint32_t pp_at(uint32_t v)        /* (the wheel's place of the SOUND playing) */
{
    const uint8_t *x = perc_x(v);
    return perc_brk(v) ? (uint32_t)(x[PX_PRE] - PP_BRK) % 4u : perc_smp(v) ? pp_n(v) - 1u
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
/* the ten KITS a new FM-1 (and RESET DRUMS) begins with, each three SOUNDS of the wheels: 909, the break's own hits,
 * GABBER, 808, DNB, CROSS, SHRAPNEL, CONCRETE, AMEN SNAP, GABBER BITS (to choose by ear) */
static const uint8_t KITS[PERC_MEMS][3] = {{4, 4, 5}, {0, 0, 0}, {7, 7, 7}, {5, 5, 4}, {19, 8, 10}, {23, 10, 11}, {8, 9, 8},
                                           {11, 7, 9}, {20, 8, 6}, {16, 9, 7}};
static void drum_kits(void)
{
    uint32_t v, m;
    for (v = 0; v < 3u; v++)
        for (m = 0; m < PERC_MEMS; m++)
            pp_put(perc_mem(v, m), perc_xm(v, m), v, KITS[m][v]);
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

static void page_say(void);
static void perc_sect_turn(int32_t d)
{
    (void)d;
    perc_pg_set(perc_pg() + 1u);
    page_say();
    ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
}
static void perc_mem_turn(uint32_t v, int32_t d)
{
    uint8_t *s = perc_slot(v);
    char t[4];
    v %= PERC_VOICES;
    *perc_mem(v, *s) = *perc_voice(v);
    *s = (uint8_t)((*s % PERC_MEMS + (d > 0 ? 1u : PERC_MEMS - 1u)) % PERC_MEMS);
    *perc_voice(v) = *perc_mem(v, *s);
    int_text((int32_t)*s + 1, t);
    app_say(PERC_VOICE_NAME[v], t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    changed();
}
static void perc_kit_turn(int32_t d)     /* PRESETS: the KIT, the three drums' memory of that number */
{
    uint32_t v, n = (*perc_slot(ui.pvoice % 3u) % PERC_MEMS + (d > 0 ? 1u : PERC_MEMS - 1u)) % PERC_MEMS;
    char t[4];
    for (v = 0; v < 3u; v++) {
        uint8_t *s = perc_slot(v);
        *perc_mem(v, *s) = *perc_voice(v);
        *s = (uint8_t)n;
        *perc_voice(v) = *perc_mem(v, n);
    }
    int_text((int32_t)n + 1, t);
    app_say("KIT", t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    changed();
}
static float *perc_param(uint32_t id)    /* (the knob's place in perc_voice_t: SOUND and DIRT none) */
{
    static const uint8_t AT[8] = {9, 5, 2, 0, 1, 3, 4, 9};
    return AT[id] > 5u ? 0 : (float *)(void *)perc_voice(ui.pvoice) + AT[id];
}
static uint32_t perc_id(int i) { return perc_pg() * 4u + (uint32_t)(i & 3); }
static float perc_knob_f(int i)          /* 0..1: its card's bar */
{
    uint32_t v = ui.pvoice % 3u, id = perc_id(i);
    float *p = perc_param(id);
    if (p)
        return *p;
    if (!id)
        return (float)pp_at(v) / (float)(pp_n(v) - 1u);
    return v == PV_HAT ? (float)oh_dec() * 0.01f : (float)(perc_x(v)[PX_DIRT] % DIRT_N) / (float)(DIRT_N - 1u);
}
static void perc_value(int i, char *t)
{
    uint32_t v = ui.pvoice % 3u, id = perc_id(i);
    int smp = !DRF_SYN || perc_smp(v) || perc_brk(v);
    float f = perc_knob_f(i);
    t[0] = 0;
    if (!id)
        text_cat(t, pp_name(v, pp_at(v)));
    else if (id == 4u && !smp)
        hz_text(perc_tune_hz(v, f), t);
    else if (id == 4u) {                 /* (semitones, +-12) */
        int32_t st = (int32_t)((f - 0.5f) * 24.0f + (f < 0.5f ? -0.5f : 0.5f));
        if (st > 0)
            text_cat(t, "+");
        int_text(st, t + (st > 0));
        text_cat(t, " ST");
    } else if (id == 2u || (id == 7u && v == PV_HAT)) {
        if (smp && perc_sample_ms(f) <= 0.0f)
            text_cat(t, "FULL");
        else {
            int_text((int32_t)(perc_dms(v, f) + 0.5f), t);
            text_cat(t, " MS");
        }
    } else if (id == 5u && smp) {        /* (left darker, right thinner) */
        int32_t n = (int32_t)((f - 0.5f) * 200.0f + (f < 0.5f ? -0.5f : 0.5f));
        text_cat(t, n < -4 ? "DARK " : n > 4 ? "THIN " : "OPEN");
        if (n < -4 || n > 4)
            int_text(n < 0 ? -n : n, t + 5);
    } else if (id == 6u && smp)
        text_cat(t, "-");                /* (the synthesis's alone) */
    else if (id == 7u)
        text_cat(t, DIRT_NAME[perc_x(v)[PX_DIRT] % DIRT_N]);
    else
        pct_text(f, t);
}
static void perc_turn(int i, int32_t d)
{
    uint32_t v = ui.pvoice % 3u, id = perc_id(i);
    float *p = perc_param(id);
    char t[16];
    if (p)
        *p = knob_f(*p, d, 0.02f, 0.0f, 1.0f);
    else if (!id) {
        uint32_t n = pp_n(v);
        pp_put(perc_voice(v), perc_x(v), v, (pp_at(v) + (d > 0 ? 1u : n - 1u)) % n);
    } else if (v == PV_HAT)
        set2.ohd = (uint8_t)(1 + clamp((int32_t)oh_dec() + d * 2, 0, 100));
    else
        perc_x(v)[PX_DIRT] = (uint8_t)clamp((int32_t)perc_x(v)[PX_DIRT] + (d > 0 ? 1 : -1), 0, DIRT_N - 1);
    perc_value(i, t);
    app_say(perc_kname(v, perc_pg(), i & 3), t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    set_dirty = 1u;
    changed();
}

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
static void perc_picture(const brk_status_t *st, int32_t top)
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
    t[0] = 0;
    text_cat(t, PERC_VOICE_NAME[v]);
    text_cat(t, " ");
    int_text((int32_t)*perc_slot(v) + 1, t + text_n(t));
    cv_text(6, 2, &FONT_B, t, C_WHITE);
    t[0] = 0;
    text_cat(t, pp_name(v, pp_at(v)));
    cv_text(234 - text_w(&FONT_XS, t), 4, &FONT_XS, t, C_AMB);
    for (i = 0; i < NDRUMS; i++) {
        int32_t x = 4 + (int32_t)i * 59;
        int sel = i == ui.einst, hit = ui.aud_d == i && plat_ms() - ui.aud_t < 150u;
        cv_rect(x, PW_MID + PW_AMP + 7, 55, 12, hit ? C_HI : sel ? C_BLOCK_HI : C_BLOCK);
        cv_text(x + 3, PW_MID + PW_AMP + 7, &FONT_T, DRUM_NAME[i], hit ? C_BLACK : sel ? C_WHITE : C_GRAY);
        if (!st->playing) {
            char kn[2] = {(char)('1' + i), 0};
            cv_text(x + 52 - text_w(&FONT_T, kn), PW_MID + PW_AMP + 7, &FONT_T, kn, hit ? C_BLACK : C_DIM);
        }
    }
    cv_oy = 0;
}
static void perc_cards(void)
{
    uint32_t i;
    char t[16];
    cv_begin(240, KV_CARDS, C_BLACK);
    for (i = 0; i < 4u; i++) {
        perc_value((int)i, t);
        big_card(2 + (int32_t)i * 60, (int32_t)KV_CARDS - 2, perc_kname(ui.pvoice % 3u, perc_pg(), (int)i), t, perc_knob_f((int)i));
    }
    cv_blit(0, 44u + KV_PH);
}
static void draw_perc(const brk_status_t *st)
{
    uint32_t v = ui.pvoice % 3u, top;
    uint32_t sig = sig_of(perc_voice(v), sizeof(perc_voice_t)) ^ (v * 2654435761u) ^ ez_idx() * 40503u ^
                   (uint32_t)set.brk * 7919u ^ kit_has * 131u ^ sig_of(perc_x(v), PX_N) * 31u;
    if (kv_sig)
        pw_sig = sig + 1u;
    if (sig != pw_sig && !pw_job) {
        pw_job = 1u;
        pw_job_sig = sig;
        pw_job_ms = ez_idx() ? EZ_MS[ez_idx()] : (uint32_t)brk_clampf(perc_dms(v, perc_voice(v)->decay) * 1.4f, 60.0f, 900.0f);
        lu_cancel();
        perc_pic_start(v, perc_voice(v), kv_rgb_n, PW_W, pw_job_ms);
        pw_poll();
    }
    for (top = 0; top < KV_PH; top += 60u) {
        uint32_t h = KV_PH - top < 60u ? KV_PH - top : 60u;
        cv_begin(240, h, C_BLACK);
        perc_picture(st, (int32_t)top);
        cv_blit(0, 44u + top);
    }
}

/* its door (ui/page.h), empty: today's code answers. S3's to fill */
static const page_t DR_DOOR = {0};
