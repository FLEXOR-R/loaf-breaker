/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the FX page: the master chain's slots, their settings and the chain drawn. (Part of app.c's unity:
 * included there in order.) */

/* LOAF BREAKER: a slot k: the chain's 0..3 (FX's four tabs), the kick's own two 4, 5 (EDIT, FX1 and FX2: the KICK's door calls these functions
 * with fx_focus on them) */
#define FX_KICK() (ui.fx_focus >= BRK_FX_SLOTS)
#define fxt_nm(t) BRK_FXT_NAME[t]
/* (5 Dec 2026, FLEXOR: "break mix tu peux mettre dans LFO (un onglet brk mix avec exactement le même truc) ... une
 * touche noire pour régler le FX break mix"): MIX › BRK MIX and the BMX key held, K1 KICK, K2 SNARE, K3 HAT, K4 ACTIVE
 * (app.c bmx_*, set2.ptest, bmx_b) */
enum { M_LV, M_BX, M_DK, M_CR, M_MA };   /* (LFO's five, ui/mixer.c) */
static const char *mx_name(uint32_t p, uint32_t k);
static const char *const BMX_ACT_NAME[6] = {"OFF", "KICK PLAYS", "KICK KILLED", "ALWAYS", "ON KICK", "ON 5+13"};
static void bmx_value(int i, char *t)
{
    t[0] = 0;
    if (i == 3) {
        text_cat(t, BMX_ACT_NAME[bmx_act()]);
        return;
    }
    {
        uint32_t v = bmx_lv((uint32_t)i & 3u);   /* (0..100: -24 dB .. 0 .. +12 dB, 0 OFF) */
        int32_t d = v < 50u ? ((int32_t)v - 50) * 48 / 10 : ((int32_t)v - 50) * 24 / 10;
        if (!v) {
            text_cat(t, "OFF");
            return;
        }
        if (d > 0)
            text_cat(t, "+");
        else if (d < 0)
            text_cat(t, "-");
        tenths_text(d < 0 ? -d : d, t + (d != 0));
        text_cat(t, " DB");
    }
}
#define bmx_last set2.ptest[11]          /* (the BMX key: ACTIVE before it went OFF; 0: KICK PLAYS) */
#define BMX_LT ((uint16_t)(set2.ptest[8] | set2.ptest[9] << 8))   /* (the hold below: RAM only in effect, in ptest's
                                          * unread bytes for the room: [8..9] when, [10] which fader + 1 and its way) */
#define BMX_LK set2.ptest[10]            /* (5 Dec 2026, FLEXOR: "le même principe que les filtres ... par rapport au cran
                                          * de sûreté": back at 0 dB a fader holds there while turned on the same way, until
                                          * the knob rests half a second; the other way at once) */
static void bmx_turn(int i, int32_t d)
{
    char t[16];
    if (i == 3) {
        bmx_b[3] = (uint8_t)clamp((int32_t)bmx_act() + (d > 0 ? 1 : -1), 0, 5);
        if (bmx_b[3])
            bmx_last = (uint8_t)bmx_b[3];
    } else if (i >= 0 && i < 3) {        /* (FLEXOR: "1,5x plus vite": 3 of 100 a detent, 2 before) */
        int32_t v = (int32_t)bmx_lv((uint32_t)i), n = v + (d > 0 ? 3 : -3);
        uint16_t now = (uint16_t)plat_ms();
        uint8_t way = (uint8_t)((i + 1) | (d > 0 ? 0x80 : 0)), was = BMX_LK;
        BMX_LK = 0u;
        if ((v == 50 && was == way && (uint16_t)(now - BMX_LT) < 500u) ||   /* (still turning on past 0 dB: held) */
            (v > 50 && n <= 50) || (v < 50 && n >= 50)) {
            n = 50;
            BMX_LK = way;
            set2.ptest[8] = (uint8_t)now;
            set2.ptest[9] = (uint8_t)(now >> 8);
        }
        bmx_b[i] = (uint8_t)(1 + clamp(n, 0, 100));
    } else
        return;
    bmx_value(i, t);
    app_say(i == 3 ? "BRK MIX WHEN" : mx_name(M_BX, (uint32_t)i), t);
    set_dirty = 1u;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    changed_fx();
}
/* (5 Dec 2026, FLEXOR: crossbreed) MIX › CROSS: the kick's attack under a snare of the break (app.c xb_*): K1 AMOUNT
 * OFF / 5-100 %, K2 LENGTH and K3 RETURN 2 ms .. 200 ms (XB_MS), K4 ON SNARE / SNARE + GHOST / ANY HIT / BRK MIX */
static const char *const XB_ON_NAME[XB_ONS] = {"SNARE", "SN+GHOST", "ANY HIT", "BRK MIX"};
static void xb_value(uint32_t c, uint8_t i, char *t)
{
    (void)c;
    t[0] = 0;
    if (i == 0) {
        if (!xb_amt())
            text_cat(t, "OFF");
        else {
            int_text((int32_t)xb_amt() * 5, t);
            text_cat(t, "%");
        }
    } else if (i == 1 || i == 2) {
        int_text(XB_MS[i == 1 ? xb_len() : xb_ret()], t);
        text_cat(t, " MS");
    } else
        text_cat(t, XB_ON_NAME[xb_on()]);
}
static void xb_set(uint32_t c, uint8_t i, int32_t d)
{
    (void)c;
    xb_tag();
    if (i == 0)
        set2.ptest[1] = (uint8_t)clamp((int32_t)xb_amt() + (d > 0 ? 1 : -1), 0, 20);
    else if (i == 1 || i == 2)
        set2.ptest[i + 1] = (uint8_t)clamp((int32_t)(i == 1 ? xb_len() : xb_ret()) + (d > 0 ? 1 : -1), 0, (int32_t)XB_N - 1);
    else if (i == 3)
        set2.ptest[4] = (uint8_t)clamp((int32_t)xb_on() + (d > 0 ? 1 : -1), 0, (int32_t)XB_ONS - 1);
}
static void xb_turn(int i, int32_t d)
{
    char t[16];
    if (i < 0 || i > 3)
        return;
    if (!(i == 0 && off_turn(0xC8u, 0u, i, d, xb_set, xb_value)))   /* (AMOUNT: the safety detent at OFF) */
        xb_set(0u, i, d);
    xb_value(0u, i, t);
    app_say(i == 0 ? "CROSS AMOUNT" : mx_name(M_CR, (uint32_t)i), t);
    set_dirty = 1u;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static float xb_norm(int i)
{
    return i == 0 ? (float)xb_amt() * 0.05f : i == 1 ? (float)xb_len() / (float)(XB_N - 1u) :
           i == 2 ? (float)xb_ret() / (float)(XB_N - 1u) : -1.0f;
}
static brk_fxslot_t *fx_sl(uint32_t k)
{
    return k < BRK_FX_SLOTS ? &set.fx.slot[k] : &set.kfx[(k - BRK_FX_SLOTS) % BRK_KFX_SLOTS];
}
static brk_fxx_t *fxx_at(uint32_t k) { return k < BRK_FX_SLOTS ? &set.fxx[k] : &set.kfxx[(k - BRK_FX_SLOTS) % BRK_KFX_SLOTS]; }
static brk_mbc_t *mbc_at(uint32_t k) { return k < BRK_FX_SLOTS ? &set.mbc[k] : &set.kmbc[(k - BRK_FX_SLOTS) % BRK_KFX_SLOTS]; }
static uint32_t fx_foc(void) { return ui.fx_focus < BRK_FX_ALL ? ui.fx_focus : 0u; }
static uint32_t fx_seen(void) { return ui.page == PG_FX ? fx_foc() : BRK_FX_ALL; }   /* (on the screen; none: BRK_FX_ALL) */
/* what is in slot k; a number this version hasn't (another's save): EMPTY, as the engine plays it, the save's left as it is */
static uint32_t fx_ty(uint32_t k) { return fx_sl(k)->type < BRK_NFXT ? fx_sl(k)->type : (uint32_t)FXT_EMPTY; }
/* a slot's switch (a save of BEGINNER's keeps the third and the fourth silent, each until a hand is on it: fx_wake, app.c fx_apply); heard
 * now: KIL's LINK TO has the last word on its own; something for LEVELS' FX fader and SEL + FX to silence, SPACE with the chain */
static int spc_lit(void);
static int fx_quiet(uint32_t k) { return !LB_CUSTOM && set.novice && k - 2u < 2u; }
static int fx_on(uint32_t k) { return fx_ty(k) && fx_sl(k)->on && !fx_quiet(k); }
static int fx_lit(uint32_t k)            /* (kil_link_now, not kil_linked, which waits for the next pass: KIL let go, LATCH OFF, the slot's four
                                          * cards stayed dimmed with the effect heard again, 25 Dec 2026) */
{
    uint32_t l = kil_link_now();
    return (l & 7u) == k + 1u ? fx_ty(k) && l >> 4 & 1u : fx_on(k);
}
static int fx_some(void)
{
    uint32_t k, n = set2.kil_link & KIL_LON ? kil_link_n() : 0u;
    for (k = 0; k < BRK_FX_SLOTS; k++)
        if (fx_on(k) || (k + 1u == n && fx_ty(k)))
            return 1;
    return spc_lit();
}
static const char *fx_why(void)          /* nothing of the effects is heard, SPACE's neither: why (the picture, and the header while a knob turns) */
{
    return fx_mute ? SP_MUTED : set.fx.wet < 0.005f ? SP_FADER : 0;
}
static void fx_wake(uint32_t k)          /* slot k switched, or an effect picked: BEGINNER's mute is over for it; the other of the two, silent
                                          * until now, is off. (A knob wakes nothing: it gets the effect ready) */
{
    if (fx_quiet(k)) {
        set.fx.slot[5u - k].on = 0u;
        set.novice = 0u;
    }
    changed_fx();
}

/* each effect's settings, as the foot names them (K1-K3; K4 is MIX) */
static const char *const FXP_NAME[BRK_NFXT][3] = {
    {"", "", ""}, {"CUTOFF", "RESO", "MODE"}, {"BITS", "RATE", "DRIVE"}, {"GAIN", "SHAPE", "TONE"},
    {"AMOUNT", "ATTACK", "RELEASE"}, {"RATE", "DEPTH", "FEEDBK"}, {"FREQ", "SPREAD", ""}, {"RATE", "DEPTH", "PAN"},
    {"SIZE", "TONE", "PRE"}, {"TIME", "FEEDBK", "TONE"}, {"LOW", "MID", "HIGH"}, {"DRIVE", "WARMTH", "WOW"},
    {"LOW", "MID", "HIGH"}, {"DRIVE", "KNEE", "CEILING"}};

/* ------------------------------------------------------- MB COMP's detail --- */
/* (PRD A-49a) an MB COMP focused has six parts: AMOUNT (the slot's own knobs: each band's amount, MIX), each band's
 * THRESH RATIO ATTACK RELEASE, GAIN (each band's level after it, SOLO) and X-OVER (the splits, KNEE, OUTPUT). FX
 * again steps them, round (0.218: never the next slot); ALGORITHM still picks the slot (and starts at AMOUNT) */
enum { MBP_AMOUNT, MBP_LOW, MBP_MID, MBP_HIGH, MBP_GAIN, MBP_XOVER, NMBP };
static const char *const MBP_NAME[NMBP] = {"AMOUNT", "LOW", "MID", "HIGH", "GAIN", "X-OVER"};
static const char *const MBP_TAB[NMBP] = {"AMT", "LOW", "MID", "HIGH", "GAIN", "XOVER"};
static const char *const MB_BAND_NAME[MB_BANDS] = {"LOW", "MID", "HIGH"};
static const char *const MBK_BAND[4] = {"THRESH", "RATIO", "ATTACK", "RELEASE"};
static const char *const MBK_GAIN[4] = {"LOW", "MID", "HIGH", "SOLO"};
static const char *const MBK_XOVER[4] = {"LOW X", "HIGH X", "KNEE", "OUTPUT"};
/* each knob's step a detent: 1 dB of threshold, a ratio, 0.5 dB of gain, knee and output */
static const float MB_STEP[NMBP][4] = {{0.0f, 0.0f, 0.0f, 0.0f},
                                       {1.0f / 48.0f, 1.0f / 14.0f, 0.02f, 0.02f},
                                       {1.0f / 48.0f, 1.0f / 14.0f, 0.02f, 0.02f},
                                       {1.0f / 48.0f, 1.0f / 14.0f, 0.02f, 0.02f},
                                       {1.0f / 48.0f, 1.0f / 48.0f, 1.0f / 48.0f, 0.0f},
                                       {0.02f, 0.02f, 1.0f / 24.0f, 1.0f / 48.0f}};
/* the bands' colours: the low warm, the mid amber, the high ice; dim for fills, a darker tint for the bands not
 * focused */
static const uint16_t MB_COL[MB_BANDS] = {RGB(255, 104, 72), RGB(255, 184, 70), RGB(130, 210, 255)};
static const uint16_t MB_DIM[MB_BANDS] = {RGB(120, 44, 30), RGB(116, 80, 26), RGB(44, 84, 112)};
static const uint16_t MB_TINT_HI[MB_BANDS] = {RGB(58, 30, 26), RGB(52, 42, 22), RGB(26, 40, 56)};

static int mb_detail(uint32_t slot)      /* the focused MB COMP past AMOUNT: K1-K4 edit its detail */
{
    return !MFX_NOMORE && slot == fx_foc() && fx_sl(slot)->type == FXT_MBCOMP &&
           ui.fx_page != MBP_AMOUNT && ui.fx_page < NMBP;
}
static const char *mb_knob_name(int i)
{
    return ui.fx_page == MBP_GAIN ? MBK_GAIN[i & 3] : ui.fx_page == MBP_XOVER ? MBK_XOVER[i & 3] : MBK_BAND[i & 3];
}
static float *mb_knob_val(brk_mbc_t *m, int i)   /* the setting knob i turns (0: SOLO, not a float) */
{
    uint32_t b = (uint32_t)(ui.fx_page - MBP_LOW) % MB_BANDS;
    i &= 3;
    if (ui.fx_page == MBP_GAIN)
        return i < 3 ? &m->gain[i] : 0;
    if (ui.fx_page == MBP_XOVER)
        return i == 0 ? &m->xlo : i == 1 ? &m->xhi : i == 2 ? &m->knee : &m->out;
    return i == 0 ? &m->thr[b] : i == 1 ? &m->ratio[b] : i == 2 ? &m->att[b] : &m->rel[b];
}
static void db_text(float db, char *t)   /* "+3.5DB", "-30.0DB", "0 DB" */
{
    t[0] = 0;
    if (db > -0.05f && db < 0.05f)
        text_cat(t, "0 DB");
    else
        signed_tenths(db, "DB", t);
}
static void ms_text(float ms, char *t)   /* "0.4MS", "150MS" */
{
    t[0] = 0;
    if (ms < 9.95f)
        tenths_text((int32_t)(ms * 10.0f + 0.5f), t);
    else
        int_text((int32_t)(ms + 0.5f), t);
    text_cat(t, "MS");
}
static void ratio_text(float r, char *t) /* "OFF", "2.5:1", "8:1", "LIMIT" */
{
    int32_t r10 = (int32_t)(r * 10.0f + 0.5f);
    t[0] = 0;
    if (r >= 999.0f)
        text_cat(t, "LIMIT");
    else if (r10 <= 10)
        text_cat(t, "OFF");
    else {
        if (r10 % 10)
            tenths_text(r10, t);
        else
            int_text(r10 / 10, t);
        text_cat(t, ":1");
    }
}
static void mb_value(int i, char *t)
{
    brk_mbc_t *m = mbc_at(fx_foc());
    float *v;
    i &= 3;
    t[0] = 0;
    if (ui.fx_page == MBP_GAIN && i == 3) {
        text_cat(t, m->solo && m->solo <= MB_BANDS ? MB_BAND_NAME[m->solo - 1u] : "OFF");
        return;
    }
    v = mb_knob_val(m, i);
    if (ui.fx_page == MBP_GAIN)
        db_text(brk_mb_db24(*v), t);
    else if (ui.fx_page == MBP_XOVER) {
        if (i == 0)
            hz_text(brk_mb_xlo_hz(*v), t);
        else if (i == 1)
            hz_text(brk_mb_xhi_hz(*v), t);
        else if (i == 2) {               /* (a width: no sign) */
            if (*v < 0.01f)
                text_cat(t, "HARD");
            else {
                tenths_text((int32_t)(brk_mb_knee_db(*v) * 10.0f + 0.5f), t);
                text_cat(t, "DB");
            }
        } else
            db_text(brk_mb_db24(*v), t);
    } else if (i == 0)
        db_text(brk_mb_thr_db(*v), t);
    else if (i == 1)
        ratio_text(brk_mb_ratio(*v), t);
    else
        ms_text(i == 2 ? brk_mb_att_ms(*v) : brk_mb_rel_ms(*v), t);
}
static void mb_knob_turn(int i, int32_t d)
{
    brk_mbc_t *m = mbc_at(fx_foc());
    char t[16], n[24];
    i &= 3;
    if (ui.fx_page == MBP_GAIN && i == 3)
        m->solo = (uint8_t)clamp((int32_t)m->solo + (d > 0 ? 1 : -1), 0, MB_BANDS);
    else {
        float *v = mb_knob_val(m, i);
        *v = knob_f(*v, d, MB_STEP[ui.fx_page % NMBP][i], 0.0f, 1.0f);
    }
    mb_value(i, t);
    n[0] = 0;
    if (ui.fx_page >= MBP_LOW && ui.fx_page <= MBP_HIGH) {   /* "LOW RATIO" */
        text_cat(n, MB_BAND_NAME[ui.fx_page - MBP_LOW]);
        text_cat(n, " ");
    } else if (ui.fx_page == MBP_GAIN && i < 3)
        text_cat(n, "GAIN ");
    text_cat(n, mb_knob_name(i));
    app_say(n, t);
    ui.redraw |= RG_BLOCKS;
    changed_fx();
}
/* ------------------------------------------- the other effects' MORE and MOD --- */
/* (PRD A-49b) every other effect has three parts: MAIN (its settings, as always), MORE (brk_fxx_t x[0..3]: XK) and
 * MOD (x[4..7]: a modulator on one of its settings). FX again steps them, round (0.218) */
#if MFX_NOMORE && MFX_NOMOD
enum { XP_MAIN, NXP, XP_MORE, XP_MOD };
static const char *const XP_NAME[NXP] = {"MAIN"};
#elif MFX_NOMORE
enum { XP_MAIN, XP_MOD, NXP, XP_MORE };
static const char *const XP_NAME[NXP] = {"MAIN", "MOD"};
#elif MFX_NOMOD
enum { XP_MAIN, XP_MORE, NXP, XP_MOD };
static const char *const XP_NAME[NXP] = {"MAIN", "MORE"};
#else
enum { XP_MAIN, XP_MORE, XP_MOD, NXP };
static const char *const XP_NAME[NXP] = {"MAIN", "MORE", "MOD"};
#endif
enum { XU_PCT, XU_HZ, XU_DB, XU_CH, XU_MS, XU_DEG, XU_Q, XU_HZF };
/* each effect's MORE knobs, one after another (XK_AT: where each effect's start; the next one's start ends it): a
 * name, its unit, the choices' count, OFF at an end (1: at 0, 2: at 1), then its range (lo, hi) or its choices */
typedef struct {
    const char *name;
    uint8_t unit, n, off;
    union { float r[2]; const char *const *ch; } u;
} xk_t;
static const char *const CH_SLOPE[2] = {"12 DB", "24 DB"}, *const CH_DSHAPE[4] = {"SOFT", "TUBE", "HARD", "FOLD"};
static const char *const CH_RATIO[8] = {"1.5:1", "2:1", "3:1", "4:1", "6:1", "8:1", "12:1", "20:1"};
static const char *const CH_WAVE[3] = {"SINE", "TRI", "SQUARE"}, *const CH_RMODE[2] = {"RING", "AM"};
static const char *const CH_TSHAPE[4] = {"SINE", "TRI", "SQUARE", "SAW"};
static const xk_t XK[] = {
    {"DRIVE", XU_PCT, 0, 0, {{0}}},
    {"SLOPE", XU_CH, 2, 0, {.ch = CH_SLOPE}},
    {"SPREAD", XU_PCT, 0, 0, {{0}}},
    {"TONE", XU_HZ, 0, 2, {.r = {1000.0f, 20000.0f}}},
    {"DITHER", XU_PCT, 0, 0, {{0}}},
    {"SHAPE", XU_CH, 4, 0, {.ch = CH_DSHAPE}},
    {"BIAS", XU_PCT, 0, 0, {{0}}},
    {"LOW CUT", XU_HZ, 0, 1, {.r = {20.0f, 800.0f}}},
    {"RATIO", XU_CH, 8, 0, {.ch = CH_RATIO}},
    {"MAKE-UP", XU_DB, 0, 0, {.r = {0.0f, 12.0f}}},
    {"SC HPF", XU_HZ, 0, 1, {.r = {20.0f, 300.0f}}},
    {"DELAY", XU_MS, 0, 0, {.r = {0.2f, 2.7f}}},
    {"SPREAD", XU_DEG, 0, 0, {.r = {0.0f, 180.0f}}},
    {"SYNC", XU_CH, BRK_FLSYNCS, 0, {.ch = BRK_FLSYNC_NAME}},
    {"WAVE", XU_CH, 3, 0, {.ch = CH_WAVE}},
    {"MODE", XU_CH, 2, 0, {.ch = CH_RMODE}},
    {"SHAPE", XU_CH, 4, 0, {.ch = CH_TSHAPE}},
    {"SMOOTH", XU_PCT, 0, 0, {{0}}},
    {"WIDTH", XU_PCT, 0, 0, {{0}}},
    {"LOW CUT", XU_HZ, 0, 1, {.r = {20.0f, 600.0f}}},
    {"MOD", XU_PCT, 0, 0, {{0}}},
    {"DIFFUSE", XU_PCT, 0, 0, {{0}}},
    {"WIDTH", XU_PCT, 0, 0, {{0}}},
    {"LOW CUT", XU_HZ, 0, 1, {.r = {20.0f, 1000.0f}}},
    {"DUCK", XU_PCT, 0, 0, {{0}}},
    {"LOW F", XU_HZ, 0, 0, {.r = {40.0f, 400.0f}}},
    {"MID Q", XU_Q, 0, 0, {.r = {0.3f, 4.0f}}},
    {"HIGH F", XU_HZ, 0, 0, {.r = {2000.0f, 16000.0f}}},
    {"LEVEL", XU_DB, 0, 0, {.r = {-12.0f, 12.0f}}},
    {"FLUTTER", XU_PCT, 0, 0, {{0}}},
    {"WOW RATE", XU_HZF, 0, 0, {.r = {0.1f, 3.0f}}},
    {"HISS", XU_PCT, 0, 0, {{0}}},
    {"BIAS", XU_PCT, 0, 0, {{0}}},
    {"OUTPUT", XU_DB, 0, 0, {.r = {-12.0f, 0.0f}}},
};
static const uint8_t XK_AT[BRK_NFXT + 1] = {0, 0, 3, 5, 8, 11, 14, 16, 18, 22, 25, 29, 32, 32, 34};
static const xk_t *xk(uint32_t ty, int i)   /* effect ty's MORE knob i, 0 for none */
{
    uint32_t a = XK_AT[ty % BRK_NFXT] + (uint32_t)(i & 3);
    if (MFX_NOMORE)
        return 0;
    return a < XK_AT[ty % BRK_NFXT + 1u] ? &XK[a] : 0;
}
static const char *const MODK[4] = {"RATE", "DEPTH", "SHAPE", "TARGET"};

static uint32_t fx_npages(uint32_t t) { return (MFX_NOMORE && MFX_NOMOD) || t == FXT_EMPTY ? 1u : t == FXT_MBCOMP ? NMBP : NXP; }
static brk_fxx_t *fxx_of(uint32_t k)     /* slot k's extras, its effect's defaults if they were another's */
{
    brk_fxx_t *x = fxx_at(k);
    if (x->type != fx_ty(k))
        brk_fxx_defaults(x, (int)fx_ty(k));
    return x;
}
static int x_detail(uint32_t slot)       /* the focused slot (not an MB COMP) on MORE or MOD */
{
    uint32_t t = fx_sl(slot)->type;
    return !(MFX_NOMORE && MFX_NOMOD) && slot == fx_foc() && t != FXT_MBCOMP && t != FXT_EMPTY && ui.fx_page && ui.fx_page < NXP;
}
#if LB_BIG
static const char *fx_part_name(void)    /* the focused slot's part past its first (the VST's core: "" on the first) */
{
    uint32_t t = fx_sl(fx_foc())->type;
    return !ui.fx_page ? "" : t == FXT_MBCOMP ? MBP_NAME[ui.fx_page % NMBP] : XP_NAME[ui.fx_page % NXP];
}
#endif
static const char *base_param_name(uint32_t slot, int i);
static const char *x_name(int i)
{
    const xk_t *k = xk(fx_sl(fx_foc())->type, i);
    return (!MFX_NOMOD && ui.fx_page == XP_MOD) ? MODK[i & 3] : k ? k->name : "";
}
static void x_value(int i, char *t)
{
    uint32_t ty = fx_sl(fx_foc())->type % BRK_NFXT;
    const brk_fxx_t *x = fxx_of(fx_foc());
    const xk_t *k = xk(ty, i);
    float v = x->x[(i & 3) + ((!MFX_NOMOD && ui.fx_page == XP_MOD) ? 4 : 0)], f, lo, hi;
    t[0] = 0;
    if ((!MFX_NOMOD && ui.fx_page == XP_MOD)) {
        i &= 3;
        if (i == 0)
            text_cat(t, BRK_MOD_DIV_NAME[brk_idx(v, BRK_MOD_DIVS)]);
        else if (i == 2)
            text_cat(t, BRK_MOD_SHAPE_NAME[brk_idx(v, BRK_MOD_SHAPES)]);
        else if (i == 3)
            text_cat(t, base_param_name(fx_foc(), (int)brk_idx(v, 4u)));
        else if (v > 0.49f && v < 0.51f)
            text_cat(t, "OFF");
        else {
            if (v > 0.5f)
                text_cat(t, "+");
            pct_text((v - 0.5f) * 2.0f, t + (v > 0.5f));
        }
        return;
    }
    if (!k)
        return;
    if ((k->off == 1u && v < 0.005f) || (k->off == 2u && v > 0.99f)) {
        text_cat(t, "OFF");
        return;
    }
    lo = k->u.r[0];
    hi = k->u.r[1];
    f = lo + (hi - lo) * v;              /* (linear; the log ones below) */
    switch (k->unit) {
    case XU_HZ: hz_text(lo * brk_exp2f(v * brk_log2f(hi / lo)), t); break;
    case XU_HZF: hundredths_text(lo * brk_exp2f(v * brk_log2f(hi / lo)), t); text_cat(t, "HZ"); break;
    case XU_Q: text_cat(t, "Q "); hundredths_text(lo * brk_exp2f(v * brk_log2f(hi / lo)), t + 2); break;
    case XU_DB: db_text(f, t); break;
    case XU_CH: text_cat(t, k->u.ch[brk_idx(v, k->n)]); break;
    case XU_MS: ms_text(f, t); break;
    case XU_DEG: int_text((int32_t)(f + 0.5f), t); text_cat(t, " DEG"); break;
    default: pct_text(v, t); break;
    }
}
static void x_knob_turn(int i, int32_t d)
{
    uint32_t ty = fx_sl(fx_foc())->type % BRK_NFXT, j = (uint32_t)(i & 3) + ((!MFX_NOMOD && ui.fx_page == XP_MOD) ? 4u : 0u);
    brk_fxx_t *x = fxx_of(fx_foc());
    const xk_t *k = xk(ty, i);
    static const uint8_t MODN[4] = {BRK_MOD_DIVS, 0, BRK_MOD_SHAPES, 4};
    uint32_t n = (!MFX_NOMOD && ui.fx_page == XP_MOD) ? MODN[i & 3] : k && k->unit == XU_CH ? k->n : 0u;
    char t[16];
    if (ui.fx_page == XP_MORE && !k)
        return;
    x->x[j] = knob_f(x->x[j], d, n ? 1.0f / (float)(n - 1u) : 0.02f, 0.0f, 1.0f);
    x_value(i, t);
    app_say(x_name(i), t);
    ui.redraw |= RG_BLOCKS;
    changed_fx();
}

static void fx_part_turn(int32_t d)      /* (ALGORITHM, the slot's parts, MAIN MORE MOD, both ways: MFX_NOMORE, MFX_NOMOD at 0) */
{
    uint32_t n = fx_npages(fx_sl(fx_foc())->type);
    ui.fx_page = (uint8_t)((ui.fx_page + (d > 0 ? 1u : n - 1u)) % n);
    page_say();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}

/* ------------------------------------------------------------- SPACE --- */
/* FX's fifth tab (SPEC 2.5): the break into an echo and a reverb after the chain, no slot taken. Saved since 25 Dec 2026, four bytes of set2,
 * each 1 + its value: ECHO, REVERB, SIZE 0..100, TAKES 0 the whole break, 1 its snares, 2 its kicks, 3 its hats; 0 an older save's: OFF, SIZE
 * 60. TIME, and how the echoes go away, are the DUB key's. PRESETS a ROOM: it writes the four, and TIME where it has one. LEVELS' FX fader
 * and SEL + FX's silence turn it down with the chain */
enum { SP_E, SP_V, SP_S, SP_T };
static const uint8_t SP_ROOM[8][5] = {   /* as they are saved: ECHO, REVERB, SIZE, TAKES; then 1 + TIME; 0: as it is. (The SPEC's guesses, but
                                          * ROOM 28 > 60, SNARE ROOM 46 > 70, SNARE DUB's ECHO 56 > 66, HAT DUB's 40 > 60: 18 to 25 dB under the
                                          * break in its gaps, nobody would have heard them; now each is 8 to 13 under) */
    {1, 1, 0, 1, 0}, {1, 61, 25, 1, 0}, {1, 37, 81, 1, 0}, {47, 13, 61, 1, 4}, {1, 71, 31, 2, 0}, {67, 21, 57, 2, 2}, {1, 31, 85, 3, 0},
    {61, 11, 41, 4, 1}};
static struct { uint8_t own[5], was[5]; uint32_t t; } spc;   /* (not saved: the player's own beside the rooms; what SEL + FX or SEL + REC put
                                          * out, and when) */
static uint32_t spc_at(uint32_t i)
{
    uint32_t v = set2.space[i], n = i == SP_T ? 4u : 101u;
    return v ? (v < n ? v : n) - 1u : i == SP_S ? 60u : 0u;
}
static int spc_lit(void) { return spc_at(SP_E) + spc_at(SP_V) > 0u; }
static uint32_t spc_mask(void)           /* (the slices it takes, 1 << BRK_ROLE_*; 0 every one) */
{
    static const uint8_t R[4] = {0, 1u << BRK_ROLE_SNARE, 1u << BRK_ROLE_KICK, 1u << BRK_ROLE_HAT};
    return R[spc_at(SP_T)];
}
static void spc_push(void)               /* to the engine: app.c fx_apply, whatever moves the effects, their fader, their silence */
{
    float e = (float)spc_at(SP_E) * 0.01f, v = (float)spc_at(SP_V) * 0.01f, w = fx_mute ? 0.0f : set.fx.wet;
    if (spc_mask())
        w *= 2.0f;                       /* (a few hits alone: the rest of the break covers what rings) */
    e *= e * w;
    v *= v * 0.6f * w;
    brk_fx_sends(e, v, (float)spc_at(SP_S) * 0.01f, spc_mask());
    brk_space(spc_mask(), e, v);
}
static void spc_keep(uint8_t *a)         /* the four and TIME, as SP_ROOM has them */
{
    uint32_t i;
    for (i = 0; i < 4u; i++)
        a[i] = (uint8_t)(1u + spc_at(i));
    a[4] = (uint8_t)(1u + set.fx.dub_div);
}
static void spc_set(const uint8_t *a)
{
    uint32_t i;
    for (i = 0; i < 4u; i++)
        if (a[i])
            set2.space[i] = a[i];
    if (a[4])
        set.fx.dub_div = (uint8_t)(a[4] - 1u);
}
static uint32_t spc_room(void)           /* which room the four are, 0 OFF, 8 none of them: turned finer */
{
    uint32_t r = 0u;
    if (spc_lit())
        for (r = 1u; r < 8u && memcmp(SP_ROOM[r], set2.space, 4u); r++)
            ;
    return r;
}
static int spc_flip(int rec)             /* SEL + FX: ECHO and REVERB out; again, all as it was. SEL + REC the same, back within 4 s */
{
    int on = spc_lit();
    if (on) {
        spc_keep(spc.was);
        spc_set(SP_ROOM[0]);
        spc.t = plat_ms();
    } else if (!rec || plat_ms() - spc.t < 4000u)
        spc_set(spc.was);
    app_say(T_SPACE, on && rec ? PL_UNDO : SP_NAME[spc_room()]);
    changed_fx();
    return 1;
}
static const char *spd_name(uint32_t p, uint32_t k)
{
    static const char *const N[4] = {"ECHO", "TIME", "REVERB", "SIZE"};
    (void)p;
    return N[k];
}
static void spd_value(uint32_t p, uint32_t k, char *t)
{
    uint32_t v = spc_at(k ? k - 1u : 0u);
    (void)p;
    t[0] = 0;
    if (k == 1u)
        text_cat(t, BRK_DUB_DIV_NAME[set.fx.dub_div % BRK_DUB_DIVS]);
    else if (!v && k < 3u)
        text_cat(t, "OFF");
    else
        pct_text((float)v * 0.01f, t);
}
static float spd_norm(uint32_t p, uint32_t k) { (void)p; return k == 1u ? -1.0f : (float)spc_at(k ? k - 1u : 0u) * 0.01f; }
static const char *spd_wait(uint32_t p, uint32_t k)
{
    const char *w = fx_why();
    (void)p;
    return nh(w ? w : k == 1u && !spc_at(SP_E) ? NH_ECHO : k == 3u && !spc_at(SP_V) ? NH_REVERB : 0);
}
static void spd_turn(uint32_t p, uint32_t k, int32_t d)
{
    char t[16];
    uint32_t i = k ? k - 1u : 0u;
    if (k == 1u)
        set.fx.dub_div = (uint8_t)clamp((int32_t)(set.fx.dub_div % BRK_DUB_DIVS) + d, 0, (int32_t)BRK_DUB_DIVS - 1);
    else
        set2.space[i] = (uint8_t)(1 + clamp((int32_t)spc_at(i) + d * 2, 0, 100));
    spd_value(p, k, t);
    app_say(spd_name(p, k), t);
    changed_fx();
}
static int spd_presets(int32_t d)        /* (25 Dec 2026: a wheel with two ends: OFF all the way left, the player's own, once there is one, all the way right) */
{
    int32_t r = (int32_t)spc_room(), n = r + d, top;
    if (r == 8)
        spc_keep(spc.own);
    top = spc.own[0] ? 8 : 7;
    n = n < 0 ? 0 : n > top ? top : n;
    if (n != r) {
        spc_set(n == 8 ? spc.own : SP_ROOM[n]);
        changed_fx();
    }
    app_say(T_SPACE, SP_NAME[n]);
    return 1;
}
static int spd_clear(void) { return spc_flip(1); }
static int spd_onoff(void) { return fx_mute ? 0 : spc_flip(0); }   /* (everything silent: they all come back first) */
static void spd_load(void)
{
    memset(&spc, 0, sizeof spc);
    memset(wheel_own, 0, sizeof wheel_own);   /* (RESET, FX AND MIX: YOURS and the pairs that were a save's aren't found again) */
}
static void spd_draw(const brk_status_t *st, uint32_t now)   /* what goes in, lit as it does; the echoes going away in time, the reverb behind them */
{
    static const uint8_t S16[BRK_DUB_DIVS] = {2, 3, 4, 6};
    const brk_break_t *b = brk_get_break();
    int32_t top, i, dt = S16[set.fx.dub_div % BRK_DUB_DIVS] * 7;
    int in = st->slice >= 0 && b && (!spc_mask() || b->roles[st->slice] & spc_mask());
    const char *w = fx_why();
    (void)now;
    for (top = 0; top < 104; top += 52) {
        float h = (float)spc_at(SP_E) * 0.68f, r = (float)spc_at(SP_V) * 0.68f;
        cv_begin(240, 52, C_BLACK);
        cv_oy = -top;
        cv_text(4, 0, &FONT_B, SP_NAME[spc_room()], spc_lit() && !w ? C_HI : C_GRAY);
        cv_text(236 - text_w(&FONT_XS, SP_TAKE[spc_at(SP_T)]), 1, &FONT_XS, SP_TAKE[spc_at(SP_T)], C_GRAY);
        cv_rect(4, 18, 6, 68, in ? C_WHITE : C_DIM);
        for (i = 0; i < 222; i++) {
            cv_rect(14 + i, 86 - (int32_t)r, 1, (int32_t)r, C_DIM);
            r *= 0.985f + 0.000135f * (float)spc_at(SP_S);
        }
        for (i = 4 + dt; i < 230; i += dt) {
            cv_rect(i, 86 - (int32_t)h, 6, (int32_t)h, w ? C_DIM : C_HI);
            h *= brk_clampf(set.fx.dub_fb, 0.0f, 1.0f);
        }
        cv_rect(0, 86, 240, 1, C_LINE);
        if (w || !spc_lit())
            cv_text(4, 90, &FONT_XS, w ? w : SP_OFF, C_HI);
        cv_oy = 0;
        cv_blit(0, 88u + (uint32_t)top);
    }
}
static const page_t SP_DOOR = {.say = SP_SAY, .name = spd_name, .value = spd_value, .norm = spd_norm, .wait = spd_wait, .turn = spd_turn,
    .presets = spd_presets, .clear = spd_clear, .onoff = spd_onoff, .load = spd_load, .draw = spd_draw};

static const char *fx_param_name(uint32_t slot, int i)
{
    if (mb_detail(slot))
        return mb_knob_name(i);
    if (x_detail(slot))
        return x_name(i);
    return base_param_name(slot, i);
}
static const char *base_param_name(uint32_t slot, int i)   /* its MAIN part's */
{
    uint32_t t = fx_ty(slot);
    if (i == 3)
        return t == FXT_EMPTY ? "" : t == FXT_DELAY ? "SEND" : t == FXT_EQ ? "MID FREQ" : "MIX";
    return FXP_NAME[t][i & 3];
}

static void fx_value(uint32_t slot, int i, char *t)
{
    const brk_fxslot_t *sl = fx_sl(slot);
    float v = i == 3 ? sl->mix : sl->p[i & 3];
    t[0] = 0;
    if (mb_detail(slot)) {
        mb_value(i, t);
        return;
    }
    if (x_detail(slot)) {
        x_value(i, t);
        return;
    }
    if (sl->type == FXT_DRIVE && (i == 1 || i == 2)) {   /* DRIVE: GAIN, SHAPE (MORE's), TONE; its LEVEL as saved */
        if (i == 1)
            text_cat(t, CH_DSHAPE[brk_idx(fxx_of(slot)->x[0], 4u)]);
        else
            pct_text(sl->p[1], t);
        return;
    }
    if (!fx_param_name(slot, i)[0])
        return;                          /* (EMPTY has none) */
    if (i == 3) {
        if (sl->type == FXT_EQ)          /* the EQ's K4: the mid's frequency */
            hz_text(200.0f * brk_exp2f(v * 4.64f), t);
        else
            pct_text(v, t);
        return;
    }
    switch (sl->type * 4 + i) {
#if !(MFX_OFF >> 10 & 1)   /* EQ */
    case FXT_EQ * 4 + 0:
    case FXT_EQ * 4 + 1:
    case FXT_EQ * 4 + 2: {               /* -12 .. +12 dB, flat in the middle */
        float db = (v - 0.5f) * 24.0f;
        if (db > -0.25f && db < 0.25f)
            text_cat(t, "0 DB");
        else
            signed_tenths(db, "DB", t);
        return;
    }
#endif
#if !(MFX_OFF >> 11 & 1)   /* TAPE */
    case FXT_TAPE * 4 + 0: int_text((int32_t)(v * 24.0f + 0.5f), t); text_cat(t, " DB"); return;
#endif
#if !(MFX_OFF >> 13 & 1)   /* CLIP */
    case FXT_CLIP * 4 + 0: text_cat(t, "+"); int_text((int32_t)(v * 24.0f + 0.5f), t + 1); text_cat(t, " DB"); return;
    case FXT_CLIP * 4 + 1: text_cat(t, v < 0.34f ? "SOFT " : v < 0.67f ? "MID " : "HARD ");
        {
            char d[8];
            pct_text(v, d);
            text_cat(t, d);
        }
        return;
    case FXT_CLIP * 4 + 2:
        if (v < 0.005f)
            text_cat(t, "0 DB");
        else
            signed_tenths(-v * 12.0f, "DB", t);
        return;
#endif
#if !(MFX_OFF >> 12 & 1)   /* MBCOMP */
    case FXT_MBCOMP * 4 + 0:
    case FXT_MBCOMP * 4 + 1:
    case FXT_MBCOMP * 4 + 2: {           /* its amount as the band's ratio (LOAF BREAKER: the detail's, as the engine) */
        int32_t r10 = (int32_t)((1.0f + (brk_mb_ratio(mbc_at(slot)->ratio[i % MB_BANDS]) - 1.0f) * v) * 10.0f + 0.5f);
        if (r10 >= 10000)
            text_cat(t, "LIMIT");
        else if (r10 <= 10)
            text_cat(t, "OFF");
        else {
            tenths_text(r10, t);
            text_cat(t, ":1");
        }
        return;
    }
#endif
#if !(MFX_OFF >> 1 & 1)   /* FILTER */
    case FXT_FILTER * 4 + 0: hz_text(30.0f * brk_exp2f(v * 9.06f), t); return;
    case FXT_FILTER * 4 + 2: text_cat(t, v < 0.33f ? "LP" : v < 0.67f ? "BP" : "HP"); return;
#endif
#if !(MFX_OFF >> 2 & 1)   /* CRUNCH */
    case FXT_CRUNCH * 4 + 0: int_text((int32_t)(16.0f - 14.0f * v + 0.5f), t); text_cat(t, " BIT"); return;
    case FXT_CRUNCH * 4 + 1: hz_text(44100.0f * brk_exp2f(-v * 5.46f), t); return;
#endif
#if !(MFX_OFF >> 3 & 1)   /* DRIVE */
    case FXT_DRIVE * 4 + 0: times_text(1.0f + 29.0f * v * v, t); return;
#endif
#if !(MFX_OFF >> 4 & 1)   /* PUNCH */
    case FXT_PUNCH * 4 + 1: tenths_text((int32_t)((0.1f + 29.9f * v * v) * 10.0f + 0.5f), t); text_cat(t, "MS"); return;
    case FXT_PUNCH * 4 + 2: int_text((int32_t)(20.0f + 480.0f * v + 0.5f), t); text_cat(t, "MS"); return;
#endif
#if !(MFX_OFF >> 5 & 1)   /* FLANGER */
    case FXT_FLANGER * 4 + 0: hundredths_text(0.02f * brk_exp2f(v * 9.0f), t); text_cat(t, "HZ"); return;
    case FXT_FLANGER * 4 + 2: {
        int32_t x = (int32_t)((2.0f * v - 1.0f) * 90.0f + (v < 0.5f ? -0.5f : 0.5f));
        t[0] = x > 0 ? '+' : x < 0 ? '-' : 0;
        t[1] = 0;
        int_text(x < 0 ? -x : x, t + (x != 0));
        text_cat(t, "%");
        return;
    }
#endif
#if !(MFX_OFF >> 6 & 1)   /* RING */
    case FXT_RING * 4 + 0: hz_text(20.0f * brk_exp2f(v * 6.64f), t); return;
#endif
#if !(MFX_OFF >> 8 & 1)   /* REVERB */
    case FXT_REVERB * 4 + 1: text_cat(t, v < 0.34f ? "BRIGHT " : v < 0.67f ? "WARM " : "DARK ");
        {
            char d[8];
            pct_text(v, d);
            text_cat(t, d);
        }
        return;
    case FXT_REVERB * 4 + 2: int_text((int32_t)(v * 60.0f + 0.5f), t); text_cat(t, "MS"); return;
#endif
#if !(MFX_OFF >> 9 & 1)   /* DELAY */
    case FXT_DELAY * 4 + 0: {
        uint32_t d = (uint32_t)(v * (float)(BRK_DLY_DIVS - 1u) + 0.5f);
        text_cat(t, BRK_DLY_DIV_NAME[d < BRK_DLY_DIVS ? d : 0u]);
        return;
    }
    case FXT_DELAY * 4 + 1: pct_text(v * 0.95f, t); return;
#endif
#if !(MFX_OFF >> 7 & 1)   /* TREMOLO */
    case FXT_TREMOLO * 4 + 0: {
        uint32_t d = (uint32_t)(v * (float)(BRK_TREM_DIVS - 1u) + 0.5f);
        text_cat(t, BRK_TREM_DIV_NAME[d < BRK_TREM_DIVS ? d : 0u]);
        return;
    }
#endif
    default:
        pct_text(v, t);
        return;
    }
}
static const char *fx_tab(uint32_t i)    /* (a slot's tab: the name of what is in it) */
{
    uint32_t t = fx_ty(i);
    return !t ? "-" : fxt_nm(t);
}

static void fx_knob_turn(uint32_t slot, int i, int32_t d)
{
    brk_fxslot_t *sl = fx_sl(slot);
    char t[16];
    float step = 0.02f;
    if (i >= 0 && i <= 3 && mb_detail(slot)) {
        mb_knob_turn(i, d);
        return;
    }
    if (i >= 0 && i <= 3 && x_detail(slot)) {
        x_knob_turn(i, d);
        return;
    }
    if (i < 0 || i > 3 || !fx_param_name(slot, i)[0])
        return;
    if (slot >= BRK_FX_SLOTS)            /* (25 Dec 2026, FLEXOR: a knob switches nothing on. One of the chain's slots off gets ready in silence, SEL +
                                          * FX puts it on; the kick's two have no such switch: SWITCHED OFF: TURN A KNOB) */
        sl->on = 1u;
    if (sl->type == FXT_DRIVE && i == 1)
        fxx_of(slot)->x[0] = knob_f(fxx_of(slot)->x[0], d, 1.0f / 3.0f, 0.0f, 1.0f);
    else if (sl->type == FXT_DRIVE && i == 2)
        sl->p[1] = knob_f(sl->p[1], d, 0.02f, 0.0f, 1.0f);
    else if (i == 3)
        sl->mix = knob_f(sl->mix, d, 0.02f, 0.0f, 1.0f);
    else {
        if (sl->type == FXT_FILTER && i == 2)
            step = 0.5f;                 /* LP, BP, HP */
        else if (sl->type == FXT_TREMOLO && i == 0)
            step = 1.0f / (float)(BRK_TREM_DIVS - 1u);
        else if (sl->type == FXT_DELAY && i == 0)
            step = 1.0f / (float)(BRK_DLY_DIVS - 1u);
        sl->p[i] = knob_f(sl->p[i], d, step, 0.0f, 1.0f);
    }
    fx_value(slot, i, t);
    app_say(fx_param_name(slot, i), t);
    ui.redraw |= RG_BLOCKS;
    changed_fx();
}

/* LOAF BREAKER: each effect's settings remembered (pats.mem): put as a slot leaves it, got back as one turns to it */
static uint16_t fxm_q(float v) { return (uint16_t)(brk_clampf(v, 0.0f, 1.0f) * 65535.0f + 0.5f); }
static float fxm_f(uint16_t q) { return (float)q * (1.0f / 65535.0f); }
static void fx_mem_put(const brk_fxslot_t *sl, const brk_fxx_t *x)
{
    uint32_t t = sl->type, i;
    uint16_t *m;
    if (t == FXT_EMPTY || t >= BRK_NFXT)
        return;
    m = FX_KICK() ? pats.kfm[t] : pats.mem.fx[t];   /* (KICK FX: its own memory) */
    for (i = 0; i < 3u; i++)
        m[i] = fxm_q(sl->p[i]);
    m[3] = fxm_q(sl->mix);
    for (i = 0; i < BRK_FXX; i++)
        m[4u + i] = fxm_q(x->type == t ? x->x[i] : 0.0f);
    if (x->type != t) {                  /* (extras of another effect: this one's starting ones) */
        brk_fxx_t d;
        brk_fxx_defaults(&d, (int)t);
        for (i = 0; i < BRK_FXX; i++)
            m[4u + i] = fxm_q(d.x[i]);
    }
    if (FX_KICK())
        pats.kfm_ok |= (uint16_t)(1u << t);
    else
        pats.mem.fx_ok |= (uint16_t)(1u << t);
}
static int fx_mem_get(brk_fxslot_t *sl, brk_fxx_t *x)   /* 1: sl and x as the effect was left */
{
    uint32_t t = sl->type, i;
    const uint16_t *m;
    if (t >= BRK_NFXT || !((FX_KICK() ? pats.kfm_ok : pats.mem.fx_ok) >> t & 1u))
        return 0;
    m = FX_KICK() ? pats.kfm[t] : pats.mem.fx[t];
    for (i = 0; i < 3u; i++)
        sl->p[i] = fxm_f(m[i]);
    sl->mix = fxm_f(m[3]);
    for (i = 0; i < BRK_FXX; i++)
        x->x[i] = fxm_f(m[4u + i]);
    return 1;
}
/* FLEXOR's two presets (they stood at the end of the effects' list; on the new wheel an EQ, a COMP come in as them) */
static uint32_t mb_preset(uint32_t k)    /* an MB COMP set as MAGIC MBC (its detail's rsv[0]: 3), else 0 */
{
    return fx_sl(k)->type == FXT_MBCOMP && mbc_at(k)->rsv[0] == 3u ? 3u : 0u;
}
static int eq_magic_is(uint32_t k)       /* an EQ set as MAGIC EQ: its extras' rsv[0] 1 */
{
    const brk_fxx_t *x = fxx_at(k);
    return fx_sl(k)->type == FXT_EQ && x->type == FXT_EQ && x->rsv[0] == 1u;
}
static const char *fx_name(uint32_t k)
{
    uint32_t r = mb_preset(k);
    return r == 3u ? "MAGIC MBC" : eq_magic_is(k) ? "MAGIC EQ" : fxt_nm(fx_ty(k));
}
/* LOAF BREAKER: MAGIC MBC, FLEXOR's MB COMP (10 Nov 2026, set by ear on the FM-1): the low untouched at its threshold
 * (0 dB, 8:1, 10 / 150 ms) and 6 dB down, the mid -34 dB 3:1 5 / 100 ms, the high -48 dB 2:1 2 / 60 ms and 2 dB up;
 * split at 200 Hz and 2.5 kHz, a hard knee, 0 dB out; the amounts LOW 4.5:1, MID 1.7:1, HIGH 1.5:1, 60 % wet */
static void mb_magic_preset(brk_fxslot_t *sl, brk_mbc_t *m)
{
    static const float THR[3] = {1.0f, 14.0f / 48.0f, 0.0f}, RAT[3] = {9.0f / 14.0f, 5.0f / 14.0f, 3.0f / 14.0f},
                       GAIN[3] = {0.25f, 0.5f, 0.5f + 2.0f / 24.0f}, AMT[3] = {0.5f, 0.35f, 0.5f};
    uint32_t b;
    brk_mbc_defaults(m);                 /* (its attacks, releases, splits, knee and output: MB COMP's own) */
    for (b = 0; b < MB_BANDS; b++) {
        m->thr[b] = THR[b];
        m->ratio[b] = RAT[b];
        m->gain[b] = GAIN[b];
        sl->p[b] = AMT[b];
    }
    m->rsv[0] = 3u;
    sl->mix = 0.6f;
}
/* LOAF BREAKER: MAGIC EQ, FLEXOR's EQ (10 Nov 2026): LOW -5.8 dB at 182 Hz, MID -2.9 dB at 999 Hz (Q 1.59), HIGH
 * +1.9 dB at 8 kHz, 0 dB out, no MOD: on an EQ as it comes (its MID FREQ, HIGH F and LEVEL are that one's); marked in its extras' rsv[0] (1) */
static void eq_magic_preset(brk_fxslot_t *sl, brk_fxx_t *x)
{
    sl->p[0] = 0.26f;                    /* -5.8 dB */
    sl->p[1] = 0.38f;                    /* -2.9 dB */
    sl->p[2] = 0.58f;                    /* +1.9 dB */
    x->x[0] = 0.65712f;                  /* LOW F 182 Hz */
    x->x[1] = 0.64413f;                  /* MID Q 1.59 */
    x->rsv[0] = 1u;
}
/* one effect whole, a slot's: its settings, its extras, its COMP's detail: into a, or back from it */
typedef struct { brk_fxslot_t sl; brk_fxx_t x; brk_mbc_t m; } fx_all_t;
static void fx_copy(uint32_t k, fx_all_t *a, int back)
{
    if (back) {
        *fx_sl(k) = a->sl;
        *fxx_at(k) = a->x;
        *mbc_at(k) = a->m;
    } else {
        a->sl = *fx_sl(k);
        a->x = *fxx_at(k);
        a->m = *mbc_at(k);
    }
}
static void fx_new(uint32_t k, uint32_t t, int mem)   /* effect t in slot k: as it was last left (mem, if it ever was), else as it comes, off: an
                                          * EQ as MAGIC EQ (the kick's flat: MAGIC EQ cuts the lows), a COMP as MAGIC MBC, FLEXOR's */
{
    brk_fxslot_t *sl = fx_sl(k);
    brk_fxx_t *x = fxx_at(k);
    mbc_at(k)->rsv[0] = 0u;              /* (MAGIC MBC left: a plain COMP's detail from here) */
    brk_fx_slot_defaults(sl, (int)t);
    brk_fxx_defaults(x, (int)t);
    if (mem && fx_mem_get(sl, x))
        return;
    if (t == FXT_MBCOMP)
        mb_magic_preset(sl, mbc_at(k));
    else if (t == FXT_EQ && k < BRK_FX_SLOTS)
        eq_magic_preset(sl, x);
}
/* PRESETS: the effect of the slot in hand, on at once: OFF (an empty slot) DRIVE CRUNCH EQ COMP and, last, the one this slot was saved with when
 * the wheel no longer has it (MFX_HID). Two ends, as SPACE's: OFF all the way left, nothing past it (25 Dec 2026, FLEXOR: "si je remonte tout en
 * haut, je sois sur off et que ça revienne pas, que ce soit pas une roue infinie": it went round to that saved one). That one, on the wheel or off it, comes back to the bit, MORE, MOD and all (fx_was: a run-time copy
 * a slot, the kick's two the kick's; forgotten at a power-on, a restore, a RESET) */
static struct { fx_all_t a; uint8_t of; } fx_was[BRK_FX_ALL];   /* (of: 0 nothing kept, else whose: fx_of) */
static uint8_t fx_of(void) { return (uint8_t)(fx_foc() << 5 | (1u + (FX_KICK() ? set.kslot : 0u))); }   /* (the slot in hand: the chain's, or
                                          * this kick's) */
static void fx_type_turn(int32_t d)
{
    static const uint8_t W[BRK_NFXT] = {FXT_EMPTY, FXT_DRIVE, FXT_CRUNCH, FXT_EQ, FXT_MBCOMP, FXT_FILTER, FXT_PUNCH, FXT_FLANGER, FXT_RING,
                                        FXT_TREMOLO, FXT_REVERB, FXT_DELAY, FXT_TAPE, FXT_CLIP};
    uint32_t k = fx_foc(), hid = MFX_HID | MFX_OFF | (FX_KICK() ? 1u << FXT_REVERB | 1u << FXT_DELAY : 0u), i, j, t = fx_ty(k), own = t;
    uint8_t of = fx_of();
    brk_fxslot_t *sl = fx_sl(k);
    fx_all_t *w = &fx_was[k].a;
    char nm[16] = "KICK FX1";
    if (fx_was[k].of == of)
        own = w->sl.type < BRK_NFXT ? w->sl.type : (uint32_t)FXT_EMPTY;
    for (i = 0; i < BRK_NFXT - 1u && W[i] != t; i++)
        ;
    nm[7] = (char)('1' + k % BRK_FX_SLOTS);
    j = i;
    do {
        if (j == (d > 0 ? BRK_NFXT - 1u : 0u)) {   /* (an end: said, nothing moves) */
            app_say(nm + (FX_KICK() ? 0 : 5), t ? fx_name(k) : "OFF");
            return;
        }
        j += d > 0 ? 1u : ~0u;
    } while (hid >> W[j] & 1u && W[j] != own);
    if (own == t) {
        fx_copy(k, w, 0);
        fx_was[k].of = of;
    }
    if (!mb_preset(k) && !eq_magic_is(k))
        fx_mem_put(sl, fxx_at(k));       /* (as it was left, for any slot: FLEXOR's two presets not) */
    ui.fx_page = 0u;
    if (W[j] == own)
        fx_copy(k, w, 1);
    else
        fx_new(k, W[j], 1);
    sl->on = W[j] != FXT_EMPTY;
    app_say(nm + (FX_KICK() ? 0 : 5), sl->on ? fx_name(k) : "OFF");
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    fx_wake(k);
}

/* SEL + REC: the effect in hand as it came, forgotten as it was; again within 4 s: as it was */
static struct { fx_all_t a; uint32_t t; uint8_t of; } fx_undo;
static void fx_reset(void)
{
    uint32_t k = fx_foc(), t = fx_ty(k);
    uint8_t on = fx_sl(k)->on;
    if (!t) {
        foot_say(FX_NONE);
        return;
    }
    if (fx_undo.t && plat_ms() - fx_undo.t < 4000u && fx_undo.of == fx_of() && fx_undo.a.sl.type == t) {
        fx_copy(k, &fx_undo.a, 1);
        fx_undo.t = 0u;
        app_say(fx_name(k), "BACK");
    } else {
        fx_copy(k, &fx_undo.a, 0);
        fx_undo.of = fx_of();            /* (a pattern can bring another kick in those 4 s) */
        fx_undo.t = plat_ms() | 1u;
        fx_new(k, t, 0);
        fx_sl(k)->on = on;
        if (FX_KICK())
            pats.kfm_ok &= (uint16_t)~(1u << t);
        else
            pats.mem.fx_ok &= (uint16_t)~(1u << t);
        app_say(fx_name(k), PL_UNDO);
    }
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    changed();
}
static void fx_switch(int on)            /* the effect in hand on, off (SEL + FX; the Studio's) */
{
    uint32_t k = fx_foc();
    if (!fx_ty(k) || on == fx_on(k))
        return;
    fx_sl(k)->on = on != 0;
    app_say(fx_name(k), on ? "ON" : "OFF");
    fx_wake(k);
}

/* the effect in hand one place along the chain (FX held + ALGORITHM until 24 Dec 2026: LAY_FX_ORDER; nobody calls it, a saved order plays) */
static void fx_move(int32_t d)
{
    uint32_t base = FX_KICK() ? BRK_FX_SLOTS : 0u, ns = FX_KICK() ? BRK_KFX_SLOTS : BRK_FX_SLOTS, a = fx_foc(), b = a + (d > 0 ? 1u : ~0u);
    fx_all_t p, q;
    char n[8];
    if (b - base >= ns)
        return;                          /* (the ends stay the ends) */
    fx_copy(a, &p, 0);
    fx_copy(b, &q, 0);
    fx_copy(a, &q, 1);
    fx_copy(b, &p, 1);
    ui.fx_focus = (uint8_t)b;
    int_text((int32_t)(b - base) + 1, n);
    app_say("MOVED TO", n);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    changed();
}
static int delay_slot(void)              /* the chain's DELAY in use (the first one on), -1 none */
{
    uint32_t k;
    for (k = 0; k < BRK_FX_SLOTS; k++)
        if (set.fx.slot[k].type == FXT_DELAY && set.fx.slot[k].on)
            return (int)k;
    return -1;
}

/* an MB COMP band as it acts now (its amount of the detail's threshold and ratio): the threshold (dB), the slope
 * (1 - 1/ratio), the ratio, the knee (dB) */
typedef struct { float thr, slope, ratio, knee; } mb_eff_t;
static mb_eff_t mb_eff(uint32_t slot, uint32_t b)
{
    const brk_fxslot_t *sl = fx_sl(slot);
    const brk_mbc_t *m = mbc_at(slot);
    float amt = brk_clampf(sl->p[b % MB_BANDS], 0.0f, 1.0f);
    mb_eff_t e;
    e.thr = brk_mb_thr_db(m->thr[b]) * amt;
    e.ratio = 1.0f + (brk_mb_ratio(m->ratio[b]) - 1.0f) * amt;
    e.slope = 1.0f - 1.0f / e.ratio;
    e.knee = brk_mb_knee_db(m->knee);
    return e;
}

/* a row of chips along the top of a strip (the one chosen lit), and a word at the right */
static void fx_chips(const char *const *nm, uint32_t n, uint32_t sel, int32_t w, const char *st, uint16_t stc)
{
    uint32_t b;
    for (b = 0; b < n; b++) {
        int32_t cx = 2 + (int32_t)b * (w + 2), on = b == sel;
        cv_rect(cx, 0, w, 11, on ? C_HI : C_BLOCK);
        cv_text(cx + (w - text_w(&FONT_T, nm[b])) / 2, 0, &FONT_T, nm[b], on ? C_BLACK : C_GRAY);
    }
    if (st)
        cv_text(237 - text_w(&FONT_T, st), 0, &FONT_T, st, stc);
}

static const char *const SLOT_NUM[4] = {"1", "2", "3", "4"};   /* (the FX page's chain, the tabs: main.c) */

static void cv_frame(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    cv_rect(x, y, w, 1, c);
    cv_rect(x, y + h - 1, w, 1, c);
    cv_rect(x, y, 1, h, c);
    cv_rect(x + w - 1, y, 1, h, c);
}

/* the FX page with an MB COMP focused (PRD A-49a; the simpler view since 9 Dec 2026, FLEXOR: "ok pour la vue plus simple
 * du mb comp", for room: the spectrum's curve and each band's in / out curve gone). Above: its parts as tabs, then the
 * three bands across 20 Hz .. 20 kHz at their splits, each as high as it comes out (a dip as it is pressed), the splits'
 * frequencies. Below: each band's level in, its reduction (a peak held a second), its ratio, threshold and gain */
#define MB_X(f) ((int32_t)(brk_log2f((f) * 0.05f) * (239.0f / 9.9658f) + 0.5f))   /* 20 Hz .. 20 kHz on 0..239 */
static void draw_mbcomp(uint32_t now)
{
    uint32_t k = fx_foc(), b, solo;
    const brk_fxslot_t *sl = fx_sl(k);
    const brk_mbc_t *m = mbc_at(k);
    float gr[MB_BANDS], lvl[MB_BANDS], grdb[MB_BANDS], flo, fhi;
    mb_eff_t e[MB_BANDS];
    int32_t x, xs[4], focus = ui.fx_page >= MBP_LOW && ui.fx_page <= MBP_HIGH ? ui.fx_page - MBP_LOW : -1;
    char t[16];
    solo = m->solo <= MB_BANDS ? m->solo : 0u;
    brk_fx_mb_meter(k, gr, lvl);
    flo = brk_mb_xlo_hz(m->xlo);
    fhi = brk_mb_xhi_hz(m->xhi);
    xs[0] = 0;
    xs[1] = MB_X(flo);
    xs[2] = MB_X(fhi);
    xs[3] = 240;
    for (b = 0; b < MB_BANDS; b++) {
        e[b] = mb_eff(k, b);
        grdb[b] = gr[b] < 0.9995f ? -6.0206f * brk_log2f(gr[b] > 0.001f ? gr[b] : 0.001f) : 0.0f;
        if (grdb[b] >= ui.mb_hold[b] || now - ui.mb_hold_t[b] > 1000u) {   /* the peak, held a second */
            ui.mb_hold[b] = grdb[b];
            ui.mb_hold_t[b] = now;
        }
    }

    /* ---- above: the parts, the bands across the spectrum */
    cv_begin(240, 52, C_BLACK);
    fx_chips(MBP_TAB, NMBP, ui.fx_page, 30, !sl->on ? "BYPASS" : solo ? "SOLO" : "ON",
             !sl->on ? C_DIM : solo ? MB_COL[solo - 1u] : C_HI);
    for (b = 0; b < MB_BANDS; b++) {     /* 1 px a dB under 0 dB (row 17), to row 39 */
        int32_t y = 17 + (int32_t)(brk_clampf(grdb[b], 0.0f, 22.0f) + 0.5f);
        int dim = !sl->on || (solo && solo != b + 1u);
        cv_rect(xs[b], y, xs[b + 1] - xs[b], 40 - y, dim ? C_BLOCK : (int32_t)b == focus || focus < 0 ? MB_DIM[b] : MB_TINT_HI[b]);
        cv_rect(xs[b], y, xs[b + 1] - xs[b], 1, dim ? C_GRAY : MB_COL[b]);
    }
    for (x = 0; x < 240; x += 4)         /* 0 dB */
        cv_rect(x, 17, 2, 1, C_DIM);
    for (b = 1; b < 3u; b++) {           /* the splits, their frequencies under them (lit on X-OVER) */
        int32_t w;
        uint16_t c = ui.fx_page == MBP_XOVER ? C_WHITE : C_GRAY;
        cv_rect(xs[b], 13, 1, 27, c);
        hz_text(b == 2u ? fhi : flo, t);
        w = text_w(&FONT_T, t);
        x = xs[b] - w / 2;
        x = x < 1 ? 1 : x + w > 239 ? 239 - w : x;
        cv_text(x, 40, &FONT_T, t, c);
    }
    cv_blit(0, 88);

    /* ---- below: each band */
    cv_begin(240, 52, C_BLACK);
    for (b = 0; b < MB_BANDS; b++) {
        int32_t x0 = (int32_t)b * 80, by = 14;
        int dim = !sl->on || (solo && solo != b + 1u);
        uint16_t col = dim ? C_GRAY : MB_COL[b];
        float in_db = lvl[b] > 0.0039f ? 6.0206f * brk_log2f(lvl[b]) : -48.0f;   /* (-48 dB and under: the floor) */
        if ((int32_t)b == focus)
            cv_frame(x0 + 1, 0, 78, 52, C_WHITE);
        cv_text(x0 + 4, 1, &FONT_T, MB_BAND_NAME[b], col);
        if (grdb[b] >= 0.1f) {           /* its reduction now */
            signed_tenths(-grdb[b], "DB", t);
            cv_text(x0 + 76 - text_w(&FONT_T, t), 1, &FONT_T, t, C_WHITE);
        }
        {                                /* its level in (up from the floor), the threshold marked */
            int32_t h = (int32_t)((in_db + 48.0f) * (34.0f / 48.0f) + 0.5f), ty;
            cv_rect(x0 + 5, by, 12, 34, C_BLOCK);
            if (h > 0)
                cv_rect(x0 + 5, by + 34 - h, 12, h, dim ? C_DIM : MB_DIM[b]);
            ty = by + 33 - (int32_t)((e[b].thr + 48.0f) * (33.0f / 48.0f) + 0.5f);
            if (e[b].ratio > 1.001f)
                cv_rect(x0 + 3, ty, 16, 1, C_WHITE);
        }
        {                                /* its reduction (down from the top, 0 .. 24 dB), the peak held */
            int32_t h = (int32_t)(brk_clampf(grdb[b], 0.0f, 24.0f) * (34.0f / 24.0f) + 0.5f);
            int32_t hh = (int32_t)(brk_clampf(ui.mb_hold[b], 0.0f, 24.0f) * (34.0f / 24.0f) + 0.5f);
            cv_rect(x0 + 20, by, 12, 34, C_BLOCK);
            if (h > 0)
                cv_rect(x0 + 20, by, 12, h, C_HI);
            if (hh > 1)
                cv_rect(x0 + 20, by + hh - 1, 12, 1, C_WHITE);
        }
        ratio_text(e[b].ratio, t);       /* its ratio, threshold and gain as they act */
        cv_text(x0 + 38, by - 1, &FONT_T, t, e[b].ratio > 1.001f ? col : C_DIM);
        if (e[b].ratio > 1.001f) {
            int_text((int32_t)(e[b].thr - 0.5f), t);
            cv_text(x0 + 38, by + 11, &FONT_T, t, C_GRAY);
        }
        {
            float gdb = brk_mb_db24(m->gain[b]);
            if (gdb > 0.05f || gdb < -0.05f) {
                signed_tenths(gdb, "", t);
                cv_text(x0 + 38, by + 23, &FONT_T, t, C_GRAY);
            }
        }
    }
    cv_blit(0, 140);
}

#define FX_NOPIC (MFX_OFF | MFX_HID)     /* (an effect off the wheel, a save's: no curve of its own, the mix as it leaves, scrolling) */
/* the focused effect's picture (PRD A-49b), column x of 240: what comes out (-1..1, up), *in what went in (a test tone,
 * dim; below -1.5: none), *base where the fill starts. p: its settings as modulated now, xx its extras. The shapers
 * (DRIVE CLIP TAPE CRUNCH PUNCH) and RING / TREMOLO show a tone through them; FILTER FLANGER their response, 20 Hz ..
 * 20 kHz, +12 .. -36 dB (EQ +-12 dB about the middle); REVERB its decay over 3 s; DELAY its echoes (left up, right
 * down, each its feedback quieter) */
static float x_plot(uint32_t t, int32_t x, const float *p, const float *xx, uint32_t now, float *in, float *base)
{
    float u = (float)x * (1.0f / 240.0f), w = brk_sin_turns(2.0f * u), f = 20.0f * brk_exp2f(u * 9.9658f), g, r, db;
    (void)g, (void)r;                    /* (as MFX_HID leaves them) */
    *in = 0.7f * w;
    *base = 0.0f;
    switch (t) {
#if !(FX_NOPIC >> 1 & 1)   /* FILTER */
    case FXT_FILTER: {                   /* the SVF's |H|^2 (analog): LP 1, BP (k w)^2, HP w^4 over the denominator */
        float wf = f / (30.0f * brk_exp2f(p[0] * 9.06f)), k = 2.0f - 1.9f * p[1], w2 = wf * wf;
        uint32_t mode = p[2] < 0.33f ? 0u : p[2] < 0.67f ? 1u : 2u;
        r = (mode == 0u ? 1.0f : mode == 1u ? k * k * w2 : w2 * w2) / ((1.0f - w2) * (1.0f - w2) + k * k * w2);
        if (xx[1] >= 0.5f)
            r *= r;
        db = 3.0103f * brk_log2f(r + 1e-9f);
        break;
    }
#endif
#if !(MFX_OFF >> 10 & 1)   /* EQ */
    case FXT_EQ: {                       /* (drawn as smooth bands: shelves and a bell in dB) */
        float fl = 40.0f * brk_exp2f(xx[0] * 3.3219f), fh = 2000.0f * brk_exp2f(xx[2] * 3.0f);
        float fm = 200.0f * brk_exp2f(p[3] * 4.64f), q = 0.3f * brk_exp2f(xx[1] * 3.737f), b = f / fm - fm / f;
        db = (p[0] - 0.5f) * 24.0f / (1.0f + f * f / (fl * fl)) + (p[2] - 0.5f) * 24.0f / (1.0f + fh * fh / (f * f)) +
             (p[1] - 0.5f) * 24.0f / (1.0f + q * q * b * b) + (xx[3] - 0.5f) * 24.0f;
        *in = -2.0f;
        return db * (1.0f / 12.0f);      /* (+-12 dB about the middle) */
    }
#endif
#if !(FX_NOPIC >> 5 & 1)   /* FLANGER */
    case FXT_FLANGER: {                  /* 0.5 (1 + its comb) at the delay now (the sweep: its rate, on the clock) */
        float d = 9.0f + 111.0f * xx[0] + (0.2f + 4.8f * p[1]) * 44.1f * (0.5f + 0.5f *
                  brk_sin_turns((float)now * 0.001f * 0.02f * brk_exp2f(p[0] * 9.0f)));
        float ph = f * d / (float)BRK_SR, c = brk_sin_turns(ph + 0.25f), sn = brk_sin_turns(ph);
        float fb = (2.0f * p[2] - 1.0f) * 0.9f, dd = 1.0f - 2.0f * fb * c + fb * fb;
        float re = 1.0f + 0.5f * ((1.0f + (c - fb) / dd) - 2.0f) * p[3], im = -0.5f * sn / dd * p[3];
        db = 3.0103f * brk_log2f(re * re + im * im + 1e-9f);
        break;
    }
#endif
#if !(FX_NOPIC >> 8 & 1)   /* REVERB */
    case FXT_REVERB: {                   /* silence for the pre-delay, then the tank's loop (~0.52 s) by its decay:
                                          * 0 .. -60 dB, top to bottom */
        float tt = u * 3.0f - p[2] * 0.06f;
        *in = -2.0f;
        *base = -1.0f;
        return tt < 0.0f ? -1.0f : 1.0f + 6.0206f * brk_log2f(0.25f + 0.72f * p[0]) * tt * 1.923f * (1.0f / 30.0f);
    }
#endif
#if !(FX_NOPIC >> 9 & 1)   /* DELAY */
    case FXT_DELAY: {                    /* eight echoes, each its feedback quieter: left, right, left ... */
        int32_t n = x / 26;
        *in = -2.0f;
        if (x % 26 > 3 || n < 1)
            return 0.0f;
        r = 0.95f * brk_exp2f(brk_log2f(p[1] * 0.95f + 0.001f) * (float)(n - 1));
        return n & 1 ? r : -r * xx[0];
    }
#endif
#if !(FX_NOPIC >> 6 & 1)   /* RING */
    case FXT_RING:                       /* the tone times the carrier (its wave; AM lifted) */
        g = brk_mod_wave(brk_idx(xx[0], 3u) == 1u ? MOD_TRI : brk_idx(xx[0], 3u) ? MOD_SQUARE : MOD_SINE,
                         u * (2.0f + 30.0f * p[0]));
        return *in * (xx[1] >= 0.5f ? 0.5f + 0.5f * g : g);
#endif
#if !(FX_NOPIC >> 7 & 1)   /* TREMOLO */
    case FXT_TREMOLO: {                  /* a tone under two of its cycles */
        static const uint8_t SH[4] = {MOD_SINE, MOD_TRI, MOD_SQUARE, MOD_SAW};
        *in = 0.9f * brk_sin_turns(24.0f * u);
        return *in * (1.0f - p[1] * (0.5f + 0.5f * brk_mod_wave(SH[brk_idx(xx[0], 4u)], 2.0f * u)));
    }
#endif
#if !(MFX_OFF >> 3 & 1)   /* DRIVE */
    case FXT_DRIVE:
        return brk_drive_curve(brk_idx(xx[0], 4u), *in * (1.0f + 29.0f * p[0] * p[0]), 0.6f * xx[1]) *
               (0.25f + 0.75f * p[2]) * (1.0f + 0.3f * p[0]);
#endif
#if !(FX_NOPIC >> 13 & 1)   /* CLIP */
    case FXT_CLIP:
        g = brk_exp2f(-p[2] * 1.993f);   /* the ceiling */
        return (brk_clip_curve(*in * brk_exp2f(p[0] * 3.986f) / g + 0.5f * xx[0], p[1]) -
                brk_clip_curve(0.5f * xx[0], p[1])) * g * brk_exp2f((xx[1] - 1.0f) * 1.993f);
#endif
#if !(FX_NOPIC >> 11 & 1)   /* TAPE */
    case FXT_TAPE:
        g = 0.3f * brk_exp2f(p[0] * 3.986f);
        return (brk_soft(*in * g + 0.12f) - brk_soft(0.12f)) * 0.9f / (brk_soft(g * 0.9f + 0.12f) - brk_soft(0.12f));
#endif
#if !(MFX_OFF >> 2 & 1)   /* CRUNCH */
    case FXT_CRUNCH: {                   /* held at its rate (the steps drawn 8x wider), fewer bits */
        float lv = brk_exp2f(15.0f - 14.0f * p[0]), st = 8.0f * brk_exp2f(p[1] * 5.46f) / 240.0f;
        *in = 0.7f * brk_sin_turns(2.0f * (float)(int32_t)(u / st) * st);
        return (float)(int32_t)(brk_soft(*in * (1.0f + 8.0f * p[2])) * lv) / lv;
    }
#endif
#if !(FX_NOPIC >> 4 & 1)   /* PUNCH */
    case FXT_PUNCH: {                    /* two hits: the peaks over its threshold held down */
        float e = 1.0f - (float)(x % 120) * (1.0f / 120.0f), th = brk_exp2f(-p[0] * 5.0f);
        e = e * e * e * 0.95f;
        *in = e * brk_sin_turns(6.0f * u);
        g = BRK_PUNCH_RATIO[brk_idx(xx[0], BRK_PUNCH_RATIOS)];
        return *in * (e > th ? (th + (e - th) / g) / e : 1.0f) / (th + (1.0f - th) / g) * 0.7f;
    }
#endif
    default:
        return 0.0f;
    }
#if !(FX_NOPIC >> 1 & FX_NOPIC >> 5 & 1)
    *in = -2.0f;                         /* (the responses: dB from the floor) */
    *base = -1.0f;
    return (db + 12.0f) * (1.0f / 24.0f);
#endif
}

/* a slot focused (not an MB COMP): above, its parts and its picture; below, the chain (the slot lit), its modulator's
 * cycle (where it is now, what it moves) and its level in and out */
static void draw_xview(uint32_t now)
{
    uint32_t k = fx_foc(), t = fx_sl(k)->type, i, shape;
    const brk_fxslot_t *sl = fx_sl(k);
    const float *xx = fxx_of(k)->x;
    brk_fx_meter_t m;
    float p[4], depth = (xx[FXX_DEPTH] - 0.5f) * 2.0f;
    int32_t x, py = 0, y, yb;
    uint16_t col = sl->on ? MB_COL[1] : C_GRAY;
    char nm[16];
    brk_fx_meter(k, &m);
    for (i = 0; i < 4u; i++)             /* the settings as the modulator leaves them (as set while it is off) */
        p[i] = sl->on ? m.p[i] : i < 3u ? sl->p[i] : sl->mix;
    cv_begin(240, 52, C_BLACK);
    fx_chips(XP_NAME, NXP, ui.fx_page, 40, sl->on ? "ON" : "BYPASS", sl->on ? C_HI : C_DIM);
    {
    int32_t mid = 32, amp = 19;          /* (KICK FX 0.9.2-0.9.28 lower, its section's parts under it; 0.9.29: FX1, FX2
                                          * sections of their own, the slot's parts in the row above, as the chain's) */
    for (x = 0; x < 240; x += 4)         /* the middle (the tones), 0 dB (the responses) */
        cv_rect(x, mid, 2, 1, C_LINE);
    if (t == FXT_EMPTY)
        cv_text(6, mid - 6, &FONT_T, "OFF: PRESETS PUTS AN EFFECT HERE", C_GRAY);
    for (x = 0; t != FXT_EMPTY && x < 240; x++) {
        float in, base, v = x_plot(t, x, p, xx, now, &in, &base);
        y = mid - (int32_t)(brk_clampf(v, -1.0f, 1.0f) * (float)amp);
        yb = mid - (int32_t)(base * (float)amp);
        cv_rect(x, y < yb ? y : yb, 1, y < yb ? yb - y : y - yb, sl->on ? MB_DIM[1] : C_BLOCK);
        if (in > -1.5f)
            cv_rect(x, mid - (int32_t)(brk_clampf(in, -1.0f, 1.0f) * (float)amp), 1, 1, C_GRAY);
        if (x)
            cv_line(x - 1, py, x, y, col);
        py = y;
    }
    }
    cv_blit(0, 88);
    cv_begin(240, 52, C_BLACK);
    for (i = 0; !FX_KICK() && i < 4u; i++) {   /* the chain: each slot's effect, this one lit (KICK FX: its two in the
                                          * parts' row above, 0.9.2) */
        uint32_t j = FX_KICK() ? BRK_FX_SLOTS + i : i;
        const brk_fxslot_t *o;
        if (j >= BRK_FX_ALL)
            break;
        o = fx_sl(j);
        nm[0] = 0;
        text_cat(nm, SLOT_NUM[i]);
        text_cat(nm, " ");
        text_cat(nm, o->type ? fx_name(j) : "-");
        cv_rect(2 + (int32_t)i * 60, 0, 56, 12, j == k ? C_HI : C_BLOCK);
        text_in(2 + (int32_t)i * 60, 0, 56, 12, nm, j == k ? C_BLACK : o->on ? C_GRAY : C_DIM, 0, 1);
    }
#if !MFX_NOMOD
    cv_rect(0, 14, 176, 38, C_BLOCK);    /* the modulator: its cycle, where it is, what it moves */
    shape = brk_idx(xx[FXX_SHAPE], BRK_MOD_SHAPES);
    if (t == FXT_EMPTY || (depth > -0.01f && depth < 0.01f))
        cv_text(6, 26, &FONT_T, FX_KICK() ? "MOD OFF  (FX AGAIN: MOD)" : "MOD OFF  (ALGORITHM: MOD)", C_DIM);
    else {
        for (x = 0; shape < MOD_SH && x < 176; x++) {
            y = 33 - (int32_t)(brk_mod_wave(shape, (float)x * (1.0f / 176.0f)) * 14.0f);
            if (x)
                cv_line(x - 1, py, x, y, MB_DIM[1]);
            py = y;
        }
        x = shape < MOD_SH ? (int32_t)(m.ph * 176.0f) : 88;
        y = 33 - (int32_t)((shape == MOD_ENV ? 2.0f * m.mod - 1.0f : m.mod) * 14.0f);
        cv_rect(x, 14, 1, 38, C_GRAY);
        cv_rect(x - 2, y - 2, 5, 5, C_WHITE);
        nm[0] = 0;
        text_cat(nm, "> ");
        text_cat(nm, base_param_name(k, (int)brk_idx(xx[FXX_TARGET], 4u)));
        cv_text(4, 14, &FONT_T, nm, MB_COL[1]);
    }
#else
    (void)shape, (void)depth;
#endif
    for (i = 0; i < 2u; i++) {           /* its level in and out (-48 .. 0 dB) */
        float lv = i ? m.out : m.in;
        int32_t h = lv > 0.0039f ? (int32_t)((6.0206f * brk_log2f(lv) + 48.0f) * (26.0f / 48.0f)) : 0;
        h = h > 26 ? 26 : h;             /* (over 0 dB: full) */
        cv_rect(186 + (int32_t)i * 28, 14, 12, 26, C_BLOCK);
        cv_rect(186 + (int32_t)i * 28, 40 - h, 12, h, i ? col : C_GRAY);
        cv_text(184 + (int32_t)i * 26, 40, &FONT_T, i ? "OUT" : "IN", C_GRAY);
    }
    cv_blit(0, 140);
}

static int32_t meter_px(float lv, int32_t h)   /* a level's height on an h-pixel meter: -48..0 dBFS */
{
    float db = lv > 0.0039f ? 6.0206f * brk_log2f(lv) : -48.0f;
    return (int32_t)(brk_clampf((db + 48.0f) * (1.0f / 48.0f), 0.0f, 1.0f) * (float)h + 0.5f);
}
/* FX's first four tabs: the chain's four slots under the names of what is in them, a door of four (SPEC 2.5) */
static const char *fxd_name(uint32_t p, uint32_t k)
{
    const char *n = fx_param_name(p, (int)k);
    return n[0] ? n : 0;
}
static void fxd_value(uint32_t p, uint32_t k, char *t) { fx_value(p, (int)k, t); }
static float fxd_norm(uint32_t p, uint32_t k)
{
    const brk_fxslot_t *sl = fx_sl(p);
    uint32_t t = fx_ty(p);
    foot_bip = t == FXT_EQ && k < 3u;
    if (t == FXT_DRIVE ? k == 1u : t == FXT_FILTER ? k == 2u : (t == FXT_TREMOLO || t == FXT_DELAY) && !k)
        return -1.0f;                    /* (a list) */
    return k == 3u ? sl->mix : sl->p[t == FXT_DRIVE && k ? 1u : k];
}
static const char *fxd_wait(uint32_t p, uint32_t k)   /* (why this slot isn't heard: its picture's line too) */
{
    const char *w = fx_why();
    (void)k;
    return nh(w ? w : fx_lit(p) ? 0 : !fx_on(p) ? FX_OFF : set2.kil_link & KIL_LON ? FX_KILON : FX_KILOFF);
}
static void fxd_turn(uint32_t p, uint32_t k, int32_t d) { fx_knob_turn(p, (int)k, d); }
static int fxd_presets(int32_t d)
{
    fx_type_turn(d);
    return 1;
}
static int fxd_algo(int32_t d)           /* (nothing: MAIN, MORE, MOD were here, and a hand used to that would change the break) */
{
    uint32_t t = fx_ty(pg_part());
    if (fx_npages(t) > 1u)
        fx_part_turn(d);
    else
        foot_say(t ? GL_KNOBS : FX_NONE);
    return 1;
}
static int fxd_clear(void)
{
    fx_reset();
    return 1;
}
static int fxd_onoff(void)
{
    uint32_t k = pg_part();
    if (fx_mute)
        return 0;                        /* (everything silent: they all come back first) */
    if (fx_ty(k))
        fx_switch(!fx_on(k));
    else
        foot_say(FX_NONE);
    return 1;
}
static void fxd_load(void) { memset(fx_was, 0, sizeof fx_was); fx_undo.t = 0u; }
/* its picture, live: DRIVE's and CRUNCH's wave in and out, EQ's curve over what the mix has of lows, mids and highs now, COMP's three bands
 * dipping; an effect the wheel no longer has, the mix as it leaves, scrolling (cdj.c); its level in and out; under them why it isn't heard, or which of FLEXOR's two it is */
static void cdj_picture(const brk_status_t *st, uint32_t w, int32_t top, int32_t ht);
static void fxd_draw(const brk_status_t *st, uint32_t now)
{
    uint32_t k = pg_part(), t = fx_ty(k), i;
    const brk_fxslot_t *sl = fx_sl(k);
    const float *xx = fxx_of(k)->x;
    const char *w = fxd_wait(k, 0u);
    int lit = fx_lit(k), on = lit && !w;
    brk_fx_meter_t m;
    float p[4], gr[MB_BANDS], lv[MB_BANDS];
    int32_t x, y, yb, py = 0, top;
    uint16_t col = on ? MB_COL[1] : C_GRAY;
    if (!MFX_NOMORE && t == FXT_MBCOMP) {
        draw_mbcomp(now);
        return;
    }
    if (!(MFX_NOMORE && MFX_NOMOD) && ui.fx_page) {
        draw_xview(now);
        return;
    }
    brk_fx_meter(k, &m);
    brk_fx_mb_meter(k, gr, lv);
    for (i = 0; i < 4u; i++)
        p[i] = lit ? m.p[i] : i < 3u ? sl->p[i] : sl->mix;
    w = !t ? FX_NONE : w ? w : fx_name(k) == fxt_nm(t) ? "" : fx_name(k);
    for (top = 0; top < 104; top += 52) {
        cv_begin(240, 52, C_BLACK);
        if (FX_NOPIC >> t & 1u)
            cdj_picture(st, scope_w, top, 88);
        cv_oy = -top;
        if (t == FXT_MBCOMP)             /* each band's level as it comes in, what is taken off its top */
            for (i = 0; i < MB_BANDS; i++) {
                int32_t h = meter_px(lv[i], 70), r = (int32_t)(gr[i] < 0.9995f ? -17.56f * brk_log2f(gr[i] > 0.001f ? gr[i] : 0.001f) : 0.0f);
                x = 4 + (int32_t)i * 73;
                cv_rect(x, 16, 68, 70, C_BLOCK);
                cv_rect(x, 86 - h, 68, h, on ? MB_DIM[i] : C_DIM);
                cv_rect(x, 86 - h, 68, r < h ? r : h, MB_COL[i]);
                cv_text(x + 2, 0, &FONT_XS, MB_BAND_NAME[i], C_GRAY);
            }
        else if (t != FXT_EMPTY && !(FX_NOPIC >> t & 1u)) {
            if (t == FXT_EQ)             /* (the scope's lows, mids, highs: under 200 Hz, over 2.5 kHz) */
                for (i = 0; i < 3u; i++) {
                    static const uint8_t X[4] = {0, 74, 155, 222};
                    uint32_t j, h = 0u;
                    for (j = 1u; j < 16u; j++)
                        h = scope[(scope_w - j) % SCOPE_N][i] > h ? scope[(scope_w - j) % SCOPE_N][i] : h;
                    h = h * 84u / 255u;
                    cv_rect(X[i], 86 - (int32_t)h, X[i + 1u] - X[i] - 2, (int32_t)h, C_DIM);
                }
            for (x = 0; x < 222; x++) {
                float in, base, v = x_plot(t, x, p, xx, now, &in, &base);
                y = 44 - (int32_t)(brk_clampf(v, -1.0f, 1.0f) * 41.0f);
                yb = 44 - (int32_t)(base * 41.0f);
                cv_rect(x, y < yb ? y : yb, 1, y < yb ? yb - y : y - yb, on ? MB_DIM[1] : C_BLOCK);
                if (in > -1.5f)
                    cv_rect(x, 44 - (int32_t)(brk_clampf(in, -1.0f, 1.0f) * 41.0f), 1, 1, C_GRAY);
                if (x)
                    cv_line(x - 1, py, x, y, col);
                py = y;
            }
        }
        for (i = 0; t != FXT_EMPTY && i < 2u; i++) {   /* in, out: -48 .. 0 dB */
            int32_t h = meter_px(i ? m.out : m.in, 84);
            cv_rect(226 + (int32_t)i * 7, 2, 5, 84, C_BLOCK);
            cv_rect(226 + (int32_t)i * 7, 86 - h, 5, h, i ? col : C_GRAY);
        }
        cv_text(4, t ? 90 : 44, &FONT_XS, w, on ? C_GRAY : C_HI);
        cv_oy = 0;
        cv_blit(0, 88u + (uint32_t)top);
    }
}
static const page_t FX_DOOR = {.name = fxd_name, .value = fxd_value, .norm = fxd_norm, .wait = fxd_wait, .turn = fxd_turn, .presets = fxd_presets,
    .algo = fxd_algo, .clear = fxd_clear, .onoff = fxd_onoff, .load = fxd_load, .draw = fxd_draw};

#ifdef PLAT_HOST
/* a scenario's (host.c CMD[]): `fxold K TYPE`: slot K (1..4; 5, 6 the kick's) as an older save may have it: that effect on, every knob of its
 * MAIN, its MORE and its MOD turned; `fxold NOVICE 1`: a save of BEGINNER's; `fxsum keep`, `fxsum same WHAT`: not a bit of the chain has
 * moved since; `spaceold V`: SPACE's four bytes as they are saved, one after another (0,0,0,0: an older save's); `overload`: a render over
 * its time, as the audio interrupt says it (two within 0.19 s: the guard, PRD E-7, takes one thing off) */
static int host_fails;                   /* (host.c's) */
static int fx_cmd(const char *cmd, const char *a, const char *b)
{
    static brk_fxslot_t s[BRK_FX_ALL];
    static brk_fxx_t x[BRK_FX_ALL];
    static brk_mbc_t m[BRK_FX_ALL];
    uint32_t i, k = (uint32_t)atoi(a) - 1u, t;
    int bad = 0;
    if (!strcmp(cmd, "spaceold")) {
        unsigned v[4] = {0, 0, 0, 0};
        (void)sscanf(a, "%u,%u,%u,%u", &v[0], &v[1], &v[2], &v[3]);
        for (i = 0; i < 4u; i++)
            set2.space[i] = (uint8_t)v[i];
        changed_fx();
        return 1;
    }
    if (!strcmp(cmd, "overload")) {      /* (one a call: the scenario's waits put blocks between) */
        brk_fx_overload();
        return 1;
    }
    if (!strcmp(cmd, "fxsum")) {
        for (i = 0; i < BRK_FX_ALL; i++) {
            if (a[0] == 's')
                bad |= memcmp(&s[i], fx_sl(i), sizeof s[i]) || memcmp(&x[i], fxx_at(i), sizeof x[i]) || memcmp(&m[i], mbc_at(i), sizeof m[i]) ? 1 << i : 0;
            s[i] = *fx_sl(i);
            x[i] = *fxx_at(i);
            m[i] = *mbc_at(i);
        }
        host_fails += bad != 0;
        printf("%s fxsum %s %s (%d)\n", bad ? "FAIL" : "  ok", a, b, bad);
        return 1;
    }
    if (strcmp(cmd, "fxold"))
        return 0;
    if (a[0] == 'N') {
        set.novice = (uint8_t)atoi(b);
        changed_fx();
        return 1;
    }
    if (b[0] >= '0' && b[0] <= '9' && k < BRK_FX_ALL) {   /* (`fxold 1 73`: another version's effect, by its number) */
        fx_sl(k)->type = (uint8_t)atoi(b);
        fx_sl(k)->on = 1u;
        changed_fx();
        return 1;
    }
    for (t = 0; t < BRK_NFXT && strcmp(b, t == FXT_RING ? "RING" : BRK_FXT_NAME[t]); t++)
        ;
    if (t == BRK_NFXT || k >= BRK_FX_ALL) {
        printf("FAIL fxold %s %s\n", a, b);
        host_fails++;
        return 1;
    }
    brk_fx_slot_defaults(fx_sl(k), (int)t);
    brk_fxx_defaults(fxx_at(k), (int)t);
    brk_mbc_defaults(mbc_at(k));
    fx_sl(k)->on = 1u;
    for (i = 0; i < 3u; i++)
        fx_sl(k)->p[i] = 0.31f + 0.17f * (float)i;
    fx_sl(k)->mix = 0.83f;
    for (i = 0; i < 8u; i++)
        fxx_at(k)->x[i] = 0.23f + 0.071f * (float)i;
    mbc_at(k)->thr[1] = 0.27f;
    mbc_at(k)->gain[2] = 0.61f;
    changed_fx();
    return 1;
}
static int fx_probe(const char *name, int *v)   /* sp0..3 SPACE's four, sproom its room (8 YOURS), fxlit the slots heard now, a bit each */
{
    uint32_t i;
    if (!strcmp(name, "sproom"))
        return *v = (int)spc_room(), 1;
    if (!strncmp(name, "sp", 2) && name[2] >= '0' && name[2] < '4' && !name[3])
        return *v = (int)spc_at((uint32_t)(name[2] - '0')), 1;
    if (strcmp(name, "fxlit"))
        return 0;
    for (*v = 0, i = 0; i < BRK_FX_SLOTS; i++)
        *v |= fx_lit(i) << i;
    return 1;
}
#endif
