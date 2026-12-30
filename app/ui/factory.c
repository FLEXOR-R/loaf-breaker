/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: what a new FM-1 has in it, and one after RESET ALL (24 Dec 2026): over the defaults, which stay 0.9.138's
 * (settings_defaults, bk_defaults: what an older save is completed with, and the simulator's start). A function an object, each
 * filled by the step that knows it (SPEC 4.1); RESET's items call the ones they name. They write what is saved, nothing else: whoever
 * calls them applies it (settings_apply, pat_apply, split_push, break_ask). (Part of app.c's unity.) */

/* FACT_HIS (26 Dec 2026, FLEXOR, on their own settings of 23 December, which a new FM-1 had until VERSION 11: "il y a des paramètres à moi que tu as laissés, et
 * ça, il faut absolument pas le faire. Il faut revenir au même principe que les paramètres de base"): the mix, the black keys' layers, the knobs, CHAOS,
 * the lights as they play them: the CUSTOMs' alone. The public's new FM-1 is 0.9.137's, plain: DUCK CROSS BRK MIX CHAOS off, every level as it came */
#define FACT_HIS LB_CUSTOM
/* KICK 1-20 (24 Dec 2026): 1-11 the built-in ones; 12-20 nine that MAKE makes, FK their BASE << 4 | DIRT, 1 + their places in its lists
 * (tools/make_kicks.json). FLEXOR, 24 Dec: "s'il n'y a pas de sub et si ça gronde pas derrière [...] ça a pas trop d'intérêt": each one's
 * SUB is there up to the next kick and moves, at 160 and at 230 BPM, whole and with DRV DST PEQ XSB MEQ off; no two the same kick.
 * FL, by hand, is THIS KICK in dB: as loud as one another to AUTO GAIN's ear (LEVEL's bars: 1 dB apart at 170 BPM, 1.5 at 175, a new
 * FM-1's tempo, 13 without it; 2 to 2.5 at 180 to 230: the tails move with it), and as loud as they go so (25 Dec 2026: 1 dB more, the
 * kick over the break): the plain 909 and TECHNO, two round waves, have THIS KICK at its end, +6, and 2 dB more TRIM */
#define FACT_KM2 (LB_KM2 && LB_AG)
#if FACT_KM2
static const uint8_t FK[9] = {0x4Au, 0x7Bu, 0x34u, 0x5Au, 0x9Au, 0xA5u, 0xBAu, 0xC4u, 0x8Au};
static void fact_kick(uint32_t k)        /* KICK 1 + k as it came, in hand: its volume, FX1, FX2 and knobs' functions kept (RESET, THIS KICK) */
{
    static const uint8_t FR[9] = {82, 88, 81, 82, 86, 81, 77, 86, 84};   /* how loud AUTO GAIN hears them (170 and 230 BPM; ag_made's, as good
                                          * as heard until each has played: LEVEL's twenty bars there, AUTO GAIN right at once) */
    static const int8_t FL[KICK_MEMS] = {6, -3, 6, -3, -2, 2, -3, 2, -3, -2, 2, -2, -5, -2, -3, -5, -2, 0, -4, -4};
    kick_mem_go(k);
    kpre_is(kmem_pre(k));
    if (k > 10u) {
        ag_ps(k)->old[3] = 0u;           /* (its TRIM the pair's own, whatever was heard there) */
        mk_make(k, FK[k - 11u] >> 4, FK[k - 11u] & 15u);
        ag_ps(k)->old[1] += 12u;         /* (6 dB more into the first limiter, taken back below: the hit held, the SUB behind it nearer) */
        ag_ps(k)->old[3] = (uint8_t)(128u | FR[k - 11u]);
    } else if (!(k & ~2u)) {
        ag_ps(k)->old[0] = LU_TAG;
        ag_ps(k)->old[1] = 4u;
        ag_ps(k)->old[3]++;
    }
    ag_ps(k)->old[4] = (uint8_t)FL[k];
}
#endif
static void fact_kicks(void)             /* (and the kick in hand: KICK 4, ROTTERDAM, 0.9.137's; the CUSTOMs' KICK 14, TERROR + SOLID) */
{
#if FACT_KM2
    uint8_t d = set_dirty;
    uint32_t k;
    for (k = 0; k < KICK_MEMS; k++)
        fact_kick(k);
    kick_mem_go(FACT_HIS ? 13u : 3u);
    set_dirty = d;
#endif
}
static void fact_drums(void) { drum_kits(); }   /* the snare's, the hat's and the clap's ten memories: KIT 1-10 (perc.c) */
static void fact_fx(void)                /* FX's four slots empty, their tabs FX1 to FX4 (26 Dec 2026, FLEXOR: "les FX soient vides ... FX1, FX2, FX3, FX4";
                                          * VERSION 12 to 17: DRIVE CRUNCH EQ COMP, off); SPACE OFF */
{
    uint32_t k;
    for (k = 0; k < BRK_FX_SLOTS; k++) {
        brk_mbc_defaults(&set.mbc[k]);
        fx_new(k, FXT_EMPTY, 0);
    }
    memset(set2.space, 0, sizeof set2.space);
}
#if FACT_HIS
static void fact_mix(void)               /* LFO's five tabs as FLEXOR had them on 23 Dec 2026: BREAK 55, DUCK 32 % 52 ms NO SNARE, the snare +6 dB ON 5+13,
                                          * CROSS 20 % 200 / 200 ms on it, FILTERS SMOOTH */
{
    fact_fx();
    set.brk_level = 55u;
    set.kick.volume = set.perc.volume = 1.0f;
    set.duck = 32u;
    set.duck_rel = 26u;
    tk_put(1u);
    bmx_tag();
    bmx_b[1] = 76u;
    bmx_b[3] = bmx_last = 5u;
    xb_tag();
    set2.ptest[1] = 4u;
    set2.ptest[2] = set2.ptest[3] = XB_N - 1u;
    set2.ptest[4] = 3u;
    ft_put(5u);
}
static void fact_knobs(void)             /* SEL + K1-K4 on the kick in hand (a kick's own four; RESET, THIS KICK): DRIVE TYPE DECAY DISTO */
{
    static const uint8_t F[4] = {5u, 6u, 10u, 3u};
    uint32_t k;
    for (k = 0; k < 4u; k++)             /* (the switches of set.selk_hi, bits 4-6, stay the kick's) */
        sk_give(k, F[k]);
}
#else
static void fact_mix(void)               /* (LFO's tabs flat: def_mix's; LEVELS 28 Dec 2026, FLEXOR: "Il faut qu'une machine neuve commence sur 80% pour le
                                          * break, 100% pour le kick et 100% pour le drum": 100 80 80 before) */
{
    fact_fx();
    set.brk_level = 80u;
    set.kick.volume = set.perc.volume = 1.0f;
}
static void fact_knobs(void)             /* (SEL + K1-K4 on the kick in hand: none given, 26 Dec 2026, FLEXOR: "les knobs, ils ne font rien en SEL ni en REC") */
{
    uint32_t k;
    for (k = 0; k < 4u; k++)
        sk_code_set(k, SK_NO);
}
#endif
/* the black keys (ovl.c KY_FACT; LAYOUT's card says LOAF while YOURS holds them), written as a layout of the player's own, which 0.9.138 plays too:
 * the kick's switch, KIL, on the last (26 Dec 2026, FLEXOR: "le layout par défaut comme étant celui de Chopa", "l'interrupteur de kick
 * tout à droite sur la dernière touche noire, mais il faut que ce soit un latch"), nothing with SEL nor REC: the player's to give. The CUSTOMs: FLEXOR's
 * three layers of 23 December key for key, REC + K1-K4, SEL + K1-K4 on the twenty kicks (SPEC 3.1) */
static void fact_keys(void)
{
    uint32_t k;
#if KY_LOAFS
#if FACT_HIS
    static const uint8_t RK[4] = {24u, 27u, 19u, 30u};   /* (PRE MID, its FREQ, DRUM FLT, X FREQ: 1 + SK_*) */
#endif
    uint32_t p;
    set.bkeys.bk[1] = FACT_HIS ? BKP_CUSTOM : BKP_LOAF;   /* (YOURS starts as its copy) */
    for (p = 0; p < 3u; p++)
        for (k = 0; k < (p ? 13u : 11u); k++)
            *ky_at(p, k) = (uint8_t)(KY_FACT[p][k] - !p);
#if FACT_HIS
    for (k = 0; k < 4u; k++) {
        *rl_at(11u + k) = RK[k];
        arpk_set_fx(KY_ARP[k][0], KY_ARP[k][1]);
    }
    kx2.rsv[RL_RSV] |= 1u;               /* (0.9.138's REC MODE BLACK KEYS: the layer heard there too) */
    memset(kx2.px_rsv, 0, 3u);           /* (nothing of YOURS put aside: ui/ovl.c ky_layout) */
    arp_route_set(OV_LOFI, TK_BD);       /* (LO-FI TAKES the break, the drums) */
    set.half_mt_off = 0x38u;             /* (X2 X4 TRI and KIL stop with the finger, KIL MUTES the kicks: one byte) */
#else
    memset(kx2.px_rsv, 0, 3u);
    lay_fx(BKP_LOAF);
    set.half_mt_off = 0x3Cu;             /* (KIL's LATCH: a press the kick is out, a press it is back; X2 X4 TRI while held: 26 Dec 2026, FLEXOR) */
#endif
#else
    set.bkeys.bk[1] = BKP_FLEXOR;
#endif
    set.ovl_amt[OV_CRUSH] = 100u;        /* (EFFECTS' white key 4: at the 70 of before what it adds is 37 dB under the kick and the break:
                                          * nobody hears it; at 100, 17) */
    fact_knobs();
    for (k = 0; k < KICK_MEMS; k++) {
        kx_at(k)[0] = set.selk_asg;
        kx_at(k)[1] = set.selk_asg2;
        *kxh_at(k) = (uint8_t)((*kxh_at(k) & 112u) | (set.selk_hi & 143u));
        memcpy(set2.skxm[k], set2.skx, 4u);
    }
}
#if FACT_HIS
static void fact_chaos(void)             /* what waits behind CHS and SHR (SPEC 3.1, 4.1): CHAOS 40, ROLLS 20, SEED 7, held off by its key; FILL DRILL
                                          * BURST, BY KEY; the GENERATOR at 0 */
{
    static const uint8_t C[4] = {40u, 0u, 20u, 7u};
    memcpy(kx2.chaos, C, sizeof kx2.chaos);
    kx2.ch_tag = CH_TAG;
    kx2.ch_sw = CH_SW | 1u;
    set2.bc[1] = 2u;
    set2.bc[2] = 0u;
    set.gen.complexity = set.gen.roll = set.gen.fill = 0.0f;
    chaos_push();                        /* (settings_apply doesn't) */
}
static void fact_look(void)              /* the screen and the lights (RESET, KEYS AND KNOBS has them from here) */
{
    def_look();
    led_put(0u, LED_GLOWS - 1u);         /* (GLOW 7: the names on the keys read on a dark stage) */
}
#else
static void fact_chaos(void) { }         /* (off: settings_defaults, set2_defaults, reset_all) */
static void fact_look(void) { def_look(); }
#endif
/* the break a new FM-1 plays: the bank's first, AMEN10 135, as it was recorded, AMEN behind the BSQ key (a CUSTOM's: UPDOWN 165, JUNGLE). No pattern is written (FLEXOR, 25 Dec 2026: "pas de
 * pattern déjà écrit, c'est à l'utilisateur de faire ses propres patterns"): P1 to P64 are empty. The eight that were, and RESET's READY SCENES:
 * git show aa089607:app/ui/factory.c */
static void fact_break(void)
{
    uint32_t v;
    char t[16] = "";
    for (v = 0u; v < n_breaks; v++)
        if (FACT_HIS && brk_named(v, "UPDOWN 165"))
            set.brk = (uint8_t)v;
    for (v = 1u; v < PL_SAME; v++) {
        pl_name(v, t);
        if (!memcmp(t, FACT_HIS ? "JUNGLE" : "AMEN\0", FACT_HIS ? 7u : 5u))
            set2.pl_cur = (uint8_t)v;
    }
    pl_bare = 1u;
    set2.pl_off = 2u;                    /* (the BSQ key's switch on; THE BREAK in, as a SAVE notes it) */
}
static void fact_drops(void)             /* DROP 1-8 (SPEC 4.3), eight that differ, in dm_put's order: BARS, PATTERN, its BREAK, CRASH, BUILD KICK, ROLL,
                                          * SWEEP, RISER (half of what is shown), GAP, its KICK, BREAK in the build, GAP KEEPS; NEXT sure to land */
{
#if MS_FACT
    static const uint8_t D[NDROPS][DM_N] = {
        {3u, 0u, 0u, 100u, 0u, DS_SNARE, 0u, 50u, 4u, AKICK_TAG, 0xE9u, DM_NEXT | 1u},
        {1u, DROP_SAME, 0u, 0u, 0u, DS_STUTTER, 2u, 0u, 2u, AKICK_TAG, 0xE0u, DM_NEXT},
        {2u, 0u, 0u, 100u, 0u, DS_CLIMB, 1u, 30u, 4u, AKICK_TAG, 0xE0u, DM_NEXT},   /* (31 Dec 2026: the kick climbs, a FAKE in its GAP) */
        {4u, 0u, 0u, 100u, 0u, DS_BOTH, 0u, 80u, 5u, AKICK_TAG, 0xE9u, DM_NEXT | 1u},
        {3u, 0u, 0u, 100u, 0u, DS_SWEEP, 0u, 0u, 3u, AKICK_TAG | 18u, 0xE1u, DM_NEXT | 2u},
        {2u, 0u, DBRK_NEXT, 100u, 0u, DS_SNARE, 2u, 100u, 0u, AKICK_TAG, 0xE0u, DM_NEXT},
        {1u, 0u, 0u, 100u, 0u, DS_SWEEP, 2u, 0u, 4u, AKICK_TAG, 0xE0u, DM_NEXT},   /* (31 Dec 2026: the record stopped, half a bar of silence, the kick alone) */
        {1u, 0u, 0u, 50u, 0u, DS_RANDOM, 3u, 50u, 6u, AKICK_TAG | AKICK_BANK, 0xE0u | DROLL_RND, DM_NEXT},   /* (by chance: roll, sweep, gap, effect,
                                          * and a kick of the twenty) */
    };
    uint8_t own[DM_N] = {0};
    dm_put(own);
    memcpy(steps.dm, D, sizeof D);
    if (!FACT_HIS)                       /* (DROP 1, the one SEL + ENV plays: 0.9.137's, 26 Dec 2026) */
        memcpy(steps.dm[0], own, DM_N);
    steps.dsel = 0u;                     /* (DROP 1 the one in hand) */
    steps.dtag = DM_TAG;
    dm_get(steps.dm[0]);
    memset(dx.dp, 0, sizeof dx.dp + sizeof dx.rt);
    dx.dp[2][1] = 1u << 3;               /* (DROP 3's FAKE; DROP 7's VINYL for a beat, its ENTRY KICK 1 BAR) */
    dx.dp[6][0] = 1u, dx.dp[6][1] = 1u << 5;
    dx.dp[7][0] = DF_N, dx.dp[7][1] = 1u;   /* (DROP 8's EFFECT by chance, half a bar) */
#endif
}
static void fact_rest(void)
{
    set.novice = 0u;                     /* (one firmware, no mode, no question) */
#if FACT_HIS
    set.tempo_x10 = 1750u;
#endif
    set.auto_save = 1u;
    set.bkeys.bk[BK_VIEW] = 1u;          /* (PERFORM shows its sixteen slices: the long wave is black until something plays) */
    ask_put();                           /* (the TUTORIAL, or JUST PLAY: asked) */
}
static void fact_all(void)
{
    fact_kicks();
    fact_drums();
    fact_mix();
    fact_keys();
    fact_chaos();
    fact_look();
    fact_break();
    fact_drops();
    fact_rest();
}
#ifdef PLAT_HOST
/* ---- a scenario's ear on what leaves the FM-1 (host.c's CMD[] and PROBE[]) ----
 * outdb: how loud since PLAY, tenths of dB (0 a full scale's mean square). take N: what leaves from the next PLAY on is take N (1..48),
 * 16 s at most, heard as five bands every 23 ms; take 0: no more. takeoff, takeback: how far the last take is from take 1, from the one before; takegap: the two nearest of
 * all: tenths of dB from one moment to the same of the other, in the band they differ most in: 0 the same */
#ifndef PLAT_WEB
#define TK_N 48u
#define TK_FR 700u
static float tk[TK_N + 1u][TK_FR][5];
static uint32_t tk_n[TK_N + 1u], tk_at;   /* (its blocks of 1024 samples; the take being made, 0 none) */
static uint8_t tk_run;
static float host_sq, host_n;
static void host_out(const float *l, const float *r, uint32_t n, float g)   /* (the render's, its last word) */
{
    static const float C[4] = {0.0170f, 0.0554f, 0.1925f, 0.5095f};   /* (120, 400, 1500, 5000 Hz) */
    static float lp[4], e[5];
    static uint32_t c;
    static uint8_t was;
    brk_status_t st;
    uint32_t i, j;
    brk_status(&st);
    if (st.playing && !was) {
        host_sq = host_n = 0.0f;
        tk_run = tk_at != 0u;
        c = tk_n[tk_at] = 0u;
        memset(e, 0, sizeof e);
    }
    was = st.playing;
    for (i = 0; i < n; i++) {
        float a = l[i] * g, b = r[i] * g, x = 0.5f * (a + b), v = 0.0f;
        host_sq += a * a + b * b;
        for (j = 0; j < 5u; j++) {
            float y = v;
            if (j < 4u)
                lp[j] += (x - lp[j]) * C[j];
            v = j < 4u ? lp[j] : x;
            e[j] += (v - y) * (v - y);
        }
        if (++c % 1024u == 0u) {
            if (tk_run && tk_n[tk_at] < TK_FR) {
                for (j = 0; j < 5u; j++)
                    tk[tk_at][tk_n[tk_at]][j] = 3.0103f * brk_log2f_c(e[j] * (1.0f / 1024.0f) + 1e-8f);
                tk_n[tk_at]++;
            }
            memset(e, 0, sizeof e);
        }
    }
    host_n += 2.0f * (float)n;
}
static int tk_far(uint32_t a, uint32_t b)   /* (the band they differ most in) */
{
    uint32_t i, j, n = tk_n[a] < tk_n[b] ? tk_n[a] : tk_n[b];
    float m = 0.0f;
    for (j = 0; j < 5u; j++) {
        float d = 0.0f;
        for (i = 0; i < n; i++)
            d += brk_fabsf(tk[a][i][j] - tk[b][i][j]);
        m = d > m ? d : m;
    }
    return n ? (int)(m * 10.0f / (float)n + 0.5f) : 999;
}
#endif
static int fa_cmd(const char *cmd, const char *a, const char *b)
{
    (void)a, (void)b;
#ifndef PLAT_WEB
    if (!strcmp(cmd, "take")) {
        tk_run = 0u;
        tk_at = (uint32_t)atoi(a) % (TK_N + 1u);
        return 1;
    }
#endif
    return 0;
}
static int fa_probe(const char *name, int *v)
{
#ifndef PLAT_WEB
    uint32_t i, k;
    if (!strcmp(name, "outdb")) {
        *v = (int)floorf(30.103f * brk_log2f_c(host_sq / (host_n > 0.0f ? host_n : 1.0f) + 1e-10f) + 0.5f);
        return 1;
    }
    if (!strcmp(name, "takeoff") || !strcmp(name, "takeback")) {
        *v = tk_far(name[4] == 'o' || !tk_at ? 1u : tk_at - 1u, tk_at);
        return 1;
    }
    if (!strcmp(name, "takegap") || !strcmp(name, "takepair")) {   /* (takepair: which two, 100 x the later + the other) */
        uint32_t pair = 0u;
        for (*v = 999, i = 1u; i <= TK_N; i++)
            for (k = 1u; k < i; k++)
                if (tk_n[i] && tk_n[k] && tk_far(i, k) < *v)
                    *v = tk_far(i, k), pair = 100u * i + k;
        if (name[4] == 'p')
            *v = (int)pair;
        return 1;
    }
    if (!strcmp(name, "patall")) {       /* (how many of the sixty-four patterns have something) */
        for (*v = 0, i = 0; i < NPAT_ALL; i++)
            *v += pat_wrote(i) != 0;
        return 1;
    }
#endif
    (void)name, (void)v;
    return 0;
}
#endif
