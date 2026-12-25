/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: LFO, the mix: LEVELS, BRK MIX, DUCK, CROSS, MASTER, a door of five parts (SPEC 2.6). BRK MIX's knobs are fx.c's bmx_*
 * (the BMX key held turns them too), CROSS's its xb_*, DUCK's and COMP's selk.c's. (25 Dec 2026, S4; before: CHOPPAH's MIXER, then ROUTING,
 * DYNAMICS and FILTERS beside it: git log. Part of app.c's unity: included there in order.) */
static void selk_value(uint32_t f, int i, char *t);
static void selk_turn(uint32_t f, int i, int32_t d);

/* A SAVED PAIR, ONE WORD (SPEC 2.0): two cards stand for two settings each, so a save can hold a pair the wheel hasn't. It has a word of
 * its own, nothing writes it before a hand turns, and past the wheel's end it is found again (wheel_step).
 * TAKES: what a kick pushes down (set.duck_what: 0 the break, 1 the drums with it, 2 the drums alone) and what it leaves of the break
 * (dspare(): its snares, or all but its lows). The wheel: ALL, BREAK, NO SNARE, then the break's lows alone, under 400 .. 63 Hz */
static const uint8_t TK_ORD[12] = {DSP_N, 0u, 1u, 13u, 12u, 11u, 10u, 9u, 8u, 7u, 6u, DSP_LOW};
/* FILTERS: the kind of the break's DJ filter, and the drums' << 2: the wheel both the same */
static const uint8_t FT_ORD[BRK_DFTS] = {0u, 5u, 10u, 15u};
static void tk_put(uint32_t v)
{
    set.duck_what = (uint8_t)(v / DSP_N);
    set2.ptest[5] = (uint8_t)(DS_TAG | v % DSP_N);
}
static void ft_put(uint32_t v)
{
    set2.bft = (uint8_t)(v & 3u);
    set.click_gone = (uint8_t)(0x60u | v >> 2);
}

static uint8_t lvl_fast;                 /* (LFO held + K1-K4, on any page: 5 % a detent, on LEVELS itself 2 %) */
static float lvl_step(int32_t d) { (void)d; return lvl_fast ? 0.05f : 0.02f; }
static float *lv_at(uint32_t k) { return k == 1u ? &set.kick.volume : k == 2u ? &set.perc.volume : &set.fx.wet; }   /* (LEVELS' K2-K4) */

static const char *mx_name(uint32_t p, uint32_t k)
{
    static const char *const N[5][4] = {
        {"BREAK", LB_NOKICK ? 0 : "KICK", LB_CUT_DRUMS ? 0 : "DRUMS", "FX"}, {"KICK", "SNARE", "HAT", "WHEN"}, {"DUCK", "RELEASE", "TAKES", 0},
        {"AMOUNT", "LENGTH", "RETURN", "WHEN"}, {"COMP", "MAX OUT", "FILTERS", "RESO"}};
    return N[p][k];
}
static void mx_value(uint32_t p, uint32_t k, char *t)
{
    uint32_t a = set.duck_what % 3u, b = dspare();
    int32_t v;
    t[0] = 0;
    if (p == M_BX)
        bmx_value((int)k, t);
    else if (p == M_CR)
        xb_value(0u, (uint8_t)k, t);
    else if (p == M_DK && k == 2u) {
        text_cat(t, a == 2u ? DK_DRUMS : !b ? a ? "ALL" : "BREAK" : b == 1u ? "NO SNARE" : b == 2u ? "NO HAT" : DSP_NAME[b]);
        if (a == 1u && b)
            text_cat(t, " +D");
    } else if (p == M_DK || (p == M_MA && !k))
        selk_value(p == M_DK ? 0u : 2u, (int)k * 2, t);
    else if (p == M_MA && k == 2u) {
        static const char *const S[BRK_DFTS] = {"CLAS", "SMTH", "SOFT", "RESO"};
        a = set2.bft % BRK_DFTS;
        b = dft_kind();
        text_cat(t, a == b ? DFT_NAME[a] : S[a]);
        if (a != b) {
            text_cat(t, "/");
            text_cat(t, S[b]);
        }
    } else if (p == M_LV && k == 3u && fx_mute)
        text_cat(t, FX_MUTED);
    else {
        v = p == M_LV ? k ? (int32_t)(brk_clampf(*lv_at(k), 0.0f, 1.0f) * 100.0f + 0.5f) : set.brk_level : k == 1u ? -(int32_t)max_out_db() : set2.freso;
        int_text(v, t);
        text_cat(t, p == M_MA && k == 1u ? " DB" : "%");
    }
}
static float mx_norm(uint32_t p, uint32_t k)
{
    if (p == M_LV && k)
        return *lv_at(k);
    if (p == M_CR)
        return xb_norm((int)k);
    foot_bip = p == M_BX && k < 3u;      /* (BRK MIX: from 0 dB, both ways) */
    return p == M_BX ? k < 3u ? (float)bmx_lv(k) * 0.01f : -1.0f
         : p == M_DK ? k < 2u ? (float)(k ? set.duck_rel : set.duck) * 0.01f : -1.0f
         : p == M_LV ? (float)set.brk_level * 0.01f : !k ? (float)set.comp * 0.01f
         : k == 1u ? (float)(12u - max_out_db()) * (1.0f / 12.0f) : k == 3u ? (float)set2.freso * 0.01f : -1.0f;
}
static const char *mx_wait(uint32_t p, uint32_t k)
{
    return p == M_LV ? k == 3u && !fx_some() ? SP_NOFX : 0 : p == M_BX ? k < 3u && !bmx_act() ? "WHEN FIRST" : 0
         : p == M_DK ? k && !set.duck ? "DUCK FIRST" : 0 : p == M_CR && k && !xb_amt() ? "AMOUNT FIRST" : 0;
}
static void mx_turn(uint32_t p, uint32_t k, int32_t d)
{
    char t[16];
    if (p == M_BX) {
        bmx_turn((int)k, d);
        return;
    }
    if (p == M_CR) {
        xb_turn((int)k, d);
        return;
    }
    if (k < 2u && (p == M_DK || (p == M_MA && !k))) {
        selk_turn(p == M_DK ? 0u : 2u, (int)k * 2, d);
        return;
    }
    if (p == M_LV) {
        if (k == 3u)
            fx_mute = 0u;                /* (SEL + FX's silence ends, at the fader's end too) */
        if (k)
            *lv_at(k) = knob_f(*lv_at(k), d, lvl_step(d), 0.0f, 1.0f);
        else
            set.brk_level = (uint8_t)clamp((int32_t)set.brk_level + d * (lvl_fast ? 5 : 2), 0, 100);
    } else if (p == M_DK)
        tk_put(wheel_step((set.duck_what % 3u) * DSP_N + dspare(), d, TK_ORD, sizeof TK_ORD));
    else if (k == 1u)
        set.max_out = (uint8_t)(clamp((int32_t)max_out_db() - d, 0, 12) + 1);
    else if (k == 2u)
        ft_put(wheel_step(set2.bft % BRK_DFTS | dft_kind() << 2, d, FT_ORD, sizeof FT_ORD));
    else
        set2.freso = (uint8_t)clamp((int32_t)set2.freso + d * 2, 0, 100);
    mx_value(p, k, t);
    app_say(p == M_DK ? "DUCK TAKES" : mx_name(p, k), t);
    changed();
}

/* ------------------------------------------------------------- the pictures --- */
#define MX_Y 18                          /* the faders and meters: from row 18, 80 rows (the values are on the cards) */
#define MX_H 80
static int32_t meter_px(float lv, int32_t h)   /* a level's height on an h-pixel meter: -48..0 dBFS */
{
    float db = lv > 0.0039f ? 6.0206f * brk_log2f(lv) : -48.0f;
    return (int32_t)(brk_clampf((db + 48.0f) * (1.0f / 48.0f), 0.0f, 1.0f) * (float)h + 0.5f);
}
static void mix_meter(int32_t x, float lv)
{
    int32_t h = meter_px(lv, MX_H);
    cv_rect(x, MX_Y, 5, MX_H, C_BLOCK);
    if (h)
        cv_rect(x, MX_Y + MX_H - h, 5, h, h >= MX_H - 2 ? C_WHITE : h >= MX_H * 5 / 6 ? C_AMB : C_HI);
}
static void mix_fader(int32_t x, float v, int on)   /* 0..1 from the bottom */
{
    int32_t h = (int32_t)(brk_clampf(v, 0.0f, 1.0f) * (float)MX_H + 0.5f);
    cv_rect(x, MX_Y, 14, MX_H, C_BLOCK);
    if (h)
        cv_rect(x + 2, MX_Y + MX_H - h, 10, h, on ? C_HI : C_DIM);
    cv_rect(x - 1, MX_Y + MX_H - h - 1, 16, 2, C_WHITE);   /* the cap */
}
static void bmx_faders(int32_t FY, int32_t FH, uint32_t on)   /* BRK MIX's three, from 0 dB: its page, the BMX key held */
{
    uint32_t c;
    for (c = 0; c < 3u; c++) {
        int32_t x = (int32_t)c * 60 + 20, m = FY + FH / 2, v = (int32_t)bmx_lv(c);
        int32_t y = FY + FH - v * FH / 100;
        cv_rect(x, FY, 20, FH, C_BLOCK);
        cv_rect(x + 2, y < m ? y : m, 16, y < m ? m - y : y - m ? y - m : 1, on ? DR_COL[c] : C_DIM);
        cv_rect(x - 2, m, 24, 1, C_WHITE);
        if (!v)
            cv_text(x + (20 - text_w(&FONT_XS, "OFF")) / 2, FY + FH - 11, &FONT_XS, "OFF", C_GRAY);
    }
}
static void mix_box(int32_t x, int32_t y, int32_t w, int32_t h, const char *s, int on)   /* a list's word in its box, the one taken lit */
{
    cv_rect(x, y, w, h, on ? C_BLOCK_HI : C_BLOCK);
    text_in(x, y, w, h, s, on ? C_BLACK : C_GRAY, 1, 0);
}
/* DUCK: a beat from a kick on: the drums, the break, its lows, each as loud as what the kick leaves of it, what it takes in its colour; the
 * snare or the hat TAKES leaves alone stands. (The CUSTOM: no drums, two rows) */
static void dk_pic(void)
{
    static const char *const BN[3] = {"DRUMS", "BREAK", "BREAK LOWS"};
    enum { FROM = LB_CUT_DRUMS ? 1 : 0, RH = 102 / (3 - FROM) };
    uint32_t c, w = set.duck_what % 3u, s = dspare();
    float ms = 60000.0f / ((float)set.tempo_x10 * 0.1f) / 232.0f, t = 1.0f, e = 0.0f, a, r;
    int32_t x;
    a = 1.0f - brk_exp2f_c(-1.4427f * ms / (0.3f + att_ms(set.duck_att)));
    r = brk_exp2f_c(-1.4427f * ms / rel_ms(set.duck_rel));
    for (x = 0; x < 232; x++) {
        int32_t g;
        e += (t - e) * a;
        t *= r;
        g = (int32_t)((float)(set.duck > 100u ? 100u : set.duck) * 0.01f * e * (float)(RH - 12) + 0.5f);
        for (c = FROM; c < 3u; c++) {
            int32_t y = 14 + (int32_t)(c - FROM) * RH;
            uint32_t own = c != 1u || s > 3u ? 0u : s & 1u && x >= 104 && x < 128 ? 1u : s & 2u && x >= 168 && x < 184 ? 2u : 0u;
            int32_t k = !own && (c ? w != 2u && (c == 2u || s < DSP_LOW) : w != 0u) ? g : 0;
            cv_rect(4 + x, y + k, 1, RH - 12 - k, own ? DR_COL[own] : C_GRAY);
            if (k)
                cv_rect(4 + x, y, 1, k, DR_COL[0]);
        }
    }
    for (c = FROM; c < 3u; c++)
        cv_text(4, 3 + (int32_t)(c - FROM) * RH, &FONT_T, BN[c], C_GRAY);
}
/* CROSS: a kick over 300 ms, what is kept in its colour, the bite the snare takes in the snare's; the kick's gain a white line. OFF: the
 * kick whole, dark */
static void xb_pic(void)
{
    int32_t x, L = XB_MS[xb_len()], R = XB_MS[xb_ret()], y0 = MX_Y + MX_H;
    float a = (float)xb_amt() * 0.05f;
    cv_text(4, 6, &FONT_T, "THE KICK", xb_amt() ? DR_COL[0] : C_DIM);
    cv_text(60, 6, &FONT_T, "WHAT THE SNARE TAKES", xb_amt() ? DR_COL[1] : C_DIM);
    cv_rect(0, MX_Y, 240, MX_H, C_BLOCK);
    for (x = 0; x < 232; x++) {
        float t = (float)x * (300.0f / 232.0f), e = brk_exp2f_c(-t * (1.0f / 90.0f)) * (float)(MX_H - 6), g = 1.0f;
        int32_t he, hk;
        if (t < 1.0f)
            g = 1.0f - a * t;
        else if (t < (float)L)
            g = 1.0f - a;
        else if (t < (float)(L + R)) {
            float q = (t - (float)L) / (float)R;
            g = 1.0f - a * (1.0f - q * q * (3.0f - 2.0f * q));
        }
        he = (int32_t)e;
        hk = (int32_t)(e * g);
        if (he > hk)
            cv_rect(4 + x, y0 - he, 1, he - hk, DR_COL[1]);
        if (hk)
            cv_rect(4 + x, y0 - hk, 1, hk, xb_amt() ? DR_COL[0] : C_DIM);
        if (xb_amt())
            cv_rect(4 + x, y0 - 1 - (int32_t)(g * (float)(MX_H - 6)), 1, 1, C_WHITE);
    }
}
static void mx_pic(uint32_t p)
{
    uint32_t c, j;
    int32_t y, h;
    float g;
    if (p == M_DK) {
        dk_pic();
        return;
    }
    if (p == M_CR) {
        xb_pic();
        return;
    }
    for (c = 0; c < 4u; c++) {           /* (its column over each card) */
        if (c)
            cv_rect((int32_t)c * 60, 4, 1, p == M_BX ? 110 : 96, C_LINE);
        if (mx_name(p, c) && !(p == M_MA && c == 1u))
            cv_text((int32_t)c * 60 + 6, 1, &FONT_XS, mx_name(p, c), C_GRAY);
    }
    if (p == M_BX) {                     /* the break's three from 0 dB, in their colours while heard; WHEN, the one taken lit */
        bmx_faders(15, 100, (uint32_t)bmx_heard());
        for (j = 0; j < 6u; j++)
            mix_box(183, 15 + (int32_t)j * 17, 55, 16, BMX_ACT_NAME[j], bmx_act() == j);
    } else if (p == M_LV) {              /* a fader, its level now beside it; the chain: its four slots, those that sound lit */
        mix_fader(10, (float)set.brk_level * 0.01f, 1);
        mix_meter(30, meter_brk);
        if (!LB_NOKICK) {
            mix_fader(70, set.kick.volume, 1);
            mix_meter(90, meter_kick);
        }
        if (!LB_CUT_DRUMS) {
            mix_fader(130, set.perc.volume, 1);
            mix_meter(150, meter_perc);
        }
        mix_fader(190, set.fx.wet, !fx_mute && fx_some());
        for (c = 0; c < BRK_FX_SLOTS; c++)
            cv_rect(210, MX_Y + (int32_t)c * 21, 6, 17, fx_lit(c) ? C_BLOCK_HI : C_BLOCK);
    } else {                             /* COMP and the gain it leaves (0 dB full); what comes in, the ceiling, what goes out; both filters' kind */
        mix_fader(10, (float)set.comp * 0.01f, 1);
        mix_meter(30, set.comp ? brk_exp2f(-comp_gr * 0.16610f) : 0.0f);
        cv_text(68, 1, &FONT_XS, "IN", C_GRAY);
        cv_text(88, 1, &FONT_XS, "OUT", C_GRAY);
        g = brk_exp2f(-(float)max_out_db() * 0.16610f);
        y = meter_px(g, MX_H);
        h = meter_px(meter_in * g, MX_H);
        cv_rect(68, MX_Y, 14, MX_H, C_BLOCK);
        cv_rect(92, MX_Y, 14, MX_H, C_BLOCK);
        cv_rect(70, MX_Y + MX_H - h, 10, h, DR_COL[0]);   /* (over the ceiling: what is held back) */
        h = h < y ? h : y;
        cv_rect(70, MX_Y + MX_H - h, 10, h, C_HI);
        h = meter_px(meter_l > meter_r ? meter_l : meter_r, MX_H);
        cv_rect(94, MX_Y + MX_H - h, 10, h, C_HI);
        cv_rect(66, MX_Y + MX_H - y - 1, 42, 2, C_WHITE);
        for (j = 0; j < BRK_DFTS; j++)
            mix_box(126, 16 + (int32_t)j * 21, 48, 18, DFT_NAME[j], set2.bft % BRK_DFTS == j || dft_kind() == j);
        mix_fader(190, (float)set2.freso * 0.01f, 1);
    }
}
static void mx_draw(const brk_status_t *st, uint32_t now)
{
    uint32_t top, h = (pg_end() - pg_top()) / 2u;
    (void)st, (void)now;
    for (top = 0; top < 2u * h; top += h) {
        cv_begin(240, h, C_BLACK);
        cv_oy = -(int32_t)top;
        mx_pic(pg_part());
        cv_oy = 0;
        cv_blit(0, pg_top() + top);
    }
}
static const page_t MIX_DOOR = {.say = MIX_SAY, .name = mx_name, .value = mx_value, .norm = mx_norm, .wait = mx_wait, .turn = mx_turn,
    .draw = mx_draw};

#ifdef PLAT_HOST
/* a scenario's (host.c CMD[]): `mixput TAKES N`, `FILTERS N`, `SWITCH N`: that pair as a save has it, by its wheel's number (TAKES: 14 x whom
 * + what it leaves; FILTERS: the break's kind + 4 x the drums'); SWITCH: KICK SWITCH, which no knob turns any more */
static int mx_cmd(const char *cmd, const char *a, const char *b)
{
    uint32_t v = (uint32_t)atoi(b);
    if (strcmp(cmd, "mixput"))
        return 0;
    if (a[0] == 'T')
        tk_put(v);
    else if (a[0] == 'F')
        ft_put(v);
    else
        ksw_put(v);
    changed();
    return 1;
}
#endif
/* (main.c's branches of before still name these: out with them, the next commits) */
static const char *const BMX_KNOB[4] = {""}, *const XB_KNOB[4] = {""};
static float bmx_norm(int i) { (void)i; return -1.0f; }
static void mix_value(uint32_t h, int i, char *t) { (void)h, (void)i, (void)t; }
static void mix_turn(int i, int32_t d) { (void)i, (void)d; }
static void draw_mixer(void) {}
