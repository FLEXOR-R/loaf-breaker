/* SPDX-License-Identifier: MPL-2.0 */
/* perc_lab.h (25 Dec 2026): the drums' LABs and their ROOM, as 0.9.97 to 0.9.138 had them: THE SOUND ALONE. They have no page any more; what a save holds
 * of them plays as it was made, sample for sample, until FLEXOR has said whether they go (SPEC 5.1, 12). A line each of lb_layout.h takes them out for
 * good: LAY_NO_LAB, LAY_NO_ROOM. Included by perc.c alone: the types here, the code in perc_lab.inc. It runs from the flash, not from the RAM: a drum of a
 * LAB is one in a hundred, the RAM's code dear. What each byte did on its page: git show evo/b0:app/dsp/perc.h, docs/notes/drums.md */
#pragma once
#if !LAY_NO_LAB
enum { SNL_CRACK, SNL_CTONE, SNL_CTIME, SNL_RIM, SNL_WAVE, SNL_RATIO, SNL_BDEC, SNL_BMIX, SNL_WIDTH, SNL_RING, SNL_RHZ, SNL_NDEC, SNL_CLAP, SNL_CTUNE,
       SNL_CSPRD, SNL_CDEC, SNL_CDEL, SNL_CTONE2, SNL_CBURST, SNL_GLUE, SNL_GATE, SNL_GFADE, SNL_HOLD, SNL_CURVE };
enum { SNW_SINE, SNW_TRI, SNW_SQUARE, SNW_FM, SNW_N };
enum { SNC_EXP, SNC_LINEAR, SNC_SWELL, SNC_N };
enum { HHL_WAVE, HHL_SPREAD, HHL_DETUNE, HHL_VOICES, HHL_BAND, HHL_RESO, HHL_LPF, HHL_GRIT, HHL_CRACK, HHL_CTONE, HHL_CTIME, HHL_PING, HHL_SHIM, HHL_RATE,
       HHL_SWEEP, HHL_SWTIME, HHL_GATE, HHL_GFADE, HHL_HOLD, HHL_CURVE };
enum { HHW_SQUARE, HHW_PULSE, HHW_TRI, HHW_RING, HHW_N };
enum { CPL_BURST, CPL_SHAPE, CPL_BDEC, CPL_FIRST, CPL_WIDTH, CPL_RESO, CPL_BAND2, CPL_B2MIX, CPL_CRACK, CPL_CTONE, CPL_CTIME, CPL_SLAP, CPL_THUMP,
       CPL_THTUNE, CPL_THDEC, CPL_TTONE, CPL_GATE, CPL_GFADE, CPL_HOLD, CPL_CURVE };
enum { CPS_EVEN, CPS_TIGHT, CPS_LOOSE, CPS_HUMAN, CPS_N };
typedef struct {                         /* a voice sounding, what its LAB adds */
    float ce, chp, clp, re, rph, s1, s2, gg;   /* (CRACK's level and band, the knock's level and phase, a resonance, the GATE's gain) */
    float lhp, llp, lph0, lph1, lpe, le, lx;   /* (the snare's clap: the band, the bursts counted, their level, the tail; a clean one's sample) */
    float a1, a2, a3, a4;                /* (held noise or the tail's tone, the sweep, the tremolo's phase or the second band) */
    uint32_t t, lw, q1;                  /* (samples since the hit; the clap's wait; the held noise's count) */
    uint8_t lon;                         /* (its clap, or the hit itself, still sounding) */
} lab_v_t;
typedef struct {                         /* a LAB's settings, mapped */
    float cr_amt, cr_hp, cr_lp, cr_dec, rim, rim_f, rim_dec, ratio, b1, bm, ring, rf;
    float l_lvl, l_hpk, l_lpk, l_dec, l_dec2, l_sp, l_nb, lin, gstep;
    float hq, hlpk, shim, am, swp, swd, hdf[6], hinv, hk0;
    float crr, b2hp, b2lp, b2, gapk, first, thf, thd, thl, ttk;
    uint32_t l_del, sgate, hold, hv, grit;
    uint8_t on, wave, l_on, glue, curve, band, shape;
} lab_c_t;
#endif
