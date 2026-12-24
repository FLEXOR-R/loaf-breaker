/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the GLOBAL page: MIDI clock, Bluetooth MIDI, pitch, snap, RESET ALL. (Part of app.c's unity: included
 * there in order.) */

static void reset_all(void);             /* (reset.c) */
static void bk_release_all(void);        /* (ovl.c: whatever a black key had on lets go) */
/* the GLOBAL page's knobs: clock in, clock out, Bluetooth, where MIDI goes */
static uint8_t *sfx_knob(int i)          /* LOAF BREAKER: GLO EFFECTS' K1-K4: AMOUNT, on a KICK, at the DROP, LENGTH */
{
    return i == 0 ? &set.scrfx : i == 1 ? &set.sfx_kick : i == 2 ? &set.sfx_drop : &set.sfx_len;
}
static void sfx_toggle(uint32_t e, int on)   /* LOAF BREAKER: GLO EFFECTS: effect e (SFX_*) on (1), off (0), or turned
                                          * over (-1) */
{
    uint8_t b = (uint8_t)(1u << (e - 1u));
    set.sfx_on = (uint8_t)(on < 0 ? set.sfx_on ^ b : on ? set.sfx_on | b : set.sfx_on & ~b);
    ui.sfx_cur = (uint8_t)e;
    changed();
    app_say(SFX_NAME[e], set.sfx_on & b ? "ON" : "OFF");
    ui.redraw = RG_ALL;
}
/* LOAF BREAKER (0.201, the pages by domain): two parts of this page's code are shown elsewhere: GP_BREAK, the break's
 * PITCH, GRAIN, SNAP and LEVEL, is SOUNDS' BREAK (SEL + EDIT); GP_FILL, SWING and FILL, is PATTERN's GROOVE (SEQ's
 * ALGORITHM past KEYS, SEL + ARP). SYSTEM (GLO) itself: MIDI, SETUP, EFFECTS, FX SET, RESET */
#define GP_BREAK 1u
#define GP_FILL (MS_NOGRV ? 0xFFFFu : 6u)
#define GP_LIGHTS 7u                     /* (0.9.57, FLEXOR: the LEDs: GLOW and the PULSE) */
#define GLO_HSET 0xF0u                   /* (0.9.56, FLEXOR: HOME's SETTINGS, its page PG_HSET, now SYSTEM's, after SETUP) */
#if LB_CUT_SFX                           /* (CUSTOM: no SCREEN FX: its page ROLL VIEW alone, SCREEN SET gone) */
#define NGLO 6u
static const uint8_t GLO_ORD[NGLO] = {0u, 2u, GLO_HSET, 3u, GP_LIGHTS, 5u};
#else
#define NGLO 7u
static const uint8_t GLO_ORD[NGLO] = {0u, 2u, GLO_HSET, 3u, 4u, GP_LIGHTS, 5u};
#endif
static uint32_t glo_next(int32_t d)      /* SYSTEM's next or previous part (from the break's or GROOVE: MIDI) */
{
    uint32_t i, cur = ui.page == PG_HSET ? GLO_HSET : ui.gpage;
    for (i = 0; i < NGLO; i++)
        if (GLO_ORD[i] == cur && (ui.page == PG_GLOBAL || ui.page == PG_HSET))
            return GLO_ORD[(i + (d > 0 ? 1u : NGLO - 1u)) % NGLO];
    return 0u;
}
static int hint_on(void);                /* (the first steps' hints, screen.c) */
static void hint_put(int on);
/* LOAF BREAKER (0.9.57, FLEXOR): SYSTEM › LIGHTS: K1 GLOW (the lights at rest), K2 PULSE (on the tempo while PLAY
 * runs: OFF, each KICK, 1/8, 1/4, 1/2, a BAR), K3 PULSE ON (which lights), K4 STYLE; set.leds, app.c led_cfg */
static const char *const LP_NAME[LP_N] = {"OFF", "KICK", "1/8", "1/4", "1/2", "BAR"};
static const char *const LO_NAME[LO_N] = {"BUTTONS", "WHITE KEYS", "BLACK KEYS", "ALL KEYS", "EVERYTHING"};
static const char *const LS_NAME[LS_N] = {"FLASH", "FADE", "BREATHE", "BLINK", "CHASE"};
#ifdef PLAT_HOST
static uint32_t lt_was, lt_chg[NB];      /* (the scenarios' ln_NAME: how many times that button's light has changed) */
#endif
static uint32_t lt_lb, lt_lk, lt_mb, lt_mk, lt_db, lt_dk;   /* (the lights as main.c's leds() last set them: lit,
                                          * mid, glowing; buttons B_*, keys; the page's picture) */
static void lights_value(int i, char *t)
{
    uint32_t v = led_cfg((uint32_t)i);
    t[0] = 0;
    if (i == 0) {
        if (v)
            int_text((int32_t)v, t);
        else
            text_cat(t, "OFF");
    } else
        text_cat(t, i == 1 ? LP_NAME[v % LP_N] : i == 2 ? LO_NAME[v % LO_N] : LS_NAME[v % LS_N]);
}
static void lights_turn(int i, int32_t d)
{
    static const char *const LN[4] = {"GLOW", "PULSE", "PULSE ON", "PULSE STYLE"};
    static const uint8_t N[4] = {LED_GLOWS, LP_N, LO_N, LS_N};
    char t[16];
    i &= 3;
    led_put((uint32_t)i, (uint32_t)clamp((int32_t)led_cfg((uint32_t)i) + (d > 0 ? 1 : -1), 0, (int32_t)N[i] - 1));
    set_dirty = 1u;
    lights_value(i, t);
    app_say(LN[i], t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
/* (30 Nov 2026) 2ND CORE, right ON (from the next power-on), left OFF (at once): SETUP's PRESETS until 24 Dec 2026; the CUSTOMs' SYSTEM (S2) */
static void cpu2_turn(int32_t d)
{
    set2.cpu1 = d > 0 ? 0u : 1u;
    set_dirty = 1u;
#if CPU2_ON
    if (set2.cpu1 && plat_cpu2_on())
        (void)plat_cpu2_set(0);          /* (off now: the main loop, no job outstanding) */
#endif
    app_say("2ND CORE", set2.cpu1 ? "OFF: ONE CORE" : CPU2_ON && plat_cpu2_on() ? "ON: 2 CORES" : "ON AT THE NEXT POWER-ON");
    ui.redraw |= RG_BLOCKS;
}
static const char *const CLK_IN_NAME[4] = {"OFF", "FOLLOW", "FOLLOW X2", "FOLLOW /2"};   /* (issue #7: app.c clk_mul) */
static void global_value(int i, char *t)
{
    t[0] = 0;
    if (ui.gpage == GP_FILL) {           /* (SEQ's SETTINGS: SWING; 0.9.31, FLEXOR: BREAK ROWS, FOLLOW) */
        if (i == 0) {
            int_text(set.swing, t);
            text_cat(t, "%");
        } else if (i == 1)               /* (3 Dec 2026: K2 FOLLOW, BREAK ROWS gone with FULL's break) */
            text_cat(t, bk_seq() & 1u ? "OFF" : "ON");
        return;
    }
    if (ui.gpage == GP_LIGHTS) {         /* (0.9.57: LIGHTS) */
        lights_value(i, t);
        return;
    }
    if (!LAY_NO_DISP && ui.gpage == 4u) {   /* (SCREEN SET: each 0..100 %) */
        pct_text((float)*sfx_knob(i) * 0.01f, t);
        return;
    }
    if (ui.gpage == 3u) {                /* (EFFECTS: K1 the one pointed at, K2 it on or off) */
        uint32_t e = ui.sfx_cur < SFX_CRT || ui.sfx_cur >= SFX_N ? SFX_CRT : ui.sfx_cur;
        if (LB_CUT_SFX && i < 2)         /* (CUSTOM: no SCREEN FX, ROLL VIEW alone) */
            return;
        if (i == 0)
            text_cat(t, SFX_NAME[e]);
        else if (i == 1)
            text_cat(t, SFX_ON(e) ? "ON" : "OFF");
        else if (i == 2 && !LAY_NO_HPIC) /* (2 Dec 2026, FLEXOR: ROLL VIEW, a roll key held) */
            text_cat(t, RV_NAME[rv_mode()]);
        return;                          /* (K3 DRUM FILTER and K4 KICK SWITCH until 0.9.96: MIX › FILTERS since) */                          /* (K4 EDIT VIEW and PRESETS DRUM VIEW ZOOM until 0.9.28: KICK › KNOBS › TOOLS) */
    }
    if (ui.gpage == 2u) {                /* SETUP (FLEXOR, 0.213: the knobs in the screen's order, top to bottom): K1 SKIN,
                                          * K2 KICK EQ, K3 HINTS (24 Dec 2026: BEGINNER, EXPERT and the TUTORIAL until then), K4 AUTO SAVE */
        if (i == 0)                      /* (LOAF BREAKER, 0.237: the names nine letters at most, to fit its column) */
            text_cat(t, SKIN_NAME[skin_idx()]);
        else if (i == 1)                 /* (0.9.57, FLEXOR: KICK EQ, EXPERT's; WAVE ZOOM until 0.9.1) */
            text_cat(t, keq_flat ? "OFF (FLAT)" : "ON");
        else if (i == 2)
            text_cat(t, hint_on() ? "ON" : "OFF");
        else
            text_cat(t, set.auto_save ? "ON" : "OFF");
        return;
    }
    if (i == 3 && LB_CUT_METRO)          /* (the CUSTOM: no BPM FINE TUNE) */
        return;
    if (i == 3) {                        /* (0.9.81, FLEXOR: K4 BPM FINE TUNE, 0.1 BPM a detent) */
        if (ext_active())
            text_cat(t, "EXT CLOCK");
        else
            tenths_text(set.tempo_x10, t);
        return;
    }
    text_cat(t, i == 0 ? CLK_IN_NAME[set.clk_in & 3u] : i == 1 ? (set.clk_out ? "ON" : "OFF")
                : i == 2 && !NOVICE ? (ui.meter_on ? "ON" : "OFF")
                : "");                   /* (LOAF BREAKER: K3 the METER, EXPERT only; K4 BREAK TIME 0.256-0.9.1: HOME's
                                          * SETTINGS now) */
}

/* (0.9.64, FLEXOR: a TR-8S's notes cutting the break) SYSTEM › MIDI's PRESETS: NOTES IN, ALL (the slices 48-63 and
 * the drums 36-46, as before), DRUMS (the drums alone), OFF (no notes: the clock, start, stop alone) */
static void notes_in_turn(int32_t d)
{
    notes_in_put((uint32_t)clamp((int32_t)notes_in() + (d > 0 ? 1 : -1), 0, NI_N - 1));
    set_dirty = 1u;
    app_say("NOTES IN", notes_in() == NI_ALL ? "ALL: SLICES AND DRUMS" : notes_in() == NI_DRUMS
            ? "DRUMS ONLY: 36-46" : "OFF: CLOCK ALONE");
    ui.redraw |= RG_BLOCKS;
}
/* (10 Dec 2026, issue #9) SYSTEM › MIDI's ALGORITHM: the notes' channel, ANY or 1-16 (app.c notes_ch) */
static void notes_ch_turn(int32_t d)
{
    char t[24] = "CHANNEL ";
    uint32_t c = (uint32_t)clamp((int32_t)notes_ch() + (d > 0 ? 1 : -1), 0, 16);
    set2.ptest[7] = c ? (uint8_t)(NCH_TAG | c) : 0u;
    set_dirty = 1u;
    if (c)
        int_text((int32_t)c, t + 8);
    app_say("NOTES IN", c ? t : "ANY CHANNEL");
    ui.redraw |= RG_BLOCKS;
}
/* (0.9.81, FLEXOR, from CHOPPAH's: "tap it in and roll out") SYSTEM › MIDI: any white key a tap. From the second, the
 * tempo the mean of the last four gaps, to 0.1 BPM, 40-300; 2 s without one: a new count. Not while CLOCK IN follows */
static uint32_t tap_t[5], tap_last;
static uint8_t tap_n;
static void tap_tempo(void)
{
    uint32_t now = plat_ms(), i, ms;
    char t[16];
    if (ext_active()) {
        app_say("TAP", "EXT CLOCK");
        return;
    }
    if (tap_n && now - tap_t[tap_n - 1u] > 2000u)
        tap_n = 0u;
    if (tap_n == 5u) {                   /* (the last five taps: four gaps) */
        for (i = 0; i < 4u; i++)
            tap_t[i] = tap_t[i + 1u];
        tap_n = 4u;
    }
    tap_t[tap_n++] = now;
    tap_last = now | 1u;
    if (tap_n < 2u) {
        app_say("TAP", "AGAIN, IN TIME");
        ui.redraw |= RG_BLOCKS;
        return;
    }
    ms = (tap_t[tap_n - 1u] - tap_t[0]) / (tap_n - 1u);
    set.tempo_x10 = (uint16_t)clamp((int32_t)((600000u + ms / 2u) / (ms ? ms : 1u)), 400, 3000);
    changed();
    tenths_text(set.tempo_x10, t);
    text_cat(t, " BPM");
    app_say("TAP", t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
/* LOAF BREAKER (FLEXOR, 11 Nov 2026): BEGINNER's BREAK its LEVEL alone (K4; the pitch: OCT), GROOVE its SWING alone */
static int glo_knob_ok(int i)
{
    return !NOVICE || ui.page != PG_GLOBAL || (ui.gpage == GP_FILL ? i < 3 : ui.gpage == GP_BREAK ? i == 0 || i == 3 : ui.gpage == 2u ? i != 1 : 1);
}
static void global_turn(int i, int32_t d)
{
    static const char *const NAME[4] = {"CLOCK IN", "CLOCK OUT", "BLUETOOTH", "BREAK TIME"};
    char t[16];
    if (!glo_knob_ok(i)) {
        easy_no(knob_name(i));
        return;
    }
    if (ui.gpage == GP_FILL) {           /* LOAF BREAKER: SEQ's SETTINGS (GROOVE until 0.9.30): K1 SWING; 0.9.31, FLEXOR:
                                          * K2 BREAK ROWS, the FULL view's (right 32), K3 FOLLOW, the grid's bar the one
                                          * playing (right ON) */
        static const char *const SN[2] = {"SWING", "FOLLOW"};   /* (3 Dec 2026: BREAK ROWS gone, FULL without the
                                          * break; FOLLOW on K2) */
        if (i == 0)
            set.swing = (uint8_t)clamp((int32_t)set.swing + d, 50, 75);
        else if (i == 1)
            set.bkeys.bk[BK_SEQ] = (uint8_t)(0xD0u | (d > 0 ? bk_seq() & ~1u : bk_seq() | 1u));
        else
            return;
        set_dirty = 1u;
        global_value(i, t);
        app_say(SN[i], t);
        ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
        return;
    }
    if (ui.gpage == 3u) {                /* LOAF BREAKER: EFFECTS: K1 the effect, K2 it on (right) or off (left) */
        uint32_t e = ui.sfx_cur < SFX_CRT || ui.sfx_cur >= SFX_N ? SFX_CRT : ui.sfx_cur;
        if (LB_CUT_SFX && i < 2)
            return;
        if (i == 0) {
            ui.sfx_cur = (uint8_t)clamp((int32_t)e + (d > 0 ? 1 : -1), SFX_CRT, SFX_N - 1);
            app_say("EFFECT", SFX_NAME[ui.sfx_cur]);
            ui.redraw |= RG_BLOCKS | RG_FOOT;
        } else if (i == 1)
            sfx_toggle(e, d > 0);
        else if (i == 2 && !LAY_NO_HPIC) {   /* (2 Dec 2026, FLEXOR: ROLL VIEW ROLL, COLOR, WAVE; no picture of a held key, no card) */
            set2.rollv = (uint8_t)clamp((int32_t)rv_mode() + (d > 0 ? 1 : -1), 0, RV_N - 1);
            set_dirty = 1u;
            app_say("ROLL VIEW", RV_NAME[rv_mode()]);
            ui.redraw |= RG_BLOCKS | RG_FOOT;
        }
                                         /* (K3 DRUM FILTER, K4 KICK SWITCH until 0.9.96: MIX › FILTERS since, FLEXOR) */
                                         /* (K3 WAVE until 0.9.24: HOME's SETTINGS K2 alone; K4 EDIT VIEW until 0.9.28:
                                          * KICK › MORE › TOOLS, FLEXOR; neither named here since 0.9.30) */
        return;
    }
    if (ui.gpage == GP_LIGHTS) {         /* (0.9.57: LIGHTS) */
        lights_turn(i, d);
        return;
    }
    if (!LAY_NO_DISP && ui.gpage == 4u) {
        static const char *const SN[4] = {"EFFECT AMOUNT", "ON A KICK", "AT THE DROP", "MOMENTS' LENGTH"};
        uint8_t *p = sfx_knob(i);
        *p = (uint8_t)clamp((int32_t)*p + d * 5, 0, 100);
        changed();
        global_value(i, t);
        app_say(SN[i & 3], t);
        ui.redraw = RG_ALL;
        return;
    }
    if (ui.gpage == 2u) {                /* SETUP: K1 the skin, the whole screen in its colours at once */
        if (i == 0) {
            set.skin = (uint8_t)(SKIN_NEW | (skin_idx() + (d > 0 ? 1u : NSKINS - 1u)) % NSKINS);
            changed();                   /* (settings_apply: skin_apply) */
            app_say("SKIN", SKIN_NAME[skin_idx()]);
            ui.redraw = RG_ALL;
        } else if (i == 1) {             /* (0.9.57, FLEXOR: K2 KICK EQ, every kick's EQ on (right) or left out, flat
                                          * (left); the EQs untouched, nothing saved: ON at every start. K2 WAVE ZOOM
                                          * until 0.9.1: HOME's SETTINGS; 24 Dec 2026: no card, the EQ is always heard) */
            if (LAY_NO_METRO)
                return;
            kick_apply();
            app_say("KICK EQ", keq_flat ? "OFF (FLAT, ALL KICKS)" : "ON");
            ui.redraw |= RG_BLOCKS | RG_FOOT;
            return;
        } else if (i == 2) {             /* K3 HINTS: right on, the six from the first; left off */
            if (d < 0 || !hint_on())     /* (on already: where they are) */
                hint_put(d > 0);
            changed();
            app_say("HINTS", hint_on() ? "ON" : "OFF");
            ui.redraw |= RG_BLOCKS | RG_FOOT;
        } else {                         /* K4 AUTO SAVE: right on, left off */
            set.auto_save = d > 0 ? 1u : 0u;
            changed();
            app_say("AUTO SAVE", set.auto_save ? "ON" : "OFF");
            ui.redraw |= RG_BLOCKS | RG_FOOT;
        }
        return;
    }
    if (i == 0) {
        uint32_t was = set.clk_in & 3u;
        set.clk_in = (uint8_t)clamp((int32_t)was + (d > 0 ? 1 : -1), 0, 3);   /* (OFF, FOLLOW, FOLLOW X2, FOLLOW /2) */
        if (set.clk_in != was && set.clk_in) {   /* (another ratio: its ticks counted afresh, the tempo fitted again) */
            ext.run = 0u;
            ext.bpm = ext.used = 0.0f;
        }
        if (!set.clk_in) {               /* the tempo is the knob's again */
            ext.i = ext.n = 0u;
            ext.run = 0u;
            ext.bpm = ext.used = 0.0f;
        }
    } else if (i == 1)
        set.clk_out = d > 0;
    else if (i == 2 && !NOVICE) {    /* LOAF BREAKER: K3 the METER, EXPERT only (0.213; SETUP's before): right on,
                                          * left off (not saved): CPU, IMG, FR in the header; the CUSTOMs' SYSTEM (S2) */
        if (!LAY_CPU)
            return;
        app_say("METER", ui.meter_on ? "ON: CPU, IMG, FR" : "OFF");
        ui.redraw |= RG_HEAD | RG_FOOT;
        return;
    } else {                             /* (K4 REC KEY 0.9.58-0.9.69: gone, FLEXOR: REC set on ARP › BLACK alone;
                                          * 0.9.81, FLEXOR: K4 BPM FINE TUNE, 0.1 BPM a detent, SELECT's 1 BPM kept) */
        if (LB_CUT_METRO)                /* (the CUSTOM: none) */
            return;
        if (ext_active()) {
            app_say("BPM FINE TUNE", "EXT CLOCK");
            return;
        }
        set.tempo_x10 = (uint16_t)clamp((int32_t)set.tempo_x10 + d, 400, 3000);
        changed();
        tenths_text(set.tempo_x10, t);
        text_cat(t, " BPM");
        app_say("BPM FINE TUNE", t);
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    }
    global_value(i, t);
    app_say(NAME[i], t);
    changed();
}

/* the GLOBAL page's panel: Bluetooth, the clock coming in, the clock going out, MIDI through each port */
/* LOAF BREAKER (0.9.30, FLEXOR): GLO EFFECTS' cards, two rows of four on rows 46-189, drawn into the strip from screen
 * row top: each effect's card a small picture (a block, a zigzag, a floor) with that effect done to it, its key and
 * name below, lit when on; the eighth what the keys do */
static void sfx_cards(int32_t top)
{
    uint32_t f, cur = ui.sfx_cur < SFX_CRT || ui.sfx_cur >= SFX_N ? SFX_CRT : ui.sfx_cur;
    cv_oy = -top;
    for (f = SFX_CRT; f < SFX_N; f++) {   /* (0.9.87: LOAF RAIN the eighth card, where what the keys do was) */
        int32_t x = 4 + (int32_t)((f - 1u) % 4u) * 59, y = 46 + (int32_t)((f - 1u) / 4u) * 74, i, yy;
        char n[12] = {(char)('0' + f), ' ', 0};
        if (f == cur)
            cv_rect(x - 2, y - 2, 59, 74, C_WHITE);
        cv_rect(x, y, 55, 70, C_BLACK);
        cv_rect(x + 1, y + 1, 53, 50, C_LINE);       /* the picture: a sky, a floor, a block, a zigzag */
        cv_rect(x + 1, y + 38, 53, 13, C_DIM);
        cv_rect(x + 8, y + 12, 14, 14, C_HI);
        for (i = 0; i < 53; i++) {
            yy = (i * 3) % 24;
            cv_rect(x + 1 + i, y + 20 + (yy < 12 ? yy : 24 - yy), 1, 2, C_WHITE);
        }
        for (yy = y + 1; yy < y + 51; yy++) {   /* (the effect, on this strip's rows of it: each effect its own loop,
                                          * the row's pixels in place, right to left where a pixel takes one left of it,
                                          * not yet done; the same pixels as one loop over every effect into a copy, 18
                                          * Dec 2026, the page's first frame 45 % that loop) */
            int32_t r = yy - top;
            uint16_t *p, tmp[53];
            if (r < 0 || r >= (int32_t)cv_h)
                continue;
            p = cv_px + (uint32_t)r * cv_w + (uint32_t)(x + 1);
            if (f == SFX_CRT) {
                if (yy & 1)
                    for (i = 0; i < 53; i++)
                        p[i] = swap16((swap16(p[i]) >> 2) & 0x39E7u);
            } else if (f == SFX_GRAIN) {
                for (i = 0; i < 53; i++) {
                    uint32_t c, h = ((uint32_t)i * 2654435761u) ^ ((uint32_t)yy * 40503u);
                    h ^= h >> 13;
                    if ((h & 6u) == 0u) {
                        c = swap16(p[i]);
                        p[i] = swap16(h & 1u ? (c >> 1) & 0x7BEFu : c | 0x39E7u);
                    }
                }
            } else if (f == SFX_RGB) {
                for (i = 52; i >= 0; i--)
                    p[i] = swap16((swap16(p[i]) & 0x07FFu) | (i >= 3 ? swap16(p[i - 3]) & 0xF800u : 0u));
            } else if (f == SFX_SHAKE) {
                for (i = 52; i >= 5; i--)
                    p[i] = swap16(((swap16(p[i]) >> 1) & 0x7BEFu) + ((swap16(p[i - 5]) >> 1) & 0x7BEFu));
            } else if (f == SFX_STROBE) {
                for (i = 0; i < 53; i++)
                    p[i] = (uint16_t)~p[i];
            } else if (f == SFX_8BIT) {
                if ((yy - y - 1) % 3 && r > 0)
                    for (i = 0; i < 53; i++)
                        p[i] = p[i - (int32_t)cv_w];   /* (3 x 3 blocks, the row above's) */
                else
                    for (i = 52; i >= 0; i--)
                        p[i] = swap16(swap16(p[i - i % 3]) & 0xC618u);
            } else if (f == SFX_VHS && ((yy - y) / 5) % 3 == 1) {   /* (a band in three slipped aside) */
                int32_t d = ((yy - y) / 15) & 1 ? 5 : -5;
                for (i = 0; i < 53; i++)
                    tmp[i] = p[i];
                for (i = 0; i < 53; i++)
                    p[i] = tmp[(i - d + 53) % 53];
            }
        }
        if (f == SFX_RAIN)               /* (a LOAF LORD over the picture) */
            rain_put(x + 11, y + 10, 0, top);
        cv_rect(x, y + 53, 55, 17, SFX_ON(f) ? C_HI : C_BLOCK);
        text_cat(n, SFX_NAME[f]);
        cv_text(x + 3, y + 55, text_w(&FONT_T, n) <= 50 ? &FONT_T : &FONT_XS, n, SFX_ON(f) ? C_BLACK : C_GRAY);
    }
    cv_oy = 0;
}
/* LOAF BREAKER (0.9.83, FLEXOR: "la page MIDI ... pas très jolie, redesigne-la et affiche un petit métronome, mets
 * l'accent sur la fonction tap, fais-en quelque chose de joli et de digeste"): SYSTEM › MIDI. On top the tempo large
 * and a metronome beating it (its pendulum at an end on each beat; playing, on the bar's beats; stopped, at the tempo
 * all the same), the bar's four beats under the tempo; then TAP: any white key, the taps of the count so far (four
 * gaps make the tempo), K4 the 0.1 BPM; then the MIDI: CLOCK IN, CLOCK OUT, NOTES IN, USB and TRS in and out */
static uint32_t mt_t16, mt_last16 = 99u;    /* (when the bar's 16th last moved, which one) */
static void draw_midi(const brk_status_t *st)
{
    static const char *const PORT_NAME[NPORTS] = {"USB", "BT", "TRS"};
    uint32_t now = plat_ms() | 1u, i, x10 = ext_active() ? (uint32_t)(ext.bpm * 10.0f + 0.5f) : set.tempo_x10;
    float bpm = (float)(x10 ? x10 : 1200u) * 0.1f, beats;
    int tapping = tap_last && now - tap_last < 2000u, hit = tap_last && now - tap_last < 130u;
    int32_t cx = 196, py = 39, tx, ty, w;
    char t[24], v[16];
    uint16_t acc = ext_active() ? C_AMB : C_HI;
    if (st->playing && st->bar16 >= 0) {    /* (playing: the bar's beats, the 16th's way through by the clock) */
        uint32_t b16 = (uint32_t)st->bar16;
        float ms16 = 15000.0f / bpm, f;
        if (b16 != mt_last16) {
            mt_last16 = b16;
            mt_t16 = now;
        }
        f = (float)(now - mt_t16) / ms16;
        beats = ((float)b16 + (f < 1.0f ? f : 1.0f)) * 0.25f;
    } else {                             /* (stopped: at the tempo all the same) */
        mt_last16 = 99u;
        beats = (float)(now % 600000u) * bpm * (1.0f / 60000.0f);
    }
    /* the tempo, large, and the metronome (y 44 .. 87) */
    tenths_text((int32_t)x10, t);
    w = cv_text2(6, 4, &FONT_B, t, hit ? C_WHITE : acc);
    cv_text(w + 4, 20, &FONT_T, "BPM", C_GRAY);
    if (ext_active())
        cv_text(w + 4, 8, &FONT_XS, "CLOCK IN", C_AMB);
    for (i = 0; i < 4u; i++) {           /* (the bar's four beats, the one now lit, the first whiter) */
        uint32_t on = ((uint32_t)beats & 3u) == i;
        cv_rect(6 + (int32_t)i * 16, 38, 12, 4, on ? (i ? acc : C_WHITE) : C_LINE);
    }
    for (i = 0; i < 30u; i++) {          /* (its body: a pyramid, narrower up) */
        int32_t hw = 7 + (int32_t)i * 13 / 30;
        cv_rect(cx - hw, 12 + (int32_t)i, 2 * hw, 1, i == 29u ? C_GRAY : C_BLOCK);
    }
    cv_rect(cx - 2, 3, 4, 9, C_BLOCK);
    {                                    /* (the pendulum: an end at each beat) */
        float o = brk_sin_turns(beats * 0.5f + 0.25f);
        tx = cx + (int32_t)(o * 22.0f);
        ty = py - 30 + (int32_t)(brk_absf(o) * 6.0f);
        cv_line(cx, py, tx, ty, acc);
        cv_line(cx + 1, py, tx + 1, ty, acc);
        cv_rect(cx + (tx - cx) * 6 / 10 - 3, py + (ty - py) * 6 / 10 - 2, 7, 5, C_WHITE);   /* (its weight) */
        cv_rect(cx - 2, py - 1, 5, 3, C_GRAY);   /* (its pivot) */
    }
    cv_blit(0, 44);
    /* TAP (y 88 .. 139) */
    cv_begin(240, 52, C_BLACK);
    cv_rect(4, 2, 232, 46, hit ? C_BLOCK_HI : C_BLOCK);
    cv_text2(12, 8, &FONT_B, "TAP", hit ? C_WHITE : C_HI);
    for (i = 0; i < 5u; i++) {           /* (this count's taps: four gaps make the tempo) */
        int lit = tapping && i < tap_n;
        cv_rect(84 + (int32_t)i * 15, 10, 11, 11, lit ? (i + 1u == tap_n && hit ? C_WHITE : C_HI) : C_LINE);
    }
    cv_text(162, 9, &FONT_T, tapping ? (tap_n < 2u ? "AGAIN" : "TAPPING") : "", C_WHITE);
    cv_text(84, 25, &FONT_T, ext_active() ? "THE CLOCK IN HAS IT" : "ANY WHITE KEY, IN TIME", ext_active() ? C_GRAY : C_WHITE);
    cv_text(84, 36, &FONT_XS, "K4: 0.1 BPM   PAUSE: RESTART", hit ? C_WHITE : C_GRAY);
    cv_blit(0, 88);
    /* the MIDI (y 140 .. 191) */
    cv_begin(240, 52, C_BLACK);
    {
        static const char *const CN[3] = {"CLOCK IN", "CLOCK OUT", "NOTES IN"};
        for (i = 0; i < 3u; i++) {
            int32_t x = 4 + (int32_t)i * 78;
            uint16_t c = C_WHITE;
            t[0] = 0;
            if (i == 0u) {
                if (!set.clk_in)
                    text_cat(t, "OFF"), c = C_GRAY;
                else if (!ext_active())
                    text_cat(t, "WAITING"), c = C_GRAY;
                else {
                    tenths_text((int32_t)(ext.bpm * 10.0f + 0.5f), v);
                    text_cat(t, v);
                    text_cat(t, ext.run ? " ON" : " STOP");
                    c = C_AMB;
                }
            } else if (i == 1u) {
                if (!set.clk_out)
                    text_cat(t, "OFF"), c = C_GRAY;
                else
                    text_cat(t, st->playing ? "SENDING" : "USB"), c = st->playing ? C_HI : C_WHITE;
            } else {
                text_cat(t, notes_in() == NI_ALL ? "ALL" : notes_in() == NI_DRUMS ? "DRUMS" : "OFF");
                c = notes_in() == NI_ALL && !notes_ch() ? C_WHITE : C_HI;
                if (notes_ch() && notes_in() != NI_OFF) {   /* (issue #9: the channel, ALGORITHM) */
                    text_cat(t, " CH");
                    int_text((int32_t)notes_ch(), v);
                    text_cat(t, v);
                }
            }
            cv_rect(x, 0, 74, 34, C_BLOCK);    /* (15 Dec 2026: three bands, each line on its ink in its own) */
            text_in(x + 2, 1, 70, 11, CN[i], C_GRAY, 0, 1);
            text_in(x + 2, 12, 70, 11, t, c, 0, 1);
            if (i == 0u && ext_active() && ext.run && st->playing) {   /* (3 Dec 2026, issue #6: how far the loop is
                                          * from the clock, in ms, > 0 ahead: a few at most, steady) */
                int32_t ms = (int32_t)(brk_sync_err() * 15000.0f / (ext.bpm > 1.0f ? ext.bpm : 1.0f) +
                                       (brk_sync_err() < 0.0f ? -0.5f : 0.5f));
                t[0] = 0;
                text_cat(t, ms < 0 ? "SYNC -" : "SYNC +");
                int_text(ms < 0 ? -ms : ms, v);
                text_cat(t, v);
                text_cat(t, " MS");
                text_in(x + 2, 23, 70, 10, t, ms > 5 || ms < -5 ? C_HI : C_GRAY, 0, 1);
            }
        }
        cv_text(6, 38, &FONT_XS, "IN / OUT", C_DIM);
        for (i = 0; i < NPORTS; i++) {   /* (USB and TRS: lit in the last 0.3 s; no Bluetooth) */
            int32_t x = 64 + (i == PORT_TRS ? 1 : 0) * 70;
            int in, out;
            if (i != PORT_TRS && i != 0u)
                continue;
            in = plat_midi_ago((int)i, 0) < 300u;
            out = i != PORT_TRS && plat_midi_ago((int)i, 1) < 300u;
            cv_text(x, 37, &FONT_T, PORT_NAME[i], in || out ? C_WHITE : C_GRAY);
            cv_rect(x + 30, 42, 8, 6, in ? C_HI : C_LINE);
            if (i != PORT_TRS)
                cv_rect(x + 42, 42, 8, 6, out ? C_HI : C_LINE);
        }
    }
    cv_blit(0, 140);
}
static void draw_global(const brk_status_t *st)
{
    static const char *const PORT_NAME[NPORTS] = {"USB", "BT", "TRS"};
    char t[32], v[16];
    uint32_t p;
    int bs = plat_ble_state();
    cv_begin(240, 44, C_BLACK);          /* LOAF BREAKER: no waveform on GLOBAL: its place the skins' on MORE, black
                                          * on the others */
    if (ui.gpage == GP_FILL) {           /* LOAF BREAKER: GROOVE: the swing (0.244: FILL gone), and the bar's 16ths
                                          * as it lays them out */
        static const char *const SN[2] = {"SWING", "FOLLOW"};
        uint32_t s;
        char v[12];
        cv_text(6, 1, &FONT_T, "GROOVE", C_GRAY);   /* (0.9.31-0.9.67 SEQ SETTINGS; 0.9.68, FLEXOR: GROOVE, its tab's name) */
        cv_text(6, 16, &FONT_XS, "K1 SWING: THE ODD 16THS LATER", C_DIM);
        cv_text(6, 28, &FONT_XS, "K2 FOLLOW: THE GRID ON THE BAR PLAYING", C_DIM);
        cv_blit(0, 44);
        cv_begin(240, 52, C_BLACK);
        for (s = 0; s < 2u; s++) {       /* (each setting's box, its value large) */
            global_value((int)s, v);
            cv_rect(4 + (int32_t)s * 78, 4, 74, 42, C_BLOCK);
            cv_text(8 + (int32_t)s * 78, 6, &FONT_XS, SN[s], C_GRAY);
            cv_text(8 + (int32_t)s * 78, 24, text_w(&FONT_B, v) <= 66 ? &FONT_B : &FONT_T, v, C_WHITE);
        }
        cv_blit(0, 88);
        cv_begin(240, 52, C_BLACK);
        cv_text(6, 2, &FONT_XS, "THE BAR'S 16THS, SWUNG", C_DIM);
        for (s = 0; s < 16u; s++) {      /* (the odd 16ths pushed later as the swing grows) */
            int32_t x = 6 + (int32_t)s * 14 + ((s & 1u) ? (int32_t)(set.swing - 50u) * 6 / 25 : 0);
            cv_rect(x, 18, 10, 22, (s & 3u) ? C_BLOCK : C_HI);
        }
        cv_blit(0, 140);
        return;
    }
    if (ui.gpage == GP_LIGHTS) {         /* (0.9.57: LIGHTS: what they do, the FM-1's lights as they are now, the four
                                          * settings) */
        static const uint8_t BK_AFTER[11] = {0u, 1u, 2u, 4u, 5u, 7u, 8u, 9u, 11u, 12u, 14u};   /* (F3 up: the black keys
                                          * between the white ones) */
        static const char *const LN[4] = {"GLOW", "PULSE", "ON", "STYLE"};
        uint32_t j;
        char v[16];
        cv_text(6, 1, &FONT_T, "LIGHTS", C_GRAY);
        cv_text(6, 16, &FONT_XS, "K1 GLOW: THE LIGHTS AT REST (LIT: FULL)", C_DIM);
        cv_text(6, 28, &FONT_XS, "K2-K4: THE PULSE, ON THE TEMPO, PLAYING", C_DIM);
        cv_blit(0, 44);
        cv_begin(240, 52, C_BLACK);
        for (j = 0; j < NB; j++) {       /* (the buttons, then the keys: lit, mid, glowing, off) */
            uint32_t m = 1u << j;
            cv_rect(8 + (int32_t)j * 16, 2, 12, 6, lt_lb & m ? C_HI : lt_mb & m ? C_GRAY : lt_db & m ? C_DIM : C_LINE);
        }
        for (j = 0; j < 16u; j++) {
            uint32_t m = 1u << WK[j];
            cv_rect(8 + (int32_t)j * 14, 30, 12, 18, lt_lk & m ? C_HI : lt_mk & m ? C_GRAY : lt_dk & m ? C_DIM : C_LINE);
        }
        for (j = 0; j < 11u; j++) {
            uint32_t m = 1u << BK[j];
            cv_rect(15 + (int32_t)BK_AFTER[j] * 14, 12, 12, 14, lt_lk & m ? C_HI : lt_mk & m ? C_GRAY : lt_dk & m ? C_DIM : C_LINE);
        }
        cv_blit(0, 88);
        cv_begin(240, 52, C_BLACK);
        for (j = 0; j < 4u; j++) {       /* (each setting's box, its value large) */
            lights_value((int)j, v);
            cv_rect(4 + (int32_t)j * 59, 4, 55, 42, C_BLOCK);
            cv_text(8 + (int32_t)j * 59, 6, &FONT_XS, LN[j], C_GRAY);
            cv_text(8 + (int32_t)j * 59, 24, text_w(&FONT_B, v) <= 48 ? &FONT_B : &FONT_T, v,
                    j && !led_cfg(1u) ? C_DIM : C_WHITE);
        }
        cv_blit(0, 140);
        return;
    }
    if (ui.gpage == 3u) {                /* LOAF BREAKER: EFFECTS: the eight, lit when on (keys 1-8), K1's outlined;
                                          * 0.9.30, FLEXOR: bigger, each one's picture with its effect on it */
        static const uint8_t TOP[3] = {44u, 92u, 140u}, HT[3] = {48u, 48u, 52u};
        uint32_t b;
#if LB_CUT_SFX                           /* (CUSTOM: ROLL VIEW alone) */
        (void)TOP; (void)HT; (void)b;
        cv_begin(240, 60, C_BLACK);
        if (!LAY_NO_HPIC) {              /* (no card either: S5 gives the page its WAVES and ZOOM) */
            cv_text(6, 4, &FONT_T, "ROLL VIEW (K3)", C_GRAY);
            cv_text(6, 22, &FONT_B, RV_NAME[rv_mode()], C_WHITE);
            cv_text(6, 44, &FONT_XS, "A ROLL KEY HELD: THE PICTURE SHOWN", C_DIM);
        }
        cv_blit(0, 44);
        return;
#endif
        for (b = 0; b < 3u; b++) {       /* (the eight by name, their number the key's; no picture of each since the next one) */
            uint32_t f, cur = ui.sfx_cur < SFX_CRT || ui.sfx_cur >= SFX_N ? SFX_CRT : ui.sfx_cur;
            cv_begin(240, HT[b], C_BLACK);
            cv_oy = -(int32_t)TOP[b];
            for (f = SFX_CRT; f < SFX_N; f++) {
                int32_t x = 4 + (int32_t)((f - 1u) % 4u) * 59, y = 46 + (int32_t)((f - 1u) / 4u) * 74;
                char t[2] = {(char)('0' + f), 0};
                if (f == cur)
                    cv_rect(x - 2, y - 2, 59, 74, C_WHITE);
                cv_rect(x, y, 55, 70, SFX_ON(f) ? C_HI : C_BLOCK);
                text_in(x, y + 8, 55, 24, t, SFX_ON(f) ? C_BLACK : C_DIM, 2, 0);
                text_in(x, y + 36, 55, 20, SFX_NAME[f], SFX_ON(f) ? C_BLACK : C_GRAY, 1, 0);
            }
            cv_blit(0, TOP[b]);
        }
        return;
    }
    if (!LAY_NO_DISP && ui.gpage == 4u) {
        static const char *const L[4] = {"AMOUNT", "ON A KICK", "AT THE DROP", "LENGTH"};
        uint32_t k;
        cv_text(6, 1, &FONT_T, "EFFECTS SET", C_GRAY);
        cv_text(96, 16, &FONT_XS, "FOR ALL THE EFFECTS ON", C_DIM);
        cv_text(96, 28, &FONT_XS, "KICK, DROP: 0 = NONE", C_DIM);
        cv_blit(0, 44);
        for (k = 0; k < 2u; k++) {
            uint32_t j;
            cv_begin(240, 52, C_BLACK);
            for (j = 0; j < 2u; j++) {
                uint32_t n = k * 2u + j, v = *sfx_knob((int)n);
                char a[8];
                int32_t y = (int32_t)j * 26;
                cv_text(6, y + 2, &FONT_T, L[n], C_GRAY);
                pct_text((float)v * 0.01f, a);
                cv_text(196, y + 2, &FONT_T, a, C_WHITE);
                cv_rect(96, y + 7, 94, 5, C_LINE);
                cv_rect(96, y + 7, (int32_t)(v * 94u / 100u), 5, C_HI);
            }
            cv_blit(0, 88u + k * 52u);
        }
        return;
    }
    if (ui.gpage == 2u) {                /* MORE: the skin, and every skin's colours to pick from (K4) */
        uint32_t s;
        cv_text(6, 1, &FONT_T, "K1 SKIN", C_GRAY);
        cv_text(96, 1, &FONT_T, SKIN_NAME[skin_idx()], C_HI);
        for (s = 0; s < NSKINS; s++) {   /* a swatch each: its value colour on its ground, the one on outlined */
            int32_t x = 6 + (int32_t)(s % 12u) * 19, y = 18 + (int32_t)(s / 12u) * 13;   /* (LOAF BREAKER, 0.237:
                                          * two rows of twelve, FLEXOR's) */
            const uint8_t (*c)[3] = SKIN_RGB[s];
            if (s == skin_idx())
                cv_rect(x - 2, y - 2, 21, 15, C_WHITE);
            cv_rect(x, y, 17, 11, skin_rgb(c[5], 100u));
            cv_rect(x + 2, y + 2, 13, 4, skin_rgb(c[4], 100u));
            cv_rect(x + 2, y + 7, 13, 2, skin_rgb(c[3], 100u));
        }
        cv_blit(0, 44);
        cv_begin(240, 52, C_BLACK);
        if (!LB_NOKICK && !LAY_NO_METRO) {   /* (LOAF BREAKER BREAK: no kick) */
            cv_text(6, 2, &FONT_T, "K2 KICK EQ", C_GRAY);   /* (0.9.57, FLEXOR: every kick's EQ, or none) */
            cv_text(96, 2, &FONT_T, keq_flat ? "OFF (FLAT)" : "ON", keq_flat ? C_AMB : C_HI);
            cv_text(96, 14, &FONT_XS, "ALL KICKS, ON AT START", C_DIM);
        }
        cv_text(6, 37, &FONT_T, "K3 HINTS", C_GRAY);
        cv_text(96, 37, &FONT_T, hint_on() ? "ON" : "OFF", hint_on() ? C_HI : C_DIM);
        cv_blit(0, 88);
        cv_begin(240, 52, C_BLACK);
        cv_text(6, 2, &FONT_T, "K4 AUTO SAVE", C_GRAY);
        cv_text(96, 2, &FONT_T, set.auto_save ? "ON" : "OFF", set.auto_save ? C_HI : C_DIM);
        cv_text(96, 16, &FONT_XS, "A MINUTE AFTER A CHANGE,", C_DIM);
        cv_text(96, 28, &FONT_XS, "ONCE STOPPED 20 S", C_DIM);
        cv_blit(0, 140);
        return;
    }
    if (!LAY_NO_METRO && !LB_CUT_METRO && !ui.gpage) {    /* (0.9.83: SYSTEM › MIDI, the tempo and TAP first; the CUSTOM: the page
                                          * before it, below, FLEXOR, 14 Dec 2026: "le métronome ... le tap bpm etc") */
        draw_midi(st);
        return;
    }
    cv_blit(0, 44);
    if (ui.gpage) {     /* the pitch: what the mode does, the pitch now (!LB_CUT_METRO: the public
                                          * firmware never gets past it, draw_midi drew gpage 0 above; said so, the
                                          * compiler drops the CUSTOM's text MIDI page below from it) */
        return;
    }
    cv_begin(240, 52, C_BLACK);          /* where MIDI goes (LOAF BREAKER: no Bluetooth), and the clock in */
    (void)bs;
    cv_text(6, 2, &FONT_T, "MIDI", C_GRAY);
    cv_text(96, 2, &FONT_T, "USB AND THE TRS JACK", C_WHITE);
    cv_text(6, 16, &FONT_T, "NOTES IN", C_GRAY);   /* (0.9.64, FLEXOR: PRESETS, ALL / DRUMS / OFF) */
    cv_text(96, 16, &FONT_T, notes_in() == NI_ALL ? "ALL  (PRESETS)" : notes_in() == NI_DRUMS ? "DRUMS ONLY  (PRESETS)"
            : "OFF  (PRESETS)", notes_in() == NI_ALL ? C_WHITE : C_HI);
                                         /* (BREAK TIME gone, 0.9.25, FLEXOR: HOME's SETTINGS K4 alone) */
    cv_text(6, 30, &FONT_T, "CLOCK IN", C_GRAY);
    t[0] = 0;
    if (!set.clk_in)
        text_cat(t, "OFF");
    else if (!ext_active())
        text_cat(t, "WAITING FOR CLOCK");
    else {
        tenths_text((int32_t)(ext.bpm * 10.0f + 0.5f), v);
        text_cat(t, v);
        text_cat(t, set.clk_in == 2u ? " BPM X2 " : set.clk_in == 3u ? " BPM /2 " : " BPM ");   /* (the FM-1's tempo) */
        text_cat(t, PORT_NAME[ext.port % NPORTS]);
        text_cat(t, ext.run ? "  RUNNING" : "  STOPPED");
    }
    cv_text(96, 30, &FONT_T, t, ext_active() ? C_HI : set.clk_in ? C_WHITE : C_DIM);
    cv_blit(0, 88);
    cv_begin(240, 52, C_BLACK);          /* the clock out, and MIDI through each port (lit: in the last 0.3 s) */
    cv_text(6, 2, &FONT_T, "CLOCK OUT", C_GRAY);
    cv_text(6, 16, &FONT_T, "TEMPO", C_GRAY);   /* (0.9.81: K4 0.1 BPM, the white keys a tap) */
    t[0] = 0;
    if (ext_active())
        text_cat(t, "EXT CLOCK");
    else {
        tenths_text(set.tempo_x10, t);
        if (!LB_CUT_METRO)
            text_cat(t, plat_ms() - tap_last < 2000u && tap_last ? "  TAPPING" : "  K4 FINE, KEYS TAP");
    }
    cv_text(96, 16, &FONT_T, t, ext_active() ? C_DIM : C_WHITE);
    t[0] = 0;
    if (!set.clk_out)
        text_cat(t, "OFF");
    else {
        text_cat(t, "TO USB");           /* (LOAF BREAKER, 0.259: no Bluetooth: USB, whatever MIDI TO says) */
        text_cat(t, st->playing ? "  SENDING" : "  (WHILE PLAYING)");
    }
    cv_text(96, 2, &FONT_T, t, set.clk_out && st->playing ? C_HI : set.clk_out ? C_WHITE : C_DIM);
    cv_text(6, 30, &FONT_T, "MIDI", C_GRAY);
    for (p = 0; p < NPORTS; p++) {       /* (LOAF BREAKER, 0.259: USB and TRS; no Bluetooth, no BT box) */
        int32_t x = 96 + (p == PORT_TRS ? 1 : 0) * 48;
        if (p != PORT_TRS && p != 0u)
            continue;
        int in = plat_midi_ago((int)p, 0) < 300u, out = p != PORT_TRS && plat_midi_ago((int)p, 1) < 300u;
        cv_rect(x, 28, 44, 18, C_BLOCK);
        text_in(x + 2, 28, 31, 18, PORT_NAME[p], in || out ? C_WHITE : C_DIM, 0, 1);
        cv_rect(x + 34, 31, 4, 4, in ? C_HI : C_LINE);       /* in */
        cv_rect(x + 34, 38, 4, 4, out ? C_HI : C_LINE);      /* out */
    }
    cv_blit(0, 140);
}

static void global_part(uint32_t g)      /* GLO (again: the next part) and ALGORITHM on GLOBAL (LOAF BREAKER: and the
                                          * break's page, GROOVE) */
{
    ui.hdisp = 0u;                       /* (SYSTEM's DISPLAY, not HOME's) */
    if (g == GLO_HSET) {                 /* (0.9.56: SYSTEM's SETTINGS, HOME's before) */
        ui.page = PG_HSET;
        ui.redraw |= RG_FOOT | RG_BLOCKS;
        page_say();
        return;
    }
    ui.gpage = (uint8_t)g;
    ui.page = PG_GLOBAL;
    ui.redraw |= RG_FOOT | RG_BLOCKS;
    page_say();
}

/* LOAF BREAKER (0.9.2, FLEXOR): HOME's SETTINGS, the waveform's settings where it is played: K1 VIEW (the waveform or
 * the slices; HOME held still flips it), K2 WAVE TYPE (REKORDBOX, SERATO; SYSTEM EFFECTS' K3 until 0.9.24), K3 WAVE ZOOM (SYSTEM
 * SETUP's K2 until 0.9.1), K4 BREAK TIME (SYSTEM MIDI's K4 until 0.9.1). VIEW saved in bkeys.bk[BK_VIEW] */
static const char *const HSET_NAME[4] = {"VIEW", "WAVE TYPE", "WAVE ZOOM", "BREAK TIME"};
static const char *const BT_NAME[4] = {"NORMAL", "HALF", "HALF FAST", "DOUBLE"};
static const uint8_t BT_B[4] = {0u, 1u, 3u, 2u};   /* (bk[BK_BHALF] of each: DOUBLE 2, which an older firmware reads
                                          * as NORMAL) */
#define BT_GUARD_MS 400u                 /* (HALF's hold coming down from HALF FAST: hset_turn) */
static uint32_t bt_mode(void)            /* (2 Dec 2026, FLEXOR: "remettre le fonctionnement original avant correction mais
                                          * comme une option") 0 NORMAL, 1 HALF, 2 HALF FAST (bk 3: BRK SEQ in the tempo's
                                          * 16ths, one step in two heard, as before 0.9.110); 3 DOUBLE (bk 2; 13 Dec 2026,
                                          * FLEXOR: "une 4eme option pour le break time : DOUBLE") */
{
    uint8_t b = set.bkeys.bk[BK_BHALF];
    return b & 1u ? (b & 2u ? 2u : 1u) : (b & 3u) == 2u ? 3u : 0u;
}
static uint32_t bt_bpos(uint32_t p)       /* (BRK SEQ in the break's own 16ths: HALF one every two of the tempo's,
                                          * DOUBLE two each, the later of the two) */
{
    uint32_t m = bt_mode();
    return m == 1u ? p >> 1 : m == 3u ? 2u * p + 1u : p;
}
static void hset_value(int i, char *t)
{
    t[0] = 0;
    text_cat(t, i == 0 ? (ui.blocks ? "SLICES" : "WAVEFORM") : i == 1 ? WS_NAME[ws_style()]   /* (0.9.70: 3 BAND, BLUE) */
                : i == 2 ? CDJ_ZNAME[set.wzoom % CDJ_ZN] : BT_NAME[bt_mode()]);
}
static void hset_turn(int i, int32_t d)
{
    char t[16];
    if (i == 0) {
        ui.blocks = d > 0 ? 1u : 0u;     /* (right the slices, left the waveform) */
        set.bkeys.bk[BK_VIEW] = ui.blocks;
    } else if (i == 1)                   /* (0.9.70, FLEXOR: RGB, SERATO, 3 BAND, BLUE) */
        set.wstyle = (uint8_t)clamp((int32_t)ws_style() + (d > 0 ? 1 : d < -1 ? (int32_t)d : -1), 0, WS_N - 1);   /* (the Studio: -3 back to RGB) */
    else if (i == 2)
        set.wzoom = (uint8_t)clamp((int32_t)(set.wzoom % CDJ_ZN) + (d > 0 ? 1 : -1), 0, CDJ_ZN - 1);
    else {
        static uint32_t bt_gt;           /* (5 Dec 2026, FLEXOR: "jongler entre le half et le half fast sans retomber sur
                                          * le normal ... une petite sécurité ... mais il faut que je puisse y retourner
                                          * rapidement quand même"): come down from HALF FAST, HALF holds while the turn
                                          * goes on; a pause of BT_GUARD_MS, then a detent left, NORMAL */
        uint32_t m = bt_mode();
        if (d < 0 && m == 1u && bt_gt && !off_hold && plat_ms() - bt_gt < BT_GUARD_MS) {   /* (off_hold: the VST looking ahead) */
            bt_gt = plat_ms();
            return;
        }
        bt_gt = d < 0 && m == 2u ? plat_ms() : 0u;
        set.bkeys.bk[BK_BHALF] = BT_B[clamp((int32_t)m + (d > 0 ? 1 : -1), 0, 3)];   /* (13 Dec 2026: DOUBLE last) */   /* (right HALF: a 115
                                          * break under a 230 kick at its own speed; then HALF FAST) */
    }
    changed();
    hset_value(i, t);
    app_say(HSET_NAME[i & 3], t);
    ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
}
static void strip_turn(int32_t d)        /* (0.9.70, FLEXOR) SYSTEM › DISPLAY's PRESETS: the strip's style, round */
{
    strip_put((strip_style() + (d > 0 ? 1u : SS_N - 1u)) % SS_N);
    set_dirty = 1u;
    app_say("STRIP", SS_NAME[strip_style()]);
    ui.redraw |= RG_ALL;
}
static void break_ask(uint32_t i);
/* LOAF BREAKER (0.9.71, FLEXOR, from CHOPPAH 1.5, PRD S-030 to S-033): the split, HOME › SPLIT; redone 8 Dec 2026 (FLEXOR: "la
 * proposition 1. Avec split et split plus ... demi, quart, 8e, 16e, et ensuite tes dispositions"), one page again 24 Dec 2026. Its
 * settings by number, a table each: the page's K1 to K4 are SPT_ON SPT_B SPT_DISPO SPT_PITCH, its PRESETS SPT_BARS; the SPL key held and
 * the Studio ask by the same numbers; SPT_CHANGE, every break's, is EDIT › BREAK's */
enum { SPT_ON, SPT_B, SPT_BAR_A, SPT_BAR_B, SPT_DISPO, SPT_PITCH, SPT_LEVEL, SPT_CHANGE, SPT_BARS, SPT_N };
static const char *const SPD_NAME[SPD_N] = {"HALF", "QUARTER", "8TH", "16TH", "B THEN A", "LAST QTR B", "BAR END B",
                                            "EVERY 2ND", "B SNARES", "A KICKS", "GRID", "8TH SN A", "16TH SN B",
                                            "8TH SN B", "16TH SN A"};
static const uint8_t SPD_ORD[SPD_N] = {SPD_HALF, SPD_QTR, SPD_8TH, SPD_8SA, SPD_8SB, SPD_16TH, SPD_16SA,
                                       SPD_16SB, SPD_BA, SPD_LASTQ, SPD_BAREND, SPD_ALT, SPD_SNARE, SPD_KICK, SPD_GRID};   /* (K3's round) */
static uint32_t spd_next(uint32_t v, int32_t d)
{
    uint32_t p = 0;
    while (p < SPD_N - 1u && SPD_ORD[p] != v)
        p++;
    return SPD_ORD[(p + (d > 0 ? 1u : SPD_N - 1u)) % SPD_N];
}
static const char *const SPC_NAME[SPC_N] = {"CUT", "BY SPLIT", "BLEND 2", "BLEND 4", "BLEND 8"};   /* (SPLIT+ K4
                                          * CHANGE; 20 Dec 2026 the BLENDs: over 2, 4, 8 loops) */
static const char *const SPLIT_NAME[SPT_N] = {"SPLIT", "BREAK B", "BAR OF A", "BAR OF B", "A / B", "B PITCH", "B LEVEL", "CHANGE",
                                              "BARS"};
static const char *const SP_BARS_NAME[4] = {"A1+B1", "A2+B1", "A1+B2", "A2+B2"};   /* (by the two bits: A's bar, B's) */
static void split_value(int i, char *t)
{
    uint32_t a = set.brk < WK_NB ? set.brk : 0u;
    t[0] = 0;
    if (i == SPT_LEVEL) {
        pct_text((float)(kfxm.spl[a] ? kfxm.spl[a] - 1u : 100u) * 0.01f, t);
        return;
    }
    text_cat(t, i == SPT_ON ? split_on() ? "ON" : "OFF" : i == SPT_B ? break_name(split_b_of(set.brk)) :
                i == SPT_DISPO ? SPD_NAME[spd_of(a)] : i == SPT_PITCH ? kfxm.spd[a] >> 4 & 1u ? "ITS OWN" : "LOCKED" :
                i == SPT_CHANGE ? SPC_NAME[kfxm.spc < SPC_N ? kfxm.spc : 1u] : i == SPT_BARS ? SP_BARS_NAME[split_bars_of(set.brk)] :
                split_bars_of(set.brk) >> (i - SPT_BAR_A) & 1u ? "BAR 2" : "BAR 1");
}
static void split_turn(int i, int32_t d)
{
    uint32_t a = set.brk, was = sp_get(a), v = was, b, own;
    char t[16];
    if (i == SPT_CHANGE)
        kfxm.spc = (uint8_t)clamp((int32_t)(kfxm.spc < SPC_N ? kfxm.spc : 1u) + (d > 0 ? 1 : -1), 0, SPC_N - 1);
    else if (a >= WK_NB) {
        app_say("SPLIT", "NOT ON THIS BREAK");
        return;
    } else if (i == SPT_DISPO) {
        b = sp_mask(a);
        kfxm.spd[a] = (uint8_t)((kfxm.spd[a] & 0xF0u) | spd_next(spd_of(a), d));
        if (spd_of(a) == SPD_GRID && !kfxm.spg[a])   /* (a GRID nobody wrote: the arrangement left for it, to go on from) */
            kfxm.spg[a] = b;
    } else if (i == SPT_LEVEL)
        kfxm.spl[a] = (uint8_t)(1 + clamp((int32_t)(kfxm.spl[a] ? kfxm.spl[a] - 1u : 100u) + 2 * d, 0, 100));
    else {                               /* (B as shown, the one after A until one is picked; every other break, round, never A itself:
                                          * OFF at A's own name gave the same B back, the breaks after A never reached by a turn right;
                                          * off, all this gets B ready) */
        b = split_b_of(a);
        if (i == SPT_B) {
            b = bord_step(b, d);
            if (b == a)
                b = bord_step(b, d);
        }
        v = (v & ~SP_BMASK) | (b + 1u);
        b = split_bars_of(a);
        own = kfxm.spd[a];
        if (i == SPT_ON)
            v = d > 0 ? v | SP_ON : v & ~SP_ON;
        else if (i == SPT_PITCH)
            kfxm.spd[a] = (uint8_t)(d > 0 ? kfxm.spd[a] | 16u : kfxm.spd[a] & ~16u);
        else if (i == SPT_BARS) {        /* (A1+B1, A1+B2, A2+B1, A2+B2, round: counted by B's bar first) */
            b = ((b >> 1 | (b & 1u) << 1) + (d > 0 ? 1u : 3u)) & 3u;
            b = b >> 1 | (b & 1u) << 1;
        } else if (i != SPT_B)
            b = d > 0 ? b | 1u << (i - SPT_BAR_A) : b & ~(1u << (i - SPT_BAR_A));
        v = (v & ~(3u << SP_BARS)) | b << SP_BARS;
        sp_put(a, v);
        if (((was | v) & SP_ON) && (was != v || own != kfxm.spd[a]))   /* (the break again, at the loop's end) */
            break_ask(a);
    }
    split_push();
    set_dirty = 1u;
    split_value(i, t);
    app_say(SPLIT_NAME[i], t);           /* (after break_ask's own) */
    ui.redraw |= RG_BLOCKS | RG_HEAD | RG_FOOT;
}
static void split_key(uint32_t i)        /* GRID: a white key, its 16th of the bar shown A or B */
{
    uint32_t a = set.brk;
    if (a >= WK_NB)
        return;
    kfxm.spg[a] ^= 1u << (ui.spbar * 16u + i);
    kfxm.spd[a] = (uint8_t)((kfxm.spd[a] & 0xF0u) | SPD_GRID);
    split_push();
    set_dirty = 1u;
    ui.redraw |= RG_BLOCKS;
}
static uint32_t split_keys_lit(const brk_status_t *st, int8_t *head)
{
    if (st->playing && st->step >= 0 && (uint32_t)st->step / 16u % 2u == ui.spbar)
        *head = (int8_t)(st->step % 16);
    return set.brk < WK_NB ? sp_mask(set.brk) >> (ui.spbar * 16u) & 0xFFFFu : 0u;
}
/* SPLIT's door (ui/page.h, 24 Dec 2026) */
static const uint8_t ST_K[4] = {SPT_ON, SPT_B, SPT_DISPO, SPT_PITCH};
static int st_grid(void) { return set.brk < WK_NB && spd_of(set.brk) == SPD_GRID; }
static const char *st_name(uint32_t p, uint32_t k) { (void)p; return SPLIT_NAME[ST_K[k]]; }
static void st_value(uint32_t p, uint32_t k, char *t) { (void)p; split_value(ST_K[k], t); }
static void st_turn(uint32_t p, uint32_t k, int32_t d) { (void)p; split_turn(ST_K[k], d); }
static int st_presets(int32_t d)         /* the bars each break gives; on GRID the bar the keys write */
{
    if (!st_grid())
        split_turn(SPT_BARS, d);
    else {
        ui.spbar ^= 1u;
        app_say("GRID", ui.spbar ? "BAR 2" : "BAR 1");
        ui.redraw |= RG_BLOCKS;
    }
    return 1;
}
static int st_white(uint32_t i, uint32_t down)   /* (GRID: its 16th A's or B's; else the break's slices) */
{
    if (down && i < PG_ASK && st_grid())
        split_key(i);
    return st_grid();
}
static uint32_t st_lit(const brk_status_t *st)
{
    int8_t h = -1;
    uint32_t m;
    if (!st_grid())
        return st->slice >= 0 && st->slice < 16 ? 1u << st->slice : 0u;
    m = split_keys_lit(st, &h);
    return h < 0 ? m : (m & ~(1u << h)) | 65536u << h;
}
/* the two breaks, then the loop's 32 16ths in two rows of a bar, each its own wave (8 Dec 2026, FLEXOR: "l'affichage avec la waveform
 * créée par la découpe ... un cadre"), framed in B's colour where B plays (off: where it would, dim, over the break's own wave), the one
 * playing in white; GRID: the bar the keys write marked. Under them what PRESETS and the keys do, and what comes first */
static void st_draw(const brk_status_t *st, uint32_t now)
{
    uint32_t i, k, r, bars = split_bars_of(set.brk), m = sp_mask(set.brk), on = split_on(), g = (uint32_t)st_grid();
    const brk_break_t *bk = brk_get_break();
    char t[40] = "PRESETS: BAR 1 OF A, BAR 1 OF B";
    (void)now;
    cv_begin(240, 60, C_BLACK);
    cv_text(4, 0, &FONT_XS, break_name(set.brk), C_GRAY);
    cv_text(124, 0, &FONT_XS, break_name(split_b_of(set.brk)), on ? C_AMB : C_DIM);
    for (r = 0; r < 2u; r++) {
        int32_t y = 14 + (int32_t)r * 24;
        if (g && ui.spbar == r)
            cv_rect(0, y, 2, 22, C_HI);
        for (i = 0; i < 16u; i++) {
            uint32_t s = r * 16u + i, b = m >> s & 1u;
            int32_t x = 4 + (int32_t)i * 14 + (int32_t)(i / 4u) * 2;
            cv_frame(x, y, 12, 22, st->playing && (uint32_t)st->step % 32u == s ? C_WHITE : b ? on ? C_AMB : C_DIM : on ? C_GRAY : C_LINE);
            b = on ? b : r;
            if (bk && bk->len) {
                uint32_t h = bk->split ? bk->slice[bk->split] : bk->len / 2u, lo = b ? h : 0u, hi = b ? bk->len : h;
                for (k = 0; k < 10u; k++) {
                    uint32_t c = (lo + (hi - lo) * (s % 16u * 10u + k) / 160u) * 240u / bk->len;
                    c = c < 240u ? c : 239u;
                    wave_col(x + 1 + (int32_t)k, y + 11, wave_b[c][0] * 9 / 20, wave_b[c][1], wave_b[c][2], wave_b[c][3],
                             255u, SS_WS[strip_style()], 0);
                }
            }
        }
    }
    cv_blit(0, 88);
    cv_begin(240, 44, C_BLACK);
    if (g) {
        t[0] = 0;
        text_cat(t, "KEYS: A OR B. PRESETS: BAR 1");
        t[27] = (char)('1' + ui.spbar);
    } else {
        t[13] = (char)('1' + (bars & 1u));
        t[25] = (char)('1' + (bars >> 1));
    }
    cv_text(4, 6, &FONT_XS, t, C_GRAY);
    if (!on)
        cv_text(4, 22, &FONT_XS, ST_OFF, C_HI);
    cv_blit(0, 148);
}
static const page_t ST_DOOR = {.say = ST_SAY, .name = st_name, .value = st_value, .turn = st_turn, .presets = st_presets, .white = st_white,
    .lit = st_lit, .draw = st_draw};
/* LOAF BREAKER (0.9.75, FLEXOR: "une fonction un peu mathcore lite ... scramble ... pour rajouter du chaos", the break): HOME › CHAOS.
 * The roles: CHOPPAH's Slice Map, heard (brk.c brk_auto_roles); in at the next step. Three parts (24 Dec 2026: CHAOS, CHAOS+ and SHRED
 * of before, one tab), a fourth while a save has the GENERATOR on; a knob's number is its part x 4 + itself, the CHS and SHR keys held
 * and the Studio ask by it:
 * HOW MUCH  CHAOS (each hit for another of its role: a kick for a kick, a snare for a snare; backwards from 50), TWIST (up to a third of
 *           the hits pitched, cut short), ROLLS (snares in three, hats in two), SEED (another chaos: the same seed, the same every loop)
 * WHERE     EVOLVE (a new seed by itself), TARGET (which hits), WHERE (which sixteenths) (0.9.95, FLEXOR: "ok pour la page CHAOS +")
 * FILL      SHRED's move at a bar's end (29 Nov 2026, FLEXOR: "des effets ou des schémas de breaks tout droits venus du breakcore", brk.h
 *           brk_bcore), EVERY (when it comes by itself; the SHR key fires it), LENGTH (as it is, or a quarter, half, whole bar), LANDS
 *           (5 Dec 2026, FLEXOR: "ok pour lenght et where"; set2.bc[3] bits 2-3, 4-5). set2.bc[0], its SCHEMES, unread: BRK SEQ's
 *           PRESETS since 1 Dec 2026 (app.c bc_to_poly)
 * PRESETS: the styles, HOW MUCH and WHERE at once (set2.ch[5] the one picked last), and MATH (kx2.chaos[1]: each bar's first N 16ths
 * round against the bar) with its SHIFT (set2.ch[4] bit 1: round on across the bars), which have no knob since 24 Dec 2026 */
enum { CHK_CHAOS, CHK_TWIST, CHK_ROLLS, CHK_SEED, CHK_EVOLVE, CHK_TARGET, CHK_WHERE, CHK_FILL = 8, CHK_EVERY, CHK_LENGTH, CHK_LANDS,
       CHK_GEN };
#define CH_STYLES 12u
static const char *const CH_STYLE_NAME[CH_STYLES] = {"LIGHT", "ODD METER", "BREAKCORE", "STUTTER", "GLITCH", "FILLS", "ODD 7", "ODD 3",
                                                             "SNARES ONLY", "NO KICK", "EVERY 2ND", "GHOSTS"};
/* (each: CHAOS, MATH, ROLLS, SEED, EVOLVE, TARGET, WHERE, COLOR, SHIFT) */
static const uint8_t CH_STYLE[CH_STYLES][9] = {
    {24u, 0u, 10u, 7u, 0u, 1u, 0u, 0u, 0u},     /* LIGHT: a few hits swapped, never the kick */
    {20u, 5u, 0u, 11u, 0u, 0u, 0u, 0u, 1u},     /* ODD METER: five against four, sliding across the bars */
    {70u, 0u, 60u, 23u, 2u, 0u, 0u, 1u, 0u},    /* BREAKCORE: hard, backwards, big rolls, pitched, a new seed each 2 loops */
    {30u, 0u, 90u, 5u, 1u, 2u, 0u, 0u, 0u},     /* STUTTER: the snares rolled in 4 and 6 */
    {60u, 7u, 30u, 42u, 0u, 0u, 0u, 3u, 0u},    /* GLITCH: seven against the bar, pitched and cut */
    {80u, 3u, 70u, 9u, 1u, 1u, 2u, 1u, 0u},
    {20u, 7u, 0u, 11u, 0u, 0u, 0u, 0u, 1u},     /* ODD 7 */
    {20u, 3u, 0u, 11u, 0u, 0u, 0u, 0u, 1u},     /* ODD 3 */
    {60u, 0u, 40u, 5u, 0u, 2u, 0u, 0u, 0u},     /* SNARES ONLY */
    {55u, 0u, 30u, 9u, 0u, 1u, 0u, 0u, 0u},     /* NO KICK */
    {60u, 0u, 30u, 3u, 0u, 0u, 3u, 0u, 0u},     /* EVERY 2ND: one loop in two */
    {30u, 0u, 70u, 17u, 0u, 3u, 0u, 2u, 0u},    /* GHOSTS: the hats, rolled and cut */
};    /* FILLS: the loop's second bar only, every loop a new one */
static const char *const CH_EVOLVE[5] = {"OFF", "1 LOOP", "2 LOOPS", "4 LOOPS", "8 LOOPS"};
static const char *const CH_TARGET[4] = {"ALL", "NO KICK", "SNARES", "HATS"};
static const char *const CH_WHERE[4] = {"ALL", "BAR END", "BAR 2", "1 LOOP/2"};
static const char *const CH_COLOR[4] = {"OFF", "PITCH", "CUT", "BOTH"};
static const char *const BC_MOVE_NAME[BRK_BC_MOVES + 2u] = {"OFF", "SNARE RUSH", "DRILL BURST", "REVERSE", "TAPE STOP",
                                                             "SLICE LOOP", "7/8 BAR", "PITCH DIVE", "GATE CHOP", "SHUFFLE"};
static const char *const BC_EVERY_NAME[8] = {"BY KEY", "1 BAR", "2 BARS", "4 BARS", "8 BARS", "16 BARS", "RANDOM",
                                            "OFF"};   /* (5 Dec 2026, FLEXOR: "un paramètre OFF à every qui permette
                                          * d'actionner la touche noire pour avoir accès aux paramètres mais sans
                                          * déclencher le move": 7 OFF, turned first; the engine reads it as BY KEY
                                          * and the SHR key fires nothing, its knobs held as ever; an older firmware
                                          * reads 7 as BY KEY) */
#define BC_EV_OFF 7u
#define BC_SHUF (BRK_BC_MOVES + 1u)
static const char *const BC_LEN_NAME[4] = {"AUTO", "1/4 BAR", "1/2 BAR", "1 BAR"};
static const char *const BC_WH_NAME[3] = {"BAR END", "BAR START", "NEXT BEAT"};   /* (LANDS, WHERE until 24 Dec 2026) */
static const char *const CH_NAME[16] = {"CHAOS", "TWIST", "ROLLS", "SEED", "EVOLVE", "TARGET", "WHERE", 0, "FILL", "EVERY", "LENGTH", "LANDS",
                                        "CMPLX", "ANCHOR", "ROLL", "FILL"};
static const char *const *const CH_LIST[CHK_GEN] = {0, CH_COLOR, 0, 0, CH_EVOLVE, CH_TARGET, CH_WHERE, 0, BC_MOVE_NAME, BC_EVERY_NAME,
                                                    BC_LEN_NAME, BC_WH_NAME};
static const uint8_t CH_TOP[CHK_GEN] = {100u, 3u, 100u, 99u, 4u, 3u, 3u, 0u, BC_SHUF, 7u, 3u, 2u};
#define BC_MAX (CH_TOP + CHK_FILL - 1)   /* (set2.bc[1] FILL, bc[2] EVERY) */
static uint8_t *chk_at(uint32_t i)
{
    return i >= CHK_LENGTH ? &set2.bc[3] : i >= CHK_FILL ? &set2.bc[i - CHK_FILL + 1u] : i >= CHK_EVOLVE ? &set2.ch[i - CHK_EVOLVE] :
           i == CHK_TWIST ? &set2.ch[3] : &kx2.chaos[i];
}
static uint32_t chk_get(uint32_t i)       /* (a value another version wrote, past the list: the first) */
{
    uint32_t v = i >= CHK_LENGTH ? *chk_at(i) >> (i == CHK_LENGTH ? 2 : 4) & 3u : *chk_at(i);
    return v <= CH_TOP[i] ? v : 0u;
}
/* LOAF BREAKER (30 Nov 2026, FLEXOR: "rajoute le contenu de mathcore ... on appellera ça chaos"; the tab's name his,
 * POLY; 1 Dec 2026: "dans l'onglet poly tu va mettre un séquenceur comme dans SEQ et me laisser placer chaque drum de
 * break sur 16 pas avec le même fonctionnement que poly dans la mesure du possible, juste avec des longueurs réglables
 * de 16, 32 et 64 seulement ... un system de 16 patterns indépendants des patterns de SEQ"; then: "que la fonction
 * schemes soit retirée et adaptée au séquenceur plutôt qu'il y ait deux schemes"): HOME › POLY, a sequencer of the
 * break's own kick, snare and hat slices (dsp brk.c brk_poly, the Slice Map's roles), its LOOP (the break's own slice at
 * that 16th) and an FX row (each step's effect: SHRED's old schemes' rolls, reverse, octaves, cut, REST, STOP). Its
 * rows, as SEQ's lanes: K, then its bars 2-4 while its LENGTH has them, S, H, L, FX, then MIX; ALGORITHM the row, the
 * white keys its 16 steps. A lane's row: K1 LENGTH 16 / 32 / 64, K2 HITS (the lane's steps spread evenly), K3 ROTATE, K4
 * RATE; FX: K1 LENGTH, K2 the effect the keys put, K3 ROTATE; MIX: K1 VARY, K2 GAPS, K3 PICK, K4 CLEAR (five detents left).
 * PRESETS: THE BREAK (24 Dec 2026), BP1-BP16, the presets, SHRED's schemes, the chains, round (playing: at the bar's end). SEL + ARP a BP
 * copied, pasted, a ready one kept; SEL + REC the row empty, again: back. set2.pl[16] / plx[16], pl_cur, pl_off (the BSQ key) */
static const char *const PL_NAME[3][4] = {{"LENGTH", "HITS", "ROTATE", "RATE"}, {"VARY", "GAPS", "PICK", "CLEAR"},
                                          {"LENGTH", "EFFECT", "ROTATE", 0}};
static const char *const PL_LANE[5] = {"KICK", "SNARE", "HAT", "LOOP", "FX"};
static const char *const PL_PICK_NAME[BRK_PL_PICKS] = {"FIRST", "FOLLOW", "CYCLE", "RANDOM"};   /* (2 Dec 2026: MIX K3) */
static const char *const PL_RATE_NAME[BRK_PL_RATES] = {"1/16", "1/8", "1/4", "1/16 X2", "1/16 X3", "1/16 X4", "1/8 X2",
                                                       "1/8 X3"};
#define PL_FXN 18u                       /* (the FX row's effects: brk.h brk_poly_fx's bytes) */
static const char *const PL_FX_NAME[PL_FXN] = {"REVERSE", "ROLL 1/4", "ROLL 3/16", "ROLL 1/8", "ROLL 3/32", "ROLL 1/8T",
                                               "ROLL 1/16", "ROLL 1/16T", "ROLL 1/32", "ROLL 1/64", "RISE", "RUSH",
                                               "DIVE", "OCT DOWN", "OCT UP", "CUT", "REST", "STOP"};
static const uint8_t PL_FX_V[PL_FXN] = {0x80u, 1u << 3, 2u << 3, 3u << 3, 4u << 3, 5u << 3, 6u << 3, 7u << 3, 8u << 3,
                                        9u << 3, 10u << 3, 11u << 3, 12u << 3, 13u << 3, 14u << 3, 15u << 3, 6u, 7u};
static uint8_t pl_fxsel;                 /* (the effect the FX row's keys put, PL_FX_*) */
static void pl_name(uint32_t c, char *t)  /* (BP1-BP16, a ready one's name, THE BREAK) */
{
    uint32_t i = 0u;
    const char *n = c == PL_THEBREAK ? PL_NAME0 : "BP";
    if (c != PL_THEBREAK && (c %= PL_WHEEL) >= PL_PATS)
        n = c < PL_PATS + PL_NPRE ? PL_PRE[c - PL_PATS].name
            : c < PL_PATS + PL_NPRE + PL_NSCH ? PL_SCH_NAME[c - PL_PATS - PL_NPRE]
                                              : PL_NEW[c - PL_PATS - PL_NPRE - PL_NSCH].name;
    for (; n[i] && i < 11u; i++)
        t[i] = n[i];
    t[i] = 0;
    if (c < PL_PATS)                     /* (1 Dec 2026, FLEXOR: BP1-BP16, "pour break pattern": never SEQ's P1-P64) */
        int_text((int32_t)c + 1, t + 2);
}
/* PRESETS' wheel by places: 0 THE BREAK, then the codes, then the chains, w in all. The one after `at`, round; bare 0: never THE BREAK (REC +
 * ALGORITHM on another page: a detent too many, made live, never puts BRK SEQ to sleep) */
static uint32_t pl_place(uint32_t c) { return c == PL_THEBREAK ? 0u : 1u + pl_pos(c); }
static uint32_t pl_at(uint32_t at) { return at ? pl_ord(at - 1u) : PL_THEBREAK; }
static uint32_t pl_round(uint32_t at, int32_t d, uint32_t w, int bare)
{
    at = (at + (d > 0 ? 1u : w - 1u)) % w;
    return at || bare ? at : d > 0 ? 1u : w - 1u;
}
static uint32_t pl_turn(uint32_t c, int32_t d) { return pl_at(pl_round(pl_place(c), d, 1u + PL_WHEEL, PL_PAGE)); }   /* (without the chains) */
#define PL_MIX 20u                       /* (ui.plane: lane * 4 + bar (lanes K S H L FX), or the MIX row) */
#define PL_FXL 4u
static uint8_t pl_dummy;
static uint8_t *pl_lenp(uint32_t l) { return l < 3u ? &poly_now->len[l] : &polyx_now->len[l > 3u]; }
static uint8_t *pl_ratep(uint32_t l) { return l < 3u ? &poly_now->rate[l] : l == 3u ? &polyx_now->rate : &pl_dummy; }
static uint8_t *pl_lb(uint32_t l) { return l < 3u ? poly_now->st[l] : polyx_now->l; }
static uint32_t pl_n(uint32_t l) { return pl_steps(*pl_lenp(l % 5u)); }
static uint32_t pl_bars(uint32_t l) { return pl_n(l) > 16u ? pl_n(l) / 16u : 1u; }   /* (1-16 steps: one bar, drawn whole) */
static uint32_t pl_row(void)             /* the row, made valid (a lane shortened: its first bar) */
{
    uint32_t r = ui.plane;
    if (r >= PL_MIX)
        return PL_MIX;
    return r % 4u < pl_bars(r / 4u) ? r : r & ~3u;
}
static const char *const PE_NAME[4] = {"PRESET", "BRK FLT", "DRUM FLT", "PICK"};   /* (5 Dec 2026: BEGINNER's BRK SEQ) */
static const char *pl_kname(int i)       /* (the row's knobs' names) */
{
    uint32_t r = pl_row();
    if (NOVICE)
        return PE_NAME[i & 3];
    return PL_NAME[r >= PL_MIX ? 1 : r / 4u == PL_FXL ? 2 : 0][i & 3];
}
static int pl_get(uint32_t l, uint32_t s)
{
    if (l == PL_FXL)
        return polyx_now->fx[s & 63u] != 0u;
    return pl_lb(l)[s >> 3 & 7u] >> (s & 7u) & 1;
}
static void pl_put(uint32_t l, uint32_t s, int on)
{
    uint8_t *b = pl_lb(l);
    if (on)
        b[s >> 3 & 7u] |= (uint8_t)(1u << (s & 7u));
    else
        b[s >> 3 & 7u] &= (uint8_t)~(1u << (s & 7u));
}
static uint32_t pl_val(uint32_t l, uint32_t s) { return l == PL_FXL ? polyx_now->fx[s & 63u] : (uint32_t)pl_get(l, s); }   /* (a
                                          * step as it is written: on or off, the FX row's its effect) */
static void pl_vput(uint32_t l, uint32_t s, uint32_t v)
{
    if (l == PL_FXL)
        polyx_now->fx[s & 63u] = (uint8_t)v;
    else
        pl_put(l, s, v != 0u);
}
static uint32_t pl_hits(uint32_t l)      /* (the steps on in what the lane plays) */
{
    uint32_t s, h = 0u, n = pl_n(l);
    for (s = 0; s < n; s++)
        h += (uint32_t)pl_get(l, s);
    return h;
}
static int32_t pl_step_now(const brk_status_t *st, uint32_t l)   /* (the lane's step playing, -1 stopped) */
{
    static const uint8_t DIV[BRK_PL_RATES] = {1u, 2u, 4u, 1u, 1u, 1u, 2u, 2u};
    uint32_t div = DIV[*pl_ratep(l) % BRK_PL_RATES], pos = bt_bpos(st->pat_pos);   /* (BREAK
                                          * TIME HALF: the break's own 16ths, as the engine counts them, 2 Dec 2026) */
    if (!st->playing)
        return -1;
    return (int32_t)(pos / div % pl_n(l));
}
static uint32_t pl_own(uint32_t g[4])   /* THE BREAK, an empty BP: the break's own hits, a bit a 16th on their role's lane
                                          * (K S H, else LOOP: PICK FOLLOW plays them as the loop does); 0: not empty */
{
    const brk_break_t *b = brk_get_break();
    uint32_t s;
    int k;
    g[0] = g[1] = g[2] = g[3] = 0u;
    if (pl_is_pre || !b || !pl_empty(poly_now, polyx_now))
        return 0u;
    for (s = 0; s < 32u; s++)
        if ((k = brk_slice_at(s)) >= 0) {
            uint32_t r = b->roles[k & (int)(BRK_MAX_SLICES - 1u)];
            g[r & 2u ? 1u : r & 1u ? 0u : r & 4u ? 2u : 3u] |= 1u << s;
        }
    return 1u;
}
static void pl_from_break(void)          /* (the first step on THE BREAK, on an empty BP: it starts from the break) */
{
    uint32_t g[4], l, s;
    if (pl_own(g))
        for (l = 0; l < 4u; l++)
            for (s = 0; s < 32u; s++)
                if (g[l] >> s & 1u)
                    pl_bit(l < 3u ? poly_now->st[l] : polyx_now->l, s);
}
static void pl_changed(void)             /* (an edit: heard at once, BRK SEQ on again as a CHAOS knob turns CHAOS on) */
{
    set2.pl_off &= (uint8_t)~1u;
    poly_push();
    set_dirty = 1u;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static uint32_t pl_kept;                 /* (when it said KEPT AS, ms: the next detents leave it there a moment, the card has the value) */
static int pl_keep(void)                 /* a touch on a ready one, on THE BREAK: it goes on as the first empty BP, this pattern's. 0: none is
                                          * empty, and THE BREAK stays (a ready one is heard as changed until another is loaded) */
{
    uint32_t to, c = pl_in(), pk = pl_pick();
    char t[16] = PL_KEPT, n[12];
    if (c < PL_PATS)
        return 1;
    for (to = 0; to < PL_PATS && !pl_empty(&set2.pl[to], &set2.plx[to]); to++)
        ;
    if (to >= PL_PATS) {
        app_say(PL_FULL, PL_FULL2);
        if (c == PL_THEBREAK)
            pl_scr_at = 0xFFu;
        return c != PL_THEBREAK;
    }
    set2.pl[to] = *poly_now;
    set2.plx[to] = *polyx_now;
    pl_set(to);
    pl_pick_put(pk);                     /* (its PICK with it: the same slices heard) */
    pl_scr_at = 0xFFu;
    pl_assign();
    pl_name(c, n);
    int_text((int32_t)to + 1, t + sizeof PL_KEPT - 1u);
    app_say(t, n);
    pl_kept = plat_ms();
    return 1;
}
static void pe_value(int i, char *t);
static void pe_turn(int i, int32_t d);
static void poly_value(int i, char *t)
{
    const pl_pat_t *p = poly_now;
    if (NOVICE) {
        pe_value(i, t);
        return;
    }
    uint32_t r = pl_row(), l = r / 4u;
    t[0] = 0;
    if (r < PL_MIX) {
        if (i == 0)
            int_text((int32_t)pl_n(l), t);
        else if (i == 1 && l == PL_FXL)
            text_cat(t, PL_FX_NAME[pl_fxsel % PL_FXN]);
        else if (i == 1)
            int_text((int32_t)pl_hits(l), t);
        else if (i == 2)
            text_cat(t, "< >");
        else if (l == PL_FXL)
            text_cat(t, "-");
        else
            text_cat(t, PL_RATE_NAME[*pl_ratep(l) % BRK_PL_RATES]);
        return;
    }
    if (i == 0) {
        int_text((int32_t)(p->vary > 20u ? 20u : p->vary) * 5, t);
        text_cat(t, "%");
    } else if (i == 1)
        text_cat(t, p->gaps & 1u ? "BREAK" : "HOLD");
    else if (i == 2)
        text_cat(t, PL_PICK_NAME[pl_pick()]);
    else
        text_cat(t, "< 5X");
}
static const char *poly_wait(uint32_t k)   /* (what row's knob k waits for: a step written; on an empty BP a LENGTH, a RATE may come first) */
{
    uint32_t r = pl_row();
    if (r < PL_MIX && r / 4u == PL_FXL && k == 1u)
        return 0;                        /* (the effect the keys put) */
    if (pl_in() == PL_THEBREAK || (r >= PL_MIX ? k < 3u && pl_empty(poly_now, polyx_now) : k == 2u && !pl_hits(r / 4u)))
        return PL_STEP;
    return 0;
}
static uint8_t pl_clr_n;                 /* (MIX's CLEAR: detents left, within 2 s of each other) */
static uint32_t pl_clr_t;
static void poly_turn(int i, int32_t d)
{
    uint32_t r = pl_row(), l = r / 4u, n, s;
    int32_t sg = d > 0 ? 1 : -1;
    const char *w;
    pl_pat_t *p;
    char t[16], nm[24];
    if (NOVICE) {
        pe_turn(i, d);
        return;
    }
    if ((w = poly_wait((uint32_t)i)) != 0) {   /* (a black key held, the Studio: page_turn asked it before) */
        foot_say(w);
        return;
    }
    p = poly_now;
    if (r < PL_MIX && i == 0) {          /* LENGTH: 16 32 64; longer, the new bars as the first (when empty) */
        uint32_t was = pl_n(l), at = was < 16u ? was - 1u : was == 16u ? 15u : was == 32u ? 16u : 17u, e = 0u;   /* (1-15, then
                                          * 16 32 64, 2 Dec 2026) */
        at = (uint32_t)clamp((int32_t)at + sg, 0, 17);
        *pl_lenp(l) = pl_code(at < 15u ? at + 1u : 16u << (at - 15u));
        for (s = was; s < pl_n(l); s++)
            e |= pl_val(l, s);
        if (!e && was >= 16u)            /* (a whole bar more: a copy of the bars before; under 16, the steps as they were) */
            for (s = was; s < pl_n(l); s++)
                pl_vput(l, s, pl_val(l, s % was));
    } else if (r < PL_MIX && i == 1 && l == PL_FXL)   /* FX: the effect the keys put */
        pl_fxsel = (uint8_t)clamp((int32_t)(pl_fxsel % PL_FXN) + sg, 0, PL_FXN - 1);
    else if (r < PL_MIX && i == 1) {     /* HITS: the lane rewritten, h steps spread evenly (the first on step 1) */
        uint32_t h = (uint32_t)clamp((int32_t)pl_hits(l) + sg, 0, (int32_t)pl_n(l));
        n = pl_n(l);
        for (s = 0; s < n; s++)
            pl_put(l, s, h && (s * h) % n < h);
    } else if (r < PL_MIX && i == 2) {   /* ROTATE: the lane a step later (right) or earlier */
        uint8_t b[64];
        n = pl_n(l);
        for (s = 0; s < n; s++)
            b[s] = (uint8_t)pl_val(l, s);
        for (s = 0; s < n; s++)
            pl_vput(l, s, b[(s + (sg > 0 ? n - 1u : 1u)) % n]);
    } else if (r < PL_MIX) {
        if (l == PL_FXL)
            return;
        *pl_ratep(l) = (uint8_t)clamp((int32_t)(*pl_ratep(l) % BRK_PL_RATES) + sg, 0, BRK_PL_RATES - 1);
    } else if (i == 0)
        p->vary = (uint8_t)clamp((int32_t)p->vary + sg, 0, 20);
    else if (i == 1)
        p->gaps = (uint8_t)((p->gaps & ~1u) | (d > 0 ? 1u : 0u));
    else if (i == 2)                     /* (2 Dec 2026, FLEXOR: PICK, which slice of the role: FIRST FOLLOW CYCLE RANDOM) */
        pl_pick_put((uint32_t)clamp((int32_t)pl_pick() + sg, 0, BRK_PL_PICKS - 1));
    else {                               /* (K4) CLEAR, five detents left: a BP as new, 32 steps; a ready one as it comes */
        uint32_t now = plat_ms();
        if (d > 0 || now - pl_clr_t > 2000u)
            pl_clr_n = 0u;
        pl_clr_t = now;
        if (d > 0)
            return;
        if (++pl_clr_n < 5u) {
            nm[0] = '<', nm[1] = ' ';
            int_text(5 - (int32_t)pl_clr_n, nm + 2);
            text_cat(nm, " MORE");
            app_say("CLEAR", nm);
            return;
        }
        pl_clr_n = 0u;
        pl_name(pl_in(), t);
        app_say(pl_is_pre ? PL_BACK : "BRK SEQ CLEAR", t);
        if (pl_is_pre)
            pl_scr_at = 0xFFu;
        else
            pl_blank(p, polyx_now);
        pl_changed();
        return;
    }
    poly_value(i, t);
    nm[0] = 0;
    if (r < PL_MIX) {
        text_cat(nm, PL_LANE[l]);
        text_cat(nm, " ");
    }
    text_cat(nm, pl_kname(i));
    if (pl_in() >= PL_PATS || plat_ms() - pl_kept >= 1300u)
        app_say(nm, t);
    if (r < PL_MIX && i == 1 && l == PL_FXL)   /* (the effect picked: nothing changed yet) */
        ui.redraw |= RG_BLOCKS | RG_FOOT;
    else {
        if (r < PL_MIX || i != 2)        /* (an edit on a ready one: it goes on as the first empty BP; PICK's is the ready ones') */
            (void)pl_keep();
        pl_changed();
    }
}
static void pl_row_say(void)
{
    uint32_t r = pl_row();
    char t[12];
    t[0] = 0;
    if (r < PL_MIX) {
        text_cat(t, "BAR ");
        int_text(r % 4u + 1u, t + 4);
    }
    app_say(r < PL_MIX ? PL_LANE[r / 4u] : "MIX", t);
}
static uint8_t pl_dbar;                  /* (the bar shown: the row's; MIX keeps the bar it was reached from) */
static void poly_row_turn(int32_t d)     /* ALGORITHM: the row, bar by bar, MIX after each window's two bars (K S H L FX
                                          * of bar 1, of bar 2, MIX, then bars 3 and 4 ..), round (2 Dec 2026, FLEXOR: MIX on every page, no
                                          * scrolling down to reach it) */
{
    uint8_t o[PL_MIX + 8u], ob[PL_MIX + 8u];
    uint32_t r = pl_row(), n = 0u, b, l, at = 0u, nb = 1u;
    for (l = 0; l < 5u; l++)
        nb = pl_bars(l) > nb ? pl_bars(l) : nb;
    for (b = 0; b < nb; b++) {           /* (5 Dec 2026, FLEXOR: the left bar's rows, then the right bar's, then MIX,
                                          * then the next window's: bars 3-4) */
        for (l = 0; l < 5u; l++)
            if (b < pl_bars(l)) {
                ob[n] = (uint8_t)b;
                o[n++] = (uint8_t)(l * 4u + b);
            }
        if (pl_v16() || b % 2u == 1u || b == nb - 1u) {   /* (the 16 view: MIX after each bar) */
            ob[n] = (uint8_t)(pl_v16() ? b : b & ~1u);
            o[n++] = PL_MIX;
        }
    }
    while (at < n && !(o[at] == r && (r != PL_MIX || ob[at] == pl_dbar % nb)))
        at++;
    at = (at % n + (d > 0 ? 1u : n - 1u)) % n;
    ui.plane = o[at];
    pl_dbar = ob[at];
    pl_row_say();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void poly_bar_turn(int32_t d)     /* (4 Dec 2026, FLEXOR: "si je veux bosser sur les 4 bars ... je suis obligé de
                                          * défiler ... un raccourci"; his pick: SELECT on BRK SEQ the bar, the lane kept,
                                          * round within the lane's bars; MIX: the bar its page shows; the tempo SEL + SELECT) */
{
    uint32_t r = pl_row(), nb = 1u, l;
    for (l = 0; l < 5u; l++)
        nb = pl_bars(l) > nb ? pl_bars(l) : nb;
    if (r >= PL_MIX)
        pl_dbar = (uint8_t)((pl_dbar % nb + (d > 0 ? 1u : nb - 1u)) % nb);
    else {
        uint32_t ln = r / 4u, n = pl_bars(ln), b = (r % 4u + (d > 0 ? 1u : n - 1u)) % n;
        ui.plane = (uint8_t)(ln * 4u + b);
        pl_dbar = (uint8_t)b;
    }
    pl_row_say();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static uint8_t pl_next = PL_SAME;        /* (PRESETS playing: the pattern asked, in at the bar's end) */
static int poly_pick_at_drop(int32_t d);   /* (scene.c: a build running, the BRK SEQ pattern picked for the drop) */
/* (8 Dec 2026, FLEXOR: "des chains de break pattern pour chaîner des patterns de break ... B1 jusqu'à B8") chain c of
 * BRK SEQ patterns picked on BRK SEQ's wheel (after its patterns and presets): its first in at the bar's end (stopped,
 * or already playing: at once), each place then played for its own bars (its longest lane), round */
static void bchain_pick(uint32_t c)
{
    int32_t r = chain_after(kfxm.bchn, c, 7u);
    uint32_t code;
    char t[4];
    chain_name(t, 1, c);
    bch_pend = (int8_t)c;
    ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
    if (r < 0) {
        app_say(t, "EMPTY");
        return;
    }
    code = (uint32_t)kfxm.bchn[c][r] - 1u;
    if (playing_now() && code != pl_in()) {
        pl_next = (uint8_t)code;
        app_say("NEXT BRK CHAIN", t);
        return;
    }
    pl_next = PL_SAME;
    pl_set(code);
    bch_run = (int8_t)c;
    bch_pos = (int8_t)r;
    bch_pend = -1;
    bch_bars = 0u;
    app_say("BRK CHAIN", t);
}
static uint32_t bch_len(void)            /* (the BRK SEQ pattern playing's bars: its longest lane, one at least) */
{
    uint32_t l, b = 1u;
    for (l = 0u; l < 5u; l++)
        if (pl_bars(l) > b)
            b = pl_bars(l);
    return b;
}
static void poly_preset_turn(int32_t d)  /* PRESETS: THE BREAK (on this page alone), BP1-BP16, the presets and SHRED's schemes, then the
                                          * chains B1-B8, round (a wheel) */
{
    const int ch = !MS_NOCHAIN && !MS_NOBCH;
    uint32_t w = 1u + PL_WHEEL + (ch ? 8u : 0u), at = ch && bch_pend >= 0 ? 1u + PL_WHEEL + (uint32_t)bch_pend : pl_next != PL_SAME ? pl_place(pl_next)
                 : ch && bch_run >= 0 ? 1u + PL_WHEEL + (uint32_t)bch_run : pl_place(pl_in());
    uint32_t n;
    char t[12];
    int pre;
    if (poly_pick_at_drop(d))            /* (1 Dec 2026, FLEXOR: as the kick and the break, in a build: at the drop) */
        return;
    at = pl_round(at, d, w, PL_PAGE);
    if (ch && at > PL_WHEEL) {
        bchain_pick(at - 1u - PL_WHEEL);
        return;
    }
    n = pl_at(at);
    pre = n - PL_PATS < PL_WHEEL - PL_PATS;
    bch_run = bch_pend = -1;             /* (a pattern by hand: no chain) */
    pl_name(n, t);
    if (playing_now() && n != pl_in()) {
        pl_next = (uint8_t)n;
        app_say(pre ? "PRESET NEXT" : "BRK SEQ NEXT", t);
    } else {
        pl_next = PL_SAME;
        pl_set(n);
        pl_assign();
        set_dirty = 1u;
        app_say(pre ? "BRK SEQ PRESET" : n < PL_PATS && pl_empty(poly_now, polyx_now) ? "BRK SEQ EMPTY" : "BRK SEQ", t);
    }
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void pl_key(void)                 /* the BSQ key: BRK SEQ off, on again. On THE BREAK the BRK SEQ pattern of before it heard, again: THE
                                          * BREAK; the pattern's own stays THE BREAK */
{
    char t[12];
    if (pl_bare) {
        pl_bare ^= 2u;
        set2.pl_off &= (uint8_t)~1u;
    } else
        set2.pl_off ^= 1u;
    poly_push();
    set_dirty = 1u;
    pl_name(pl_in(), t);
    app_say(poly_off || pl_bare == 1u ? "BRK SEQ OFF" : pl_empty(poly_now, polyx_now) ? "BRK SEQ EMPTY" : "BRK SEQ", t);
    ui.redraw |= RG_FOOT | RG_BLOCKS;
}
static void poly_frame(const brk_status_t *st)   /* (main.c each frame: the pattern asked in on the bar's last 16th) */
{
    int last = st->playing && st->bar64 >= 0 && (bt_bpos(st->pat_pos) & 15u) == 15u;
    static uint16_t seen = 0xFFFFu;
    uint8_t d = 1u;
    if (st->bar64 >= 0) {                /* (16 Dec 2026: a restart playing, HOME + PLAY or a MIDI Start, or PLAY again:
                                          * the count back to 0; the bar's end where it was counted (the first bar's, 15)
                                          * counted again, not taken for the same one: a BRK CHAIN's place, and its drop,
                                          * a bar late. The engine's count of restarts, not the count gone back: the
                                          * outside clock's far-off fix puts it a few 16ths back, a bar's end replayed
                                          * then never counted twice) */
        if (st->resets != seen)
            bch_at = (uint16_t)(st->play_pos - 3u);
        seen = st->resets;
    }
    bch_nrow = (!MS_NOCHAIN && !MS_NOBCH && bch_run >= 0) ? (int8_t)chain_after(kfxm.bchn, (uint32_t)bch_run, (uint32_t)bch_pos) : (int8_t)-1;
    if (bch_run < 0)
        bch_arm = 0u;
    if ((!MS_NOCHAIN && !MS_NOBCH && bch_run >= 0) && last && (uint16_t)(st->play_pos - bch_at) > 2u) {   /* (8 Dec 2026: a BRK CHAIN, its place's
                                          * bars counted; once a bar's last 16th, which is two of the tempo's in HALF:
                                          * by play_pos, a pattern's restart never mistaken for it, 15 Dec 2026) */
        bch_at = st->play_pos;
        if (++bch_bars >= bch_len() && pl_next == PL_SAME && bch_nrow >= 0 && bch_nrow != bch_pos) {
            pl_next = (uint8_t)(kfxm.bchn[bch_run][bch_nrow] - 1u);
            bch_arm = 1u;
        }
        if (!MS_NOLAND && ch_dm && ch_drow >= 8 && (uint16_t)(ch_dt - st->play_pos) <= 2u && (pl_next == PL_SAME || bch_arm)) {
            bch_nrow = (int8_t)(ch_drow & 7);   /* (15 Dec 2026: BRK CHAIN's drop: its place in on the drop, the
                                          * chain on from there) */
            pl_next = (uint8_t)(kfxm.bchn[bch_run][bch_nrow] - 1u);
            bch_arm = 1u;
        }
    }
    if (pl_next == PL_SAME || (st->playing && !last))
        return;
    if (!MS_NOCHAIN && !MS_NOBCH && bch_arm) {                       /* (the chain's own: its place on; nothing to keep) */
        d = set_dirty;
        bch_pos = bch_nrow;
        bch_bars = 0u;
        bch_arm = 0u;
    } else if ((!MS_NOCHAIN && !MS_NOBCH && bch_pend >= 0) && chain_after(kfxm.bchn, (uint32_t)bch_pend, 7u) >= 0 &&
               pl_next == kfxm.bchn[bch_pend][chain_after(kfxm.bchn, (uint32_t)bch_pend, 7u)] - 1u) {
        bch_run = bch_pend;              /* (the chain picked: its first in) */
        bch_pos = (int8_t)chain_after(kfxm.bchn, (uint32_t)bch_pend, 7u);
        bch_bars = 0u;
        bch_at = st->play_pos;           /* (24 Dec 2026: from the next bar: this one's end, counted for it, cut its
                                          * first place a bar short) */
        bch_pend = -1;
    } else
        bch_run = bch_pend = -1;
    pl_set(pl_next);
    if (bch_run < 0)
        pl_assign();                     /* (a chain's patterns never become a pattern's own) */
    pl_next = PL_SAME;
    set_dirty = d;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void pl_toggle(uint32_t l, uint32_t s);
static void poly_key(uint32_t i)         /* a white key: the row's step on or off (FX: the effect picked put or taken) */
{
    uint32_t r = pl_row();
    if (r < PL_MIX)
        pl_toggle(r / 4u, (r % 4u) * 16u + (i & 15u));
}
static void pl_toggle(uint32_t l, uint32_t s)   /* (lane l's step s; the Studio's grid too, studio.c edx_view) */
{
    if (l >= 5u || s >= pl_n(l))         /* (a lane under 16 steps: its keys 1 .. n) */
        return;
    pl_from_break();
    if (l == PL_FXL) {
        uint8_t *f = &polyx_now->fx[s & 63u], v = PL_FX_V[pl_fxsel % PL_FXN];
        if (v == 0x80u)
            *f ^= 0x80u;
        else if (v < 8u)
            *f = (uint8_t)((*f & 7u) == v ? *f & ~7u : (*f & ~7u) | v);
        else
            *f = (uint8_t)((*f & 0x78u) == v ? *f & ~0x78u : (*f & ~0x78u) | v);
    } else
        pl_put(l, s, !pl_get(l, s));
    if (pl_keep())
        pl_changed();
}
static uint32_t poly_keys_lit(const brk_status_t *st, int8_t *head)   /* (seq.c keys_lit: the row's steps, the step playing) */
{
    uint32_t r = pl_row(), l = r / 4u, m = 0u, i;
    int32_t now;
    if (r >= PL_MIX)
        return 0u;
    for (i = 0; i < 16u && (r % 4u) * 16u + i < pl_n(l); i++)
        m |= (uint32_t)pl_get(l, (r % 4u) * 16u + i) << i;
    now = pl_step_now(st, l);
    if (now >= 0 && (uint32_t)now / 16u == r % 4u)
        *head = (int8_t)(now % 16);
    return m;
}
static const char *pl_fx_mark(uint32_t f)   /* (an FX step's letter on the page) */
{
    uint32_t c = f >> 3 & 15u;
    if ((f & 7u) == 6u)
        return "_";
    if ((f & 7u) == 7u)
        return "S";
    if (c >= 1u && c <= 9u)
        return "R";
    if (c >= 10u && c <= 12u)
        return c == 10u ? "^" : c == 11u ? "U" : "V";
    if (c == 13u || c == 14u)
        return c == 13u ? "-" : "+";
    if (c == 15u)
        return "C";
    return f & 0x80u ? "<" : "";
}
/* the page, y 64..205 in three strips (1 Dec 2026, FLEXOR: "le but, c'est de tout voir": the wave 44..63 above it, the
 * cards alone under it, no black keys' row): a line (the pattern, ON / OFF, the next asked, the bar shown), then one bar of every
 * lane (K S H L FX, the bar the row the keys edit is in; a lane shorter: its own bar round, dim), 16 steps across, the
 * beats apart; the steps on in the lane's colour, the step playing white, the row the keys edit outlined; the FX row its
 * effects' letters; then MIX's row, its VARY and GAPS */
static void poly_strip(const brk_status_t *st, int32_t top)
{
    /* (3 Dec 2026, FLEXOR: "pareil pour les couleurs du séquenceur de break": K S H in the drums' colours, as SEQ's
     * BAR; L the break's own loop green, FX violet) */
    const uint16_t LC[5] = {DR_COL[0], DR_COL[1], DR_COL[2], RGB(120, 220, 110), DR_COL[3]};
    static const char *const LT[5] = {"K", "S", "H", "L", "FX"};
    const pl_pat_t *p = poly_now;
    const plx_t *x = polyx_now;
    uint32_t l, s, r = pl_row(), nb = 1u;
    uint32_t gm[4], ow = pl_own(gm);
    int32_t y0 = 79, h = 19, y;          /* (the lanes 19 rows each, MIX 31 below them: 2 Dec 2026) */
    char t[24];
    for (l = 0; l < 5u; l++)
        nb = pl_bars(l) > nb ? pl_bars(l) : nb;
    if (r < PL_MIX)
        pl_dbar = (uint8_t)(r % 4u);
    pl_dbar = (uint8_t)(pl_dbar % nb);
    cv_oy = -top;
    {                                    /* (the pattern or the preset, ON / OFF, the next asked, the bar: the whole line
                                          * above the rows' outline, never under it; BAR n/N at the right, the words
                                          * before it shortened until they fit: PRESET left out, NEXT as >) */
        char u[8], nm[24], nx[24];
        const char *st_ = poly_off ? OFF_BSQ : pl_in() == PL_THEBREAK ? PL_RAW : ow ? PL_EMPTY : "ON";
        const felucca_font_t *sf = poly_off ? &FONT_T : &FONT_XS;
        int32_t xx = 4, bx, need, pre = pl_is_pre, nxw = 0;
        t[0] = 0;
        text_cat(t, "BAR ");
        int_text(pl_dbar + 1u, u);
        text_cat(t, u);
        text_cat(t, "/");
        int_text((int32_t)nb, u);
        text_cat(t, u);
        bx = 237 - text_w(&FONT_XS, t);
        cv_text(bx, 63, &FONT_XS, t, nb > 1u ? C_WHITE : C_DIM);
        pl_name(pl_in(), nm);
        nx[0] = 0;
        if (pl_next != PL_SAME)
            pl_name(pl_next, nx);
        need = text_w(&FONT_XS, nm) + 6 + text_w(sf, st_) + 6;
        if (nx[0])
            nxw = text_w(&FONT_XS, nx) + text_w(&FONT_XS, "NEXT") + 4;
        if (pre && xx + text_w(&FONT_XS, "PRESET") + 4 + need + nxw > bx - 4)
            pre = 0;
        if (pre)
            xx = cv_text(xx, 63, &FONT_XS, "PRESET", C_AMB) + 4;
        xx = cv_text(xx, 63, &FONT_XS, nm, C_WHITE) + 6;
        xx = cv_text(xx, 63 + (sf == &FONT_T), sf, st_, poly_off || ow ? C_GRAY : C_HI) + 6;   /* (OFF BY THE BSQ KEY: its Q clear of the frame) */
        if (nx[0] && xx + text_w(&FONT_XS, ">") + 4 + text_w(&FONT_XS, nx) <= bx - 4) {
            xx = cv_text(xx, 63, &FONT_XS, xx + nxw > bx - 4 ? ">" : "NEXT", C_DIM) + 4;
            cv_text(xx, 63, &FONT_XS, nx, C_AMB);
        }
    }
    if (pl_v16()) {                      /* (6 Dec 2026, FLEXOR: SYSTEM › DISPLAY's BRK SEQ 16: one bar across the screen,
                                          * as before 5 Dec 2026; the row framed white, its letter filled) */
        for (l = 0; l < 5u; l++) {
            uint32_t b = pl_dbar % pl_bars(l);
            int own = b == pl_dbar, now = pl_step_now(st, l);
            int sel = r == l * 4u + b;
            y = y0 + (int32_t)l * h;
            if (sel) {
                cv_rect(0, y - 1, 240, h + 1, C_WHITE);
                cv_rect(1, y, 238, h - 1, C_LINE);
                cv_rect(1, y, 15, h - 1, LC[l]);
                text_in(1, y, 15, h - 1, LT[l], C_BLACK, 1, 0);
            } else
                text_in(1, y, 15, h - 1, LT[l], own ? LC[l] : C_DIM, 1, 0);
            for (s = 0; s < 16u && s < pl_n(l); s++) {
                uint32_t q = b * 16u + s, n = pl_n(l);
                int32_t xx = 18 + (int32_t)s * 13 + (int32_t)(s / 4u), ww = 12;   /* (16 steps: the beats apart) */
                int on = pl_get(l, q);
                uint16_t c = now == (int32_t)q ? C_WHITE : on ? (own ? LC[l] : C_GRAY)
                             : l < 4u && gm[l] >> (q & 31u) & 1u ? (uint16_t)((LC[l] >> 1) & 0x7BEFu)
                             : sel ? RGB(78, 78, 88) : C_BLOCK;
                if (n < 16u) {           /* (fewer: the steps stretched to the screen's width) */
                    xx = 18 + (int32_t)(s * 222u / n);
                    ww = 18 + (int32_t)((s + 1u) * 222u / n) - xx - 1;
                }
                cv_rect(xx, y + 1, ww, h - 2, c);
                if (l == PL_FXL && on)
                    { LC_LOOSE(1); text_in(xx, y + 1, ww, h - 2, pl_fx_mark(x->fx[q]), C_BLACK, 1, 0); LC_LOOSE(0); }
            }
        }
    } else {                             /* (5 Dec 2026, FLEXOR: "la même vision ... 32 pas ... les deux parties de 16 pas
                                          * séparées ... un encadrement ... sur les 16 pas des 4 rangées ... la ligne sur
                                          * laquelle je suis soulignée"): two bars side by side, the window of the bar the
                                          * row is in (bars 1-2, then 3-4), the bar edited framed over every lane, the
                                          * row underlined; a lane shorter than the window: its own bars round, dim */
        static const int32_t HX[2] = {19, 131};   /* (each half: 16 steps of 6, the beats 2 apart: 102 wide) */
        uint32_t w0 = (pl_dbar / 2u) * 2u, ab = pl_dbar % 2u, hb;
        int on_mix = r >= PL_MIX;
        for (l = 0; l < 5u; l++) {
            int now = pl_step_now(st, l), sel = !on_mix && r / 4u == l;
            y = y0 + (int32_t)l * h;
            if (sel) {
                cv_rect(1, y + 1, 15, h - 2, LC[l]);   /* (15 Dec 2026, FLEXOR: the H "collé au bas de la case": on its ink) */
                text_in(1, y + 1, 15, h - 2, LT[l], C_BLACK, 1, 0);
            } else
                text_in(1, y + 1, 15, h - 2, LT[l], LC[l], 1, 0);
            for (hb = 0; hb < 2u; hb++) {
                uint32_t bb = w0 + hb, nbl = pl_bars(l), b = bb % nbl, n = pl_n(l);
                int own = bb < nbl;
                for (s = 0; s < 16u && s < n; s++) {
                    uint32_t q = b * 16u + s;
                    int32_t xx = HX[hb] + (int32_t)s * 6 + (int32_t)(s / 4u) * 2, ww = 5;
                    int on = pl_get(l, q);
                    uint16_t c = now == (int32_t)q && own ? C_WHITE : on ? (own ? LC[l] : C_GRAY)
                                 : l < 4u && gm[l] >> (q & 31u) & 1u ? (uint16_t)((LC[l] >> 1) & 0x7BEFu)
                                 : sel && hb == ab ? RGB(78, 78, 88) : C_BLOCK;
                    if (n < 16u) {       /* (fewer than 16: the steps stretched over the half) */
                        xx = HX[hb] + (int32_t)(s * 102u / n);
                        ww = HX[hb] + (int32_t)((s + 1u) * 102u / n) - xx - 1;
                    }
                    cv_rect(xx, y + 2, ww, h - 4, c);
                    if (l == PL_FXL && on && ww >= 5)
                        { LC_LOOSE(1); text_in(xx, y + 2, ww, h - 4, pl_fx_mark(x->fx[q]), C_BLACK, 1, 0); LC_LOOSE(0); }
                }
            }
            if (sel) {                   /* (the row edited: underlined under the bar framed) */
                cv_rect(HX[ab] - 1, y + h - 2, 104, 2, C_WHITE);
            }
        }
        cv_rect(126, y0 - 2, 1, 5 * h + 2, C_LINE);   /* (the two halves apart) */
        if (!on_mix) {                   /* (the bar edited framed, its 16 steps over the five rows) */
            int32_t fx = HX[ab] - 3, fy = y0 - 2, fw = 108, fh = 5 * h + 2;
            cv_rect(fx, fy, fw, 1, C_WHITE);
            cv_rect(fx, fy + fh - 1, fw, 1, C_WHITE);
            cv_rect(fx, fy, 1, fh, C_WHITE);
            cv_rect(fx + fw - 1, fy, 1, fh, C_WHITE);
        }
    }
    y = y0 + 5 * h + 1;
    h = 206 - y;                         /* (MIX: to the cards, 31 rows) */
    {                                    /* (2 Dec 2026, FLEXOR: "le bandeau mix ... un autre étage reconnaissable du
                                          * séquenceur", not words noted round it: a band of its own under an amber rule,
                                          * its three settings as framed cells, name and value) */
        static const char *const GN[2] = {"HOLD", "BREAK"};
        const char *cn[4], *cv[4];
        uint16_t cc[4];
        int sel = r == PL_MIX;
        uint32_t i;
        t[0] = 0;
        int_text((int32_t)(p->vary > 20u ? 20u : p->vary) * 5, t);
        text_cat(t, "%");
        cn[0] = "VARY";
        cv[0] = t;
        cc[0] = p->vary ? C_AMB : C_GRAY;
        cn[1] = "GAPS";
        cv[1] = GN[p->gaps & 1u];
        cc[1] = p->gaps & 1u ? C_AMB : C_GRAY;
        if (r / 4u == PL_FXL && r < PL_MIX) {   /* (on the FX row: the effect its keys put) */
            cn[2] = "PUT";
            cv[2] = PL_FX_NAME[pl_fxsel % PL_FXN];
            cc[2] = C_AMB;
        } else {
            cn[2] = "PICK";
            cv[2] = PL_PICK_NAME[pl_pick()];
            cc[2] = pl_pick() ? C_AMB : C_GRAY;
        }
        cn[3] = "CLEAR";
        cv[3] = "< 5X";
        cc[3] = C_GRAY;
        cv_rect(0, y, 240, h, sel ? C_LINE : C_BLOCK);
        cv_rect(0, y - 1, 240, 1, sel ? C_WHITE : C_AMB);
        cv_text(18 - 2 - text_w(&FONT_T, "MIX"), y + 8, &FONT_T, "MIX", sel ? C_WHITE : C_AMB);
        for (i = 0; i < 4u; i++) {       /* (2 Dec 2026, FLEXOR: "rien n'est cadré": a cell a beat, on the steps' own
                                          * columns above, framed alike; its name small on top, its value under it, both
                                          * centred) */
            int32_t cx = 18 + (int32_t)i * 53, cw = 51, vw = text_w(&FONT_XS, cv[i]);
            const felucca_font_t *vf = vw <= cw - 4 ? &FONT_XS : &FONT_T;
            uint16_t fr = sel ? C_WHITE : C_GRAY;
            vw = text_w(vf, cv[i]);
            cv_rect(cx, y + 1, cw, h - 2, fr);
            cv_rect(cx + 1, y + 2, cw - 2, h - 4, C_BLACK);
            cv_text(cx + (cw - text_w(&FONT_T, cn[i])) / 2, y + 3, &FONT_T, cn[i], C_DIM);
            cv_text(cx + (cw - vw) / 2, y + 13, vf, cv[i], sel ? C_WHITE : cc[i]);
        }
    }
    cv_oy = 0;
}
/* (5 Dec 2026, FLEXOR: "rajoute break seq en mode presets") BEGINNER's BRK SEQ: no grid, no editing. K1 (and PRESETS)
 * the built-in presets in the wheel's order, OFF at the left end (the BSQ key's switch); K2 BRK FLT and K3 DRUM FLT as
 * on PERFORM; K4 PICK. The picture: the preset's name large, its K S H L lanes drawn as they play. A preset picked while
 * playing comes in at the bar's end (poly_frame), as PRESETS in EXPERT; from OFF at once */
#define PE_N (PL_WHEEL - PL_PATS)
static uint32_t pe_pos(void)             /* (0 OFF or a BP pattern, 1.. the presets' places) */
{
    uint32_t c = pl_next < PL_WHEEL ? pl_next : set2.pl_cur % PL_WHEEL;
    if ((poly_off && pl_next >= PL_WHEEL) || c < PL_PATS)
        return 0u;
    return pl_pos(c) - PL_PATS + 1u;
}
static void pe_value(int i, char *t)
{
    t[0] = 0;
    if (i == 0) {
        if (!poly_heard())               /* (off, or an empty BP pattern: nothing played) */
            text_cat(t, "OFF");
        else
            pl_name(set2.pl_cur, t);
    } else if (i == 1)
        brk_flt_text(t);
    else if (i == 2)
        kick_flt_text(t);
    else
        text_cat(t, PL_PICK_NAME[pl_pick()]);
}
static void pe_turn(int i, int32_t d)
{
    int32_t sg = d > 0 ? 1 : -1;
    char t[16];
    if (i == 1) {
        brk_flt_turn(d);
        return;
    }
    if (i == 2) {
        kick_flt_turn(d);
        return;
    }
    if (i == 3) {
        pl_pick_put((uint32_t)clamp((int32_t)pl_pick() + sg, 0, BRK_PL_PICKS - 1));
        poly_push();
        set_dirty = 1u;
        app_say("PICK", PL_PICK_NAME[pl_pick()]);
    } else {
        int32_t p = clamp((int32_t)pe_pos() + sg, 0, (int32_t)PE_N);
        brk_status_t st;
        brk_status(&st);
        if (!p) {
            pl_next = 0xFFu;
            set2.pl_off |= 1u;
            poly_push();
            app_say("BRK SEQ", "OFF");
        } else {
            uint32_t n = pl_ord(PL_PATS + (uint32_t)p - 1u);
            pl_name(n, t);
            if (st.playing && !poly_off && n != set2.pl_cur % PL_WHEEL) {
                pl_next = (uint8_t)n;    /* (at the bar's end, poly_frame) */
                app_say("PRESET NEXT", t);
            } else {
                pl_next = 0xFFu;
                set2.pl_off &= (uint8_t)~1u;
                set2.pl_cur = (uint8_t)n;
                pl_assign();
                poly_push();
                app_say("BRK SEQ PRESET", t);
            }
        }
        set_dirty = 1u;
    }
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void draw_pe(void)                /* (y 64..205: the name, its place, the lanes as they play) */
{
    const uint16_t LC[4] = {DR_COL[0], DR_COL[1], DR_COL[2], RGB(120, 220, 110)};
    static const char *const LT[4] = {"K", "S", "H", "L"};
    brk_status_t st;
    char nm[24], u[24];
    int32_t y, top;
    brk_status(&st);
    nm[0] = 0;
    if (!poly_heard())
        text_cat(nm, "OFF");
    else
        pl_name(set2.pl_cur, nm);
    for (top = 64; top < 206; top += 48) {
        uint32_t n = top + 48 > 206 ? (uint32_t)(206 - top) : 48u, l, s;
        cv_begin(240, n, C_BLACK);
        cv_oy = -top;
        cv_text(6, 68, &FONT_XS, "BRK SEQ PRESET", C_AMB);
        u[0] = 0;
        if (pe_pos()) {
            int_text((int32_t)pe_pos(), u);
            text_cat(u, " / ");
            {
                char *e = u;
                while (*e)
                    e++;
                int_text((int32_t)PE_N, e);
            }
        }
        cv_text(234 - text_w(&FONT_XS, u), 68, &FONT_XS, u, C_GRAY);
        if (text2_w(&FONT_B, nm) <= 228)
            cv_text2((240 - text2_w(&FONT_B, nm)) / 2, 82, &FONT_B, nm, !poly_heard() ? C_DIM : C_WHITE);
        else
            cv_text((240 - text_w(&FONT_B, nm)) / 2, 90, &FONT_B, nm, !poly_heard() ? C_DIM : C_WHITE);
        if (pl_next < PL_WHEEL) {
            u[0] = 0;
            text_cat(u, "NEXT ");
            pl_name(pl_next, u + 5);
            cv_text((240 - text_w(&FONT_XS, u)) / 2, 118, &FONT_XS, u, C_AMB);
        }
        for (l = 0; l < 4u; l++) {       /* (the lanes, 32 steps at a time: the window the step playing is in) */
            int32_t now = poly_off ? -1 : pl_step_now(&st, l), w0 = now >= 0 ? now / 32 * 32 : 0;
            uint32_t ln = pl_n(l);
            y = 132 + (int32_t)l * 15;
            cv_text(2, y + 2, &FONT_XS, LT[l], poly_off ? C_DIM : LC[l]);
            for (s = 0; s < 32u; s++) {
                uint32_t k = (uint32_t)w0 + s;
                int32_t x = 12 + (int32_t)s * 7;
                int on = k < ln && pl_get(l, k);
                uint16_t c = k >= ln ? C_BLACK : on ? (poly_off ? C_DIM : LC[l]) : C_BLOCK;
                if ((int32_t)k == now)
                    c = C_WHITE;
                cv_rect(x, y + (s % 4u ? 2 : 0), 6, s % 4u ? 9 : 13, c);
            }
        }
        cv_text(6, 194, &FONT_XS, "K1 / PRESETS: PICK A PRESET", C_GRAY);
        cv_oy = 0;
        cv_blit(0, (uint32_t)top);
    }
}
static void draw_poly(void)
{
    brk_status_t st;
    brk_status(&st);
    int32_t y;
    if (NOVICE) {
        draw_pe();
        return;
    }
    for (y = 64; y < 206; y += 48) {     /* (64..111, 112..159, 160..205: the cards from 206) */
        uint32_t n = y + 48 > 206 ? (uint32_t)(206 - y) : 48u;
        cv_begin(240, n, C_BLACK);
        poly_strip(&st, y);
        cv_blit(0, (uint32_t)y);
    }
}
/* SEL + REC: the sixteen steps in hand empty, a touch as a step is; again within 4 s, nothing written there since: back */
static int pl_clear(void)
{
    static uint8_t was[16], of = PL_SAME, ofr;   /* (the row emptied, whose) */
    static uint32_t at;
    uint32_t r = pl_row(), l = r / 4u, o = r % 4u * 16u, n = pl_n(l), g[4], s, any = 0u;
    const char *say = "";
    if (r >= PL_MIX) {
        foot_say(PL_CLEAR);
        return 1;
    }
    n = n > o + 16u ? 16u : n - o;
    if (pl_own(g))
        any = l < 4u ? g[l] >> (o & 31u) & 0xFFFFu : 0u;   /* (nothing written: the break's own hits) */
    else
        for (s = 0; s < n; s++)
            any |= pl_val(l, o + s);
    if (any) {
        pl_from_break();
        for (s = 0; s < n; s++) {
            was[s] = (uint8_t)pl_val(l, o + s);
            pl_vput(l, o + s, 0u);
        }
        app_say(PL_LANE[l], PL_UNDO);
        if (!pl_keep())
            return 1;
        of = (uint8_t)pl_in();
        ofr = (uint8_t)r;
        at = plat_ms();
        pl_changed();
        return 1;
    }
    if (of == pl_in() && ofr == r && plat_ms() - at < 4000u) {
        for (s = 0; s < n; s++)
            pl_vput(l, o + s, was[s]);
        of = PL_SAME;
        say = "BACK";
        pl_changed();
    } else
        say = PL_EMPTY;
    app_say(PL_LANE[l], say);
    return 1;
}
/* SEL + ARP: a BP copied, on another pasted, its PICK with it; a ready one, or THE BREAK's own hits, into the first empty BP */
static int8_t clip_bp = -1;
static int pl_copy(void)
{
    uint32_t c = pl_in();
    char t[12];
    if (c >= PL_PATS) {
        pl_from_break();
        if (pl_keep())
            pl_changed();
        return 1;
    }
    pl_name(c, t);
    if (clip_bp < 0 || (uint32_t)clip_bp == c) {
        clip_bp = (int8_t)c;
        app_say("COPIED", t);
        return 1;
    }
    set2.pl[c] = set2.pl[clip_bp];
    set2.plx[c] = set2.plx[clip_bp];
    clip_bp = -1;
    app_say("PASTED", t);
    pl_changed();
    return 1;
}
static void chaos_value(int i, char *t)
{
    t[0] = 0;
    if (i >= CHK_GEN)
        pct_text((&set.gen.complexity)[i - CHK_GEN], t);
    else if (CH_NAME[i]) {
        uint32_t v = chk_get((uint32_t)i);
        if (CH_LIST[i] || (!v && i != CHK_SEED))
            text_cat(t, CH_LIST[i] ? CH_LIST[i][v] : "OFF");
        else {
            int_text((int32_t)v, t);
            if (i != CHK_SEED)
                text_cat(t, "%");
        }
    }
}
static void chaos_on(void)               /* (a knob turned here: CHAOS heard again, the CHS key's switch on) */
{
    if (kx2.ch_tag != CH_TAG)
        memset(kx2.chaos, 0, sizeof kx2.chaos);
    kx2.ch_tag = CH_TAG;
    kx2.ch_sw = CH_SW;
}
static void chaos_turn(int i, int32_t d);
static void ch_off_t(uint32_t c, uint8_t i, int32_t d) { (void)c; chaos_turn(i, d); }
static void ch_off_v(uint32_t c, uint8_t i, char *t) { (void)c; chaos_value(i, t); }
static void chaos_turn(int i, int32_t d)
{
    char t[16];
    if (!CH_NAME[i])
        return;
    if (i >= CHK_GEN) {
        float *p = &set.gen.complexity + (i - CHK_GEN);
        *p = knob_f(*p, d, 0.02f, 0.0f, 1.0f);
        changed();
    } else {
        int32_t v, top = CH_TOP[i];
        if ((i == CHK_CHAOS || i == CHK_ROLLS) && off_turn(300u, 0u, i, d, ch_off_t, ch_off_v))
            return;
        if (i < CHK_FILL)
            chaos_on();
        v = (int32_t)chk_get((uint32_t)i);
        if (i == CHK_FILL)               /* (in turning order: OFF, SHUFFLE, the moves; EVERY's OFF first) */
            v = v ? v % (int32_t)BC_SHUF + 1 : 0;
        else if (i == CHK_EVERY)
            v = (v + 1) & 7;
        v = clamp(v + (!CH_LIST[i] ? i == CHK_SEED ? d : d * 2 : d > 0 ? 1 : -1), 0, top);
        if (i == CHK_FILL)
            v = v ? (v + (int32_t)BC_SHUF - 2) % (int32_t)BC_SHUF + 1 : 0;
        else if (i == CHK_EVERY)
            v = (v + 7) & 7;
        if (i >= CHK_LENGTH) {
            top = i == CHK_LENGTH ? 2 : 4;
            v = (set2.bc[3] & ~(3 << top)) | v << top;
        }
        *chk_at((uint32_t)i) = (uint8_t)v;
        if (!i && !v) {                  /* (CHAOS turned to OFF: off, the MATH a style brought too: no knob has it) */
            kx2.chaos[1] = 0u;
            set2.ch[4] &= (uint8_t)~2u;
        }
        if (i == CHK_FILL && v)
            brk_bcore_fire();            /* (picked: heard at the bar's end) */
        chaos_push();
        set_dirty = 1u;
    }
    chaos_value(i, t);
    app_say(CH_NAME[i], t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void chaos_style(uint32_t n)      /* (a style: both parts' settings at once) */
{
    const uint8_t *c = CH_STYLE[n % CH_STYLES];
    chaos_on();
    memcpy(kx2.chaos, c, 4u);
    memcpy(set2.ch, c + 4, 4u);
    set2.ch[4] = (uint8_t)((set2.ch[4] & ~2u) | (c[8] ? 2u : 0u));
    set2.ch[5] = (uint8_t)(n % CH_STYLES + 1u);
    chaos_push();
    set_dirty = 1u;
    app_say("CHAOS STYLE", CH_STYLE_NAME[n % CH_STYLES]);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void chaos_preset_turn(int32_t d)
{
    uint32_t n = set2.ch[5] && set2.ch[5] <= CH_STYLES ? set2.ch[5] - 1u : (d > 0 ? CH_STYLES - 1u : 0u);
    chaos_style((n + (d > 0 ? 1u : CH_STYLES - 1u)) % CH_STYLES);
}
/* when FILL's move comes: by the SHR key (no black key has it: never), every so many bars, never */
static void ch_comes(char *t)
{
    uint32_t e = chk_get(CHK_EVERY), j;
    if (!e) {
        for (j = 0; j < 11u && bk_fn(j) != BKF_BRC && selb_fn(j) != BKF_BRC + 1u && recb_fn(j) != BKF_BRC + 1u; j++)
            ;
        e = j < 11u ? 0u : BC_EV_OFF;
    }
    t[0] = 0;
    text_cat(t, !e ? CH_KEY : e == BC_EV_OFF ? CH_NEVER : CH_COMES);
    if (e && e != BC_EV_OFF) {
        if (e == 6u)
            t[7] = 0;                    /* (COMES: RANDOM) */
        text_cat(t, BC_EVERY_NAME[e]);
    }
}
/* CHAOS's door (ui/page.h, 24 Dec 2026) */
static int ch_here(uint32_t p) { return p < 3u || set.gen.complexity > 0.0f || set.gen.fill > 0.0f; }   /* (the GENERATOR: a save's) */
static const char *ch_name(uint32_t p, uint32_t k) { return CH_NAME[p * 4u + k]; }
static void ch_value(uint32_t p, uint32_t k, char *t) { chaos_value((int)(p * 4u + k), t); }
static float ch_norm(uint32_t p, uint32_t k)
{
    uint32_t i = p * 4u + k;
    return i >= CHK_GEN ? (&set.gen.complexity)[k] : i == CHK_CHAOS || i == CHK_ROLLS ? (float)chk_get(i) * 0.01f : -1.0f;
}
static const char *ch_wait(uint32_t p, uint32_t k)   /* (as brk.c ch_apply reads them; a SHUFFLE throws CHAOS's dice, CHAOS at 0 too) */
{
    uint32_t i = p * 4u + k, shuf = chk_get(CHK_FILL) == BC_SHUF;
    if (i > CHK_FILL && i < CHK_GEN)
        return !chk_get(CHK_FILL) ? CH_FILL : shuf && i >= CHK_LENGTH ? CH_SHUF : 0;
    if (i >= CHK_FILL || i == CHK_CHAOS || i == CHK_ROLLS || kx2.chaos[0] || (i == CHK_WHERE ? kx2.chaos[1] != 0u : shuf) ||
        (i != CHK_TWIST && kx2.chaos[2]))
        return 0;
    return CH_FIRST;
}
static void ch_turn(uint32_t p, uint32_t k, int32_t d) { chaos_turn((int)(p * 4u + k), d); }
static int ch_presets(int32_t d) { chaos_preset_turn(d); return 1; }
/* the loop's 32 16ths as CHAOS plays them: each its role's letter and colour, full when it is another slice than the
 * break's own there, an arrow when backwards, cut in as many when rolled; over them the style and whether it plays, FILL's: when it comes */
static void ch_draw(const brk_status_t *st, uint32_t now)
{
    static const char RL[5][2] = {"K", "S", "H", "P", ""};
    const brk_break_t *b = brk_get_break();
    uint32_t r, i, p = pg_part(), on = (kx2.chaos[0] || kx2.chaos[1] || kx2.chaos[2]) && !chaos_off;
    const char *w = on ? "ON" : chaos_off ? OFF_CHS : "OFF";
    char t[40] = "PRESETS: ";
    (void)st, (void)now;
    if (p == 2u && chk_get(CHK_FILL)) {
        ch_comes(t);
        w = chk_get(CHK_FILL) == BC_SHUF ? "A WHOLE BAR" : "";
    } else if (p == 3u) {
        t[0] = 0;
        w = "";
    }
    text_cat(t, p == 3u ? CH_GENL : p == 2u && chk_get(CHK_FILL) ? "" : set2.ch[5] && set2.ch[5] <= CH_STYLES ? CH_STYLE_NAME[set2.ch[5] - 1u] :
                "A STYLE");
    for (r = 0; r < 2u; r++) {
        int32_t y = r ? 0 : 14;
        cv_begin(240, y + 36, C_BLACK);
        if (!r) {
            cv_text(4, 0, &FONT_XS, t, C_GRAY);
            cv_text(236 - text_w(&FONT_XS, w), 0, &FONT_XS, w, on ? C_AMB : C_DIM);
        }
        for (i = 0; i < 16u; i++) {
            brk_step_t s, o;
            uint32_t k, rl = 4u, n;
            int32_t x = 4 + (int32_t)i * 14 + (int32_t)(i / 4u) * 2;
            uint16_t c;
            brk_step_get(r * 16u + i, &s);
            o = s;
            if (o.slice < 0)
                o.slice = (int8_t)brk_slice_at(r * 16u + i);
            brk_chaos_peek(r * 16u + i, &s);
            if (s.slice < 0)
                s.slice = o.slice;
            if (b && s.slice >= 0 && (uint32_t)s.slice < BRK_MAX_SLICES)
                for (k = 4u; k--;)
                    if (b->roles[s.slice] >> k & 1u)
                        rl = k;
            c = rl < 4u ? DR_COL[rl] : C_LINE;
            n = on && s.ratchet > 1u ? s.ratchet : 1u;
            cv_rect(x, y, 12, 22, on && (s.slice != o.slice || n > 1u) ? c : C_BLOCK);
            for (k = 2u; k < 2u * n; k++)   /* (the roll's cuts, above and under the letter) */
                cv_rect(x + (int32_t)(12u * (k / 2u) / n) - 1, y + (k & 1u ? 17 : 0), 1, 5, C_BLACK);
            text_in(x, y, 12, 22, RL[rl], on && (s.slice != o.slice || n > 1u) ? C_BLACK : c, 1, 0);
            if (on && (s.flags & STEP_REVERSE))
                cv_text(x + 2, y + 23, &FONT_XS, "<", C_WHITE);
        }
        cv_blit(0, r ? 138 : 88);
    }
}
static const page_t CH_DOOR = {.say = CH_SAY, .part = CH_PART, .here = ch_here, .name = ch_name, .value = ch_value, .norm = ch_norm,
    .wait = ch_wait, .turn = ch_turn, .presets = ch_presets, .draw = ch_draw};
static void draw_hset(void)
{
    uint32_t i;
    char t[48], v[16];
    cv_begin(240, 52, C_BLACK);          /* the four, as cards: the name, the value large (K1-K4 left to right) */
    for (i = 0; i < 4u; i++) {
        int32_t x = 2 + (int32_t)i * 60;
        cv_rect(x, 0, 56, 50, C_BLOCK);
        {                                /* (the name a word a line: the card's width) */
            const char *n = HSET_NAME[i];
            uint32_t j = 0u;
            while (n[j] && n[j] != ' ')
                j++;
            t[0] = 0;
            text_cat(t, n);
            t[j] = 0;
            cv_text(x + 4, 3, &FONT_XS, t, C_GRAY);
            if (n[j])
                cv_text(x + 4, 13, &FONT_XS, n + j + 1, C_GRAY);
        }
        hset_value((int)i, t);
        text_in(x, 24, 56, 26, t, C_HI, 1, 0);   /* (15 Dec 2026: centred in its card) */
    }
    cv_blit(0, 88);
    cv_begin(240, 52, C_BLACK);          /* what they do */
    t[0] = 0;
    text_cat(t, set.bkeys.bk[BK_BHALF] & 1u ? "THE BREAK AT HALF: " : bt_mode() == 3u ? "THE BREAK AT DOUBLE: "
                : "THE BREAK AT THE TEMPO: ");
    tenths_text((int32_t)set.tempo_x10 * (bt_mode() == 3u ? 2 : 1) / ((set.bkeys.bk[BK_BHALF] & 1u) ? 2 : 1), v);
    text_cat(t, v);
    text_cat(t, " BPM");
    {                                    /* (0.9.70, FLEXOR: PRESETS, the strip's style) */
        char sv[32] = "PRESETS: THE STRIP ";
        text_cat(sv, SS_NAME[strip_style()]);
        cv_text(6, 2, &FONT_XS, sv, C_HI);
    }
    {                                    /* (19 Dec 2026, FLEXOR: HOME › KICKS's view, the scrolling wave; BRK SEQ's 16 /
                                          * 32, 6 Dec 2026, its ALGORITHM's before, SEL + ALGORITHM's) */
        char sv[40] = "ALGORITHM: KICKS VIEW ";
        text_cat(sv, KKV_NAME[kkv_view()]);
        cv_text(6, 14, &FONT_XS, sv, C_HI);
        sv[0] = 0;
        text_cat(sv, "SEL + ALGORITHM: BRK SEQ ");
        text_cat(sv, pl_v16() ? "16 STEPS" : "32 STEPS");
        cv_text(6, 26, &FONT_XS, sv, C_HI);
    }
    cv_text(6, 38, &FONT_XS, t, C_DIM);
    cv_blit(0, 140);
}

/* BRK SEQ's door (ui/page.h, 24 Dec 2026): the row in hand is ui.plane, no part of its own */
static const char *pl_dname(uint32_t p, uint32_t k) { (void)p; return pl_kname((int)k); }
static void pl_dvalue(uint32_t p, uint32_t k, char *t) { (void)p; poly_value((int)k, t); }
static const char *pl_dwait(uint32_t p, uint32_t k) { (void)p; return poly_wait(k); }
static void pl_dturn(uint32_t p, uint32_t k, int32_t d) { (void)p; poly_turn((int)k, d); }
static int pl_presets(int32_t d) { poly_preset_turn(d); return 1; }
static int pl_algo(int32_t d) { poly_row_turn(d); return 1; }
static int pl_white(uint32_t i, uint32_t down)   /* (MIX: no steps, the keys do nothing) */
{
    if (down)
        poly_key(i);
    return 1;
}
static uint32_t pl_lit(const brk_status_t *st)   /* (the row's steps, the one playing half lit) */
{
    int8_t h = -1;
    uint32_t m = poly_keys_lit(st, &h);
    return h < 0 ? m : (m & ~(1u << h)) | 65536u << h;
}
static int pl_view(void)                 /* SEL + HOME: 32 steps, the two bars, or 16 */
{
    kkv_put(!pl_v16(), kkv_view());
    set_dirty = 1u;
    app_say("BRK SEQ VIEW", pl_v16() ? "16 STEPS" : "32 STEPS");
    return 1;
}
static void pl_load(void)                /* (power-on, a restore, RESET: what is in is what the saved bytes say; on SAME, as SAVE left it) */
{
    uint32_t b = pl_own_get(pat_cur());
    pl_bare = b == PL_THEBREAK || (b == PL_SAME && set2.pl_off & 2u);
    clip_bp = -1;
    poly_push();
}
static void pl_draw(const brk_status_t *st, uint32_t now) { (void)st, (void)now; draw_poly(); }
static const page_t PL_DOOR = {.say = PL_SAY, .name = pl_dname, .value = pl_dvalue, .wait = pl_dwait, .turn = pl_dturn, .presets = pl_presets,
    .algo = pl_algo, .white = pl_white, .lit = pl_lit, .clear = pl_clear, .copy = pl_copy, .view = pl_view, .load = pl_load, .draw = pl_draw};

/* the door of SYNC SETUP SCREEN (ui/page.h), empty: today's code answers. S5's to fill */
static const page_t GL_DOOR = {0};
#ifdef PLAT_HOST
static int st_cmd(const char *cmd, const char *a, const char *b)   /* (host.c CMD[]) spt N D: SPLIT's setting SPT_* N turned D detents, as the
                                          * page that has it does, the SPL key held, the Studio */
{
    int d = atoi(b);
    if (strcmp(cmd, "spt"))
        return 0;
    for (; d; d += d > 0 ? -1 : 1)
        split_turn(atoi(a) % SPT_N, d > 0 ? 1 : -1);
    return 1;
}
static int st_probe(const char *name, int *v)   /* (host.c PROBE[]) the loop's 32 16ths as CHAOS plays them in this loop, against the break:
                                          * chmv how many are another hit, rolled or backwards, chmv1 those of its first bar, chmvk its kicks'; chsum
                                          * a number of the whole: another loop, another number; gen0 to gen3 the GENERATOR's four, in % */
{
    const brk_break_t *b = brk_get_break();
    uint32_t i, n = 0u, n1 = 0u, nk = 0u, h = 2166136261u;
    if (!strncmp(name, "gen", 3) && name[3] >= '0' && name[3] < '4' && !name[4])
        return *v = (int)((&set.gen.complexity)[name[3] - '0'] * 100.0f + 0.5f), 1;
    if (strncmp(name, "chmv", 4) && strcmp(name, "chsum"))
        return 0;
    for (i = 0; b && i < 32u; i++) {
        brk_step_t s, o;
        brk_step_get(i, &s);
        o = s;
        if (o.slice < 0)
            o.slice = (int8_t)brk_slice_at(i);
        brk_chaos_peek(i, &s);
        h = ((((h ^ (uint8_t)s.slice) * 16777619u) ^ s.flags) * 16777619u ^ s.ratchet) * 16777619u;
        if (s.slice < 0 || (s.slice == o.slice && s.ratchet <= 1u && !(s.flags & STEP_REVERSE)))
            continue;
        n++, n1 += i < 16u, nk += o.slice >= 0 && b->roles[o.slice] & 1u;
    }
    *v = name[2] == 's' ? (int)(h & 0xFFFFu) : (int)(!name[4] ? n : name[4] == '1' ? n1 : nk);
    return 1;
}
#endif
