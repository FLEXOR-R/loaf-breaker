/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: KICK › MORE › LEVEL's AUTO GAIN (23 Dec 2026; what it does: app.c ag_*; how: dsp brk_ear, brk_fx_even_out).
 * The twenty kicks as bars, as loud as each comes out to an ear, the plain 909's line across them; K1 ALL KICKS (VOLUME,
 * MIX's KICK), K2 AUTO GAIN, K3 the TRIM a MATCH of before (or MAKE) left on this kick, while it has one, K4 THIS KICK, the
 * player's own say on it. Stopped, the page shown: the kicks not heard yet are heard one after the other, in silence. (Part
 * of app.c's unity: included by ui/kick.c, LB_AG) */
static const char *const AG_SAY[4] = {"AUTO GAIN: OFF", "AUTO GAIN: A BIT", "AUTO GAIN: HALF", "AUTO GAIN: MOST"};
static const char AG_THRU[] = "NOT WITH DRUMS THRU FX";   /* (MIX › ROUTING K2: the kick no longer told from the rest) */
static float lvl_step(int32_t d);
static void ag_made(uint32_t p)          /* (the kick playing a built-in one now, table index p: how loud it is, as good as
                                          * heard until it is heard, and its gain at once) */
{
    static const uint8_t C[KICK_PRESETS] = {63, 63, 82, 83, 72, 82, 82, 73, 82, 82, 81, 72};   /* (170 and 230 BPM) */
    ag_ps(set.kslot)->old[3] = (uint8_t)(128u | C[p % KICK_PRESETS]);
    ag_came = 1u;
}
static uint32_t ag_next(void)            /* (the next kick to hear: not known, or changed since; KICK_MEMS none) */
{
    uint32_t k;
    for (k = 0; k < KICK_MEMS && ((uint8_t)(ag_ps(k)->old[3] - 1u) < 127u || ag_ps(k)->old[5] || (ag.tried >> k & 1u)); k++)
        ;
    return k;
}
static void lu_all_stop(void)            /* (those heard in silence: stopped, the player's kick back: a press, a turn, PLAY,
                                          * SAVE, a kick picked, a MIDI note, the page left, the Studio's edits) */
{
    ag.t = plat_ms();                    /* (0.7 s before it begins again) */
    if (!ag.roll)
        return;
    if (set.kslot != ag.back) {
        kick_mem_go(ag.back);            /* (ag.roll still set: TOOLS' A/B as it was) */
        kick_apply();
        apply_kick = 0u;                 /* (once: twice would say it changed) */
    }
    if (ag.moved)
        set_dirty = ag.dirty;
    ag.roll = 0u;
    ag_hush = 2u;                        /* (nothing of it heard: the next hit) */
}
#define lu_stop_say(n) ((void)(n))
static void ag_go(uint32_t k)            /* (kick k, to be heard in silence) */
{
    char t[16];
    ag.roll = (uint8_t)(k + 1u);
    ag.hits = 0u;
    if (k == set.kslot)
        return;
    kick_mem_go(k);                      /* (to the engine at the next pass, apply_flush) */
    ag.moved = 1u;
    t[0] = 0;
    text_cat(t, "KICK ");
    int_text(ag.roll, t + 5);
    text_cat(t, " OF 20");
    app_say("LISTENING", t);
}
static void lu_poll(void)                /* (each frame, from kv_poll) */
{
    uint32_t r = ag_rep, now = plat_ms() | 1u, k;   /* (odd, as ag.t from input(): even, the press just made was "long ago" and its kick mute) */
    int page = ui.page == PG_KICK && !NOVICE, shown = page && lu_page(), stop = !playing_now();
    if (!shown)
        ag.tried = 0u;
    if (r != ag.seen) {                  /* (the kick in the engine heard, a beat more of it) */
        ag.seen = r;
        if (r >> 24 == ag_gen && ag.k) {
            uint8_t *v = &ag_ps(ag.k - 1u)->old[3];
            v[0] = (uint8_t)((r & 127u) | (ag.roll ? 128u : 0u));
            v[2] = ag.roll != 0u;        /* (in silence: heard again when it plays) */
            if (ag.ask) {                /* (AUTO GAIN turned while it was not known: its own gain, from its next hit) */
                ag.ask = 0u;
                ag_at = 1u;
                ag_post();
            }
            if (shown)
                ui.redraw |= RG_BLOCKS | RG_FOOT;
        }
    }
    ag_want = ag.need && (ag_mode() || shown
#if LB_KM2                                /* (P, MAKE: how loud the kick is, for those made from it) */
                          || (page && (ui.kpage == KP_PRESET || ui.kpage == KP_MAKE))
#endif
                          );
    if (!ag.roll) {
        if (stop) {                      /* (stopped: what was held up to date, for the next hit) */
            ag_at = 1u;
            ag_post();
        }
        if (!shown || !stop || now - ag.t < 700u || set.kick.volume < 0.01f || (k = ag_next()) >= KICK_MEMS)
            return;
        ag.back = set.kslot;
        ag.dirty = set_dirty;
        ag.moved = 0u;
        ag_hush = 1u;
        ag_go(k);
        return;
    }
    k = ag.roll - 1u;
    if (!shown || !stop || set.kslot != k) {   /* (or the kick changed elsewhere) */
        lu_all_stop();
        return;
    }
    if (ag.hits < 2u) {                  /* (a hit, then another a beat later, as when it plays: that one read) */
        if (!ag.hits || now - ag.ht >= 600000u / set.tempo_x10) {
            kick_hit();
            ag.ht = now;
            ag.hits++;
        }
        return;
    }
    if (ag_next() == k) {
        if (now - ag.ht < 1000u)
            return;
        ag.tried |= 1u << k;             /* (nothing to read: its FX shed ...: left) */
    }
    k = ag_next();
    if (k < KICK_MEMS)
        ag_go(k);
    else {
        lu_all_stop();
        if (ag.moved)
            app_say("KICKS HEARD", ag_mode() ? AG_SAY[ag_mode()] : "K2 BRINGS THEM NEARER");
    }
}
static void lu_reset(void) { ag.roll = ag_hush = 0u; }   /* (app_ui_init) */
#ifdef PLAT_HOST
static uint32_t lu_hstep;                /* (the host's lu_step: the measure in LUFS had slices) */
#endif
static int32_t ag_vol(void)              /* (VOLUME over 80 %, tenths of dB; -999 at 0) */
{
    float v = set.kick.volume;
    return v < 0.001f ? -999 : (int32_t)(60.206f * brk_log2f_c(v * 1.25f));
}
static int32_t ag_lev(uint32_t k, int g) /* (how loud kick k comes out, tenths of dB, with its gain or without) */
{
    return ag_code(k) * 5 - 405 + ag_vol() + (g && !set.drums_chain ? (int32_t)(10.0f * ag_db(k)) : 0);
}
static void ag_half(int32_t v, char *t)  /* (half dBs: "-1.5 DB") */
{
    int32_t a = v < 0 ? -v : v;
    t[0] = 0;
    if (v)
        text_cat(t, v < 0 ? "-" : "+");
    int_text(a >> 1, t + (v != 0));
    text_cat(t, a & 1 ? ".5 DB" : " DB");
}
/* (25 Dec 2026) the page's name, TRIM and THIS KICK: of the kick in hand, the one the knobs turn, while the others are heard in silence */
static uint32_t ag_mine(void) { return ag.roll ? ag.back : set.kslot; }
static int32_t ag_own(void) { return (int8_t)ag_ps(ag_mine())->old[4]; }
static void lu_value(int i, char *t)
{
    int32_t v = i == 3 ? ag_own() * 2 : lu_trim_of(ag_mine());
    t[0] = 0;
    if (i == 0)
        pct_text(set.kick.volume, t);
    else if (i == 1)
        text_cat(t, AG_SAY[ag_mode()] + 11);
    else if (i == 3 || v)
        ag_half(v, t);
}
static float lu_norm(int i)
{
    return i == 0 ? set.kick.volume : i == 1 ? (float)ag_mode() / 3.0f : i == 3 ? (float)(ag_own() + 12) / 18.0f
           : (float)(lu_trim_of(ag_mine()) + 48) / 72.0f;
}
static const char *lu_kname(int i)
{
    static const char *const N[4] = {"ALL KICKS", "AUTO GAIN", "TRIM", "THIS KICK"};
    return i == 2 && !lu_trim_of(ag_mine()) ? "" : N[i & 3];
}
static void lu_turn(int i, int32_t d)
{
    uint32_t now = plat_ms();
    int32_t s = d > 0 ? 1 : -1, o;
    const char *n;
    char t[12];
    lu_all_stop();                       /* (from the Studio: the player's kick back first, as for a knob here) */
    n = lu_kname(i);
    if (!n[0])
        return;
    o = ag_own();
    if (i == 0)
        set.kick.volume = knob_f(set.kick.volume, d, lvl_step(d), 0.0f, 1.0f);
    else if (i == 1) {
        set2.agm = (uint8_t)(AG_SET | (uint32_t)clamp((int32_t)ag_mode() + d, 0, 3));
        ag.ask = !ag_code(set.kslot);
    } else if (i == 2) {                 /* (gone at 0) */
        for (o = lu_trim(); o && d; d -= s)
            o += s;
        lu_trim_put(o);
    } else {
        for (; d; d -= s)                /* (at 0 a moment, turned the same way) */
            if (o || ag.z != s || now - ag.zt >= OFF_GUARD_MS) {
                o = clamp(o + s, -12, 6);
                ag.z = (int8_t)s;
                ag.zt = now;
            }
        ag.zt = now;
        ag_ps(set.kslot)->old[4] = (uint8_t)o;
    }
    if (i & 1) {                         /* (these two at once) */
        ag_at = 0u;
        ag_post();
    } else
        changed_kick();
    set_dirty = 1u;
    lu_value(i, t);
    app_say(i == 1 ? AG_SAY[ag_mode()] : n, i == 1 && !ag_mode() ? "KICKS AS THEY WERE"
                                            : (i & 1) && set.drums_chain ? AG_THRU : i == 1 ? "ALL QUIETER: MASTER UP" : t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
/* 30 dB in 99 rows; a tick over a bar: the kick before its gain; dim: not heard yet */
static int32_t ag_y(int32_t l) { return 118 - clamp((l + 210) * 99 / 300, 2, 99); }
static const char *ag_words(void)        /* (the picture's title) */
{
    return set.drums_chain && (ag_mode() || ag_own()) ? AG_THRU
           : ag_next() < KICK_MEMS && playing_now() ? "STOP: HEARS THEM ALL" : "HOW LOUD EACH KICK IS";
}
static void lu_picture(void)
{
    uint32_t k, c = set.kslot, m = ag_mode();
    int32_t v = ag_vol(), y = ag_y(v - 90), x;   /* (the plain 909's: 62 .. 64 as the tempo goes) */
    char t[4];
    for (k = 0; k < KICK_MEMS; k++) {
        x = 5 + (int32_t)k * 10;
        if (!ag_code(k) || v <= -999)
            cv_rect(x, 115, 8, 3, C_DIM);
        else {
            int32_t a = ag_y(ag_lev(k, 1)), w = ag_y(ag_lev(k, 0));
            cv_rect(x, a, 8, 118 - a, k == c ? C_HI : C_AMB);
            if (w < a)
                cv_rect(x, w, 8, 1, k == c ? C_HI : C_GRAY);
        }
        if (k == c || ((!k || k % 5u == 4u) && k + 1u != c && k != c + 1u)) {
            int_text((int32_t)k + 1, t);
            text_in(x - 6, 119, 20, 10, t, k == c ? C_WHITE : C_GRAY, 0, 0);
        }
    }
    cv_rect(4, y, 200, 1, m ? C_WHITE : C_GRAY);
    text_in(206, y - 5, 32, 12, "909", m ? C_WHITE : C_GRAY, 1, 0);
}
