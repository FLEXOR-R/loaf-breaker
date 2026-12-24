/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the controls (knobs, keys, buttons), the lights, the foot and the frame. (Part of app.c's unity:
 * included there in order.) */

static void held_press(uint32_t kdn, uint32_t now);   /* (held.c: a key held: pressed, its knobs turned, shown) */
static int held_turn(int k, int32_t d);
static int held_foot(uint32_t i, char *t);
static int held_key(int foot);
static int held_knob(uint32_t k, int foot);
/* LOAF BREAKER (4 Dec 2026, FLEXOR: the site's Studio "afin de contrôler la machine", as the VST's hands on the core):
 * the Studio's hands (edx_sysex 12 INPUT), held with the panel's (OR), its turns added to the encoders'; let go 2 s
 * after the Studio last asked anything (unplugged, the page closed) */
static uint32_t ex_keys, ex_t;
static uint16_t ex_btn;
static int8_t ex_enc[7];
static uint32_t ex_plat_keys(void)
{
    if ((ex_keys | ex_btn) && plat_ms() - ex_t > 2000u)
        ex_keys = ex_btn = 0u;
    return plat_keys() | ex_keys;
}
static uint32_t ex_plat_buttons(void) { return plat_buttons() | ex_btn; }
static int32_t ex_plat_enc(int k)
{
    int32_t d = plat_enc(k);
    if (k >= 0 && k < 7) {
        d += ex_enc[k];
        ex_enc[k] = 0;
    }
    return d;
}
#define plat_keys ex_plat_keys
#define plat_buttons ex_plat_buttons
#define plat_enc ex_plat_enc
/* LOAF BREAKER (0.9.93, FLEXOR): REC MODE BLACK KEYS: REC as SEL, held (rm_hold) or locked (REC x2, rm_lock: pressed
 * again, free); a black key or a knob with it: its REC function (app.c recb_fn, reck_fn); REC alone nothing */
static uint8_t rm_hold, rm_lock, rm_combo, rm_free, rm_clicks, rm_was, rm_card, rm_sel, help_was, sel_card;   /* (rm_was: the record before the click;
                                          * rm_card: that click opens REC's card; rm_sel: that press freed a locked SEL; help_was: the card up as
                                          * SEL or REC went down) */
static uint32_t rm_t, rm_click_t, rm_step;
static uint32_t rec_mod(void) { return rm_hold || rm_lock; }
/* LOAF BREAKER (0.9.26, FLEXOR): SEL + ARP in the KICK LAB and on the drums: copy, then on another one paste (as SEL +
 * SEQ the pattern). The kick: all of it from its memory (sound, SYNTH, knobs, FX section, KICK LAB), the volume kept;
 * a drum: its sound and extras, onto another memory of the same drum */
static int8_t clip_kick = -1;
static int8_t clip_pv = -1, clip_ps;
static perc_voice_t clip_pvoice;
static uint8_t clip_px[PX_N];
static void kick_clip(void)
{
    char t[16] = "KICK ";
    uint32_t cur = set.kslot % KICK_MEMS;
    if (clip_kick < 0 || (uint32_t)clip_kick == cur) {
        clip_kick = (int8_t)cur;
        int_text((int32_t)cur + 1, t + 5);
        app_say("COPIED", t);
        return;
    }
    kick_copy_from((uint32_t)clip_kick);
    int_text(clip_kick + 1, t + 5);
    text_cat(t, " > ");
    int_text((int32_t)cur + 1, t + text_n(t));
    app_say("PASTED", t);
    clip_kick = -1;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static int8_t clip_kkb = -1;             /* (18 Dec 2026: SEL + ARP on SEQ › KICK KEYS: the bank copied, -1 none) */
static void kk_clip(void)
{
    uint32_t cur;
    kkb_fix();
    cur = kkb_sel();
    if (clip_kkb < 0 || (uint32_t)clip_kkb == cur) {
        clip_kkb = (int8_t)cur;
        app_say("COPIED", KKB_NAME[cur]);
        return;
    }
    if (!cur) {
        app_say("BASE: BUILT IN", "PASTE ON A BANK");
        return;
    }
    if (clip_kkb)
        kx2.kkb[cur - 1u] = kx2.kkb[clip_kkb - 1];
    else
        kkb_base(&kx2.kkb[cur - 1u]);    /* (BASE: as built in, its key 16 HOME › KICKS's) */
    app_say("PASTED", KKB_NAME[cur]);
    clip_kkb = -1;
    set_dirty = 1u;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static int8_t clip_drop = -1;            /* (0.9.58: SEL + ARP on SONG › DROPS: the drop copied, -1 none) */
static void drop_clip(void)
{
    char t[16] = "DROP ";
    uint32_t cur = drop_sel();
    if (clip_drop < 0 || (uint32_t)clip_drop == cur) {
        clip_drop = (int8_t)cur;
        int_text((int32_t)cur + 1, t + 5);
        app_say("COPIED", t);
        return;
    }
    memcpy(steps.dm[cur], steps.dm[clip_drop % NDROPS], DM_N);   /* (the copied one's memory is its own: not selected) */
    dm_get(steps.dm[cur]);
    int_text(clip_drop + 1, t + 5);
    text_cat(t, " > ");
    int_text((int32_t)cur + 1, t + text_n(t));
    app_say("PASTED", t);
    clip_drop = -1;
    changed();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void perc_clip(void)
{
    uint32_t v = ui.pvoice % PERC_VOICES, s = *perc_slot(v) % PERC_MEMS;
    char t[20];
    t[0] = 0;
    text_cat(t, PERC_VOICE_NAME[v]);
    text_cat(t, " ");
    if (clip_pv != (int8_t)v || (uint32_t)clip_ps == s) {   /* (nothing copied, the same, or another drum: copy) */
        clip_pv = (int8_t)v;
        clip_ps = (int8_t)s;
        clip_pvoice = *perc_voice(v);
        memcpy(clip_px, perc_x(v), PX_N);
        int_text((int32_t)s + 1, t + text_n(t));
        app_say("COPIED", t);
        return;
    }
    *perc_voice(v) = clip_pvoice;
    memcpy(perc_x(v), clip_px, PX_N);
    int_text(clip_ps + 1, t + text_n(t));
    text_cat(t, " > ");
    int_text((int32_t)s + 1, t + text_n(t));
    app_say("PASTED", t);
    clip_pv = -1;
    changed();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
/* LOAF BREAKER (0.9.87): LOAF RAIN's loaves moved, 30 times a second at most (common.c, rain_put): a new one now and then
 * by AMOUNT (AMOUNT / 25 a second), on a kick by ON A KICK's chance, 1 + DROP / 20 at the drop; each falls (700 px/s
 * down), bounces once on the screen's bottom (0.6 of its speed) and then falls through it. Returns the parts of the
 * screen (RG_*) to draw again: where each loaf was and is */
static uint32_t rain_mask(int32_t y)
{
    uint32_t m = 0u;
    if (y < 28)
        m |= RG_HEAD;
    if (y + RAIN_PX > 28 && y < 206)
        m |= RG_WAVE | RG_BLOCKS | (ui.shown != -1 ? RG_FX : 0u);
    if (y + RAIN_PX > 188)
        m |= RG_FOOT;
    return m;
}
static void rain_add(void)
{
    uint32_t i;
    for (i = 0; i < RAIN_N; i++)
        if (!rain[i].on) {
            rain[i].on = 1u;
            rain[i].hop = 0u;
            rain[i].x = (float)(sfx_rand() % (uint32_t)(241 - RAIN_PX));
            rain[i].y = (float)-RAIN_PX;
            rain[i].vx = (float)((int32_t)(sfx_rand() % 81u) - 40);
            rain[i].vy = (float)(sfx_rand() % 80u);
            rain[i].sx = (int16_t)rain[i].x;
            rain[i].sy = (int16_t)-RAIN_PX;
            return;
        }
}
static uint32_t rain_frame(uint32_t now)
{
    static uint32_t last, acc, kseen, dseen;
    uint32_t i, m = 0u, dt = now - last, on = set.sfx_on && SFX_ON(SFX_RAIN);
    float t;
    if (dt < 33u)
        return 0u;
    last = now;
    if (!on) {                           /* (off: the loaves gone, where they were drawn again) */
        for (i = 0; i < RAIN_N; i++)
            if (rain[i].on) {
                rain[i].on = 0u;
                m |= rain_mask(rain[i].sy);
            }
        kseen = sfx_kick_t;
        dseen = sfx_drop_t;
        acc = 0u;
        return m;
    }
    dt = dt > 100u ? 100u : dt;
    acc += dt * (set.scrfx > 100u ? 100u : set.scrfx);
    if (acc >= 25000u) {
        acc -= 25000u;
        rain_add();
    }
    if (sfx_kick_t != kseen) {           /* (sfx_live, earlier in the frame, saw the kick) */
        kseen = sfx_kick_t;
        if (sfx_rand() % 100u < set.sfx_kick)
            rain_add();
    }
    if (sfx_drop_t != dseen) {
        dseen = sfx_drop_t;
        for (i = set.sfx_drop ? 1u + set.sfx_drop / 20u : 0u; i; i--)
            rain_add();
    }
    t = (float)dt * 0.001f;
    for (i = 0; i < RAIN_N; i++) {
        if (!rain[i].on)
            continue;
        m |= rain_mask(rain[i].sy);
        rain[i].vy += 700.0f * t;
        rain[i].y += rain[i].vy * t;
        rain[i].x += rain[i].vx * t;
        if (!rain[i].hop && rain[i].y >= (float)(240 - RAIN_PX)) {   /* (the floor: one bounce) */
            rain[i].y = (float)(240 - RAIN_PX);
            rain[i].vy *= -0.6f;
            rain[i].vx *= 0.7f;
            rain[i].hop = 1u;
        }
        if (rain[i].y >= 240.0f || rain[i].x <= (float)-RAIN_PX || rain[i].x >= 240.0f) {
            rain[i].on = 0u;
            continue;
        }
        rain[i].sx = (int16_t)rain[i].x;
        rain[i].sy = (int16_t)rain[i].y;
        m |= rain_mask(rain[i].sy);
    }
    return m;
}
static uint32_t blk_draws;               /* (0.9.86: the page's strip drawn: the simulator's checks) */
static void kfx_open(int on)             /* to KICK FX (on), or the FX page back on the chain */
{
    if (on && ui.fx_focus < BRK_FX_SLOTS) {
        ui.fx_main = ui.fx_focus;
        ui.fx_focus = (uint8_t)(BRK_FX_SLOTS + (ui.kfx_last % BRK_KFX_SLOTS));
        ui.fx_page = 0u;
    } else if (!on && ui.fx_focus >= BRK_FX_SLOTS) {
        ui.kfx_last = (uint8_t)(ui.fx_focus - BRK_FX_SLOTS);
        ui.fx_focus = (uint8_t)(ui.fx_main % BRK_FX_SLOTS);
        ui.fx_page = 0u;
    }
}
static uint32_t ed_live_t;              /* (LOAF BREAKER 0.9.43: the editor's LIVE view last asked: the scope kept on) */
static int nk_cut(int i)                 /* (LOAF BREAKER BREAK v2, 19 Dec 2026, FLEXOR: "enlève tout ce qui sert au kick":
                                          * a page's knob that only acts on the kick: blank, turning it nothing) */
{
#if LB_NOKICK
    if (ui.page == PG_MIX)               /* (LEVELS' KICK, ROUTING's DUCKS and ROLL, MASTER's DUCK, DYNAMICS' D RELEASE and D
                                          * SPARE, FILTERS' KICK SW) */
        return (ui.mpage == 0u && i == 1) || ((ui.mpage == 1u || ui.mpage == 2u) && i == 2) ||
               (ui.mpage == 3u && i >= 2) || (ui.mpage == 4u && i == 3) || (ui.mpage == 1u && i == 3);   /* (ROLL's
                                          * THRU: the break's alone) */
    if (ui.page == PG_GLOBAL && ui.gpage == 2u)   /* (SETUP's KICK EQ) */
        return i == 1;
#endif
    (void)i;
    return 0;
}
#include "home.c"                        /* (HOME's four knobs) */
static void knob_turn(int k, int32_t d)
{
#if LB_NOKICK
    if (nk_cut(k - EN_K1))
        return;
#endif
    if (page_turn((uint32_t)(k - EN_K1), d))
        return;                          /* (the line's door, ui/page.c; empty: as below) */
    if (ui.page == PG_OVL) {             /* (LOAF BREAKER, 0.244: the OVERLAY page back on ARP) */
        ovl_turn(k - EN_K1, d);
        return;
    }
    if (ui.page == PG_TRACK || RST_ON) {   /* LOAF BREAKER: ENV's TRACKS, PLAY, DROP, BUILD; GLO's RESET */
        track_turn(k - EN_K1, d);
        return;
    }
    if (ui.page == PG_GLOBAL) {
        global_turn(k - EN_K1, d);
        return;
    }
    if (ui.page == PG_KICK) {
        kick_knob_turn(k - EN_K1, d);
        return;
    }
    if (ui.page == PG_SEQ) {
        seq_turn(k - EN_K1, d);
        return;
    }
    if (IS_PERC) {
        perc_turn(k - EN_K1, d);
        return;
    }
    if (KEQ_PG) {             /* LOAF BREAKER: HOME's KICK EQ */
        keq_turn(k - EN_K1, d);
        return;
    }
    if (ui.page == PG_MIX) {
        mix_turn(k - EN_K1, d);
        return;
    }
    if (ui.page == PG_HOME) {
        home_turn(k - EN_K1, d);
        return;
    }
    if (ui.page == PG_HSET) {            /* (LOAF BREAKER, 0.9.2: HOME's SETTINGS) */
        hset_turn(k - EN_K1, d);
        return;
    } else if (ui.page == PG_SPLIT) {    /* (0.9.71: HOME's SPLIT; 8 Dec 2026 SPLIT+) */
        split_turn(k - EN_K1, d);
    } else if (ui.page == PG_CHAOS) {    /* (0.9.75: HOME's CHAOS) */
        chaos_turn(k - EN_K1, d);
        return;
    } else if (!LAY_NO_GEN && ui.page == PG_GEN) {
        float *p = k == EN_K1 ? &set.gen.complexity : k == EN_K2 ? &set.gen.anchor : k == EN_K3 ? &set.gen.roll
                 : &set.gen.fill;
        static const char *const N[4] = {"COMPLEXITY", "ANCHOR", "ROLL", "FILL"};
        *p = knob_f(*p, d, 0.02f, 0.0f, 1.0f);
        say_int(N[k - EN_K1], (int32_t)(*p * 100.0f), "%");
    } else {                             /* FX: the focused slot's three settings and its mix */
        fx_knob_turn(ui.fx_focus, k - EN_K1, d);
        return;
    }
    changed();
}

/* a break change (ALGORITHM): its name at once, the break itself at the next bar. Playing, break_poll waits for
 * the bar's last 16th, mutes the break (it runs on, the clock and the drums too), decodes the new one over pcm_a
 * once the fade is done, and the render swaps it in on the next step: the bar's first. Stopped: at once */
static void break_ask(uint32_t i);
/* a white key pressed with a split playing: its half latched, the loop rounding that bar alone from the next bar line;
 * SEL + a key, both halves again; a key pressed while one of the other half is held layers and keeps the latch */
/* ALGORITHM's break: the next or the one before, in at the next bar (a split's B: HOME › SPLIT K2; 0.9.73, FLEXOR: no
 * half latched any more, so ALGORITHM always A) */
static void break_turn(int32_t d)
{
#if LB_NOBRK                             /* (LOAF KICKER: ALGORITHM the kick memory, where it was the break) */
    kick_mem_turn(d);
    ui.redraw |= RG_HEAD;
    return;
#endif
    if (playing_now()) {                 /* (9 Dec 2026: browsed, the names alone; asked when ALGORITHM rests, break_poll) */
        brk_pick = (int16_t)bord_step(brk_pick >= 0 ? (uint32_t)brk_pick : set.brk, d);
        brk_pick_t = plat_ms();
        app_say("NEXT BREAK?", break_name((uint32_t)brk_pick));
        ui.redraw |= RG_HEAD;
        return;
    }
    break_ask(bord_step(set.brk, d));   /* (1 Dec 2026: in the player's order, the site's BREAKS page's) */
}
#include "scene.c"                       /* (what a pattern and a drop bring; break_ask) */

/* (29 Nov 2026, then 8 Dec 2026, FLEXOR: "que le break soit effectif à la fin du break en cours ... que tous les
 * changements de break soient très fluides"): playing, the next break comes in at the loop's end (the break's own 32
 * steps), written beside the old one (app.c glide_*: no mute, the voices carried over). Otherwise (a split, a one-bar
 * break, after a split): the old way, the old break on until just before the loop's end, muted as late as the decode
 * allows (brk_ld_ms, brk_fr_ms: the frame's gap and the decode measured on the machine); stopped or in the GAP, at once */
static uint16_t brk_ld_ms = 40u, brk_fr_ms = 20u;
#if LB_KM2
static uint8_t hit_new;                  /* MOTEUR 2: hit (another break since its samples were taken) */
#endif
/* (the new break whole: its roles, then the strip's pictures. 9 Dec 2026, FLEXOR: "quand le break change et que je
 * lance un kick ça loupe l'input": done in the frame it came in, on the loop's first beat, they held the keys' reading;
 * now the roles the frame after, the pictures a few ms a frame: post_poll, from break_poll each frame) */
static const brk_break_t *post_b;
static uint8_t post_st;                  /* (1 the roles to do, 2 the pictures under way) */
static void break_after(const brk_break_t *b)
{
    post_b = b;
    post_st = 1u;
    ui.redraw |= RG_HEAD;
}
static void post_poll(void)
{
    uint32_t t0;
    if (post_st == 1u) {
        brk_auto_roles((brk_break_t *)post_b);
#if LB_KM2
        hit_new = 1u;                    /* MOTEUR 2: hit */
#endif
        wave_later(post_b);
        post_st = 2u;
        return;
    }
    if (post_st != 2u)
        return;
    t0 = plat_ms();
    while (!wave_step())
        if (plat_ms() - t0 >= 3u)
            return;
    post_st = 0u;
    ui.redraw |= RG_WAVE | RG_BLOCKS;
}
#if LB_KM2
/* MOTEUR 2: hit */
static void hit_poll(void)               /* (HIT's samples again: another mode, another break) */
{
    const brk_break_t *b = gl.stage || post_st == 1u ? 0 : post_b ? post_b : brk_get_break();
    if (kick_hit_load(b, hit_new)) {
        hit_new = 0u;
        kv_sig = kv_job = 0u;            /* (the kick's picture again, one half made with the former ones too) */
        ui.redraw |= RG_BLOCKS;
    }
}
#endif
static void break_poll(void)
{
    static uint32_t mark, last;
    static uint8_t muting;
    uint32_t now = plat_ms();
#if LB_KM2
    hit_poll();                          /* MOTEUR 2: hit (the roles the frame before: post_poll) */
#endif
    post_poll();
    if (brk_pick >= 0 && (!playing_now() || now - brk_pick_t >= BRK_PICK_MS)) {   /* (the break browsed: asked now) */
        uint32_t i = (uint32_t)brk_pick;
        brk_pick = -1;
        ui.redraw |= RG_HEAD;
        if (i != set.brk)
            break_ask(i);
    }
    {                                    /* (the main loop's frames, how far apart: the slowest lately) */
        uint32_t dt = now - last;
        last = now;
        if (dt < 200u)
            brk_fr_ms = (uint16_t)(dt > brk_fr_ms ? dt : brk_fr_ms - (brk_fr_ms > 8u && (now & 7u) == 0u));
    }
    if (gl.stage) {                      /* (a glide on its way: its second bar once in) */
        brk_status_t st;
        brk_status(&st);
        if (((gl.stage == 1u && brk_swap_waiting() && st.phase > 0.3f) || gl.stage == 3u) && st.step >= 0 &&
            st.step < 16)
            glide_cancel();              /* (the loop passed while its first bar was written: at the next step) */
        if (glide_poll()) {
            set.brk = (uint8_t)gl.brk;
            break_after(gl.d);
            split_push();
        }
        return;                          /* (another asked meanwhile: after it) */
    }
    if (brk_next < 0)
        return;
    if (!muting) {
        brk_status_t st;
        int gap = gap_live != 0u;
        const brk_break_t *cb = brk_get_break();
        int32_t n = cb && cb->bars ? (int32_t)cb->bars * 16 : 32;
        brk_status(&st);
        if (spv_hold) {                  /* (CHANGE BY SPLIT: the loop old + new once round, then the new) */
            if (!st.playing || (st.step >= 0 && st.step < n / 2))
                spv_hold = 0u;
            spv_ps = (uint8_t)(st.step > 0 ? st.step : 0);
            return;
        }
        if (spv_on && spv_l && spv_j + 1u < spv_l) {   /* (20 Dec 2026, CHANGE BLEND: more loops old + new to come:
                                          * the new break's next share as the loop comes round; stopped, the new at once) */
            if (!st.playing)
                spv_l = 0u;
            else if (st.step >= 0) {
                if ((uint32_t)st.step < spv_ps) {
                    spv_j++;
                    split_push();
                }
                spv_ps = (uint8_t)st.step;
                return;
            } else
                return;
        }
        if (st.playing && build_on() && !gap && !build_last_bar())
            return;                      /* (29 Nov 2026: a build on its way: the GAP's silence, or the drop) */
        if (st.playing && !gap && st.step >= 0) {
            float step = 15000.0f / brk_get_tempo() * ((set.bkeys.bk[BK_BHALF] & 1u) ? 2.0f : bt_mode() == 3u ? 0.5f : 1.0f);   /* (the
                                          * break's step, ms) */
            float left = ((float)(n - 1 - st.step) + (1.0f - st.phase)) * step;   /* (to the loop's end) */
            if (glide_ok((uint32_t)brk_next)) {
                float need = (float)(4u + glide_need((uint32_t)brk_next) / GL_CHUNK) * (float)brk_fr_ms +
                             0.5f * (float)brk_ld_ms + 30.0f;   /* (9 Dec 2026: its first bar written GL_CHUNK a frame,
                                          * the frames it takes before the loop's end, and three to spare) */
                int late = left < (float)(1u + glide_need((uint32_t)brk_next) / GL_CHUNK) * (float)brk_fr_ms + 10.0f;
                if (st.step < n / 2 || left > (need > step ? need : step))
                    return;              /* (its second bar playing, and only just enough time left to write) */
                if (glide_begin((uint32_t)brk_next)) {   /* (9 Dec 2026: a split too, CHANGE BY SPLIT's loop too) */
                    if (late)            /* (no time to write it a frame at a time: at once, as before) */
                        glide_now();
                    spv_on = spv_a != 0u;
                    spv_hold = spv_on;
                    spv_begin();
                    if (!spv_a)
                        brk_next = -1;
                    spv_a = 0u;
                    return;
                }
            }
            if (st.step < n / 2 || left > (float)brk_ld_ms + 2.0f * (float)brk_fr_ms + 14.0f)
                return;                  /* playing: the old break on, until just before the loop's end */
        }
        brk_mute(1);
        mark = brk_renders();
        muting = 1u;
        return;
    }
    if (brk_renders() - mark < 2u)       /* the fade out done */
        return;
    {
        const brk_break_t *b;
        uint32_t t0 = plat_ms(), dt;
        brk_post_later = 1u;
        b = break_load((uint32_t)brk_next);
        brk_post_later = 0u;
        if (kx2.chaos[0])                /* (CHAOS on: its roles before the break plays) */
            brk_auto_roles((brk_break_t *)b);
        brk_swap_break(b);
        dt = plat_ms() - t0;
        brk_ld_ms = (uint16_t)(dt + 4u > brk_ld_ms ? dt + 4u : (brk_ld_ms * 7u + dt + 4u) / 8u);   /* (a whole
                                          * decode's time, kept as the next one's guess) */
        spv_on = spv_a != 0u;
        spv_hold = spv_on;
        spv_begin();
        if (!spv_a)                      /* (CHANGE BY SPLIT: the new one asked again, for the loop after) */
            brk_next = -1;
        spv_a = 0u;
        split_push();
        muting = 0u;
        break_after(b);                  /* (the roles and the strip's wave, after: a frame at a time) */
    }
    ui.redraw |= RG_ALL;
}

static void rec_toggle(void)
{
    ui.rec ^= 1u;
    rec_step = 0u;                       /* (stopped: step by step from step 1) */
    app_say("REC", ui.rec ? (playing_now() ? "ON" : "ON  STEP 1") : "OFF");
    ui.redraw |= RG_HEAD | RG_BLOCKS;
}

#include "kkeys.c"                       /* (HOME's KICKS: KICK KEYS) */
static int bk_knobs_held(void)           /* (0.9.57, FLEXOR: a black key held whose effect has knobs: they win over
                                          * SEL + K1-K4, on the foot and on the knobs) */
{
    return ui.pad_focus >= 0 || ui.x2_focus || ui.kil_focus;
}
/* ------------------------------------------------ CONTROLLER (0.9.79, FLEXOR; app.c ctl_on says the protocol) --- */
#define CTL_KEEP 3000u                   /* ms without a word from the VST: the FM-1 again */
#define CTL_NKEY 27u                     /* the keys F3 .. G5 (REC's key is a button here) */
static struct {
    uint32_t seen, keys, btn, n, last;   /* the VST's last word; the keys and buttons sent; messages sent, the last one */
    uint32_t lit_b, mid_b, dim_b, lit_k, mid_k, dim_k;   /* the LEDs as the VST lights them */
    uint16_t msent;                      /* MASTER as sent (0xFFFF: not yet) */
    uint8_t drawn, dirty;
} ctl;
static void ctl_send(uint32_t st, uint32_t a, uint32_t v)
{
    uint32_t pkt = (st >> 4) | st << 8 | (a & 0x7Fu) << 16 | (v & 0x7Fu) << 24;
    plat_midi_send(pkt, TO_USB);
    ctl.n++;
    ctl.last = pkt >> 8;
}
static void ctl_enter(void)
{
    brk_status_t st;
    uint32_t i;
    brk_status(&st);
    if (st.playing)                      /* (stopped: the render will compute nothing) */
        brk_play(0);
    for (i = 0; i < 16u; i++)            /* nothing left held (a door's key told to its door) */
        if (!pg_white(i, 0u))
            brk_key((int)i, 0);
    for (i = 0; i < BRK_NPADS; i++)
        brk_pad((int)i, 0);
    memset(&ctl, 0, sizeof ctl);
    ctl.msent = 0xFFFFu;                 /* (MASTER sent at once) */
    ctl.seen = plat_ms();
    ctl.dirty = 1u;
    ui.home_hold = ui.tap_pend = ui.lfo_hold = 0u;
    ctl_on = 1u;
}
static void ctl_leave(void)
{
    int k;
    ctl_on = 0u;
    ui.keys = plat_keys();               /* (what is held now does nothing until let go) */
    ui.btn = plat_buttons();
    ui.sel_raw = (uint8_t)(ui.btn >> B_SEL & 1u);
    for (k = 0; k < NE; k++)
        (void)plat_enc(k);
    lcd_fill(0, 0, 240, 240, C_BLACK);
    app_redraw();
}
static void ctl_leds(void);
static void ctl_midi(uint32_t pkt)       /* (app_loop: all MIDI in while on; CC 127 on channel 16 while off) */
{
    uint32_t st = pkt >> 8 & 0xFFu, a = pkt >> 16 & 0x7Fu, v = pkt >> 24 & 0x7Fu, bit, lv;
    if ((st & 0x0Fu) != 0x0Fu)           /* (another channel: nothing while on) */
        return;
    if (st == 0xBFu && a == 127u) {
        if (!v) {
            if (ctl_on)
                ctl_leave();
            return;
        }
        if (!ctl_on)
            ctl_enter();
        ctl.seen = plat_ms();
        ctl_send(0xBFu, 127u, 1u);       /* (here, and on) */
        return;
    }
    if (!ctl_on || (st != 0x9Fu && st != 0x8Fu))
        return;
    ctl.seen = plat_ms();
    lv = st == 0x8Fu ? 0u : v & 3u;
    if (a <= (uint32_t)NB) {             /* a button, or (NB) PLAY's green */
        bit = a == (uint32_t)NB ? LED_PLAY_GREEN : 1u << a;
        ctl.lit_b = lv == 3u ? ctl.lit_b | bit : ctl.lit_b & ~bit;
        ctl.mid_b = lv == 2u ? ctl.mid_b | bit : ctl.mid_b & ~bit;
        ctl.dim_b = lv == 1u ? ctl.dim_b | bit : ctl.dim_b & ~bit;
    } else if (a >= 16u && a < 16u + CTL_NKEY) {
        bit = 1u << (a - 16u);
        ctl.lit_k = lv == 3u ? ctl.lit_k | bit : ctl.lit_k & ~bit;
        ctl.mid_k = lv == 2u ? ctl.mid_k | bit : ctl.mid_k & ~bit;
        ctl.dim_k = lv == 1u ? ctl.dim_k | bit : ctl.dim_k & ~bit;
    } else
        return;
    ctl.dirty = 1u;
    ctl_leds();                          /* (0.9.80, FLEXOR: "la latence très minimale": lit as it comes, not at the
                                          * next frame) */
}
static void ctl_input(void)              /* (input(), each pass of the main loop: sent as soon as read) */
{
    uint32_t keys = plat_keys() & ((1u << CTL_NKEY) - 1u), btn = plat_buttons() & ((1u << NB) - 1u), d, i, m;
    int k;
    if (plat_ms() - ctl.seen > CTL_KEEP) {
        ctl_leave();
        return;
    }
    for (d = btn ^ ctl.btn, i = 0; d && i < (uint32_t)NB; i++)
        if (d >> i & 1u) {
            if (plat_midi_out_room(TO_USB) < 2u)   /* (the rest at the next pass) */
                return;
            ctl_send(btn >> i & 1u ? 0x9Fu : 0x8Fu, i, btn >> i & 1u ? 127u : 0u);
            ctl.btn ^= 1u << i;
        }
    for (d = keys ^ ctl.keys, i = 0; d && i < CTL_NKEY; i++)
        if (d >> i & 1u) {
            if (plat_midi_out_room(TO_USB) < 2u)
                return;
            ctl_send(keys >> i & 1u ? 0x9Fu : 0x8Fu, 16u + i, keys >> i & 1u ? 127u : 0u);
            ctl.keys ^= 1u << i;
        }
    if (plat_midi_out_room(TO_USB) < 2u * (uint32_t)NE + 2u)
        return;
    for (k = 0; k < NE; k++) {
        int32_t e = plat_enc(k);
        while (e) {
            int32_t s = e > 63 ? 63 : e < -63 ? -63 : e;
            ctl_send(0xBFu, 16u + (uint32_t)k, (uint32_t)(64 + s));
            e -= s;
        }
    }
    m = plat_master() >> 2;
    m = m > 1023u ? 1023u : m;
    if (ctl.msent == 0xFFFFu || m + 2u <= ctl.msent || m >= ctl.msent + 2u || (m != ctl.msent && (m == 0u || m == 1023u))) {
        ctl_send(0xBFu, 25u, m & 7u);
        ctl_send(0xBFu, 24u, m >> 3);
        ctl.msent = (uint16_t)m;
    }
}
static void ctl_leds(void)
{
    if (!ctl.dirty)
        return;
    ctl.dirty = 0u;
    plat_lights(ctl.lit_b, ctl.lit_k, ctl.dim_b, ctl.dim_k, ctl.dim_b | ctl.dim_k ? 2 : 0);
    plat_lights_mid(ctl.mid_b, ctl.mid_k);
}
/* WHAT'S NEW (18 Dec 2026, FLEXOR: "pour les gens qui utilisaient déjà le firmware avant, comment faire pour qu'ils
 * comprennent les changements ... mettre en avant le fait qu'il y a des choses qui vont changer"): once, in EXPERT,
 * after the update (set2.news under NEWS_V); any button or key lets it go, written at once while stopped (else with the
 * next SAVE / AUTO SAVE); the press does nothing else */
static uint8_t news_drawn;
static uint32_t news_up(void)
{
    return !LB_CUSTOM && set2.news < NEWS_V && !LB_NOBRK && !LB_NOKICK && !ui.intro && !ui.lobo_t && !ctl_on;   /* (the editions:
                                          * their own pages, not the public's news) */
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
    app_say("THE KICK", "EDIT");
}
static void news_draw(void)              /* (23 Dec 2026: MOTEUR 2, the kick; the second pages' words until 0.9.137). EXPERT's
                                          * words, then BEGINNER's: seven names, a line each, then six lines */
{
    static const char *const X[2][20] = {
        {"SUB", "PUNCH", "HIT", "BASE", "DIRT", "DICE", "KEYS",
         "SAW DEEP REESE GROWL MOTOR", "808 WOOD WHIP STAIRS RIP", "KNOCK SNAP, OR THE BREAK'S", "MAKE: WHAT IT IS MADE OF",
         "MAKE: WHAT IS DONE TO IT", "MAKE: RIGHT, ANOTHER KICK", "ARP, BLACK: MOD AIR CRK RSB",
         "A NEW KICK ENGINE: EDIT, P", "ALGORITHM: ITS SECOND PART, MAKE", "YOUR KICKS SOUND AS THEY DID",
         "ALL LEFT ON P: THE KICK AS IT WAS", "THE MANUAL: THE KICK", "PRESS ANY BUTTON"},
        {"KICK", "BASE", "DIRT", "DICE", "SOUND", "DIST", "MIX",
         "PRESET, THEN:", "WHAT IT IS MADE OF", "WHAT IS DONE TO IT", "RIGHT, ANOTHER KICK", "SUB PUNCH HIT, DARK OR RAW",
         "DRIVE DISTO SCREAM WRECK", "ITS FOUR LAYERS",
         "THE KICK HAS NEW PAGES", "EDIT: KICK SOUND SHAPE DIST EQ MIX", "YOUR KICKS SOUND AS THEY DID",
         "THE REST IS IN EXPERT: SYSTEM, SETUP", "THE MANUAL: THE KICK", "PRESS ANY BUTTON"}};
    static const uint8_t LY[6] = {38, 50, 180, 192, 204, 225};
    const char *const *t = X[NOVICE != 0u];
    uint32_t band, i;
    for (band = 0; band < 4u; band++) {
        int32_t top = (int32_t)band * 60;
        cv_begin(240, 60, C_BLACK);
        cv_oy = -top;
        cv_text2((240 - text2_w(&FONT_B, "WHAT'S NEW")) / 2, 4, &FONT_B, "WHAT'S NEW", C_HI);
        cv_rect(20, 64, 200, 1, C_HI);
        for (i = 0; i < 7u; i++) {
            int32_t y = 72 + 15 * (int32_t)i;
            cv_rect(8, y - 2, 44, 13, C_BLOCK);
            text_in(8, y - 2, 44, 13, t[i], C_HI, 0, 0);
            cv_text(58, y - 3, &FONT_XS, t[7u + i], C_WHITE);
        }
        for (i = 0; i < 6u; i++)
            cv_text((240 - text_w(&FONT_XS, t[14u + i])) / 2, LY[i], &FONT_XS, t[14u + i], i < 2u ? C_WHITE : i < 5u ? C_AMB : C_DIM);
        cv_oy = 0;
        cv_blit(0, (uint32_t)top);
    }
}
static void ctl_draw(void)               /* (once: the screen stays still) */
{
    static const char *const L[] = {"THE VST PLAYS, THIS FM-1", "IS ITS KEYS, KNOBS,", "BUTTONS AND MASTER", "",
                                    "UNPLUG OR CLOSE THE VST", "TO COME BACK"};
    uint32_t band, i;
    for (band = 0; band < 4u; band++) {
        int32_t top = (int32_t)band * 60;
        cv_begin(240, 60, C_BLACK);
        cv_oy = -top;
        cv_text2((240 - text2_w(&FONT_B, "CONTROLLER")) / 2, 62, &FONT_B, "CONTROLLER", C_HI);
        cv_rect(40, 92, 160, 2, C_HI);
        for (i = 0; i < 6u; i++)
            cv_text((240 - text_w(&FONT_XS, L[i])) / 2, 112 + 12 * (int32_t)i, &FONT_XS, L[i], i < 3u ? C_WHITE : C_GRAY);
        cv_oy = 0;
        cv_blit(0, (uint32_t)top);
    }
}

#if LB_BIG
static uint8_t lb_hw_sel;               /* (0.9.79: the VST's core: SELECT turned on the FM-1 itself, as its CONTROLLER:
                                          * lbcore's lb_turn_hw) */
#endif
/* what SEL + ARP copies on the page shown (i 0), what SEL + REC clears there (1), in a word: a door's own, or the pages' of before; 0: nothing */
static const char *sel_own(uint32_t i)
{
    static const uint8_t W[DOORS][2] = {[D_KP] = {CT_KICK, 0}, [D_DR] = {CT_DRUM, 0}, [D_DP] = {CT_DROP, 0}, [D_SQ] = {CT_BAR, CT_ROW},
        [D_KQ] = {CT_BANK, CT_KEY}, [D_PL] = {CT_BP, CT_ROW}, [D_FX] = {0, CT_EFFECT}, [D_SP] = {0, CT_EFFECT}};
    const page_t *x = pg_on();
    uint32_t r = pg_row(), d = r < ROWS ? ROW[r].door : 0u;
    if (r >= ROWS || (x ? !(i ? x->clear : x->copy) : i ? d != D_SQ && d != D_FX && r != R_KFX : d == D_SQ || d == D_PL))
        return 0;
    return CARD_THIS[!i || d != D_KP ? W[d][i] : r == R_KFX ? CT_EFFECT : r == R_KP + 5u ? CT_BAND : 0u];
}
static uint32_t home_in;                 /* (when HOME last changed the page, ms: two presses in a hurry land where the first did) */
static void tempo_turn(int32_t d)        /* the tempo, 1 BPM a detent: SEL + SELECT, any page */
{
    char t[16];
    if (ext_active()) {
        app_say("TEMPO", "EXT CLOCK");   /* the outside clock has the tempo */
        return;
    }
    set.tempo_x10 = (uint16_t)clamp((int32_t)set.tempo_x10 + d * 10, 400, 3000);
    changed();
    tenths_text(set.tempo_x10, t);
    app_say("BPM", t);
}
/* (24 Dec 2026, judge-builder) LB_BORROW 0: only what LFO always did: held, K1-K4 the four levels on any page, the page of before
 * back as it is let go. For every button and any key (1, fewer's) it isn't ready: a page button pressed while a white or a black
 * key is held gave its page back as it was let go (with a roll or a loop under the other hand no page could be reached), and a
 * knob turned before the button was quite up (120 ms) did the same. It needs a key pressed AFTER the button, and the button
 * down for 350 ms at least before the knob or the key */
static uint8_t bw_b, bw_used;            /* (fewer: hold to borrow, below) */
static void enc_one(int k, int32_t d, uint32_t btn)   /* an encoder turned d (input's: SELECT, ALGORITHM, PRESETS a
                                          * detent at a time, 0.9.83) */
{
    int kn = k >= EN_K1 && k <= EN_K4, sel = (btn >> B_SEL & 1u) != 0u, rec = rec_mod() && !sel, own = bk_knobs_held();
    uint32_t i = (uint32_t)(k - EN_K1);
    bkm_seq++;                           /* (a detent may change a key's function: bkf_mask afresh) */
    ui.touched = 1u;
    foot_off();
    head_off();
    if (bw_b && (LB_BORROW ? k != EN_SELECT : kn))
        bw_used = 1u;
    if (ui.page == PG_KICK && kn && !sel)
        hint_done(4u);                   /* (the hints: a knob of the kick's turned) */
    ui.help = rm_card = sel_card = 0u;   /* (SEL's or REC's card, or the click that would open it: a turn closes it, and does
                                          * what it does without it) */
    if (sel)
        ui.tap_combo = 1u;               /* (SEL + a knob is no tap) */
    if (rec)
        rm_combo = 1u;                   /* (nor REC + one) */
    if (kn && btn & 1u << B_LFO) {       /* LOAF BREAKER: LFO held + K1 the break's level, K2 the kick's, K3 the drums', K4 the FX fader,
                                          * on any page, 5 % a detent: LEVELS shown meanwhile, the page of before back as LFO is let go
                                          * (bw_after) */
        if (pg_row() != R_LV)
            pg_go(R_LV, PG_LEFT);
        lvl_fast = 1u;
        knob_turn(k, d);
        lvl_fast = 0u;
        ui.lfo_hold = 2u;
        ui.redraw |= RG_FOOT | RG_BLOCKS | RG_HEAD;
        return;
    }
    if (kn && rec && !own && reck_fn(i)) {   /* (0.9.93: REC + K1-K4, REC held or locked: its REC function; none: the knob as it is) */
        selk_turn(reck_fn(i) - 1u, 0, d);
        ui.redraw |= RG_FOOT;
        return;
    }
    if (kn && sel && !own) {             /* LOAF BREAKER: SEL + K1-K4, on any page: the kick's four live functions */
        selk_turn(selk_fn(i), 0, d);
        if (!LB_CUT_MOTION)
            mo_rec(i);                   /* (0.9.85: MOTION's REC on, playing: written into the pattern's motion) */
        ui.redraw |= RG_FOOT;
        return;
    }
    switch (k) {                         /* THE ONE TABLE (SPEC 1.1), the same on every page; the page's own rows and its ready ones by its
                                          * line, ui/page.c */
    case EN_SELECT:
        if (sel)
            tempo_turn(d);
        else if (rec)
            hset_turn(3, d);             /* (4 Dec 2026, FLEXOR: BREAK TIME, right HALF then HALF FAST, left NORMAL) */
        else {
            pg_tab(d);
            ui.home_combo = 1u;          /* (HOME held: its release no page) */
        }
        return;
    case EN_ALGO:
        if (sel)
            break_turn(d);
        else if (rec)                    /* (1 Dec 2026, FLEXOR: "changer de break pattern en live") */
            poly_preset_turn(d);
        else
            pg_algo(d);
        return;
    case EN_PRESET:
        if (rec || (sel && pg_row() < ROWS && ROW[pg_row()].door == D_KP))   /* (REC: the pattern, everywhere; on the KICK's page PRESETS
                                          * alone is the kick: SEL + PRESETS the pattern) */
            pattern_pick(d);
        else if (sel)
            kick_mem_turn(d);
        else
            pg_presets(d);
        ui.redraw |= RG_FOOT;
        return;
    default:
        break;
    }
    if (!held_turn(k, d)) {              /* (a key held: its knobs, held.c) */
        if (kn && !pg_on() && !knob_name((int)i)[0])
            return;                      /* (rule 1: no card, nothing turned; a door's: page_turn) */
        knob_turn(k, d);
        if (!pg_on() && pg_row() < ROWS && ROW[pg_row()].lay & LY_HEAR)
            hear_ask();                  /* (EDIT's pages of before; a door's: page_turn) */
    }
}
/* a PLAY that will give no sound says why, once a PLAY (SPEC 2.0): the speaker shut and nothing else to hear by (a computer on USB
 * records), the pot under 2 %, the break and the kick both at 0 */
static void play_why(void)
{
    const char *w = !MFX_NOSPK && app_spk_cut && !usb_pc() ? MU_SPK : plat_master() < 82u ? MU_MASTER :
                    (LB_NOBRK || !set.brk_level) && (LB_NOKICK || set.kick.volume < 0.005f) ? MU_MIX : 0;
    if (w) {
        ui.msg_until = 0u;               /* (what a knob was saying: over) */
        head_say("NO SOUND", w, 3500u);
        head_ttl = 1u;                   /* (as a title: the next press or turn takes it away) */
    }
}
static uint8_t alien_due;                /* (a power-on's: ANOTHER VERSION'S SAVE still to be said) */
static void input(void)
{
    uint32_t keys = plat_keys(), btn = plat_buttons(), now = plat_ms() | 1u, i, sel_now = btn >> B_SEL & 1u;   /* (odd: app_frame) */
    uint32_t raw;                        /* (0.9.50: the keys as pressed; keys without SEL WHITE's held) */
    const page_t *dr;
    uint32_t kdn, kup, bdn, lus = 0u;    /* (lus: KICK › MORE › LEVEL's MATCH ALL stopped by this pass, its kick + 1) */
    uint32_t row, on;                    /* (the line on the screen, the button it is under) */
    int sp;
    bkm_seq++;                           /* (9 Dec 2026: the keys' functions afresh this frame: bkf_mask) */
    if (ctl_on) {                        /* (0.9.79: CONTROLLER: the keys go to the VST) */
        ctl_input();
        return;
    }
    if (ui.sel_lock) {                   /* LOAF BREAKER: SEL locked (SEL x2): it counts as held, lit, until
                                          * pressed again (that press no click) */
        if (sel_now && !ui.sel_raw) {
            ui.sel_lock = 0u;
            ui.tap_pend = 0u;            /* (LOAF BREAKER, 0.258: locking looked like a press: freed, no click, no
                                          * card) */
            app_say("SEL", "FREE");
        } else
            btn |= 1u << B_SEL;
    }
    {
        /* THE ONE RULE (SPEC 1.1, 2.3): held, the REC layer; twice within 400 ms, it stays, until pressed again; tapped, on SEQ the
         * record on or off, elsewhere off if it records, or else its card. Under SEL it is SEL + REC, the clear, and no layer */
        static uint8_t rk_held, rk_mod;
        if (btn >> B_REC & 1u) {
            if (!rk_held) {
                rk_held = 1u;
                foot_off();              /* (a page's title or line: gone at any press, below, REC as a layer too) */
                head_off();
                rk_mod = (uint8_t)!sel_now;
                help_was = ui.help;
                ui.help = 0u;
                if (rk_mod && rm_lock) {
                    rm_lock = 0u;
                    rm_free = 1u;        /* (that press frees it, no click) */
                    app_say("REC", "FREE");
                } else if (rk_mod) {
                    rm_free = rm_combo = 0u;
                    rm_t = now;
                    rm_sel = ui.sel_lock;
                    if (ui.sel_lock) {   /* (0.9.94, FLEXOR: "les deux ne peuvent pas se croiser": REC pressed frees
                                          * a locked SEL, and is REC from there) */
                        ui.sel_lock = 0u;
                        ui.tap_pend = 0u;
                        btn &= ~(1u << B_SEL);
                        app_say("SEL", "FREE");
                    }
                }
                rm_hold = rk_mod;
            }
            if (rk_mod)
                btn &= ~(1u << B_REC);
        } else {
            if (rk_mod && !rm_free && !rm_combo && now - rm_t < 400u) {   /* (up alone: a click) */
                rm_clicks = (uint8_t)(now - rm_click_t < 400u && rm_clicks ? 2u : 1u);
                rm_click_t = now;
                if (rm_clicks == 2u) {   /* (the second: the layer, locked, and the record as it was before the first) */
                    rm_clicks = 0u;
                    rm_lock = 1u;
                    ui.sel_lock = 0u;    /* (0.9.94: SEL freed, one locked at a time) */
                    if (ui.rec != rm_was)
                        rec_toggle();
                    rec_step = rm_step;
                    app_say("REC", "LOCKED: PRESS TO FREE");
                } else {
                    rm_was = ui.rec;
                    rm_step = rec_step;
                    rm_card = 0u;
                    if (rm_sel)          /* (SEL was locked: a clear wants it under a finger; nothing recorded either) */
                        app_say("REC", HD_SEL);
                    else if (ui.rec || (LAY_REC_TAP && pg_row() < ROWS && ROW[pg_row()].btn == B_SEQ))
                        rec_toggle();
                    else
                        rm_card = 1u;    /* (its card, once no second press can come) */
                }
            }
            rk_held = rk_mod = rm_hold = 0u;
        }
        if (rm_clicks && now - rm_click_t >= 400u) {
            rm_clicks = 0u;
            if (rm_card)
                ui.help = help_was == 2u ? 0u : 2u;
        }
        if (sel_now && !ui.sel_raw && (rm_lock || rm_hold)) {   /* (0.9.94, FLEXOR: SEL pressed frees REC, locked or held: SEL
                                          * from there; REC still held does nothing, no click) */
            rm_lock = rm_hold = 0u;
            rm_free = 1u;
            app_say("REC", "FREE");
        }
    }
    {                                    /* (2 Dec 2026, FLEXOR: "pour sel + octaves et rec + octaves": OCT- / OCT+ pressed
                                          * with SEL (held or locked) or REC (REC MODE BLACK KEYS) and a function given
                                          * there (ARP › SEL BLK / REC BLK, left of key 1): a black key, 11 / 12, among the
                                          * keys at OCT_KBIT, held until let go; the pitch untouched. Nothing given: as
                                          * ever) */
        static uint8_t oct_prev, oct_v, oct_pg;
        uint32_t o, raw_o = 0u;
        for (o = 0; o < 2u; o++) {
            uint32_t b = o ? B_OCTUP : B_OCTDN, h = btn >> b & 1u;
            raw_o |= h << o;
            if (!h || !(oct_prev >> o & 1u))   /* (a door's, from the press to the release) */
                oct_pg = (uint8_t)((oct_pg & ~(1u << o)) | (uint32_t)(h && pg_black(11u + o)) << o);
            if (oct_pg >> o & 1u) {
                btn &= ~(1u << b);
                continue;
            }
            if (ui.page == PG_OVL && BK_SL_PAGE && !pg_on()) {   /* (5 Dec 2026, FLEXOR: "que les octaves fonctionnent de la même façon
                                          * sur sel black et rec"): on ARP › SEL BLK / REC BLK, OCT- / OCT+ pick themselves,
                                          * as a black key there does; the pitch and their functions untouched */
                if (h && !(oct_prev >> o & 1u)) {
                    ui.bk_sel = (uint8_t)(11u + o);
                    bk_say();
                    ui.redraw |= RG_BLOCKS | RG_FOOT;
                }
                oct_v &= (uint8_t)~(1u << o);
                btn &= ~(1u << b);
                continue;
            }
            if (h && !(oct_prev >> o & 1u)) {
                bk_sel_dn &= (uint16_t)~(1u << (11u + o));
                bk_rec_dn &= (uint16_t)~(1u << (11u + o));
                if (btn & 1u << B_SEL && selb_fn(11u + o)) {
                    oct_v |= (uint8_t)(1u << o);
                    bk_sel_dn |= (uint16_t)(1u << (11u + o));
                    ui.tap_combo = 1u;   /* (no SEL click) */
                } else if (rec_mod() && recb_fn(11u + o)) {
                    oct_v |= (uint8_t)(1u << o);
                    bk_rec_dn |= (uint16_t)(1u << (11u + o));
                    rm_combo = 1u;
                }
            }
            if (!h)
                oct_v &= (uint8_t)~(1u << o);
            if (oct_v >> o & 1u) {
                keys |= 1u << (OCT_KBIT + o);
                btn &= ~(1u << b);
            }
        }
        oct_prev = (uint8_t)raw_o;
    }
    if (sel_now && !ui.sel_raw)
        ui.sel_t = now;                  /* (LOAF BREAKER: SEL down: held a moment, the foot shows its knobs) */
    ui.sel_raw = (uint8_t)sel_now;
    kdn = keys & ~ui.keys;
    kup = ui.keys & ~keys;
    bdn = btn & ~ui.btn;
    if (kdn | bdn) {
        foot_off();
        head_off();
        pg_press();                      /* (a part that has gone leaves the screen) */
    }
    hear_poll(now);
#if LB_AG
    if (kdn | bdn)
        ag.t = now;                      /* (23 Dec 2026: LEVEL hears the kicks in silence once nothing is touched) */
#endif
    if (LUALL_R && (kdn || bdn)) {        /* (18 Dec 2026: KICK › MORE › LEVEL's MATCH ALL on a kick of its own: a press
                                          * stops it first, back on the player's kick, which the press then acts on) */
        lus = LUALL_R;
        lu_all_stop();
    }
    int k;
    if (keys != ui.keys || btn != ui.btn)
        ui.touched = 1u;                 /* (read here too between frames: app_input_only) */
    if (ui.lobo_t) {                     /* RESET ALL's screen up: a press only ends it (app_frame) */
        for (i = 0; i < 16u; i++)        /* (but what is let go is let go: no key loop or pad left on) */
            if (kup >> WK[i] & 1u && !pg_white(i, 0u))
                brk_key((int)i, 0);
        for (i = 0; i < BRK_NPADS; i++)
            if ((kup & PAD_BIT(i)))
                brk_pad((int)i, 0);
        for (k = 0; k < NE; k++)
            if (plat_enc(k))
                ui.touched = 1u;
        ui.home_hold = ui.tap_pend = ui.lfo_hold = 0u;
        ui.keys = keys;
        ui.btn = btn;
        return;
    }
    if (news_up()) {                     /* (18 Dec 2026: WHAT'S NEW, any press lets it go, nothing else) */
        for (k = 0; k < NE; k++)
            (void)plat_enc(k);
        if (bdn || kdn)
            news_done();
        ui.keys = keys;
        ui.btn = btn;
        return;
    }
    raw = keys;
    sp = slices_page();
    for (i = 0; i < 16u; i++)            /* (0.9.56, FLEXOR: SEL + a white key: the key as without SEL, and SEL let go
                                          * after it no click, no card; SEL WHITE's shortcuts gone in 0.9.71, FLEXOR) */
        if (kdn & 1u << WK[i] && btn & 1u << B_SEL && !drum_hear_key(i))
            ui.tap_combo = 1u;
    ovl_keys(keys, kdn);                 /* the OVERLAY page's white keys (and the latched ones, any page) */
    dr = pg_on();
    for (i = 0; i < 16u; i++) {          /* white keys: slices, or a page's own */
        if (i && (kdn | kup) >> WK[i - 1u] & 1u)
            dr = pg_on();                /* (that key may have changed the page; else looked up once a pass, not sixteen times) */
        if (((kdn >> WK[i] & 1u) && pg_white(i, 1u)) || ((kup >> WK[i] & 1u) && pg_white(i, 0u)))
            continue;                    /* (a door's; what it leaves are the slices) */
        if (dr)
            goto slice;
        if (ui.page == PG_OVL)
            continue;
        if (kick_keys_page()) {          /* (18 Dec 2026, issue #10: HOME › KICKS's keys) */
            if (kdn >> WK[i] & 1u) {
                if (sel_now && i < 15u)
                    kk_take(i);
                else if (i == 15u && !(ui.rec && playing_now())) {   /* (key 16: the kick once, on its TIMING, its PITCH;
                                          * REC playing: written into the lane as ever) */
                    k16_n++;
                    app_say("KICK", !playing_now() || !(k16_cfg() & 3u) ? "ONE SHOT" :
                            (k16_cfg() & 3u) == 1u ? "ONE SHOT ON 1/16" : (k16_cfg() & 3u) == 2u ? "ONE SHOT ON 1/8" :
                            "ONE SHOT ON THE BEAT");
                    ui.aud_t = now;
                    ui.aud_d = 0u;
                    ui.redraw |= RG_BLOCKS;
                } else if (kk_mode == 4u && i < 15u) {   /* (18 Dec 2026, CHAIN: the key joins the chain, or leaves it) */
                    uint32_t j, f = KK_CN;
                    for (j = 0; j < kk_cn; j++)
                        if (kk_chn[j] == (int8_t)i)
                            f = j;
                    if (f < KK_CN) {
                        for (j = f; j + 1u < kk_cn; j++)
                            kk_chn[j] = kk_chn[j + 1u];
                        kk_cn--;
                        app_say("CHAIN", kk_cn ? "KEY OUT" : "EMPTY");
                    } else if (kk_cn < KK_CN) {
                        kk_chn[kk_cn++] = (int8_t)i;
                        app_say(kk_cn == 1u ? "CHAIN FROM" : "CHAIN THEN", kr_name_s(i));
                    } else
                        app_say("CHAIN", "FULL: 4 KEYS");
                    ui.redraw |= RG_BLOCKS;
                } else if (i == 15u || !playing_now()) {
                    midi_drum(DR_KICK);
                    app_say("KICK", i == 15u ? "ONE SHOT" : kr_name_s(i));
                    ui.aud_t = now;      /* (its card lit, as the keys stopped) */
                    ui.aud_d = 0u;
                    ui.redraw |= RG_BLOCKS;
                } else if (kk_lat) {     /* (18 Dec 2026, LATCH: the key latches, the same again unlatches) */
                    kr_lat = (int8_t)(kr_lat == (int8_t)i ? -1 : (int8_t)i);
                    app_say(kr_lat < 0 ? "KICKS" : "KICKS LATCHED", kr_lat < 0 ? "UNLATCHED" : kr_name_s(i));
                    ui.redraw |= RG_BLOCKS;
                } else {
                    kr_key = (int8_t)i;
                    app_say("KICKS", kr_name_s(i));
                }
            }
            continue;
        }
        if (drum_hear_key(i)) {          /* LOAF BREAKER: the KICK menu (big or classic, its EQ and FX parts too) and the
                                          * drums' pages (big or classic), stopped: keys 1-5 play the KICK, SNARE, HAT,
                                          * CLAP once each (to hear them); playing, they play slices as ever */
            if (kdn >> WK[i] & 1u) {
                midi_drum(i);
                if (!(ui.page == PG_KICK && KCLS_R))   /* (where no card lights: its name on the strip) */
                    app_say("PLAY", DRUM_NAME[i]);
                ui.aud_t = now;
                ui.aud_d = (uint8_t)i;
                ui.redraw |= RG_BLOCKS;
            }
            continue;
        }
        if (ui.page == PG_SPLIT && set.brk < WK_NB && spd_of(set.brk) == SPD_GRID) {   /* (8 Dec 2026: the split's GRID, a 16th A or B) */
            if (kdn >> WK[i] & 1u)
                split_key(i);
            continue;
        }
        if (ui.page == PG_CHAOS && ui.chpg == 3u && !NOVICE) {   /* (1 Dec 2026: HOME › POLY, the row's steps on /
                                          * off; BEGINNER: the slices) */
            if (kdn >> WK[i] & 1u)
                poly_key(i);
            continue;
        }
        if (!LB_CUT_METRO && ui.page == PG_GLOBAL && !ui.gpage) {   /* (0.9.81, FLEXOR: SYSTEM › MIDI: any white key a
                                          * tap; the CUSTOM: the slices) */
            if (kdn >> WK[i] & 1u)
                tap_tempo();
            continue;
        }
        if (ui.page == PG_GLOBAL && ui.gpage == 3u) {   /* LOAF BREAKER: GLO EFFECTS: keys 1-8 each an effect on or off */
            if (!LB_CUT_SFX && i < SFX_N - 1u && kdn >> WK[i] & 1u)
                sfx_toggle(i + 1u, -1);
            continue;
        }
        if (ui.page == PG_SEQ && ui.seqv == SV_KK) {   /* (18 Dec 2026: KICK KEYS, the key edited's steps) */
            if (kdn >> WK[i] & 1u)
                kk_step(i);
            continue;
        }
        if (ui.page == PG_SEQ && !SEQ_BRK && LB_SEQ_KEYS && ui.seqv != SV_STEP && ui.seqv != SV_SCENE) {   /* the SEQ page: a break step to edit, or a drum lane's steps (LOAF
                                          * BREAKER, 0.234: on its BREAK entry, the slices) */
            if (ui.rec && sl_notes(ui.seq_lane) && playing_now()) {   /* LOAF BREAKER: REC, playing, a drum lane:
                                          * any white key plays its drum and writes it at the nearest 16th */
                if (kdn >> WK[i] & 1u)
                    midi_drum(sl_drum(ui.seq_lane));
                continue;
            }
            if (sl_notes(ui.seq_lane)) { /* LOAF BREAKER: a drum lane's key acts as it comes up, unless a knob
                                          * turned meanwhile (then that step's own: NOTE, HITS, CHANCE, NUDGE; the foot
                                          * names them while it is held) */
                if (kdn >> WK[i] & 1u) {
                    ui.note_key = (uint8_t)(i + 1u);
                    ui.note_turned = 0u;
                    ui.redraw |= RG_FOOT;
                }
                if (kup >> WK[i] & 1u && ui.note_key == i + 1u) {
                    if (!ui.note_turned)
                        seq_key(i);
                    ui.note_key = 0u;
                    ui.redraw |= RG_FOOT;
                }
                continue;
            }
            if (kdn >> WK[i] & 1u)
                seq_key(i);
            continue;
        }
    slice:
        if (kdn >> WK[i] & 1u) {
            if (step_entry() && i < n_slices())
                step_write(i + 2u, (int)i);   /* (29 Nov 2026: SEQ's STEP, stopped: on the step, then the next) */
            else if (ui.rec)
                rec_slice(i);            /* REC: into the pattern too (stopped: step by step, LOAF BREAKER) */
            brk_key((int)i, 1);
            ui.key_focus = (int8_t)i;    /* the engine loops the key pressed last */
            ui.key_since = now;
            ui.key_turned = 0u;
        }
        if (kup >> WK[i] & 1u)
            brk_key((int)i, 0);
    }
    kick_keys_poll(keys);
    if (ui.key_focus >= 0 && (!slices_page() || !(keys >> WK[ui.key_focus] & 1u))) {
        ui.key_focus = -1;               /* let go: the lowest key still held loops (as in the engine), or none */
        if (slices_page())
            for (i = 16u; i-- > 0u;)
                if (keys >> WK[i] & 1u) {
                    ui.key_focus = (int8_t)i;
                    ui.key_since = now;
                }
    }
    if (kdn >> BK[10] & 1u && step_entry()) {   /* (29 Nov 2026, FLEXOR: SEQ's STEP, stopped: the last black key a
                                          * REST, nothing else) */
        step_write(0u, -1);
        kdn &= ~(1u << BK[10]);
    }
    for (i = 0; i < 11u; i++)
        if (kdn >> BK[i] & 1u && pg_black(i))
            kdn &= ~(1u << BK[i]);       /* (a door's: the key does no more) */
    if (!pg_on() && ui.page == PG_OVL && ((ui.opage >= 1u && ui.opage <= 2u) || ui.opage == 7u)) {   /* (0.9.93: REC BLK too) LOAF BREAKER: ARP › BLACK KEYS (0.9.49: and SEL KEYS): a black key
                                          * picks itself (what was held lets go as ever; nothing new starts) */
        for (i = 0; i < 11u; i++)
            if (kdn >> BK[i] & 1u)
                bk_pick(i);
        for (i = 0; i < 11u; i++)
            kdn &= ~(1u << BK[i]);
    }
    for (i = 0; i < 11u; i++)            /* (0.9.49, FLEXOR: a black key pressed with SEL held or locked: its SEL KEYS
                                          * function until it is let go, when it has one) */
        if (kdn >> BK[i] & 1u) {
            if (btn & 1u << B_SEL)
                ui.tap_combo = 1u;       /* (no SEL click; 0.9.56, FLEXOR: nothing assigned, the key as without SEL) */
            if (btn & 1u << B_SEL && selb_fn(i))
                bk_sel_dn |= (uint16_t)(1u << i);
            else
                bk_sel_dn &= (uint16_t)~(1u << i);
            if (rec_mod())               /* (0.9.93: REC held or locked: its REC function, when it has one) */
                rm_combo = 1u;
            if (rec_mod() && !(bk_sel_dn >> i & 1u) && recb_fn(i))
                bk_rec_dn |= (uint16_t)(1u << i);
            else
                bk_rec_dn &= (uint16_t)~(1u << i);
        }
    for (i = 0; i < BRK_NPADS; i++) {    /* black keys: the pads, held; the last one pressed has the screen (LOAF
                                          * BREAKER: on the keys the layout gives them, app.c bk_fn) */
        if (i <= PAD_ROLL32) {           /* LOAF BREAKER: the rolls, through their THRU (the break, the kick, both) */
            if ((kdn & PAD_BIT(i))) {
                roll_key(i, 1, 0);       /* (0.9.56, FLEXOR: SEL + a roll with nothing assigned: the roll as without SEL;
                                          * the kick alone with SEL until 0.9.55) */
                ui.pad_focus = (int8_t)i;
                ui.pad_since = now;
            }
            if ((kup & PAD_BIT(i)) && !(keys & PAD_BIT(i)))
                roll_key(i, 0, 0);
            continue;
        }
        if (lat_bit(i) >= 0 && bk_lat() >> lat_bit(i) & 1u) {   /* (0.9.26, FLEXOR: REVERSE, FREEZE, GATE, RANDOM's
                                          * K4 LATCH: a press on, a press off) */
            if ((kdn & PAD_BIT(i))) {
                pad_latched ^= (uint16_t)(1u << i);
                brk_pad((int)i, pad_latched >> i & 1u);
                ui.pad_focus = (int8_t)i;
                ui.pad_since = now;
                app_say(PAD_TITLE[i], pad_latched >> i & 1u ? "LATCHED" : "OFF");
            }
            continue;
        }
        if (pad_latched >> i & 1u && !(keys & PAD_BIT(i))) {   /* (its LATCH turned off, let go: off) */
            pad_latched &= (uint16_t)~(1u << i);
            brk_pad((int)i, 0);
            continue;
        }
        if (i == PAD_HALF && set.half_mt_off & 2u) {   /* LOAF BREAKER: HALF SPEED's LATCH: a press on, a press
                                          * off (its knobs while held, as ever) */
            if ((kdn & PAD_BIT(i))) {
                half_lat ^= 1u;
                brk_pad((int)i, half_lat);
                ui.pad_focus = (int8_t)i;
                ui.pad_since = now;
                app_say("HALF SPEED", half_lat ? "LATCHED" : "OFF");
            }
            continue;
        }
        if (i == PAD_HALF && half_lat && !((keys & PAD_BIT(i)))) {   /* (LATCH turned off, let go: off) */
            half_lat = 0u;
            brk_pad((int)i, 0);
            continue;
        }
        if ((kdn & PAD_BIT(i))) {
            brk_pad((int)i, 1);
            ui.pad_focus = (int8_t)i;
            ui.pad_since = now;
        }
        if ((kup & PAD_BIT(i)) && !(keys & PAD_BIT(i)) && !(i == PAD_HALF && half_lat))
            brk_pad((int)i, 0);
    }
    for (i = 0; i < 11u; i++) {          /* GLOUPI BREAKS: the ARP key, an OVERLAY effect (ovl.c); 0.9.45, FLEXOR:
                                          * each ARP key its own, several at once */
        uint32_t kb = 1u << BK[i];
        if (bk_fn(i) != BKF_ARP)
            continue;
        if (kdn & kb) {
            ovl_pad_key(i, 1);
            ui.pad_focus = (int8_t)BKF_ARP;
            ui.pad_since = now;
        } else if ((kup & kb) && !(keys & kb))
            ovl_pad_key(i, 0);
    }
    for (i = 0; i < 11u; i++) {          /* (8 Dec 2026, FLEXOR) the NTE keys, each its own note, as the ARP keys */
        uint32_t kb = 1u << BK[i];
        if (bk_fn(i) != BKF_NTE)
            continue;
        if (kdn & kb) {
            char t[12];
            int32_t n = ntk_note(i);
            ntk_key(i, 1);
            ui.pad_focus = (int8_t)BKF_NTE;
            ui.pad_since = now;
            ui.redraw |= RG_FOOT;
            t[0] = n > 0 ? '+' : 0;
            int_text(n, t + (n > 0));
            text_cat(t, ntk_latch(i) ? (nte_lat >> i & 1u ? " ST ON" : " ST OFF") : " ST");
            app_say(ntk_tgt(i) == NT_KICK ? "KICK NOTE" : ntk_tgt(i) == NT_BREAK ? "BREAK NOTE" : "NOTE", t);
        } else if ((kup & kb) && !(keys & kb))
            ntk_key(i, 0);
    }
    nte_poll();
    if (kdn & PAD_BIT(BKF_SUB)) {        /* LOAF BREAKER (0.9.43, FLEXOR): SUB, a switch: the kick's SUB FX (the SUB
                                          * layer's effect, whichever EDIT set) used or not, its settings never touched
                                          * (as DST, DRV; GLOUPI BREAKS to 0.9.43: SUB DRIVE itself on and off) */
        set.selk_hi ^= 64u;
        app_say("SUB FX", subfx_off ? "OFF" : set.kick.l[KL_SUB].fx != KFX_OFF ? "ON" : "ON (NONE SET)");
        changed_kick();
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (kdn & PAD_BIT(BKF_SDR)) {        /* LOAF BREAKER (0.9.57, FLEXOR: "refaire venir le sub drive on / off"): SDR,
                                          * as GLOUPI BREAKS' SUB to 0.9.42: the SUB layer's effect DRIVE (its mix up
                                          * from nothing, the SUB FX switch on so it is heard), the next press OFF */
        kick_layer_t *l = &set.kick.l[KL_SUB];
        if (l->fx == KFX_DRIVE && !subfx_off)
            l->fx = KFX_OFF;
        else {
            l->fx = KFX_DRIVE;
            if (l->wet < 0.05f)
                l->wet = 1.0f;
            set.selk_hi &= (uint8_t)~64u;
        }
        app_say("SUB DRIVE", l->fx == KFX_DRIVE ? "ON" : "OFF");
        changed_kick();
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (kdn & PAD_BIT(BKF_CHS)) {        /* LOAF BREAKER (0.9.76, FLEXOR: "une nouvelle assignation de touche noire avec
                                          * un on / off pour le chaos"): CHS, a switch: HOME › CHAOS heard or not, its
                                          * settings kept; on with nothing set, CHAOS 40 to hear it */
        int heard = !chaos_off && kx2.ch_tag == CH_TAG && (kx2.chaos[0] || kx2.chaos[1] || kx2.chaos[2]);
        if (kx2.ch_tag != CH_TAG) {
            kx2.ch_tag = CH_TAG;
            memset(kx2.chaos, 0, sizeof kx2.chaos);
        }
        if (set2.ch[4] & 1u)             /* (0.9.95, FLEXOR: its K1 LATCH OFF: CHAOS while held, a fill by hand) */
            heard = 0;
        kx2.ch_sw = (uint8_t)(CH_SW | (heard ? 1u : 0u));
        if (!heard && !kx2.chaos[0] && !kx2.chaos[1] && !kx2.chaos[2])
            kx2.chaos[0] = 40u;
        chaos_push();
        set_dirty = 1u;
        app_say("CHAOS", set2.ch[4] & 1u ? "WHILE HELD" : heard ? "OFF" : "ON");
        ui.pad_focus = (int8_t)BKF_CHS;  /* (0.9.95: held, K1 LATCH, K2 SEED) */
        ui.pad_since = now;
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (set2.ch[4] & 1u && kup & PAD_BIT(BKF_CHS) && !(keys & PAD_BIT(BKF_CHS)) && !chaos_off) {
        kx2.ch_sw = (uint8_t)(CH_SW | 1u);   /* (LATCH OFF: let go, CHAOS off) */
        chaos_push();
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (kdn & PAD_BIT(BKF_MOT)) {        /* LOAF BREAKER (0.9.86, FLEXOR: "une touche noire motion on off"): MOT, a switch:
                                          * the motions played or not (M SET's bit 2), what they hold kept, REC as ever */
        mo_set_put(mo_set() ^ 4u);
        app_say("MOTION", mo_off() ? "OFF" : "ON");
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (kdn & PAD_BIT(BKF_PEQ)) {        /* LOAF BREAKER (0.9.93, FLEXOR: "un setting touche noire on / off pour la totalité
                                          * des eq pré disto (qui ne modifie rien à l'allumage comme ... xsub)"): PEQ, a
                                          * switch: the kick's PRE EQ (PRE L, PRE M, PRE H) flat or back, nothing changed */
        kick_px_t *x = kpx_at(set.kslot);
        x->xoff ^= 2u;
        changed_kick();
        set_dirty = 1u;
        app_say("PRE EQ", x->xoff & 2u ? "OFF" : "ON");
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (kdn & PAD_BIT(BKF_MEQ)) {        /* (20 Dec 2026, FLEXOR: "un mid EQ on-off qui va juste tout kill ou tout
                                          * rallumer"): MEQ, as PEQ, the kick's MID EQ flat or back, nothing changed */
        kick_px_t *x = kpx_at(set.kslot);
        x->xoff2 ^= KO2_MEQ;
        changed_kick();
        set_dirty = 1u;
        app_say("MID EQ", x->xoff2 & KO2_MEQ ? "OFF" : "ON");
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
#if LB_KM2
    if (kdn & PAD_BIT(BKF_MOD)) {        /* (22 Dec 2026, FLEXOR: "différents modes de kick"): MOD, a switch: the kick's
                                          * modes of SUB, PUNCH and HIT heard, or its 909 back, nothing changed */
        kick_px_t *x = kpx_at(set.kslot);
        const kick_src_t *s = k2_at(set.kslot);
        if (!(s->sub || s->punch || s->hit)) {
            x->xoff2 &= (uint8_t)~KO2_MOD;
            app_say("NO MODE YET", "HOLD: SUB PUNCH HIT");
        } else {
            x->xoff2 ^= KO2_MOD;
            app_say("KICK MODES", x->xoff2 & KO2_MOD ? "OFF" : "ON");
        }
        changed_kick();
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    /* (AIR: the kick's tail over before the next one while held; LATCH: a press each. CRACK, FLEXOR: "a voir a
     * l'application et dans l'ergonomie": the kick that falls with a snare of the break takes it into its dirt; a press
     * each, or LATCH OFF while held) */
    k2_hold(kdn, keys, BKF_AIR, &k2_air, k2_air_key(), dx.airl & 1u, "ON");
    k2_hold(kdn, keys, BKF_CRK, &k2_crk, k2_crk_key(), !(dx.airl & 2u), "ON THE BREAK'S SNARES");
    if (kdn & PAD_BIT(BKF_RSB)) {        /* (23 Dec 2026, FLEXOR: "une touche noire roll sub on-off, comme les kills"): RSB,
                                          * a switch for every kick; from the next kick on */
        dx.rs = k2_roll() ? RS_OFF : RS_ON;
        app_say("ROLL SUB", dx.rs == RS_ON ? "ON" : "OFF");
        changed_kick();
        set_dirty = 1u;
        ui.redraw |= RG_FOOT;
    }
#endif
    {                                    /* (4 Dec 2026, FLEXOR: "des touches noires pour les harmoniques ... le scream et
                                          * le screech ... le disto plus ... sculpter le kick en live en rajoutant des
                                          * layers, d'effets"): HRM SCR SCK D+ WRK MBD DEN PNC GRT CLK, switches of the kick
                                          * playing (each kick its own: kx2.px xoff, xoff2), nothing of its settings changed */
        static const uint8_t KO_B[10] = {KO_HRM, KO_SCR, KO_SCK, KO_DPL, KO_WRK, KO_MBD, KO2_DEN, KO2_PNC, KO2_GRT, KO2_CLK};
        uint32_t f;
        for (f = BKF_HRM; f <= BKF_CLK; f++)
            if (f != BKF_MBD && kdn & PAD_BIT(f)) {   /* (MBD: MB DRIVE out on 9 Dec 2026, nothing) */
                kick_px_t *x = kpx_at(set.kslot);
                uint8_t *b = f >= BKF_DEN ? &x->xoff2 : &x->xoff;
                *b ^= KO_B[f - BKF_HRM];
                changed_kick();
                app_say(PAD_TITLE[f], *b & KO_B[f - BKF_HRM] ? "OFF" : "ON");
                ui.redraw |= RG_FOOT | RG_BLOCKS;
            }
    }
    if (kdn & PAD_BIT(BKF_BRC)) {        /* (29 Nov 2026: BRC, HOME › BRKCORE's MOVE at this bar's end, or the next's) */
        if (set2.bc[2] == BC_EV_OFF)     /* (5 Dec 2026, FLEXOR: EVERY OFF, the key its settings alone, no move) */
            app_say("SHRED", "EVERY OFF");
        else if (set2.bc[1] && set2.bc[1] <= BRK_BC_MOVES) {
            brk_bcore_fire();
            app_say("MOVE", BC_MOVE_NAME[set2.bc[1]]);
        } else
            app_say("NO MOVE", "HOME > SHRED: K2");
        ui.redraw |= RG_FOOT;
    }
    if (kdn & (PAD_BIT(BKF_PLY) | PAD_BIT(BKF_SCH))) {   /* (1 Dec 2026, FLEXOR: "une touche noire pour désactiver POLY
                                          * comme le chaos"): PLY, a switch: HOME › POLY heard or not, its patterns kept;
                                          * SCH (the SHRED scheme's switch) the same since the schemes are POLY's presets */
        char t[12];
        set2.pl_off ^= 1u;
        poly_push();
        set_dirty = 1u;
        pl_name(set2.pl_cur, t);
        app_say(poly_off ? "BRK SEQ OFF" : pl_empty(poly_now, polyx_now) ? "BRK SEQ EMPTY" : "BRK SEQ", t);
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (kdn & PAD_BIT(BKF_BMX)) {        /* (5 Dec 2026, FLEXOR: "une touche noire pour régler le FX break mix"): BMX, BREAK
                                          * MIX OFF or back to its ACTIVE before (KICK PLAYS to start); held, its four */
        if (bmx_act())
            bmx_last = (uint8_t)bmx_act();
        bmx_b[3] = (uint8_t)(bmx_act() ? 0u : bmx_last ? bmx_last : 1u);
        set_dirty = 1u;
        changed_fx();
        app_say("BREAK MIX", BMX_ACT_NAME[bmx_act()]);
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (kdn & PAD_BIT(BKF_BTM)) {        /* (4 Dec 2026, FLEXOR: "rajoute une touche noire aussi au cas où"): BTM, BREAK
                                          * TIME NORMAL or back to the last other (HALF to start); held, K1 the three */
        static uint8_t bt_last = 1u;
        uint32_t m = bt_mode();
        if (m)
            bt_last = (uint8_t)m;
        set.bkeys.bk[BK_BHALF] = BT_B[m ? 0u : bt_last];
        changed();
        app_say("BREAK TIME", BT_NAME[bt_mode()]);
        ui.redraw |= RG_HEAD | RG_FOOT;
    }
    if (kdn & PAD_BIT(BKF_KDR)) {        /* LOAF BREAKER (0.9.96, FLEXOR: "une touche noire pour kill all drum, kill snare,
                                          * kill clap, kill hh pour pouvoir les activer ou désactiver"): KDR, a switch: the
                                          * snare, the hat and the clap off (any on: all off), the next press all back;
                                          * (1 Dec 2026, FLEXOR: "un latch contextuel") its K1 LATCH OFF: off while held */
        drum_mute = KDR_LAT_OFF(0) ? KDR_ALL : drum_mute == KDR_ALL ? 0u : KDR_ALL;
        app_say("DRUMS", KDR_LAT_OFF(0) ? "OFF WHILE HELD" : drum_mute ? "OFF" : "ON");
        set_dirty = 1u;                  /* (2 Dec 2026: the switches kept with SAVE, set2.sw) */
        ui.pad_focus = (int8_t)BKF_KDR;  /* (held: K1 LATCH) */
        ui.pad_since = now;
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (KDR_LAT_OFF(0) && kup & PAD_BIT(BKF_KDR) && !(keys & PAD_BIT(BKF_KDR))) {
        drum_mute = 0u;                  /* (LATCH OFF: let go, the drums back) */
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    {                                    /* (0.9.96: KSN KHH KCP, a drum each, a press off, the next back; their K1 LATCH
                                          * OFF: off while held) */
        static const char *const KN[3] = {"SNARE", "HAT", "CLAP"};
        uint32_t d;
        for (d = 0; d < 3u; d++) {
            if (kdn & PAD_BIT(BKF_KSN + d)) {
                if (KDR_LAT_OFF(d + 1u))
                    drum_mute |= KDR_BIT[d];
                else
                    drum_mute ^= KDR_BIT[d];
                app_say(KN[d], KDR_LAT_OFF(d + 1u) ? "OFF WHILE HELD" : drum_mute & KDR_BIT[d] ? "OFF" : "ON");
                set_dirty = 1u;
                ui.pad_focus = (int8_t)(BKF_KSN + d);
                ui.pad_since = now;
                ui.redraw |= RG_FOOT | RG_BLOCKS;
            }
            if (KDR_LAT_OFF(d + 1u) && kup & PAD_BIT(BKF_KSN + d) && !(keys & PAD_BIT(BKF_KSN + d))) {
                drum_mute &= ~KDR_BIT[d];
                ui.redraw |= RG_FOOT | RG_BLOCKS;
            }
        }
    }
    if (kdn & PAD_BIT(BKF_XSB)) {        /* LOAF BREAKER (0.9.86, FLEXOR: "une touche noire assignable pour le ON/OFF xsub
                                          * freq afin de jouer en live"): XSB, a switch: the kick's SUB SPLIT muted (its X FREQ
                                          * kept) or on again */
        kick_px_t *x = kpx_at(set.kslot);
        if (!x->xo)                      /* (9 Dec 2026, FLEXOR: "un xsub en off grâce à K1 ne peut être réactivé par la
                                          * touche noire à moins que je sois remonté à au moins 40hz": X FREQ OFF, the
                                          * key switches nothing) */
            app_say("SUB SPLIT", "X FREQ OFF: K1 UP");
        else {
            x->xoff ^= 1u;               /* (FLEXOR: "un on off qui ne remet pas le sub split à 100hz, juste activation
                                          * désactivation, comme un mute": X FREQ never touched) */
            changed_kick();
            set_dirty = 1u;
            app_say("SUB SPLIT", x->xoff & 1u ? "OFF" : "ON");
        }
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (kdn & PAD_BIT(BKF_SPL)) {        /* LOAF BREAKER (0.9.78, FLEXOR: "rajoute une touche noire split on / off"): SPL,
                                          * a switch: the break playing's SPLIT (HOME › SPLIT K1) on or off, its B and
                                          * bars kept; the break again at the next bar, as SPLIT's K1 */
        if (set.brk >= WK_NB)
            app_say("SPLIT", "NOT ON THIS BREAK");
        else {
            uint32_t v = sp_get(set.brk);
            if (!(v & SP_BMASK))          /* (B as HOME › SPLIT shows it: the break after A, until one is picked) */
                v |= split_b_of(set.brk) + 1u;
            v ^= SP_ON;
            sp_put(set.brk, v);
            break_ask(set.brk);
            set_dirty = 1u;
            app_say("SPLIT", v & SP_ON ? "ON" : "OFF");
            ui.redraw |= RG_FOOT | RG_BLOCKS;
        }
    }
    {                                    /* LOAF BREAKER (0.9.81, FLEXOR, from a player's request: "map them to the
                                          * Kick, Snare, Hi-Hat, and Clap ... to finger-drum and live-record"): KCK SNR
                                          * HAT CLP, each press its drum hit now, written into its lane with REC playing
                                          * (midi_drum, as MIDI notes 36 38 42 39); any page, SEL BLACK and REC too */
        uint32_t d;
        for (d = 0; d < NDRUMS; d++)
            if (kdn & PAD_BIT(BKF_KCK + d) && d < NDR_UI) {   /* (the CUSTOM: KCK alone, a public save's SNR HAT
                                          * CLP keys silent there, no name said; tested here, not as the loop's
                                          * bound: that one unrolled the loop, 462 B more) */
                midi_drum(d);
                app_say(DRUM_NAME[d], ui.rec && playing_now() ? "REC" : "");
                ui.aud_t = now;
                ui.aud_d = (uint8_t)d;
                ui.redraw |= RG_BLOCKS;
            }
    }
    if (kdn & PAD_BIT(BKF_KBR)) {        /* LOAF BREAKER (0.9.58, FLEXOR): KILL BREAK: the break out (FADE, CUT, or at the
                                          * bar's end into the reverb), back when let go; LATCH: a press out, the next back */
        kbrk_mode = (uint8_t)kb_mode();
        kbrk_t16 = KB_T16[kb_time()];
        kbrk_rev = (uint8_t)kb_rev();
        kbrk_echo = (uint8_t)(kb_mode() == KB_BAR ? kb_echo() : 0u);
        kbrk_hold = kb_latch() ? (uint8_t)!kbrk_hold : 1u;
        if (kb_latch())
            set_dirty = 1u;              /* (2 Dec 2026: kept with SAVE, set2.sw) */
        ui.pad_focus = (int8_t)BKF_KBR;
        ui.pad_since = plat_ms();
        app_say("KILL BREAK", kbrk_hold ? (kb_mode() == KB_BAR ? "AT THE BAR'S END" : kb_mode() == KB_ENDF ? "AT THE LOOP'S END" : "OUT") : "BACK");
        ui.redraw |= RG_FOOT;
    } else if (!(keys & PAD_BIT(BKF_KBR)) && kbrk_hold && !kb_latch()) {
        kbrk_hold = 0u;                  /* (let go, no LATCH: back) */
        app_say("KILL BREAK", "BACK");
        ui.redraw |= RG_FOOT;
    }
    if (kdn & PAD_BIT(BKF_DST)) {        /* LOAF BREAKER: DST, a switch: the kick's DISTO used or not, its amount never
                                          * touched (0.265, FLEXOR: no more 50 % from nothing) */
        set.selk_hi ^= 16u;
        app_say("DISTO", terror_off ? "OFF" : KICK_TERROR(&set.kick) ? "ON" : "ON (AT 0 %)");
        changed_kick();
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (kdn & PAD_BIT(BKF_DRV)) {        /* LOAF BREAKER (0.9.43, FLEXOR): DRV, a switch: the kick's DRIVE (INTENSITY)
                                          * used or not, its amount never touched (as DST) */
        set.selk_hi ^= 32u;
        app_say("DRIVE", drive_off ? "OFF" : set.kick.intensity > 0.005f ? "ON" : "ON (AT 0 %)");
        changed_kick();
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    {                                    /* LOAF BREAKER (0.9.48, FLEXOR): X2, the kicks doubled (a kick on every odd step
                                          * of a bar with kicks); 0.9.55, FLEXOR: X4 (every step) and TRI (8th-note
                                          * triplets, the pattern's kicks out meanwhile). Each its LATCH (K1 while held, on
                                          * at first: half_mt_off bit 3, 4, 5 clear) a press on, the next off; without it,
                                          * while held */
        static const uint8_t F[3] = {BKF_X2, BKF_X4, BKF_TRI}, LB[3] = {8u, 16u, 32u};
        static const char *const N[3] = {"KICKS X2", "KICKS X4", "KICK TRIPLETS"};
        uint32_t q;
        for (q = 0; q < 3u; q++) {
            uint8_t b = (uint8_t)(1u << q);
            if (kdn & PAD_BIT(F[q])) {       /* (0.9.67, FLEXOR: TRI as X2 and X4 in every way: on or off whatever KIL
                                          * does, quiet while KIL holds the kicks; 0.9.57-0.9.66 KIL turned it off and
                                          * refused it) */
                ui.x2_focus = (uint8_t)(q + 1u);
                kick_x2 = set.half_mt_off & LB[q] ? (uint8_t)(kick_x2 | b) : (uint8_t)(kick_x2 ^ b);
                if (kick_x2 & b && !(set.half_mt_off & LB[q]))
                    x2_solo(q);          /* (14 Dec 2026: one of the three latched at a time) */
                if (!(set.half_mt_off & LB[q]))
                    set_dirty = 1u;      /* (2 Dec 2026: latched, kept with SAVE, set2.sw) */
                app_say(N[q], kick_x2 & b ? (set.half_mt_off & LB[q] ? "ON (HELD)" : "ON (LATCHED)") : "OFF");
                ui.redraw |= RG_FOOT;
            } else if (!(keys & PAD_BIT(F[q]))) {
                if (ui.x2_focus == q + 1u) {
                    ui.x2_focus = 0u;
                    ui.redraw |= RG_FOOT;
                }
                if (kick_x2 & b && set.half_mt_off & LB[q]) {   /* (let go, no LATCH: off) */
                    kick_x2 = (uint8_t)(kick_x2 & ~b);
                    app_say(N[q], "OFF");
                    ui.redraw |= RG_FOOT;
                }
            }
        }
    }
    if (kdn & PAD_BIT(BKF_KIL)) {        /* LOAF BREAKER: KIL held: the sequencer's kicks quiet; let go: back. Its
                                          * LATCH (K1 while held): a press quiet, the next back */
        ui.kil_focus = 1u;
        kick_hold = set.half_mt_off & 4u ? (uint8_t)!kick_hold : 1u;
        if (set.half_mt_off & 4u)
            set_dirty = 1u;              /* (2 Dec 2026: latched, kept with SAVE, set2.sw) */
        if (!kick_hold)
            kil_back_flt();
        app_say(KIL_NAME[kil_what()], kick_hold ? (set.half_mt_off & 4u ? "QUIET (KIL LATCHED)" : "QUIET (KIL)") : "BACK");
        ui.redraw |= RG_FOOT;
    } else if (!(keys & PAD_BIT(BKF_KIL))) {
        if (ui.kil_focus) {
            ui.kil_focus = 0u;
            ui.redraw |= RG_FOOT;
        }
        if (kick_hold && !(set.half_mt_off & 4u)) {   /* (let go, no LATCH: back) */
            kick_hold = 0u;
            kil_back_flt();
            app_say(KIL_NAME[kil_what()], "BACK");
            ui.redraw |= RG_FOOT;
        }
    }
    held_press(kdn, now);                /* (the keys a press switches, held: their settings on the knobs, held.c) */
    if (ui.pad_focus >= 0 && !((keys & PAD_BIT(ui.pad_focus)))) {   /* let go: another pad still held, or none */
        ui.pad_focus = -1;
        for (i = 0; i < BKF_N; i++)      /* (3 Dec 2026: any key with knobs, not the first twelve alone) */
            if ((keys & PAD_BIT(i)) && (i <= BKF_ARP || pad_knob_name((int)i, 0) || pad_knob_name((int)i, 1)))
                ui.pad_focus = (int8_t)i;
    }
    for (i = 0; i < 13u; i++)            /* (0.9.49: let go: its own function again; 0.9.93 the REC layer's too; 11 / 12
                                          * SEL or REC + OCT- / OCT+) */
        if (!(keys >> (i < 11u ? BK[i] : OCT_KBIT + i - 11u) & 1u)) {
            bk_sel_dn &= (uint16_t)~(1u << i);
            bk_rec_dn &= (uint16_t)~(1u << i);
        }
    if (bdn & 1u << B_PLAY) {
        brk_status_t st;
        brk_status(&st);
        if (btn & 1u << B_HOME) {        /* HOME held + PLAY: from bar 1 */
            transport(st.playing, 1);
            app_say("RESET", "");
            ui.home_combo = 1u;          /* (HOME's release no page) */
        } else
            transport(!st.playing, 0);
        if (!st.playing)
            play_why();
        muted = 0u;
    }
    /* THE BUTTONS (SPEC 1.1). A page's button shows its line where it was left; again, the next tab: each as it goes down, but HOME and
     * LFO, which wait for their release where the hand may be holding them for something else. SEL with one: its second function */
    if (btn & 1u << B_SEL)               /* (SEL + REC, ARP, FX, HOME: a door's cleared, copied, on or off, its other view) */
        bdn &= ~pg_sel(bdn, (int)sel_now);
    row = pg_row();
    on = row < ROWS ? ROW[row].btn : NB;
    if (bdn & 1u << B_HOME) {            /* HOME: PERFORM; on PERFORM, KICKS, and back. SEL + HOME: the page's other view */
        if (on != B_HOME) {
            home_in = now;
            pg_go(pg_there(R_PF) ? R_PF : R_KK, PG_LEFT);
        } else if (btn & 1u << B_SEL && row <= R_PL && row != R_ST && !pg_on()) {   /* (PERFORM, KICKS, BRK SEQ of before) */
            if (row == R_PL) {
                kkv_put(!pl_v16(), kkv_view());
                app_say("BRK SEQ VIEW", pl_v16() ? "16 STEPS" : "32 STEPS");
            } else if (row == R_KK) {
                kkv_put(pl_v16(), (kkv_view() + 1u) % KKV_N);
                app_say("KICKS VIEW", KKV_NAME[kkv_view()]);
            } else {
                ui.blocks ^= 1u;
                set.bkeys.bk[BK_VIEW] = ui.blocks;
                app_say("PERFORM VIEW", ui.blocks ? "SLICES" : "WAVEFORM");
            }
            set_dirty = 1u;
            ui.panel_drawn = 0u;
            ui.redraw |= RG_FOOT | RG_BLOCKS;
        } else {
            ui.home_hold = 1u;
            ui.home_combo = 0u;
        }
    }
    if (ui.home_hold && !(btn & 1u << B_HOME)) {
        ui.home_hold = 0u;
        if (!ui.home_combo && now - home_in >= 300u) {   /* (two presses in a hurry: one) */
            home_in = now;
            pg_go((pg_row() == R_PF && pg_there(R_KK)) || !pg_there(R_PF) ? R_KK : R_PF, PG_LEFT);
        }
    }
    if (bdn & 1u << B_GLO && !rst_confirm()) {   /* (LOAF BREAKER, 0.239: RESET's five clicks done: GLO resets) */
        if (on == B_GLO)
            pg_tab(1);
        else
            pg_go(R_SY, PG_LEFT);
    }
    if (bdn & 1u << B_EDIT) {            /* EDIT: the KICK, where it was left; again, the drums, then the BREAK, round. From a drum's row on
                                          * SEQ, that drum. SEL + EDIT: the BREAK at once; again, back where it was */
        static uint8_t ed_r, ed_p;       /* (where SEL + EDIT came from: its line + 1, its part) */
        uint32_t g = row < ROWS ? ROW[row].grp : 0u, r = R_BP, p = PG_LEFT, k;
        if (btn & 1u << B_SEL && row == R_BP) {
            r = ed_r ? ed_r - 1u : pg_left(B_EDIT, 0u);
            p = ed_r ? ed_p : PG_LEFT;
            ed_r = 0u;
        } else if (btn & 1u << B_SEL) {
            ed_r = (uint8_t)(row < ROWS ? row + 1u : 0u);
            ed_p = (uint8_t)pg_part();
        } else if (on == B_EDIT) {
            ed_r = 0u;
            for (k = 0; k < 3u; k++)
                if (pg_there(r = pg_left(B_EDIT, g = (g + 1u) % 3u)))
                    break;
        } else
            r = row == R_SQ && ui.seq_lane >= SL_KICK && sl_drum(ui.seq_lane) && pg_there(R_SN) ? R_SN + sl_drum(ui.seq_lane) - 1u
                                                                                                : pg_left(B_EDIT, 0u);
        pg_go(r, p);
    }
    if (bdn & 1u << B_LFO) {             /* LFO: LEVELS .. MASTER, where they were left; again, as it comes up, the next tab, unless K1-K4
                                          * turned meanwhile (LFO held + K1-K4: the four levels, on any page: enc_one) */
        ui.lfo_hold = 1u;
        if (on != B_LFO) {
            ui.lfo_hold = 2u;
            pg_button(B_LFO);
        }
    }
    if (ui.lfo_hold && !(btn & 1u << B_LFO)) {
        if (ui.lfo_hold == 1u)
            pg_tab(1);
        ui.lfo_hold = 0u;
    }
    if (bdn & 1u << B_ENV) {
        if (btn & 1u << B_SEL)           /* LOAF BREAKER: SEL + ENV: a build, then the drop; the page stays */
            build_click();
        else
            pg_button(B_ENV);
    }
    if (bdn & 1u << B_SEQ) {
        if (btn & 1u << B_SEL && sel_now)
            pat_copy_paste();            /* LOAF BREAKER: SEL + SEQ: copy the pattern; on another: paste (29 Nov 2026, FLEXOR: "il faut que
                                          * SEL soit appuyé et non pas latché ... ça évitera les fausses copies") */
        else if (btn & 1u << B_SEL)
            app_say("COPY", HD_SEL);
        else {
            if (on != B_SEQ) {           /* (from another page, always on the first row) */
                ui.seq_lane = SL_FIRST;
                ui.seq_brk = 0u;
            }
            pg_button(B_SEQ);
        }
    }
    if (bdn & 1u << B_REC && !pg_on()) { /* (REC here only under SEL: the clear) SEL + REC on the pages of before: a slot's effect as it came
                                          * (again: back), the lane shown; elsewhere nothing (0.9.94, FLEXOR: "sur le séquenceur, pas sur le
                                          * reste") */
        if (row >= R_FX && row < R_SP)
            fx_reset();
        else if (row == R_KFX)
            kfx_reset();
        else if (row == R_SQ)
            seq_clear(1);
    }
    if (bdn & 1u << B_ARP) {
        if (!(btn & 1u << B_SEL))
            pg_button(B_ARP);
        else if (!pg_on() && sel_own(0u)) {   /* SEL + ARP: what the page shows copied; on another one, pasted. SEL under a finger, never
                                          * locked (29 Nov 2026, FLEXOR) */
            if (!sel_now)
                app_say("COPY", HD_SEL);
            else if (IS_PERC)
                perc_clip();
            else if (ui.page == PG_TRACK)
                drop_clip();
            else if (ui.page == PG_SEQ)
                kk_clip();
            else
                kick_clip();
        }
    }
    if (bdn & 1u << B_FX) {
        if (ui.pad_focus == BKF_ARP) {   /* LOAF BREAKER: FX with the ARP key held: its knobs, MAIN <-> MORE */
            ui.pad_more ^= 1u;
            app_say("ARP KEY", ui.pad_more ? "MORE" : "MAIN");
            ui.redraw |= RG_BLOCKS | RG_FOOT;
        } else if (sel_now && on == B_FX && row != R_SP) {   /* SEL + FX: this effect off or on */
            brk_fxslot_t *sl = fx_sl(fx_foc());
            if (sl->type == FXT_EMPTY)
                app_say("EMPTY", "PRESETS");
            else {
                sl->on ^= 1u;
                app_say(fxt_nm(sl->type), sl->on ? "ON" : "BYPASS");
                changed();
            }
            ui.redraw |= RG_FOOT | RG_BLOCKS;
        } else if (sel_now) {            /* off its page: the whole chain silent, again, back (fx_mute, never the fader: AUTO SAVE would keep it
                                          * at 0). SEL locked: a layer to play with one hand never mutes the set, FX opens its page */
            fx_mute ^= 1u;
            app_say("EFFECTS", fx_mute ? FX_MUTED : "BACK");
            changed();
        } else
            pg_button(B_FX);
    }
    if (bdn & 1u << B_SEL && key_tuned() >= 0) {   /* SEL while a key is held: its loop back to the defaults */
        brk_keyset_defaults(&set.keys[key_tuned()]);
        ui.key_turned = 1u;
        changed();
        app_say("KEY", "RESET");
    } else if (bdn & 1u << B_SEL) {      /* a press, if it comes up alone (below) */
        ui.tap_pend = 1u;
        ui.tap_t = now;
        ui.tap_combo = (uint8_t)((btn & ~(1u << B_SEL)) != 0u);   /* (another button already held: a combination) */
        help_was = ui.help;
        ui.help = 0u;
    }
    if (ui.tap_pend && (btn & 1u << B_SEL) && (bdn & ~(1u << B_SEL)))
        ui.tap_combo = 1u;               /* another button with SEL held */
    if ((bdn & ~(1u << B_SEL)) || kdn)
        ui.help = rm_card = sel_card = 0u;   /* the card open: any other button or key closes it, and does what it does. Pressed in
                                          * a click's 400 ms, it doesn't open over the hand that has gone on (a second click
                                          * still locks) */
    if (ui.tap_pend && !(btn & 1u << B_SEL)) {   /* SEL up alone: counted */
        ui.tap_pend = 0u;
        if (!ui.tap_combo) {
            ui.sel_clicks = (uint8_t)(now - ui.sel_click_t < 400u && ui.sel_clicks ? 2u : 1u);
            ui.sel_click_t = now;
            sel_card = 1u;
            if (ui.sel_clicks == 2u) {   /* LOAF BREAKER: SEL x2: locked down, lit, until pressed again */
                ui.sel_clicks = 0u;
                ui.sel_lock = 1u;
                rm_lock = 0u;            /* (0.9.94, FLEXOR: one locked at a time, SEL or REC: the other freed) */
                app_say("SEL", "LOCKED: PRESS TO FREE");
            }
        } else
            ui.sel_clicks = 0u;
    }
    if (ui.sel_clicks && now - ui.sel_click_t >= 400u) {   /* one click alone: its card, open or closed */
        if (sel_card)
            ui.help = help_was == 1u ? 0u : 1u;
        ui.sel_clicks = 0u;
    }
    if (bdn & 1u << B_SAVE) {
        if (btn & 1u << B_SEL && !sel_now)
            app_say("UNDO", HD_SEL);     /* (29 Nov 2026, FLEXOR: SEL + SAVE's undo with SEL held only; SEL locked, SAVE neither undoes nor
                                          * saves: SEL to free it, then SAVE) */
        else if (btn & 1u << B_SEL)      /* SEL + SAVE: undo (again: redo) */
            undo_swap();
        else {
            int ok = store_all();
            if (ok)
                ab_take();               /* (TOOLS' A/B: B is the kick as now saved) */
            app_say("SAVE", ok ? "DONE" : wiped ? "OFF: MEMORY WIPED" : "FAILED");   /* (0.263: wiped, nothing saved until a restart) */
            set_dirty = 0u;
            ui.redraw |= RG_BLOCKS;
        }
    }
    /* OCT- / OCT+: pitch in semitones, repeating faster while held; both: back to 0. LOAF BREAKER: REC stopped (step by
     * step), OCT+ a REST (the step kept, the next one), OCT- a step back */
    if (ui.rec && !playing_now()) {
        if (bdn & 1u << B_OCTUP)
            rec_move(1);
        if (bdn & 1u << B_OCTDN)
            rec_move(-1);
    } else if ((btn & (1u << B_OCTDN | 1u << B_OCTUP)) == (1u << B_OCTDN | 1u << B_OCTUP)) {
        if (bdn & (1u << B_OCTDN | 1u << B_OCTUP) && set.pitch) {
            set.pitch = 0;
            changed();
            app_say("PITCH", "0");
        }
    } else if (btn & (1u << B_OCTDN | 1u << B_OCTUP)) {
        int32_t dir = btn & 1u << B_OCTUP ? 1 : -1;
        if (bdn & (1u << B_OCTDN | 1u << B_OCTUP)) {
            ui.oct_t = now + 400u;
            ui.oct_rep = 0u;
        } else if (now >= ui.oct_t) {
            ui.oct_rep++;
            ui.oct_t = now + (ui.oct_rep < 4u ? 150u : 50u);
        } else
            dir = 0;
        if (dir) {
            set.pitch = (int8_t)clamp(set.pitch + dir, -24, 24);
            changed();
            say_int("PITCH", set.pitch, " ST");
        }
    }
    for (k = 0; k < NE; k++) {
        int32_t d = plat_enc(k);
        if (!d)
            continue;
#if LB_AG
        ag.t = now;
#endif
        if (LUALL_R && (LB_AG ||
                       !(k >= EN_K1 && k <= EN_K4 && !btn && !keys && !rec_mod() && ui.page == PG_KICK && lu_page()))) {
            lus = LUALL_R;                /* (18 Dec 2026: MATCH ALL: LEVEL's own K1-K4 alone wait for its end, lu_turn;
                                          * any other turn stops it first, as a press) */
            lu_all_stop();
        }
        {                                /* (0.9.83, FLEXOR: "tous les inputs des potards ne sont pas pris": the tabs,
                                          * parts and every list moved by the turn's sign alone, so the detents come in
                                          * while a page drew were one; now each detent its own step (the FM-1's counts
                                          * are raw detents, no speed in them: an amount turned the same in the end) */
            int32_t s = d > 0 ? 1 : -1, n = d > 0 ? d : -d;
            for (n = n > 16 ? 16 : n; n > 0; n--)
                enc_one(k, s, btn);
        }
#if LB_BIG
        if (k == EN_SELECT)
            lb_hw_sel = 0;               /* (the FM-1's SELECT: every detent the tempo, then the VST's own again) */
#endif
    }
    if (lus && !(ui.page == PG_KICK && lu_page()))
        lu_stop_say(lus - 1u);           /* (MATCH ALL stopped by a press or a turn that left LEVEL: said last, over the
                                          * page's name, as when the page is left otherwise: lu_run) */
    for (i = 0; sp && !slices_page() && i < 16u; i++)   /* (white keys held into a page where they play no slices: the engine's loops go) */
        if (keys >> WK[i] & 1u)
            brk_key((int)i, 0);
    ui.keys = raw;                       /* (0.9.50: as pressed: SEL WHITE's keys not pressed again next pass) */
    ui.btn = btn;
    apply_flush();                       /* (TEST: the pass's changes, applied once) */
}

/* (fewer, a prototype) PRESS TO GO, HOLD TO BORROW: a page button held while a knob is turned (not SELECT: the tabs) or a
 * key is played shows its page only for that: let go, the page of before is back as it was */
#define BW_BTNS (!LB_BORROW ? 1u << B_LFO : 1u << B_HOME | 1u << B_SEQ | 1u << B_EDIT | 1u << B_ENV | 1u << B_LFO | 1u << B_FX | 1u << B_ARP | 1u << B_GLO)
static uint8_t bw_pgb[sizeof ui.pgb];    /* (.. and the tab each button was left on) */
static pos_t bw_was;                     /* (the page of before; 1 + the button held; a knob or a key since: bw_b, bw_used) */
static void bw_before(void)
{
    uint32_t btn = plat_buttons(), dn = btn & ~ui.btn & BW_BTNS;
    if (!dn || bw_b || btn & (1u << B_SEL | 1u << B_REC) || ui.sel_lock)
        return;
    while (!(dn >> bw_b & 1u))
        bw_b++;
    bw_b++;
    bw_used = 0u;
    pos_get(&bw_was);
    memcpy(bw_pgb, ui.pgb, sizeof bw_pgb);
}
static void bw_after(void)
{
    int moved;
    if (!bw_b)
        return;
    if (LB_BORROW)
        bw_used |= (uint8_t)(ui.keys != 0u);
    if (plat_buttons() >> (bw_b - 1u) & 1u)
        return;
    bw_b = 0u;
    moved = bw_used && memcmp(bw_was.b, ui.pos, POS_N);
    if (moved) {
        pos_put(&bw_was);
        pg_seen();
        memcpy(ui.pgb, bw_pgb, sizeof bw_pgb);
        ui.redraw |= RG_HEAD | RG_FOOT | RG_BLOCKS | RG_WAVE;
    }
}
void app_input_only(void) { bw_before(); input(); bw_after(); }

static uint32_t wk_bits(uint32_t m)      /* (sixteen bits, a white key each: theirs among the keys') */
{
    uint32_t i, k = 0u;
    for (i = 0; i < 16u; i++)
        k |= (m >> i & 1u) << WK[i];
    return k;
}
static void leds(void)
{
    static uint8_t after_intro;
    brk_status_t st;
    uint32_t b = 0u, k = 0u, i;
    if (ctl_on) {                        /* (0.9.79: CONTROLLER: the VST's lights) */
        ctl_leds();
        return;
    }
    if (intro_leds(plat_ms())) {         /* the start screen's own (screen.c) */
        after_intro = 1u;
        return;
    }
    if (after_intro) {                   /* (its mid-lit tail let go) */
        after_intro = 0u;
        plat_lights_mid(0u, 0u);
    }
    brk_status(&st);
    if (ui.sel_lock && (plat_ms() / 250u) & 1u)   /* (LOAF BREAKER: SEL locked (SEL x2): blinking, 0.9.46, FLEXOR) */
        b |= 1u << B_SEL;
    if (st.playing && plat_ms() - ui.kick_t >= 70u)   /* (LOAF BREAKER TEST: PLAY blinks off on each kick) */
        b |= 1u << B_PLAY;
    i = pg_row();
    if (i < ROWS)
        b |= 1u << ROW[i].btn;           /* (the page's button) */
    if (rm_lock ? (plat_ms() / 250u) & 1u : rm_hold || ui.rec)   /* (REC: lit while it records or is held, blinking while its layer is locked) */
        b |= 1u << B_REC;
    if (fx_mute)                         /* (SEL + FX: the effects silent) */
        b = (plat_ms() / 250u) & 1u ? b | 1u << B_FX : b & ~(1u << B_FX);
    if (ui.help == 2u && LAY_REC_TAP)    /* (REC's card: TO RECORD: SEQ, THEN REC) */
        b = (plat_ms() / 250u) & 1u ? b | 1u << B_SEQ : b & ~(1u << B_SEQ);
    if (set_dirty)
        b |= 1u << B_SAVE;
    uint32_t wk = 0u, bkm = 0u, mb = 0u, mk = 0u, sel = ui.sel_raw || ui.sel_lock, glow = led_cfg(0u);
    wk = wk_bits(0xFFFFu);
    for (i = 0; i < 11u; i++)
        bkm |= 1u << BK[i];
    kk_ref = 0u, kk_act = -1, kk_off = 0u;
    if (pg_on() && pg_on()->lit) {       /* (a door's: lit, half lit, or both: dark, the GLOW too) */
        uint32_t m = pg_on()->lit(&st);
        kk_off = wk_bits(m & m >> 16);
        k |= wk_bits(m) & ~kk_off;
        mk |= wk_bits(m >> 16) & ~kk_off;
    } else if (!pg_on() && kick_keys_page()) {              /* (18 Dec 2026, FLEXOR: HOME › KICKS with KICK KEYS on: REPLACE keys 1 3 5 .. 15
                                          * lit as marks to find a key by, 2 4 .. 16 off, glow and all (FLEXOR: "moins
                                          * allumer les touches ... plus allumer les autres ... un effet 1-2, 1-2"); the
                                          * key playing (held or latched) lit in KEYS ONLY and ADD, blinking in REPLACE
                                          * (lit, it would be one more mark) */
        int32_t a = kr_key >= 0 ? kr_key : kr_lat;
        if (kk_mode == 4u) {             /* (CHAIN: its keys lit, the one playing blinking) */
            for (i = 0; i < kk_cn; i++)
                k |= 1u << WK[kk_chn[i]];
            a = kick_rcn ? kk_chn[kick_rci % kick_rcn] : -1;
        }
        if (kk_mode == 1u)
            for (i = 0; i < 16u; i += 2u)
                kk_ref |= 1u << i;
        if (kk_ref) {
            k |= wk_bits(kk_ref);
            kk_off = wk_bits(~kk_ref);
        }
        if (a >= 0 && a < 16) {
            uint32_t bit = 1u << WK[a];
            kk_act = (int8_t)a;
            k &= ~bit, kk_off &= ~bit;
            if ((kk_mode != 1u && kk_mode != 4u) || (plat_ms() / 125u & 1u))
                k |= bit;
            else
                kk_off |= bit;
        }
    } else if (!slices_page()) {         /* a lane's page: its steps lit, the step playing at the middle level (0.9.57;
                                          * it was turned over) */
        k |= wk_bits(keys_lit(&st));
        if (lit_head >= 0) {
            k &= ~(1u << WK[lit_head]);
            mk |= 1u << WK[lit_head];
        }
    } else if (st.slice >= 0 && st.slice < 16)
        k |= 1u << WK[st.slice];
    for (i = 0; i < 11u; i++) {          /* (LOAF BREAKER: each key lit as its function is on; 0.9.45 an ARP key as its
                                          * own effect; 0.9.49 SEL held or locked: its SEL KEYS function's) */
        uint32_t f = bk_fn_shown(i);
        if (f == BKF_ARP ? arpk_on(i) : f == BKF_NTE ? ntk_on(i) : bkf_lit(f, &st))
            k |= 1u << BK[i];
        if ((sel && selb_fn(i)) || (rec_mod() && recb_fn(i)))   /* (0.9.57: SEL held or locked: the keys with a SEL
                                          * function, mid; 0.9.93 REC's alike) */
            mk |= 1u << BK[i];
    }
    if (step_entry())                    /* (SEQ's STEP, stopped: key 11 the REST, lit) */
        k |= 1u << BK[10];
    if (sel)                             /* (0.9.57: the buttons with a SEL combination, mid; those that copy, clear or take back while SEL is under
                                          * a finger) */
        mb |= 1u << B_EDIT | 1u << B_ENV | (!ui.sel_raw ? 0u : 1u << B_SEQ | 1u << B_FX | 1u << B_SAVE | (uint32_t)(sel_own(0u) != 0) << B_ARP |
                                            (uint32_t)(sel_own(1u) != 0) << B_REC);
    if (st.playing && led_cfg(1u) != LP_OFF && build_p < 0.0f && !ui.drop_t) {   /* (0.9.57, FLEXOR: the PULSE, on the
                                          * tempo: the lights it takes raised, the lit ones staying lit) */
        static const uint8_t PER[LP_N] = {0u, 0u, 2u, 4u, 8u, 16u};   /* (its period in 16ths) */
        static uint32_t kick_seen, kick_n;
        uint32_t rate = led_cfg(1u), on = led_cfg(2u), sty = led_cfg(3u), idx, lvl = 0u, tb = 0u, tk = 0u;
        float ph;
        if (ui.kick_t != kick_seen) {    /* (a kick: KICK's pulse, its count CHASE's) */
            kick_seen = ui.kick_t;
            kick_n++;
        }
        if (rate == LP_KICK) {
            uint32_t dt = plat_ms() - ui.kick_t;
            ph = dt >= 400u ? 0.99f : (float)dt * (1.0f / 400.0f);
            idx = kick_n;
        } else {
            float p = (float)(st.bar64 < 0 ? 0 : st.bar64) + st.phase16, per = (float)PER[rate];
            idx = (uint32_t)(p / per);
            ph = (p - (float)idx * per) / per;
        }
        if (on == LO_BUTTONS || on == LO_ALL)
            tb = ((1u << NB) - 1u) & ~(1u << B_PLAY);
        if (on == LO_WHITE || on == LO_KEYS || on == LO_ALL)
            tk |= wk;
        if (on == LO_BLACK || on == LO_KEYS || on == LO_ALL)
            tk |= bkm;
        if (sty == LS_CHASE) {           /* (one light running along them, a step a pulse, the one before mid) */
            uint8_t ord[NB + 27u];
            uint32_t n = 0u, a, z;
            if (tb)
                for (i = 0; i < NB; i++)
                    if (PATH[i] != B_PLAY)
                        ord[n++] = (uint8_t)PATH[i];
            if (tk & wk)
                for (i = 0; i < 16u; i++)
                    ord[n++] = (uint8_t)(NB + WK[i]);
            if (tk & bkm)
                for (i = 0; i < 11u; i++)
                    ord[n++] = (uint8_t)(NB + BK[i]);
            if (n) {
                a = ord[idx % n];
                z = ord[(idx + n - 1u) % n];
                if (a < NB)
                    b |= 1u << a;
                else
                    k |= 1u << (a - NB);
                if (z < NB)
                    mb |= 1u << z;
                else
                    mk |= 1u << (z - NB);
            }
        } else {
            if (sty == LS_FLASH)         /* (lit a moment) */
                lvl = ph < 0.18f ? 2u : 0u;
            else if (sty == LS_FADE)     /* (lit, then mid, then at rest) */
                lvl = ph < 0.2f ? 2u : ph < 0.55f ? 1u : 0u;
            else if (sty == LS_BREATHE) { /* (up and down: rest, mid, lit, mid) */
                float t = ph < 0.5f ? ph * 2.0f : (1.0f - ph) * 2.0f;
                lvl = t > 0.7f ? 2u : t > 0.3f ? 1u : 0u;
            } else                       /* BLINK: lit half the time */
                lvl = ph < 0.5f ? 2u : 0u;
            if (lvl == 2u) {
                b |= tb;
                k |= tk;
            } else if (lvl == 1u) {
                mb |= tb;
                mk |= tk;
            }
        }
    }
    if (build_p >= 0.0f) {               /* LOAF BREAKER: the build: the white keys fill up left to right (TEST: the next
                                          * one blinking, faster as it builds) */
        uint32_t n = 1u + (uint32_t)(build_p * 15.0f), per = 220u - (uint32_t)(build_p * 180.0f);
        for (i = 0; i < 16u; i++)
            k = i < n ? k | 1u << WK[i] : k & ~(1u << WK[i]);
        if (n < 16u && (plat_ms() / per) & 1u)
            k |= 1u << WK[n];
        mk &= ~wk;
    } else if (ui.drop_t) {
        if ((plat_ms() / 60u) & 1u) {    /* the drop: every light strobing */
            b = 0x3FFFu;
            k = 0x7FFFFFFu;
        } else
            b = k = 0u;
        mb = mk = 0u;
    }
    hint_leds(&b, &k, wk, bkm);          /* (the first steps: what the hint names, blinking) */
    {                                    /* (0.9.57, FLEXOR: four levels: lit, mid, the GLOW (SYSTEM › LIGHTS K1, any
                                          * strength: plat_dim_ns), off; every button and key glows at rest. PLAY: its
                                          * green LED, as plat_leds lit it) */
        static const uint16_t GLOW_NS[LED_GLOWS] = {0u, 500u, 900u, 1300u, 1800u, 2400u, 3200u, 4000u};
        static uint32_t ns_was = 0xFFFFu;
        uint32_t play = 1u << B_PLAY, all = (1u << NB) - 1u, db, dk, bb;
        if (GLOW_NS[glow % LED_GLOWS] != ns_was) {
            ns_was = GLOW_NS[glow % LED_GLOWS];
            plat_dim_ns(ns_was);
        }
        db = glow ? all & ~b : 0u;
        dk = glow ? (wk | bkm) & ~k & ~kk_off : 0u;
        mb &= all & ~b & ~play;
        mk &= ~k;
        bb = (b & ~play) | (b & play ? LED_PLAY_GREEN : 0u);
        plat_lights(bb, k, (db & ~play) | (db & play ? LED_PLAY_GREEN : 0u), dk, glow ? 2 : 0);
        plat_lights_mid(mb, mk);
#ifdef PLAT_HOST
        for (uint32_t hb = 0; hb < NB; hb++)
            lt_chg[hb] += (lt_was ^ b) >> hb & 1u;
        lt_was = b;
#endif
        lt_lb = b & all, lt_lk = k, lt_mb = mb, lt_mk = mk, lt_db = db & ~mb, lt_dk = dk & ~mk;
    }
}

/* ------------------------------------------------------------ slicer view --- */
static void knob_value(int i, char *t)  /* the page's knob i (0..3), as shown under its name */
{
    const page_t *x = pg_on();
    t[0] = 0;
    if (nk_cut(i))
        return;
    if (x) {
        if (x->name(pg_part(), (uint32_t)i))
            x->value(pg_part(), (uint32_t)i, t);
        return;
    }
    if (ui.page == PG_OVL) {             /* (LOAF BREAKER, 0.244: the OVERLAY page) */
        ovl_value(i, t);
        return;
    }
    if (ui.page == PG_TRACK || RST_ON) {
        track_value(i, t);
        return;
    }
    if (ui.page == PG_GLOBAL) {
        global_value(i, t);
        return;
    }
    if (ui.page == PG_KICK) {
        kick_value(i, t);
        return;
    }
    if (ui.page == PG_SEQ) {
        seq_value(i, t);
        return;
    }
    if (IS_PERC) {
        perc_value(i, t);
        return;
    }
    if (ui.page == PG_MIX) {
        mix_value(ui.mpage, i, t);
        return;
    }
    if (ui.page == PG_HOME)
        home_value(i, t);
    else if (ui.page == PG_KEQ)
        keq_value(i, t);
    else if (ui.page == PG_HSET)
        hset_value(i, t);
    else if (ui.page == PG_SPLIT)
        split_value(i, t);
    else if (ui.page == PG_CHAOS)
        chaos_value(i, t);
    else if (!LAY_NO_GEN && ui.page == PG_GEN) {
        float v = i == 0 ? set.gen.complexity : i == 1 ? set.gen.anchor : i == 2 ? set.gen.roll : set.gen.fill;
        int_text((int32_t)(v * 100.0f), t);
        text_cat(t, "%");
    } else
        fx_value(ui.fx_focus, i, t);
}

/* the tab bar under the header: the button's name, then the page's parts as tabs (the one you are on lit: the
 * button again, or ALGORITHM, goes to the next); EDIT and FX also name the part edited, "< SUB FX >" */
static int8_t build_stut = -1;          /* (a build's break roll: the roll pad it holds, -1 none) */
static const char *const OPAGE_NAME[9] = {"ARP", "BLK", "SEL BLK", "ASSIGN", "K4", "MOTION", "M SET", "REC", "REC K"};   /* (0.9.93: REC BLK, REC ASN: their headers REC BLACK, REC KNOB ASSIGN) */   /* (0.9.86, FLEXOR:
                                          * "raccourcir le nom de certains trucs dans arp pour avoir + d'onglets": BLK, SEL
                                          * BLK, K4 (the header says HOME K4), M SET (MOTION SETTINGS)) */   /* (0.9.85: MOTION, a TEST) */   /* (0.9.53, FLEXOR: BLACK, there is room) */   /* (SETTINGS 0.9.50-0.9.51) */   /* (LOAF BREAKER: ARP's tabs) */
#if LB_BIG
/* (LOAF BREAKER's VST, 24 Nov 2026, FLEXOR: "des contrôles contextuels qui affichent ce qu'ils modifient": the tabs and
 * the part as the screen draws them, noted for the VST's own interface: lbcore.c) */
static void lb_cap_tab(const char *s, int on);
static void lb_cap_part(const char *label, const char *part);
static void lb_cap_card(uint32_t i, const char *name, const char *v, float norm, int bip, int ctx);   /* (4 Dec 2026: the foot's
                                          * cards as drawn, their context: the VST's K1-K4 bar, "la même logique") */
#endif
/* (4 Dec 2026, FLEXOR: the site's Studio "calqué sur la VST": its MODEL, edx_model below, notes the tabs, the part and the
 * foot's cards as they are drawn, as the VST's core does: ex_cap the reply being filled, 0 otherwise) */
static uint8_t *ex_cap;
static uint32_t ed_str(uint8_t *o, const char *t, uint32_t n);
#define EXM_LABEL 11u                    /* (the reply's places: edx_model) */
#define EXM_PART 19u
#define EXM_NT 35u
#define EXM_TABS 37u
#define EXM_TABW 10u
#define EXM_NTMAX 16u
#define EXM_CARDS 197u
#define EXM_CARD 31u
static void cap_tab(const char *s, int on)
{
    uint8_t *o = ex_cap;
#if LB_BIG
    lb_cap_tab(s, on);
#endif
    if (!o || o[EXM_NT] >= EXM_NTMAX)
        return;
    ed_str(o + EXM_TABS + EXM_TABW * o[EXM_NT], s, EXM_TABW);
    if (on)
        o[EXM_NT + 1u] = o[EXM_NT];
    o[EXM_NT]++;
}
static void cap_part(const char *label, const char *part)
{
#if LB_BIG
    lb_cap_part(label, part);
#endif
    if (ex_cap) {
        ed_str(ex_cap + EXM_LABEL, label, 8u);
        ed_str(ex_cap + EXM_PART, part, 16u);
    }
}
static void cap_card(uint32_t i, const char *name, const char *v, float norm, int bip, int ctx)
{
    uint8_t *o;
#if LB_BIG
    lb_cap_card(i, name, v, norm, bip, ctx);
#endif
    if (!ex_cap || i > 3u)
        return;
    o = ex_cap + EXM_CARDS + EXM_CARD * i;
    ed_str(o, name, 12u);
    ed_str(o + 12, v, 16u);
    o[28] = norm < 0.0f ? 255u : (uint8_t)(brk_clampf(norm, 0.0f, 1.0f) * 200.0f + 0.5f);
    o[29] = (uint8_t)(bip != 0);
    o[30] = (uint8_t)ctx;
}
static const char *dom_name(void)        /* (the button the page is under, as printed) */
{
    uint32_t r = pg_row();
    return r < ROWS ? pg_btn(r) : "";
}
static const char *const SEQL[NSEQL] = {"1-16", "17-32", "K1", "K2", "K3", "K4", "S1", "S2", "S3", "S4", "H1", "H2", "H3", "H4", "C1", "C2", "C3", "C4",
};
static void draw_tabs(void)              /* THE TABS, right under the header, every page: its button's (EDIT: of the KICK, the drums, the BREAK apart),
                                          * those in use, in whole words, the screen's width shared out: SELECT walks them, round. No label: the
                                          * header has said the button. Its parts are the lower row's (page.c pg_chips) */
{
    const char *nm[8];
    uint32_t r = pg_row(), n = 0u, i;
    int32_t on = 0, tw = 0, gap, room, x = 2;
    cv_begin(240, 14, C_BLACK);
    for (i = 0; r < ROWS && i < ROWS && n < 8u; i++)
        if (ROW[i].btn == ROW[r].btn && ROW[i].grp == ROW[r].grp && (i == r || pg_there(i))) {
            on = i == r ? (int32_t)n : on;
            nm[n++] = pg_word(i);
            tw += text_w(&FONT_T, nm[n - 1u]);
        }
    gap = 238 - tw - 6 * (int32_t)n < 0 ? 1 : 2;   /* (tight: a pixel between them) */
    room = 236 - gap * ((int32_t)n - 1) - tw;
    for (i = 0; i < n; i++) {            /* (15 Dec 2026: never past the screen: past it, each its share of the row, its letters tightened) */
        int32_t w = text_w(&FONT_T, nm[i]) + room * (int32_t)(i + 1u) / (int32_t)n - room * (int32_t)i / (int32_t)n;
        cap_tab(nm[i], (int32_t)i == on);
        cv_rect(x, 0, w, 13, (int32_t)i == on ? C_HI : C_BLOCK);
        text_in(x, 0, w, 13, nm[i], (int32_t)i == on ? C_BLACK : C_GRAY, 0, 0);
        x += w + gap;
    }
    cap_part(dom_name(), r < ROWS && pg_parts(r) > 1u ? pg_chip(r, pg_part()) : "");
    cv_blit(0, 30);
}

/* SEL's card, REC's: a tap of the button. In the picture's place, nine lines of 11 rows: what the three wheels do with it on every page, its
 * thirteen keys (the eleven on the strip under it, with its four knobs: draw_foot), then this page's own */
static void draw_help(void)
{
    uint32_t rec = ui.help == 2u, r = pg_row(), top = pg_top(), i, j, b, f;
    uint16_t c = rec ? C_HI : C_AMB;     /* (as its cards) */
    int32_t x;
    for (b = 0; b < 2u; b++) {
        cv_begin(240, 52, C_BLACK);
        cv_oy = -(int32_t)b * 52;
        cv_text(10, 0, &FONT_XS, CARD_TOP[rec], c);
        for (i = 0; i < 3u; i++)
            for (j = 0; j < 3u; j++)     /* (the column in hand lit; on the KICK's page PRESETS alone is the kick) */
                cv_text(10 + 74 * (int32_t)j, 13 + 13 * (int32_t)i, &FONT_XS, CARD_ROW[i][i == 2u && j == 1u && r < ROWS && ROW[r].door == D_KP ? 2u : j],
                        !j ? C_GRAY : j == rec + 1u ? C_WHITE : C_DIM);
        x = bk_preset() == BKP_FLEXOR ? cv_text(10, 57, &FONT_XS, CARD_KEYS[rec], C_GRAY) + 9 : 10;
        for (i = 0; i < 2u; i++)
            if ((f = rec ? recb_fn(11u + i) : selb_fn(11u + i)) != 0u)
                x = cv_text(cv_text(x, 57, &FONT_XS, CARD_OCT[i], C_GRAY) + 3, 57, &FONT_XS, BKF_NAME[f - 1u], C_WHITE) + 9;
        for (i = 0, j = 75u; i < 2u; i++) {
            const char *o = rec ? i ? LAY_REC_TAP ? CARD_REC : 0 : CARD_RULE : sel_own(i);
            if (!o)
                continue;
            x = rec ? 10 : cv_text(10, (int32_t)j, &FONT_XS, CARD_OWN[i], C_GRAY) + 3;
            cv_text(x, (int32_t)j, &FONT_XS, o, C_WHITE);
            j += 13u;
        }
        cv_oy = 0;
        cv_blit(0, top + (93u - top) / 2u + b * 52u);
    }
}

/* (the knobs' arc, LOAF BREAKER TEST .. 0.9.81: the foot's cards' faders since, foot_card) */
static float foot_norm(int i)            /* the page's knob i, 0..1, or -1 (no gauge) */
{
    const page_t *x = pg_on();
    foot_bip = 0u;
    if (x)
        return x->norm && x->name(pg_part(), (uint32_t)i) ? x->norm(pg_part(), (uint32_t)i) : -1.0f;
    if (ui.page == PG_HOME) {            /* (0.9.82, FLEXOR: the foot's cards a fader where it means something) */
        if (i <= 1 && ui.hkick)
            return -1.0f;                /* (KICKS's K1 LATCH, K2: choices) */
        if (i == 0)
            return set.gate && set.gate < 100u ? (float)set.gate * 0.01f : 1.0f;   /* (OFF: all of each slice, at the
                                          * top: 95 % next to it, FLEXOR) */
        if (LB_NOKICK && i == 3 && !sk_brk(home_k4()))   /* (LOAF BREAKER BREAK: blank) */
            return -1.0f;
        if (i == 3) {                    /* (0.9.86: ARP › HOME K4's function) */
            foot_bip = home_k4() == 18u || home_k4() == SK_BFLT;
            return sk_norm(home_k4(), 0);
        }
        foot_bip = 1u;                   /* (the break's and the drums' filters: LP left, HP right) */
        return 0.5f + 0.5f * brk_clampf(i == 1 ? set.fx.dj : (float)set.kick_dj * 0.01f, -1.0f, 1.0f);
    }
    if (!LAY_NO_GEN && ui.page == PG_GEN)
        return i == 0 ? set.gen.complexity : i == 1 ? set.gen.anchor : i == 2 ? set.gen.roll : set.gen.fill;
    if (ui.page == PG_CHAOS && ui.chpg == 3u && NOVICE && (i == 1 || i == 2)) {   /* (BEGINNER's BRK SEQ: HOME's
                                          * two filters) */
        foot_bip = 1u;
        return sk_norm(i == 1 ? SK_BFLT : 18u, 0);
    }
    if (ui.page == PG_CHAOS && ui.chpg)  /* (0.9.95: CHAOS+'s four lists, no fader) */
        return -1.0f;
    if (ui.page == PG_CHAOS)
        return i < 2 ? (float)kx2.chaos[i * 2] * 0.01f : -1.0f;
    if (ui.page == PG_OVL && !ui.opage && i == 0)
        return (float)set.ovl_amt[ovl_last & 15u] * 0.01f;
    if (ui.page == PG_MIX && ui.mpage == 1u && i == 0)
        return set.fx.wet;
    if (ui.page == PG_MIX && ui.mpage == 6u)   /* (5 Dec 2026: CROSS) */
        return xb_norm(i);
    if (ui.page == PG_MIX && ui.mpage == 5u) {   /* (5 Dec 2026: BRK MIX's three levels from 0 dB, its ACTIVE) */
        foot_bip = i < 3;
        return bmx_norm(i);
    }
    if (ui.page == PG_MIX && ui.mpage == 4u && i == 2)   /* (0.9.97: FILTERS' RESO) */
        return (float)set2.freso * 0.01f;
    if (ui.page == PG_FX && !mb_detail(fx_foc()) && !x_detail(fx_foc())) {
        const brk_fxslot_t *sl = fx_sl(fx_foc());
#if MFX_LAY
        if (ui.sp_tab && !IS_KFX())
            return i == 1 ? -1.0f : sp_v[i & 3];
        if (sl->type == FXT_DRIVE && (i == 1 || i == 2))
            return i == 1 ? -1.0f : sl->p[1];
#endif
        return sl->type ? (i == 3 ? sl->mix : sl->p[i & 3]) : -1.0f;
    }
    if (ui.page == PG_KICK && !KCLS_R)
        return -1.0f;                    /* (the big view: its cards have their bars) */
    if (ui.page == PG_KICK)
        return kick_knob_f(i);
#if MFX_LAY
    if (ui.page == PG_MIX && ((!ui.mpage && i == 3) || (ui.mpage >= 2u && ui.mpage <= 3u && i == 0)))
        return !ui.mpage ? set.fx.wet : (float)(ui.mpage == 3u ? set.duck : set.comp) * 0.01f;
#endif
    if (ui.page == PG_MIX && !ui.mpage)
        return i == 0 ? (float)set.brk_level * 0.01f : i == 1 ? set.kick.volume : i == 2 ? set.perc.volume
               : -1.0f;
    return -1.0f;
}
/* the page's knob i (0..3) name, as the foot shows it (LOAF BREAKER 0.9.43: the editor's too) */
static const char *knob_name(int i)
{
    static const char *const KN[NPAGES][4] = {{"GATE", "BRK FLT", "DRUM FLT", "SUB DECAY"},
                                              {"CMPLX", "ANCHOR", "ROLL", "FILL"},
                                              {"P1", "P2", "P3", "MIX"},
                                              {"CLOCK IN", "CLOCK OUT", "", LB_CUT_METRO ? "" : "BPM FINE"},   /* (0.9.81: BPM FINE TUNE, the foot too narrow for it) */
                                              {"", "", "", ""},
#if LB_BIG
                                              {"BREAK", "KICK", "PERC", ""},
#else
                                              {"BREAK", "KICK", "PERC", "SPEAKER"},   /* (0.9.98) */
#endif
                                              {"SLICE", "PITCH", "HITS", "REVERSE"},
                                              {"", "", "", ""},
                                              {"KICK", "PUT", "LOOPS", "BREAK"},
                                              {"AMOUNT", "THRU", "", "LATCH"},   /* (0.9.50: K2 the effect's THRU, K3 RATE or SWEEP: below) */
                                              {"LOW", "MID", "HIGH", "MID FREQ"},
                                              {"VIEW", "WAVE TYPE", "WAVE ZOOM", "BREAK TIME"},
                                              {"", "", "", ""},   /* (HOME's SPLIT: SPLIT_NAME, 8 Dec 2026) */
                                              {"CHAOS", "MATH", "ROLLS", "SEED"}};   /* (0.9.75: HOME's CHAOS) */
    static const char *const KN_PITCH[4] = {"PITCH", "GRAIN", "SNAP", "LEVEL"};   /* (SOUNDS' BREAK) */
    static const char *const KN_GROOVE[4][4] = {{"FX", "DRUMS", "DUCKS", "ROLL"}, {"COMP", "RATIO", "DUCK", "MAX OUT"},
                                                {"C ATTACK", "C RELEASE", "D RELEASE", "D SPARE"},
                                                {"BREAK FLT", "DRUM FLT", "RESO", "KICK SW"}};   /* (0.9.97: FILTERS) */
    static const char *const KN_MORE[3][4] = {{"SKIN", "KICK EQ", "HINTS", "AUTO SAVE"},   /* SETUP (K2 WAVE ZOOM: HOME's
                                      * SETTINGS, 0.9.2) */
                                              {LB_CUT_SFX ? "" : "EFFECT", LB_CUT_SFX ? "" : "ON / OFF", "ROLL VIEW", ""},   /* (LOAF BREAKER: EFFECTS; K3 DRUM FILTER, K4 KICK
                                          * SWITCH until 0.9.96: MIX › FILTERS since, FLEXOR; */
                                              {"AMOUNT", "KICK", "DROP", "LENGTH"}};   /* FX SET) */
    static const char *const KN_TRK[8][4] = {{"TRACK", "FROM", "END", ""}, {"", "", "", ""},
                                             {"", "", "", ""}, {"", "RESET", "", "WHAT"},
                                             {"", "", "", ""},
                                             {"", "", "", ""},
                                             {"CHAIN", "STEP", "PATTERN", MS_THEN ? "THEN" : ""},   /* (8 Dec 2026: CHAIN) */
                                             {"CHAIN", "STEP", "BRK PAT", ""}};   /* (BRK CHAIN) */   /* (0.9.50: SONG › BREAK) */
    static const char *const KN_FILL[4] = {"SWING", "FOLLOW", "", ""};   /* (3 Dec 2026: BREAK ROWS gone, FOLLOW on K2) */   /* (LOAF BREAKER: GROOVE; 0.244 FILL gone) */
    static const char *const KN_BK[3][4] = {{"PRESET", "KEY", "EFFECT", ""}, {"", "KEY", "SEL +", LAY_REC1 ? "" : "REC MODE"},
                                              {"", "KEY", "KIND", "VALUE"}};   /* (ARP's
                                      * BLACK KEYS, MORE) */
    static const char *const KN_LIGHTS[4] = {"GLOW", "PULSE", "PULSE ON", "STYLE"};   /* (0.9.57: SYSTEM › LIGHTS) */
    static const char *const AS_KNOB[2][4] = {{"SEL+K1", "SEL+K2", "SEL+K3", "SEL+K4"}, {"REC+K1", "REC+K2", "REC+K3", "REC+K4"}};
    static const char *const KN_RB[4] = {"", "KEY", "REC +", ""};   /* (0.9.93: REC BLK) */
    static const char *const HK_KNOB[4] = {"HOME K4", "", "", ""};
    const page_t *x = pg_on();
    if (x) {
        const char *n = x->name(pg_part(), (uint32_t)i);
        return n ? n : "";
    }
    const char *name = ui.page == PG_OVL && ui.opage == 6u ? MS_KNOB[i] : ui.page == PG_OVL && ui.opage == 5u ? MO_KNOB[i] : ui.page == PG_OVL && ui.opage == 4u ? HK_KNOB[i] : ui.page == PG_OVL && (ui.opage == 3u || ui.opage == 8u) ? AS_KNOB[ui.opage == 8u][i] : ui.page == PG_OVL && ui.opage == 7u ? KN_RB[i] : ui.page == PG_OVL && ui.opage ? KN_BK[(ui.opage - 1u) % 2u][i] :
                       ui.page == PG_GLOBAL && ui.gpage == GP_FILL ? KN_FILL[i] : ui.page == PG_GLOBAL &&
                       ui.gpage == GP_LIGHTS ? KN_LIGHTS[i] : RST_ON ? KN_TRK[3][i] : ui.page == PG_TRACK &&
                       ui.tpage ? ui.tpage == 2u ? DP_NAME[ui.dp_part % 3u][i] : KN_TRK[ui.tpage == 9u ? 7u : ui.tpage == 8u ? 6u : ui.tpage == 7u ? 5u : ui.tpage == 6u ? 4u : ui.tpage == 4u ? 2u : (ui.tpage - 1u) & 1u][i] : ui.page == PG_GLOBAL &&
                       ui.gpage >= 2u ? KN_MORE[(ui.gpage - 2u) % 3u][i] : ui.page == PG_GLOBAL && ui.gpage
                       ? KN_PITCH[i] : ui.page == PG_MIX && ui.mpage
                       ? (ui.mpage == 6u ? XB_KNOB[i & 3] : ui.mpage == 5u ? BMX_KNOB[i & 3] : KN_GROOVE[ui.mpage >= 4u ? 3u : ui.mpage == 3u ? 2u : ui.mpage == 2u][i])
                       : KN[ui.page][i];
#if MFX_LAY
    if (ui.page == PG_MIX && (!ui.mpage || ui.mpage == 2u || ui.mpage == 3u)) {
        static const char *const LN[3][4] = {{"BREAK", "KICK", "DRUMS", "FX"}, {"COMP", "MAX OUT", "FILTERS", "SPEAKER"}, {"DUCK", "RELEASE", "TAKES", ""}};
        name = LN[ui.mpage ? ui.mpage - 1u : 0u][i & 3];
    }
#endif
    if (ui.page == PG_OVL && !ui.opage && i == 2)
        name = ovl_time_kind(ovl_last) == 1 ? "RATE" : ovl_time_kind(ovl_last) == 2 ? "SWEEP" : "";
    if (ui.page == PG_SPLIT)
        name = SPLIT_NAME[i & 3];  /* (8 Dec 2026: SPLIT, SPLIT+) */
    if (ui.page == PG_CHAOS)
        name = ui.chpg == 3u ? pl_kname(i) : CH_NAME[i & 3];   /* (0.9.95: CHAOS+; BRKCORE) */
    if (ui.page == PG_OVL && !ui.opage && i == 3 && ovl_last == OV_RISE)
        name = "RETURN";                 /* (0.9.95: RISE's sweep back, no LATCH) */
    if (ui.page == PG_HOME && i == 3 && home_k4() != 10u)
        name = SK_NAME[home_k4() % SK_N];
    if (LB_NOKICK && ui.page == PG_HOME && i == 3 && !sk_brk(home_k4()))
        name = "";                       /* (LOAF BREAKER BREAK: HOME K4 blank unless ARP › HOME K4 gives it HOME's) */   /* (0.9.86: ARP › HOME K4's function; SUB DECAY as ever otherwise) */
    if (ui.page == PG_HOME && i <= 1 && ui.hkick)
        name = i ? "KICK KEYS" : "LATCH";   /* (18 Dec 2026, a TEST: HOME › KICKS) */
    if (ui.page == PG_OVL && ui.opage == 1u && i == 3 && bk_fn(ui.bk_sel) == BKF_ARP)
        name = "ARP FX";                 /* (0.9.45: BLACK KEYS, an ARP key's own effect) */
    if (!LB_CUSTOM && !MS_NOTRK && ui.page == PG_TRACK && !ui.tpage && !RST_ON && i >= 2 && trk_now()->it[ui.trk_cur % TRK_ITEMS] == TI_DROP)
        name = i == 2 ? "STUTTER" : "GAP KEEPS";   /* (0.9.26: a DROP item's K3, K4) */
    if (ui.page == PG_FX)            /* the focused slot's effect: its settings, then MIX */
        name = fx_param_name(ui.fx_focus, (int)i);
    else if (ui.page == PG_KICK)
        name = kick_knob_name((int)i);
    else if (IS_PERC)
        name = perc_kname(ui.pvoice, perc_pg(), (int)i);
    else if (ui.page == PG_KEQ)
        name = KEQ_NAME[ui.keq_part & 1u][i];
#if MS_SCENE
    else if (ui.page == PG_SEQ && ui.seqv == SV_SCENE)
        name = SCENE_NAME[i & 3];
#endif
    else if (ui.page == PG_SEQ && ui.seqv == SV_STEP) {
        static const char *const KN_STEP[4] = {"STEP", "SLICE", "ROLL", "CLEAR"};
        name = KN_STEP[i & 3];
    } else if (ui.page == PG_SEQ && ui.seqv == SV_KK) {
        static const char *const KN_KK[2][4] = {{"BANK", "GRID", "SHIFT", "RESET"}, {"BANK", "TIMING", "REPEAT", "PITCH"}};
        name = KN_KK[ui.kk_edit >= 15u][i & 3];
    } else if (ui.page == PG_SEQ && SEQ_BRK)
        name = i == 3 ? "STEPS" : "";   /* (LOAF BREAKER, 0.234: BREAK, K4 its rows shown) */
    else if (ui.page == PG_SEQ && ui.seq_lane >= SL_KICK) {
        static const char *const KN_LANE[2][4] = {{"FILL", "SOUND", "CLR / 4X4", "LENGTH"},
                                                  {"NOTE", "HITS", "COND", "NUDGE"}};   /* (LOAF BREAKER: a
                                      * step held, its own; K2 what the lane plays: KICK, the drum's SOUND) */
        name = KN_LANE[ui.note_key != 0u][i];
        if (ui.note_key && i == 0 && sl_drum(ui.seq_lane) == DR_HAT)
            name = "HH / OH";            /* (0.9.97: the hat's step closed or open) */
        if (!ui.note_key && i == 1)
            name = sl_kick(ui.seq_lane) ? "KICK" : "SOUND";
        if (NOVICE)              /* (LOAF BREAKER: BEGINNER, no step menu) */
            name = KN_LANE[0][i];
        if (NOVICE && i == 1)
            name = sl_kick(ui.seq_lane) ? "KICK" : "SOUND";
    }
    if (ui.page == PG_GLOBAL && !ui.gpage && i == 2 && !NOVICE)
        name = "METER";              /* (LOAF BREAKER, 0.213: SYSTEM › MIDI K3, EXPERT only) */
    return name ? name : "";
}
/* the foot: the pads, then the page and its knobs with their values */
static int edit_page(void)              /* (0.9.82, FLEXOR: the KICK menu and the drums' big view: no black keys' row;
                                          * the foot their cards, unless a key or SEL is held: their knobs then) */
{
    return (pg_lay() & LY_BARE) != 0u;
}
/* LOAF BREAKER (0.9.82, FLEXOR: "ces fameux carrés ... sur les autres pages si ils prennent pas plus de place ... un
 * fader sur l'avancée de certains paramètres quand c'est pertinent, et quand ça ne l'est pas, garder le carré sans la
 * barre"): each knob of the foot a card under the black keys' row, its name, its value, and a fader where the setting
 * has a travel (foot_norm, sk_norm >= 0; a list, a mode, a preset: none). The arc beside the value before */
/* (2 Dec 2026, FLEXOR: ROLL VIEW WAVE) a roll key held shows no picture: the page stays, the foot still the roll's
 * knobs (foot_pad: the key whose knobs the foot shows, ui.shown's or then the hidden roll's) */
/* (2 Dec 2026, FLEXOR: "si ça fait doublon superposé comme ça pas besoin de considérer visuellement le drum filter
 * comme un paramètre de contexte car pour l'utilisateur il n'a pas bougé. Fais ça pour tous les cas de figure
 * similaire") a knob's function as a knob function code (SK_*), or -1: the page's (HOME's four), and the context's
 * (SEL + K, REC + K, a held key's BRK FLT / DRUM FLT); the same on both: no frame, the card as the page's */
static int32_t page_sk(uint32_t i)
{
    static const uint8_t HS[3] = {SK_GATE, SK_BFLT, 18u};   /* (HOME: GATE, BRK FLT, DRUM FLT, then HOME K4's) */
    if (ui.page != PG_HOME || !trk_knob_ok((int)i) || !glo_knob_ok((int)i) || (i <= 1u && ui.hkick))
        return -1;
    return i < 3u ? (int32_t)HS[i] : (int32_t)home_k4();
}
static int32_t pad_sk(int32_t pad, uint32_t i)   /* (a held key's knob that is HOME's own: the rolls' K2 BRK FLT and K3
                                          * DRUM FLT; a name alone says no more: a roll's DECAY is not the SUB's) */
{
    return pad < 0 || pad > PAD_ROLL32 ? -1 : i == 2u ? 18 : -1;   /* (K2 START since 6 Dec 2026) */
}
static int foot_pad_hidden(void) { return ui.pad_focus >= 0 && ui.pad_focus != PAD_TAPESTOP; }   /* (24 Dec 2026: any key's: the page stays,
                                          * its picture running; VINYL BREAK alone has its record) */
static int32_t foot_pad(void) { return ui.shown >= 0 ? ui.shown : foot_pad_hidden() ? ui.pad_focus : -1; }
static uint8_t fc_mask;                  /* (the cards framed at the last draw, a bit each: the probe fctx) */
static uint8_t fc_ctx;                   /* (1 Dec 2026, FLEXOR: "ok pour le cadre") the card's context: 0 the page's, 1 a key
                                          * held (black or white), 2 SEL, 3 REC: its frame in the skin's white, secondary,
                                          * hot colour */
static void foot_card(uint32_t i, const char *name, uint16_t ncol, const char *v, float norm, int bip)
{                                        /* (2 Dec 2026, FLEXOR: "un mix de bandeau et contour", on the Knob Cards Lab:
                                          * the card outlined, its name in a band on top, the value centred under it, the
                                          * fader at its foot; a context's card: a 2 px frame and the band in the
                                          * context's colour, the name black on it) */
    int32_t x = 2 + (int32_t)i * 60, t = fc_ctx ? 2 : 1;
    uint16_t cc = fc_ctx == 2u ? C_AMB : fc_ctx == 3u ? C_HI : C_WHITE, fr = fc_ctx ? cc : C_LINE;
    cap_card(i, name, v, norm, bip, fc_ctx);
    cv_rect(x, 15, 56, 33, fr);          /* (the band 15..25, FONT_T's 8 rows of ink 2 under its y; the body from 26, the
                                          * value's ink (FONT_XS 9 rows 3 under its y) centred above the fader) */
    cv_rect(x + t, 27, 56 - 2 * t, 21 - t, C_BLACK);   /* (the band 12 rows since 15 Dec 2026: a Q's tail clear of it) */
    if (name[0])                         /* (15 Dec 2026: each centred on its own letters in its room, text_in: the
                                          * name in the band, the value above the fader or, none, in the whole body) */
        text_in(x + t, 15, 56 - 2 * t, 12, name, fc_ctx ? C_BLACK : fc_dim ? C_GRAY : ncol == C_GRAY ? C_WHITE : ncol, 0, 0);
    if (v[0])
        text_in(x + t, 27, 56 - 2 * t, norm >= 0.0f ? 15 : 21 - t, v, fc_dim ? C_DIM : C_WHITE, 1, 0);
    if (norm >= 0.0f) {
        int32_t w = (int32_t)(46.0f * brk_clampf(norm, 0.0f, 1.0f) + 0.5f);
        uint16_t on = fc_ctx ? cc : fc_dim ? C_DIM : C_HI;
        cv_rect(x + 5, 42, 46, 2, C_BLOCK);
        if (bip) {                       /* (both ways: from the middle, its notch) */
            cv_rect(x + 5 + (w < 23 ? w : 23), 42, w < 23 ? 23 - w : w - 23, 2, on);
            cv_rect(x + 27, 41, 2, 4, C_GRAY);
        } else
            cv_rect(x + 5, 42, w, 2, on);
    }
}
static void page_cards(void)             /* (24 Dec 2026: a door of EDIT's: the larger cards, as kick_cards') */
{
    uint32_t i;
    char t[16];
    cv_begin(240, KV_CARDS, C_BLACK);
    for (i = 0; i < 4u; i++) {
        const char *n = knob_name((int)i);
        float v = n[0] ? foot_norm((int)i) : 0.0f;
        knob_value((int)i, t);
        fc_dim = page_wait(i) != 0;
        cap_card(i, n, t, v, foot_bip, 0);
        big_card(2 + (int32_t)i * 60, (int32_t)KV_CARDS - 2, n, t, v);
    }
    fc_dim = 0u;
    cv_blit(0, 44u + KV_PH);
}
static void draw_foot(const brk_status_t *st)
{
    uint32_t i, lay = ui.help ? 0u : pg_lay();   /* (SEL's card or REC's: the layer's keys and knobs, whole, on every page) */
    char t[16];
    int ed = !ui.help && edit_page();
    draw_tabs();
    if (ui.shown == -1 && pg_low())
        pg_chips();
    if (foot_l) {                        /* (foot_say's line, in the cards' place) */
        uint32_t h = ed ? 48u : 34u;
        cv_begin(240, h, C_BLACK);
        cv_rect(2, (int32_t)h - 30, 236, 24, C_BLOCK);
        text_in(2, (int32_t)h - 30, 236, 24, foot_l, C_WHITE, 1, 0);
        cv_blit(0, 240u - h);
        return;
    }
    if (ed && !ui.sel_foot && held_key(1) < 0) {
        if (pg_on())
            page_cards();
        else if (ui.page == PG_KICK)     /* (the part's knobs: its cards, as large as they were) */
            kick_cards();
        else if (!LB_CUT_DRUMS)
            perc_cards();
        return;
    }
    {                                    /* (0.9.86, FLEXOR: SEQ, no black keys' row: its cards alone, 34 rows from y 206,
                                          * the grid down to 205) */
        int sq = (lay & LY_CARDS) != 0u; /* (page.h LY_*) */   /* (6 Dec 2026: BRK MIX too; 1 Dec 2026, FLEXOR: BRK SEQ as SEQ, "tout voir"; 4 Dec 2026 the
                                          * black keys' pages, their keys drawn above) */
        cv_begin(240, sq ? 34u : 48u, C_BLACK);
        if (sq)
            cv_oy = lay & LY_W20 ? -14 : -15;   /* (1 Dec 2026, FLEXOR: BRK SEQ's cards down to the screen's bottom, 207..239,
                                          * a black row over them) */
        else if (ed)
            cv_oy = -8;                  /* (a key or SEL held: its knobs, no keys' row) */
        if (sq)
            ed = 1;                      /* (no keys' row below) */
    }
    for (i = 0; !ed && i < 11u; i++) {   /* (LOAF BREAKER: each key's function, the layout's) */
        uint32_t lf = ui.help == 1u ? selb_fn(i) : ui.help ? recb_fn(i) : 0u, f = lf ? lf - 1u : bk_fn_shown(i);   /* (a card up: its layer) */
        int on = f == BKF_ARP ? arpk_on(i) : f == BKF_NTE ? ntk_on(i) : bkf_lit(f, st);
        int32_t x = 2 + (int32_t)i * 21;
        cv_rect(x, 0, 20, 14, on ? C_HI : C_BLOCK);
        cv_text(x + (20 - text_w(&FONT_T, BKF_NAME[f])) / 2, 1, &FONT_T, BKF_NAME[f], on ? C_BLACK : C_GRAY);
    }
    for (i = 0; i < 4u; i++) {
        const char *name = knob_name((int)i);
        fc_ctx = (uint8_t)(ui.sel_foot == 2u && reck_fn(i) ? 3u : ui.sel_foot == 1u ? 2u :
                           held_knob(i, 1) >= 0 ? 1u : 0u);
        if (fc_ctx && page_sk(i) >= 0) { /* (2 Dec 2026: the context's knob the page's own: not framed) */
            int32_t cs = fc_ctx == 3u ? (int32_t)reck_fn(i) - 1 : fc_ctx == 2u ? (int32_t)selk_fn(i) :
                         ui.shown < 100 ? pad_sk(foot_pad(), i) : -1;
            if (cs == page_sk(i))
                fc_ctx = 0u;
        }
        fc_mask = (uint8_t)(i ? fc_mask : 0u) | (uint8_t)(fc_ctx ? 1u << i : 0u);
        if (ui.sel_foot == 2u && reck_fn(i)) {   /* (0.9.93: REC + K1-K4: those given a function; the others the
                                          * page's, below) */
            selk_value(reck_fn(i) - 1u, 0, t);
            foot_card(i, SK_NAME[(reck_fn(i) - 1u) % SK_N], C_HI, t, sk_norm(reck_fn(i) - 1u, 0), 0);
            continue;
        }
        if (ui.sel_foot == 1u) {         /* LOAF BREAKER (0.258, FLEXOR): SEL held or locked (SEL x2): the knobs are
                                          * SEL + K1-K4's, their functions (EDIT KICK › KNOBS) and their values */
            selk_value(selk_fn(i), 0, t);
            foot_card(i, SK_NAME[selk_fn(i)], C_AMB, t, sk_norm(selk_fn(i), 0), 0);
            continue;
        }
        if (held_foot(i, t))             /* (a key held: its knobs, held.c) */
            continue;
        if (!trk_knob_ok((int)i) || !glo_knob_ok((int)i) || nk_cut((int)i)) {   /* (LOAF BREAKER: BEGINNER, a knob it leaves out: blank) */
            foot_card(i, "", C_GRAY, "", -1.0f, 0);
            continue;
        }
        knob_value((int)i, t);
        {
            float nv = name[0] ? foot_norm((int)i) : -1.0f;
            fc_dim = page_wait(i) != 0;
            foot_card(i, name, ui.page == PG_FX ? (fx_sl(fx_foc())->on || (MFX_LAY && ui.sp_tab && !IS_KFX()) ? C_HI : C_DIM)
                               : C_GRAY, t, nv, foot_bip);
            fc_dim = 0u;
        }
    }
    cv_oy = 0;
    fc_ctx = 0;
    cv_blit(0, lay & LY_CARDS ? 206u : 192u);
}

void app_ui_init(void)
{
#if LB_HANDS
    pfull_boot();                        /* (hands: the patterns written) */
#endif
    flexor_lay_fix(0);                   /* (0.9.58: FLEXOR LAYOUT's key 5 RISE, once) */
    lu_reset();                          /* (18 Dec 2026: KICK › MORE › LEVEL: no measure going on, no reading) */
#if LB_KM2
    memset(mk_s, 0, sizeof mk_s);        /* (22 Dec 2026: MAKE: no kick's own kept) */
#endif
    ab_take();                           /* (LOAF BREAKER: TOOLS' A/B: the kick as it was saved) */
    ui.kpreset = (uint8_t)kpre_mem(set.kslot);   /* (0.9.2: the PRESET page names the kick's own) */
    ui.blocks = (uint8_t)(set.bkeys.bk[BK_VIEW] & 1u);   /* (0.9.2: HOME's VIEW as it was left) */
    ui.ksect = 0u;                       /* (LOAF BREAKER, 0.253, FLEXOR: the KICK menu opens on ATTACK's PRESET, the
                                          * built-in kicks first; 0.205-0.252 on BODY, its MIX) */
    ui.ppage = PP_PRESET_PAGE;           /* (29 Nov 2026, FLEXOR: the drums open on their PRESET tab, as the kick on P) */
    ui.seqv = SV_BAR;                    /* (29 Nov 2026, a TEST: SEQ opens on BAR) */
#if CH_LOGO
    if (splash_t <= 1u)                  /* LOAF BREAKER: the splash stays (no clock when it was drawn: from now) */
        splash_t = plat_ms() | 1u;
#else
    lcd_fill(0, 0, 240, 240, C_BLACK);
#endif
    ui.last_step = ui.last_slice = -2;
    ui.intro = 1u;                       /* the start screen first */
    ui.intro_t0 = plat_ms();
    ui.intro_drawn = 0u;
    ui.touched = 0u;
    ui.pad_focus = ui.key_focus = -1;
    ui.shown = -1;
    ui.redraw = RG_HEAD;
    alien_due = 1u;
    fx_mute = 0u;
    if (st_alien)                        /* (3 Dec 2026, issue #6: another firmware's saves, CHOPPAH's say, left unread) */
        app_say("ANOTHER FIRMWARE'S SAVE", "NOT READ: A FRESH START");
}

#include "held.c"                        /* (a black key held: its knobs) */
void app_frame(void)
{
    brk_status_t st;
    const brk_break_t *b;
    const page_t *dr;
    uint32_t now, hdr, rain_m;
    spk_poll();                          /* (0.9.98: MIX › LEVELS K4 SPEAKER) */
    if (park.on && !playing_now() && !wiped)   /* (0.9.99: a group left changed while playing, written once stopped) */
        (void)park_save();
    bw_before();
    input();
    bw_after();
    now = plat_ms() | 1u;                /* (24 Dec 2026: read once the input is done, and odd, as every time kept `| 1u`, 0 none: read before it,
                                          * on an even millisecond, what had just begun was "long ago": no strobe at a drop, RESET's clicks
                                          * back to 0, the first hint at each touch; the simulator's frames all fall on odd ones) */
    pg_seen();                           /* (a door's page come in: told, before it is drawn) */
    kil_link_poll();
    scene_poll();
    pbp_poll();                          /* (3 Dec 2026: the pattern come in, its BRK SEQ pattern) */
    {                                    /* (7 Dec 2026: the header's BRK SEQ pattern, redrawn when it changes) */
        static uint32_t hsig = 0xFFFFFFFFu;
        uint32_t s = set2.pl_cur | (uint32_t)pl_next << 8 | (uint32_t)poly_heard() << 16 | (uint32_t)NOVICE << 17 |
                     (uint32_t)(ch_run + 1) << 18 | (uint32_t)(ch_pend + 1) << 22 | (uint32_t)(bch_run + 1) << 26 | (uint32_t)(bch_pend + 1) << 29;
        if (s != hsig) {
            hsig = s;
            ui.redraw |= RG_HEAD;
        }
    }
    if (ctl_on) {                        /* (0.9.79: CONTROLLER: the lights, the still screen; nothing else) */
        leds();
        if (!ctl.drawn) {
            ctl.drawn = 1u;
            ctl_draw();
        }
        return;
    }
    wipe_step();                         /* (LOAF BREAKER, 0.263: WIPE MEMORY, a sector a frame) */
    {                                    /* LOAF BREAKER TEST: GLO MORE's METER: the audio's load (average and peak, % of
                                          * its block), the strips sent to the screen and the passes, a second's worth */
        static uint32_t m_t, m_frames, m_blits, m_sum, m_n, m_pk;
        uint32_t c = plat_cpu_pct();
        m_frames++;
        m_sum += c;
        m_n++;
        m_pk = c > m_pk ? c : m_pk;
        if (now - m_t >= 1000u) {
            if (LAY_CPU && ui.meter_on) {
                char a[24] = "CPU ", v[24] = "IMG ", n[8];
                int_text((int32_t)(m_sum / m_n), n);
                text_cat(a, n);
                text_cat(a, "% PK ");
                int_text((int32_t)m_pk, n);
                text_cat(a, n);
                text_cat(a, CPU2_ON && plat_cpu2_on() ? "% 2C" : "% 1C");   /* (30 Nov 2026: the cores at work) */
                int_text((int32_t)(ui_blits - m_blits), n);
                text_cat(v, n);
                text_cat(v, " FR ");
                int_text((int32_t)m_frames, n);
                text_cat(v, n);
                app_say(a, v);
            }
            m_t = now;
            m_frames = m_sum = m_n = m_pk = 0u;
            m_blits = ui_blits;
        }
    }
    break_poll();
    if (splash_t) {                      /* LOAF BREAKER: the splash 1.5 s, then the start screen from its start */
        if (now - splash_t < 1500u) {
            static uint32_t gl_drawn;    /* (the glitch, settling in the first 700 ms, a frame each 40 ms) */
            if (now - splash_t < 760u && now - gl_drawn >= 40u) {
                gl_drawn = now;
                splash_glitch(now - splash_t);
            }
            ui.touched = 0u;
            return;
        }
        splash_t = 0u;
        ui.intro_t0 = now;
        ui.intro_drawn = 0u;
        ui.redraw = RG_ALL;
    }
    leds();
    if (ui.intro) {                      /* any key or button opens the slicer (PLAY also starts the break) */
        if (ui.touched || now - ui.intro_t0 > 16u * INTRO_STEP + INTRO_HOLD)
            intro_end();
        else {
            intro_draw(now);
            return;
        }
    }
    if (news_up()) {                     /* (18 Dec 2026: WHAT'S NEW, once) */
        if (!news_drawn) {
            news_drawn = 1u;
            lcd_fill(0, 0, 240, 240, C_BLACK);
            news_draw();
        }
        leds();
        return;
    }
    if (alien_due) {                     /* (SPEC 5: a save whose own breaks begin at another number, the CUSTOMs', BREAK's: nothing
                                          * renumbered, its patterns call other breaks here) */
        alien_due = 0u;
        if (set2.un_tag == UN_TAG && set2.un_base != own_at())
            head_say(HD_ALIEN, 5000u);
    }
    if ((ui.page == PG_TRACK) != (ui.drawn_page == PG_TRACK)) {   /* into or out of ENV: the whole screen again */
        lcd_fill(0, 44, 240, 148, C_BLACK);
        ui.redraw = RG_ALL;
    }
    ui.drawn_page = ui.page;
    if (build_p >= 0.0f && trk_drop_brk() && !ui.drop_asked) {   /* LOAF BREAKER
                                          * (crossbreed): MORE's DROP BRK asked for in the bar that ends in the drop
                                          * (break_poll swaps it in on the drop's step) */
        brk_status_t bs;
        brk_status(&bs);
        if (bs.bar16 >= 0 && (ui.drop_early || build_p * (float)build_len + (float)(15 - bs.bar16) >= (float)build_len)) {
            ui.drop_asked = 1u;
            if (trk_drop_brk() - 1u != set.brk) {
                brk_by_drop = 1u;
                break_ask(trk_drop_brk() - 1u);
                brk_by_drop = 0u;
            }
        }
    }
    /* (BUILD's TEMPO RISE gone, 29 Nov 2026, FLEXOR: "supprime le tempo rise"; set.drop_accel, as the DROP BANK's
     * bytes keep it, read by nothing now) */
    if (build_p >= 0.0f && now - ui.build_said >= 250u) {   /* LOAF BREAKER: the build, how far */
        char t[8];
        ui.build_said = now;
        int_text((int32_t)(build_p * 100.0f + 0.5f), t);
        text_cat(t, "%");
        if (drop_ppick && (drop_last == 3u || (!drop_kpick && brk_next < 0)))
            drop_ppick_say();            /* (1 Dec 2026: the BRK SEQ pattern for the drop, turned last) */
        else if (drop_kpick && (drop_last == 2u || brk_next < 0))
            drop_kpick_say();            /* (the kick for the drop, turned after the break) */
        else if (brk_next >= 0)          /* (29 Nov 2026, FLEXOR: "priorité à ça sur le bandeau du haut": a break picked
                                          * in the build stays in the header, not the build's %, so the breaks can be
                                          * turned through and read until the drop takes it) */
            app_say("AT THE DROP", break_name((uint32_t)brk_next));
        else
            app_say("BUILD", t);
    }
    {                                    /* LOAF BREAKER: a build begun: its own kick (DROP's PRESETS, a track's DROP
                                          * item's K1), the one before back at the drop (or stopped) */
        static int b_was;
        int b = build_p >= 0.0f;
        if (b && !b_was && drop_kick_want && drop_kick_want <= KICK_MEMS &&
            drop_kick_want - 1u != set.kslot % KICK_MEMS) {
            drop_kick_back = (uint8_t)(set.kslot % KICK_MEMS + 1u);
            kick_mem_go(drop_kick_want - 1u);
        }
        b_was = b;
        if (drop_kick_back && !playing_now()) {   /* (LOAF BREAKER, 0.211: st is filled further down: it was read
                                          * before it, the build's kick sometimes back at once) */
            kick_mem_go(drop_kick_back - 1u);
            drop_kick_back = drop_kick_want = 0u;
        }
        if (drop_ppick && (!playing_now() || (b && (gap_live || (build_last_bar() && loop_last16())))))
            drop_ppick_in();             /* (1 Dec 2026: the BRK SEQ pattern picked: stopped, now; playing, in the GAP or
                                          * the build's last 16th, for the drop's first step) */
        if (drop_kpick && !playing_now()) {   /* (stopped before the drop: the kick picked, now) */
            kick_mem_go(drop_kpick - 1u);
            drop_kpick = drop_last = 0u;
        }
        if (!b)
            drop_kearly = 0u;
        else if (!drop_kearly && playing_now()) {   /* (29 Nov 2026, FLEXOR: "le premier kick du drop, ce sera quand
                                          * même le kick du build ... gagner un peu d'avance ... que ce soit lui qui soit
                                          * prioritaire et qui passe avant, quitte à anticiper": the drop's kick (picked in
                                          * the build, AFTER DROP KICK, or the one from before) in ahead, in the GAP's
                                          * silence or the build's last 16th, so the drop's first kick is it) */
            brk_status_t bs;
            uint32_t k = drop_kick_target();
            brk_status(&bs);
            if (k && (gap_live || (build_last_bar() && loop_last_beat()))) {
                if (k - 1u != set.kslot % KICK_MEMS)
                    kick_mem_go(k - 1u);
                drop_kick_back = 0u;
                drop_kearly = (uint8_t)k;
            }
        }
    }
    if (drop_n != ui.drop_seen) {        /* LOAF BREAKER: a DROP: the screen's flash, 0.9 s; the next pattern (its
                                          * drums already playing: the render took them at the drop) */
        ui.drop_seen = drop_n;
        ui.drop_t = now | 1u;
        if (ui.drop_pat < NPAT_ALL) {    /* (LOAF BREAKER: from another group: in now, from its objects) */
            if (pat_go(ui.drop_pat)) {
                pat_next = -1;
                pat_apply();
                set_dirty = 1u;
                if (!MS_NOLAND && ch_drow >= 0 && ch_drow < 8 && (!MS_NOCHAIN && ch_run >= 0)) {   /* (15 Dec 2026: a chain's drop: the chain on from its place) */
                    if (MS_THEN && ch_dc >= 0) {
                        ch_run = ch_dc;
                        ch_rnd = 0u;
                    }
                    ch_pos = ch_drow;
                    ch_seen = (int32_t)pat_cur();
                    ch_adv = 0u;
                }
            }
            ui.drop_pat = 0xFFu;
        }
        drop_chp = (uint8_t)((!MS_NOCHAIN && ch_run >= 0) ? ch_pos + 1 : (!MS_NOCHAIN && !MS_NOBCH && bch_run >= 0) ? bch_pos + 9 : 0);   /* (the chain's place as the drop came: the scenarios') */
        ch_drow = -1;
        drop_kat = (uint8_t)(set.kslot % KICK_MEMS + 1u);   /* (the kick as the drop came: the scenarios' check) */
        {                                /* (the drop's kick, unless in ahead already: 29 Nov 2026) */
            uint32_t k = drop_kick_target();
            if (k && k - 1u != set.kslot % KICK_MEMS)
                kick_mem_go(k - 1u);
        }
        drop_kick_back = 0u;
        drop_kick_want = 0u;
        track_dropped();                 /* (a track: on from there) */
        if (drop_kpick) {                /* (29 Nov 2026: the kick picked in the build, over the build's own, the one
                                          * before it and a track item's) */
            if (drop_kpick - 1u != set.kslot % KICK_MEMS)
                kick_mem_go(drop_kpick - 1u);
            drop_kpick = 0u;
        }
        if (drop_ppick)                  /* (1 Dec 2026: not in ahead: at the drop) */
            drop_ppick_in();
        if (pbp_drop)                    /* (the drop has come: its pattern's pick by the next pbp_poll, or none) */
            pbp_drop = 2u;
        drop_last = drop_kearly = 0u;
    }
    if (ui.drop_t && now - ui.drop_t > 900u)   /* (LOAF BREAKER: the drop: the lights strobe 0.9 s, the screen as it
                                          * is: no flash screen) */
        ui.drop_t = 0u;
    if (ui.lobo_t) {                     /* RESET ALL's screen: 3 s, or until a key or button (after its own turn) */
        if (now - ui.lobo_t > 3000u || (ui.touched && now - ui.lobo_t > 500u)) {
            ui.lobo_t = 0u;
            lcd_fill(0, 0, 240, 240, C_BLACK);
            ui.redraw = RG_ALL;
            uint32_t hk = ui.keys, hb = ui.btn;
            memset(&ui, 0, sizeof ui);   /* (0.236, FLEXOR: RESET, EVERYTHING as a first start: the screen's state as at
                                          * power-on, the start screen; what the hand still holds has ended this screen
                                          * and does nothing more: PLAY would have started) */
            ui.keys = hk;
            ui.btn = hb;
            keasy_pg = 0u;
            app_ui_init();
            return;
        } else {
            ui.touched = 0u;
            return;
        }
    }
    if (ui.touched)
        hn.t = now;                      /* (the hints: the quiet starts again) */
    ui.touched = 0u;
    brk_status(&st);
    b = brk_get_break();
    {                                    /* LOAF BREAKER: AUTO SAVE. A change waits a minute, then is saved once PLAY
                                          * has been stopped 20 s (a flash write stalls the sound: never while playing;
                                          * 0.9.26, FLEXOR: 10 s after the sound's end came too soon; touching the FM-1
                                          * meanwhile holds nothing: "aucun problème tant que play est arrêté depuis 20
                                          * sec") */
#define AS_REST 20000u                   /* (AUTO SAVE: stopped this long first) */
        static uint32_t dirty_t, stop_t; /* (stop_t: when the break last played) */
        if (st.playing || !stop_t)
            stop_t = now | 1u;
        out_sound = 0u;
        if (!set_dirty || !set.auto_save || wiped || wipe_at)
            dirty_t = 0u;
        else if (!dirty_t)
            dirty_t = now | 1u;
        else if (now - dirty_t >= 60000u && !st.playing && now - stop_t >= AS_REST && !ui.lobo_t &&
                 !LUALL_R) {              /* (18 Dec 2026: nor during KICK › MORE › LEVEL's MATCH ALL: its end first) */
            int ok = store_all();
            set_dirty = 0u;
            dirty_t = 0u;
            app_say("AUTO SAVE", ok ? "DONE" : "FAILED");
        }
    }
    {                                    /* LOAF BREAKER: the battery's level, looked at every 2 s (the header) */
        static uint32_t bat_t;
        static int bat_seen = -2;
        if (now - bat_t >= 2000u) {
            int bat = plat_battery();
            bat_t = now;
            if (bat != bat_seen) {
                bat_seen = bat;
                ui.redraw |= RG_HEAD;
            }
        }
    }
    if (!LB_CUSTOM && !MS_NOTRK)
        track_poll(&st);                 /* LOAF BREAKER: a track playing: its next item */
    {                                    /* LOAF BREAKER: a STUTTER build: the break rolled, 8ths, 16ths, then 32nds,
                                          * let go at the drop */
        static const float BF[3] = {0.0f, 0.5f, 0.75f};   /* (0.9.50, FLEXOR: SONG › BREAK, ROLL from) */
        uint32_t br = MS_NOBROLL ? 0u : bk_broll();
        float f = br & 1u && b_style != DS_STUTTER && !b_stut ? BF[(br >> 2) % 3u] : 0.0f, q = (build_p - f) / (1.0f - f);
        int want = build_p >= f && build_len && ((!MS_NOSTYLES && b_style == DS_STUTTER) || b_stut || br & 1u)
                   ? (q < 0.5f ? PAD_ROLL8 : q < 0.8f ? PAD_ROLL16 : PAD_ROLL32) : -1;
        if (want != build_stut) {
            if (build_stut >= 0)
                brk_pad(build_stut, 0);
            if (want >= 0)
                brk_pad(want, 1);
            build_stut = (int8_t)want;
        }
    }
    {                                    /* LOAF BREAKER: PERFORM and GENERATOR show the CDJ view (the default);
                                          * HOME held 0.35 s there: the slice blocks instead, held again: the CDJ
                                          * view (HOME's next part not taken); ~30 times a second (0.254) */
        int home = ui.page == PG_HOME || (!LAY_NO_GEN && ui.page == PG_GEN);
        if (!(ui.btn & 1u << B_HOME))
        ui.cdj = (uint8_t)(home && ui.page != PG_HSET && (ui.page == PG_HOME && ui.hkick ? kkv_view() != 0u : !ui.blocks));   /* (19 Dec
                                          * 2026: KICKS's TOP and SCROLL views scroll too) */
        if (ui.cdj && now - ui.panel_drawn >= 33u) {   /* (about 30 times a second: 0.178-0.253 20, FLEXOR 0.254: 30
                                          * again, smoother) */
            ui.redraw |= RG_BLOCKS;
            ui.panel_drawn = now;
        }
    }
    if (!MS_NOCHAIN) chain_stop_poll(st.playing);         /* (stopped mid-chain: back to its first place) */
    if (!MS_NOCHAIN) chain_poll();                        /* (8 Dec 2026: SONG › CHAIN, its next pattern at the end of this one: once a
                                          * step, the pattern just come in still on that last step) */
    if (pat_next < 0 && (!MS_NOCHAIN && ch_next >= 0) && st.playing && st.bar64 >= 0 && CH_STEP(st) != ch_at &&
        ((uint32_t)st.pat_pos + 1u) % pat_full16() == 0u && !grp_blocked((uint32_t)ch_next)) {
        pat_next = (int8_t)ch_next;
        pat_next_full = 1u;
        ch_adv = 2u;                     /* (asked by the chain: its place moves on as it comes in, the same pattern too) */
    }
    if (pat_next >= 0 && (!st.playing || (pat_next_full ? st.bar64 >= 0 &&   /* (2 Dec 2026: picked by hand,
                                          * at the end of the pattern playing's longest lane) */
                                                          ((uint32_t)st.pat_pos + 1u) % pat_full16() == 0u
                                          : st.step >= 0 && (uint32_t)st.step + 1u >= pat_len()))) {
        int chn = ch_adv == 2u && (!MS_NOCHAIN && ch_run >= 0) && pat_next == ch_next;   /* (the chain's own next) */
        int ok = pat_go((uint32_t)pat_next);   /* the pattern picked: in for the loop's next round (its last step
                                          * plays; LOAF BREAKER: another group's, read in now; refused: this one's
                                          * changes not saved, playing) */
        pat_next = -1;
        ch_adv = (uint8_t)(chn && ok);   /* (8 Dec 2026: the chain on to its next place; chain_poll keeps it) */
        if (chn && ok) {
            if (MS_THEN && ch_nrun != ch_run) {
                ch_run = ch_nrun;
                ch_rnd = 0u;
            } else if (MS_THEN && ch_nrow <= ch_pos && ch_rnd < 250u)
                ch_rnd++;
            ch_pos = ch_nrow;
            ch_seen = (int32_t)pat_cur();
            ch_adv = 0u;
        }
        if (ok) {
            if (st.playing) {
                brk_rewind();            /* LOAF BREAKER: from its step 1 and the drums' first bar, whatever the
                                          * lengths were */
                ch_at = CH_STEP(st);     /* (a chain picked too: its next place asked on this same step, its first
                                          * was never heard) */
            }
            pat_apply();
            set_dirty = 1u;
        }
        ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
    }
    if (st.step != ui.last_step || st.slice != ui.last_slice) {   /* the playhead moved */
        ui.last_step = st.step;
        ui.last_slice = st.slice;
        ui.redraw |= RG_WAVE | RG_BLOCKS;
    }
    if (ui.keys != ui.last_keys) {
        ui.last_keys = ui.keys;
        ui.redraw |= RG_BLOCKS;
    }
#if LB_NOBRK                             /* (LOAF KICKER: the strip is the scope, every page; drawn as it moves) */
    {
        static uint32_t sw;
        if (scope_w != sw) {
            sw = scope_w;
            ui.redraw |= RG_WAVE;
        }
    }
#endif
    scope_on = (uint8_t)(LB_NOBRK || ui.page == PG_HOME || (!LAY_NO_GEN && ui.page == PG_GEN) || ui.page == PG_KICK ||
                         (ed_live_t && plat_ms() - ed_live_t < 1500u));   /* (0.9.43: the editor's LIVE view) */   /* (LOAF BREAKER: the
                                          * scrolling wave's work in the render, only where it shows) */
    if (pl_next < PL_WHEEL || (!MS_NOCHAIN && !MS_NOBCH && bch_run >= 0)) {   /* (POLY: a pattern asked, in at the bar's end; a BRK CHAIN's bars) */
        brk_status_t ps;
        brk_status(&ps);
        poly_frame(&ps);
    }
    dr = pg_on();                        /* (24 Dec 2026: a door's picture is drawn as often as its line says, ROW's ms, and by none of what
                                          * is asked by a page's name below: LFO's meters had theirs drawn at every pass) */
    if (dr && now - ui.panel_drawn >= ROW[pg_row()].ms)
        ui.redraw |= RG_BLOCKS;
    if (!dr && ui.page == PG_CHAOS && ui.chpg == 3u && now - ui.panel_drawn >= 50u) {   /* (POLY: the lanes' steps playing) */
        ui.redraw |= RG_BLOCKS;
        ui.panel_drawn = now;
        if ((pl_scr_at ^ set2.pl_cur) == 128u && !ui.msg_until && !NOVICE) {   /* (24 Dec 2026: the built-in preset
                                          * playing changed by hand: that isn't saved, said once, the edit's own words
                                          * gone; BEGINNER, the presets alone, has no MIX row) */
            pl_scr_at |= 64u;
            app_say("PRESET EDITS NOT SAVED", "KEEP THEM: MIX, K4 COPY");
            ui.msg_until += 1700u;       /* (3 s) */
        }
    }
    if (!dr && ui.page == PG_GLOBAL && (!RST_ON || (!LB_CUT_SFX && set.sfx_on)) &&
        now - ui.panel_drawn >= (ui.gpage == GP_LIGHTS || !ui.gpage ? 50u : 200u))   /* the GLOBAL page's panel: five
                                          * times a second (LIGHTS, MIDI's metronome: twenty, 0.9.83). RESET (draw_track,
                                          * which leaves panel_drawn: every frame) only with a SCREEN FX on, which moves
                                          * as it is drawn again; else its picture changes only as its clicks, GLO asked,
                                          * DONE and the wipe ask for it (18 Dec 2026) */
        ui.redraw |= RG_BLOCKS;
    if (!LB_CUSTOM && !MS_NOTRK && !MS_NOPLAY && !dr && ui.page == PG_TRACK && ui.tpage == 1u) {   /* LOAF BREAKER: PLAY's radio: the needle glides, PRESS PLAY blinks */
        float want = (float)(set.trk % NTRACKS), d = want - ui.radio;
        if (d > 0.01f || d < -0.01f || now - ui.panel_drawn >= 100u) {
            ui.radio += d * 0.35f;
            if (d < 0.01f && d > -0.01f)
                ui.radio = want;
            ui.redraw |= RG_BLOCKS;
            ui.panel_drawn = now;
        }
    }
    if (!dr && ui.page == PG_MIX && ui.mpage == 2u &&
        set.comp && now - ui.panel_drawn >= 50u) {   /* (COMP's reduction moving) */
        ui.redraw |= RG_BLOCKS;
        ui.panel_drawn = now;
    }
    if (!dr && ui.page == PG_MIX && now - ui.mix_drawn >= 50u)   /* the MIXER's meters: about 20 times a second (TEST: was 30) */
        ui.redraw |= RG_BLOCKS;
    brk_fx_watch(ui.page == PG_FX ? fx_foc() : BRK_FX_ALL);   /* (the engine meters that slot alone) */
    {                                    /* the overload guard shed a slot: say so */
        static uint32_t shed_seen;
        uint32_t sh = brk_fx_shed();
        if (sh > shed_seen) {            /* (LOAF BREAKER, 0.226: said as it is: a slot bypassed, or none to) */
            uint32_t k, on = 0u;
            for (k = 0; k < BRK_FX_SLOTS; k++)
                on |= set.fx.slot[k].on;
            app_say("OVERLOAD", brk_fx_shed_kick() ? "KICK FX BYPASSED" : on ? "FX SLOT BYPASSED"
                                : "CPU FULL: FEWER SOUNDS");
        }
        shed_seen = sh;
    }
    if (!dr && ui.page == PG_FX && fx_sl(fx_foc())->type != FXT_EMPTY && now - ui.panel_drawn >= 66u)
        ui.redraw |= RG_BLOCKS;          /* an effect focused: its picture and meters, about 15 times a second */
    if (foot_dirty) {
        foot_dirty = 0u;
        ui.redraw |= RG_FOOT;
    }
    {                                    /* the strip: a held key's loop, a held pad's animation, or the blocks */
        int16_t want = -1;
        int kt = key_tuned();
        if (ui.help)                     /* SEL held: its combinations */
            want = -2;
        else if (kt >= 0 && (ui.key_turned || now - ui.key_since >= KEY_SHOW_MS))
            want = (int16_t)(100 + kt);
        else if (ui.pad_focus >= 0 && !foot_pad_hidden())   /* (2 Dec 2026: ROLL VIEW WAVE, a roll's no picture) */
            want = ui.pad_focus;
        if (want != ui.shown) {
            if (want < -1 || ui.shown < -1)
                lcd_fill(0, pg_top(), 240, 192u - pg_top(), C_BLACK);
            else if ((want >= 0) != (ui.shown >= 0))
                lcd_fill(0, 86, 240, 106, C_BLACK);
            if (ui.shown == PAD_TAPESTOP)
                ui.redraw |= RG_WAVE;    /* (the platter gone: the wave back) */
            ui.shown = want;
            ui.redraw |= RG_FOOT | (want != -1 ? RG_FX : RG_BLOCKS);
        }
    }
    if (ui.shown != -1) {                /* the animation runs at about 30 frames a second (the help card stays) */
        if (ui.shown == PAD_TAPESTOP)
            ui.reel += 0.06f * st.tape;
        if (ui.shown >= 0 && now - ui.fx_drawn >= 33u)
            ui.redraw |= RG_FX;
        ui.redraw &= ~(uint8_t)RG_BLOCKS;
    }
    {                                    /* LOAF BREAKER (0.258): SEL held a moment (not a click) or locked: the foot
                                          * shows SEL + K1-K4; let go, the page's again */
        uint8_t sf = (uint8_t)((ui.sel_lock || (ui.sel_raw && now - ui.sel_t >= 300u)) && !bk_knobs_held());
        if (!sf && (rm_lock || (rm_hold && now - rm_t >= 300u)) && !bk_knobs_held())
            sf = 2u;                     /* (0.9.93: REC held a moment or locked: the foot shows REC + K1-K4) */   /* (0.9.57,
                                          * FLEXOR: a black key held with SEL: its own knobs shown and turned) */
        if (ui.help)
            sf = ui.help;                /* (its card up: its layer under it) */
        if (sf != ui.sel_foot) {
            ui.sel_foot = sf;
            ui.redraw |= RG_FOOT;
        }
    }
    if (st.pads != ui.last_pads) {
        ui.last_pads = st.pads;
        ui.redraw |= RG_FOOT;
    }
    if (ui.msg_until && now >= ui.msg_until) {
        ui.msg_until = 0u;
        ui.redraw |= RG_HEAD;
    }
    if (head_until && now >= head_until) {
        head_until = 0u;
        ui.redraw |= RG_HEAD;
    }
    if (now >= foot_until)
        foot_off();
    /* the header's own state: playing, the tempo, the break */
    if (!st.playing)
        ui.seq_manual = 0u;
    if (ui.page == PG_SEQ && st.playing && !ui.seq_manual && !ui.note_key && !SEQ_BRK && !(bk_seq() & 1u)) {   /* LOAF BREAKER: a lane of 32 or 64
                                          * steps: the keys show the bar playing (ALGORITHM, SEQ again: not, until
                                          * stopped) */
        const pat_t *p = &pats.p[set.pattern % NPAT];
        uint32_t sl = ui.seq_lane % NSEQL, n = lane_len(p, sl) / 16u, bar, want;
        bar = sl < SL_KICK ? (st.step >= 16 ? 1u : 0u) : st.bar64 >= 0 ? (uint32_t)(st.bar64 >> 4) % n : 0u;
        want = sl - SL_BAR[sl] + bar;
        if (n > 1u && want != sl && want < NSEQL && (want >= SL_KICK ? 1 : lane_ok(want))) {   /* (0.234: not onto a
                                          * break row hidden) */
            ui.seq_lane = (uint8_t)want;
            ui.redraw |= RG_BLOCKS | RG_FOOT;
        }
    }
    hint_frame(now);
    if (ui.rst_done && !rst_cool()) {    /* LOAF BREAKER: RESET's 3 s at rest over: its picture as it was */
        ui.rst_done = 0u;
        if (RST_ON)
            ui.redraw |= RG_BLOCKS | RG_FOOT;
    }
    if (!LB_CUT_MOTION)
        mo_frame(&st);                   /* (0.9.85: the pattern's MOTION, a step at a time) */
    kv_poll();                           /* (0.9.83: the kick's and the drums' pictures, a slice further a frame) */
    if (!LB_CUT_DRUMS)
        pw_poll();
    if (!dr && ui.page == PG_KICK && !KCLS_R && kscope_hit && now - ui.kscope_drawn >= 200u && st.playing) {
        ui.kscope_drawn = now;           /* (TEST: the KICK menu's live kick, redrawn as it sounds) */
        ui.redraw |= RG_BLOCKS;
    }
    if (ui.rst_n && now - ui.rst_arm >= 2000u) {   /* (LOAF BREAKER: RESET's clicks let go: counted from 0 again) */
        ui.rst_n = 0u;
        ui.redraw |= RG_BLOCKS | RG_FOOT;
    }
    if (ui.rst_ask && (now - ui.rst_ask >= RST_ASK_MS || !RST_ON)) {   /* (0.239: GLO not pressed in time, or the page
                                          * left: nothing reset) */
        ui.rst_ask = 0u;
        app_say("RESET", "CANCELLED");
        ui.redraw |= RG_BLOCKS | RG_FOOT;
    }
    {                                    /* (LOAF BREAKER: a screen effect's moment on a kick or the drop: the whole
                                          * screen redrawn as it starts and as it ends) */
        static int sfx_was;
        int l = !LB_CUT_SFX && set.sfx_on ? sfx_live(now) : 0;
        if (l != sfx_was) {
            sfx_was = l;
            ui.redraw = RG_ALL;
        }
    }
    if (ui.aud_t && now - ui.aud_t >= 160u) {   /* (LOAF BREAKER: a drum played on its key: its card lit, then not) */
        ui.aud_t = 0u;
        ui.redraw |= RG_BLOCKS;
    }
    if (kick_hit_n != ui.kick_seen) {    /* (TEST: the kick's flash) */
        ui.kick_seen = kick_hit_n;
        ui.kick_t = now;
    }
    rain_m = LB_CUT_SFX ? 0u : rain_frame(now);   /* (0.9.87: LOAF RAIN moved before the header is drawn, so the header and the
                                          * rest show the loaves in the same place) */
    ui.redraw |= (uint8_t)(rain_m & RG_HEAD);
    hdr = (uint32_t)st.playing | (uint32_t)set.tempo_x10 << 1 | (uint32_t)set.brk << 13 | (b ? 1u : 0u) << 20 |
          (uint32_t)ext_active() << 21 | (uint32_t)set.pattern << 22 | (uint32_t)ui.rec << 26 |
          (uint32_t)(pat_next >= 0) << 27 | (uint32_t)(now - ui.kick_t < 90u) << 28 |
          (uint32_t)(st.bar16 >= 0 ? (st.bar16 >> 2) & 3 : 0) << 29 | (uint32_t)(st.bar16 >= 0 && !(st.bar16 & 3)) << 31;
    if (hdr != ui.last_hdr) {
        ui.last_hdr = hdr;
        ui.redraw |= RG_HEAD;
    }
    if (ui.redraw & RG_HEAD)
        draw_head(&st, b, now);
    if (ui.meter_x > 0 && now - ui.meter_drawn >= 33u) {   /* the level meter, about 30 times a second */
        draw_meter();
        ui.meter_drawn = now;
    }
    {                                    /* LOAF BREAKER: SEQ left, its grid's top goes: the waveform back */
        static uint8_t last_page;
        if (ui.page != last_page && (last_page == PG_SEQ || last_page == PG_KICK || last_page == PG_PERC ||
                                     last_page == PG_GLOBAL))   /* (and the KICK menu's picture, the drums' (24 Dec
                                          * 2026: theirs stayed on the next page until PLAY), GLOBAL's top) */
            ui.redraw |= RG_WAVE;
        last_page = ui.page;
    }
    {                                    /* (1 Dec 2026: BRK SEQ's short wave, its grid and its foot in or out: all again) */
        static uint8_t last_pl;
        uint8_t tp = (uint8_t)(PL_PAGE ? 1u : BK_PAGE ? 2u : 0u);
        if (tp != last_pl)
            ui.redraw |= RG_WAVE | RG_BLOCKS | RG_FOOT;
        last_pl = tp;
    }
    {                                    /* (24 Dec 2026: a door's page in or out, its heights its own: all again) */
        static uint8_t last_lay;
        uint8_t l = (uint8_t)(pg_on() ? 128u | pg_lay() : 0u);
        if (l != last_lay)
            ui.redraw |= RG_WAVE | RG_BLOCKS | RG_FOOT;
        last_lay = l;
    }
    {                                    /* LOAF BREAKER: the screen's rows known (rows_send) forgotten on a whole redraw
                                          * and every 2 s, whatever else drew on it then shown right again */
        static uint32_t forget_t;
        if ((ui.redraw & RG_ALL) == RG_ALL || now - forget_t >= 2000u) {
            rows_forget(0u, 240u);
            forget_t = now;
        }
    }
    ui.redraw |= (uint8_t)rain_m;        /* (0.9.87: LOAF RAIN: where the loaves were and are drawn again; after the
                                          * forgetting above, so the rows they leave alone are not sent again) */
    if (ui.shown != -1)                  /* (0.9.86, FLEXOR: "utiliser des touches noires par dessus la waveform, les eq,
                                          * ou le xsub fait un flickering bizarre": a black key's picture (or a key's, the
                                          * help) holds the strip; the page's own, asked for since (the kick's picture a
                                          * slice at a time, its live scope every 200 ms), waits until it is let go, not
                                          * drawn over it a frame in two) */
        ui.redraw &= ~(uint8_t)RG_BLOCKS;
    if (!ui.redraw)
        return;
    if (ui.redraw & RG_WAVE && pg_lay() & (LY_W44 | LY_W20) &&
        ui.shown != PAD_TAPESTOP)        /* (0.9.30: VINYL BREAK's platter over it) */
        draw_wave(&st, b);
    if (ui.redraw & RG_FX) {
        if (ui.shown >= 100)
            draw_key(ui.shown - 100, &st, now);
        else if (ui.shown >= 0)
            draw_fx(ui.shown, &st, now);
        else
            draw_help();
        ui.fx_drawn = now;
    }
    if (ui.redraw & RG_BLOCKS) {
        blk_draws++;
        if (pg_on() && pg_on()->draw) {
            pg_on()->draw(&st, now);
            ui.panel_drawn = now;
        } else if (ui.page == PG_OVL)
            draw_ovl();
        else if (ui.page == PG_TRACK || RST_ON)
            draw_track();
        else if (ui.page == PG_SEQ)
            draw_seq(&st);
        else if (IS_PERC)
            draw_perc(&st);
#if LB_BIG
        else if (ui.page == PG_KEQ)
            draw_keq();                  /* (the FM-1 never shows it: kick.c) */
#endif
        else if (ui.page == PG_GLOBAL) {
            draw_global(&st);
            ui.panel_drawn = now;
        } else if (ui.page == PG_FX) {
            draw_chain();
            ui.panel_drawn = now;
        } else if (ui.page == PG_KICK)
            draw_kick(&st);
        else if (ui.page == PG_MIX) {
            draw_mixer();
            ui.mix_drawn = now;
        } else if (ui.page == PG_HSET)
            draw_hset();                 /* (LOAF BREAKER, 0.9.2: HOME's SETTINGS) */
        else if (ui.page == PG_SPLIT)
            draw_split();                /* (0.9.71: HOME's SPLIT) */
        else if (ui.page == PG_CHAOS)
            draw_chaos();                /* (0.9.75: HOME's CHAOS) */
        else if (ui.page == PG_HOME && ui.hkick && kkv_view())
            draw_kkscroll(&st, ui.keys);   /* (19 Dec 2026: KICKS's TOP and SCROLL views, the scrolling wave) */
        else if (ui.page == PG_HOME && ui.hkick)
            draw_kkeys(&st, ui.keys);    /* (18 Dec 2026, a TEST: HOME › KICKS) */
        else if (ui.cdj)
            draw_cdj(&st);
        else
            draw_blocks(&st, ui.keys);
    }
    if (ui.redraw & RG_FOOT)
        draw_foot(&st);
    ui.redraw = 0u;
}

#include "studio.c"                      /* (the site's breaks, Studio, samples: SysEx) */

#include "host.c"                        /* (a scenario's commands, its probes) */
