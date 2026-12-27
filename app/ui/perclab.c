/* SPDX-License-Identifier: MPL-2.0 */
/* perclab.c: the PAGES of the drums' LABs, of 0.9.97 to 0.9.138, behind lb_layout.h's LAY_NO_LABPG (25 Dec 2026; inside ui/perc.c). They are out of the
 * firmware until FLEXOR says whether the LABs stay (SPEC 12, question 4); what a save holds of them plays (dsp/perc_lab.inc). At 0, parts more in a drum's
 * row, after SOUND and SHAPE: ROOM (0.9.138's SPACE: DROP, TIME, LIFT, ROOM), then the LAB's: the snare's CRACK BODY NOISE CLAP CL+ GATE MAKE, the hat's METAL FILTER
 * CRACK MOVE GATE MAKE, the clap's BURSTS BAND CRACK BODY GATE MAKE; MAKE a STYLE's drum made, mutated, the clap brought in or the LAB taken out, a turn
 * left what was there before. The Studio's numbers 4 to 10 answer again. The values, the turns, the STYLEs' ranges are 0.9.138's, word for word (git show
 * evo/b0:app/ui/perc.c) */
#if LAY_NO_LAB
#error "LAY_NO_LABPG 0 (the LABs' pages) asks for LAY_NO_LAB 0 (their sound), LAY_NO_ROOM 0 for ROOM"
#endif
#include "../dsp/perc_lab.h"
#define PP_MADE 0xFEu
#define XL_PAGES 6u
#define SNL_PAGES 7u
#define SNL_MAKE 6u                      /* (MAKE: its tools, no bytes of its own) */
static const char *const SNL_KNOB[SNL_PAGES][4] = {
    {"CRACK", "CR TONE", "CR TIME", "RIM"}, {"WAVE", "PITCH 2", "B DECAY", "MIX 2"},
    {"WIDTH", "RING", "RING HZ", "N DECAY"}, {"CLAP", "CL TUNE", "SPREAD", "CL DECAY"},
    {"DELAY", "CL TONE", "BURSTS", "GLUE"}, {"GATE", "FADE", "HOLD", "CURVE"}, {"STYLE", "MAKE", "MUTATE", "CLAP IN"}};
static const uint8_t SNL_AT[SNL_PAGES - 1u][4] = {
    {SNL_CRACK, SNL_CTONE, SNL_CTIME, SNL_RIM}, {SNL_WAVE, SNL_RATIO, SNL_BDEC, SNL_BMIX},
    {SNL_WIDTH, SNL_RING, SNL_RHZ, SNL_NDEC}, {SNL_CLAP, SNL_CTUNE, SNL_CSPRD, SNL_CDEC},
    {SNL_CDEL, SNL_CTONE2, SNL_CBURST, SNL_GLUE}, {SNL_GATE, SNL_GFADE, SNL_HOLD, SNL_CURVE}};
static const int8_t SNL_LO[SNL_N] = {0, 0, 0, 0, 0, -24, -50, -50, -40, 0, 0, -50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
static const int8_t SNL_HI[SNL_N] = {100, 100, 100, 100, SNW_N - 1, 19, 50, 50, 40, 100, 100, 50,
                                     100, 100, 100, 100, 40, 100, 8, 1, 100, 100, 100, SNC_N - 1};
static int snl_signed(uint32_t j) { return SNL_LO[j % SNL_N] < 0; }
static int32_t snl_get(const uint8_t *l, uint32_t j) { return snl_signed(j) ? (int32_t)(int8_t)l[j] : (int32_t)l[j]; }
static void snl_put(uint8_t *l, uint32_t j, int32_t n) { l[j] = (uint8_t)(int8_t)clamp(n, SNL_LO[j], SNL_HI[j]); }
#define XL_MAKE 5u
static const char *const XL_KNOB[2][XL_PAGES][4] = {
    {{"WAVE", "SPREAD", "DETUNE", "VOICES"}, {"BAND", "RESO", "LOW PASS", "GRIT"}, {"CRACK", "CR TONE", "CR TIME", "PING"},
     {"SHIMMER", "RATE", "SWEEP", "SW TIME"}, {"GATE", "FADE", "HOLD", "CURVE"}, {"STYLE", "MAKE", "MUTATE", "RESET"}},
    {{"BURSTS", "SHAPE", "B DECAY", "FIRST"}, {"WIDTH", "RESO", "BAND 2", "B2 MIX"}, {"CRACK", "CR TONE", "CR TIME", "SLAP"},
     {"THUMP", "TH TUNE", "TH DECAY", "TAIL"}, {"GATE", "FADE", "HOLD", "CURVE"}, {"STYLE", "MAKE", "MUTATE", "RESET"}}};
static const int8_t XL_LO[2][PL_N] = {{0, -50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                      {0, 0, -50, -50, -40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
static const int8_t XL_HI[2][PL_N] = {
    {HHW_N - 1, 50, 100, 6, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, SNC_N - 1, 0, 0, 0, 0},
    {8, CPS_N - 1, 50, 50, 40, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, SNC_N - 1, 0, 0, 0, 0}};
static uint32_t xl_of(uint32_t v) { return v % PERC_VOICES == PV_CLAP ? 1u : 0u; }   /* (the hat 0, the clap 1) */
static int32_t xl_get(uint32_t v, const uint8_t *l, uint32_t j)
{
    return XL_LO[xl_of(v)][j % PL_N] < 0 ? (int32_t)(int8_t)l[j % PL_N] : (int32_t)l[j % PL_N];
}
static void xl_put(uint32_t v, uint8_t *l, uint32_t j, int32_t n)
{
    j %= PL_N;
    l[j] = (uint8_t)(int8_t)clamp(n, XL_LO[xl_of(v)][j], XL_HI[xl_of(v)][j]);
}
/* ---- the SNARE LAB's knobs: each block's value, its turn, its bar; MAKE's tools */
#define SNL_STYLE_N 8u
static const char *const SNL_STYLE_NAME[SNL_STYLE_N] = {"909", "DNB", "JUNGLE", "CROSS", "GABBER", "INDUSTRIAL",
                                                        "LO-FI", "BIG CLAP"};
/* each STYLE's ranges, lo and hi: TUNE DECAY TONE SNAP DRIVE, DROP TIME DIRT LIFT ROOM, then the lab's SNL_* in order;
 * a range starting below the setting's least makes it off (or its least) that often */
#define SNL_RN (10u + SNL_N)
static const int8_t SNL_RANGE[SNL_STYLE_N][SNL_RN][2] = {
    {{30, 45}, {40, 60}, {50, 70}, {50, 70}, {5, 20}, {-30, 30}, {0, 30}, {0, 0}, {0, 20}, {-50, 30},
     {-60, 40}, {40, 70}, {20, 50}, {-80, 30}, {0, 0}, {-3, 3}, {-10, 10}, {-10, 10}, {-10, 10}, {-80, 20}, {30, 60},
     {-10, 10}, {-50, 50}, {30, 45}, {35, 50}, {30, 55}, {0, 6}, {40, 60}, {0, 0}, {0, 1}, {-100, 0}, {0, 0},
     {-40, 20}, {0, 0}},                 /* 909 */
    {{38, 60}, {22, 38}, {65, 90}, {70, 95}, {15, 50}, {20, 60}, {5, 25}, {0, 1}, {20, 50}, {-20, 35},
     {20, 80}, {50, 90}, {20, 45}, {-60, 50}, {0, 1}, {-2, 5}, {-20, 10}, {-20, 15}, {-10, 25}, {-50, 40}, {40, 80},
     {-25, 5}, {-20, 60}, {40, 60}, {20, 40}, {20, 40}, {0, 4}, {55, 80}, {0, 0}, {0, 1}, {-60, 40}, {3, 15},
     {-30, 30}, {0, 1}},                 /* DNB */
    {{45, 75}, {25, 45}, {55, 85}, {55, 80}, {5, 30}, {10, 40}, {5, 20}, {0, 0}, {10, 40}, {0, 40},
     {0, 50}, {60, 90}, {15, 35}, {20, 80}, {0, 0}, {0, 7}, {0, 30}, {0, 30}, {-20, 10}, {20, 80}, {50, 85},
     {-30, 0}, {-60, 20}, {40, 60}, {25, 45}, {20, 40}, {0, 3}, {50, 75}, {0, 0}, {0, 1}, {-80, 20}, {3, 10},
     {-40, 10}, {0, 0}},                 /* JUNGLE */
    {{30, 50}, {35, 55}, {65, 90}, {70, 90}, {50, 90}, {40, 80}, {10, 30}, {1, 2}, {30, 70}, {-10, 40},
     {30, 90}, {40, 80}, {25, 55}, {-40, 40}, {0, 2}, {-5, 5}, {-20, 20}, {-20, 20}, {0, 30}, {-40, 60}, {30, 70},
     {-10, 20}, {0, 70}, {35, 60}, {25, 50}, {25, 50}, {0, 8}, {50, 80}, {0, 0}, {0, 0}, {20, 70}, {3, 20},
     {10, 60}, {0, 1}},                  /* CROSS */
    {{45, 70}, {35, 55}, {50, 75}, {65, 90}, {75, 100}, {0, 50}, {0, 30}, {0, 3}, {0, 40}, {-50, 20},
     {0, 70}, {30, 70}, {20, 50}, {-50, 30}, {0, 2}, {-7, 7}, {-10, 20}, {-20, 20}, {-20, 20}, {-60, 30}, {30, 70},
     {-20, 10}, {-30, 60}, {30, 55}, {30, 55}, {30, 55}, {0, 5}, {40, 70}, {0, 0}, {0, 0}, {-70, 30}, {3, 15},
     {-50, 30}, {0, 0}},                 /* GABBER */
    {{15, 40}, {45, 75}, {10, 50}, {30, 60}, {45, 90}, {30, 80}, {40, 70}, {1, 3}, {40, 75}, {20, 60},
     {20, 80}, {10, 50}, {40, 80}, {-30, 50}, {2, 3}, {-12, 12}, {0, 40}, {-10, 30}, {-30, 10}, {20, 90}, {0, 50},
     {0, 40}, {-30, 50}, {20, 45}, {40, 70}, {40, 70}, {0, 10}, {20, 50}, {0, 6}, {0, 1}, {-50, 40}, {5, 30},
     {0, 80}, {0, 2}},                   /* INDUSTRIAL */
    {{25, 50}, {30, 55}, {20, 50}, {40, 70}, {20, 50}, {0, 30}, {0, 30}, {3, 3}, {20, 50}, {-30, 30},
     {-50, 30}, {10, 40}, {20, 50}, {-50, 30}, {0, 1}, {-3, 3}, {-10, 10}, {-10, 10}, {-40, -10}, {-60, 30}, {20, 50},
     {-20, 10}, {-40, 40}, {30, 50}, {30, 50}, {30, 50}, {0, 6}, {20, 45}, {0, 0}, {0, 1}, {-60, 30}, {3, 15},
     {-30, 30}, {0, 1}},                 /* LO-FI */
    {{30, 50}, {40, 65}, {50, 75}, {50, 80}, {15, 50}, {0, 40}, {0, 30}, {0, 1}, {20, 50}, {10, 45},
     {0, 50}, {40, 70}, {20, 40}, {-60, 20}, {0, 0}, {-3, 3}, {-20, 10}, {-10, 10}, {-10, 20}, {-60, 20}, {30, 60},
     {-10, 15}, {60, 100}, {25, 55}, {30, 70}, {40, 75}, {0, 15}, {35, 70}, {0, 6}, {0, 1}, {-60, 20}, {3, 15},
     {-20, 40}, {0, 0}}};                /* BIG CLAP */
static uint32_t snl_rng = 0x9E3779B9u;
static uint8_t snl_n;                    /* (snares made since the start: MAKE's #) */
static struct { uint8_t ok, voice; drum_t d; } lab_undo;   /* (the drum before the last MAKE, MUTATE, CLAP IN or RESET: turned left, back) */
static int32_t snl_draw(int32_t lo, int32_t hi)
{
    if (hi <= lo)
        return lo;
    return lo + (int32_t)(brk_rand(&snl_rng) % (uint32_t)(hi - lo + 1));
}
static void snl_keep(uint32_t v)         /* (the drum as it is, for a turn left) */
{
    lab_undo.ok = 1u;
    lab_undo.voice = (uint8_t)v;
    drum_get(v, &lab_undo.d);
}
static int snl_back(uint32_t v)          /* (back to it; the one left kept in its place: again, forth) */
{
    drum_t t;
    if (!lab_undo.ok || lab_undo.voice != v)
        return 0;
    drum_get(v, &t);
    drum_put(v, &lab_undo.d);
    lab_undo.d = t;
    return 1;
}
static void snl_make(void)               /* MAKE: a new snare of the STYLE (its LEVEL kept, dry) */
{
    const int8_t (*r)[2] = ((const int8_t (*)[SNL_RN][2])TAB(SNL_RANGE, 68u))[set2.sl_style % SNL_STYLE_N];
    perc_voice_t *pv = perc_voice(PV_SNARE);
    float *P[5] = {&pv->tune, &pv->decay, &pv->tone, &pv->snap, &pv->drive};
    uint8_t *x = perc_x(PV_SNARE), *l = lab_cur(PV_SNARE);
    uint32_t j;
    snl_rng ^= plat_ms() * 2654435761u;
    for (j = 0; j < 5u; j++)
        *P[j] = (float)clamp(snl_draw(r[j][0], r[j][1]), 0, 100) * 0.01f;
    x[PX_DROP] = (uint8_t)clamp(snl_draw(r[5][0], r[5][1]), 0, 100);
    x[PX_DTIME] = (uint8_t)clamp(snl_draw(r[6][0], r[6][1]), 0, 100);
    x[PX_DIRT] = (uint8_t)clamp(snl_draw(r[7][0], r[7][1]), 0, DIRT_N - 1);
    x[PX_LIFT] = (uint8_t)clamp(snl_draw(r[8][0], r[8][1]), 0, 100);
    x[PX_ROOM] = (uint8_t)clamp(snl_draw(r[9][0], r[9][1]), 0, 100);
    x[PX_RSV] = 0u;
    x[PX_FX] = 0u;
    x[PX_PRE] = PP_MADE;
    for (j = 0; j < SNL_N; j++)
        snl_put(l, j, snl_draw(r[10u + j][0], r[10u + j][1]));
    if (!l[SNL_CRACK])                   /* (a part off: its settings 0, as they are found off) */
        l[SNL_CTONE] = l[SNL_CTIME] = 0u;
    if (!l[SNL_RING])
        l[SNL_RHZ] = 0u;
    if (!l[SNL_CLAP])
        l[SNL_CTUNE] = l[SNL_CSPRD] = l[SNL_CDEC] = l[SNL_CDEL] = l[SNL_CTONE2] = l[SNL_CBURST] = l[SNL_GLUE] = 0u;
    if (!l[SNL_GATE])
        l[SNL_GFADE] = 0u;
    if (l[SNL_CBURST] == 4u)
        l[SNL_CBURST] = 0u;
}
static void snl_mutate(void)             /* MUTATE: the snare a little elsewhere (what is off stays off) */
{
    static const uint8_t MV[] = {SNL_CRACK, SNL_CTONE, SNL_CTIME, SNL_RIM, SNL_RATIO, SNL_BDEC, SNL_BMIX, SNL_WIDTH,
                                 SNL_RING, SNL_RHZ, SNL_NDEC, SNL_CLAP, SNL_CTUNE, SNL_CSPRD, SNL_CDEC, SNL_CDEL,
                                 SNL_CTONE2, SNL_GATE, SNL_GFADE, SNL_HOLD};
    perc_voice_t *pv = perc_voice(PV_SNARE);
    float *P[5] = {&pv->tune, &pv->decay, &pv->tone, &pv->snap, &pv->drive};
    uint8_t *x = perc_x(PV_SNARE), *l = lab_cur(PV_SNARE);
    static const uint8_t XV[4] = {PX_DROP, PX_DTIME, PX_LIFT, PX_ROOM};
    uint32_t j;
    snl_rng ^= plat_ms() * 2654435761u;
    for (j = 0; j < 5u; j++)
        *P[j] = brk_clampf(*P[j] + (float)snl_draw(-6, 6) * 0.01f, 0.0f, 1.0f);
    for (j = 0; j < 4u; j++)
        if (x[XV[j]])
            x[XV[j]] = (uint8_t)clamp((int32_t)x[XV[j]] + snl_draw(-8, 8), 1, 100);
    for (j = 0; j < sizeof MV; j++) {
        int32_t n = snl_get(l, MV[j]);
        if (n)                           /* (off stays off; a signed one at 0 stays as it always was) */
            snl_put(l, MV[j], n + snl_draw(-6, 6));
    }
}
static void snl_clap_in(uint8_t *l)      /* the clap playing (its TUNE, SNAP, DECAY, TONE) into the snare's */
{
    const perc_voice_t *c = perc_voice(PV_CLAP);
    l[SNL_CTUNE] = (uint8_t)(c->tune * 100.0f + 0.5f);
    l[SNL_CSPRD] = (uint8_t)(c->snap * 100.0f + 0.5f);
    l[SNL_CDEC] = (uint8_t)(c->decay * 100.0f + 0.5f);
    l[SNL_CTONE2] = (uint8_t)(c->tone * 100.0f + 0.5f);
    if (!l[SNL_CLAP])
        l[SNL_CLAP] = (uint8_t)clamp((int32_t)(c->level * 100.0f + 0.5f), 1, 100);
}
static void snl_ms_text(float ms, char *t)   /* (4.5 MS, 12 MS) */
{
    if (ms < 9.95f)
        tenths_text((int32_t)(ms * 10.0f + 0.5f), t);
    else
        int_text((int32_t)(ms + 0.5f), t);
    text_cat(t, " MS");
}
static void x_text(float f, char *t)     /* (x1.62) */
{
    int32_t h = (int32_t)(f * 100.0f + 0.5f);
    uint32_t n;
    t[0] = 'X';
    int_text(h / 100, t + 1);
    n = text_n(t);
    t[n] = '.';
    t[n + 1] = (char)('0' + h / 10 % 10);
    t[n + 2] = (char)('0' + h % 10);
    t[n + 3] = 0;
}
static void snl_value(uint32_t pg, int i, char *t)
{
    const uint8_t *l = lab_cur(PV_SNARE);
    uint32_t j;
    int32_t n;
    static const char *const WN[SNW_N] = {"SINE", "TRI", "SQUARE", "FM"}, *const CN[SNC_N] = {"EXP", "LINEAR", "SWELL"};
    t[0] = 0;
    if (pg == SNL_MAKE) {
        if (i == 0)
            text_cat(t, SNL_STYLE_NAME[set2.sl_style % SNL_STYLE_N]);
        else
            text_cat(t, i == 1 && snl_n ? "AGAIN >" : "TURN >");
        return;
    }
    j = SNL_AT[pg % (SNL_PAGES - 1u)][i & 3];
    n = snl_get(l, j);
    switch (j) {
    case SNL_CRACK: case SNL_RIM: case SNL_RING: case SNL_CLAP:
        if (!n)
            text_cat(t, "OFF");
        else {
            int_text(n, t);
            text_cat(t, "%");
        }
        break;
    case SNL_CTONE:
        hz_text(1000.0f * brk_exp2f_c((float)n * 0.03585f), t);
        break;
    case SNL_CTIME:
        snl_ms_text(brk_exp2f_c((float)n * 0.049f), t);
        break;
    case SNL_WAVE:
        text_cat(t, WN[n % SNW_N]);
        break;
    case SNL_RATIO:
        x_text(1.62f * brk_exp2f_c((float)n * (1.0f / 12.0f)), t);
        break;
    case SNL_BDEC: case SNL_NDEC:
        int_text((int32_t)(100.0f * brk_exp2f_c((float)n * 0.04f) + 0.5f), t);
        text_cat(t, "%");
        break;
    case SNL_BMIX:
        int_text((int32_t)(100.0f * brk_clampf(0.4f + (float)n * 0.008f, 0.0f, 0.8f) + 0.5f), t);
        text_cat(t, "%");
        break;
    case SNL_WIDTH:
        if (n > 0)
            text_cat(t, "+");
        int_text(n, t + text_n(t));
        break;
    case SNL_RHZ:
        hz_text(150.0f * brk_exp2f_c((float)n * 0.0332f), t);
        break;
    case SNL_CTUNE:
        hz_text(perc_tune_hz(PV_CLAP, (float)n * 0.01f), t);
        break;
    case SNL_CSPRD:
        snl_ms_text(4.0f + 14.0f * (float)n * 0.01f, t);
        break;
    case SNL_CDEC:
        snl_ms_text(perc_decay_ms(PV_CLAP, (float)n * 0.01f), t);
        break;
    case SNL_CDEL:
        snl_ms_text((float)n, t);
        break;
    case SNL_CBURST:
        int_text(n ? n : 4, t);
        break;
    case SNL_GLUE:
        text_cat(t, n ? "CLEAN" : "IN DRIVE");
        break;
    case SNL_GATE:
        if (!n)
            text_cat(t, "OFF");
        else
            snl_ms_text(15.0f * brk_exp2f_c((float)n * 0.05f), t);
        break;
    case SNL_GFADE:
        snl_ms_text(1.0f + (float)n * 0.8f, t);
        break;
    case SNL_HOLD:
        if (!n)
            text_cat(t, "OFF");
        else
            snl_ms_text((float)n * 1.2f, t);
        break;
    case SNL_CURVE:
        text_cat(t, CN[n % SNC_N]);
        break;
    default:
        pct_text((float)n * 0.01f, t);
        break;
    }
}
static float snl_norm(uint32_t pg, int i)   /* (its card's bar, 0..1) */
{
    uint32_t j;
    if (pg == SNL_MAKE)
        return i == 0 ? (float)(set2.sl_style % SNL_STYLE_N) / (float)(SNL_STYLE_N - 1u) : 0.0f;
    j = SNL_AT[pg % (SNL_PAGES - 1u)][i & 3];
    return (float)(snl_get(lab_cur(PV_SNARE), j) - SNL_LO[j]) / (float)(SNL_HI[j] - SNL_LO[j]);
}
static void snl_turn(uint32_t pg, int i, int32_t d)
{
    uint8_t *l = lab_cur(PV_SNARE);
    uint32_t j;
    int32_t n, step;
    char t[16];
    if (pg == SNL_MAKE) {
        if (i == 0) {
            set2.sl_style = (uint8_t)clamp((int32_t)(set2.sl_style % SNL_STYLE_N) + (d > 0 ? 1 : -1), 0, SNL_STYLE_N - 1);
            app_say("STYLE", SNL_STYLE_NAME[set2.sl_style]);
            set_dirty = 1u;
            ui.redraw |= RG_FOOT;
            return;
        }
        if (d < 0) {                     /* (left: the snare before, again; left again: forth) */
            if (!snl_back(PV_SNARE)) {
                app_say(SNL_KNOB[SNL_MAKE][i & 3], "NOTHING BEFORE");
                return;
            }
            app_say(SNL_KNOB[SNL_MAKE][i & 3], "BACK");
        } else {
            snl_keep(PV_SNARE);
            if (i == 1) {
                snl_make();
                snl_n++;
                t[0] = 0;
                text_cat(t, SNL_STYLE_NAME[set2.sl_style % SNL_STYLE_N]);
                text_cat(t, " #");
                int_text(snl_n, t + text_n(t));
                app_say("MADE", t);
            } else if (i == 2) {
                snl_mutate();
                app_say("MUTATE", "A LITTLE ELSEWHERE");
            } else {
                snl_clap_in(l);
                app_say("CLAP IN", "THE CLAP LAYERED");
            }
        }
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        changed();
        return;
    }
    j = SNL_AT[pg % (SNL_PAGES - 1u)][i & 3];
    n = snl_get(l, j);
    step = SNL_HI[j] - SNL_LO[j] >= 60 ? 2 : 1;
    if (j == SNL_CBURST) {               /* (0: the clap's own 4) */
        n = clamp((n ? n : 4) + (d > 0 ? 1 : -1), 1, 8);
        snl_put(l, j, n == 4 ? 0 : n);
    } else
        snl_put(l, j, n + d * step);
    if (!n && snl_get(l, j)) {           /* (a part turned on: its settings where they sound, if none yet) */
        if (j == SNL_CRACK && !l[SNL_CTONE] && !l[SNL_CTIME]) {
            l[SNL_CTONE] = 50u;
            l[SNL_CTIME] = 40u;
        } else if (j == SNL_RING && !l[SNL_RHZ])
            l[SNL_RHZ] = 50u;
        else if (j == SNL_CLAP && !l[SNL_CTUNE] && !l[SNL_CSPRD] && !l[SNL_CDEC] && !l[SNL_CTONE2]) {
            uint8_t lv = l[SNL_CLAP];
            snl_clap_in(l);              /* (the clap playing, layered) */
            l[SNL_CLAP] = lv;
        } else if (j == SNL_GATE && !l[SNL_GFADE])
            l[SNL_GFADE] = 6u;
    }
    snl_value(pg, i, t);
    app_say(SNL_KNOB[pg % SNL_PAGES][i & 3], t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    changed();
}

/* ---- the HAT LAB's and the CLAP LAB's knobs (29 Nov 2026): each byte's value, its turn, its bar; MAKE's tools */
#define XL_STYLE_N 8u
static const char *const XL_STYLE_NAME[2][XL_STYLE_N] = {
    {"909", "808", "DNB", "CROSS", "GABBER", "INDUSTRIAL", "LO-FI", "SHAKER"},
    {"909", "808", "DNB", "CROSS", "GABBER", "INDUSTRIAL", "LO-FI", "BIG ROOM"}};
/* each STYLE's ranges, as the snare's: TUNE DECAY TONE SNAP DRIVE, DROP TIME DIRT LIFT ROOM (the snare alone drops: 0),
 * then the lab's 20 bytes in order; a range starting below the setting's least makes it off (or its least) that often */
#define XL_RN 30u
static const int8_t XL_RANGE[2][XL_STYLE_N][XL_RN][2] = {
    {   /* the HAT: WAVE SPREAD DETUNE VOICES, BAND RESO LPF GRIT, CRACK CTONE CTIME PING, SHIM RATE SWEEP SWTIME, GATE GFADE
         * HOLD CURVE */
     {{55, 75}, {15, 35}, {50, 70}, {60, 80}, {0, 10}, {0, 0}, {0, 0}, {0, 0}, {0, 20}, {-50, 20},
      {0, 0}, {-10, 10}, {-50, 20}, {0, 0}, {-60, 40}, {0, 40}, {-80, 20}, {-90, 20}, {-70, 30}, {50, 80}, {20, 45},
      {-80, 20}, {-90, 20}, {20, 60}, {-80, 20}, {10, 40}, {-80, 30}, {3, 15}, {-80, 10}, {0, 0}},   /* 909 */
     {{25, 45}, {12, 30}, {15, 35}, {35, 55}, {0, 15}, {0, 0}, {0, 0}, {0, 0}, {0, 20}, {-50, 20},
      {0, 0}, {-30, -10}, {0, 40}, {0, 0}, {-30, 30}, {0, 30}, {10, 50}, {-90, 10}, {-80, 20}, {30, 60}, {20, 40},
      {-80, 10}, {-90, 10}, {20, 50}, {-90, 10}, {10, 30}, {-80, 20}, {3, 12}, {-90, 10}, {0, 0}},  /* 808 */
     {{60, 85}, {8, 22}, {70, 95}, {75, 95}, {5, 30}, {0, 0}, {0, 0}, {0, 1}, {10, 40}, {-40, 30},
      {0, 1}, {-10, 25}, {0, 50}, {0, 0}, {30, 80}, {20, 60}, {-80, 10}, {-80, 30}, {0, 60}, {60, 95}, {10, 35},
      {-60, 40}, {-90, 20}, {30, 70}, {-70, 40}, {5, 25}, {-40, 50}, {3, 10}, {-80, 10}, {0, 1}},   /* DNB */
     {{55, 80}, {10, 28}, {60, 90}, {70, 90}, {40, 80}, {0, 0}, {0, 0}, {1, 2}, {20, 60}, {-20, 40},
      {0, 3}, {-20, 30}, {10, 60}, {3, 6}, {20, 80}, {20, 70}, {-70, 20}, {-40, 50}, {10, 70}, {50, 90}, {15, 45},
      {-50, 50}, {-80, 30}, {30, 80}, {-60, 50}, {5, 30}, {-30, 50}, {3, 12}, {-70, 20}, {0, 1}},   /* CROSS */
     {{50, 80}, {15, 35}, {60, 90}, {60, 85}, {70, 100}, {0, 0}, {0, 0}, {0, 3}, {10, 50}, {-50, 20},
      {0, 3}, {-30, 30}, {0, 60}, {0, 0}, {-40, 60}, {0, 60}, {-70, 20}, {-50, 60}, {0, 70}, {40, 80}, {20, 50},
      {-60, 40}, {-80, 30}, {20, 70}, {-70, 30}, {10, 40}, {-50, 40}, {3, 12}, {-70, 20}, {0, 1}},  /* GABBER */
     {{20, 60}, {20, 50}, {30, 80}, {40, 80}, {50, 90}, {0, 0}, {0, 0}, {1, 3}, {30, 70}, {0, 60},
      {1, 3}, {-50, 50}, {30, 100}, {2, 6}, {0, 70}, {30, 90}, {-30, 50}, {0, 80}, {0, 80}, {20, 70}, {30, 70},
      {0, 70}, {-40, 60}, {10, 80}, {-40, 60}, {20, 80}, {-40, 40}, {5, 30}, {-50, 30}, {0, 2}},    /* INDUSTRIAL */
     {{30, 60}, {15, 35}, {20, 50}, {40, 70}, {10, 40}, {0, 0}, {0, 0}, {3, 3}, {10, 40}, {-30, 30},
      {0, 2}, {-20, 10}, {0, 30}, {0, 0}, {-50, 30}, {0, 30}, {30, 70}, {20, 70}, {-70, 20}, {20, 50}, {20, 40},
      {-80, 10}, {-80, 20}, {10, 40}, {-80, 10}, {10, 30}, {-60, 20}, {3, 15}, {-80, 10}, {0, 1}},  /* LO-FI */
     {{50, 80}, {20, 45}, {80, 100}, {60, 90}, {0, 15}, {0, 0}, {0, 0}, {0, 0}, {0, 20}, {-40, 30},
      {0, 0}, {-10, 10}, {0, 20}, {2, 3}, {40, 80}, {0, 30}, {-60, 20}, {-40, 30}, {-90, 10}, {50, 80}, {20, 40},
      {-90, 0}, {30, 80}, {40, 80}, {-20, 60}, {20, 60}, {-80, 10}, {3, 10}, {0, 30}, {0, 2}}},     /* SHAKER */
    {   /* the CLAP: BURST SHAPE BDEC FIRST, WIDTH RESO BAND2 B2MIX, CRACK CTONE CTIME SLAP, THUMP THTUNE THDEC TTONE, GATE
         * GFADE HOLD CURVE */
     {{30, 42}, {40, 55}, {45, 60}, {35, 50}, {5, 15}, {0, 0}, {0, 0}, {0, 0}, {0, 20}, {-40, 30},
      {0, 0}, {0, 0}, {-10, 10}, {-10, 10}, {-10, 10}, {-60, 30}, {-80, 30}, {20, 50}, {-70, 20}, {40, 70}, {20, 40},
      {-70, 20}, {-80, 20}, {30, 60}, {20, 50}, {-60, 30}, {-80, 20}, {3, 15}, {-80, 10}, {0, 0}},  /* 909 */
     {{30, 40}, {40, 55}, {35, 50}, {40, 55}, {5, 15}, {0, 0}, {0, 0}, {0, 0}, {0, 20}, {-40, 30},
      {3, 4}, {0, 0}, {-5, 15}, {-10, 10}, {-20, 0}, {0, 40}, {-80, 20}, {20, 40}, {-80, 10}, {30, 60}, {20, 40},
      {-80, 10}, {-70, 20}, {20, 50}, {20, 50}, {-30, 40}, {-80, 10}, {3, 12}, {-80, 10}, {0, 0}},  /* 808 */
     {{45, 65}, {20, 40}, {60, 80}, {20, 40}, {15, 40}, {0, 0}, {0, 0}, {0, 1}, {10, 40}, {-30, 30},
      {3, 5}, {0, 1}, {-30, 0}, {0, 30}, {-10, 20}, {0, 50}, {20, 80}, {20, 60}, {10, 70}, {60, 90}, {10, 30},
      {-40, 50}, {-40, 40}, {40, 70}, {10, 40}, {-60, 20}, {-40, 40}, {3, 10}, {-80, 10}, {0, 1}},  /* DNB */
     {{40, 55}, {30, 50}, {55, 80}, {30, 50}, {50, 85}, {0, 0}, {0, 0}, {1, 2}, {30, 60}, {-10, 40},
      {3, 6}, {0, 2}, {-20, 20}, {0, 30}, {0, 30}, {20, 70}, {10, 70}, {30, 70}, {20, 80}, {50, 85}, {15, 40},
      {0, 60}, {0, 50}, {30, 60}, {20, 50}, {-50, 30}, {-30, 50}, {3, 12}, {-70, 20}, {0, 1}},      /* CROSS */
     {{35, 60}, {35, 55}, {50, 75}, {40, 65}, {75, 100}, {0, 0}, {0, 0}, {0, 3}, {20, 50}, {-50, 20},
      {4, 6}, {0, 1}, {-20, 10}, {0, 40}, {-10, 20}, {10, 60}, {-50, 60}, {20, 60}, {0, 70}, {40, 80}, {20, 45},
      {-50, 40}, {-50, 50}, {20, 50}, {20, 50}, {-60, 20}, {-50, 40}, {3, 12}, {-70, 20}, {0, 1}},  /* GABBER */
     {{15, 45}, {45, 75}, {20, 60}, {50, 80}, {50, 90}, {0, 0}, {0, 0}, {1, 3}, {40, 75}, {20, 70},
      {4, 8}, {2, 3}, {0, 40}, {-20, 30}, {-30, 30}, {30, 90}, {0, 60}, {30, 80}, {0, 70}, {20, 60}, {30, 70},
      {0, 70}, {0, 70}, {0, 40}, {30, 80}, {0, 60}, {-40, 40}, {5, 30}, {-50, 30}, {0, 2}},         /* INDUSTRIAL */
     {{25, 45}, {35, 55}, {20, 45}, {35, 55}, {15, 40}, {0, 0}, {0, 0}, {3, 3}, {10, 40}, {-30, 30},
      {2, 4}, {3, 3}, {-10, 20}, {-10, 10}, {-40, -10}, {0, 30}, {-80, 10}, {20, 40}, {-80, 10}, {20, 50}, {20, 40},
      {-70, 20}, {-60, 30}, {20, 50}, {20, 50}, {20, 70}, {-60, 20}, {3, 15}, {-80, 10}, {0, 1}},   /* LO-FI */
     {{25, 45}, {60, 85}, {40, 65}, {55, 80}, {10, 40}, {0, 0}, {0, 0}, {0, 1}, {20, 50}, {40, 80},
      {5, 8}, {2, 3}, {10, 40}, {-10, 20}, {10, 40}, {0, 40}, {-30, 50}, {30, 70}, {-60, 30}, {40, 70}, {20, 50},
      {-60, 30}, {-30, 50}, {20, 50}, {30, 70}, {-40, 30}, {-80, 10}, {3, 15}, {0, 40}, {0, 2}}}};   /* BIG ROOM */
static uint8_t *xl_style(uint32_t v) { return xl_of(v) ? &set2.cl_style : &set2.hl_style; }
static void xl_make(uint32_t v)          /* MAKE: a new hat or clap of the STYLE (its LEVEL kept, dry) */
{
    const int8_t (*r)[2] = ((const int8_t (*)[XL_STYLE_N][XL_RN][2])TAB(XL_RANGE, 60u))[xl_of(v)][*xl_style(v) % XL_STYLE_N];
    perc_voice_t *pv = perc_voice(v);
    float *P[5] = {&pv->tune, &pv->decay, &pv->tone, &pv->snap, &pv->drive};
    uint8_t *x = perc_x(v), *l = lab_cur(v);
    uint32_t j;
    snl_rng ^= plat_ms() * 2654435761u;
    for (j = 0; j < 5u; j++)
        *P[j] = (float)clamp(snl_draw(r[j][0], r[j][1]), 0, 100) * 0.01f;
    x[PX_DROP] = x[PX_DTIME] = 0u;
    x[PX_DIRT] = (uint8_t)clamp(snl_draw(r[7][0], r[7][1]), 0, DIRT_N - 1);
    x[PX_LIFT] = (uint8_t)clamp(snl_draw(r[8][0], r[8][1]), 0, 100);
    x[PX_ROOM] = (uint8_t)clamp(snl_draw(r[9][0], r[9][1]), 0, 100);
    x[PX_RSV] = 0u;
    x[PX_FX] = 0u;
    x[PX_PRE] = PP_MADE;
    memset(l, 0, PL_N);
    for (j = 0; j < 20u; j++)
        xl_put(v, l, j, snl_draw(r[10u + j][0], r[10u + j][1]));
    if (!l[8])                           /* (CRACK off: its tone and time 0, as they are found off) */
        l[9] = l[10] = 0u;
    if (!l[16])                          /* (GATE off: its FADE) */
        l[17] = 0u;
    if (xl_of(v)) {
        if (!l[CPL_BAND2])
            l[CPL_B2MIX] = 0u;
        if (!l[CPL_THUMP])
            l[CPL_THTUNE] = l[CPL_THDEC] = 0u;
        if (l[CPL_BURST] == 4u)
            l[CPL_BURST] = 0u;
    } else {
        if (!l[HHL_BAND])
            l[HHL_RESO] = 0u;
        if (!l[HHL_SHIM])
            l[HHL_RATE] = 0u;
        if (!l[HHL_SWEEP])
            l[HHL_SWTIME] = 0u;
        if (l[HHL_VOICES] == 6u)
            l[HHL_VOICES] = 0u;
    }
}
static int xl_list(uint32_t v, uint32_t j)   /* (a byte that is a choice, not an amount: MUTATE leaves it) */
{
    return xl_of(v) ? j == CPL_BURST || j == CPL_SHAPE || j == CPL_CURVE : j == HHL_WAVE || j == HHL_VOICES || j == HHL_CURVE;
}
static void xl_mutate(uint32_t v)        /* MUTATE: the drum a little elsewhere (what is off stays off) */
{
    perc_voice_t *pv = perc_voice(v);
    float *P[5] = {&pv->tune, &pv->decay, &pv->tone, &pv->snap, &pv->drive};
    uint8_t *x = perc_x(v), *l = lab_cur(v);
    uint32_t j;
    snl_rng ^= plat_ms() * 2654435761u;
    for (j = 0; j < 5u; j++)
        *P[j] = brk_clampf(*P[j] + (float)snl_draw(-6, 6) * 0.01f, 0.0f, 1.0f);
    if (x[PX_LIFT])
        x[PX_LIFT] = (uint8_t)clamp((int32_t)x[PX_LIFT] + snl_draw(-8, 8), 1, 100);
    if (x[PX_ROOM])
        x[PX_ROOM] = (uint8_t)clamp((int32_t)x[PX_ROOM] + snl_draw(-8, 8), 1, 100);
    for (j = 0; j < 20u; j++) {
        int32_t n = xl_get(v, l, j);
        if (n && !xl_list(v, j))
            xl_put(v, l, j, n + snl_draw(-6, 6));
    }
}
static void xl_value(uint32_t v, uint32_t pg, int i, char *t)
{
    const uint8_t *l = lab_cur(v);
    uint32_t j, c = xl_of(v);
    int32_t n;
    static const char *const HW[HHW_N] = {"SQUARE", "PULSE", "TRI", "RING"}, *const CS[CPS_N] = {"EVEN", "TIGHT", "LOOSE",
                                                                                                 "HUMAN"},
                             *const CN[SNC_N] = {"EXP", "LINEAR", "SWELL"};
    t[0] = 0;
    if (pg == XL_MAKE) {
        if (i == 0)
            text_cat(t, XL_STYLE_NAME[c][*xl_style(v) % XL_STYLE_N]);
        else
            text_cat(t, i == 1 && snl_n ? "AGAIN >" : "TURN >");
        return;
    }
    j = (pg % XL_MAKE) * 4u + ((uint32_t)i & 3u);
    n = xl_get(v, l, j);
    if (j >= 8u) {                       /* (CRACK, GATE: as the snare's; then the drum's own) */
        switch (j) {
        case 9:
            hz_text(1000.0f * brk_exp2f_c((float)n * 0.03585f), t);
            return;
        case 10:
            snl_ms_text(brk_exp2f_c((float)n * 0.049f), t);
            return;
        case 16:
            if (n)
                snl_ms_text(15.0f * brk_exp2f_c((float)n * 0.05f), t);
            else
                text_cat(t, "OFF");
            return;
        case 17:
            snl_ms_text(1.0f + (float)n * 0.8f, t);
            return;
        case 18:
            if (n)
                snl_ms_text((float)n * 1.2f, t);
            else
                text_cat(t, "OFF");
            return;
        case 19:
            text_cat(t, CN[n % SNC_N]);
            return;
        default:
            break;
        }
    }
    if (!c)
        switch (j) {
        case HHL_WAVE:
            text_cat(t, HW[n % HHW_N]);
            return;
        case HHL_SPREAD:
            if (n > 0)
                text_cat(t, "+");
            int_text(n, t + text_n(t));
            return;
        case HHL_VOICES:
            int_text(n < 2 ? 6 : n, t);
            return;
        case HHL_BAND:
            if (n)
                hz_text(1500.0f * brk_exp2f_c((float)n * 0.022f), t);
            else
                text_cat(t, "OFF");
            return;
        case HHL_LPF:
            if (n)
                hz_text(18000.0f * brk_exp2f_c(-(float)n * 0.0275f), t);
            else
                text_cat(t, "OFF");
            return;
        case HHL_RATE:
            hz_text(4.0f * brk_exp2f_c((float)n * 0.04f), t);
            return;
        case HHL_SWTIME:
            snl_ms_text(5.0f + 1.95f * (float)n, t);
            return;
        default:
            break;
        }
    else
        switch (j) {
        case CPL_BURST:
            int_text(n ? n : 4, t);
            return;
        case CPL_SHAPE:
            text_cat(t, CS[n % CPS_N]);
            return;
        case CPL_BDEC:
            int_text((int32_t)(100.0f * brk_exp2f_c((float)n * 0.04f) + 0.5f), t);
            text_cat(t, "%");
            return;
        case CPL_FIRST: {                /* (dB: 2^(n / 50)) */
            int32_t db = (int32_t)((float)n * 1.204f + (n < 0 ? -0.5f : 0.5f));
            if (db > 0)
                text_cat(t, "+");
            else if (db < 0)
                text_cat(t, "-");
            tenths_text(db < 0 ? -db : db, t + text_n(t));
            text_cat(t, " DB");
            return;
        }
        case CPL_WIDTH:
            if (n > 0)
                text_cat(t, "+");
            int_text(n, t + text_n(t));
            return;
        case CPL_BAND2:
            if (n)
                hz_text(500.0f * brk_exp2f_c((float)n * 0.038f), t);
            else
                text_cat(t, "OFF");
            return;
        case CPL_THTUNE:
            hz_text(60.0f * brk_exp2f_c((float)n * 0.0232f), t);
            return;
        case CPL_THDEC:
            snl_ms_text(10.0f * brk_exp2f_c((float)n * 0.049f), t);
            return;
        case CPL_TTONE:
            if (n)
                hz_text(12000.0f * brk_exp2f_c(-(float)n * 0.05f), t);
            else
                text_cat(t, "OPEN");
            return;
        default:
            break;
        }
    if (!n)                              /* (the amounts: OFF, or n %) */
        text_cat(t, "OFF");
    else {
        int_text(n, t);
        text_cat(t, "%");
    }
}
static float xl_norm(uint32_t v, uint32_t pg, int i)   /* (its card's bar, 0..1) */
{
    uint32_t j, c = xl_of(v);
    if (pg == XL_MAKE)
        return i == 0 ? (float)(*xl_style(v) % XL_STYLE_N) / (float)(XL_STYLE_N - 1u) : 0.0f;
    j = (pg % XL_MAKE) * 4u + ((uint32_t)i & 3u);
    return (float)(xl_get(v, lab_cur(v), j) - XL_LO[c][j]) / (float)(XL_HI[c][j] - XL_LO[c][j]);
}
static void xl_turn(uint32_t v, uint32_t pg, int i, int32_t d)
{
    uint8_t *l = lab_cur(v);
    uint32_t j, c = xl_of(v);
    int32_t n, step;
    char t[16];
    if (pg == XL_MAKE) {
        if (i == 0) {
            uint8_t *s = xl_style(v);
            *s = (uint8_t)clamp((int32_t)(*s % XL_STYLE_N) + (d > 0 ? 1 : -1), 0, XL_STYLE_N - 1);
            app_say("STYLE", XL_STYLE_NAME[c][*s]);
            set_dirty = 1u;
            ui.redraw |= RG_FOOT;
            return;
        }
        if (d < 0) {                     /* (left: the drum before, again; left again: forth) */
            if (!snl_back(v)) {
                app_say(XL_KNOB[c][XL_MAKE][i & 3], "NOTHING BEFORE");
                return;
            }
            app_say(XL_KNOB[c][XL_MAKE][i & 3], "BACK");
        } else {
            snl_keep(v);
            if (i == 1) {
                xl_make(v);
                snl_n++;
                t[0] = 0;
                text_cat(t, XL_STYLE_NAME[c][*xl_style(v) % XL_STYLE_N]);
                text_cat(t, " #");
                int_text(snl_n, t + text_n(t));
                app_say("MADE", t);
            } else if (i == 2) {
                xl_mutate(v);
                app_say("MUTATE", "A LITTLE ELSEWHERE");
            } else {
                memset(l, 0, PL_N);      /* (RESET: the lab off, the drum's own sound; a turn left gives it back) */
                app_say("RESET", c ? "THE CLAP AS IT IS" : "THE HAT AS IT IS");
            }
        }
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        changed();
        return;
    }
    j = (pg % XL_MAKE) * 4u + ((uint32_t)i & 3u);
    n = xl_get(v, l, j);
    step = XL_HI[c][j] - XL_LO[c][j] >= 60 ? 2 : 1;
    if (c && j == CPL_BURST) {           /* (0: the clap's own 4) */
        n = clamp((n ? n : 4) + (d > 0 ? 1 : -1), 1, 8);
        xl_put(v, l, j, n == 4 ? 0 : n);
    } else if (!c && j == HHL_VOICES) {  /* (0: all six) */
        n = clamp((n < 2 ? 6 : n) + (d > 0 ? 1 : -1), 2, 6);
        xl_put(v, l, j, n == 6 ? 0 : n);
    } else
        xl_put(v, l, j, n + d * step);
    if (!n && xl_get(v, l, j)) {         /* (a part turned on: its settings where they sound, if none yet) */
        if (j == 8u && !l[9] && !l[10]) {
            l[9] = 50u;
            l[10] = 40u;
        } else if (j == 16u && !l[17])
            l[17] = 6u;
        else if (!c && j == HHL_SHIM && !l[HHL_RATE])
            l[HHL_RATE] = 40u;
        else if (!c && j == HHL_SWEEP && !l[HHL_SWTIME])
            l[HHL_SWTIME] = 20u;
        else if (c && j == CPL_BAND2 && !l[CPL_B2MIX])
            l[CPL_B2MIX] = 50u;
        else if (c && j == CPL_THUMP && !l[CPL_THTUNE] && !l[CPL_THDEC]) {
            l[CPL_THTUNE] = 40u;
            l[CPL_THDEC] = 40u;
        }
    }
    xl_value(v, pg, i, t);
    app_say(XL_KNOB[c][pg % XL_PAGES][i & 3], t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    changed();
}

/* ---- the door's: a drum's page of its LAB, 0 its first */
static uint32_t lab_np(uint32_t v) { return v == PV_SNARE ? SNL_PAGES : XL_PAGES; }
static const char *lab_name(uint32_t v, uint32_t pg, uint32_t k)   /* (a hit of the break, a sample: no LAB, but MAKE makes a drum of it) */
{
    if ((perc_smp(v) || perc_brk(v)) && pg != lab_np(v) - 1u)
        return 0;
    return v == PV_SNARE ? SNL_KNOB[pg][k] : XL_KNOB[xl_of(v)][pg][k];
}
static void lab_value(uint32_t v, uint32_t pg, uint32_t k, char *t)
{
    if (v == PV_SNARE)
        snl_value(pg, (int)k, t);
    else
        xl_value(v, pg, (int)k, t);
}
static float lab_norm(uint32_t v, uint32_t pg, uint32_t k)
{
    return !lab_name(v, pg, k) ? -1.0f : v == PV_SNARE ? snl_norm(pg, (int)k) : xl_norm(v, pg, (int)k);
}
static void lab_turn(uint32_t v, uint32_t pg, uint32_t k, int32_t d)
{
    if (v == PV_SNARE)
        snl_turn(pg, (int)k, d);
    else
        xl_turn(v, pg, (int)k, d);
}
static const char *lp_wait(uint32_t p, uint32_t k)   /* (the hat's and the clap's RESET with no LAB in it, and nothing before to go back to) */
{
    const uint8_t *u = lab_undo.ok && lab_undo.voice == p / DR_PN ? lab_undo.d.lab : 0;
    uint32_t v = p / DR_PN, j, any = 0u;
#if LB_BHIT
    if (DR_Q(p) == 10u && k == 1u && !perc_hb(v))
        return "TURN BREAK FIRST";
#endif
    if (!DR_ISLAB(p) || v == PV_SNARE || k != 3u || DR_Q(p) - 3u != XL_MAKE)
        return 0;
    for (j = 0; j < PL_N; j++)
        any |= lab_cur(v)[j] | (u ? u[j] : 0u);
    return any ? 0 : "NO LAB IN THIS SOUND YET";
}
#define LP_LINE "THE LAB: A DRUM MADE PART BY PART"
#if LB_BHIT
#define LP_SAY_2(room) DR_LINE, "ONE OF A BREAK'S OWN, KEPT", LP_SAY_0(room)
#define LP_SAY_1(room) DR_LINE, LP_SAY_0(room), ""
#define LP_SAY_0(room) DR_LINE, room, LP_LINE, LP_LINE, LP_LINE, LP_LINE, LP_LINE, LP_LINE, LP_LINE
#define LP_BRK "BREAK",
#else
#define LP_SAY_2 LP_SAY_1
#define LP_BRK
#define LP_SAY_1(room) DR_LINE, DR_LINE, room, LP_LINE, LP_LINE, LP_LINE, LP_LINE, LP_LINE, LP_LINE, LP_LINE
#endif
static const char *const LP_SAY[3 * DR_PN] = {LP_SAY_2("ITS DROP, ITS TAIL, ITS ROOM"), LP_SAY_2("THE OPEN HAT, THE TAIL, THE ROOM"), LP_SAY_1("ITS TAIL, ITS ROOM")};
static const char *const LP_PART[3 * DR_PN] = {
    "SOUND", LP_BRK "SHAPE", "ROOM", "CRACK", "BODY", "NOISE", "CLAP", "CLAP+", "GATE", "MAKE",
    "SOUND", LP_BRK "SHAPE", "ROOM", "METAL", "FILTER", "CRACK", "MOVE", "GATE", "MAKE", "",
    "SOUND", "SHAPE", "ROOM", "BURSTS", "BAND", "CRACK", "BODY", "GATE", "MAKE", ""};
