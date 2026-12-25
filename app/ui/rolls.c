/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: HOME's ROLLS (25 Dec 2026, FLEXOR: "Il me faut dans HOME un onglet ROLLS qui fonctionne comme les touches noires de rolls ... avec un
 * menu de contexte qui me permettra de choisir le temps du rolls ... et aussi de choisir chaque roll s'il affecte le break ou aussi le kick ou les
 * deux"; then "tu peux mettre un roll sur chaque touche, mais il faudra que comme KICKS, il y en ait une sur deux qui sont rétro-éclairées, mais avec
 * le rythme inverse"): each white key a roll, as long as it is held, on whatever page is shown by then: K1 its RATE, K2 what it ROLLS, the break,
 * the kick, both, K4 the rolls' DECAY (the black keys' too). No key held: K1 START, when the sixteen begin, K2 to K4 PERFORM's. The break and
 * the kick each have the key pressed last of those that take them, so one key can roll the break and another the kick, each its own time; that key
 * let go, the highest still held. The engine: brk.h BRK_WROLL; the kick: app.c kroll. (Part of app.c's unity: included by main.c) */

#define RO_RSV 1u                        /* kx2.rsv: RO_TAG | START, then a key each: its rate (brk.h BRK_ROLL_DIV_NAME) | what it rolls << 4, 0 the
                                          * break, 1 the kick, 2 both (ROLL_THRU_NAME). SEL WHITE's old bytes, which never reached 0xA0 */
#define RO_TAG 0xA0u
static uint16_t ro_dn;                   /* the keys that roll, a bit each: pressed on this tab, until let go */
static int8_t ro_at[2] = {-1, -1};       /* the key heard, 0..15, -1 none: the break's, the kick's (probes robrk, rokick: + 1) */
static uint8_t ro_n;                     /* (BRK_WROLL's count) */
static int8_t ro_key = -1;               /* the key whose settings are on the knobs, -1 none */
static const uint8_t RO_48[BRK_ROLL_DIVS] = {48u, 24u, 12u, 6u, 3u, 16u, 8u, 4u, 72u, 36u, 18u};   /* (a rate in 48ths of a beat) */
static uint8_t ro_up;                    /* and on the cards: held KEY_SHOW_MS, or a knob turned; a quick press leaves them the page's */
static uint32_t ro_since;

static int ro_ok(void) { return (kx2.rsv[RO_RSV] & 0xFCu) == RO_TAG; }
static uint32_t ro_first(uint32_t i)     /* key i's byte as it starts: 1 to 8 the break, slow to fast, 9 to 16 the same eight on the kick */
{
    static const uint8_t R[8] = {0u, 9u, 1u, 5u, 2u, 6u, 3u, 4u};   /* 1/4 3/16 1/8 1/8T 1/16 1/16T 1/32 1/64 */
    return R[i & 7u] | (i & 15u) >> 3 << 4;
}
static uint32_t ro_cfg(uint32_t i)       /* and as it is */
{
    uint32_t c = kx2.rsv[RO_RSV + 1u + (i & 15u)];
    return ro_ok() && (c & 15u) < BRK_ROLL_DIVS && c >> 4 < 3u ? c : ro_first(i);
}
static uint32_t ro_start(void) { return ro_ok() ? kx2.rsv[RO_RSV] & 3u : BRK_RS_GRID; }
static uint32_t ro_takes(uint32_t i, uint32_t w)   /* (key i rolls the break, w 0; the kick, 1) */
{
    uint32_t t = ro_cfg(i) >> 4;
    return t == 2u || t == w;
}
static void ro_put(uint32_t at, uint32_t v)   /* kx2.rsv[RO_RSV + at] = v, the others as they are heard */
{
    uint32_t i;
    if (!ro_ok()) {
        for (i = 0; i < 16u; i++)
            kx2.rsv[RO_RSV + 1u + i] = (uint8_t)ro_cfg(i);
        kx2.rsv[RO_RSV] = RO_TAG;
    }
    kx2.rsv[RO_RSV + at] = (uint8_t)v;
    changed();
}
static void ro_push(int press)           /* the two rolls asked: the break's, the kick's */
{
    int32_t b = ro_at[0], k = ro_at[1];
    brk_wroll(b < 0 ? 0u : BRK_WROLL(ro_cfg((uint32_t)b) & 15u, ro_start(), ro_n));
    kr_st = (uint8_t)ro_start();
    kr_put(1u, k < 0 ? 0u : KR_W + (ro_cfg((uint32_t)k) & 15u), press);
}
static void ro_said(uint32_t i)          /* (the header: KICK ROLL 1/16T) */
{
    static const char *const T[3] = {"BREAK ROLL", "KICK ROLL", "BREAK + KICK"};
    uint32_t c = ro_cfg(i);
    app_say(T[c >> 4], BRK_ROLL_DIV_NAME[c & 15u]);
}
static void ro_poll(uint32_t keys, uint32_t now)   /* (each pass, after the white keys) who is heard: a key let go before its roll began, another
                                          * held: heard its one step first */
{
    brk_status_t st;
    uint32_t i, w, up;
    int go = 0;
    if (!ro_dn && ro_at[0] < 0 && ro_at[1] < 0 && ro_key < 0)
        return;
    brk_status(&st);
    for (i = 0; i < 16u; i++)
        if (!(keys >> WK[i] & 1u))
            ro_dn &= (uint16_t)~(1u << i);
    for (w = 0; w < 2u; w++) {
        uint32_t m = 0u;
        int32_t a = ro_at[w];
        for (i = 0; i < 16u; i++)
            if (ro_dn >> i & 1u && ro_takes(i, w))
                m |= 1u << i;
        if (a >= 0 && !(m >> a & 1u) && m && (w ? krl.want != 0u : (st.pads >> 30 & 1u) != 0u))
            continue;
        if (a < 0 || !(m >> a & 1u))
            for (a = 15; a >= 0 && !(m >> a & 1u); a--)
                ;
        if (a != ro_at[w]) {
            ro_at[w] = (int8_t)a;
            ro_n += (uint8_t)!w;
            go = 1;
        }
    }
    if (go) {
        ro_push(0);
        ui.redraw |= RG_BLOCKS;
    }
    if (ro_key >= 0 && !(ro_dn >> ro_key & 1u)) {
        for (ro_key = 15; ro_key >= 0 && !(ro_dn >> ro_key & 1u); ro_key--)
            ;
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    up = ro_key >= 0 && (ro_up || now - ro_since >= KEY_SHOW_MS);
    if (up != ro_up) {
        ro_up = (uint8_t)up;
        ui.redraw |= RG_FOOT;
    }
}
/* the settings on K1 to K4: key i's (held.c HELD[]), i 16 the page's */
static const char *ro_name(uint32_t i, uint32_t k)
{
    if (i > 15u)
        return k ? home_name(k) : "START";
    return !k ? "RATE" : k == 1u ? "ROLLS" : k == 3u && ro_takes(i, 0u) ? "DECAY" : 0;   /* (DECAY: the break's; else that knob stays the page's) */
}
static void ro_value(uint32_t i, uint32_t k, char *t)
{
    uint32_t c = ro_cfg(i);
    if (i > 15u && k)
        home_value(k, t);
    else if (k == 3u)
        roll_decay_text(set.pads.roll_decay, t);
    else
        text_cat(t, i > 15u ? RS_NAME[ro_start()] : k ? ROLL_THRU_NAME[c >> 4] : BRK_ROLL_DIV_NAME[c & 15u]);
}
static void ro_turn(uint32_t i, uint32_t k, int32_t d)
{
    uint32_t c = ro_cfg(i), o = 0u;
    if (i > 15u && k) {
        home_turn(k, d);
        return;
    }
    if (i > 15u) {                       /* (START: NOW, NEXT GRID, NEXT 1/8, NEXT BEAT) */
        while (o < BRK_RS_N - 1u && RS_ORD[o] != ro_start())
            o++;
        ro_put(0u, RO_TAG | RS_ORD[clamp((int32_t)o + d, 0, (int32_t)BRK_RS_N - 1)]);
        app_say("ROLLS START", RS_NAME[ro_start()]);
    } else {
        if (k == 3u) {
            set.pads.roll_decay = knob_f(set.pads.roll_decay, d, 0.02f, -0.9f, 0.9f);
            changed();
        } else if (k == 1u)
            ro_put(1u + i, (c & 15u) | (uint32_t)clamp((int32_t)(c >> 4) + d, 0, 2) << 4);
        else if (!k) {                   /* (RATE: longest to shortest, the triplets last) */
            while (o < BRK_ROLL_DIVS - 1u && BRK_ROLL_ORDER[o] != (c & 15u))
                o++;
            ro_put(1u + i, (c & 0x30u) | BRK_ROLL_ORDER[clamp((int32_t)o + d, 0, (int32_t)BRK_ROLL_DIVS - 1)]);
        }
        ro_up = 1u;
        if (k < 2u)
            ro_said(i);
        ui.redraw |= RG_BLOCKS | RG_FOOT;
    }
    ro_push(0);
}
static void ro_new(void)                 /* (SEL pressed while a key is held, as on PERFORM: that key as it started) */
{
    char t[8] = "KEY ";
    ro_put(1u + (uint32_t)ro_key, ro_first((uint32_t)ro_key));
    ro_push(0);
    ro_up = 1u;
    int_text(ro_key + 1, t + 4);
    app_say(t, KEY_NEW);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}

/* its door */
static const char *rd_name(uint32_t p, uint32_t k) { (void)p; return ro_name(16u, k); }
static void rd_value(uint32_t p, uint32_t k, char *t) { (void)p; ro_value(16u, k, t); }
static float rd_norm(uint32_t p, uint32_t k) { (void)p; return k ? home_norm(k) : -1.0f; }
static void rd_turn(uint32_t p, uint32_t k, int32_t d) { (void)p; ro_turn(16u, k, d); }
static int rd_white(uint32_t i, uint32_t down)
{
    uint32_t w;
    if (i > 15u || !down)                /* (its release: ro_poll sees it) */
        return 1;
    ro_dn |= (uint16_t)(1u << i);
    for (w = 0; w < 2u; w++)
        if (ro_takes(i, w))
            ro_at[w] = (int8_t)i;
    ro_n++;
    ro_key = (int8_t)i;
    ro_since = plat_ms();
    ro_up = 0u;
    ro_push(1);
    ro_said(i);
    return 1;
}
static uint32_t rd_lit(const brk_status_t *st)   /* KICKS' lights the other way round: 2 4 .. 16 lit, 1 3 .. 15 off, the glow and all; those heard blink */
{
    uint32_t w, m = 0x5555FFFFu;
    (void)st;
    kk_ref = 0xAAAAu;
    for (w = 0; w < 2u; w++)
        if (ro_at[w] >= 0) {
            uint32_t b = 1u << ro_at[w];
            if (kk_act < 0)
                kk_act = ro_at[w];
            m = (m & ~(b << 16)) | b | (plat_ms() / 125u & 1u ? 0u : b << 16);
        }
    return m;
}
LC_NOINLINE static void rd_draw(const brk_status_t *st, uint32_t now)   /* the sixteen: its time, its hits in a beat, what it rolls; lit, it is
                                          * heard; framed, held (noinline: the checker names it) */
{
    static const char *const T[3] = {"BRK", "KICK", "BOTH"};
    uint32_t i, w, j;
    char t[4];
    (void)st, (void)now;
    for (w = 0; w < 2u; w++) {
        cv_begin(240, 52, C_BLACK);
        for (i = w * 8u; i < w * 8u + 8u; i++) {
            int32_t x = 1 + (int32_t)(i % 8u) * 30, on = ro_at[0] == (int8_t)i || ro_at[1] == (int8_t)i;
            uint16_t ground = on ? C_BLOCK_HI : C_BLOCK;
            uint32_t c = ro_cfg(i), e = RO_48[c & 15u];
            cv_rect(x, 0, 28, 50, ro_dn >> i & 1u ? C_WHITE : ground);
            if (ro_dn >> i & 1u)
                cv_rect(x + 2, 2, 24, 46, ground);
            text_fit(&FONT_T, x + 1, 3, 26, 10, BRK_ROLL_DIV_NAME[c & 15u], on ? C_BLACK : C_WHITE, 0);
            cv_rect(x + 3, 15, 22, 7, on ? skin_rgb(SKIN_RGB[skin_idx()][4], 75u) : C_BLACK);
            for (j = 0; j < 48u; j += e)
                cv_rect(x + 3 + (int32_t)(j * 22u / 48u), 15, e > 8u ? 2 : 1, 7, on ? C_BLACK : C_HI);
            text_fit(&FONT_T, x + 1, 24, 26, 10, T[c >> 4], on ? C_BLACK : C_GRAY, 0);
            int_text((int32_t)i + 1, t);
            text_in(x + 2, 35, 24, 13, t, on ? C_BLACK : C_AMB, 0, 1);
        }
        cv_blit(0, 88u + w * 52u);
    }
}
static const page_t RO_DOOR = {.say = RO_SAY, .name = rd_name, .value = rd_value, .norm = rd_norm, .turn = rd_turn, .white = rd_white, .lit = rd_lit,
    .draw = rd_draw};
#ifdef PLAT_HOST
static int ro_probe(const char *name, int *v)   /* (host.c PROBE[]) robrk, rokick: the key that rolls the break, the kick, 1..16, 0 none; roll1..16:
                                          * its rate | what it rolls << 4; rostart: 0 NEXT GRID, 1 NOW, 2 NEXT 1/8, 3 NEXT BEAT; ronow, roslice, rorep:
                                          * the break's roll as heard, 1 + its rate (0 none; + 32: another waits), its slice + 1, its repeats; kroll:
                                          * the kick's, 8 + its rate (+ 256 x the one waiting) */
{
    brk_status_t st;
    brk_status(&st);
    if (!strcmp(name, "robrk") || !strcmp(name, "rokick"))
        *v = ro_at[name[2] == 'k'] + 1;
    else if (!strcmp(name, "ronow"))
        *v = st.roll_slice < 0 ? 0 : 1 + st.roll_div + 32 * (int)(st.pads >> 30 & 1u);
    else if (!strcmp(name, "roslice"))
        *v = st.roll_slice + 1;
    else if (!strcmp(name, "rorep"))
        *v = st.roll_slice < 0 ? 0 : (int)st.roll_n;
    else if (!strcmp(name, "rostart"))
        *v = (int)ro_start();
    else if (!strcmp(name, "kroll"))
        *v = krl.on | krl.want << 8;
    else if (!strncmp(name, "roll", 4) && atoi(name + 4) > 0 && atoi(name + 4) < 17)
        *v = (int)ro_cfg((uint32_t)atoi(name + 4) - 1u);
    else
        return 0;
    return 1;
}
static int ro_cmd(const char *cmd, const char *a, const char *b)   /* (host.c CMD[]) roset KEY BYTE: that key's byte (KEY 0: START) */
{
    if (strcmp(cmd, "roset"))
        return 0;
    ro_put((uint32_t)atoi(a) % 17u, atoi(a) % 17 ? (uint32_t)atoi(b) : RO_TAG | ((uint32_t)atoi(b) & 3u));
    return 1;
}
#endif
