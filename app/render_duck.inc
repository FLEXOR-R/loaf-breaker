/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: app_render's DUCK, a piece of it (not a header): included where it runs, after the kick (app.c), or,
 * in the CUSTOMs (LB_CPU2K, 21 Dec 2026), before it, so the chain's first pass can go to the second core while this
 * one makes the kick. It reads app_render's own names (mono, echo, verb, perc, m, ka, nk, i) */
#ifndef DK_T
#define DK_T(j) 1.0f                      /* (a kick's push: whole; SWAP's, app.c) */
#endif
#if !MFX_NODUCK
            if (set.duck) {              /* LOAF BREAKER (crossbreed): DUCK: the break (and its throws; DRUMS: the
                                          * other drums too) pushed down at each kick, in its attack, back up over its
                                          * release (KNOB) */
                static float dt, de;
                float depth = (float)(set.duck > 100u ? 100u : set.duck) * 0.01f;
                float da = 1.0f / (1.0f + att_ms(set.duck_att) * 44.1f), dr = 1.0f - 1.0f / (rel_ms(set.duck_rel) * 44.1f);
                float t = dt, e = de;    /* (18 Dec 2026: held through the block, not read and written a sample: the
                                          * buffers' stores could have been them; the same values) */
                int dp = set.duck_what == 1u || set.duck_what == 2u, db = set.duck_what != 2u;   /* (0.9.64: PERC,
                                          * the drums alone) */
                uint32_t j = 0u, dl = dsp_blk;
                if (!MFX_NOLOW && dl >= DSP_LOW && db) {   /* (20 Dec 2026, FLEXOR: "DUCK sur les basses seulement ... paramètrable"):
                                          * LOW n: the break split at n Hz (a 12 dB Butterworth state-variable filter,
                                          * the highs what's left), its lows pushed down, its highs (snares, hats)
                                          * whole; the throws and the drums as ever */
                    float lg = DSP_LG[dl - DSP_LOW], a1 = 1.0f / (1.0f + lg * (lg + 1.41421356f)), a2 = lg * a1,
                          a3 = lg * a2, s1 = lw1, s2 = lw2;
                    if (!lw_on)          /* (from rest: the filter's state from nothing) */
                        s1 = s2 = 0.0f;
                    for (i = 0; i < m; i++) {
                        float g, v1, v2, v3;
                        while (j < nk && ka[j] <= i) {
                            t = DK_T(j);
                            j++;
                        }
                        e += (t - e) * da;
                        t *= dr;
                        g = 1.0f - depth * e;
                        v3 = mono[i] - s2;
                        v1 = a1 * s1 + a2 * v3;
                        v2 = s2 + a2 * s1 + a3 * v3;
                        s1 = 2.0f * v1 - s1;
                        s2 = 2.0f * v2 - s2;
                        mono[i] -= (1.0f - g) * (v2 + 0.41421356f * v1);   /* (the lows, LP + (sqrt 2 - 1) BP:
                                          * what's left at the knee as loud as before, never 1.8 dB over; the break as
                                          * it is while nothing ducks) */
                        echo[i] *= g;
                        verb[i] *= g;
                        if (dp)
                            perc[i] *= g;
                    }
                    lw1 = s1;
                    lw2 = s2;
                    lw_on = 1u;
                } else {
                    lw_on = 0u;
                    for (i = 0; i < m; i++) {
                        float g;
                        while (j < nk && ka[j] <= i) {
                            t = DK_T(j);
                            j++;
                        }
                        e += (t - e) * da;
                        t *= dr;
                        g = 1.0f - depth * e;
                        if (db) {
#if MFX_NOSPARE
                            mono[i] = mono[i] * g;
#else
                            mono[i] = mono[i] * g + depth * e * duck_pt[i];
#endif
                              /* (5 Dec 2026, FLEXOR: a role BREAK MIX
                                          * raises spared: +6 dB half the DUCK, +12 dB none; 0 bit for bit) */
                            echo[i] *= g;
                            verb[i] *= g;
                        }
                        if (dp)
                            perc[i] *= g;
                    }
                }
                dt = t;
                de = e;
            } else
                lw_on = 0u;              /* (20 Dec 2026: the LOW split begins again from nothing) */
#endif
