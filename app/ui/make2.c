/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER, MOTEUR 2's MAKE, P's second part (22 Dec 2026, FLEXOR: "vraiment tailler des kicks pour aller dans des
 * sonorités ... diverses et variées"; "différents modes de kick"; of the DICE "j'aime pas trop la notion de hasard ... mais
 * implémente le dans la custom"). (Part of app.c's unity: kick2.c includes it, the CUSTOMs' alone, LB_KM2.)
 * A kick in two halves: its BASE (what makes the sound: the layers, the drop, the modes of SUB, PUNCH, HIT) and its DIRT
 * (what is done to it: PRE EQ, drive, DISTO, SCREAM, SUB SPLIT, WRECK, GLUE). K1 and K2 each a list, the kick's OWN half,
 * as it came, at the left end: any base through any dirt, every pair at the same loudness (MK_TRIM). K3 DARK / RAW. K4 DICE:
 * right another kick (a base, a dirt, both moved a little), left the ones before, down to the kick's own: a throw is a
 * number, the same kick each time it comes back. What is not in the lists (the volume, the tail's END, GATE, ROLL SUB, AIR,
 * the KICK EQ, FX1, FX2, the knobs' functions) is never touched. */

/* a setting of the kick playing: its store and its place there, MK_F: a float 0..1 (its value a percent) */
enum { MS_KICK, MS_SYN, MS_LAB, MS_X2, MS_PX, MS_WR, MS_PS, MS_WV, MS_ME, MS_SRC, MS_N };
#define MK_F 0x80u
#define MK_KEEP 0x40u                    /* (a type, a mode, a switch: never moved by DICE) */
#define MKO(t, m) (uint8_t)__builtin_offsetof(t, m)
#define MKL(l, m) {MS_KICK | MK_F, (uint8_t)(sizeof(kick_layer_t) * (l) + __builtin_offsetof(kick_layer_t, m))}
#define MKB(l, n) {MS_KICK, (uint8_t)(sizeof(kick_layer_t) * (l) + __builtin_offsetof(kick_layer_t, rsv) + (n))}
typedef struct { uint8_t st, off; } mk_f_t;
enum {
    /* the BASE's */
    MKB_SLVL, MKB_SPIT, MKB_SDEC, MKB_STON, MKB_PLVL, MKB_PPIT, MKB_PDEC, MKB_PTON, MKB_GLVL, MKB_GPIT, MKB_GDEC, MKB_GTON, MKB_CLVL,
    MKB_CPIT, MKB_CDEC, MKB_CTON, MKB_DROP, MKB_TIME, MKB_SHAPE, MKB_HOLD, MKB_ASYM, MKB_CURVE, MKB_TOK, MKB_TOKT, MKB_TOKP, MKB_TOKL,
    MKB_SUB, MKB_COL, MKB_PUN, MKB_P0, MKB_P1, MKB_P2, MKB_P3, MKB_HIT, MKB_H0, MKB_H1, MKB_H2, MKB_H3, MKB_N,
    /* the DIRT's */
    MKD_SFX = MKB_N, MKD_SFA, MKD_SFB, MKD_SWET, MKD_DRIVE, MKD_DISTO, MKD_DSUB, MKD_FIZZ, MKD_SUS, MKD_DDRV, MKD_DTYPE, MKD_SCRCH,
    MKD_DTAIL, MKD_WPOS, MKD_WTAG, MKD_WSCAN, MKD_SCRM, MKD_SC0, MKD_SC1, MKD_SC2, MKD_PG0, MKD_PG1, MKD_PG2, MKD_PF0, MKD_PF1, MKD_PF2,
    MKD_PQ1, MKD_PQ0, MKD_PQ2, MKD_XO, MKD_XLVL, MKD_XDRV, MKD_XDEC, MKD_H2, MKD_H3, MKD_H4, MKD_H5, MKD_DE0, MKD_DE1, MKD_DE2, MKD_DE3,
    MKD_MG0, MKD_MG1, MKD_MG2, MKD_MG3, MKD_MF0, MKD_MF1, MKD_MF2, MKD_MF3, MKD_MQ0, MKD_MQ1, MKD_MQ2, MKD_MQ3, MKD_PUSH, MKD_CLIP, MKD_OUT,
    MKD_LAST, MKD_WT, MKD_WA, MKD_WTON, MKD_WMIX, MKD_TMODE, MKD_TAMT, MKD_TDRV, MKD_FIX, MK_N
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
    {MS_SRC, MKO(kick_src_t, h[2])}, {MS_SRC, MKO(kick_src_t, h[3])},
    {MS_KICK | MK_KEEP, MKO(kick_layer_t, fx)}, MKL(0, fa), MKL(0, fb), MKL(0, wet), {MS_KICK | MK_F, MKO(kick_t, intensity)},
    MKB(0, 0), MKB(0, 1), MKB(0, 2), MKB(2, 1), MKB(2, 0), MKB(2, 2), MKB(3, 0), MKB(3, 2), {MS_WV, MKO(kick_wv_t, pos)},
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
    {MS_LAB, MKO(kick_lab_t, amt)}, {MS_LAB, MKO(kick_lab_t, drive)}, {MS_SRC | MK_KEEP, MKO(kick_src_t, fix)}};
/* the stores of the kick playing: where each is, how far apart the kicks' are (0: the one playing's own), its size */
typedef struct { void *at; uint8_t step, n; } mk_st_t;
static const mk_st_t MK_ST[MS_N] = {
    {&set.kick, 0u, sizeof(kick_t)}, {set.ksyn, 0u, KS_N}, {&klab.cur, 0u, sizeof(kick_lab_t)},
    {kx2.m, sizeof(kick_x2_t), sizeof(kick_x2_t)}, {kx2.px, sizeof(kick_px_t), sizeof(kick_px_t)},
    {set2.kwr, sizeof(kick_wr_t), sizeof(kick_wr_t)}, {set2.kps, sizeof(kick_ps_t), sizeof(kick_ps_t)},
    {kfxm.kwv, sizeof(kick_wv_t), sizeof(kick_wv_t)}, {kfxm.kme, sizeof(kick_me_t), sizeof(kick_me_t)},
    {dx.k, sizeof(kick_src_t), sizeof(kick_src_t)}};
#define MK_OWN (sizeof(kick_t) + KS_N + sizeof(kick_lab_t) + sizeof(kick_x2_t) + sizeof(kick_px_t) + sizeof(kick_wr_t) + \
                sizeof(kick_ps_t) + sizeof(kick_wv_t) + sizeof(kick_me_t) + sizeof(kick_src_t))
#include "make2_tab.h"                   /* (MK_BASE, MK_DIRT: their names, their settings; MK_TRIM; tools/make_kicks.py) */
#define MK_NB(h) ((h) ? sizeof MK_DIRT_AT / sizeof MK_DIRT_AT[0] - 1u : sizeof MK_BASE_AT / sizeof MK_BASE_AT[0] - 1u)
static struct {                          /* the kick playing's, in RAM: */
    uint8_t k;                           /* 1 + the kick `own` is of; 0 none */
    uint8_t half[2];                     /* what its BASE and its DIRT are: 0 OWN, 1 + n */
    uint16_t dice;                       /* the throw, 0 none */
    uint32_t seed;                       /* where its throws start */
    uint8_t own[MK_OWN];                 /* the kick as it came, store by store */
} mk;
static uint8_t *mk_live(uint32_t s) { return (uint8_t *)MK_ST[s].at + MK_ST[s].step * (set.kslot % KICK_MEMS); }
static int mk_here(void) { return mk.k == (uint8_t)(set.kslot + 1u); }
static uint8_t *mk_owned(uint32_t s)     /* (store s in `own`) */
{
    uint8_t *p = mk.own;
    while (s)
        p += MK_ST[--s].n;
    return p;
}
static void mk_own(void)                 /* (the first turn on this kick: as it is now, kept) */
{
    uint32_t s;
    if (mk_here())
        return;
    memset(&mk, 0, sizeof mk);
    mk.k = (uint8_t)(set.kslot + 1u);
    mk.seed = plat_ms() * 2654435761u;
    for (s = 0; s < MS_N; s++)
        memcpy(mk_owned(s), mk_live(s), MK_ST[s].n);
}
static uint32_t mk_dices(void) { return mk.dice; }
static uint32_t mk_rng;
static uint32_t mk_rand(uint32_t n)
{
    mk_rng = mk_rng * 1664525u + 1013904223u;
    return (mk_rng >> 16) % n;
}
/* a half put on the kick: h 0 the BASE, 1 the DIRT; its own, or the list's; DICE: its settings moved by up to 15 % of
 * themselves (not a type, a mode, a switch: MK_KEEP) */
static void mk_half(uint32_t h)
{
    uint32_t f, n = mk.half[h];
    const uint8_t *t = h ? MK_DIRT : MK_BASE;
    const uint16_t *at = h ? MK_DIRT_AT : MK_BASE_AT;
    for (f = h ? MKB_N : 0u; f < (h ? MK_N : MKB_N); f++) {
        uint32_t s = MK[f].st & 15u, z = MK[f].st & MK_F ? 4u : 1u;
        uint8_t *d = mk_live(s) + MK[f].off;
        if (n)
            memset(d, 0, z);
        else
            memcpy(d, mk_owned(s) + MK[f].off, z);
    }
    for (f = n ? at[n - 1u] : 0u; n && f < at[n]; f += 2u) {
        const mk_f_t *m = &MK[t[f]];
        int32_t v = (int8_t)t[f + 1u], w = (v < 0 ? -v : v) * 15 / 100;
        uint8_t *d = mk_live(m->st & 15u) + m->off;
        if (mk.dice && !(m->st & MK_KEEP))
            v = clamp(v + (int32_t)mk_rand((uint32_t)(2 * w + 1)) - w, -100, 100);
        if (m->st & MK_F)
            *(float *)(void *)d = (float)clamp(v, 0, 100) * 0.01f;
        else
            *d = (uint8_t)v;
    }
}
static void mk_dice(uint32_t n)          /* throw n (0: the kick's own) */
{
    uint32_t h;
    mk.dice = (uint16_t)n;
    mk_rng = mk.seed + n * 0x9E3779B9u;
    for (h = 0; h < 2u; h++)
        mk.half[h] = (uint8_t)(n ? 1u + mk_rand(MK_NB(h)) : 0u);
    mk_half(0u);
}
static void mk_value(uint32_t id, char *t)
{
    uint32_t h = id - K2_BASE, n = mk_here() ? h < 2u ? mk.half[h] : mk.dice : 0u;
    int32_t v = k2_cur()->dark;
    t[0] = 0;
    if (id == K2_DARK) {
        text_cat(t, v < 0 ? "DARK " : v ? "RAW " : "OFF");
        if (v)
            int_text(v < 0 ? -v : v, t + text_n(t));
    } else if (h < 2u)
        text_cat(t, !n ? "OWN" : h ? MK_DIRT_NAME[n - 1u] : MK_BASE_NAME[n - 1u]);
    else if (n)
        int_text((int32_t)n, t);
    else
        text_cat(t, "NEW >");
}
static float mk_norm(uint32_t id)
{
    uint32_t h = id - K2_BASE;
    if (id == K2_DARK)
        return ((float)k2_cur()->dark + 100.0f) * 0.005f;
    return !mk_here() ? 0.0f : h < 2u ? (float)mk.half[h] / (float)MK_NB(h) : mk.dice ? 1.0f : 0.0f;
}
static void mk_dark_in(uint32_t id, int i, int32_t d)
{
    kick_src_t *s = k2_cur();
    int32_t v = (int32_t)s->dark, n = clamp(v + d * 2, -100, 100);
    (void)id;
    (void)i;
    s->dark = (int8_t)(v && (v > 0) != (n > 0) ? 0 : n);   /* (its middle: stopped there) */
}
static void mk_turn(uint32_t id, int32_t d)
{
    uint32_t h = id - K2_BASE;
    if (id == K2_DARK) {
        if (!off_turn(0x300u + id, id, 0, d, mk_dark_in, k2_val_in))
            mk_dark_in(id, 0, d);
        return;
    }
    d = d > 0 ? 1 : -1;
    mk_own();
    if (h < 2u) {
        mk.dice = 0u;
        mk.half[h] = (uint8_t)clamp((int32_t)mk.half[h] + d, 0, (int32_t)MK_NB(h));
        mk_half(h);
    } else {
        mk_dice((uint32_t)clamp((int32_t)mk.dice + d, 0, 999));
        mk_half(1u);
    }
    {                                    /* (both halves the lists': the pair's own TRIM, every pair as loud; else the kick's) */
        uint8_t *o = set2.kps[set.kslot % KICK_MEMS].old;
        memcpy(o, ((kick_ps_t *)(void *)mk_owned(MS_PS))->old, 2u);
        if (mk.half[0] && mk.half[1]) {
            o[0] = LU_TAG;
            o[1] = (uint8_t)MK_TRIM[mk.half[0] - 1u][mk.half[1] - 1u];
        }
    }
    kpx_at(set.kslot)->xoff2 &= (uint8_t)~KO2_MOD;
    k2_was.k = 0u;                       /* (the modes' knobs left on the kick before: not this one's) */
}
