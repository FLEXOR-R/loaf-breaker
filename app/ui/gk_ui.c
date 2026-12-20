/* SPDX-License-Identifier: GPL-3.0-only */
/* The CUSTOM GABBERKIX (19 Dec 2026, FLEXOR: "crée une custom test gabberkix basée sur la custom black avec le moteur de
 * kick remplacé par celui de gabberkix"): the KICK menu over GABBERKIX's engine (dsp/gk_kick.c, Presethead's, GPL-3.0),
 * in kick.c's places (its functions hand over to these when LB_GABBER). SELECT GABBERKIX's pages (kick.c's KSECT_NAME:
 * P 909 EQ D1 EQ2 D2 POST PUNCH P.EQ GROUP A SUB TOTAL ENV PERF; SOURCE, RESAMPLE, left out), K1-K4 a page's settings
 * as GABBERKIX has them (an EQ page: K1 BAND, K2 GAIN, K3 Q, K4 FREQ), ALGORITHM the band or the page's second row,
 * PRESETS the kick memory (KICK 1-20, as ever). P: K1 DICE (GABBERKIX's randomizer, worked out a slice a frame:
 * dsp gk_dice_*; left: the kick before, or the dice stopped), K4 NEW KICK (two detents right; 20 Dec 2026, FLEXOR:
 * "2 fois à tourner K4 plutôt que tourner 5 fois K2"). Each kick memory's settings app.c's gk_mem (OBJ_DX's tail, OBJ_BLE). The picture: the kick
 * worked out a slice a frame, its peaks, and over it the page's curve (its EQ, the crossover, PERF, ENV) */
enum { GKU_P, GKU_909, GKU_EQ, GKU_D1, GKU_EQ2, GKU_D2, GKU_POST, GKU_PN, GKU_PEQ, GKU_A, GKU_SUB, GKU_TOT, GKU_ENV,
       GKU_PERF, GKU_N };
_Static_assert(GKU_N == KSECTS, "a page a tab");
#define GS_BAND (-2)
#define GS_GAIN (-3)
#define GS_Q (-4)
#define GS_FREQ (-5)
#define GS_DICE (-6)
#define GS_NEW (-7)
#define GS_EQ {GS_BAND, GS_GAIN, GS_Q, GS_FREQ, -1, -1, -1, -1}
#define GS_DIST(d) {(d) + GKKD_TYPE, (d) + GKKD_DRIVE, (d) + GKKD_BIAS, (d) + GKKD_OUT, (d) + GKKD_MIX, -1, -1, -1}
static const int8_t GKU_K[GKU_N][8] = {
    {GS_DICE, -1, -1, GS_NEW, -1, -1, -1, -1},
    {GKKP_SWEEP, GKKP_SWEEP_T, GKKP_HOLD, GKKP_DECAY, GKKP_TUNE, GKKP_CLICK, GKKP_LEVEL, GKKP_NOISE},
    GS_EQ, GS_DIST(GKKP_D1), GS_EQ, GS_DIST(GKKP_D2), GS_EQ,
    {GKKP_P_SRC, GKKP_P_LEVEL, GKKP_P_HOLD, GKKP_P_DECAY, GKKP_P_DRIVE, GKKP_P_TUNE, -1, -1},
    GS_EQ,
    {GS_BAND, GS_GAIN, GS_Q, GS_FREQ, GKKP_A_PUSH, GKKP_A_CLIP, GKKP_A_OUT, -1},
    {GKKP_X_FREQ, GKKP_S_GAIN, GKKP_S_HOLD, GKKP_S_DECAY, GKKP_S_DRIVE, -1, -1, -1},
    {GS_BAND, GS_GAIN, GS_Q, GS_FREQ, GKKP_T_PUSH, GKKP_T_CLIP, GKKP_T_OUT, -1},
    {GKKP_E_LEVEL, GKKP_E_LEVEL + 1, GKKP_E_LEVEL + 2, GKKP_E_LEVEL + 3, GKKP_E_TIME, GKKP_E_TIME + 1,
     GKKP_E_TIME + 2, -1},
    {GKKP_PF_AMOUNT, GKKP_PF_FREQ, GKKP_PF_FREQ2, GKKP_PF_FREQ3, GKKP_PF_DRIVE, GKKP_PF_LENGTH, -1, -1}};
static const int8_t GKU_EQ_OF[GKU_N] = {-1, -1, GKKE_EQ1, -1, GKKE_EQ2, -1, GKKE_POST, -1, GKKE_PEQ, GKKE_AEQ, -1,
                                        GKKE_TEQ, -1, -1};
static const char *const GKU_TITLE[GKU_N] = {"PRESET", "909", "EQ", "DISTORTION 1", "EQ 2", "DISTORTION 2", "POST EQ",
                                             "PUNCH", "PUNCH EQ", "GROUP A", "SUB", "TOTAL", "ENVELOPE", "PERFORMANCE"};
static gk_params_t gku_undo;             /* DICE's: the kick before it */
static uint8_t gku_has_undo, gku_new_n;
static uint32_t gku_new_t;
static uint32_t gku_seed = 0x2F6B1D93u;
#define GKU_NEW_N 2u                     /* NEW KICK: detents right within 2 s */
#define GKU_DICE_MS 8u                   /* the dice: its slice of a frame (the main loop), ms */
static gk_dice_t gku_dj PLAT_POOL;       /* (1.7 KB: the throw, its coefficients; it hears it on the picture's kit) */
static uint8_t gku_djon, gku_djslot;     /* a dice under way, on that kick memory */
static gk_kit_t gku_kit PLAT_POOL;       /* (the picture's kit, and the dice's while it rolls: the picture waits) */
static uint8_t gku_job;

static uint32_t gku_sect(void) { return ui.ksect % GKU_N; }
static int gku_eq(void) { return GKU_EQ_OF[gku_sect()]; }
static uint32_t gku_bands(void) { return gku_eq() >= 0 ? (uint32_t)gk_eq_bands(gku_eq()) : 0u; }
static uint32_t gku_rows(void)           /* (one row of four, or two) */
{
    const int8_t *k = GKU_K[gku_sect()];
    return k[4] >= 0 || k[4] == GS_BAND ? 2u : 1u;
}
static uint32_t gku_pos_n(void)          /* ALGORITHM's places on the page: each band (and the second row), or the rows */
{
    uint32_t b = gku_bands();
    return b ? b + (gku_rows() > 1u ? 1u : 0u) : gku_rows();
}
static uint32_t gku_pos(void) { return ui.kpos[gku_sect()] % gku_pos_n(); }
static uint32_t gku_band(void)
{
    uint32_t b = gku_bands(), p = gku_pos();
    return b ? (p < b ? p : 0u) : 0u;
}
static uint32_t gku_row(void)
{
    uint32_t b = gku_bands(), p = gku_pos();
    return b ? (p >= b ? 1u : 0u) : p;
}
static int gku_par(int i)                /* knob i's setting (GKKP_*), or a GS_* pseudo-setting, or -1 none */
{
    int e = GKU_K[gku_sect()][(gku_row() * 4u + (uint32_t)(i & 3)) & 7u];
    if (e == GS_GAIN || e == GS_Q || e == GS_FREQ)
        return gk_eq_param(gku_eq()) + GKKB_N * (int)gku_band() +
               (e == GS_GAIN ? GKKB_GAIN : e == GS_Q ? GKKB_Q : GKKB_FREQ);
    return e;
}
static gkm_t *gku_k(void) { return gk_mem(set.kslot); }
static void gku_text(int p, int v, char *t)   /* (GABBERKIX's text, upper case, no leading space) */
{
    char b[16], *s = b;
    gk_param_text(p, v, b);
    while (*s == ' ')
        s++;
    for (; *s; s++) {
        if (s[0] == 'o' && s[1] == 'c' && !s[2]) {   /* (GABBERKIX's octaves: "2.00oc") */
            text_cat(t, " OCT");
            return;
        }
        *t++ = (char)(*s >= 'a' && *s <= 'z' ? *s - 32 : *s);
        *t = 0;
    }
    *t = 0;
}
static void gku_changed(void)
{
    changed_kick();
    ui.redraw |= RG_BLOCKS | RG_FOOT | RG_HEAD;
}
static void gku_dice(int32_t d)
{
    gk_params_t p;
    if (d < 0) {
        if (gku_djon) {                  /* (under way: stopped, the kick as it was) */
            gku_djon = 0u;
            app_say("DICE", "STOPPED");
            ui.redraw |= RG_FOOT;
        } else if (gku_has_undo) {
            gk_put(set.kslot, &gku_undo);
            gku_has_undo = 0u;
            app_say("DICE", "UNDONE");
            gku_changed();
        }
        return;
    }
    if (gku_djon) {                      /* (one at a time: the detents meanwhile are the same throw) */
        app_say("DICE", "ROLLING ...");
        return;
    }
    gk_get(set.kslot, &p);
    gku_seed ^= plat_ms() * 2654435761u;
    gku_job = 0u;                        /* (a picture under way: begun again after, of the new kick) */
    gk_dice_begin(&gku_dj, &gku_kit, &p, gku_seed, gk_have ? gk_c[gk_cur].p_src : 0);
    gku_djon = 1u;
    gku_djslot = (uint8_t)(set.kslot % KICK_MEMS);
    app_say("DICE", "ROLLING ...");
    ui.redraw |= RG_FOOT;
}
static void gku_dice_poll(void)          /* (each frame, any page: the dice a slice further; done, the kick in) */
{
    uint32_t t0 = plat_ms();
    gk_params_t p;
    if (!gku_djon)
        return;
    while (!gk_dice_step(&gku_dj, 512u))
        if (plat_ms() - t0 >= GKU_DICE_MS)
            return;
    gku_djon = 0u;
    gku_seed = gku_dj.seed;
    gk_get(gku_djslot, &p);
    gku_undo = p;
    gku_has_undo = 1u;
    gk_put(gku_djslot, &gku_dj.q);
    app_say("DICE", "LEFT: UNDO");
    gku_changed();
}
static void gku_new(int32_t d)           /* (GKU_NEW_N detents right within 2 s: GABBERKIX's new kick) */
{
    uint32_t now = plat_ms();
    if (d < 0 || now - gku_new_t > 2000u)
        gku_new_n = 0u;
    gku_new_t = now;
    if (d < 0) {
        ui.redraw |= RG_FOOT;
        return;
    }
    if (++gku_new_n < GKU_NEW_N) {
        char t[16];
        t[0] = 0;
        int_text((int32_t)(GKU_NEW_N - gku_new_n), t);
        text_cat(t, " MORE >");
        app_say("NEW KICK", t);
        ui.redraw |= RG_FOOT;
        return;
    }
    gku_new_n = 0u;
    gku_djon = 0u;                       /* (a dice under way: stopped) */
    {
        gk_params_t p;
        gk_get(set.kslot, &p);
        gku_undo = p;
        gku_has_undo = 1u;
        gk_params_default(&p);
        gk_put(set.kslot, &p);
    }
    app_say("NEW KICK", "DICE LEFT: UNDO");
    gku_changed();
}
static void gku_algo(int32_t d)
{
    uint32_t n = gku_pos_n(), s = gku_sect();
    ui.kpos[s] = (uint8_t)((gku_pos() + (d > 0 ? 1u : n - 1u)) % n);
    ui.redraw |= RG_BLOCKS | RG_FOOT | RG_HEAD;
}
static void gku_turn(int i, int32_t d)
{
    gkm_t *k = gku_k();
    int p = gku_par(i), v, w;
    char t[16];
    if (p == GS_DICE) {
        gku_dice(d);
        return;
    }
    if (p == GS_NEW) {
        gku_new(d);
        return;
    }
    if (p == GS_BAND) {                  /* (the band, as ALGORITHM; it stops at the ends) */
        uint32_t b = gku_band(), nb = gku_bands();
        if ((d > 0 && b + 1u < nb) || (d < 0 && b > 0u)) {
            ui.kpos[gku_sect()] = (uint8_t)(d > 0 ? b + 1u : b - 1u);
            ui.redraw |= RG_BLOCKS | RG_FOOT | RG_HEAD;
        }
        return;
    }
    if (p < 0 || p >= GKM_N)
        return;
    v = k->v[p];
    w = gk_param_step(p, v, d > 0 ? 1 : -1);
    if (w == v)
        return;
    k->v[p] = (int16_t)w;
    gku_text(p, w, t);
    app_say(gk_param_info(p)->name, t);
    gku_changed();
}
static void gku_value(int i, char *t)
{
    int p = gku_par(i);
    t[0] = 0;
    if (p == GS_DICE)
        text_cat(t, gku_djon ? "ROLLING" : gku_has_undo ? "UNDO <" : "> NEW");
    else if (p == GS_NEW)
        text_cat(t, gku_new_n ? "1 MORE >" : "TURN 2X >");
    else if (p == GS_BAND) {
        text_cat(t, "BAND ");
        int_text((int32_t)gku_band() + 1, t + 5);
    } else if (p >= 0 && p < GKM_N)
        gku_text(p, gku_k()->v[p], t);
}
static const char *gku_kname(int i)
{
    int p = gku_par(i), e = GKU_K[gku_sect()][(gku_row() * 4u + (uint32_t)(i & 3)) & 7u];
    if (p == GS_DICE)
        return "DICE";
    if (p == GS_NEW)
        return "NEW KICK";
    if (p == GS_BAND)
        return "BAND";
    if (e == GS_GAIN)
        return "GAIN";
    if (e == GS_Q)
        return "Q";
    if (e == GS_FREQ)
        return "FREQ";
    if (p < 0 || p >= GKM_N)
        return "";
    return gk_param_info(p)->name;
}
static float gku_knob_f(int i)
{
    int p = gku_par(i);
    const gk_param_info_t *f;
    if (p == GS_BAND)
        return gku_bands() > 1u ? (float)gku_band() / (float)(gku_bands() - 1u) : 0.0f;
    if (p < 0 || p >= GKM_N)
        return 0.0f;
    f = gk_param_info(p);
    return f->max > f->min ? (float)(gku_k()->v[p] - f->min) / (float)(f->max - f->min) : 0.0f;
}
static void gku_part(char *t)            /* (the header: the page in full, its band or its row) */
{
    uint32_t s = gku_sect();
    t[0] = 0;
    text_cat(t, GKU_TITLE[s]);
    if (gku_bands() && !gku_row()) {
        char b[8];
        b[0] = 0;
        int_text((int32_t)gku_band() + 1, b);
        text_cat(t, " B");
        text_cat(t, b);
    } else if (gku_rows() > 1u)
        text_cat(t, gku_row() ? " 2/2" : " 1/2");
}

/* the picture: the kick (a slice a frame, KV_BUDGET_MS at most) over GKU_MS, in colour as LOAF BREAKER's kick
 * (20 Dec 2026, FLEXOR: "toutes les waveforms par défaut ... sur les kicks ... soient les waveforms en couleur. RGB
 * Record Box"): each column its lows, mids, highs and peak (dsp kick.c kick_rgb's bands and gains), drawn by wave_col
 * in WAVE TYPE's style (RGB to start) */
#define GKU_W 232u
#define GKU_MS 600u
static uint8_t gku_rgb[GKU_W][4] PLAT_POOL, gku_rgbn[GKU_W][4] PLAT_POOL;
static float gku_lim, gku_buf[64], gku_l1, gku_l2, gku_e[4], gku_cb[4];
static gkm_t gku_sig;
static uint8_t gku_have, gku_sslot = 0xFFu;
static uint32_t gku_at, gku_col;
static void gku_col_put(void)            /* (the column worked out: its bands, as kick_rgb's gains) */
{
    static const float G[4] = {300.0f, 380.0f, 520.0f, 255.0f};
    uint32_t j;
    for (j = 0; j < 4u; j++) {
        gku_rgbn[gku_col % GKU_W][j] = (uint8_t)brk_clampf(gku_cb[j] * G[j], 0.0f, 255.0f);
        gku_cb[j] = 0.0f;
    }
}
static void gku_poll(void)
{
    uint32_t t0 = plat_ms(), total = (uint32_t)GKU_MS * 441u / 10u;
    const gk_coefs_t *c;
    if (ui.page != PG_KICK || !gk_have || gku_djon)   /* (the dice first: the picture after, of the new kick) */
        return;
    if (!gku_job && (!gku_have || gku_sslot != set.kslot % KICK_MEMS || memcmp(gku_k(), &gku_sig, sizeof gku_sig))) {
        if (gk_wslot != set.kslot % KICK_MEMS || memcmp(gku_k(), &gk_was, sizeof gk_was))
            return;                      /* (not cooked yet: the next frame) */
        gku_job = 1u;
        gku_sig = *gku_k();
        gku_sslot = (uint8_t)(set.kslot % KICK_MEMS);
        gk_kit_reset(&gku_kit);
        gku_lim = 0.0f;
        gk_kit_trigger(&gku_kit, &gk_c[gk_cur], 0);
        gku_at = 0u;
        gku_col = 0u;
        gku_l1 = gku_l2 = 0.0f;
        memset(gku_e, 0, sizeof gku_e);
        memset(gku_cb, 0, sizeof gku_cb);
    }
    if (!gku_job)
        return;
    c = &gk_c[gk_cur];
    while (gku_at < total) {
        uint32_t n = total - gku_at < 64u ? total - gku_at : 64u, i;
        gk_kit_render(&gku_kit, c, gku_buf, n);
        gk_master(&gku_lim, gku_buf, n);
        for (i = 0; i < n; i++) {
            float x = gku_buf[i], b[4];
            uint32_t col = (gku_at + i) * GKU_W / total, j;
            if (col != gku_col) {
                gku_col_put();
                gku_col = col;
            }
            gku_l1 += (x - gku_l1) * 0.0285f;   /* (~200 Hz) */
            gku_l2 += (x - gku_l2) * 0.356f;    /* (~2.5 kHz) */
            b[0] = brk_absf(gku_l1);
            b[1] = brk_absf(gku_l2 - gku_l1);
            b[2] = brk_absf(x - gku_l2);
            b[3] = brk_absf(x);
            for (j = 0; j < 4u; j++) {           /* (each band followed, ~15 ms down, as kick_rgb) */
                gku_e[j] = b[j] > gku_e[j] ? b[j] : gku_e[j] * 0.9985f;
                gku_cb[j] = gku_e[j] > gku_cb[j] ? gku_e[j] : gku_cb[j];
            }
        }
        gku_at += n;
        if (plat_ms() - t0 >= KV_BUDGET_MS && gku_at < total)
            return;
    }
    gku_col_put();
    gku_job = 0u;
    gku_have = 1u;
    memcpy(gku_rgb, gku_rgbn, sizeof gku_rgb);
    ui.redraw |= RG_BLOCKS;
}
static float gku_hz(uint32_t x)          /* (column x: 20 Hz .. 20 kHz, log) */
{
    return 20.0f * brk_exp2f_c((float)x * (9.9658f / (float)(GKU_W - 1u)));
}
static int32_t gku_db_y(float db, float range, int32_t mid, int32_t half)
{
    float f = db / range;
    f = f > 1.0f ? 1.0f : f < -1.0f ? -1.0f : f;
    return mid - (int32_t)(f * (float)half);
}
static void gku_strip(int32_t top, uint32_t h)   /* rows top .. top + h of the picture (KV_PH rows from y 44) */
{
    const int32_t MID = (int32_t)KV_PH / 2 + 6, AMP = (int32_t)KV_PH / 2 - 14, X0 = 4;
    uint32_t c, s = gku_sect();
    const gk_coefs_t *gc = &gk_c[gk_cur];
    int curve = gku_eq() >= 0 || s == GKU_SUB || s == GKU_PERF || s == GKU_ENV;
    char t[24];
    (void)h;
    cv_rect(X0, MID - top, (int32_t)GKU_W, 1, C_LINE);
    if (gku_have) {                      /* (the kick in colour, as tall as its peak; darker under a curve) */
        uint32_t pk = 1u;
        for (c = 0; c < GKU_W; c++)
            pk = gku_rgb[c][3] > pk ? gku_rgb[c][3] : pk;
        for (c = 0; c < GKU_W; c++) {
            const uint8_t *v = gku_rgb[c];
            int32_t a = (int32_t)((uint32_t)v[3] * (uint32_t)AMP / pk);
            uint32_t br = curve ? 50u + (uint32_t)v[3] * 60u / pk : 120u + (uint32_t)v[3] * 135u / pk;
            if (a)
                wave_col(X0 + (int32_t)c, MID - top, a, v[0], v[1], v[2], br, ws_style(), 1);
        }
    }
    if (gk_have && curve) {
        int32_t yp = 0, yq = 0, hl = AMP;
        for (c = 1; c < 4u; c++) {       /* (the grid: 100 Hz, 1 kHz, 10 kHz; ENV's quarters) */
            static const float GL[4] = {0.0f, 2.3219f, 5.6439f, 8.9658f};   /* (log2 of 5, 50, 500) */
            int32_t x = s == GKU_ENV ? X0 + (int32_t)(c * GKU_W / 4u) : X0 + (int32_t)((float)(GKU_W - 1u) * GL[c] / 9.9658f);
            cv_rect(x, 20 - top, 1, (int32_t)KV_PH - 24, C_LINE);
        }
        for (c = 0; c < GKU_W; c++) {
            float hz = gku_hz(c), db, db2 = 0.0f;
            int32_t y, y2 = 0;
            int two = 0;
            if (s == GKU_ENV)
                db = gk_env_db(gc, c * ((uint32_t)GKU_MS * 441u / 10u) / GKU_W);
            else if (s == GKU_SUB) {
                db = gk_xover_db(gc, 1, hz);
                db2 = gk_xover_db(gc, 0, hz);
                two = 1;
            } else if (s == GKU_PERF)
                db = gk_perf_db(gc, hz);
            else {
                db = gk_curve(gc, gku_eq(), hz);
                db2 = gk_band_db(gc, gku_eq(), (int)gku_band(), hz);
                two = 1;
            }
            y = gku_db_y(db, s == GKU_ENV ? 24.0f : 30.0f, MID, hl) - top;
            if (two)
                y2 = gku_db_y(db2, 30.0f, MID, hl) - top;
            if (c) {
                if (two)
                    cv_line(X0 + (int32_t)c - 1, yq, X0 + (int32_t)c, y2, s == GKU_SUB ? C_AMB : C_GRAY);
                cv_line(X0 + (int32_t)c - 1, yp, X0 + (int32_t)c, y, C_WHITE);
            }
            yp = y;
            yq = y2;
        }
    }
    if (top == 0) {                      /* (the kick's number, the page) */
        t[0] = 0;
        text_cat(t, "KICK ");
        int_text((int32_t)set.kslot % (int32_t)KICK_MEMS + 1, t + 5);
        cv_text(X0 + 2, 2, &FONT_XS, t, C_WHITE);
        cv_text(X0 + 2, 12, &FONT_XS, "GABBERKIX", C_GRAY);
        t[0] = 0;
        text_cat(t, GKU_TITLE[s]);
        cv_text(236 - text_w(&FONT_XS, t), 2, &FONT_XS, t, C_GRAY);
    }
}
static void gku_draw(void)
{
    uint32_t top;
    for (top = 0; top < KV_PH; top += 60u) {
        uint32_t h = KV_PH - top < 60u ? KV_PH - top : 60u;
        cv_begin(240, h, C_BLACK);
        gku_strip((int32_t)top, h);
        cv_blit(0, 44u + top);
    }
}
static void gku_cards(void)
{
    uint32_t i;
    char t[16];
    cv_begin(240, KV_CARDS, C_BLACK);
    for (i = 0; i < 4u; i++) {
        int32_t x = 2 + (int32_t)i * 60;
        const char *n = gku_kname((int)i);
        t[0] = 0;
        if (n[0])
            gku_value((int)i, t);
        big_card(x, (int32_t)KV_CARDS - 2, n, t, n[0] ? gku_knob_f((int)i) : 0.0f);
    }
    cv_blit(0, 44u + KV_PH);
}
