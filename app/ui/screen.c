/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the start screen, the header, the break's waveform and the slice blocks. (Part of app.c's unity:
 * included there in order.) */

#define INTRO_STEP 55u                   /* ms between two blocks dropping in */
#define INTRO_HOLD 900u                  /* ms the finished screen stays before the slicer opens */

#define HINT_MS 3500u
/* ---- the first start (25 Dec 2026, FLEXOR: "Il faudrait au moins un tutoriel bien rodé qui va a l'essentiel", "avec plus d'étapes comme c'était le
 * cas avant ... mais à l'allumage, avoir une fenêtre ... à choisir entre un tutoriel ou juste démarrer"; it was six hints, 24 Dec). A new FM-1, and one
 * after RESET, EVERYTHING, asks: TUTORIAL or JUST PLAY, a knob, then PLAY (or the white key 1, 2). The TUTORIAL: words.c TUT, its steps on the
 * player's own pages: the header says the step, on a ground of its colour, what to press blinking; done, what to remember of it, the time to hear
 * it, then the next. Nothing is held back: off the step's page it says the way there, stopped where it takes the sound, PLAY. A message of the
 * page's comes first. GLO asks, GLO again: out (or SETUP K4); said, GLO blinking, when nobody follows (26 Dec 2026,
 * FLEXOR: "au bout d'un moment, faudrait quand même l'afficher"): 6 s off the step's page, or 25 s on it. set.tut 0xFD the question, 0x80 + the step, 0xFE none. ---- */
#define TUT_ASK 0xFDu
#define TUT_LOST_AT 25000u               /* (a step not done: the way out, every other 2 s; off its page, after TUT_LOST_OFF) */
#define TUT_LOST_OFF 6000u
#define TUT_CALM 60000u                  /* (a step nobody does: after this, said 4 s in 12) */
static struct {
    uint32_t keys, key_t, t, ok;         /* (the last frame's; a key of the step's down since; the step begun; done at, 0 not yet) */
    uint32_t here, ask;                  /* (its page last seen; GLO pressed: until then, asked) */
    uint8_t on, n, save;                 /* (begun; keys or detents so far; SAVE pressed) */
} hn;
static const char *tut_a, *tut_b;        /* what the header says (0: nothing), its button, its keys */
static uint16_t tut_btn;
static uint8_t tut_keys, ask_sel, ask_drawn;   /* (the window: the one picked; drawn as, + 1) */
static int hint_on(void) { return set.tut >= 0x80u && set.tut < 0x80u + TUT_N; }
static uint32_t tut_step(void) { return set.tut & 0x7Fu; }
static void tut_to(uint32_t v)
{
    set.tut = (uint8_t)v;
    memset(&hn, 0, sizeof hn);
    tut_a = 0;
    ui.redraw |= RG_HEAD;
}
static void hint_put(int on) { tut_to(on ? 0x80u : 0xFEu); }   /* (SETUP's TUTORIAL: from the first step; or none) */
static void ask_put(void) { tut_to(TUT_ASK); ask_sel = ask_drawn = 0u; }   /* (a new FM-1) */
static uint32_t ask_up(void) { return set.tut == TUT_ASK && !LB_NOBRK && !LB_NOKICK && !ui.intro && !ui.lobo_t && !ctl_on; }
static void ask_input(uint32_t kdn, uint32_t bdn, int32_t d)
{
    uint32_t c = kdn >> WK[0] & 1u ? 0u : kdn >> WK[1] & 1u ? 1u : bdn & 1u << B_PLAY ? ask_sel : 2u;
    if (d)
        ask_sel = d > 0;
    if (c > 1u)
        return;
    hint_put(!c);
    ask_drawn = 0u;
    set_dirty = 1u;
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.redraw = RG_ALL;
}
static void ask_draw(void)
{
    uint32_t c;
    if (ask_drawn == ask_sel + 1u)
        return;
    if (!ask_drawn)
        lcd_fill(0, 0, 240, 240, C_BLACK);
    ask_drawn = (uint8_t)(ask_sel + 1u);
    cv_begin(240, 48, C_BLACK);
    cv_text2((240 - text2_w(&FONT_B, "LOAF BREAKER")) / 2, 8, &FONT_B, "LOAF BREAKER", C_HI);
    cv_blit(0, 8);
    for (c = 0; c < 2u; c++) {           /* the two, one a strip */
        int on = c == ask_sel;
        cv_begin(240, 60, C_BLACK);
        cv_rect(14, 2, 212, 52, on ? C_HI : C_BLOCK);
        text_in(14, 6, 212, 24, ASK[c][0], on ? C_BLACK : C_WHITE, 2, 0);
        text_in(14, 32, 212, 14, ASK[c][1], on ? C_BLACK : C_GRAY, 0, 0);
        cv_blit(0, 64u + c * 60u);
    }
    cv_begin(240, 44, C_BLACK);
    text_in(0, 4, 240, 14, ASK_HOW, C_WHITE, 0, 0);
    text_in(0, 24, 240, 14, ASK_LATER, C_DIM, 0, 0);
    cv_blit(0, 190);
}
static const char *pg_btn(uint32_t r);
static int tut_here(uint32_t s)          /* the step's page is on the screen */
{
    uint32_t r = pg_row(), at = TUT[s].at;
    return at == TN_ANY || r == at || (at == TN_KICK && r - R_KP < 7u) || (at == TN_FX && r - R_FX < 4u);
}
static void tut_enc(int k, int sel)      /* a detent (main.c enc_one), before it does what it does */
{
    uint32_t s = tut_step();
    if (!hint_on() || hn.ok || !tut_here(s) || (TUT[s].play && !playing_now()) || !sel != !(TUT[s].btn & 1u << B_SEL) || TUT[s].act != TA_TURN)
        return;
    if ((k == TUT[s].wheel || (TUT[s].wheel == TW_KS && k >= EN_K1 && k <= EN_K4)) && hn.n < 9u)
        hn.n++;
}
static int tut_press(uint32_t btn, uint32_t bdn)   /* the buttons, before anything else: 1 the press was the TUTORIAL's */
{
    if (!hint_on())
        return 0;
    if (bdn & 1u << B_SAVE)
        hn.save = 1u;
    if (!(bdn & 1u << B_GLO) || pg_row() == R_RS) {   /* (on RESET, GLO is its last click) */
        if (bdn)
            hn.ask = 0u;
        return 0;
    }
    if (btn & 1u << B_SEL)
        ui.tap_combo = 1u;               /* (SEL let go is no tap) */
    if (!hn.ask) {
        hn.ask = (plat_ms() + 4000u) | 1u;
        return 1;
    }
    tut_to(0xFEu);
    set_dirty = 1u;
    app_say("TUTORIAL OFF", "GLO, SETUP, K4");
    return 1;
}
static int ky_roll1(void);               /* (ovl.c: the first black key is a roll) */
static int ky_kil11(void);               /* (the last one is KIL) */
static void tut_line(uint32_t s, int play, uint32_t now)   /* what to say: the step's own, or the way to it */
{
    static char a[24], b[24];
    uint32_t r = pg_row(), to = TUT[s].at == TN_KICK ? R_KP : TUT[s].at == TN_FX ? R_FX : TUT[s].at;
    char wa[24] = "", wb[24] = "";
    tut_btn = TUT[s].btn, tut_keys = TUT[s].keys;
    tut_a = TUT[s].a, tut_b = s == 0u && (now / 3000u) & 1u ? TUT_OUT : TUT[s].act == TA_BLACK && !ky_roll1() ? "HEAR WHAT IT DOES" : TUT[s].b;
    if (hn.ok) {
        tut_btn = 0u, tut_keys = 0u;
        tut_a = s + 1u < TUT_N ? TUT_OK : TUT_END, tut_b = TUT[s].ok;
        return;
    }
    if (TUT[s].play && !play) {
        tut_btn = 1u << B_PLAY, tut_keys = 0u;
        tut_a = TUT[0].a, tut_b = "TO HEAR IT";
        return;
    }
    if (tut_here(s))
        return;
    tut_btn = 0u, tut_keys = 0u;
    text_cat(wb, "TO ");
    text_cat(wb, TUT[s].at == TN_KICK ? "THE KICK" : TUT[s].at == TN_FX ? "THE EFFECTS" : ROW[to].tab);
    if (r < ROWS && ROW[to].btn != B_HOME && ROW[r].btn == ROW[to].btn && ROW[r].grp == ROW[to].grp)
        text_cat(wa, "TURN SELECT");
    else {
        tut_btn = (uint16_t)(1u << ROW[to].btn);
        text_cat(wa, "PRESS ");
        text_cat(wa, pg_btn(to));
        if (r < ROWS && ROW[r].btn == ROW[to].btn)
            text_cat(wa, " AGAIN");
    }
    if (memcmp(a, wa, sizeof a) || memcmp(b, wb, sizeof b)) {
        memcpy(a, wa, sizeof a);
        memcpy(b, wb, sizeof b);
        ui.redraw |= RG_HEAD;
    }
    tut_a = a, tut_b = b;
}
static void hint_frame(uint32_t now)     /* each frame: is the step done, what is said */
{
    uint32_t s, i, dn = ui.keys & ~hn.keys, b = 0u;
    const char *a = tut_a, *was = tut_b;
    int play = playing_now(), ready;
    if (!hint_on() || ui.intro)
        return;
    s = tut_step();
    if (!hn.on) {
        hn.on = 1u;
        hn.t = hn.here = now;
        if (TUT[s].act == TA_KIL && !ky_kil11()) {   /* (the player's own keys: no kick switch there) */
            tut_to(0x81u + s);
            return;
        }
        dn = 0u;
    }
    hn.keys = ui.keys;
    if (hn.ok) {                         /* (done: a message over it is read first) */
        if (ui.msg_until > now)
            hn.ok = now;
        if (now - hn.ok >= TUT[s].wait * 100u) {
            tut_to(s + 1u < TUT_N ? 0x81u + s : 0xFEu);
            set_dirty = 1u;
            return;
        }
    } else {
        uint32_t c = TUT[s].act;
        ready = tut_here(s) && (play || !TUT[s].play);
        for (i = 0; i < 16u && ready && c == TA_KEYS; i++)
            b |= 1u << WK[i];
        for (i = 0; i < 11u && ready && (c == TA_BLACK || c == TA_KIL); i++)
            b |= c == TA_BLACK || i == 10u ? 1u << BK[i] : 0u;
        if (!(ui.keys & b))
            hn.key_t = now;
        if ((c == TA_KEYS || c == TA_KIL) && dn & b)
            hn.n++;
        if (c == TA_PLAY ? play : c == TA_BLACK ? now - hn.key_t >= 400u : c == TA_SAVE ? hn.save : hn.n >= TUT[s].n)
            hn.ok = now ? now : 1u;
    }
    tut_line(s, play, now);
    if (tut_here(s))
        hn.here = now;
    if (hn.ask && (int32_t)(now - hn.ask) >= 0)
        hn.ask = 0u;
    if (hn.ask)
        tut_a = TUT_ASKA, tut_b = TUT_ASKB, tut_btn = 1u << B_GLO, tut_keys = 0u;
    else if (!hn.ok && now - hn.t >= TUT_CALM && (now / 1000u) % 12u >= 4u)
        tut_a = 0;
    else if (!hn.ok && (now - hn.t >= TUT_LOST_AT || now - hn.here >= TUT_LOST_OFF) && (now / 2000u) & 1u)
        tut_b = TUT_OUT, tut_btn |= 1u << B_GLO;
    if (a != tut_a || was != tut_b)
        ui.redraw |= RG_HEAD;
}
static int tut_head(void)                /* the header's, 1 drawn: the step's number, its two lines */
{
    char t[6];
    if (!hint_on() || !tut_a)
        return 0;
    cv_rect(0, 0, 216, 27, C_HI);
    int_text((int32_t)tut_step() + 1, t);
    text_cat(t, "/");
    int_text(TUT_N, t + text_n(t));
    text_in(2, 1, 32, 25, t, C_BLACK, 1, 0);
    cv_rect(35, 3, 1, 21, C_BLACK);
    text_in(40, 0, 174, 13, tut_a, C_BLACK, 1, 1);
    text_in(40, 13, 174, 13, tut_b, C_BLACK, 0, 1);
    return 1;
}
static void hint_leds(uint32_t *b, uint32_t *k, uint32_t wk, uint32_t bkm)
{
    (void)bkm;
    if (ask_up())
        *b |= (plat_ms() / 250u) & 1u ? 1u << B_PLAY : 0u;
    if (hint_on() && tut_a && (plat_ms() / 250u) & 1u) {
        *b |= tut_btn;
        *k |= tut_keys & HK_WHITE ? wk : tut_keys ? 1u << BK[tut_keys & HK_KIL ? 10 : 0] : 0u;
    }
}

/* ---- WHAT'S NEW (18 Dec 2026, FLEXOR: "pour les gens qui utilisaient déjà le firmware avant, comment faire pour qu'ils comprennent les
 * changements ... mettre en avant le fait qu'il y a des choses qui vont changer"; SPEC 8.1, 25 Dec 2026: the public's and the CUSTOMs' own words,
 * words.c NEWS): once after the update (set2.news under NEWS_V); any button or key lets it go, written at once while stopped (else with the next
 * SAVE / AUTO SAVE); the press does nothing else. ---- */
static uint8_t news_drawn;
static uint32_t news_up(void)
{
    return set2.news < NEWS_V && set.tut != TUT_ASK && !LB_NOBRK && !LB_NOKICK && !ui.intro && !ui.lobo_t && !ctl_on;   /* (the editions: their own pages) */
}
static void news_done(void)
{
    set2.news = NEWS_V;
    news_drawn = 0u;
    if (!playing_now() && !wiped)
        (void)klab_save();
    else
        set_dirty = 1u;
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.redraw = RG_ALL;
}
static uint32_t news_save(void)          /* the line this save needs, words.c NEWS_SAVE: the first that is true */
{
#if !LB_CUSTOM
    uint32_t i, any = 0u;
    if (trk_wrote())
        return 0u;
#if LAY_NO_LAB
    for (i = 0; i < sizeof set2.slab; i++)
        any |= set2.slab[0][i];
    for (i = 0; i < sizeof set2.hlab; i++)
        any |= set2.hlab[0][i] | set2.clab[0][i];
    if (any)
        return 1u;
#endif
#if LAY_NO_ROOM
    for (i = 0; i < 3u * PERC_MEMS; i++)
        any |= perc_xm(i % 3u, i / 3u)[PX_ROOM];
    if (any)
        return 2u;
#endif
    for (i = 0; i < KICK_MEMS; i++) {    /* (a knob saved as it did little or nothing, that a hand's next turn mends: k2_scream, selk.c) */
        const kick_t *k = i == set.kslot ? &set.kick : kmem_at(i);
        any |= (uint32_t)(KICK_TERROR2(k) - 1u < 12u) | (uint32_t)(KICK_T_TAIL(k) != 0);
    }
    if (any)
        return 3u;
#endif
    return 4u;
}
static void news_draw(void)              /* (two lines, seven boxes with theirs, three lines, the last) */
{
    static const uint8_t LY[6] = {38, 50, 180, 192, 204, 225};
    uint32_t band, i;
    for (band = 0; band < 4u; band++) {
        int32_t top = (int32_t)band * 60;
        cv_begin(240, 60, C_BLACK);
        cv_oy = -top;
        cv_text2((240 - text2_w(&FONT_B, "WHAT'S NEW")) / 2, 4, &FONT_B, "WHAT'S NEW", C_HI);
        cv_rect(20, 64, 200, 1, C_HI);
        for (i = 0; i < NEWS_L; i++) {
            const char *b = NEWS[i][0], *l = NEWS[i][1];
            if (i == 8u && set.novice && !LB_CUSTOM)   /* (GONE's; a BEGINNER's save) */
                b = NEWS_BEG[0], l = NEWS_BEG[1];
            if (!l)
                l = NEWS_SAVE[news_save()];
            if (b[0]) {
                int32_t y = 42 + 15 * (int32_t)i;
                cv_rect(8, y - 2, 44, 13, C_BLOCK);
                text_in(8, y - 2, 44, 13, b, C_HI, 0, 0);
                cv_text(58, y - 3, &FONT_XS, l, C_WHITE);
            } else
                cv_text((240 - text_w(&FONT_XS, l)) / 2, LY[i < 2u ? i : i - 7u], &FONT_XS, l, i < 2u ? C_WHITE : i < 12u ? C_AMB : C_GRAY);
        }
        cv_oy = 0;
        cv_blit(0, (uint32_t)top);
    }
}
/* the mark: sixteen bars like a break's hits, two of them chopped out of line */
/* the break in the header: its name, a split's two ("AMEN10 + FOCUZ": the first word of each, 0.9.71) */
static const char *hdr_brk_name(void)
{
    static char t[24];
    const char *n;
    uint32_t k = 0u, j;
#if LB_NOBRK                             /* (LOAF KICKER: the kick playing in the break's place) */
    (void)n;
    (void)j;
    memcpy(t, "KICK ", 5u);
    k = 1u + set.kslot % KICK_MEMS;
    if (k >= 10u) {
        t[5] = (char)('0' + k / 10u);
        t[6] = (char)('0' + k % 10u);
        t[7] = 0;
    } else {
        t[5] = (char)('0' + k);
        t[6] = 0;
    }
    return t;
#endif
    if (!split_on())
        return break_name(set.brk);
    for (n = break_name(set.brk), j = 0; n[j] && n[j] != ' ' && k < 8u; j++)
        t[k++] = n[j];
    t[k++] = '+';
    for (n = break_name(split_b_of(set.brk)), j = 0; n[j] && n[j] != ' ' && k < 19u; j++)
        t[k++] = n[j];
    t[k] = 0;
    return t;
}
#include "pp_wave.h"                     /* (LOAF BREAKER: PRESS PLAY's picture, tools/make_pp_wave.py) */

/* the platform's own screens' faces (APP_SYS_TEXT, device/sys_text.c): the body FONT_XS, a heading FONT_B, the big
 * one FONT_B doubled (the device's: the simulator draws none of them) */
#ifndef PLAT_HOST
static int32_t app_sys_h(int face)
{
    return face == SYS_BIG ? 2 * (int32_t)FONT_B.h : face == SYS_B ? FONT_B.h : FONT_XS.h;
}
static int32_t app_sys_w(int face, const char *s)
{
    return face == SYS_BIG ? text2_w(&FONT_B, s) : text_w(face == SYS_B ? &FONT_B : &FONT_XS, s);
}
static void app_sys_text(int32_t x, int32_t y, int face, const char *s, uint16_t c)
{
    if (face == SYS_BIG)
        cv_text2(x, y, &FONT_B, s, c);
    else
        cv_text(x, y, face == SYS_B ? &FONT_B : &FONT_XS, s, c);
}
#endif

/* the version, as the screens show it: "V0.7" (a release), "DEV" (any other build) */
static void version_text(char *t)
{
    t[0] = 0;                            /* (GLOUPI BREAKS: the number alone, no "V") */
    text_cat(t, CH_VERSION);
}


/* GLOUPI BREAKS: a grey picture (tools/make_egg.py: a byte a run, bits 0-3 the grey, 4-7 the length less one) at
 * x0, y0 on the screen, w x h, in strips of 60 rows, each the screen's width (its sides black) */
static int32_t gl_amt;                   /* LOAF BREAKER TEST: the start-up glitch: how far rows jump (0: none), its seed */
static uint32_t gl_seed;
static int32_t gl_band = -1;             /* (LOAF BREAKER: VHS: the tracking band's top row, -1 none) */
static int32_t gl_shift(int32_t row)     /* a band of rows: shifted, or not (a third of the bands) */
{
    uint32_t h = ((uint32_t)row / 5u + gl_seed) * 2654435761u;
    if (!gl_amt || (h >> 28) % 3u)
        return 0;
    return (int32_t)((h >> 8) % (uint32_t)(2 * gl_amt + 1)) - gl_amt;
}
#if CH_LOGO
#if LB_BREAK
#define SPLASH_LOGO_ROW 162           /* (BREAK's: LOAF BREAKER and BREAK, 66 rows: the start screen's 116..189) */
#else
#define SPLASH_LOGO_ROW 164           /* (the splash's first row of its lettering, LOAF BREAKER, under the face) */
#endif
static void grey_draw(const uint16_t *pal, int32_t w, int32_t h, int32_t x0,
                      int32_t y0, int32_t r0)   /* (rows r0.. at y0: 29 Nov 2026, the start screen's lettering the
                                          * splash's own, its last rows: title_data.h's 6.2 KB gone; 5 Dec 2026 each
                                          * pixel range coded from its neighbours, SPLASH_AC: 5.2 KB, 8.7 KB Huffman
                                          * coded, 12.7 KB as RLE; decoded once a drawing, 2.9 KB of stack) */
{
    uint16_t pr[AC_CTX];
    uint8_t rw[2][SPLASH_W];
    ac_t a;
    int32_t r, sh, y = 0;
    ac_open(&a, pr, SPLASH_AC, sizeof SPLASH_AC);
    for (r = r0; r < h; r += sh) {
        sh = h - r < 60 ? h - r : 60;
        cv_begin(240, (uint32_t)sh, C_BLACK);
        for (; y < r + sh; y++) {
            uint8_t *cur = rw[y & 1], *up = rw[(y & 1) ^ 1];
            int32_t x, x1;
            uint32_t left = 0u;
            for (x = 0; x < w; x++)
                cur[x] = (uint8_t)(left = ac_grey(&a, pr, left, y ? up[x] : 0u));
            if (y < r)
                continue;
            for (x = 0; x < w; x = x1) {     /* (drawn as runs of one grey) */
                uint32_t c = cur[x];
                for (x1 = x + 1; x1 < w && cur[x1] == c; x1++)
                    ;
                if (c) {
                    int32_t g = gl_shift(y);   /* (the glitch: the band shifted, its light greyed) */
                    cv_rect(x0 + x + g, y - r, x1 - x, 1, g ? (g & 1 ? RGB(150, 150, 156) : pal[c]) : pal[c]);
                }
            }
        }
        if (gl_amt) {                    /* (LOAF BREAKER: VHS: the tracking band rolling down, a smear of grey
                                          * noise, the row above it dark; specks here and there) */
            int32_t k;
            for (k = 0; k < sh; k++) {
                int32_t row = r + k, in = row >= gl_band && row < gl_band + 7;
                uint32_t hsh = ((uint32_t)row * 2246822519u) ^ (gl_seed * 3266489917u), m;
                if (row == gl_band - 1)
                    cv_rect(0, k, 240, 1, C_BLACK);
                for (m = 0; m < (in ? 26u : 2u); m++) {
                    uint32_t q = (hsh += 0x9E3779B9u) * 2654435761u, lv = 90u + (q >> 25);
                    cv_rect((int32_t)((q >> 8) % 240u), k, in ? 2 + (int32_t)((q >> 4) & 7u) : 1, 1,
                            RGB(lv, lv, lv + 6u));
                }
            }
        }
        cv_blit(0, (uint32_t)(y0 + r - r0));
    }
}
#endif



#if !CH_LOGO
static void txt_logo(uint32_t y)         /* (the CUSTOM: no picture, its name in words, LOAF BREAKER and CUSTOM) */
{
    cv_begin(240, 44, C_BLACK);         /* (CUSTOM over LOAF, BREAKER under it: 76 rows) */
    cv_text((240 - text_w(&FONT_T, "CUSTOM")) / 2, 0, &FONT_T, "CUSTOM", C_AMB);
    cv_text2((240 - 2 * text_w(&FONT_B, "LOAF")) / 2, 10, &FONT_B, "LOAF", C_HI);
    cv_blit(0, y);
    cv_begin(240, 32, C_BLACK);
    cv_text2((240 - 2 * text_w(&FONT_B, "BREAKER")) / 2, 0, &FONT_B, "BREAKER", C_HI);
    cv_blit(0, y + 44u);
}
#endif

/* fm1-base's first screen at power-on, while the breaks are decoded (APP_SPLASH): the mark and the name (LOAF
 * BREAKER: its picture, nearly the whole screen, the version at the top right; held 1.5 s, app_frame) */
static uint32_t splash_t;                /* when it was drawn (0: gone) */
static void splash_glitch(uint32_t age)  /* LOAF BREAKER TEST: the start-up picture, its rows jumping, settling by 700 ms */
{
#if CH_LOGO
    gl_amt = age < 700u ? (int32_t)((700u - age) * 24u / 700u) + 1 : 0;
    gl_seed = age / 40u;
    sfx_splash_d = (uint8_t)(2 + gl_amt / 4);   /* (LOAF BREAKER: its red off, the more as it jumps) */
    gl_band = age < 700u ? (int32_t)(age * (uint32_t)SPLASH_H / 560u) - 8 : -1;   /* (rolling down the picture) */
    grey_draw(SPLASH_PAL, SPLASH_W, SPLASH_H, (240 - SPLASH_W) / 2, 240 - SPLASH_H, 0);
    gl_amt = 0;
    gl_band = -1;
    sfx_splash_d = 0u;
#else
    (void)age;
#endif
}
void app_splash(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
#if CH_LOGO
    sfx_splash_d = 2u;                   /* (LOAF BREAKER: the picture's red two pixels off) */
    grey_draw(SPLASH_PAL, SPLASH_W, SPLASH_H, (240 - SPLASH_W) / 2, 240 - SPLASH_H, 0);
    sfx_splash_d = 0u;
    {
        char t[24];                     /* (a TEST's "0.268 TEST 12" too) */
        version_text(t);
        cv_begin(240, 240 - SPLASH_H, C_BLACK);
        cv_text(234 - text_w(&FONT_T, t), 1, &FONT_T, t, C_GRAY);
        cv_blit(0, 0);
    }
    splash_t = plat_ms() | 1u;
#else
    txt_logo(84);
    {
        char t[24];
        version_text(t);
        cv_begin(240, 20, C_BLACK);
        cv_text((240 - text_w(&FONT_T, t)) / 2, 2, &FONT_T, t, C_GRAY);
        cv_blit(0, 210);
    }
#endif
}

static void intro_draw(uint32_t now)
{
    uint32_t shown = (now - ui.intro_t0) / INTRO_STEP + 1u;
    char t[32];
    if (shown > 16u)
        shown = 16u;
    if (!ui.intro_drawn)                 /* GLOUPI BREAKS: the splash's picture away first (this screen draws in bands) */
        lcd_fill(0, 0, 240, 240, C_BLACK);
    if (shown != ui.intro_drawn) {       /* LOAF BREAKER: a bar of APACHE with the kick on 1 and 9 through SUB DRIVE,
                                          * as the CDJ view draws it (pp_wave.h: the lows red, the mids green, the highs
                                          * blue), across the screen, nearly as tall as it goes, coming in a step at a
                                          * time, clean of the screen effects */
        uint32_t x, band;
        ui.intro_drawn = (uint8_t)shown;
        for (band = 0; band < 2u; band++) {   /* (y 38..110, two bands of 36 about y 74) */
            cv_begin(240, 36, C_BLACK);
            for (x = 0; x < shown * 15u && x < 240u; x++) {
                const uint8_t *v = PP_WAVE[x];
                int32_t h = v[2];
                if (h)
                    cv_rect((int32_t)x, 36 - (int32_t)band * 36 - h, 1, 2 * h + 1, (uint16_t)(v[0] << 8 | v[1]));
            }
            sfx_splash_d = 255u;         /* (no screen effect on it: its colours clean) */
            cv_blit(0, 38u + band * 36u);
            sfx_splash_d = 0u;
        }
    }
    if (ui.redraw & RG_HEAD) {
        const brk_break_t *b = brk_get_break();
        cv_begin(240, 20, C_BLACK);      /* the version, at the top */
        version_text(t);
        cv_text((240 - text_w(&FONT_T, t)) / 2, 2, &FONT_T, t, C_GRAY);
        cv_blit(0, 16);
#if CH_LOGO                              /* LOAF BREAKER: its lettering */
        grey_draw(SPLASH_PAL, SPLASH_W, SPLASH_H, (240 - SPLASH_W) / 2, 116,
                  SPLASH_LOGO_ROW);      /* (the splash's lettering, its last rows) */
#else
        txt_logo(112);
#endif
        cv_begin(240, 50, C_BLACK);
        t[0] = 0;
        text_cat(t, LB_NOBRK ? hdr_brk_name() : b ? b->name : "");   /* (LOAF KICKER: the kick, its break unheard) */
        cv_text((240 - text_w(&FONT_XS, t)) / 2, 2, &FONT_XS, t, C_GRAY);
        cv_text((240 - text_w(&FONT_T, "PRESS PLAY")) / 2, 20, &FONT_T, "PRESS PLAY", C_AMB);
        cv_text((240 - text_w(&FONT_T, "BY FLEXOR - BASED ON CHOPPAH")) / 2, 36, &FONT_T,   /* (0.268, FLEXOR: his
                                          * own firmware now, CHOPPAH credited) */
                "BY FLEXOR - BASED ON CHOPPAH", C_DIM);
        cv_blit(0, 190);
        ui.redraw = 0u;
    }
}

/* the start screen's lights: a comet runs through the buttons as the break drops in (OCT- and OCT+, the top row left
 * to right, the bottom row back), a tail of mid-lit buttons behind it and the ones it passed glowing; then all flash
 * as the mark completes, and PLAY blinks green with PRESS PLAY. Returns 0 once the start screen is over */
/* the buttons' comet's way round: OCT- and OCT+, the top row left to right, the bottom row back (the demo's too) */
static const uint8_t PATH[NB] = {B_OCTDN, B_OCTUP, B_FX, B_SEL, B_ENV, B_LFO, B_EDIT, B_GLO,
                                 B_REC, B_PLAY, B_SEQ, B_ARP, B_SAVE, B_HOME};
static int intro_leds(uint32_t now)
{
    uint32_t t = now - ui.intro_t0, run = 16u * INTRO_STEP, b = 0u, mid = 0u, dim = 0u, i;
    if (!ui.intro)
        return 0;
    if (t < run) {                       /* the comet */
        uint32_t head = t * (NB + 2u) / run;   /* (+2: its tail runs out too) */
        for (i = 0; i < NB; i++)
            if (i == head)
                b |= 1u << PATH[i];
            else if (i + 2u >= head && i < head)
                mid |= 1u << PATH[i];
            else if (i < head)
                dim |= 1u << PATH[i];
    } else if (t < run + 160u)           /* the mark complete: all flash */
        b = ((1u << NB) - 1u) | LED_PLAY_GREEN;
    else {                               /* PRESS PLAY: PLAY blinks green, the rest glow */
        dim = ((1u << NB) - 1u) & ~(1u << B_PLAY);
        if ((t - run - 160u) % 500u < 250u)
            b = LED_PLAY_GREEN;
    }
    plat_lights(b, 0u, dim, 0u, 1);
    plat_lights_mid(mid, 0u);
    return 1;
}

static void intro_end(void)
{
    ui.intro = 0u;
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.redraw = RG_ALL;
}

/* the header's level meter: what leaves, left and right, -48..0 dBFS in 18 steps of 2.7 dB; amber from -8 dB, the
 * top white near full scale */
static void draw_meter(void)
{
    float lv[2];
    uint32_t c;
    int32_t h;
    lv[0] = meter_l;
    lv[1] = meter_r;
    cv_begin(8, 20, C_BLACK);
    for (c = 0; c < 2u; c++) {
        for (h = 0; h < 18; h++)         /* the steps it is above: -48 dB + 2.67 dB each (2^(dB / 6.02)) */
            if (lv[c] < brk_exp2f(((float)h * (48.0f / 18.0f) - 48.0f) * (1.0f / 6.0206f)))
                break;
        cv_rect((int32_t)c * 4, 1, 3, 18, C_BLOCK);
        if (h)
            cv_rect((int32_t)c * 4, 19 - h, 3, h, h >= 18 ? C_WHITE : h >= 15 ? C_AMB : C_HI);
    }
    cv_blit(ui.meter_x, 4);
}

/* the header: the break and the tempo, a play / stop mark; or a message for a moment */
/* the battery (CHOPPAH 1.0's, plat_battery): three bars from the foot, red at one or none, a USB host powering the
 * FM-1 shows a bolt instead. 9 wide, rows 4..20 (the header's canvas); -1 (not read yet): nothing */
#define BATT_W 9                         /* the body's width (the nub 3 wide on top of it) */
#define BATT_LOW RGB(255, 104, 72)       /* one bar or none: red */
static void draw_batt(int32_t x, int b)
{
    uint16_t c = b >= 0 && b <= 1 ? BATT_LOW : C_DIM;
    int32_t i;
    if (b < 0)
        return;
    cv_rect(x + 3, 4, 3, 2, c);           /* the nub */
    cv_rect(x, 6, BATT_W, 14, c);         /* the body's frame */
    cv_rect(x + 1, 7, BATT_W - 2, 12, C_BLACK);
    if (b == 4) {                        /* a USB host powers the FM-1: a bolt */
        cv_line(x + 5, 7, x + 2, 12, C_HI);
        cv_line(x + 2, 12, x + 6, 12, C_HI);
        cv_line(x + 6, 12, x + 3, 18, C_HI);
        return;
    }
    for (i = 0; i < b && i < 3; i++)      /* the bars from the foot up */
        cv_rect(x + 2, 15 - i * 4, BATT_W - 4, 3, b <= 1 ? BATT_LOW : C_HI);
}

static void draw_head(const brk_status_t *st, const brk_break_t *b, uint32_t now)
{
    char t[24];
    cv_begin(240, 28, C_BLACK);
    ui.meter_x = 0;
    if (now < ui.msg_until) {            /* (15 Dec 2026, FLEXOR: "bien cadré": never under the battery, x 220: FONT_B,
                                          * else FONT_XS, else on two lines as head_say's) */
        if (text_w(&FONT_B, ui.msg[0]) + 8 + text_w(&FONT_B, ui.msg[1]) <= 212) {
            int32_t x = cv_text(8, 6, &FONT_B, ui.msg[0], C_WHITE);
            cv_text(x + 8, 6, &FONT_B, ui.msg[1], C_HI);
        } else if (text_w(&FONT_XS, ui.msg[0]) + 6 + text_w(&FONT_XS, ui.msg[1]) <= 212) {
            int32_t x = cv_text(8, 7, &FONT_XS, ui.msg[0], C_WHITE);
            cv_text(x + 6, 7, &FONT_XS, ui.msg[1], C_HI);
        } else {
            text_in(6, 1, 214, 12, ui.msg[0], C_WHITE, 0, 1);
            text_in(6, 13, 214, 12, ui.msg[1], C_HI, 0, 1);
        }
    } else if (tut_head()) {             /* (the TUTORIAL's step) */
    } else if (now < head_until) {       /* (head_say: two small lines) */
        text_in(6, 0, 214, 13, head_l[0], C_AMB, 1, 1);
        if (head_l[1][0])
            text_in(6, 12, 214, 14, head_l[1], C_WHITE, 1, 1);
    } else {
        if (st->playing) {               /* a play triangle, or a stop square */
            int32_t r;
            for (r = 0; r < 6; r++)
                cv_rect(8 + r, 8 + r, 1, 13 - 2 * r, C_HI);
        } else
            cv_rect(8, 9, 10, 10, C_DIM);
        char tp[12];
        tenths_text(set.tempo_x10, tp);
        ui.meter_x = (int16_t)(218 - text_w(&FONT_B, tp) - text_w(&FONT_T, "BPM") - 12);   /* the level meter, left of BPM */
        {                                /* the break, the pattern (> one queued), BRK SEQ's, T1, REC: all left of the meter, 3 px clear of it */
            const char *bn = LB_NOBRK ? hdr_brk_name() : !b ? "NO BREAK" : brk_pick >= 0 ? break_name((uint32_t)brk_pick) : hdr_brk_name();
            int32_t x, g, end = ui.meter_x - 3 - (ui.rec ? 5 + text_w(&FONT_T, "REC") : 0) -
                             (!LB_CUSTOM && !MS_NOTRK && ui.trk_on ? 5 + text_w(&FONT_T, "T8") : 0);
            t[0] = 0;
            if ((!MS_NOCHAIN && ch_run >= 0) || (!MS_NOCHAIN && ch_pend >= 0)) {   /* (8 Dec 2026: the chain playing, or picked: "C1 P3", "C2>") */
                chain_name(t, 0, (uint32_t)((!MS_NOCHAIN && ch_pend >= 0) ? ch_pend : ch_run));
                text_cat(t, (!MS_NOCHAIN && ch_pend >= 0) ? ">" : " ");
            }
            if (ch_pend < 0) {
                uint32_t n = text_n(t);
                t[n] = 'P';
                int_text((int32_t)pat_cur() + 1, t + n + 1);
                if (pat_next >= 0)
                    text_cat(t, ">");
            }
            g = 24 + text_w(&FONT_B, bn) + 6 + text_w(&FONT_T, t) + (poly_heard() ? 8 + text_w(&FONT_T, PL_CHIP) : 0) <= end ? 6 : 4;   /* (24 Dec 2026: a long name in FONT_XS, the number and REC whole:
                                          * they went under the meter, "P" for P1 beside TOAFIRE+BANGPHS) */
            x = cv_text(24, g == 6 ? 6 : 7, g == 6 ? &FONT_B : &FONT_XS, bn, brk_pick >= 0 ? C_GRAY : brk_next >= 0 ? C_AMB : C_WHITE);   /* (amber:
                                          * still to come; grey: browsed, 9 Dec 2026) */
            x = cv_text(x + g, 10, &FONT_T, t, pat_next >= 0 || (!MS_NOCHAIN && ch_pend >= 0) ? C_AMB : C_GRAY);
            if (!NOVICE && !LB_NOBRK) {    /* (7 Dec 2026, FLEXOR: "à côté de P1 ... BP avec le nom du pattern de break
                                          * ... pas en mode débutant": BRK SEQ's pattern behind it, BPn or the preset's
                                          * name, dim while off or empty, amber with > when one is asked; cut to the
                                          * room left: a ready one's letters; BPn whole or not at all, "BP1" isn't BP12; THE BREAK says BREAK) */
                char nm[24];
                if (poly_heard() && x + g + 4 + text_w(&FONT_T, PL_CHIP) <= end) {   /* (26 Dec 2026, FLEXOR: "un moyen de savoir qu'il y a un pattern
                                          * de break allumé": a lit chip before its name) */
                    int32_t cw = text_w(&FONT_T, PL_CHIP) + 4;
                    cv_rect(x + g - 1, 8, cw, 12, C_HI);
                    text_in(x + g - 1, 8, cw, 12, PL_CHIP, C_BLACK, 1, 0);
                    x += cw + 1;
                }
                int32_t room = end - (x + g - 1);
                uint32_t n, c = pl_next != PL_SAME ? pl_next : pl_in();
                nm[0] = 0;
                if ((!MS_NOCHAIN && !MS_NOBCH && bch_run >= 0) || (!MS_NOCHAIN && !MS_NOBCH && bch_pend >= 0)) {   /* (8 Dec 2026: the BRK CHAIN: "B1 BP3") */
                    chain_name(nm, 1, (uint32_t)((!MS_NOCHAIN && !MS_NOBCH && bch_pend >= 0) ? bch_pend : bch_run));
                    text_cat(nm, " ");
                }
                n = text_n(nm);
                pl_name(c, nm + n);
                if (pl_next != PL_SAME)
                    text_cat(nm, ">");
                if (text_w(&FONT_T, nm) > room && (c == PL_THEBREAK || c % PL_WHEEL < PL_PATS)) {
                    nm[n] = 0;
                    if (c == PL_THEBREAK && text_w(&FONT_T, "BREAK>") <= room)
                        text_cat(nm, pl_next != PL_SAME ? "BREAK>" : "BREAK");
                }
                for (n = 0u; nm[n]; n++)
                    ;
                while (n > 2u && text_w(&FONT_T, nm) > room)
                    nm[--n] = 0;
                if (n && text_w(&FONT_T, nm) <= room)
                    x = cv_text(x + g - 1, 10, &FONT_T, nm, pl_next != PL_SAME ? C_AMB : poly_heard() ? C_GRAY : C_DIM);
            }
            if (!LB_CUSTOM && !MS_NOTRK && ui.trk_on) {   /* LOAF BREAKER: a track playing: "T1" */
                t[0] = 'T';
                int_text((int32_t)set.trk + 1, t + 1);
                x = cv_text(x + 5, 10, &FONT_T, t, C_HI);
            }
            if (ui.rec)
                cv_text(x + 5, 10, &FONT_T, "REC", C_AMB);
        }
        cv_text(222 - text_w(&FONT_B, tp), 6, &FONT_B, tp,   /* (LOAF BREAKER: 10 left, the battery's room; TEST: white
                                          * on each beat) */
                st->playing && st->bar16 >= 0 && !(st->bar16 & 3) ? C_WHITE : C_HI);
        cv_text(218 - text_w(&FONT_B, tp) - text_w(&FONT_T, ext_active() ? "EXT" : "BPM"), 10, &FONT_T,
                ext_active() ? "EXT" : "BPM", ext_active() ? C_AMB : C_GRAY);
    }
    draw_batt(229, plat_battery());      /* LOAF BREAKER: the battery (CHOPPAH 1.0's), always at the right end */
    cv_rect(0, 27, 240, 1, now - ui.kick_t < 90u ? C_HI : C_LINE);   /* (TEST: lit on each kick) */
    if (st->playing && st->bar16 >= 0)   /* (TEST: the bar's beats, four ticks under the header, the one now lit) */
        cv_rect(2 + (st->bar16 >> 2) * 60, 26, 56, 1, C_GRAY);
    cv_blit(0, 0);
}

/* the whole break: its waveform, the slice markers, the slice sounding lit, the playhead (44 rows, under the tab
 * bar) */
static void chain_bands(void);
static void draw_wave(const brk_status_t *st, const brk_break_t *b)
{
    uint32_t i;
    int32_t H = pg_lay() & LY_W20 ? 20 : 44, M = H / 2;   /* (1 Dec 2026, FLEXOR: "réduire un petit peu la waveform du break en
                                          * haut pour le séquenceur de break": 20 rows there, the grid under it) */
    if (ui.page == PG_HOME && ON_HKICK && kkv_view())
        return;                          /* (19 Dec 2026: KICKS's TOP and SCROLL views draw the strip themselves,
                                          * cdj.c draw_kkscroll) */
    cv_begin(240, (uint32_t)H, C_BLACK);
#if LB_NOBRK                             /* (LOAF KICKER: no break: the strip is what leaves the mix, the kicks and drums,
                                          * the last bar scrolling in from the right as HOME's CDJ view, a column a 15th
                                          * of a 16th; the beats ticked, the bar's first lit) */
    (void)b;
    (void)i;
    {
        uint32_t w = scope_w, x;
        int32_t s16 = st->bar16 >= 0 ? st->bar16 : 0, k;
        float spx = 15.0f, ph = st->playing ? st->phase : 0.0f;
        for (x = 0; x < 240u; x++) {
            uint32_t back = 239u - x, m;
            const uint8_t *v;
            int32_t h;
            if (back >= w || back >= SCOPE_N)
                continue;
            v = scope[(w - 1u - back) % SCOPE_N];
            h = (int32_t)((uint32_t)v[3] * (uint32_t)(M - 1) / 255u);
            m = v[0] > v[1] ? v[0] : v[1];
            if (v[2] > m)
                m = v[2];
            if (!m || !h)
                continue;
            if (strip_style() == SS_GREY)
                cv_rect((int32_t)x, M - h, 1, 2 * h + 1, C_GRAY);
            else
                wave_col((int32_t)x, M, h, v[0], v[1], v[2], 110u + (uint32_t)v[3] * 145u / 255u, ws_style(), 0);
        }
        for (k = 0; k < 5; k++) {        /* the beats back from now */
            int32_t at = s16 - s16 % 4 - 4 * k, xb = 239 - (int32_t)((float)(s16 % 4 + 4 * k) * spx + ph * spx);
            if (xb < 0)
                break;
            cv_rect(xb, 0, 1, 4, ((at % 16) + 16) % 16 ? C_GRAY : C_HI);
            cv_rect(xb, H - 4, 1, 4, ((at % 16) + 16) % 16 ? C_GRAY : C_HI);
        }
        cv_rect(238, 0, 2, H, C_WHITE);  /* the playhead, at the edge */
    }
    cv_blit(0, 44);
    return;
#endif
    if (b && b->len) {
        int32_t lit_a = -1, lit_z = -1;
        if (st->slice >= 0) {
            lit_a = (int32_t)(b->slice[st->slice] * 240u / b->len);
            lit_z = (int32_t)(b->slice[st->slice + 1] * 240u / b->len);
            cv_rect(lit_a, 1, lit_z - lit_a, H - 2, C_BLOCK);
            if (set.gate && set.gate < 100u && st->key < 0)   /* gated: only the part that sounds lit */
                lit_z = lit_a + ((lit_z - lit_a) * (int32_t)set.gate + 99) / 100;
        }
        if (strip_style() == SS_GREY)    /* (GREY: as it always was, the peaks) */
            for (i = 0; i < 240u; i++) {
                int32_t h = wave_px[i] * 5 * H / 264;
                cv_rect((int32_t)i, M - h, 1, 2 * h + 1, (int32_t)i >= lit_a && (int32_t)i < lit_z ? C_HI : C_DIM);
            }
        else {                           /* (0.9.70, FLEXOR: in colour, by its level as heard; the beats behind, the
                                          * bar's first brighter; out of the slice sounding a little darker) */
            uint32_t nb = (b->bars ? b->bars : 2u) * 4u, k;
            for (k = 1u; k < nb; k++)
                cv_rect((int32_t)(k * 240u / nb), H / 7, 1, H - H / 7, k % 4u ? C_LINE : C_DIM);
            for (i = 0; i < 240u; i++)
                wave_col((int32_t)i, M, H == 44 ? wave_b[i][0] : wave_b[i][0] * H / 44, wave_b[i][1], wave_b[i][2], wave_b[i][3],
                         (int32_t)i >= lit_a && (int32_t)i < lit_z ? 255u : 185u, SS_WS[strip_style()], 0);
        }
        for (i = 1; i < b->nslices; i++)
            cv_rect((int32_t)(b->slice[i] * 240u / b->len), 0, 1, H / 9, C_GRAY);
        if (st->slice >= 0)
            cv_rect((int32_t)((uint32_t)st->pos * 240u / b->len), 0, 1, H, C_WHITE);
    }
    if (!MS_NOCHAIN && !MS_NOBANDS && HOME_PG(ui.page))
        chain_bands();
    cv_blit(0, 44);
}
static void chain_bands(void)
{
    {                                    /* (15 Dec 2026, FLEXOR: "juste en dessous des onglets du haut dans le menu Home
                                          * ... des carrés qui soient au nombre de 8 ... qui suivent le nombre de patterns
                                          * sur lesquels je suis", as the bar's beats under the header): the chain playing,
                                          * a band a place over the wave's top, the one playing lit, the places a drop
                                          * lands on (its first and its half) brighter, the one a drop goes to blinking */
        uint8_t rows[8];
        int32_t at;
        uint32_t n = chain_rows(rows, &at), i;
        if (!TRK_ON)
            for (i = 0; i < n; i++) {
                int32_t x = 2 + (int32_t)(i * 240u / n);
                uint16_t c = ch_drow == (int8_t)(rows[i] + (chain_brk() ? 8u : 0u)) && (int32_t)i != at ? (plat_ms() >> 8 & 1u ? C_WHITE : C_GRAY)
                           : (int32_t)i == at ? C_HI : chain_landing(i, n) ? C_GRAY : C_DIM;
                cv_rect(x, 0, (int32_t)(240u / n) - 4, 2, c);
            }
    }
}

/* (18 Dec 2026, a TEST, issue #10) HOME › KICKS: the sixteen white keys as tiles where the slices are, each its rhythm
 * in sixteen dots (the triplets twelve, three a row), the 16th playing white; the key held (LATCH: latched) framed white; 16 a kick by hand; K2 OFF:
 * dimmed, the keys the slices. hk_tile one tile, 28 x 50 at x of the canvas (19 Dec 2026: SCROLL's key playing too) */
LC_NOINLINE static void hk_tile(uint32_t k, int32_t x, uint32_t keys, int32_t now)   /* (noinline: the checker names it) */
{
    uint32_t j;
    char t[4];
    int32_t held = kk_lat && k < 15u ? (int32_t)k == kr_lat : (int32_t)((keys >> WK[k]) & 1u);   /* (LATCH: the latched) */
    uint32_t co = 0u;                    /* (CHAIN: its place in the chain, 1..4, 0 out of it) */
    int on;
    if (kk_mode == 4u) {                 /* (18 Dec 2026, CHAIN: its keys framed, the one playing lit, blinking) */
        for (j = 0; j < kk_cn; j++)
            if (kk_chn[j] == (int8_t)k)
                co = j + 1u;
        held = co != 0u;
        on = co && kick_rcn && co - 1u == kick_rci % kick_rcn && (plat_ms() / 250u & 1u);
    } else
        on = kk_mode && held;
    int mark = kk_mode == 1u && !(k & 1u);   /* (26 Dec 2026, FLEXOR: the lit white keys' tiles a little lighter, kk_lights' 1 3 .. 15) */
    uint16_t ground = on ? C_BLOCK_HI : mark ? C_LINE : C_BLOCK;
    cv_rect(x, 0, 28, 50, held ? C_WHITE : ground);
    if (held)
        cv_rect(x + 2, 2, 24, 46, ground);
    if (k == 15u) {                      /* (a kick by hand: its shape) */
        for (j = 0; j < 22u; j++) {
            int32_t h = (int32_t)(30u - j * 30u / 24u);
            cv_rect(x + 3 + (int32_t)j, 18 - h / 2, 1, h, !kk_mode ? C_LINE : on ? C_BLACK : C_HI);
        }
    } else                               /* (18 Dec 2026: the bank played, SEQ › KICK KEYS) */
        kr_dots(x + 3, 4, 7, k, on, on ? now : -1, kk_mode ? C_HI : C_GRAY, mark ? C_BLOCK : C_LINE);
    int_text((int32_t)k + 1, t);
    text_in(x + 2, 31, co ? 13 : 24, 16, t, on ? C_BLACK : kk_mode ? C_AMB : C_LINE, 0, 1);
    if (co) {                            /* (its place in the chain, boxed at the right) */
        char c2[2] = {(char)('0' + co), 0};
        cv_rect(x + 14, 33, 10, 13, on ? C_BLACK : C_WHITE);
        text_in(x + 14, 33, 10, 13, c2, on ? C_WHITE : C_BLACK, 0, 0);
    }
}
static int32_t kk_now(const brk_status_t *st) { return st->playing && st->bar64 >= 0 ? st->bar64 & 15 : -1; }
LC_NOINLINE static void draw_kkeys(const brk_status_t *st, uint32_t keys)   /* (noinline: the checker names it) */
{
    uint32_t row, k;
    for (row = 0; row < 2u; row++) {
        cv_begin(240, 52, C_BLACK);
        for (k = row * 8u; k < row * 8u + 8u; k++)
            hk_tile(k, 1 + (int32_t)(k % 8u) * 30, keys, kk_now(st));
        cv_blit(0, 88u + row * 52u);
    }
}
static void draw_blocks(const brk_status_t *st, uint32_t keys)
{
    uint32_t row, k, c;
    char t[4];
    for (row = 0; row < 2u; row++) {
        cv_begin(240, 52, C_BLACK);
        for (k = row * 8u; k < row * 8u + 8u; k++) {
            int32_t x = 1 + (int32_t)(k % 8u) * 30, held = (keys >> WK[k]) & 1u;
            int on = ui.rec && !st->playing ? k == rec_step % 16u   /* LOAF BREAKER: REC stopped, the step the
                                          * next key writes (its half: REC STEP's popup) */
                                            : st->slice == (int32_t)k, have = k < blk_n;
            uint16_t ground = on ? C_BLOCK_HI : C_BLOCK, ink = on ? C_BLACK : have ? C_GRAY : C_LINE;
            cv_rect(x, 0, 28, 50, held ? C_WHITE : ground);
            if (held)
                cv_rect(x + 2, 2, 24, 46, ground);
            if (have) {
                /* (15 Dec 2026, FLEXOR: "les cases du break soient aussi avec la waveform couleur comme la petite waveform
                 * du haut"): each column in the strip's colours (SYSTEM › DISPLAY's PRESETS; GREY as before), from
                 * wave_b's columns of the slice's span, as ROLL VIEW's COLOR */
                const brk_break_t *bw = brk_get_break();
                uint32_t ss = strip_style(), wa = 0u, wz = 1u;
                int col = ss != SS_GREY && bw && bw->len && k < BRK_MAX_SLICES;
                if (col) {
                    wa = bw->slice[k] * 240u / bw->len;
                    wz = bw->slice[k + 1u] * 240u / bw->len;
                    if (wz <= wa)
                        wz = wa + 1u;
                }
                for (c = 0; c < BLK_W - 4u; c++) {   /* the slice's shape, 22 columns of its 26, lower: the role's letter above */
                    int32_t h = blk_px[k][c * BLK_W / (BLK_W - 4u)] * 9 / 10;
                    uint32_t w = wa + (wz - wa) * c / (BLK_W - 4u);
                    if (w > 239u)
                        w = 239u;
                    if (col && h > 0 && (wave_b[w][1] | wave_b[w][2] | wave_b[w][3]))
                        wave_col(x + 3 + (int32_t)c, 24, h / 2, wave_b[w][1], wave_b[w][2], wave_b[w][3], on ? 255u : 215u,
                                 SS_WS[ss], 0);
                    else
                        cv_rect(x + 3 + (int32_t)c, 24 - h / 2, 1, h + 1, ink);
                }
            }
            if (have) {                  /* (29 Nov 2026, FLEXOR, as CHOPPAH's: the slice's role heard, K S H P, top
                                          * left: brk_auto_roles, the Slice Map CHAOS uses) */
                const brk_break_t *bb = brk_get_break();
                uint32_t r = bb && k < BRK_MAX_SLICES ? bb->roles[k] : 0u;
                const char *rl = r & 1u << BRK_ROLE_KICK ? "K" : r & 1u << BRK_ROLE_SNARE ? "S" :
                                 r & 1u << BRK_ROLE_HAT ? "H" : r & 1u << BRK_ROLE_PERC ? "P" : "";
                if (rl[0])               /* (white, as at first, the shape lower so they never meet: FLEXOR "pas fan
                                          * des couleurs") */
                    cv_text(x + 3, 0, &FONT_XS, rl, on ? C_BLACK : C_WHITE);   /* (15 Dec 2026: a pixel up, clear of
                                          * the shape) */
            }
            int_text((int32_t)k + 1, t);
            cv_text(x + 3, 35, &FONT_T, t, on ? C_BLACK : have ? C_AMB : C_LINE);
            if (have && key_custom((int)k))  /* a loop of its own: a dot */
                cv_rect(x + 21, 39, 4, 4, on ? C_BLACK : C_HI);
            if (have && slx_own((int)k))   /* an effect or a level of its own: its tag, top right (keys.c), a pixel clear of a held key's frame */
                cv_text(x + 12, 0, &FONT_XS, set.slx[k].type && set.slx[k].type < BRK_SLX ? SLX_TAG[set.slx[k].type] : "LV", on ? C_BLACK : C_HI);
        }
        cv_blit(0, 88u + row * 52u);
    }
}
