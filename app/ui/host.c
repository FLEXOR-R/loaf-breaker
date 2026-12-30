/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: the simulator's alone: a scenario's commands (app_host_cmd) and what it can expect (app_expect). (Part of app.c's unity: included
 * by main.c, where this code was until 24 Dec 2026.) */

#ifdef PLAT_HOST
/* the host simulator's commands: "splash" draws the power-on screen (the device draws it before app_init; the
 * simulator never does) */
static int host_fails;
#if defined(LB_SOAK_CHECK)
int app_host_fails(void) { return host_fails + soak_report(); }
#else
int app_host_fails(void) { return host_fails; }
#endif
#if LB_KM2
static uint32_t hexv(char c) { return c >= 'a' ? (uint32_t)(c - 'a') + 10u : c >= 'A' ? (uint32_t)(c - 'A') + 10u : (uint32_t)(c - '0') & 15u; }
static uint32_t host_khash(void)         /* (every byte of the kick playing's settings, store by store: make2.c MK_ST) */
{
    uint32_t h = 2166136261u, i, j;
    for (i = 0; i < MS_N; i++)
        for (j = 0; j < MK_ST[i].n; j++)
            h = (h ^ mk_live(i)[j]) * 16777619u;
    return h;
}
#endif
void app_host_reboot(void)               /* (reboot, power, crash: the simulator restarts with its RAM as it was; the screen's state, page,
                                          * tabs, row, SEL locked, forgotten here as at a power-on: HOME, 24 Dec 2026) */
{
    memset(&ui, 0, sizeof ui);
    memset(&gl, 0, sizeof gl);           /* (28 Dec 2026: a break on its way in: the next one's length read past its end) */
    ch_run = ch_pend = bch_run = bch_pend = -1;   /* (the chains: picked again from what is saved) */
    ch_seen = -1;
    ui.drop_seen = drop_n;               /* (the render's count, not back at 0 here: seen as a drop come, P1 brought over what was saved) */
#if !LB_CUT_MOTION
    mo_show = 0u;
#endif
}
/* a scenario's commands and what it can expect, a function a file, beside the code it reads (page.h says how); the names below, older,
 * are asked last: a new one never goes into their table, where two branches' lines would read each other's value. A line under its page's
 * comment: two branches that each add one merge by themselves */
static int (*const CMD[])(const char *cmd, const char *a, const char *b) = {
    mo_cmd, pg_cmd, ed_cmd,
    /* HOME: PERFORM, KICKS, BRK SEQ */
    home_cmd,
    /* SEQ */
    sq_cmd,
    /* ENV, what every page has */
    env_cmd,
    /* EDIT: the KICK */
    kp_cmd,
#if LB_KM2
    mk_cmd,
#endif
    /* EDIT: the drums, BREAK */
#if !LB_CUT_DRUMS
    dr_cmd,
#endif
    bp_cmd,
    /* FX, LFO */
    fx_cmd, mx_cmd,
    /* HOME: SPLIT, CHAOS; ARP; GLO; the keys */
    st_cmd,
    rs_cmd,
    ky_cmd,
    hk_cmd,
    /* a new FM-1 */
    fa_cmd,
    dp2_cmd,
};
static int (*const PROBE[])(const char *name, int *v) = {
    mo_probe, pg_probe,
    /* HOME: PERFORM, KICKS, BRK SEQ */
    home_probe,
#if LB_MYK
    my_probe,
#endif
    /* SEQ */
    sq_probe,
    /* ENV, what every page has */
    env_probe,
    dp2_probe,
    /* EDIT: the KICK */
    kp_probe,
#if LB_KM2
    mk_probe,
#endif
    /* EDIT: the drums, BREAK */
#if !LB_CUT_DRUMS
    dr_probe,
#endif
    bp_probe,
    /* FX, LFO */
    fx_probe,
    /* HOME: SPLIT, CHAOS; ARP; GLO; the keys */
    st_probe,
    rs_probe,
    /* a new FM-1 */
    fa_probe,
};
static int kr_mute(uint32_t s, uint32_t j, uint32_t f)   /* kreach's: byte j of store s, MK[f]: nothing reads it as the kick is now, or it is a mark
                                          * (24 Dec 2026: 97 of them in 42 kicks turned far away, the samples the same to the bit) */
{
    const kick_layer_t *l = set.kick.l;
    const kick_lab_t *b = &klab.cur;
    uint32_t y = j / sizeof *l, k = set.kslot;
    if (s == MS_KICK && y < KICK_LAYERS) /* (a layer at 0, or whose place a mode has; SAW DEEP REESE without the SUB's TONE; its effect OFF) */
        return l[y].level < 0.005f || (y == KL_PUNCH && k2_mode(1u)) || (y == KL_CLICK && k2_mode(2u)) ||
               (y == KL_SUB && f == 1u && b->note) ||   /* (its PITCH under a NOTE: that note's, 25 Dec 2026) */
               (f == 3u && k2_mode(0u) && k2_mode(0u) < KSM_GROWL) || (y == KL_GRIT && f == 9u && b->mode == KTM_CLEAN) ||
               (j % sizeof *l > 16u && !l[y].fx) || j % sizeof *l == 24u;   /* (its effect's second knob: hidden, kpreach says it) */
    return (s == MS_LAB && j == MKO(kick_lab_t, pre)) || (s == MS_SRC && j == MKO(kick_src_t, fix)) || (s == MS_PS && f >= MK_N) ||
           (s == MS_WV && (j == MKO(kick_wv_t, rsv) || (j == MKO(kick_wv_t, tag) && !(kwv_at(k)->tag & 15u)))) ||   /* (CLASSIC: no table) */
           (f - 23u < 3u && !kx2_at(k)->tok) || (f == 27u && !k2_mode(0u)) ||
           (f - 29u < 4u && !k2_mode(1u)) || (f - 34u < 4u && !k2_mode(2u)) || (f - 83u < 3u && !set2.kps[k % KICK_MEMS].de[0]) ||
           (f - 103u < 3u && !set2.kwr[k % KICK_MEMS].type) || (f == 107u && b->mode < KTM_SPLIT) || (f - 135u < 3u && !KICK_TERROR2(&set.kick));
}
int app_host_cmd(const char *cmd, const char *a, const char *b, const char *c, const char *d)
{
    (void)a; (void)b; (void)c; (void)d;
    for (uint32_t q = 0; q < sizeof CMD / sizeof CMD[0]; q++)   /* (each file's own first, page.h) */
        if (CMD[q](cmd, a, b))
            return 1;
#if LB_KM2
    if (!strcmp(cmd, "khash")) {         /* khash keep: the kick playing as it is now, every byte of its settings; khash same:
                                          * it must be that kick again; khash other: it must not (22 Dec 2026, MOTEUR 2) */
        static uint32_t kept;
        uint32_t h = host_khash();
        int bad = !strcmp(a, "keep") ? 0 : (h == kept) != !strcmp(a, "same");
        if (!strcmp(a, "keep"))
            kept = h;
        host_fails += bad;
        printf("%s kick %s\n", bad ? "FAIL" : "  ok", a);
        return 1;
    }
#endif
    if (!strcmp(cmd, "expect_msg")) {    /* expect_msg TEXT: the message shown, its two lines as "A / B", has TEXT in it
                                          * (18 Dec 2026: KICK › MORE › LEVEL's) */
        char m[64], w[64];
        const char *t = plat_host_line;
        uint32_t n = 0u;
        while (*t == ' ' || *t == '\t')
            t++;
        t += strlen(cmd);
        while (*t == ' ')
            t++;
        while (t[n] && t[n] != '\n' && t[n] != '\r' && n + 1u < sizeof w) {
            w[n] = t[n];
            n++;
        }
        w[n] = 0;
        snprintf(m, sizeof m, "%s / %s", ui.msg[0], ui.msg[1]);
        n = strstr(m, w) != 0;
        host_fails += n ? 0 : 1;
        printf("%s message \"%s\" (wanted \"%s\")\n", n ? "  ok" : "FAIL", m, w);
        return 1;
    }
    if (!strcmp(cmd, "kab")) {           /* kab keep: what TOOLS' A/B holds and which plays, as now; kab same: it must be
                                          * that again; kab other: it must not (LEVEL's MATCH ALL leaves it as it was) */
        static uint32_t kept;
#if LB_KM2
        uint32_t h = sig_of(ab_k, sizeof ab_k) * 2u + ab_b;
#else
        uint32_t h = (sig_of(&ab_k, sizeof ab_k) ^ sig_of(ab_syn, sizeof ab_syn) * 3u ^ sig_of(&ab_lab, sizeof ab_lab) * 5u) * 2u + ab_b;
#endif
        int bad = !strcmp(a, "keep") ? 0 : (h == kept) != !strcmp(a, "same");
        if (!strcmp(a, "keep"))
            kept = h;
        host_fails += bad;
        printf("%s A/B %s\n", bad ? "FAIL" : "  ok", a);
        return 1;
    }
    if (!strcmp(cmd, "bkto")) {          /* bkto NAME: ARP's BLACK, SEL BLK or REC BLK shown, K3 turned right until the key
                                          * picked does NAME (its short name, BKF_NAME; "OWN" its own): the scenarios that
                                          * need a function on a key hold whatever the grid's order; bkto ?: what it does,
                                          * nothing turned */
        uint32_t n, f = 0u;
        int bad = pg_row() != R_KY, q = !strcmp(a, "?");
        const char *w = "-";
        for (n = 0; !bad && n < 64u; n++) {
            f = ky_raw(pg_part(), ky_j(pg_part()));
            w = f ? BKF_NAME[f - 1u] : "OWN";
            if (q || !strcmp(w, a))
                break;
            (void)page_turn(2u, 1);
        }
        bad |= n >= 64u;
        host_fails += bad;
        printf("%s key %u %s (%u turns)\n", bad ? "FAIL" : "  ok", (unsigned)ui.bk_sel + 1u, w, (unsigned)n);
        return 1;
    }
    if (!strcmp(cmd, "bkput")) {         /* bkput K NAME: black key K (1..11) does NAME (BKF_NAME), as a save has it, off the grid or
                                          * not; the layout YOURS (24 Dec 2026: MOT and the others no longer offered, still played); S3, R3:
                                          * with SEL, with REC, B3 with both (S12, S13, R12, R13: OCT-, OCT+) */
        uint32_t f, l = a[0] == 'S' ? 1u : a[0] == 'R' ? 2u : LB_BK4 && a[0] == 'B' ? 3u : 0u, k = (uint32_t)atoi(a + (l != 0u)) - 1u;
        for (f = 0; f < BKF_N && strcmp(BKF_NAME[f], b); f++)
            ;
        if (k > (l ? 12u : 10u) || f >= BKF_N) {
            host_fails++;
            printf("FAIL bkput %s %s\n", a, b);
            return 1;
        }
        bk_custom_of();
        *ky_at(l, k) = (uint8_t)(f + (l != 0u));
        dirty();
        return 1;
    }
#if defined(PLAT_HOST) && !defined(PLAT_WEB) && !LB_BIG   /* (the framing check's copy of the screen: common.c lc_fb) */
    if (!strcmp(cmd, "tutsay")) {        /* tutsay TEXT | -: what the TUTORIAL says now, "STEP LINE 1 / LINE 2"; - nothing (25 Dec 2026) */
        char t[96] = "-", w[96];
        snprintf(w, sizeof w, "%s", strstr(plat_host_line, "tutsay") + 7);
        w[strcspn(w, "\r\n")] = 0;
        if (hint_on() && tut_a)
            snprintf(t, sizeof t, "%u %s / %s", (unsigned)tut_step() + 1u, tut_a, tut_b);
        host_fails += strcmp(t, w) != 0;
        printf("%s tutsay \"%s\"%s%s\n", strcmp(t, w) ? "FAIL" : "  ok", w, strcmp(t, w) ? ", got " : "", strcmp(t, w) ? t : "");
        return 1;
    }
    if (!strcmp(cmd, "texts")) {         /* texts: from here on, the words drawn, for expect_text and expect_no_text */
        lc_txt[lc_tn = 0u] = 0;
        return 1;
    }
    if (!strcmp(cmd, "expect_text") || !strcmp(cmd, "expect_no_text")) {   /* expect_text TEXT: a text drawn on the screen
                                          * since "texts" has TEXT in it; expect_no_text TEXT: none has (24 Dec 2026) */
        char w[64];
        const char *t = strstr(plat_host_line, cmd) + strlen(cmd);
        int no = cmd[7] == 'n', hit;
        while (*t == ' ')
            t++;
        snprintf(w, sizeof w, "%s", t);
        w[strcspn(w, "\r\n")] = 0;
        hit = (strstr(lc_txt, w) != 0) != no;
        host_fails += hit ? 0 : 1;
        printf("%s text \"%s\"%s\n", hit ? "  ok" : "FAIL", w, no ? " (none wanted)" : "");
        return 1;
    }
    if (!strcmp(cmd, "tw")) {            /* tw TEXT: its width in FONT_XS, FONT_T, FONT_B (tools/words_check.py) */
        char w[96];
        snprintf(w, sizeof w, "%s", strstr(plat_host_line, "tw") + 3);
        w[strcspn(w, "\r\n")] = 0;
        printf("TW %d %d %d %s\n", (int)w_xs(w), (int)w_t(w), (int)w_b(w), w);
        return 1;
    }
    if (!strcmp(cmd, "pix")) {           /* pix keep: the picture between the tabs and what is under it (pg_top .. pg_end) as the screen
                                          * has it; pix same WHAT, pix other WHAT: the same pixels since, or not; pix lit WHAT: 200 not black; pix page
                                          * WHAT: same, but where LB_VIS gave the key held at pix keep a picture (27 Dec 2026): other */
        static uint16_t was[240 * 240];
        static uint32_t y0, y1;
        static int pic;
        char m[16] = "", w[40] = "";
        uint32_t i, n = 0u;
        sscanf(plat_host_line, " %*s %15s %39s", m, w);
        if (!strcmp(m, "keep")) {
            memcpy(was, lc_fb, sizeof was);
            y0 = pg_top(), y1 = pg_end(), pic = LB_VIS && ui.shown >= 0;
            return 1;
        }
        if (!strcmp(m, "lit")) {         /* pix lit WHAT: the picture shown isn't empty */
            for (i = pg_top() * 240u; i < pg_end() * 240u; i++)
                n += lc_fb[i] != 0u;
            host_fails += n < 200u;
            printf("%s pix lit %s: %u pixels\n", n < 200u ? "FAIL" : "  ok", w, n);
            return 1;
        }
        if (m[0] == 'p')
            m[0] = pic ? 'o' : 's';
        for (i = y0 * 240u; i < y1 * 240u; i++)
            n += was[i] != lc_fb[i];
        host_fails += (n != 0u) != (m[0] == 'o');
        printf("%s pix %s %s: %u pixels of %u apart\n", (n != 0u) != (m[0] == 'o') ? "FAIL" : "  ok", m, w, n, (y1 - y0) * 240u);
        return 1;
    }
    if (!strcmp(cmd, "expect_ink")) {    /* expect_ink X Y AMB | HI | WHITE | BLACK | LINE: that pixel of the screen is the skin's colour of that name (27 Dec
                                          * 2026); KEEP: noted, SAME: as it was noted */
        static uint16_t was;
        static const char *const N[5] = {"AMB", "HI", "WHITE", "BLACK", "LINE"};
        const uint16_t c[5] = {C_AMB, C_HI, C_WHITE, C_BLACK, C_LINE};
        char w[8] = "";
        int x = 0, y = 0, i, ok;
        uint16_t p;
        sscanf(plat_host_line, " %*s %d %d %7s", &x, &y, w);
        p = swap16(lc_fb[y % 240 * 240 + x % 240]);
        ok = !strcmp(w, "KEEP") || (!strcmp(w, "SAME") && p == was);
        for (i = 0; i < 5; i++)
            ok |= !strcmp(w, N[i]) && p == c[i];
        was = !strcmp(w, "KEEP") ? p : was;
        host_fails += !ok;
        printf("%s ink at %d,%d: %04x, wanted %s\n", ok ? "  ok" : "FAIL", x, y, p, w);
        return 1;
    }
    if (!strcmp(cmd, "expect_lum")) {    /* expect_lum X Y X2 Y2 MIN: the screen's two pixels at least MIN apart in
                                          * brightness (0..255), so that one is told from the other at a glance (24 Dec
                                          * 2026: a key's tile, its kicks and the 16ths without one, in any skin) */
        int xy[5] = { 0, 0, 0, 0, 0 }, i, l[2];
        sscanf(plat_host_line, " %*s %d %d %d %d %d", &xy[0], &xy[1], &xy[2], &xy[3], &xy[4]);
        for (i = 0; i < 2; i++) {
            uint32_t q = swap16(lc_fb[(xy[2 * i + 1] % 240) * 240 + xy[2 * i] % 240]);
            l[i] = (int)(((q >> 11) * 8u * 77u + (q >> 5 & 63u) * 4u * 150u + (q & 31u) * 8u * 29u) >> 8);
        }
        i = (l[0] > l[1] ? l[0] - l[1] : l[1] - l[0]) >= xy[4];
        host_fails += i ? 0 : 1;
        printf("%s brightness at %d,%d and %d,%d: %d and %d, wanted %d apart\n", i ? "  ok" : "FAIL", xy[0], xy[1], xy[2],
               xy[3], l[0], l[1], xy[4]);
        return 1;
    }
#endif
    if (!strcmp(cmd, "lu_step")) {       /* lu_step N: LEVEL's measure at most N slices of 128 samples a frame, 0 no limit
                                          * (the host's plat_ms stands still in a frame: else whole in one) */
        lu_hstep = (uint32_t)atoi(a);
        return 1;
    }
    if (!strcmp(cmd, "ext_tempo")) {     /* ext_tempo X10: an outside clock followed, its fit at X10 / 10 BPM now, as the
                                          * ticks' fit leaves it (the host's stamps are real time: never fitted there) */
        int32_t x = atoi(a);
        set.clk_in = set.clk_in ? set.clk_in : 1u;
        ext.i = ext.i ? ext.i : 1u;
        ext.last = plat_ms();
        ext.bpm = ext.used = (float)x * 0.1f;
        brk_tempo(ext.used);
        brk_fx_tempo(ext.used);
        set.tempo_x10 = (uint16_t)x;
        return 1;
    }
    if (!strcmp(cmd, "alien_settings")) {   /* alien_settings: the settings as another firmware of the family (CHOPPAH)
                                          * would save them over LOAF BREAKER's: its magic, its own bytes (here: the mark
                                          * not LOAF BREAKER's, the tempo 123.4); then reboot */
        static settings_t z;
        z = set;
        z.bta_on = 1u;
        z.mel_vol = 0u;
        z.tempo_x10 = 1234u;
        plat_store_save(OBJ_SETTINGS, &z, sizeof z);
        return 1;
    }
    if (!strcmp(cmd, "choppah_first")) {    /* choppah_first N: the settings alone as CHOPPAH leaves them (its size, no PX_OK at the end, its bytes past
                                          * the slices'), slices 1-8 at LEVEL 0, on an FM-1 where LOAF BREAKER never saved; N 1: as large as
                                          * LOAF BREAKER's, 2 larger; then reboot (26 Dec 2026, a player's: the break's first half silent) */
        static struct { settings_t s; uint8_t more[4]; } y;
        settings_t *const p = &y.s;
        uint32_t k, big = (uint32_t)atoi(a);
        y.s = set;
        for (k = 0; k < 8u; k++)
            p->slx[k].level = 0u;
        p->bta_on = p->mel_vol = 0u;
        p->tempo_x10 = 1234u;
        p->pxv = 0u;
        plat_store_save(OBJ_SETTINGS, &y, big > 1u ? sizeof y : big ? sizeof(settings_t) : offsetof(settings_t, skin) + 400u);
        return 1;
    }
#if LB_KM2
    if (!strcmp(cmd, "old_save")) {      /* old_save: the drums' bars 3-4 as a firmware before MOTEUR 2 SAVEs them (its part
                                          * of the object alone: the kicks' modes, the motions' new functions gone); then
                                          * reboot. old_save 1: as 1.0.1 does, without the drops' EFFECT and all that came with it; 2: as
                                          * VERSION 44 does, without what is in rotation */
        plat_store_save(OBJ_DX, &dx, atoi(a) > 1 ? offsetof(dx_t, rt) : atoi(a) ? offsetof(dx_t, dp) : DX_OLD);
        return 1;
    }
#endif
    if (!strcmp(cmd, "drop_byte")) {     /* drop_byte I V: a byte of the drop in hand as another firmware left it: 0-11 its memory (dm_put), 16 on
                                          * dx.dp's (EFFECT, LENGTH FAKE ENTRY, the bank's three, VARY's four) (31 Dec 2026) */
        const uint32_t i = (uint32_t)atoi(a);
        dm_put(steps.dm[drop_sel()]);
        *(i < 16u ? &steps.dm[drop_sel()][i % DM_N] : &dx.dp[drop_sel()][(i - 16u) % DP2_N]) = (uint8_t)atoi(b);
        dm_get(steps.dm[drop_sel()]);
        changed();
        return 1;
    }
    if (!strcmp(cmd, "save_base")) {     /* save_base N: the kept set2 as a firmware whose own breaks begin at N would have saved it (the
                                          * CUSTOMs' 7 and 6, BREAK's 8); then reboot (24 Dec 2026) */
        const uint8_t tag = set2.un_tag, base = set2.un_base;
        set2.un_tag = (uint8_t)UN_TAG;
        set2.un_base = (uint8_t)atoi(a);
        host_fails += klab_save() != 0;
        set2.un_tag = tag;
        set2.un_base = base;
        return 1;
    }
    if (!strcmp(cmd, "obj")) {           /* obj N+AT HEX: these bytes in the kept object N (OBJ_*) from its byte AT, as another firmware's
                                          * SAVE left them; obj N=LEN: its first LEN bytes alone, an older firmware's; then reboot
                                          * (24 Dec 2026, oldsave) */
        static uint8_t z[PLAT_STORE_MAX];
        uint32_t o = (uint32_t)atoi(a), at = strchr(a, '+') ? (uint32_t)atoi(strchr(a, '+') + 1) : PLAT_STORE_MAX, i;
        int n = o < OBJ_NOBJ ? plat_store_load(o, z, sizeof z) : -1;
        unsigned v;
        if (strchr(a, '=') && n >= atoi(strchr(a, '=') + 1)) {
            host_fails += plat_store_save(o, z, (uint32_t)atoi(strchr(a, '=') + 1)) != 0;
            return 1;
        }
        for (i = 0; n > 0 && at + i < (uint32_t)n && b[2u * i] && sscanf(b + 2u * i, "%2x", &v) == 1; i++)
            z[at + i] = (uint8_t)v;
        if (n <= 0 || !i || b[2u * i] || plat_store_save(o, z, (uint32_t)n)) {
            host_fails++;
            printf("FAIL obj %s\n", a);
        }
        return 1;
    }
    if (!strcmp(cmd, "objs")) {          /* objs keep: every kept object as it is now; objs same WHAT: not a byte of any has moved since, in
                                          * what both have, but PITCH (0 at every start), a SAVE's mark, WHAT'S NEW seen, AUTO GAIN's tag */
        static uint8_t was[OBJ_NOBJ][PLAT_STORE_MAX], z[PLAT_STORE_MAX];
        static int len[OBJ_NOBJ];
        static const uint16_t OWN[7][2] = {{OBJ_SETTINGS, 6}, {OBJ_SETTINGS, 156}, {OBJ_SETTINGS, 3833}, {OBJ_KLAB, 3551}, {OBJ_KLAB, 3552},
                                           {OBJ_KLAB, 3797}, {OBJ_KLAB, 3798}};
        uint32_t o, i, k, bad = 0u, seen = 0u;
        for (o = 0; o < OBJ_NOBJ; o++) {
            int n = plat_store_load(o, z, sizeof z);
            if (!strcmp(a, "keep")) {
                len[o] = n;
                memcpy(was[o], z, sizeof z);
                continue;
            }
            if (len[o] > 0 && n < len[o])
                bad++, printf("FAIL object %u: %d B, now %d\n", o, len[o], n);
            for (i = 0; n > 0 && i < (uint32_t)n && (int)i < len[o]; i++) {
                seen++;
                for (k = 0; k < 7u && (OWN[k][0] != o || OWN[k][1] != i); k++)
                    ;
                if (z[i] != was[o][i] && k == 7u && bad++ < 12u)
                    printf("FAIL object %u byte %u: %02x, now %02x\n", o, i, was[o][i], z[i]);
            }
        }
        if (strcmp(a, "keep")) {
            host_fails += (int)(bad || seen < 8000u);
            printf("%s objs same %s: %u bytes looked at, %u moved\n", bad || seen < 8000u ? "FAIL" : "  ok", b, seen, bad);
        }
        return 1;
    }
    if (!strcmp(cmd, "slx")) {           /* slx K TYPE,LEVEL: slice K's (1-16) own effect (BRK_SLX_NAME[]) and level, as 0.9.138 set them, a key
                                          * held + FX: no page of here has them (25 Dec 2026); slx K = TYPE,LEVEL: asked */
        brk_slicefx_t *f = &set.slx[((uint32_t)atoi(a) - 1u) & 15u];
        const char *q = b[0] == '=' ? c : b;
        uint32_t y = (uint32_t)atoi(q), l = strchr(q, ',') ? (uint32_t)atoi(strchr(q, ',') + 1) : 100u;
        if (b[0] == '=') {
            host_fails += f->type != y || f->level != l;
            printf("%s slice %s: type %u level %u\n", f->type != y || f->level != l ? "FAIL" : "  ok", a, f->type, f->level);
            return 1;
        }
        f->type = (uint8_t)y, f->level = (uint8_t)l;
        changed();
        return 1;
    }
    if (!strcmp(cmd, "bad_slx")) {       /* bad_slx N: the settings saved with every slice's effect type N (a byte no
                                          * page writes past BRK_SLX - 1: another firmware's, a damaged save); then reboot */
        static settings_t z;
        z = set;
        for (uint32_t k = 0; k < BRK_KEYS; k++) {
            z.slx[k].type = (uint8_t)atoi(a);
            z.slx[k].level = 100u;
        }
        plat_store_save(OBJ_SETTINGS, &z, sizeof z);
        return 1;
    }
    if (!strcmp(cmd, "ensure_play")) {   /* ensure_play: playing (tools/soak.py's end, whatever came before) */
        brk_status_t st;
        set.clk_in = 0u;                 /* (a random turn may have left it following a MIDI clock that never comes) */
        ext.i = ext.n = 0u;
        ext.run = 0u;
        brk_status(&st);
        if (!st.playing)
            transport(1, 0);
        return 1;
    }
    if (!strcmp(cmd, "ensure_stop")) {   /* ensure_stop: stopped (tools/soak_wide.py: before what only a stopped FM-1
                                          * takes, the player's breaks over SysEx, a backup restored) */
        brk_status_t st;
        brk_status(&st);
        if (st.playing)
            transport(0, 0);
        return 1;
    }
    if (!strcmp(cmd, "kick_part")) {     /* kick_part P: the KICK menu on its part P (ui/kick.c KP_PART_*: 48 LEVEL), as
                                          * EDIT from another page then SELECT and ALGORITHM bring it (tools/soak_wide.py:
                                          * from wherever the FM-1 is, the sections a round with no end to count from);
                                          * EXPERT's (BEGINNER's KICK has pages of its own): nothing in BEGINNER */
        if (!a[0])                       /* (alone: which part is shown) */
            printf("  part %u\n", (unsigned)kick_part());
        else if (!NOVICE) {
            ui.einst = 0u;
            kick_part_set((uint32_t)atoi(a));
            ui.redraw |= RG_FOOT | RG_BLOCKS | RG_WAVE;
        }
        return 1;
    }
    if (!strcmp(cmd, "splash")) {
        app_splash();
        return 1;
    }
    if (!strcmp(cmd, "go")) {            /* go TAB: the tab of that name, from anywhere, as SELECT brings it (its spaces _); go K2: SEQ on
                                          * that row (BRK1 BRK2, K1-K4, S1-S4, H1-H4, C1-C4), as ALGORITHM: for a scenario about
                                          * what is there, not about the way to it (24 Dec 2026, in place of home_pages: the
                                          * simulator's buttons and tabs are the FM-1's) */
        static const struct {
            const char *w;
            uint8_t r, p, x;             /* (its line, its part; a page of before that the line has taken in: 1 SCENE, 2 BRK CHAIN) */
        } GO[] = {{"PERFORM", R_PF, 0, 0}, {"KICKS", R_KK, 0, 0},
#if LB_MYK
            {"MY_KEYS", R_MY, 0, 0}, {"MY_SET", R_MY, 1, 0}, {"MY_PERFORM", R_MY, 2, 0},
#endif
#if LB_FX2
            {"ARP2", R_OV2, 0, 0},
#endif
            {"SPLIT", R_ST, 0, 0}, {"BRK_SEQ", R_PL, 0, 0}, {"CHAOS", R_CH, 0, 0},
                  {"PATTERN", R_SQ, 0, 1}, {"SQ_KICK", R_SQ + 1, 0, 0}, {"SQ_SNARE", R_SQ + 2, 0, 0}, {"SQ_HAT", R_SQ + 3, 0, 0}, {"SQ_CLAP", R_SQ + 4, 0, 0}, {"SQ_BREAK", R_SQ + 5, 0, 0}, {"BAR", R_SQ, 0, 0}, {"KICK_KEYS", R_KQ, 0, 0},
                  {"DROP", R_DP, 0, 0}, {"CHAIN", R_CN, 0, 0}, {"BRK_CHAIN", R_CN, 0, 2},
                  {"LEVELS", R_LV, 0, 0}, {"BRK_MIX", R_BX, 0, 0}, {"DUCK", R_DK, 0, 0}, {"CROSS", R_CR, 0, 0}, {"MASTER", R_MA, 0, 0},
                  {"MIDI", R_SY, 0, 0}, {"SETUP", R_SU, 0, 0}, {"SCREEN", R_SC, 0, 0}, {"RESET", R_RS, 0, 0},
                  {"ARP", R_OV, 0, 0}, {"BLACK", R_KY, 0, 0}, {"SEL_BLACK", R_KY, 1, 0}, {"REC_BLK", R_KY, 2, 0},
#if LB_BK4
                  {"ROW4", R_KY, 3, 0},
#endif
                  {"REC_K", R_KN, 1, 0},
                  {"ASSIGN", R_KN, 0, 0}, {"HOME_K4", R_KN, 2, 0}, {"MOTION", R_MO, 0, 0}, {"M_SET", R_MO, 1, 0}};
        uint32_t i, sl;
        for (i = 0; i < sizeof GO / sizeof GO[0] && strcmp(GO[i].w, a); i++)
            ;
        for (sl = 0; sl < NSEQL && strcmp(sl > 1u ? SEQL[sl] : sl ? "BRK2" : "BRK1", a); sl++)
            ;
        if (i < sizeof GO / sizeof GO[0]) {
            if (GO[i].r == R_CN)         /* (CHAIN: C1-C8; BRK_CHAIN: B1-B8, after them on its K1) */
                ui.chn_c = (uint8_t)((ui.chn_c & 7u) | (GO[i].x == 2u ? 8u : 0u));
            pg_go(GO[i].r, ROW[GO[i].r].first + GO[i].p);
        } else if (sl < NSEQL) {
            pg_go(R_SQ, 0u);
            ui.seq_brk = 0u;
            ui.seq_lane = (uint8_t)sl;
        } else {
            host_fails++;
            printf("FAIL go: no tab %s\n", a);
        }
        return 1;
    }
    if (!strcmp(cmd, "news")) {          /* news 0: WHAT'S NEW not seen yet, here and in the save, as an older firmware leaves it (a new
                                          * FM-1 has nothing to be told: NEWS_V from its start) */
        set2.news = (uint8_t)atoi(a);
        news_drawn = 0u;
        (void)klab_save();
        return 1;
    }
    if (!strcmp(cmd, "recmode")) {       /* recmode 0: REC MODE CLASSIC (REC records); 1 BLACK KEYS, as FLEXOR LAYOUT brings it (ARP ›
                                          * SEL BLACK K4): the simulator began on CLASSIC until 24 Dec 2026 */
        (void)rl_at(0u);
        kx2.rsv[RL_RSV] = (uint8_t)((kx2.rsv[RL_RSV] & ~1u) | (atoi(a) ? 1u : 0u));
        return 1;
    }
    if (!strcmp(cmd, "steps")) {         /* steps N: playing, the engine's count jumped on to N 16ths since PLAY (as a
                                          * clock far off does, brk_sync), the pattern begun at PLAY: a long set's late
                                          * 16ths in seconds (16 Dec 2026: the 65,536th, its count's 17th bit) */
        brk_sync((uint32_t)atoi(a), 0.0f);
        return 1;
    }
    if (!strcmp(cmd, "layout_0961")) {   /* layout_0961: the black keys as FLEXOR LAYOUT was 0.9.61-0.9.77 (R8 R16 R32 ARP
                                          * ARP(RISE) TRI X4 X2 SUB DST KIL, no SEL layer, REC records), as CUSTOM: the
                                          * scenarios written on it */
        static const uint8_t L[11] = {PAD_ROLL8, PAD_ROLL16, PAD_ROLL32, BKF_ARP, BKF_ARP, BKF_TRI, BKF_X4, BKF_X2,
                                      BKF_SUB, BKF_DST, BKF_KIL};
        uint32_t j;
        for (j = 0; j < 11u; j++)
            set.bkeys.bk[2u + j] = L[j];
        set.bkeys.bk[1] = BKP_CUSTOM;
        memset(kx2.selk, 0, sizeof kx2.selk);
        return 1;
    }
    if (!strcmp(cmd, "bklay")) {         /* bklay N: LAYOUT as a save has it (0 CHOPPAH, off the wheel) */
        set.bkeys.bk[1] = (uint8_t)atoi(a);
        return 1;
    }
    if (!strcmp(cmd, "layout_0953")) {   /* layout_0953: the black keys as FLEXOR LAYOUT was 0.9.53-0.9.57 (R8 R16 R32 VNL
                                          * GAT FLT ARP ARP KIL DST SUB), as CUSTOM: the scenarios written on it */
        static const uint8_t L[11] = {PAD_ROLL8, PAD_ROLL16, PAD_ROLL32, PAD_TAPESTOP, PAD_GATE, PAD_FILTER, BKF_ARP,
                                      BKF_ARP, BKF_KIL, BKF_DST, BKF_SUB};
        uint32_t j;
        for (j = 0; j < 11u; j++)
            set.bkeys.bk[2u + j] = L[j];
        set.bkeys.bk[1] = BKP_CUSTOM;
        set.rsv2[0] = 0u;                /* (the ARP keys: ovl_pad's effect, as then) */
        return 1;
    }
    if (!strcmp(cmd, "kick_sub_decay")) {   /* kick_sub_decay MS: the SUB layer's decay to that (the knob's 2 % steps miss
                                          * some: tools' pictures) */
        float lo = 0.0f, hi = 1.0f, want = (float)atoi(a);
        int n;
        for (n = 0; n < 24; n++) {
            float m = (lo + hi) * 0.5f;
            if (kick_decay_ms(KL_SUB, m) < want)
                lo = m;
            else
                hi = m;
        }
        set.kick.l[KL_SUB].decay = lo;
        settings_apply();
        printf("  kick SUB decay %d ms\n", (int)(kick_decay_ms(KL_SUB, lo) + 0.5f));
        return 1;
    }
    if (!strcmp(cmd, "kdump")) {         /* kdump FILE: the kick selected, every part of the KICK menu, each knob's name and
                                          * value as the screen shows them (2 Dec 2026: FLEXOR's backup read, his kicks
                                          * described); appended to FILE */
        FILE *f = fopen(a, "a");
        uint32_t p;
        if (!f)
            return 1;
        fprintf(f, "== KICK %u (preset %u) DST %s DRV %s SUB FX %s XSB %s PEQ %s\n", ks_now() + 1u,
                (unsigned)kpre_mem(set.kslot), terror_off ? "OFF" : "on", drive_off ? "OFF" : "on",
                subfx_off ? "OFF" : "on", kpx_now()->xoff & 1u ? "MUTED" : "on",
                kpx_now()->xoff & 2u ? "FLAT" : "on");
        if (kpx_now()->xo)
            fprintf(f, "   X FREQ kept: %u HZ\n", 40u + 5u * (kpx_now()->xo - 1u));
#if LB_KM3
        {                                /* (27 Dec 2026: the second round's four bytes, said until a page has them) */
            const kick_src_t *s = k2_cur();
            if (s->evo | s->lch | s->tmp | s->mov)
                fprintf(f, "   evo=%u lch=%u tmp=%u mov=%u\n", s->evo, s->lch, s->tmp, s->mov);
        }
#endif
        for (p = 0; p < KPARTS; p++) {
            pos_t c;
            uint8_t o[32];
            int i;
            if (!ed_enter(&c, 0u, p)) {
                ed_leave(&c);
                continue;
            }
            fprintf(f, "part %2u page %u:", p, ui.page == PG_KICK ? (unsigned)ui.kpage : 100u + ui.page);
            for (i = 0; i < 4; i++) {
                memset(o, 0, sizeof o);
                ed_knob(0u, i, o);
                if (o[0])
                    fprintf(f, "  %.12s=%.16s", (const char *)o, (const char *)o + 12);
            }
            fprintf(f, "\n");
            ed_leave(&c);
        }
        fclose(f);
        return 1;
    }
#if LB_KM2
    if (!strcmp(cmd, "mkdump")) {        /* mkdump: the kick selected as MAKE's two halves, every setting that is something: its
                                          * id (make2.c MKB_*, MKD_*) and its value (tools/make_kicks.py --halves reads it) */
        uint32_t f;
        for (f = 0; f < MK_N; f++) {
            uint8_t *d = mk_live(MK[f].st & 15u) + MK[f].off;
            int32_t v0 = MK[f].st & MK_MID ? 50 : 0, v1 = MK[f].st & MK_F ? (int32_t)(*(float *)(void *)d * 100.0f + 0.5f)
                       : f == MKD_WTAG ? *d : (int8_t)*d;
            if (v1 != v0)
                printf("  mk %u %d\n", (unsigned)f, (int)v1);
        }
        printf("  mk end\n");
        return 1;
    }
    if (!strcmp(cmd, "kbytes")) {        /* kbytes: the kick selected whole, every byte ("kb I AT HEX": store I, 24 bytes a line
                                          * at the most; its FX section and its switches last); kbytes I AT HEX: put back, heard at once */
        uint32_t i, j, k = ks_now(), one = a[0] >= '0' && a[0] <= '9';
        kfx_put(k);
        for (i = one ? (uint32_t)atoi(a) : 0u; i < (one ? (uint32_t)atoi(a) + 1u : MS_N + 2u) && i < MS_N + 2u; i++) {
            uint8_t *l = i < MS_N ? mk_live(i) : i == MS_N ? (uint8_t *)&kfxm.k[k] : &set.selk_hi;
            uint32_t n = i < MS_N ? MK_ST[i].n : i == MS_N ? (uint32_t)sizeof kfxm.k[0] : 1u;
            if (one)
                for (j = 0; (uint32_t)atoi(b) + j < n && c[2u * j] && c[2u * j + 1u]; j++)
                    l[(uint32_t)atoi(b) + j] = (uint8_t)(hexv(c[2u * j]) << 4 | hexv(c[2u * j + 1u]));
            else
                for (j = 0; j < n; j++) {
                    if (j % 24u == 0u)
                        printf("%s  kb %u %u ", j ? "\n" : "", (unsigned)i, (unsigned)j);
                    printf("%02x%s", l[j], j + 1u == n ? "\n" : "");
                }
        }
        if (one) {
            if ((uint32_t)atoi(a) == MS_N) {   /* (its FX; the KICK EQ as its own store has it, not the pack's 16 bits) */
                float q[8];
                memcpy(q, set.keq, sizeof q);
                kfx_get(k);
                memcpy(set.keq, q, sizeof q);
            }
            mk_forget(set.kslot);
            changed_kick();
            changed_fx();
        }
        return 1;
    }
    if (!strcmp(cmd, "kreach")) {        /* kreach [ALL]: every byte of the kick in hand that isn't at its nothing (mkput none's) is moved by a card of its
                                          * pages or of MORE, turned a detent one way or the other, or is one nothing reads as the kick is now (kr_mute).
                                          * Any other: FAIL, said by its store (make2.c MK_ST), its place there and its number (MK[]); ALL: the others too */
        static __typeof__(ui) u;
        static uint8_t kp[MS_N][160], mv[MS_N][160];
        uint32_t s, j, i, b, k, n, bad = 0u, tot = 0u, w[3] = {kq_b[0], kq_b[1], me_band}, mr = mr_at;
        int32_t d;
        u = ui;
        memset(mv, 0, sizeof mv);
        for (s = 0; s < MS_N; s++)
            memcpy(kp[s], mk_live(s), MK_ST[s].n);
        for (i = 0; i < KD_N; i++)
            for (b = 0; b < (i == KD_PRE ? 3u : i == KD_MID || i == KD_EQ ? 4u : i == KD_MORE ? (uint32_t)MR_N : 1u); b++)
                for (k = 0; k < 4u && kp_here(i); k++)
                    for (d = -1; d <= 1; d += 2) {
                        kq_b[0] = kq_b[1] = me_band = (uint8_t)b;
                        mr_at = i == KD_MORE ? (uint8_t)b : mr_at;
                        if ((i == KD_MORE && (!k || mr_dead(b))) || i == KD_MAKE || (i == KD_SOUND && !k) || !kp_name(i, k))
                            continue;    /* (PRESET, MAKE: wheels over the whole kick) */
                        kp_turn(i, k, d);
                        for (s = 0; s < MS_N; s++) {
                            for (j = 0; j < MK_ST[s].n; j++)
                                mv[s][j] |= mk_live(s)[j] != kp[s][j];
                            memcpy(mk_live(s), kp[s], MK_ST[s].n);
                        }
                    }
        for (s = 0; s < MS_N; s++)
            for (j = 0; j < MK_ST[s].n; j += n) {
                uint32_t f, m = 0u, any = 0u;
                float v;
                n = s == MS_KEQ || (s == MS_KICK && !(j < sizeof(kick_layer_t) * KICK_LAYERS && j % sizeof(kick_layer_t) - 16u < 4u)) ? 4u : 1u;
                for (f = 0; f < MK_N && !((MK[f].st & 15u) == s && MK[f].off == j); f++)
                    ;
                for (i = 0; i < n; i++)
                    any |= kp[s][j + i], m |= mv[s][j + i];
                v = n == 4u ? *(float *)(void *)(kp[s] + j) : (float)(int8_t)kp[s][j];
                if (f < MK_N && (MK[f].st & MK_MID))
                    any = v != (n == 4u ? 0.5f : 50.0f);
                if (!any || (!m && kr_mute(s, j, f)))
                    continue;
                tot++;
                bad += !m;
                if (!m || a[0] == 'A')
                    printf("  kr %u.%u mk %d = %.3f%s\n", (unsigned)s, (unsigned)j, f < MK_N ? (int)f : -1, (double)v, m ? "" : "  NO CARD");
            }
        kq_b[0] = (uint8_t)w[0], kq_b[1] = (uint8_t)w[1], me_band = (uint8_t)w[2], mr_at = (uint8_t)mr;
        ui = u;
        changed_kick();
        printf("%s kreach: KICK %u, %u settings%s\n", bad ? "FAIL" : "  ok", (unsigned)(ks_now() + 1u), (unsigned)tot, bad ? ", some no card moves" : "");
        host_fails += (int)bad;
        return 1;
    }
    if (!strcmp(cmd, "mkput")) {         /* mkput ID VALUE: one of mkdump's settings back on the kick selected; mkput none:
                                          * every one of them at nothing first (a kick given whole: none, then each) */
        uint32_t f = (uint32_t)atoi(a), i, none = a[0] == 'n';
        for (i = none ? 0u : f; i < (none ? (uint32_t)MK_N : f + 1u) && i < MK_N; i++) {
            uint8_t *d = mk_live(MK[i].st & 15u) + MK[i].off;
            int32_t v = none ? (MK[i].st & MK_MID ? 50 : 0) : atoi(b);
            if (MK[i].st & MK_F)
                *(float *)(void *)d = (float)v * 0.01f;
            else
                *d = (uint8_t)v;
        }
        mk_forget(set.kslot);
        changed_kick();
        changed_fx();
        return 1;
    }
#endif
    if (!strcmp(cmd, "kset")) {          /* kset NAME VALUE: one of the kick's settings exactly as its knob shows it (the
                                          * listening pages of kicks FLEXOR makes presets from): disto, disto2 0..100;
                                          * dtype 0..8 (FOLD ..); sw.dst, sw.drv, sw.xsb, sw.peq 1 heard / 0 off (the black keys' switches); drive, grit, punch, click, sub (levels) %; subdrv %
                                          * (0: the SUB's effect off); tdrive (TAIL +'s DRIVE) 0..100; tmode 0 CLASSIC,
                                          * 1 CLEAN, 2 SPLIT, 3 DIRTY; tamt their setting 0..100; eqlow, eqmid, eqhigh
                                          * dB; drop, dshape, hold -50..50; dtime MS */
        kick_t *k = &set.kick;
        float v = strtof(b, 0);
        int32_t n = atoi(b);
        if (!strcmp(a, "sw.dst") || !strcmp(a, "sw.drv"))   /* (the DST / DRV switches: 1 heard, 0 off; 2 Dec 2026) */
            set.selk_hi = (uint8_t)((set.selk_hi & ~(a[4] == 's' ? 16u : 32u)) | (n ? 0u : a[4] == 's' ? 16u : 32u));
        else if (!strncmp(a, "sw.", 3) && a[3] && !a[3 + strspn(a + 3, "abcdefghijklmnopqrstuvwxyz+")] &&
                 strcmp(a, "sw.xsb") && strcmp(a, "sw.peq")) {   /* (4 Dec 2026: sw.hrm scr sck d+ wrk mbd den pnc grt clk) */
            static const char *const SWN[12] = {"hrm", "scr", "sck", "d+", "wrk", "mbd", "den", "pnc", "grt", "clk", "meq", "mod"};
            static const uint8_t SWB[12] = {KO_HRM, KO_SCR, KO_SCK, KO_DPL, KO_WRK, KO_MBD, KO2_DEN, KO2_PNC, KO2_GRT, KO2_CLK,
                                            KO2_MEQ, KO2_MOD};
            kick_px_t *x = kpx_now();
            uint32_t j;
            for (j = 0; j < 12u; j++)
                if (!strcmp(a + 3, SWN[j])) {
                    uint8_t *f = j >= 6u ? &x->xoff2 : &x->xoff;
                    *f = (uint8_t)((*f & ~SWB[j]) | (n ? 0u : SWB[j]));
                }
        } else if (!strcmp(a, "sw.xsb") || !strcmp(a, "sw.peq")) {   /* (XSB / PEQ: 1 heard, 0 off) */
            kick_px_t *x = kpx_now();
            uint8_t m = a[3] == 'x' ? 1u : 2u;
            x->xoff = (uint8_t)((x->xoff & ~m) | (n ? 0u : m));
        } else if (!strncmp(a, "wv.", 3)) {   /* (9 Dec 2026: DISTO's wavetable, wv.pos 0..80, wv.table 0..3, wv.scan
                                          * -70..70; D+ DRIVE is t.drive) */
            if (a[3] == 'p')
                dt_set(dt_table(), (uint32_t)clamp(n, 0, KICK_WV_POS));
            else if (a[3] == 't')
                dt_set((uint32_t)clamp(n, 0, (int32_t)KICK_WT_TABLES - 1), dt_pos());
            else {
                dt_set(dt_table(), dt_pos());
                kwv_now()->scan = (int8_t)clamp(n, -70, 70);
            }
#if LB_KM2
        } else if (!strcmp(a, "crk")) {        /* (22 Dec 2026: the CRACK key as pressed, its AMOUNT; 0 off) */
            k2_crk = (uint8_t)c100(n);
            changed_kick();
        } else if (!strncmp(a, "src.", 4)) {   /* (22 Dec 2026, MOTEUR 2: src.sub|punch|hit N; src.col, src.p0..3, src.h0..3,
                                          * src.sc0..2, src.last|roll|air 0..100; src.dark -100..100; src.fix) */
            kick_src_t *m = k2_now();
            if (!strcmp(a, "src.sub")) m->sub = (uint8_t)n;
            else if (!strcmp(a, "src.punch")) m->punch = (uint8_t)n;
            else if (!strcmp(a, "src.hit")) m->hit = (uint8_t)n;
            else if (!strncmp(a, "src.sc", 6) && a[6] >= '0' && a[6] <= '2') m->sc[a[6] - '0'] = (uint8_t)c100(n);
            else if (!strcmp(a, "src.last")) m->last = (uint8_t)c100(n);
            else if (!strcmp(a, "src.roll")) m->roll = (uint8_t)c100(n);
            else if (!strcmp(a, "src.air")) m->air = (uint8_t)c100(n);
            else if (!strcmp(a, "src.dark")) m->dark = (int8_t)clamp(n, -100, 100);
            else if (!strcmp(a, "src.fix")) m->fix = (uint8_t)n;
            else if (!strcmp(a, "src.col")) m->col = (uint8_t)c100(n);
#if LB_KM3                                /* (27 Dec 2026: src.evo, src.lch, src.tmp, src.mov, the byte as it is, -128..255) */
            else if (!strcmp(a, "src.evo")) m->evo = (uint8_t)n;
            else if (!strcmp(a, "src.lch")) m->lch = (uint8_t)n;
            else if (!strcmp(a, "src.tmp")) m->tmp = (uint8_t)n;
            else if (!strcmp(a, "src.mov")) m->mov = (uint8_t)n;
#endif
            else (a[4] == 'p' ? m->p : m->h)[a[5] & 3] = (uint8_t)c100(n);
        } else if (!strncmp(a, "make.", 5)) {  /* (MAKE's K1, K2, K4 at place N: make.base, make.dirt, make.dice) */
            uint32_t id = a[5] == 'b' ? K2_BASE : a[6] == 'i' && a[7] == 'r' ? K2_DIRT : K2_DICE;
            int32_t g, c;
            for (g = 0; g < 1000 && (c = !mk_here() ? 0 : (int32_t)(id == K2_DICE ? mk_here()->dice : mk_here()->half[id - K2_BASE])) != n; g++)
                mk_turn(id, c < n ? 1 : -1);
#endif
#if LB_KEQ_TY
        } else if (!strncmp(a, "me.t", 4) && a[4] >= '0' && a[4] <= '3') {   /* (27 Dec 2026: me.tN what band N of the MID EQ is, 0 BELL 1 CLIP 2 PHASE) */
            kick_me_t *m = kme_at(set.kslot);
            uint32_t j = 2u * (uint32_t)(a[4] - '0');
            m->ty = (uint8_t)((m->ty & ~(3u << j)) | (uint32_t)(n & 3) << j);
#endif
        } else if (!strncmp(a, "me.", 3) && a[3] && (a[3] == 'p' || a[3] == 'c' || a[3] == 'o' ||
                                                      (a[4] >= '0' && a[4] <= '3'))) {   /* (19 Dec 2026: the MID EQ's
                                          * me.gN / me.fN / me.qN, GLUE's me.push / me.clip / me.out; the raw values) */
            kick_me_t *m = kme_now();
            uint32_t j = (uint32_t)(a[4] - '0') & 3u;
            if (a[3] == 'g')
                m->g[j] = (int8_t)clamp(n, -KICK_ME_DB, KICK_ME_DB);
            else if (a[3] == 'f')
                m->f[j] = (int8_t)clamp(n, -36, 36);
            else if (a[3] == 'q')
                m->q[j] = (int8_t)clamp(n, KICK_EQ_QLO, 16);
            else if (a[3] == 'p')
                m->push = (uint8_t)clamp(n, 0, 36);
            else if (a[3] == 'c')
                m->clip = (uint8_t)clamp(n, 0, KICK_GL_N - 1);
            else
                m->out = (int8_t)clamp(n, -24, 12);
        } else if (!strncmp(a, "wr.", 3)) {   /* (2 Dec 2026: WRECK, wr.type 0..8, wr.amt / wr.tone / wr.mix 0..100) */
            kick_wr_t *w = &set2.kwr[ks_now()];
            uint8_t *f = a[3] == 't' && a[4] == 'y' ? &w->type : a[3] == 'a' ? &w->amt : a[3] == 't' ? &w->tone : &w->mix;
            *f = (uint8_t)clamp(n, 0, f == &w->type ? KICK_WR_N - 1 : 100);
        } else if (!strncmp(a, "ps.", 3) && a[3] && a[4] >= '0' && a[4] <= '3') {   /* (2 Dec 2026: ps.qN the KICK EQ
                                          * shelves' Q (0 LOW, 1 HIGH), ps.hN HARMONICS, ps.eN DRIVE
                                          * ENV (MODE DEPTH TIME TARGET); the raw values) */
            kick_ps_t *x = &set2.kps[ks_now()];
            uint32_t j = (uint32_t)(a[4] - '0');
            if (a[3] == 'q' && j < 2u)
                x->keq_q[j] = (int8_t)clamp(n, -8, 12);
            else if (a[3] == 'h')
                x->hm[j] = (int8_t)clamp(n, -100, 100);
            else if (a[3] == 'e')
                x->de[j] = (uint8_t)clamp(n, 0, j == 0u ? KICK_DE_MODES - 1 : j == 3u ? 2 : 100);
        } else if (!strcmp(a, "disto"))
            KICK_TERROR(k) = (uint8_t)c100(n);
        else if (!strcmp(a, "disto2"))
            KICK_TERROR2(k) = (uint8_t)c100(n);
        else if (!strcmp(a, "dtype")) {  /* (D+ TYPE as an older save holds it: CLASSIC's curve n, untagged) */
            KICK_T_TYPE(k) = (uint8_t)clamp(n, 0, (int32_t)KICK_T_TYPES - 1);
            memset(kwv_now(), 0, sizeof(kick_wv_t));
        }
        else if (!strcmp(a, "drive"))
            k->intensity = v * 0.01f;
        else if (!strcmp(a, "sub") || !strcmp(a, "punch") || !strcmp(a, "grit") || !strcmp(a, "click"))
            k->l[!strcmp(a, "sub") ? KL_SUB : !strcmp(a, "punch") ? KL_PUNCH : !strcmp(a, "grit") ? KL_GRIT : KL_CLICK]
                .level = v * 0.01f;
        else if (!strcmp(a, "subdrv")) {
            kick_layer_t *s = &k->l[KL_SUB];
            s->fx = n > 0 ? KFX_DRIVE : KFX_OFF;
            s->fa = v * 0.01f;
            if (n > 0 && s->wet < 0.05f)
                s->wet = 1.0f;
        } else if (!strcmp(a, "tdrive"))
            klab.cur.drive = (uint8_t)c100(n);
        else if (!strcmp(a, "tmode"))
            klab.cur.mode = (uint8_t)clamp(n, 0, (int32_t)KTM_N - 1);
        else if (!strcmp(a, "tamt"))     /* (0.9.71: SPLIT's time, DIRTY's rise, 0..100) */
            klab.cur.amt = (uint8_t)c100(n);
        else if (!strcmp(a, "eqlow") || !strcmp(a, "eqmid") || !strcmp(a, "eqhigh"))
            set.keq[!strcmp(a, "eqlow") ? 0 : !strcmp(a, "eqmid") ? 1 : 2] = 0.5f + v / 24.0f;
        else if (!strcmp(a, "drop") || !strcmp(a, "dshape") || !strcmp(a, "hold"))
            set.ksyn[!strcmp(a, "drop") ? KS_DROP : !strcmp(a, "dshape") ? KS_SHAPE : KS_HOLD] = (int8_t)clamp(n, -50, 50);
        else if (!strcmp(a, "dtime")) {  /* (ks_text: 120 ms x 2^(v x 0.04)) */
            int32_t j, best = 0;
            for (j = -50; j <= 50; j++)
                if (brk_absf(120.0f * brk_exp2f_c((float)j * 0.04f) - v) <
                    brk_absf(120.0f * brk_exp2f_c((float)best * 0.04f) - v))
                    best = j;
            set.ksyn[KS_TIME] = (int8_t)best;
        } else if (strchr(a, '.')) {     /* (raw, the listening pages' presets: LAYER.level|pitch|decay|tone|fa|fb|wet
                                          * 0..1 and LAYER.fx 0..4 (sub punch grit click); syn.drop .. syn.tune -50..50;
                                          * lab.note|curve|end|filt|ftime 0..; t.sub|fizz|sus|drive|screech|tail,
                                          * t2.sub|scream|push as the knobs' numbers) */
            static const char *const LN[] = {"sub", "punch", "grit", "click"};
            static const char *const SN[] = {"drop", "time", "shape", "hold", "rumble", "rtime", "asym", "tune"};
            const char *f = strchr(a, '.') + 1;
            uint32_t j, ok = 0;
            for (j = 0; j < 4u; j++)
                if (!strncmp(a, LN[j], strlen(LN[j])) && a[strlen(LN[j])] == '.') {
                    kick_layer_t *l = &k->l[j];
                    ok = 1u;
                    if (!strcmp(f, "level")) l->level = v;
                    else if (!strcmp(f, "pitch")) l->pitch = v;
                    else if (!strcmp(f, "decay")) l->decay = v;
                    else if (!strcmp(f, "tone")) l->tone = v;
                    else if (!strcmp(f, "fa")) l->fa = v;
                    else if (!strcmp(f, "fb")) l->fb = v;
                    else if (!strcmp(f, "wet")) l->wet = v;
                    else if (!strcmp(f, "fx")) l->fx = (uint8_t)clamp(n, 0, KICK_FX - 1);
                    else ok = 0;
                }
            if (!strncmp(a, "syn.", 4))
                for (j = 0; j < KS_N; j++)
                    if (!strcmp(f, SN[j]))
                        set.ksyn[j] = (int8_t)clamp(n, -50, 50), ok = 1u;
            if (!strncmp(a, "lab.", 4)) {
                uint8_t *p = !strcmp(f, "note") ? &klab.cur.note : !strcmp(f, "curve") ? &klab.cur.curve :
                             !strcmp(f, "end") ? &klab.cur.end : !strcmp(f, "filt") ? &klab.cur.filt :
                             !strcmp(f, "ftime") ? &klab.cur.ftime : 0;
                if (p)
                    *p = (uint8_t)c100(n), ok = 1u;
            }
            if (!strncmp(a, "t.", 2) || !strncmp(a, "t2.", 3)) {
                uint8_t *p = !strcmp(a, "t.sub") ? &KICK_T_SUB(k) : !strcmp(a, "t.fizz") ? &KICK_T_FIZZ(k) :
                             !strcmp(a, "t.sus") ? &KICK_T_SUS(k) : !strcmp(a, "t.drive") ? &KICK_T_DRIVE(k) :
                             !strcmp(a, "t.screech") ? &KICK_T_SCREECH(k) : !strcmp(a, "t.tail") ? &KICK_T_TAIL(k) :
                             !strcmp(a, "t2.sub") ? &KICK_T2_SUB(k) : !strcmp(a, "t2.scream") ? &KICK_T2_SCREAM(k) :
                             !strcmp(a, "t2.push") ? &KICK_T2_PUSH(k) : 0;
                if (p)
                    *p = (uint8_t)(int8_t)clamp(n, -50, 100), ok = 1u;
            }
            if (!strncmp(a, "px.", 3)) { /* (0.9.82: the PRE EQ and SUB SPLIT raw, kick.h kick_px_t: px.low|mid|high dB,
                                          * px.lof|midf|hif semitones, px.q (MID's), px.ql, px.qh (0.9.87), px.xo 0..53, px.sg, px.sdrv, px.sdec) */
                kick_px_t *x = kpx_now();
                ok = 1u;
                if (!strcmp(f, "low") || !strcmp(f, "mid") || !strcmp(f, "high"))
                    x->eq_g[f[0] == 'l' ? 0 : f[0] == 'm' ? 1 : 2] = (int8_t)clamp(n, -KICK_PX_DB, KICK_PX_DB);
                else if (!strcmp(f, "lof") || !strcmp(f, "midf") || !strcmp(f, "hif"))
                    x->eq_f[f[0] == 'l' ? 0 : f[0] == 'm' ? 1 : 2] = (int8_t)clamp(n, KPX_FLO[f[0] == 'l' ? 0 : f[0] == 'm' ? 1 : 2], KPX_FHI[f[0] == 'l' ? 0 : f[0] == 'm' ? 1 : 2]);
                else if (!strcmp(f, "q")) x->eq_q = (int8_t)clamp(n, KICK_EQ_QLO, 12);
                else if (!strcmp(f, "ql") || !strcmp(f, "qh")) x->eq_qe[f[1] == 'h'] = (int8_t)clamp(n, KICK_EQ_QLO, 12);
                else if (!strcmp(f, "xo")) x->xo = (uint8_t)clamp(n, 0, (int32_t)KICK_XO_N);
                else if (!strcmp(f, "sg")) x->sg = (int8_t)clamp(n, -50, 50);
                else if (!strcmp(f, "sdrv")) x->sdrv = (uint8_t)c100(n);
                else if (!strcmp(f, "sdec")) x->sdec = (uint8_t)c100(n);
                else ok = 0;
            }
            if (!ok) {
                printf("  kset: no setting %s\n", a);
                host_fails++;
                return 1;
            }
        } else if (!strcmp(a, "csub"))
            set.csub = (uint8_t)c100(n);
        else {
            printf("  kset: no setting %s\n", a);
            host_fails++;
            return 1;
        }
        settings_apply();
        printf("  kick %s %s\n", a, b);
        return 1;
    }
    if (!strcmp(cmd, "scope_dump")) {    /* scope_dump FILE: the CDJ view's ring (r g b peak a column), the newest's
                                          * index, the step and its phase now (tools: PRESS PLAY's picture) */
        FILE *f = fopen(a, "w");
        brk_status_t st;
        uint32_t i, w = scope_w;
        brk_status(&st);
        if (f) {
            fprintf(f, "%u %d %d\n", (unsigned)w, (int)st.bar16, (int)(st.phase * 1000.0f));
            for (i = 0; i < SCOPE_N; i++)
                fprintf(f, "%u %u %u %u\n", scope[i][0], scope[i][1], scope[i][2], scope[i][3]);
            fclose(f);
        }
        return 1;
    }
    if (!strcmp(cmd, "expect_bpm")) {    /* expect_bpm LO HI (whole BPM): the tempo the engine plays at */
        int32_t x100 = (int32_t)(brk_get_tempo() * 100.0f + 0.5f), bad = x100 < atoi(a) * 100 || x100 > atoi(b) * 100;
        host_fails += bad ? 1 : 0;
        printf("%s tempo %d.%02d BPM (%s..%s)\n", bad ? "FAIL" : "  ok", (int)(x100 / 100), (int)(x100 % 100), a, b);
        return 1;
    }
    return 0;
}
/* the scenarios' checks of the UI's state (expect WHAT VALUE) */
#define V_NONE (-2147483647 - 1)
int app_expect(const char *what, int *got)
{
    for (uint32_t q = 0; q < sizeof PROBE / sizeof PROBE[0]; q++)   /* (each file's own first, page.h; the table below last) */
        if (PROBE[q](what, got))
            return 1;
#if LB_AG                                 /* (23 Dec 2026: LEVEL's AUTO GAIN: the kick's reading (half dBs, 81 0 dB; 0 none),
                                          * to be heard as it plays, heard in silence, THIS KICK, its TRIM; AUTO GAIN; the
                                          * kick heard in silence + 1; the gains as posted (hundredths of dB); the next kick
                                          * to hear (20 none); the kick's bus silent; the gains at work in the render) */
    {
        static const char *const A[] = {"agread", "agold", "agsil", "agown", "klutrim", "agm", "agroll", "aggain", "agrest",
                                        "agnext", "aghush", "agon"};
        const kick_ps_t *ps = ag_ps(set.kslot);
        const int v[] = {ps->old[3] & 127, ps->old[3] >> 7, ps->old[5], (int)ag_own(), (int)lu_trim(), (int)ag_mode(), ag.roll,
                         (int)floorf(602.06f * brk_log2f_c(ag_kick) + 0.5f),
                         (int)floorf(602.06f * brk_log2f_c(ag_rest) + 0.5f), (int)ag_next(), ag_hush, (int)brk_fx_even_on()};
        uint32_t i;
        for (i = 0; i < sizeof v / sizeof v[0]; i++)
            if (!strcmp(what, A[i])) {
                *got = v[i];
                return 1;
            }
    }
#endif
    if (what[0] == 'l' && what[1] && what[2] == '_') {   /* (lb_REC: that button's light on now, 0 or 1; ln_REC: how many times it has
                                          * changed since the last look; a button by its name) */
        static const char *const BN[NB] = {[B_FX] = "FX", [B_SEL] = "SEL", [B_ENV] = "ENV", [B_LFO] = "LFO", [B_EDIT] = "EDIT",
                                           [B_GLO] = "GLO", [B_HOME] = "HOME", [B_SAVE] = "SAVE", [B_ARP] = "ARP", [B_SEQ] = "SEQ",
                                           [B_PLAY] = "PLAY", [B_REC] = "REC", [B_OCTDN] = "OCT-", [B_OCTUP] = "OCT+"};
        static uint32_t seen[NB];
        uint32_t b;
        for (b = 0; b < NB; b++)
            if (!strcmp(what + 3, BN[b])) {
                *got = what[1] == 'b' ? (int)(lt_lb >> b & 1u) : (int)(lt_chg[b] - seen[b]);
                seen[b] = what[1] == 'b' ? seen[b] : lt_chg[b];
                return 1;
            }
        return 0;
    }
    if (!strcmp(what, "fxmute"))
        return *got = fx_mute, 1;
#if LB_FX2
    if (!strcmp(what, "keepg"))          /* (28 Dec 2026: how much of what is heard is a live effect's on the echo's line, REPEAT .. ECHO OUT, %) */
        return *got = (int)(keep_share() * 100.0f + 0.5f), 1;
    if (!strcmp(what, "ov_heard"))       /* (27 Dec 2026: the ARP effects heard, a bit each: the lights, the tiles; ovl_on, arp_bits: those pressed) */
        return *got = (int)ov_heard(), 1;
#endif
    if (!strcmp(what, "kdo"))            /* (29 Dec 2026: the break's black keys take the drums too) */
        return *got = (int)kd_opt(), 1;
    if (!strcmp(what, "rollrole")) {     /* (29 Dec 2026: the hit the roll repeats: 0 a kick, 1 a snare, 2 a hat, 3 another; -1 no roll) */
        const brk_break_t *b = brk_get_break();
        brk_status_t st;
        brk_status(&st);
        for (*got = -1; b && st.roll_slice >= 0 && *got < 3;)
            if (b->roles[st.roll_slice] >> ++*got & 1u)
                break;
        return 1;
    }
    static const char *const W[] = {"page", "gpage", "kpage", "seq_lane", "fx_focus", "fx_on", "lane_kick",
                                    "lane_hat", "pattern", "brk", "brk_next", "help", "drums_chain", "lobo",
                                    "ovl_on", "ovl_last", "ovl_latch", "roll_pitch_x10", "demo", "fx_page",
                                    "mb_solo", "mb_thr_low", "mb_slot2_thr_low", "trk_on", "trk_pos", "fx_p1", "kfx_fa", "kfx", "knotes", "comp", "knfn", "half_on", "intensity", "kpage", "t_type", "t_screech", "drop_style", "selk1", "selk3_fn", "khits", "trk_cur", "trk_it", "fx_type", "mb_kick", "mb_pre", "fill", "kbass1", "accel", "trk_from", "arp_fx", "arp_amt", "arp_more", "arp_thru", "ovl_rate", "kpreset", "aud_d", "kslot", "dirty", "brk_lvl", "kick_vol", "sfx_on", "sel_lock", "kick_dj", "csub", "kmorph", "kmorph_to", "ktune", "pbig", "playing", "kbar1", "kbar2", "kbar3", "selk1_fn", "selk4_fn", "kdrop", "ter_off", "terror", "mpage", "pgrp", "grp_dirty", "piano", "pcur", "hvn1", "hvn2", "hvn3", "minst", "mel_vol", "einst", "kpre", "kl_mode", "kl_note", "kl_src", "kl_end", "ab", "kview", "ksect", "wstyle", "kfocus", "rst_cool", "tut", "ezoom", "kv_ms", "beat", "lane_mask", "swing", "drop_bars", "ppre", "pfx", "pdirt", "proom", "lane_steps", "fx_scene", "keasy", "subdrv", "seq_brk", "brkview", "bk_pre", "bk_fn", "bk_key", "frz_len", "opage", "auto_save", "bhalf", "wiped", "skin", "bstut", "bgapm", "pads", "padlat", "fthru", "key", "key_n", "klen0", "rdiv0", "n_user", "n_breaks", "brk_dj", "rthru", "drv_off", "sub_off", "tok", "gate", "arp_bits", "bk_arpfx", "kit", "psmp", "kx2on", "selk", "swcat", "swval", "swfx", "building", "wslayer", "klen15", "kdec15", "broll", "stut", "fxwet", "tempo10", "kitsel", "kit0kick", "vthru", "dafter",
                                    "lglow", "lpulse", "lon", "lstyle", "llitk", "lmidk", "ldimk", "llitb", "lmidb", "ldimb", "keqflat", "dsel", "dbars", "tpage", "kbrk", "kbmode", "kbgain", "seqv", "recstep", "recording", "trkwant", "bstep", "trk", "notesin", "duckwhat", "kswitch", "kickhold", "subfa", "dft", "swon", "strip", "kl_amt", "dbrk", "split", "split_at", "half", "half_ask", "layer", "split_b", "kdec0", "bpitch", "chaos", "cmath", "crolls", "cseed", "rkick", "rsnare", "rhat", "chsw", "ctl", "ctln", "ctllast", "ctllitk", "ctlmidk", "ctlmaster", "pxlow", "pxmid", "pxhigh", "pxmidf", "pxq", "pxlof", "xo", "xsg", "xdrv", "xdec", "phits", "kilwhat", "mo", "morec", "mofn0", "mon0", "blkdraws", "xoff", "hgate", "homek4", "mocur", "mused", "moset", "rain", "rainhop", "pxql", "pxqh", "peqoff", "recmode", "reclock", "recb", "reck1", "bkfn0", "rret", "chpg", "chev", "chtg", "chwh", "chco", "chfl", "chsty", "pslices", "dmute", "bft", "freso", "hopen", "ohd", "ohl", "spk", "spkcut", "parked", "ppg", "snl0", "snlclap", "snlgate", "snlstyle", "snlany", "clipk", "hlany", "clany", "hlwave", "hlsweep", "clburst", "clthump", "hlstyle", "clstyle", "esound", "dkick", "dkpick", "dkat", "bs4", "sroll0", "bcsch", "bcmove", "bcmv", "bcoff", "cpu1", "cores", "plrow", "ppat", "plk", "pls", "plh", "ploff", "pll", "plfx", "dppick", "rollv", "shown", "plpick", "fctx", "wrtype", "wramt", "psq0", "psmb2", "psh0", "psde0", "psany", "keqlo", "clkerr", "extrun", "alien", "lgrp", "ltok", "killink", "kilfx", "clkin", "pbp", "hblocks", "sculpt", "sculit", "bcev", "fxtype", "bmkick", "bmsnare", "bmhat", "bclw", "bmact", "octsel", "octrec", "xbamt", "xbhits", "dspare", "xbskip", "rstart", "plv16", "ntcur", "ntkf", "ntbs", "ntfoc", "chrun", "chpos", "bchrun", "bchpos", "plcur", "spd", "sppg", "spgrid", "spmask", "spl", "spc", "spv", "brklen", "spown", "bpick", "wvpos", "wvtab", "notesch", "comask", "cosel", "codisto", "cotot", "chdrop", "chland", "pposn", "subdk", "klu", "klu1", "klutrim", "klutgt", "kluall", "luon", "lubegun", "kabsig", "luclash", "luneed", "lufreed", "kkref", "kkact", "hpos", "kkoff", "k16", "k16dn", "pbs", "news", "kksel", "kkedit", "kkm", "kktri", "kkmode", "kkchain", "kkview", "spheard", "meg0", "meband", "glclip", "glpush", "meqoff", "meqlit", "ducklw", "spvl", "spvj", "hq", "cjpre",
                                    "k2sub", "k2punch", "k2hit", "k2col", "k2p0", "k2p1", "k2p2", "k2p3", "k2h0", "k2h1", "k2h2", "k2h3", "k2sc0", "k2sc1", "k2sc2", "k2last", "k2roll", "k2air", "k2dark", "k2airk", "kmod", "mkbase", "mkdirt", "mkdice", "khash", "scream", "kpitch", "k2crk", "crhits", "k2rsb", "k2fix", "msgup", "kbrest"};
    int v[445];
    uint32_t i;
    for (i = 0; i < sizeof v / sizeof v[0]; i++)
        v[i] = V_NONE;                   /* (24 Dec 2026: a probe this build sets nowhere: it said what the stack held, true one run and
                                          * false the next) */
    v[0] = ui.page;
    v[1] = ui.gpage;
    v[2] = ui.kpage;
    v[3] = ui.seq_lane;
    v[4] = ui.fx_focus;
    v[5] = fx_on(fx_foc());
    v[6] = pat_now()->lane[LANE_KICK];
    v[7] = pat_now()->lane[LANE_HAT];
    v[8] = (int)pat_cur();            /* (LOAF BREAKER: 0..63, the group's 16 after the others) */
    v[9] = set.brk;
    v[10] = brk_next;
    v[11] = ui.help;
    v[12] = set.drums_chain;
    v[13] = ui.lobo_t != 0u;
    v[14] = (int)(ovl_held | ovl_latched);
    v[15] = ovl_last;
    v[16] = set.ovl_latch;
    v[17] = (int)(set.pads.roll_pitch * 10.0f + (set.pads.roll_pitch < 0.0f ? -0.5f : 0.5f));
    v[18] = 0;                           /* (CHOPPAH's demo: none) */
    v[19] = ui.fx_page;
    v[20] = mbc_at(fx_foc())->solo;
    v[21] = (int)(brk_mb_thr_db(mbc_at(fx_foc())->thr[MB_LOW]) - 0.5f);   /* whole dB */
    v[22] = (int)(brk_mb_thr_db(set.mbc[1].thr[MB_LOW]) - 0.5f);
    v[23] = ui.trk_on;
    v[24] = ui.trk_pos;
    v[25] = (int)(fx_sl(fx_foc())->p[0] * 100.0f + 0.5f);
    v[26] = (int)(set.kick.l[ui.klayer % KICK_LAYERS].fa * 100.0f + 0.5f);
    v[27] = set.kick.l[ui.klayer % KICK_LAYERS].fx;
    for (i = 0, v[28] = 0; i < 64u; i++)  /* (the kick's steps with a note) */
        v[28] += kick_note(pat_now(), i) != 0;
    v[29] = set.comp;
    v[30] = ui.knfn;
    {
        brk_status_t hs;
        brk_status(&hs);
        v[31] = (int)(hs.pads >> PAD_HALF & 1u);
    }
    v[32] = (int)(set.kick.intensity * 100.0f + 0.5f);
    v[33] = ui.kpage;
    v[34] = KICK_T_TYPE(&set.kick);
    v[35] = KICK_T_SCREECH(&set.kick);
    v[36] = set.drop_style;
    v[37] = set.selk_asg2 & 15u;
    v[38] = (int)selk_fn(2u);
    {                                    /* (the kick's hits since the last look) */
        static uint32_t seen;
        v[39] = (int)(kick_hit_n - seen);
        if (!strcmp(what, "khits"))
            seen = kick_hit_n;
    }
    v[40] = ui.trk_cur;
    v[41] = trk_now()->it[ui.trk_cur % TRK_ITEMS];
    v[42] = (int)fx_sl(fx_foc())->type;
    v[43] = 0;                           /* ("mb_kick": MB KICK, gone in 0.229) */
    v[44] = fx_ty(fx_foc()) == FXT_MBCOMP ? mbc_at(fx_foc())->rsv[0] : 0;
    v[45] = 0;                           /* ("fill": FILL, gone in 0.244) */
    v[46] = set.kbass[1];
    v[47] = set.drop_accel;
    v[48] = TRK_FROM;
    v[49] = (int)ovl_last;
    v[50] = (int)ov_amt(ovl_last);
    v[51] = 0;                           /* (pad_more: the ARP key's MORE, gone on 24 Dec 2026) */
    v[52] = (int)arp_route(ovl_last);   /* (0.9.50: the effect touched last's THRU) */
    v[53] = set.ovl_rate;
    v[54] = ui.kpreset;
    v[55] = ui.aud_t ? ui.aud_d : -1;
    v[56] = set.kslot;
    v[57] = set_dirty;
    v[58] = set.brk_level;
    v[59] = (int)(set.kick.volume * 100.0f + 0.5f);
    v[60] = set.sfx_on;
    v[61] = ui.sel_lock;
    v[62] = set.kick_dj;
    v[63] = set.csub;
    v[64] = set.kmorph;
    v[65] = set.kmorph_to;
    v[66] = set.ksyn[KS_TUNE];
    v[67] = 1;                           /* (the drums' big view, the only one) */
    v[68] = playing_now();
    v[69] = (int)drum_bar(pat_now(), DR_KICK, 1u);
    v[70] = (int)drum_bar(pat_now(), DR_KICK, 2u);
    v[71] = (int)drum_bar(pat_now(), DR_KICK, 3u);
    v[72] = (int)selk_fn(0u);
    v[73] = (int)selk_fn(3u);
    v[74] = set.ksyn[KS_DROP];
    v[75] = terror_off ? 1 : 0;
    v[76] = KICK_TERROR(&set.kick);
    v[77] = ui.mpage;
    v[78] = set.pgrp;
    v[79] = grp_changed();
    v[80] = v[81] = v[82] = v[83] = v[84] = v[85] = v[86] = 0;   /* (KEYS and the MELODY's, 0.198-0.208: gone) */
    v[87] = ui.einst;
    v[88] = steps.kpre[0][8] + steps.kpre[1][8] + steps.kpre[2][8] + steps.kpre[3][8];
    v[89] = klab.cur.mode;
    v[90] = klab.cur.note;
    v[91] = klab.cur.src;
    v[92] = klab.cur.end;
    v[93] = ab_b;
    v[94] = 0;                           /* (the kick's picture: RGB, the only one) */
    v[95] = ui.ksect;
    v[96] = set.wstyle;
    v[97] = set.kfocus;
    v[98] = rst_cool();
    v[99] = set.tut;
    v[100] = (int)ez_idx();
    v[101] = (int)kv_ms();
    v[102] = 0;                          /* ("beat": BEGINNER's BEAT, gone in 0.229) */
    v[103] = (int)sl_get(pat_now(), ui.seq_lane % NSEQL);
    v[104] = set.swing;
    v[105] = set.drop_bars;
    v[106] = perc_x(ui.pvoice)[PX_PRE];
    v[107] = perc_x(ui.pvoice)[PX_FX];
    v[108] = perc_x(ui.pvoice)[PX_DIRT];
    v[109] = perc_x(ui.pvoice)[PX_ROOM];
    v[110] = (int)(16u * sl_bars(&pats.p[set.pattern % NPAT], ui.seq_lane));
    v[111] = 0;                          /* ("fx_scene": the scenes, gone in 0.229) */
    v[112] = 0;                          /* ("keasy": BEGINNER's KICK pages, gone) */
    v[113] = set.kick.l[KL_SUB].fx == KFX_DRIVE ? (int)(set.kick.l[KL_SUB].fa * 100.0f + 0.5f) : -1;
    v[114] = SEQ_BRK ? 1 : 0;
    v[115] = MS_NOSEQBRK ? 0 : (int)brk_view();
    v[116] = (int)bk_preset();           /* (LOAF BREAKER: the black keys: the preset, the key BLACK KEYS edits and */
    v[117] = (int)bk_fn(ui.bk_sel);      /* its function, FREEZE's LENGTH, ARP's tab) */
    v[118] = ui.bk_sel;
    v[119] = set.pads.frz_len;
    v[120] = ui.opage;
    v[121] = set.auto_save;
    v[122] = set.bkeys.bk[BK_BHALF] & 3u;   /* (3 HALF FAST, 2 Dec 2026) */
    v[123] = wiped ? 2 : wipe_at ? 1 : 0;   /* (the host keeps the store apart: the erase itself is the FM-1's) */
    v[124] = (int32_t)skin_idx();
    v[125] = build_p >= 0.0f && b_stut;
    v[126] = build_p >= 0.0f ? b_gapm : 0;
    {
        brk_status_t ps;
        brk_status(&ps);
        v[127] = (int)ps.pads;
    }
    v[128] = pad_latched;
    v[129] = (int)bk_fthru();
    {
        brk_status_t ks;
        brk_status(&ks);
        v[130] = ks.key;
        v[131] = (int)ks.key_n;
    }
    v[132] = set.keys[0].len;
    v[133] = set.pads.roll_div[0];
    v[134] = (int)n_user;                /* (0.9.32: a custom break, the last) */
    v[135] = (int)n_breaks;
    v[136] = (int)(set.fx.dj * 100.0f + (set.fx.dj < 0.0f ? -0.5f : 0.5f));   /* (0.9.40: the break's filter, -100..100) */
    v[137] = (int)roll_tk();   /* (the rolls' THRU: SENDS' K4) */
    v[138] = drive_off ? 1 : 0;          /* (0.9.43: the kick's DRV switch) */
    v[139] = subfx_off ? 1 : 0;          /* (0.9.43: the kick's SUB FX switch) */
    v[142] = (int)ovl_pad_bits();        /* (0.9.45: the ARP keys' effects sounding, a bit each OV_*) */
    v[143] = (int)arpk_fx(ui.bk_sel);    /* (the BLACK KEYS page's key: its ARP effect) */
    v[144] = (int)kit_has;               /* (0.9.45: the drum samples, a bit each: SN HH CP) */
    v[145] = perc_smp(PV_SNARE);         /* (the snare playing its sample) */
    v[146] = kick_x2;                    /* (0.9.48: X2, the kicks doubled) */
    v[147] = (int)selb_fn(ui.bk_sel);    /* (0.9.49: the key's SEL function, 1 + BKF_*, 0 none) */
    v[148] = 0;                          /* (swcat: SEL WHITE, gone in 0.9.71) */
    v[149] = v[150] = 0;                 /* (swval, swfx: SEL WHITE, gone in 0.9.71) */
    v[151] = build_p >= 0.0f || build_wait;   /* (a build on its way to the drop) */
    v[152] = 0;                          /* (ARP › SETTINGS' layer, 0.9.50-0.9.51: gone) */
    v[153] = set.keys[15].len;           /* (the last white key's LENGTH, its DECAY) */
    v[154] = set.keys[15].start >> 4;
    v[155] = (int)bk_broll();            /* (0.9.50: SONG › BREAK, bit 0 ROLL, bits 2-3 from) */
    v[156] = build_stut;                 /* (the roll pad a build holds, -1 none) */
    v[157] = (int)(set.fx.wet * 100.0f + 0.5f);   /* (0.9.50: the FX fader, %) */
    v[158] = set.tempo_x10;              /* (0.9.54: the tempo, tenths of a BPM) */
    v[159] = v[160] = 0;                 /* (kitsel, kit0kick: KITS, gone in 0.9.71) */
    v[162] = set.drop_after;             /* (0.9.55: AFTER DROP, 255 SAME) */
    for (i = 0; i < 4u; i++)             /* (0.9.57: SYSTEM › LIGHTS; then how many keys and buttons are lit, mid,
                                          * glowing) */
        v[163 + i] = (int)led_cfg(i);
    {
        const uint32_t L[6] = {lt_lk, lt_mk, lt_dk, lt_lb, lt_mb, lt_db};
        for (i = 0; i < 6u; i++) {
            uint32_t m = L[i], n = 0u;
            for (; m; m &= m - 1u)
                n++;
            v[167 + i] = (int)n;
        }
    }
    v[173] = keq_flat;                   /* (0.9.57: SETUP K2 KICK EQ OFF) */
    v[174] = (int)drop_sel();            /* (0.9.58: the drop selected, 0..7; its build's index) */
    v[175] = set.drop_bars;
    v[176] = ui.tpage;
    v[177] = kbrk_hold;                  /* (0.9.58: KILL BREAK out, its MODE, the break's level now, %) */
    v[178] = (int)kb_mode();
    v[179] = (int)(kbrk_g * 100.0f + 0.5f);   /* (KILL BREAK's gain on the break, %) */
    v[180] = ui.page == PG_SEQ ? ui.seqv : -1;   /* (SEQ's view: 0 the grid, 1 BAR, 2 LANE, 3 STEP; "reckey" until 0.9.92) */
    v[181] = rec_step;                   /* (the step STEP, or REC stopped, writes next) */
    v[182] = ui.rec;
    {                                    /* (0.9.63: SEL WHITE's TRACK waiting, + 1; the break's step; the track) */
        brk_status_t bs;
        brk_status(&bs);
        v[183] = 0;                      /* (trkwant: SEL WHITE's TRACK, gone in 0.9.71) */
        v[184] = bs.step;
        v[185] = set.trk;
        v[186] = (int)notes_in();        /* (0.9.64: NOTES IN, 0 ALL 1 DRUMS 2 OFF) */
        v[187] = set.duck_what;          /* (DUCKS: 0 BREAK, 1 BOTH, 2 PERC) */
        v[188] = (int)ksw_mode();        /* (0.9.64: KICK SWITCH; KIL holding the kicks) */
        v[189] = kick_hold;
        v[190] = (int)(set.kick.l[KL_SUB].fa * 100.0f + 0.5f);   /* (0.9.66: SUB DRIVE's gain, on or off) */
        v[191] = (int)dft_kind();        /* (0.9.67: the drums' filter's kind) */
        v[192] = 0;                      /* (swon: SEL WHITE, gone in 0.9.71) */
        v[193] = (int)strip_style();     /* (0.9.70: the strip's style, SS_*) */
        v[194] = klab.cur.amt;           /* (0.9.71: TAIL MODE SPLIT's or DIRTY's setting) */
        v[195] = set.drop_brk;           /* (0.9.71: DROP BREAK, 255 NEXT) */
        v[196] = (int)split_on();        /* (0.9.71: the split; the break playing's first half's slices; the half in
                                          * force and asked for, -1 both; the layer's key; break B + 1) */
        v[197] = brk_get_break() ? (int)brk_get_break()->split : 0;
        {
            brk_status_t bs;
            brk_status(&bs);
            v[198] = bs.half;
            v[200] = bs.layer;
        }
        v[199] = -1;               /* (the split's half alone: out since 0.9.73) */
        v[201] = (int)(sp_get(set.brk) & SP_BMASK);
        v[202] = set.keys[0].start >> 4; /* (0.9.71: the first white key's DECAY) */
        v[203] = set.pitch;              /* (0.9.73: the breaks' PITCH, 0 at every start) */
        v[204] = kx2.chaos[0];           /* (0.9.75: HOME › CHAOS; the Slice Map: how many kicks, snares, hats) */
        v[205] = kx2.chaos[1];
        v[206] = kx2.chaos[2];
        v[207] = kx2.chaos[3];
        {
            const brk_break_t *bb = brk_get_break();
            uint32_t q;
            v[208] = v[209] = v[210] = 0;
            for (q = 0; bb && q < bb->nslices && q < BRK_MAX_SLICES; q++) {
                v[208] += bb->roles[q] >> BRK_ROLE_KICK & 1;
                v[209] += bb->roles[q] >> BRK_ROLE_SNARE & 1;
                v[210] += bb->roles[q] >> BRK_ROLE_HAT & 1;
            }
        }
        v[211] = !chaos_off;             /* (0.9.76: the CHS key's switch, 1 on) */
    }
    v[212] = ctl_on;                     /* (0.9.79: CONTROLLER: on; messages sent, the last (status | a << 8 | v << 16);
                                          * the keys it lights, mid; MASTER as sent) */
    v[213] = (int)ctl.n;
    v[214] = (int)ctl.last;
    v[215] = (int)ctl.lit_k;
    v[216] = (int)ctl.mid_k;
    v[217] = ctl.msent;
    {                                    /* (0.9.82: the kick's PRE EQ and SUB SPLIT) */
        const kick_px_t *x = kpx_now();
        v[218] = x->eq_g[0];
        v[219] = x->eq_g[1];
        v[220] = x->eq_g[2];
        v[221] = x->eq_f[1];
        v[222] = x->eq_q;
        v[223] = x->eq_f[0];
        v[224] = x->xo;
        v[225] = x->sg;
        v[226] = x->sdrv;
        v[227] = x->sdec;
    }
    {                                    /* (0.9.85: the drums' hits since the last look; KIL's MUTES) */
        static uint32_t seen;
        v[228] = (int)(perc_hit_n - seen);
        if (!strcmp(what, "phits"))
            seen = perc_hit_n;
    }
    v[229] = (int)kil_what();
    {                                    /* (0.9.86: the page's strip drawn, since the last look) */
        static uint32_t seen;
        v[234] = (int)(blk_draws - seen);
        if (!strcmp(what, "blkdraws"))
            seen = blk_draws;
    }
    v[236] = set.gate;                   /* (0.9.86: HOME's GATE; ARP › HOME K4's function) */
    v[237] = (int)home_k4();
    v[235] = kpx_now()->xoff & 1u;   /* (0.9.86: the XSB switch off) */
    v[230] = (int)mo_of();               /* (0.9.85: MOTION: the pattern's, REC, its first lane's function + 1, its steps) */
    v[231] = mo_arm;
    v[232] = mo_cur() ? mo.fn[mo_cur() - 1u][0] : 0;   /* (0.9.86: the motion playing in its chain) */
    v[233] = 0;
    for (i = 0; mo_cur() && i < MO_STEPS; i++)
        v[233] += mo.v[mo_cur() - 1u][0][i] != MO_NONE;
    v[238] = (int)mo_cur();
    v[239] = 0;
    for (i = 0; i < MO_N; i++)
        v[239] |= mo_used(i) << i;
    v[240] = (int)mo_set();
    v[241] = 0;                          /* (0.9.87: LOAF RAIN's loaves falling, and those past their bounce) */
    v[242] = 0;
    for (i = 0; i < RAIN_N; i++) {
        v[241] += rain[i].on;
        v[242] += rain[i].on && rain[i].hop;
    }
    v[243] = kpx_now()->eq_qe[0];   /* (0.9.87: PRL's and PRH's Q) */
    v[244] = kpx_now()->eq_qe[1];
    v[245] = kpx_now()->xoff >> 1 & 1u;   /* (0.9.93: the PEQ switch off) */
    v[246] = (int)rec_bk();              /* (0.9.93: REC MODE BLACK KEYS, REC locked, the key's REC function, REC + K1's,
                                          * black key 1's function as it plays now) */
    v[247] = rm_lock;
    v[248] = (int)recb_fn(ui.bk_sel);
    v[249] = (int)reck_fn(0u);
    v[250] = (int)bk_fn(0u);
    v[251] = (int)rise_ret();
    v[252] = ui.chpg;
    for (i = 0; i < 6; i++)
        v[253 + i] = set2.ch[i];
    v[259] = 0;                          /* (0.9.95: the pattern playing's break steps given a slice: CHAOS's PRINT) */
    for (i = 0; i < (int)PAT_STEPS; i++)
        v[259] += pats.p[set.pattern % NPAT].st[i][0] >= 2u;
    v[260] = drum_mute;
    v[261] = set2.bft;                   /* (0.9.97: MIX › FILTERS) */
    v[262] = set2.freso;
    for (i = 0, v[263] = 0; i < 32; i++)  /* (0.9.97: the pattern's open hat steps, OH) */
        v[263] += hat_open(set.pattern, (uint32_t)i);
    v[264] = (int)oh_dec();
    v[265] = (int)oh_lvl();
    v[266] = set2.spk;                   /* (0.9.98: MIX › LEVELS K4 SPEAKER; the speaker cut now) */
    v[267] = app_spk_cut;
    v[268] = park.on ? park.g + 1 : 0;   /* (0.9.99: the group left changed while playing, 1..4; 0 none) */                  /* (0.9.96: KDR KSN KHH KCP, a bit a drum: 1 snare, 2 hat, 4 clap) */
    v[269] = (int)perc_pg();             /* (the SNARE LAB, 28 Nov 2026: the drum page's part, 4.. the lab's) */
    v[270] = 0;
    v[271] = 0;
    v[272] = 0;
    v[273] = set2.sl_style;
    {
        uint32_t j, a = 0u;
        for (j = 0; j < SNL_N; j++)
            a += 0 != 0u;
        v[274] = (int)a;                 /* (how many of its bytes are set) */
    }
    v[275] = clip_kick;                  /* (29 Nov 2026: the kick copied by SEL + ARP, -1 none) */
    {                                    /* (the HAT LAB, the CLAP LAB, 29 Nov 2026: how many of their bytes are set) */
        uint32_t j, a = 0u, b = 0u;
        for (j = 0; j < PL_N; j++) {
            a += 0 != 0u;
            b += 0 != 0u;
        }
        v[276] = (int)a;
        v[277] = (int)b;
    }
    v[278] = 0;
    v[279] = 0;
    v[280] = 0;
    v[281] = 0;
    v[282] = set2.hl_style;
    v[283] = set2.cl_style;
    v[284] = IS_PERC ? ui.einst : 0;
    v[285] = set.drop_kick;
    v[286] = drop_kpick;
    v[287] = drop_kat;                   /* (the kick as the last drop came, + 1: in ahead, the drop's own) */                 /* (the kick picked in a build, + 1, for the drop) */              /* (BUILD's PRESETS: BUILD KICK, 0 SAME, n KICK n) */   /* (the sound edited: 0 the KICK, 1-3 SN HH CP) */
    {                                    /* (STEP: the break's steps 1-4 as written, st[k][0] each 5 bits: 0 REST, 1 LOOP,
                                          * 2 + a slice) */
        const pat_t *bp = &pats.p[set.pattern % NPAT];
        v[288] = bp->st[0][0] | bp->st[1][0] << 5 | bp->st[2][0] << 10 | bp->st[3][0] << 15;
    }
    v[289] = (int)sroll_of(set.pattern, 0u);
    v[290] = set2.bc[0];                 /* (BRKCORE: the SCHEME, the MOVE, a move playing now) */
    v[291] = set2.bc[1];
    v[292] = (int)brk_bcore_moving();   /* (the break's step 1's ROLL, BRK_SROLL_*) */
    v[293] = (int)bc_off;                /* (the SCH key: the SCHEME switched off; unread since 1 Dec 2026) */
    v[294] = (int)set2.cpu1;             /* (30 Nov 2026: 2ND CORE off; the cores at work) */
#if CPU2_ON
    v[295] = plat_cpu2_on() ? 2 : 1;
#else
    v[295] = 1;
#endif
    v[296] = (int)pl_row();              /* (1 Dec 2026: POLY's row, its pattern, each lane's LENGTH * 1000 + its steps on,
                                          * POLY off) */
    v[297] = (int)pl_in();               /* (254 THE BREAK) */
    for (i = 0; i < 3u; i++)
        v[298 + i] = (int)(pl_n(i) * 1000u + pl_hits(i));
    v[301] = (int)poly_off;
    v[302] = (int)(pl_n(3) * 1000u + pl_hits(3));   /* (POLY's LOOP lane, its FX row: LENGTH * 1000 + steps set) */
    v[303] = (int)(pl_n(4) * 1000u + pl_hits(4));
    v[304] = (int)drop_ppick;          /* (1 Dec 2026: the BRK SEQ pattern picked for the drop, + 1) */
    v[305] = (int)rv_mode();           /* (2 Dec 2026: ROLL VIEW) */
    v[307] = (int)pl_pick();           /* (2 Dec 2026: BRK SEQ's PICK) */
    v[308] = (int)fc_mask;             /* (2 Dec 2026: the foot's cards framed, a bit each) */
    v[306] = (int)ui.shown;            /* (the picture shown over the page: -1 none, a pad, 100 + a key) */
    v[309] = (int)set2.kwr[ks_now()].type;   /* (2 Dec 2026: WRECK) */
    v[310] = (int)set2.kwr[ks_now()].amt;
    {                                    /* (2 Dec 2026: the POST stages) */
        const kick_ps_t *x = &set2.kps[ks_now()];
        const uint8_t *r = (const uint8_t *)x;
        uint32_t j, any = 0u;
        v[311] = x->keq_q[0];
        v[312] = x->mb[2];
        v[313] = x->hm[0];
        v[314] = x->de[0];
        for (j = 0; j < sizeof *x; j++)
            any += r[j] != 0u;
        v[315] = (int)any;
    }
    v[316] = (int)(set.keq[0] * 100.0f + 0.5f);   /* (the KICK EQ's LOW, 50 flat) */
    v[317] = (int)(brk_sync_err() * 1000.0f);   /* (2 Dec 2026, issue #6: clock in, the last beat's distance in
                                          * thousandths of a 16th; extrun: the loop held to the clock's beats) */
    v[318] = (int)ext.run;
    v[319] = st_alien;                   /* (3 Dec 2026, issue #6: the settings another firmware's, none read) */
    v[320] = set2.lgrp;
    v[321] = set2.ltok[0] >= 0x10u && set.bta_on == set2.ltok[0] && set.mel_vol == set2.ltok[1];   /* (the mark there,
                                          * the settings' and set2's the same) */
    v[322] = set2.kil_link;              /* (3 Dec 2026: KIL's K4 LINK TO, 0 OFF, 1..4 FX1-FX4) */
    v[323] = kil_linked;                 /* (the slot it bypasses now, + 1; 0 none) */
    v[324] = set.clk_in;                 /* (issue #7: 0 OFF, 1 FOLLOW, 2 X2, 3 /2) */
    v[326] = ui.blocks;
    v[327] = kpx_now()->xoff | kpx_now()->xoff2 << 8;   /* (4 Dec 2026: the sculpting keys' switches) */
    {                                    /* (and which of them are lit, a bit each from HRM) */
        uint32_t f;
        brk_status_t bs;
        brk_status(&bs);
        v[328] = 0;
        for (f = BKF_HRM; f <= BKF_CLK; f++)
            v[328] |= bkf_lit(f, &bs) << (f - BKF_HRM);
    }                  /* (HOME: the SLICES view up) */
    v[330] = fx_sl(fx_foc())->type;       /* (5 Dec 2026: the focused slot's effect, 16 BREAK MIX) */
    v[331] = (int)(bmx_gain(0u) * 100.0f + 0.5f);   /* (BREAK MIX's gains as sent, x 100) */
    v[332] = (int)(bmx_gain(1u) * 100.0f + 0.5f);
    v[333] = (int)(bmx_gain(2u) * 100.0f + 0.5f);
    v[334] = set2.bc[3] >> 2 & 15u;     /* (SHRED's LENGTH | WHERE << 2) */
    v[335] = (int)bmx_act();             /* (BREAK MIX's ACTIVE: 4 ON KICK) */
    v[336] = (int)set2.oct[0] * 1000 + (int)set2.oct[1];   /* (SEL + OCT- / OCT+: 1 + BKF_*, kept at a restart) */
    v[337] = (int)set2.oct[2] * 1000 + (int)set2.oct[3];   /* (REC + OCT- / OCT+) */
    v[338] = (int)xb_amt() * 5;          /* (5 Dec 2026: CROSS's AMOUNT, %) */
    v[339] = (int)xb_hits;               /* (the kicks it lowered since power-on) */
    v[342] = set.pads.rsv[1];            /* (the roll keys' START: BRK_RS_TAG | 2 bits a key) */
    v[343] = pl_v16();                   /* (6 Dec 2026: BRK SEQ's view, 1 one bar of 16) */
    v[344] = nte_cur;                    /* (8 Dec 2026: the NTE key sounding, 255 none; the kick's factor x 1000; the
                                          * break's semitones; the key touched last) */
    v[345] = (int)(nte_kf * 1000.0f + 0.5f);
    v[346] = nte_bs;
    v[347] = nte_foc;
    v[443] = plat_ms() < ui.msg_until;   /* (25 Dec 2026: a message over the header) */
    v[444] = set.kbass[2] * 100 + set.kbass[3];   /* (REV BASS's START and CURVE) */
    v[348] = ch_run;                     /* (8 Dec 2026: SONG › CHAIN, the chain playing, its place) */
    v[349] = ch_pos;
    v[350] = bch_run;
    v[351] = bch_pos;
    v[352] = (int)pl_in();
    v[353] = (int)spd_of(set.brk);       /* (8 Dec 2026: the split redone) */
    v[354] = ui.sppg;
    v[355] = ui.spgrid;
    v[356] = set.brk < WK_NB ? (int)sp_mask(set.brk) : 0;
    v[357] = set.brk < WK_NB && kfxm.spl[set.brk] ? kfxm.spl[set.brk] - 1 : 100;
    v[358] = kfxm.spc;
    v[359] = spv_on;
    v[360] = brk_get_break() ? (int)brk_get_break()->len : 0;
    v[361] = set.brk < WK_NB ? kfxm.spd[set.brk] >> 4 & 1 : 0;
    v[362] = brk_pick;
    v[363] = (int)dt_pos();              /* (9 Dec 2026: DISTO's wavetable, its place and table) */
    v[364] = (int)dt_table();
    v[365] = (int)notes_ch();            /* (issue #9: the notes' channel, 0 ANY) */
    {                                    /* (10 Dec 2026: KICK › MORE › CPU: the switches, K1's stage, DISTO's weight, the
                                          * kick's whole as the engine has it) */
        uint16_t w[KICK_CO_N];
        v[369] = (int)kick_cost(w);
        v[368] = w[KICK_CO_DISTO];
        v[367] = (int)co_stage();
        v[366] = (int)co_mask();
    }
    v[370] = drop_chp;                   /* (15 Dec 2026: the chain's place as the last drop came, + 1; 0 none) */
    v[371] = ch_drow + 1;                /* (the place a chain's drop is on its way to, + 1) */
    v[372] = (int)brk_play_n();          /* (16 Dec 2026: the 16ths since PLAY, all 32 bits; -1 none yet) */
    v[373] = (int)(set.kick.l[KL_SUB].decay * 1000.0f + 0.5f);   /* (17 Dec 2026: SUB DECAY, thousandths) */
#if !LB_AG
    v[374] = (int)lu_heard();            /* (17 Dec 2026: KICK › MORE › LEVEL: the kick as heard, at VOLUME 1, tenths of
                                          * LUFS; its TRIM in half dBs; the TARGET; MATCH ALL running) */
    v[375] = lu_l1;
    v[376] = (int)lu_trim();
    v[377] = (int)lu_target();
    v[378] = LUALL_R;
    v[379] = lu_on;                      /* (18 Dec 2026: LEVEL's measure, LU_*: 1 going on, 2 lb_bu_buf, 4 / 8 a view's,
                                          * 16 MATCH asked, 32 the reading not this kick's, 64 MATCH ALL asked, 128
                                          * waiting for room) */
    v[380] = (int)lu_begun;              /* (the measures begun since the start) */
#endif
#if LB_KM2
    v[381] = (int)(sig_of(ab_k, sizeof ab_k) >> 2) + ab_b;
#else
    v[381] = (int)((sig_of(&ab_k, sizeof ab_k) ^ sig_of(ab_syn, sizeof ab_syn) * 3u ^ sig_of(&ab_lab, sizeof ab_lab) * 5u) >>
                   2) + ab_b;            /* (TOOLS' A/B: what it holds, hashed, and which plays) */
#endif
#if !LB_AG
    v[382] = (int)lu_clash;              /* (a picture's work and LEVEL's measure in brk_pic_mem at once: 0) */
    v[383] = (int)lu_need;               /* (its RUMBLE's line last asked for, samples; 0 none) */
    v[384] = (int)lu_freed;              /* (the measures dropped as lb_bu_buf was wanted: a group parked, a restore) */
#endif
    v[385] = (int)kk_ref;                /* (HOME › KICKS: the white keys lit as marks, a bit a key) */
    v[386] = kk_act + 1;                 /* (the key lit as playing, 1..16, 0 none) */
    {                                    /* (HOME's tab, by its old number: 1 PERFORM, 9 KICKS, 3 SPLIT, 8 BRK SEQ, 5 CHAOS; 0 not HOME; the
                                          * button of the page x 10 + 1: 1 HOME, 2 SEQ, 3 ENV, 4 LFO, 5 GLO, 6 ARP; 0 EDIT, FX) */
#if LB_MYK
        static const uint8_t HT[6] = {1u, 9u, 12u, 3u, 8u, 5u};   /* (12 MY KEYS) */
#else
        static const uint8_t HT[5] = {1u, 9u, 3u, 8u, 5u};
#endif
        static const uint8_t DM[6] = {B_HOME, B_SEQ, B_ENV, B_LFO, B_GLO, B_ARP};
        uint32_t r = pg_row();
        v[387] = r <= R_CH ? HT[r] : 0;
        for (v[391] = 0, i = 0; r < ROWS && i < 6u; i++)
            if (DM[i] == ROW[r].btn)
                v[391] = (int)i * 10 + 11;
    }
    for (v[388] = 0, i = 0; i < 32u; i++)      /* (HOME › KICKS REPLACE: the white keys kept off, glow and all) */
        v[388] += (int)(kk_off >> i & 1u);
    v[389] = (int)(k16_cfg() | (uint32_t)(k16_pitch() + 12) << 4);   /* (KICKS's key 16: TIMING | REPEAT << 2 | PITCH + 12 << 4) */
    v[390] = k16_down;
    v[392] = (int)news_up();             /* (18 Dec 2026: WHAT'S NEW shown) */
    v[393] = (int)kkb_sel();             /* (KICK KEYS: the bank played, 0 BASE) */
    v[394] = (int)ui.kk_edit + 1;        /* (the key edited, 1..16) */
    v[395] = (int)kr_mask(ui.kk_edit % 15u);   /* (its steps, a bit a 16th; key 16: key 1's) */
    v[396] = (int)kr_tri(ui.kk_edit % 15u);
    v[397] = (int)kk_mode;
    v[399] = (int)kkv_view();            /* (19 Dec 2026: HOME › KICKS's view, 0 TILES 1 TOP 2 SCROLL) */
    v[398] = (int)kk_cn * 10 + (kick_rcn ? (int)(kick_rci % kick_rcn) + 1 : 0);   /* (CHAIN: keys x 10 + the one
                                          * playing, 1..4; 0 none) */
    v[400] = (int)brk_split_now();       /* (19 Dec 2026: the split's DISPO the engine plays, 0 none) */
    v[401] = (int)kme_now()->g[0];   /* (19 Dec 2026: MID EQ's LOW GAIN, K1's band, GLUE's CLIP and PUSH) */
    v[402] = (int)me_band;
    v[403] = (int)kme_now()->clip;
    v[404] = (int)kme_now()->push;
    v[405] = (kpx_now()->xoff2 & KO2_MEQ) != 0u;   /* (20 Dec 2026: the MEQ key's switch, 1 off; lit) */
    v[407] = (int)lw_on;                 /* (20 Dec 2026: D SPARE's LOW split heard in the last block) */
    v[408] = (int)spv_l;                 /* (20 Dec 2026: CHANGE BLEND's loops, 0 none or BY SPLIT; the loop of it) */
    v[409] = (int)spv_j;
#if LB_HQ
    v[410] = hq_on();                    /* (20 Dec 2026: the kick's HQ, the CUSTOMs') */
#else
    v[410] = 0;
#endif
#if LB_CPU2K
    v[411] = (int)cj_pre;                /* (21 Dec 2026: the blocks the CUSTOMs' second core made the chain's first pass in) */
#else
    v[411] = 0;
#endif
    for (i = 412u; i < 439u; i++)
        v[i] = 0;
#if LB_KM2                                /* (22 Dec 2026: MOTEUR 2, the kick playing's; khash: every byte of its settings) */
    {
        const kick_src_t *s = k2_now();
        v[412] = s->sub;
        v[413] = s->punch;
        v[414] = s->hit;
        v[415] = s->col;
        for (i = 0; i < 4u; i++) {
            v[416u + i] = s->p[i];
            v[420u + i] = s->h[i];
        }
        for (i = 0; i < 3u; i++)
            v[424u + i] = s->sc[i];
        v[427] = s->last;
        v[428] = s->roll;
        v[429] = s->air;
        v[430] = s->dark;
        v[431] = k2_air;
        v[432] = (kpx_now()->xoff2 & KO2_MOD) != 0u;
        v[433] = mk_here() ? mk_here()->half[0] : 0;
        v[434] = mk_here() ? mk_here()->half[1] : 0;
        v[435] = mk_here() ? mk_here()->dice : 0;
        v[436] = (int)(host_khash() & 0xFFFFFu);
    }
#endif
    v[437] = *sk_byte(1u, 0);
    v[438] = (int)(set.kick.l[KL_SUB].pitch * 100.0f + 0.5f);
#if LB_KM2
    v[439] = k2_crk;
    v[441] = (int)k2_roll();             /* (23 Dec 2026: the ROLL SUB heard, the RSB key's word in it) */
    v[440] = (int)ck_hits;
    v[442] = k2_now()->fix;      /* (23 Dec 2026: KICK_FIX_*, the repaired knobs a hand has turned on this kick) */
#else
    v[439] = v[440] = v[441] = v[442] = 0;
#endif
    {
        brk_status_t bs;
        brk_status(&bs);
        v[406] = bkf_lit(BKF_MEQ, &bs);
    }
    v[341] = (int)xb_skips;              /* (the first kicks after KIL CROSS left whole) */
    v[340] = (int)dspare();              /* (D SPARE: 0 OFF, 1 SNARE, 2 HAT, 3 SN+HAT, 4 RAISED, 5..13 LOW 63..400) */
    v[329] = set2.bc[2];                 /* (5 Dec 2026: SHRED's EVERY, 7 OFF) */
    v[325] = pl_own_get(pat_cur()) == PL_SAME ? 0u : pl_own_get(pat_cur()) + 1u;   /* (3 Dec 2026: the pattern's BRK SEQ pattern, 1 + its code, 0 none) */
    v[161] = set.vinyl & 3u;             /* (0.9.54: VINYL BREAK's THRU, 0 BOTH 1 BREAK 2 KICK) */
    v[140] = kx2_now()->tok;     /* (0.9.45: the kick's TOK level) */
    v[141] = kx2_now()->gate;    /* (its TAIL GATE's division) */
    for (i = 0; i < sizeof W / sizeof W[0]; i++)
        if (!strcmp(what, W[i])) {
            if (v[i] == V_NONE) {
                host_fails++;
                printf("FAIL expect %s: nothing sets it in this build\n", what);
            }
            *got = v[i];
            return 1;
        }
    return 0;
}
#endif
