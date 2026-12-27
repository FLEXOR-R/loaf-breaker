/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER, MOTEUR 2's MAKE, P's second part (22 Dec 2026, FLEXOR: "vraiment tailler des kicks pour aller dans des
 * sonorités ... diverses et variées"; "différents modes de kick"; of the DICE "j'aime pas trop la notion de hasard ... mais
 * implémente le dans la custom"). (Part of app.c's unity: kick2.c includes it, the CUSTOMs' alone, LB_KM2.)
 * A kick in two halves: its BASE (what makes the sound: the layers, the drop, the modes of SUB, PUNCH, HIT) and its DIRT
 * (what is done to it: PRE EQ, drive, DISTO, SCREAM, SUB SPLIT, WRECK, GLUE). K1 and K2 each a list, the kick's OWN half,
 * as it came, at the left end: any base through any dirt, every pair at the same loudness (MK_TRIM). K3 DARK / RAW. K4 DICE:
 * right another kick (a base, a dirt, both moved a little), left the ones before, down to the kick as it was: a throw is a
 * number, the same kick each time it comes back. A list's half with its switches on, as a PRESET's (0.9.40); its loudness
 * the kick's own as it came (LEVEL's measure, taken while MAKE is shown). Never touched: the volume, NOTE, TUNE, END, GATE, ROLL
 * SUB, AIR, FX1, FX2, the knobs' functions. SOUND's K1, PRESET, is here too (24 Dec 2026): the same OWN at its left end. */

/* a setting of the kick playing: its store and its place there, MK_F: a float 0..1 (its value a percent) */
enum { MS_KICK, MS_SYN, MS_LAB, MS_X2, MS_PX, MS_WR, MS_PS, MS_WV, MS_ME, MS_SRC, MS_KEQ, MS_CSUB, MS_BASS, MS_MORPH, MS_N };
#define MK_F 0x80u
#define MK_KEEP 0x40u                    /* (a type, a mode, a switch: never moved by DICE) */
#define MK_MID 0x20u                     /* (its middle its nothing: the KICK EQ's) */
#define MKE(n) {MS_KEQ | MK_F | MK_MID, 4u * (n)}
#define MKO(t, m) (uint8_t)__builtin_offsetof(t, m)
#define MKL(l, m) {MS_KICK | MK_F, (uint8_t)(sizeof(kick_layer_t) * (l) + __builtin_offsetof(kick_layer_t, m))}
#define MKB(l, n) {MS_KICK, (uint8_t)(sizeof(kick_layer_t) * (l) + __builtin_offsetof(kick_layer_t, rsv) + (n))}
#define MKX(l) {MS_KICK | MK_KEEP, (uint8_t)(sizeof(kick_layer_t) * (l) + __builtin_offsetof(kick_layer_t, fx))}
typedef struct { uint8_t st, off; } mk_f_t;
enum {
    /* the BASE's */
    MKB_SLVL, MKB_SPIT, MKB_SDEC, MKB_STON, MKB_PLVL, MKB_PPIT, MKB_PDEC, MKB_PTON, MKB_GLVL, MKB_GPIT, MKB_GDEC, MKB_GTON, MKB_CLVL,
    MKB_CPIT, MKB_CDEC, MKB_CTON, MKB_DROP, MKB_TIME, MKB_SHAPE, MKB_HOLD, MKB_ASYM, MKB_CURVE, MKB_TOK, MKB_TOKT, MKB_TOKP, MKB_TOKL,
    MKB_SUB, MKB_COL, MKB_PUN, MKB_P0, MKB_P1, MKB_P2, MKB_P3, MKB_HIT, MKB_H0, MKB_H1, MKB_H2, MKB_H3,
    MKB_RUM, MKB_RTIME, MKB_STACK, MKB_RBASS, MKB_RBST, MKB_RBCV, MKB_MORPH, MKB_N,
    /* the DIRT's */
    MKD_SFX = MKB_N, MKD_SFA, MKD_SFB, MKD_SWET, MKD_DRIVE, MKD_DISTO, MKD_DSUB, MKD_FIZZ, MKD_SUS, MKD_DDRV, MKD_DTYPE, MKD_SCRCH,
    MKD_DTAIL, MKD_WPOS, MKD_WTAG, MKD_WSCAN, MKD_SCRM, MKD_SC0, MKD_SC1, MKD_SC2, MKD_PG0, MKD_PG1, MKD_PG2, MKD_PF0, MKD_PF1, MKD_PF2,
    MKD_PQ1, MKD_PQ0, MKD_PQ2, MKD_XO, MKD_XLVL, MKD_XDRV, MKD_XDEC, MKD_H2, MKD_H3, MKD_H4, MKD_H5, MKD_DE0, MKD_DE1, MKD_DE2, MKD_DE3,
    MKD_MG0, MKD_MG1, MKD_MG2, MKD_MG3, MKD_MF0, MKD_MF1, MKD_MF2, MKD_MF3, MKD_MQ0, MKD_MQ1, MKD_MQ2, MKD_MQ3, MKD_PUSH, MKD_CLIP, MKD_OUT,
    MKD_LAST, MKD_WT, MKD_WA, MKD_WTON, MKD_WMIX, MKD_TMODE, MKD_TAMT, MKD_TDRV, MKD_FIX, MKD_FILT, MKD_FTIME,
    MKD_CSUB, MKD_E0, MKD_E1, MKD_E2, MKD_E3, MKD_E4, MKD_E5, MKD_E6, MKD_E7, MKD_EQ0, MKD_EQ1,
    MKD_PFX, MKD_PFA, MKD_PFB, MKD_PWET, MKD_GFX, MKD_GFA, MKD_GFB, MKD_GWET, MKD_CFX, MKD_CFA, MKD_CFB, MKD_CWET, MKD_S2SUB, MKD_S2BRI,
    MKD_S2PSH,
#if LB_KM3
    /* (27 Dec 2026, the second round's four, after all the others: the lists' numbers stay; the SUB's movement on the tempo is the BASE's) */
    MKD_EVO, MKD_LCH, MKD_MOV, MKB_TMP,
#endif
    MK_N
};
static const mk_f_t MK[MK_N] = {
    MKL(0, level), MKL(0, pitch), MKL(0, decay), MKL(0, tone), MKL(1, level), MKL(1, pitch), MKL(1, decay), MKL(1, tone),
    MKL(2, level), MKL(2, pitch), MKL(2, decay), MKL(2, tone), MKL(3, level), MKL(3, pitch), MKL(3, decay), MKL(3, tone),
    {MS_SYN, KS_DROP}, {MS_SYN, KS_TIME}, {MS_SYN, KS_SHAPE}, {MS_SYN, KS_HOLD}, {MS_SYN, KS_ASYM},
    {MS_LAB | MK_KEEP, MKO(kick_lab_t, curve)}, {MS_X2, MKO(kick_x2_t, tok)}, {MS_X2 | MK_KEEP, MKO(kick_x2_t, tok_type)},
    {MS_X2, MKO(kick_x2_t, tok_pitch)}, {MS_X2, MKO(kick_x2_t, tok_len)}, {MS_SRC | MK_KEEP, MKO(kick_src_t, sub)},
    {MS_SRC, MKO(kick_src_t, col)}, {MS_SRC | MK_KEEP, MKO(kick_src_t, punch)}, {MS_SRC, MKO(kick_src_t, p[0])},
    {MS_SRC, MKO(kick_src_t, p[1])}, {MS_SRC, MKO(kick_src_t, p[2])}, {MS_SRC, MKO(kick_src_t, p[3])},
    {MS_SRC | MK_KEEP, MKO(kick_src_t, hit)}, {MS_SRC, MKO(kick_src_t, h[0])}, {MS_SRC, MKO(kick_src_t, h[1])},
    {MS_SRC, MKO(kick_src_t, h[2])}, {MS_SRC, MKO(kick_src_t, h[3])}, {MS_SYN, KS_RUMBLE}, {MS_SYN, KS_RTIME},
    {MS_LAB | MK_KEEP, MKO(kick_lab_t, src)}, {MS_BASS, 1u}, {MS_BASS, 2u}, {MS_BASS, 3u}, {MS_MORPH, 0u},
    MKX(0), MKL(0, fa), MKL(0, fb), MKL(0, wet), {MS_KICK | MK_F, MKO(kick_t, intensity)}, MKB(0, 0), MKB(0, 1), MKB(0, 2), MKB(2, 1),
    MKB(2, 0), {MS_KICK | MK_KEEP, MKO(kick_t, l[2].rsv[2])}, MKB(3, 0), MKB(3, 2), {MS_WV, MKO(kick_wv_t, pos)},
    {MS_WV | MK_KEEP, MKO(kick_wv_t, tag)}, {MS_WV, MKO(kick_wv_t, scan)}, MKB(1, 0), {MS_SRC, MKO(kick_src_t, sc[0])},
    {MS_SRC, MKO(kick_src_t, sc[1])}, {MS_SRC, MKO(kick_src_t, sc[2])}, {MS_PX, MKO(kick_px_t, eq_g[0])},
    {MS_PX, MKO(kick_px_t, eq_g[1])}, {MS_PX, MKO(kick_px_t, eq_g[2])}, {MS_PX, MKO(kick_px_t, eq_f[0])},
    {MS_PX, MKO(kick_px_t, eq_f[1])}, {MS_PX, MKO(kick_px_t, eq_f[2])}, {MS_PX, MKO(kick_px_t, eq_q)},
    {MS_PX, MKO(kick_px_t, eq_qe[0])}, {MS_PX, MKO(kick_px_t, eq_qe[1])}, {MS_PX, MKO(kick_px_t, xo)},
    {MS_PX, MKO(kick_px_t, sg)}, {MS_PX, MKO(kick_px_t, sdrv)}, {MS_PX, MKO(kick_px_t, sdec)}, {MS_PS, MKO(kick_ps_t, hm[0])},
    {MS_PS, MKO(kick_ps_t, hm[1])}, {MS_PS, MKO(kick_ps_t, hm[2])}, {MS_PS, MKO(kick_ps_t, hm[3])},
    {MS_PS | MK_KEEP, MKO(kick_ps_t, de[0])}, {MS_PS, MKO(kick_ps_t, de[1])}, {MS_PS, MKO(kick_ps_t, de[2])},
    {MS_PS | MK_KEEP, MKO(kick_ps_t, de[3])}, {MS_ME, MKO(kick_me_t, g[0])}, {MS_ME, MKO(kick_me_t, g[1])},
    {MS_ME, MKO(kick_me_t, g[2])}, {MS_ME, MKO(kick_me_t, g[3])}, {MS_ME, MKO(kick_me_t, f[0])}, {MS_ME, MKO(kick_me_t, f[1])},
    {MS_ME, MKO(kick_me_t, f[2])}, {MS_ME, MKO(kick_me_t, f[3])}, {MS_ME, MKO(kick_me_t, q[0])}, {MS_ME, MKO(kick_me_t, q[1])},
    {MS_ME, MKO(kick_me_t, q[2])}, {MS_ME, MKO(kick_me_t, q[3])}, {MS_ME, MKO(kick_me_t, push)}, {MS_ME | MK_KEEP, MKO(kick_me_t, clip)},
    {MS_ME, MKO(kick_me_t, out)}, {MS_SRC, MKO(kick_src_t, last)}, {MS_WR | MK_KEEP, MKO(kick_wr_t, type)}, {MS_WR, MKO(kick_wr_t, amt)},
    {MS_WR, MKO(kick_wr_t, tone)}, {MS_WR, MKO(kick_wr_t, mix)}, {MS_LAB | MK_KEEP, MKO(kick_lab_t, mode)},
    {MS_LAB, MKO(kick_lab_t, amt)}, {MS_LAB, MKO(kick_lab_t, drive)}, {MS_SRC | MK_KEEP, MKO(kick_src_t, fix)},
    {MS_LAB, MKO(kick_lab_t, filt)}, {MS_LAB, MKO(kick_lab_t, ftime)}, {MS_CSUB, 0u}, MKE(0u), MKE(1u), MKE(2u), MKE(3u), MKE(4u),
    MKE(5u), MKE(6u), MKE(7u), {MS_PS, MKO(kick_ps_t, keq_q[0])}, {MS_PS, MKO(kick_ps_t, keq_q[1])}, MKX(1), MKL(1, fa), MKL(1, fb),
    MKL(1, wet), MKX(2), MKL(2, fa), MKL(2, fb), MKL(2, wet), MKX(3), MKL(3, fa), MKL(3, fb), MKL(3, wet), MKB(1, 1),
    MKB(1, 2), MKB(3, 1)
#if LB_KM3
    , {MS_SRC | MK_KEEP, MKO(kick_src_t, evo)}, {MS_SRC | MK_KEEP, MKO(kick_src_t, lch)}, {MS_SRC | MK_KEEP, MKO(kick_src_t, mov)},
    {MS_SRC | MK_KEEP, MKO(kick_src_t, tmp)}
#endif
};
#if LB_KM3
#define MK_DN MKB_TMP                    /* (where the DIRT's end) */
#else
#define MK_DN MK_N
#endif
/* the stores of the kick playing: where each is, how far apart the kicks' are (0: the one playing's own), its size */
typedef struct { void *at; uint8_t step, n; } mk_st_t;
static const mk_st_t MK_ST[MS_N] = {
    {&set.kick, 0u, sizeof(kick_t)}, {set.ksyn, 0u, KS_N}, {&klab.cur, 0u, sizeof(kick_lab_t)},
    {kx2.m, sizeof(kick_x2_t), sizeof(kick_x2_t)}, {kx2.px, sizeof(kick_px_t), sizeof(kick_px_t)},
    {set2.kwr, sizeof(kick_wr_t), sizeof(kick_wr_t)}, {set2.kps, sizeof(kick_ps_t), sizeof(kick_ps_t)},
    {kfxm.kwv, sizeof(kick_wv_t), sizeof(kick_wv_t)}, {kfxm.kme, sizeof(kick_me_t), sizeof(kick_me_t)},
    {dx.k, sizeof(kick_src_t), sizeof(kick_src_t)}, {set.keq, 0u, sizeof set.keq}, {&set.csub, 0u, 1u},
    {set.kbass, 0u, sizeof set.kbass}, {&set.kmorph, 0u, 1u}};
#define MK_OWN (sizeof(kick_t) + KS_N + sizeof(kick_lab_t) + sizeof(kick_x2_t) + sizeof(kick_px_t) + sizeof(kick_wr_t) + \
                sizeof(kick_ps_t) + sizeof(kick_wv_t) + sizeof(kick_me_t) + sizeof(kick_src_t) + sizeof set.keq + \
                sizeof set.kbass + 2u)
#include "make2_tab.h"                   /* (MK_BASE, MK_DIRT: their names, their settings; MK_TRIM; tools/make_kicks.py) */
#define MK_NB(h) ((h) ? sizeof MK_DIRT_AT / sizeof MK_DIRT_AT[0] - 1u : sizeof MK_BASE_AT / sizeof MK_BASE_AT[0] - 1u)
#define MK_T0 (-90)                      /* (the loudness MK_TRIM brings every pair to at VOLUME 100 %: tenths of LUFS) */
#define MK_EAR 70                        /* (the same as AUTO GAIN hears it, kps.old[3]'s half dBs, LB_AG: a kick made comes
                                          * out as loud as its own, 160 and 230 BPM, over the pairs: median -0.3, +0.5 dB) */
#define KPRE_REST (sizeof kfxm.k[0] + 9u + 1u + 4u)   /* (kfx_put's, kx_put's three) */
typedef struct {                         /* a kick made, in RAM: the MK_SLOTS made last (a kick left for another and come
                                          * back to: its own half still there) */
    uint8_t k;                           /* which, 1 + it (0 none) */
    uint8_t half[2];                     /* what its BASE and its DIRT are: 0 OWN, 1 + n */
    uint8_t hi;                          /* its switches as they were (set.selk_hi's bits 4-6) */
    uint8_t pre;                         /* what PRESET put over it, 1 + its place on the wheel (0: none; then both halves are 0): a built-in kick, its
                                          * place in KICK_PRESET_ORD, or past them another kick copied */
    int8_t lu;                           /* its own loudness over MK_T0, half dBs (0 not measured) */
    uint16_t dice;                       /* the throw, 0 none */
    uint8_t was[2];                      /* the halves before the first throw: 0's */
    uint32_t seed;                       /* where its throws start */
    uint8_t own[MK_OWN];                 /* the kick as it came, store by store */
    uint8_t rest[KPRE_REST];             /* and what a copy brings besides (COPY K n): its FX section, its knobs' functions */
} mk_t;
#define MK_SLOTS 6u
static mk_t mk_s[MK_SLOTS];              /* (the newest first) */
static mk_t *mk_of(uint32_t k)           /* (kick k's; 0: its own, both halves) */
{
    uint32_t i;
    for (i = 0; i < MK_SLOTS; i++)
        if (mk_s[i].k == 1u + k % KICK_MEMS)
            return &mk_s[i];
    return 0;
}
static mk_t *mk_here(void) { return mk_of(set.kslot); }
static void mk_forget(uint32_t k)
{
    mk_t *m = mk_of(k);
    if (m)
        m->k = 0u;
    k2_was.k = 0u;                       /* (nor the knobs its modes had: P) */
}
static uint8_t *mk_live(uint32_t s) { return (uint8_t *)MK_ST[s].at + MK_ST[s].step * (set.kslot % KICK_MEMS); }
static int mk_own_now(void)              /* (the kick its own, both halves) */
{
    mk_t *m = mk_here();
    return !m || !(m->half[0] | m->half[1]);
}
static uint8_t *mk_owned(mk_t *m, uint32_t s)   /* (store s in `own`) */
{
    uint8_t *p = m->own;
    while (s)
        p += MK_ST[--s].n;
    return p;
}
static void mk_copy(mk_t *m, uint32_t h, int back)   /* (half h's settings into `own`, or back) */
{
    uint32_t f;
    for (f = h ? MKB_N : 0u; f < (h ? MK_DN : MKB_N); f++) {
        uint32_t s = MK[f].st & 15u;
        uint8_t *l = mk_live(s) + MK[f].off, *o = mk_owned(m, s) + MK[f].off;
        memcpy(back ? l : o, back ? o : l, MK[f].st & MK_F ? 4u : 1u);
    }
#if LB_KM3
    if (!h) {                            /* (MKB_TMP, the BASE's last) */
        uint8_t *l = &k2_cur()->tmp, *o = &((kick_src_t *)(void *)mk_owned(m, MS_SRC))->tmp;
        *(back ? l : o) = *(back ? o : l);
    }
#endif
}
/* a half's switches: the BASE's PNC, GRT, CLK and MOD, the DIRT's DST, DRV, SUB, XSB, PEQ, HRM ... and the CPU page's: how
 * 0 kept with its own, 1 back with it, 2 on, as with a PRESET (0.9.40). The other half's are left alone: his own dirt on
 * another base keeps what his black keys took out of it */
static void mk_sw(mk_t *m, uint32_t h, uint32_t how)
{
    kick_ps_t *ps = &set2.kps[set.kslot % KICK_MEMS], *po = (kick_ps_t *)(void *)mk_owned(m, MS_PS);
    kick_px_t *px = kpx_at(set.kslot), *xo = (kick_px_t *)(void *)mk_owned(m, MS_PX);
    uint8_t b = h ? KO2_DEN | KO2_MEQ : KO2_PNC | KO2_GRT | KO2_CLK | KO2_MOD;
    if (!how) {
        xo->xoff2 = (uint8_t)((xo->xoff2 & ~b) | (px->xoff2 & b));
        if (h) {
            xo->xoff = px->xoff;
            m->hi = set.selk_hi & 0x70u;
            memcpy(&po->co_tag, &ps->co_tag, 3u);
        }
        return;
    }
    px->xoff2 = (uint8_t)((px->xoff2 & ~b) | (how == 1u ? xo->xoff2 & b : 0u));
    if (h) {
        px->xoff = how == 1u ? xo->xoff : 0u;
        set.selk_hi = (uint8_t)((set.selk_hi & 0x8Fu) | (how == 1u ? m->hi : 0u));
        memcpy(&ps->co_tag, &po->co_tag, 3u);
        if (how != 1u)
            ps->co_tag = 0u;
    }
}
static void mk_whole(mk_t *m, int swap)  /* (the kick playing, every store, its switches with them, into `own`; swap: the two exchanged; its
                                          * volume every kick's) */
{
    float vol = set.kick.volume;
    uint8_t *p = m->own, *q, x;
    uint32_t s, j;
    for (s = 0; s < MS_N; s++)
        for (q = mk_live(s), j = 0; j < MK_ST[s].n; j++, p++, q++) {
            x = *p;
            *p = *q;
            if (swap)
                *q = x;
        }
    x = m->hi;
    m->hi = set.selk_hi & 0x70u;
    if (swap)
        set.selk_hi = (uint8_t)((set.selk_hi & 0x8Fu) | x);
    set.kick.volume = vol;
}
static mk_t *mk_own(uint32_t h)          /* (half h leaves OWN: as it is now, kept; both were: the kick whole) */
{
    mk_t *m = mk_here();
    uint32_t s;
    if (!m) {                            /* (not made yet: an empty place, or the oldest's) */
        for (s = 0; s < MK_SLOTS - 1u && mk_s[s].k; s++)
            ;
        for (; s; s--)
            mk_s[s] = mk_s[s - 1u];
        m = &mk_s[0];
        memset(m, 0, sizeof *m);
        m->k = (uint8_t)(1u + set.kslot % KICK_MEMS);
        m->seed = plat_ms() * 2654435761u;
    }
    if (!(m->half[0] | m->half[1])) {
        mk_whole(m, 0);
        m->pre = 0u;                     /* (a PRESET's: that kick its own now) */
        /* (its reading; K1 turned before it is whole, its last one or the kick before's: near it; none yet: a built-in's) */
#if LB_AG
        m->lu = (int8_t)clamp(ag_code(set.kslot) ? ag_code(set.kslot) - MK_EAR : 8 + lu_trim(), -24, 24);
#else
        m->lu = (int8_t)clamp(((lu_l1 > -999 ? lu_l1 : -50) + lu_trim() * 5 - MK_T0) / 5, -24, 24);
#endif
    } else if (!m->half[h]) {
        mk_copy(m, h, 0);
        mk_sw(m, h, 0u);
    }
    return m;
}
static uint8_t mut_n;                    /* (TOOLS' MUTATE, kick.c: how many times) */
static uint32_t mk_dices(void) { return mk_here() ? mk_here()->dice : 0u; }
static uint32_t mk_rng;
static uint32_t mk_rand(uint32_t n)
{
    mk_rng = mk_rng * 1664525u + 1013904223u;
    return (mk_rng >> 16) % n;
}
static void mk_none(uint32_t f, uint32_t to)   /* (settings f to `to` of the kick playing at nothing, the KICK EQ's at its middle) */
{
    for (; f < to; f++) {
        uint8_t *d = mk_live(MK[f].st & 15u) + MK[f].off;
        if (MK[f].st & MK_F)
            *(float *)(void *)d = MK[f].st & MK_MID ? 0.5f : 0.0f;
        else
            *d = 0u;
    }
}
static void mk_put(const uint8_t *t, uint32_t f, uint32_t to, uint32_t dice)   /* (a list's, t[f] to t[to]: which, its value) */
{
    for (; f < to; f += 2u) {
        const mk_f_t *m = &MK[t[f]];
        int32_t v = (int8_t)t[f + 1u], r = m->st & MK_MID ? v - 50 : v, w = (r < 0 ? -r : r) * 15 / 100;
        uint8_t *d = mk_live(m->st & 15u) + m->off;
        if (dice && !(m->st & MK_KEEP)) {
            w = (int32_t)mk_rand((uint32_t)(2 * w + 1)) - w;
            v += !(m->st & MK_F) && (w > 0) == (v > 0) ? -w : w;
        }
        if (m->st & MK_F)
            *(float *)(void *)d = (float)clamp(v, 0, 100) * 0.01f;
        else
            *d = (uint8_t)v;
    }
}
/* a half put on the kick: h 0 the BASE, 1 the DIRT; its own, or the list's; DICE: its settings moved by up to 15 % of
 * themselves (not a type, a mode, a switch: MK_KEEP; a whole number only nearer 0: its knob's end never passed) */
static void mk_half(mk_t *k, uint32_t h)
{
    uint32_t n = k->half[h];
    const uint8_t *t = h ? MK_DIRT : MK_BASE;
    const uint16_t *at = h ? MK_DIRT_AT : MK_BASE_AT;
    mk_sw(k, h, n ? 2u : 1u);
    if (!n) {
        mk_copy(k, h, 1);
        return;
    }
    mk_none(h ? MKB_N : 0u, h ? MK_DN : MKB_N);
#if LB_KM3
    if (!h)
        mk_none(MKB_TMP, MK_N);
#endif
    mk_put(t, at[n - 1u], at[n], k->dice);
    if (!h && !set.kbass[1])             /* (REV BASS OFF: its START and CURVE where they rest, 37 % BEAT and SHARP, for the day it is turned) */
        set.kbass[2] = set.kbass[3] = 50u;
}
static void mk_value(uint32_t id, char *t)
{
    const mk_t *m = mk_here();
    uint32_t h = id - K2_BASE, n = m ? h < 2u ? m->half[h] : m->dice : 0u;
    int32_t v = k2_cur()->dark;
    t[0] = 0;
    if (id == K2_DARK) {
        text_cat(t, v < 0 ? "DARK " : v ? "RAW " : "0");
        if (v)
            int_text(v < 0 ? -v : v, t + text_n(t));
    } else if (!n)
        text_cat(t, "OWN");
    else if (h < 2u)
        text_cat(t, h ? MK_DIRT_NAME[n - 1u] : MK_BASE_NAME[n - 1u]);
    else
        int_text((int32_t)n, t);
}
static float mk_norm(uint32_t id)
{
    const mk_t *m = mk_here();
    uint32_t h = id - K2_BASE;
    if (id == K2_DARK)
        return ((float)k2_cur()->dark + 100.0f) * 0.005f;
    return !m ? 0.0f : h < 2u ? (float)m->half[h] / (float)MK_NB(h) : m->dice ? 1.0f : 0.0f;
}
static void mk_dark_in(uint32_t id, uint8_t i, int32_t d)
{
    kick_src_t *s = k2_cur();
    int32_t v = (int32_t)s->dark, n = clamp(v + d * 2, -100, 100);
    (void)id;
    (void)i;
    s->dark = (int8_t)(v && (v > 0) != (n > 0) ? 0 : n);   /* (its middle: stopped there) */
}
static void mk_trim(mk_t *m)             /* (the halves in: the kick's TRIM, its own's or the pair's) */
{
    kick_ps_t *ps = &set2.kps[set.kslot % KICK_MEMS];
    uint32_t j;
    int32_t v = 0;
    memcpy(ps->old, ((kick_ps_t *)(void *)mk_owned(m, MS_PS))->old, 2u);
    if (!m->half[1])
        return;
    /* (a list's DIRT: the pair's TRIM, as loud as the kick was; through the kick's own BASE (23 Dec 2026: -6 .. +9 LU off till
     * then) that DIRT's mean; else the kick's) */
    for (j = 0; j < MK_NB(0); j++)
        v += MK_TRIM[j][m->half[1] - 1u];
    v = m->half[0] ? MK_TRIM[m->half[0] - 1u][m->half[1] - 1u] : v / (int32_t)MK_NB(0);
    ps->old[0] = LU_TAG;
    ps->old[1] = (uint8_t)(int8_t)clamp(v + m->lu, -48, 24);
}
static void mk_turn(uint32_t id, int32_t d)
{
    uint32_t h = id - K2_BASE, n, j;
    mk_t *m = mk_here();
    if (id == K2_DARK) {
        if (sk_quiet || !off_turn(0x300u + id, id, 0, d, mk_dark_in, k2_val_in))
            mk_dark_in(id, 0, d);
        return;
    }
    j = m ? h < 2u ? m->half[h] : m->dice : 0u;
    n = (uint32_t)clamp((int32_t)j + (d > 0 ? 1 : -1), 0, h < 2u ? (int32_t)MK_NB(h) : 999);
    if (n == j)
        return;                          /* (an end of the list: the kick as it is, what was turned by hand on it too) */
    m = mk_own(h == 1u);
    if (h < 2u) {
        if (m->dice) {                   /* (a throw left: its other half as the list has it, what its name says) */
            m->dice = 0u;
            mk_half(m, h ^ 1u);
        }
        m->half[h] = (uint8_t)n;
        mk_half(m, h);
    } else {                             /* (throw n: its number its kick; 0: the halves before the first) */
        (void)mk_own(1u);
        if (!m->dice)
            memcpy(m->was, m->half, 2u);
        m->dice = (uint16_t)n;
        mk_rng = m->seed + n * 0x9E3779B9u;
        for (j = 0; j < 2u; j++)
            m->half[j] = (uint8_t)(n ? 1u + mk_rand(MK_NB(j)) : m->was[j]);
        mk_half(m, 0u);
        mk_half(m, 1u);
    }
    mk_trim(m);
    k2_was.k = 0u;                       /* (the modes' knobs left on the kick before: not this one's) */
    mut_n = 0u;                          /* (nor MUTATE's undo) */
}
/* SOUND's K1, PRESET (24 Dec 2026, S2): OWN, then the eleven built-in kicks, KICK_PRESET_ORD's, then the nineteen other kicks, COPY K1..K20 (gone
 * from the wheel that day for SEL + ARP; back 27 Dec 2026, FLEXOR: "dans les presets de kick je n'ai plus copy kick"), an end each side. The first one put on a kick keeps it whole, as it is in hand, in MAKE's place: OWN gives it back to the
 * last byte. One place, so each wheel's OWN is the kick as it was before that wheel: a BASE turned over a built-in makes that one its OWN,
 * a PRESET over a kick made keeps the kick made. A built-in is itself whatever kick it is put on: every layer and its effect, DRIVE, its SYNTH
 * and its LAB, its KICK EQ, and no stage, mode, CLEAN SUB, BASS or MORPH left of the other's (they stayed, and the KICK EQ's LEVEL and FREQ,
 * while there was no OWN); its volume, its steps, FX1, FX2 and its knobs' functions are not the sound's: kept */
static uint32_t kpre_n(void) { return mk_here() ? mk_here()->pre : 0u; }
#define KPRE_CP (KICK_PRESETS_ON + 1u)   /* (COPY K1's place) */
static void kpre_text(char *t)
{
    uint32_t n = kpre_n();
    text_cat(t, n >= KPRE_CP ? "COPY K" : n ? KICK_PRESET_NAME[KICK_PRESET_ORD[n - 1u]] : "OWN");
    if (n >= KPRE_CP)
        int_text((int32_t)(n - KPRE_CP + 1u), t + text_n(t));
}
static float kpre_norm(void) { return (float)kpre_n() / (float)(KICK_PRESETS_ON + KICK_MEMS); }
/* what a copy brings that a built-in leaves alone, FX1, FX2, the knobs' functions: this kick's own put by before the first copy, back after the
 * last (through its memory's place, written again when the kick is left or saved) */
static void kpre_rest(mk_t *m, int back)
{
    uint32_t k = set.kslot % KICK_MEMS, s, j;
    uint8_t *const at[4] = {(uint8_t *)&kfxm.k[k], kx_at(k), kxh_at(k), set2.skxm[k]};
    static const uint8_t N[4] = {sizeof kfxm.k[0], 9u, 1u, 4u};
    uint8_t *o = m->rest;
    if (!back) {
        kfx_put(k);
        kx_put(k);
    }
    for (s = 0; s < 4u; s++)
        for (j = 0; j < N[s]; j++, o++)
            *(back ? at[s] + j : o) = *(back ? o : at[s] + j);
    if (back) {
        kfx_get(k);
        kx_get(k);
    }
}
static void kpre_is(uint32_t p)          /* (the kick playing the built-in one p, KICK_PRESET's number: itself, as above) */
{
    uint32_t s;
    kick_preset(&set.kick, p);
    for (s = MS_SYN; s < MS_N; s++)
        memset(mk_live(s), 0, MK_ST[s].n);
    for (s = 0; s < 8u; s++)
        set.keq[s] = 0.5f;
    set.kbass[2] = set.kbass[3] = 50u;
#if LB_AG
    ag_made(p);
#endif
    klab.cur.pre = (uint8_t)(p + 1u);    /* (the built-in it is, saved with it: 0.9.2) */
    kpre_extra(p);
    set.selk_hi &= 0x8Fu;                /* (0.9.40, FLEXOR: a preset made with its DISTO sounds with it: DST, DRV, SUB on again) */
}
static void kpre_turn(int32_t d)
{
    mk_t *m = mk_here();
    uint32_t j = kpre_n(), n = j, k = set.kslot % KICK_MEMS;
    char t[16];
    do                                   /* (not COPY this one: past it, or where the wheel was, its end) */
        n += d > 0 ? 1u : 0xFFFFFFFFu;
    while (n == KPRE_CP + k);
    if (n >= KPRE_CP + KICK_MEMS)        /* (left of OWN too) */
        n = j;
    if (n != j) {
        if (!j) {
            if (m)                       /* (a kick made: as it is, its own) */
                m->half[0] = m->half[1] = 0u, m->dice = 0u;
            m = mk_own(0u);
        }
        if ((n >= KPRE_CP) != (j >= KPRE_CP))
            kpre_rest(m, n < KPRE_CP);
        m->pre = (uint8_t)n;
        if (!n)
            mk_whole(m, 1);
        else if (n < KPRE_CP)
            kpre_is(KICK_PRESET_ORD[n - 1u]);
        else {
            kick_copy_from(n - KPRE_CP);
            m->k = (uint8_t)(1u + k);    /* (which forgets this one's OWN: not here) */
        }
        ui.kpreset = (uint8_t)kpre_mem(set.kslot);
        k2_was.k = 0u;                   /* (the modes' knobs left on the kick before, MUTATE's undo: not this one's) */
        mut_n = 0u;
#if LB_AG
        ag_came = 1u;
#endif
        changed_fx();
    }
    t[0] = 0;
    kpre_text(t);
    app_say("KICK PRESET", n ? t : "THE KICK AS IT WAS");
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    changed_kick();
}
/* KICK 1 + k made whole (24 Dec 2026, a new FM-1's: factory.c): BASE and DIRT, 1 + their place in the lists (0 its own half), the same
 * bytes as K1 and K2 turned there on it; the kick that was in hand put away first, this one its own now, in hand: whoever goes to another
 * one stores it. Its sound to the engine is the caller's (settings_apply) */
static void mk_make(uint32_t k, uint32_t base, uint32_t dirt)
{
    mk_t *m = 0;
    uint32_t h;
    kick_mem_go(k);
    for (h = 0; h < 2u; h++) {
        m = mk_own(h);
        m->dice = 0u;
        m->half[h] = (uint8_t)(h ? dirt : base);
        mk_half(m, h);
    }
    mk_trim(m);
    mk_forget(k);
}
#ifdef PLAT_HOST
/* a scenario's (host.c CMD[], PROBE[]): mkmake K B+D: KICK K made by BASE B through DIRT D (1.. in the lists, 0 its own half). memhash
 * keep|same|other K: KICK K as its memory has it, every byte (the one playing put away first): kept, the same as when it was, or not. kfn K N:
 * SEL + K turns function N (selk.c SK_NAME's place) on the kick playing, as a save has it */
static int host_fails;                   /* (host.c's) */
static uint32_t selk_fn(uint32_t knob);  /* (selk.c) */
static void sk_code_set(uint32_t kn, uint32_t code);
static uint32_t mem_hash(uint32_t k)
{
    const void *at[] = {kmem_at(k), ksmem_at(k), klmem_at(k), kx_at(k), kxh_at(k), &kfxm.k[k], kx2_at(k), kpx_at(k), &set2.kwr[k],
                        &set2.kps[k], kwv_at(k), kme_at(k), k2_at(k)};
    const uint32_t n[] = {__builtin_offsetof(kick_t, volume), KS_N, sizeof(kick_lab_t), 9u, 1u, sizeof kfxm.k[0], sizeof(kick_x2_t), sizeof(kick_px_t),
                          sizeof(kick_wr_t), sizeof(kick_ps_t), sizeof(kick_wv_t), sizeof(kick_me_t), sizeof(kick_src_t)};
    uint32_t h = 2166136261u, i, j;
    if (k == set.kslot) {
        kick_t v = *kmem_at(k);
        *kmem_at(k) = set.kick;
        kmem_at(k)->volume = v.volume;   /* (every kick's) */
        memcpy(ksmem_at(k), set.ksyn, KS_N);
        *klmem_at(k) = klab.cur;
        kx_put(k);
        kfx_put(k);
    }
    for (i = 0; i < sizeof n / sizeof n[0]; i++)
        for (j = 0; j < n[i]; j++)
            h = (h ^ ((const uint8_t *)at[i])[j]) * 16777619u;
    return h;
}
static pat_t *pat_now(void);
static int mk_cmd(const char *cmd, const char *a, const char *b)
{
    static uint32_t kept[KICK_MEMS];
    unsigned base = 0u, dirt = 0u;
    uint32_t h, k;
    int bad;
    if (!strcmp(cmd, "mkmake")) {
        if (sscanf(b, "%u+%u", &base, &dirt) != 2 || base > MK_NB(0) || dirt > MK_NB(1)) {
            host_fails++;
            printf("FAIL mkmake %s %s\n", a, b);
            return 1;
        }
        mk_make((uint32_t)atoi(a) - 1u, base, dirt);
        changed_fx();
        return 1;
    }
    if (!strcmp(cmd, "solo")) {          /* solo BPM HHHH: the kicks alone at that tempo, on these steps of every bar (bit 0 step 1) */
        set.tempo_x10 = (uint16_t)(atoi(a) * 10);
        set.brk_level = 0u;
        for (k = 0; k < 4u; k++)
            kick_bar_set(pat_now(), k, (uint32_t)strtoul(b, 0, 16));
        pat_lanes_out();
        settings_apply();
        return 1;
    }
    if (!strcmp(cmd, "kfn")) {
        k = ((uint32_t)atoi(a) - 1u) & 3u;
        sk_code_set(k, 0u);              /* (given nothing until now: selk_fn says its own there) */
        for (h = 0; h < 255u && selk_fn(k) != (uint32_t)atoi(b); h++)
            sk_code_set(k, h);
        host_fails += h == 255u;
        printf("%s SEL + K%s function %s\n", h == 255u ? "FAIL" : "  ok", a, b);
        return 1;
    }
    if (strcmp(cmd, "memhash"))
        return 0;
    k = ((uint32_t)atoi(b) - 1u) % KICK_MEMS;
    h = mem_hash(k);
    bad = strcmp(a, "keep") && (h == kept[k]) != !strcmp(a, "same");
    if (!strcmp(a, "keep"))
        kept[k] = h;
    host_fails += bad;
    printf("%s KICK %s %s\n", bad ? "FAIL" : "  ok", b, a);
    return 1;
}
/* mem12.sub, .punch, .hit, .col, .trim, .own, .read: KICK 12's, whichever is playing: MOTEUR 2's modes, COLOUR, its TRIM (half dBs), THIS
 * KICK (dB), its reading by AUTO GAIN's ear (half dBs, 0 none), .lev how loud it comes out, LEVEL's bar (tenths of dB); LB_KM3: .evo .lch .tmp
 * .mov, 0..255, and k2evo k2lch k2tmp k2mov the kick playing's. levapart: the loudest
 * of the twenty over the quietest, by those bars (999 one of them not heard yet). mkpre: SOUND's PRESET, 0 OWN, 1 + its place */
static int mk_probe(const char *name, int *v)
{
    static const char *const N[] = {"sub", "punch", "hit", "col", "trim", "own", "read", "evo", "lch", "tmp", "mov"};
    unsigned k;
    char f[8];
    uint32_t i;
    if (!strcmp(name, "mkpre")) {
        *v = (int)kpre_n();
        return 1;
    }
#if LB_KM3
    for (i = 0; !strncmp(name, "k2", 2) && i < 4u; i++)
        if (!strcmp(name + 2, N[7u + i])) {
            *v = (&k2_cur()->evo)[i];
            return 1;
        }
#endif
#if LB_AG
    if (!strcmp(name, "levapart")) {
        int32_t lo = 0, hi = 0, l;
        for (*v = 999, i = 0; i < KICK_MEMS; i++) {
            if (!ag_code(i))
                return 1;
            l = ag_lev(i, 1);
            lo = !i || l < lo ? l : lo;
            hi = !i || l > hi ? l : hi;
        }
        *v = hi - lo;
        return 1;
    }
#endif
    if (sscanf(name, "mem%u.%7s", &k, f) != 2 || k - 1u >= KICK_MEMS)
        return 0;
#if LB_AG
    if (!strcmp(f, "lev")) {
        *v = ag_lev(k - 1u, 1);
        return 1;
    }
#endif
    {
        const kick_src_t *s = k2_at(k - 1u);
        const kick_ps_t *p = &set2.kps[k - 1u];
        const int V[] = {s->sub, s->punch, s->hit, s->col, p->old[0] == LU_TAG ? (int8_t)p->old[1] : 0, (int8_t)p->old[4], p->old[3] & 127
#if LB_KM3
                         , s->evo, s->lch, s->tmp, s->mov
#endif
                        };
        for (i = 0; i < sizeof V / sizeof V[0]; i++)
            if (!strcmp(f, N[i])) {
                *v = V[i];
                return 1;
            }
    }
    return 0;
}
#endif
