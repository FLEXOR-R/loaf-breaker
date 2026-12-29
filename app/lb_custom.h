/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER CUSTOM (14 Dec 2026, FLEXOR: "la version CUSTOM qui sera ma version personnelle ... enlever des parties
 * du firmware pour gagner en place pour les breaks"): 1 only on the branch perso/custom (its one commit sets it, with
 * breaks.txt's marks), never on dev or loaf. Every part it takes out is under #if !LB_CUSTOM (app.h, the UI, and the
 * engine where it must: dsp/kick_wt.h, dsp/kick.c); the saves stay the same (no field moved), so the public firmware
 * and the CUSTOM read each other's. A plain header: the engine (dsp/) includes it too */
#pragma once
#ifndef LB_CUSTOM
#define LB_CUSTOM 0
#endif
#ifndef LB_CUSTOM_SPLASH                 /* (the CUSTOM with the start picture kept: FLEXOR, 14 Dec 2026, on his choosing page) */
#define LB_CUSTOM_SPLASH 0
#endif
#ifndef LB_CUSTOM_SFX                    /* (SCREEN FX kept in the CUSTOM: FLEXOR, 14 Dec 2026, "remet les screen fx") */
#define LB_CUSTOM_SFX 0
#endif
#ifndef LB_CUSTOM_VINYL                  /* (VINYL BREAK's picture kept: 0, the CUSTOM without it, FLEXOR, 14 Dec 2026) */
#define LB_CUSTOM_VINYL 0
#endif
#ifndef LB_CUSTOM_METRO                  /* (SYSTEM › MIDI's page of 0.9.83, TAP, BPM FINE kept: 0, the CUSTOM without them, FLEXOR, 14 Dec 2026) */
#define LB_CUSTOM_METRO 0
#endif
#ifndef LB_CUSTOM_STUDIO                 /* (the Studio's link kept: 19 Dec 2026, FLEXOR: "remets dans les customs le lien avec le
                                          * studio"; it hides what the CUSTOM leaves out, told by ED_INFO's last bytes) */
#define LB_CUSTOM_STUDIO 0
#endif
#ifndef LB_CUSTOM_DRUMS                  /* (the snare, hat, clap back, and their LABs' pages, which the public one hides: 26 Dec 2026,
                                          * FLEXOR: "remettre les drums, donc vraiment le drum lab et tout le bordel ... dans la version custom") */
#define LB_CUSTOM_DRUMS 0
#endif
#ifndef LB_KICKER                       /* (18 Dec 2026, FLEXOR: LOAF KICKER, his kick machine: LB_CUSTOM 1 too, the drums,
                                          * the WT tables and MOTION put back, the break out; perso/kicker) */
#define LB_KICKER 0
#endif
#ifndef LB_BREAK                         /* (18 Dec 2026, FLEXOR: LOAF BREAKER BREAK, his break machine: LB_CUSTOM 1 too, the
                                          * kick out, its lane kept silent; perso/break) */
#define LB_BREAK 0
#endif
#define LB_CUT_DRUMS (LB_CUSTOM && !LB_KICKER && !LB_BREAK && !LB_CUSTOM_DRUMS)   /* (the snare, hat, clap: the CUSTOM's out, KICKER's and
                                          * BREAK's kept: BREAK v2, 19 Dec 2026, FLEXOR: "remettre les drums") */
#define LB_CUT_WT (LB_CUSTOM && !LB_KICKER)   /* (the public firmware keeps the tables a saved kick may be on, no page) */
#define LB_CUT_MOTION (LB_CUSTOM && !LB_KICKER)  /* (MOTION, M SET, the MOT key) */
#define LB_NOBRK (LB_CUSTOM && LB_KICKER)        /* (KICKER: no break heard, nor its pages) */
#define LB_NOKICK (LB_CUSTOM && LB_BREAK)        /* (BREAK: no kick heard, nor its pages) */
#define LB_CUT_SFX (LB_CUSTOM && !LB_CUSTOM_SFX)       /* (what the CUSTOM leaves out, each switch put back on its own) */
#define LB_CUT_VINYL (LB_CUSTOM && !LB_CUSTOM_VINYL)
#define LB_CUT_METRO (LB_CUSTOM && !LB_CUSTOM_METRO)
#define LB_CUT_STUDIO (LB_CUSTOM && !LB_CUSTOM_STUDIO)
#ifndef LB_AG
#if !LB_NOKICK && !LB_GABBER
#define LB_AG 1                          /* (23 Dec 2026, FLEXOR: "un système pour que les niveaux soient automatiquement un
                                          * peu plus égaux ... pas quelque chose qui au final me dessert") KICK › MORE ›
                                          * LEVEL's AUTO GAIN (app.c ag_*, ui/autogain.c, dsp brk_ear, brk_fx_even) in place
                                          * of its TARGET and MATCH in LUFS: every firmware with LOAF's kick */
#else
#define LB_AG 0                          /* (GK, BREAK) */
#endif
#endif
#ifndef LB_BIGX                          /* (28 Dec 2026, FLEXOR: "je veux une version de la VST aussi avancée que notre avancée actuelle (elle devra fonctionner
                                          * coompletement avec ma custom)") the VST's core with what the CUSTOM BLACK has and the public has not: FLEXOR's own
                                          * plugin (the VST's core/build_core.sh, LB_BIGX=1), never the public one's. Nothing is taken out of it, as in LB_CUSTOM */
#define LB_BIGX 0
#endif
#ifndef LB_HQ
#define LB_HQ ((LB_CUSTOM || LB_BIGX) && !LB_NOKICK && !LB_GABBER)   /* (20 Dec 2026, FLEXOR, after the HQ listening page: "pousse
                                          * dans les customs pour l'instant avec un interrupteur") DISTO and SCREAM worked
                                          * out at twice the rate, each kick's switch (KICK › MORE › CPU K4): the CUSTOMs'
                                          * (not GK's, its kick GABBERKIX's; not BREAK's, no kick) */
#endif
#if !LB_NOKICK && !LB_GABBER
#define LB_KM2 1                         /* (22 Dec 2026, FLEXOR: "différents modes de punch ... différents modes de kick ...
                                          * pouvoir changer ... comment fonctionne le sub, comment est-ce que c'est généré
                                          * à la base ... qui gardent aussi les sonorités de base") MOTEUR 2: how the
                                          * kick's layers are made (dsp kick.h kick_src_t, ui/kick2.c, ui/make2.c): the
                                          * CUSTOMs' (not GK's, its kick GABBERKIX's; not BREAK's, no kick) */
#else
#define LB_KM2 0
#endif
#define LB_CPU2K (LB_CUT_DRUMS || LB_CUSTOM_DRUMS || !LB_CUSTOM)   /* (21 Dec 2026, FLEXOR, on the ideas page: "Le 2e cœur au travail
                                          * dans tes CUSTOMs") no snare, hat or clap for the FM-1's second core: it makes
                                          * the FX chain's first pass on the break while the first core makes the kick
                                          * (app.c chain_job, dsp brk_fx_pre / brk_fx_post): BLACK, ORANGE, GK; the same
                                          * samples bit for bit. Since 23 Dec 2026 the public firmware's too (never the
                                          * VST's core, nor KICKER and BREAK): the drums first, then the DUCK, the GAP's
                                          * break share and the chain's first pass, app.c pub_job */
#ifndef LB_KD                            /* (29 Dec 2026, FLEXOR: "une option pour traiter les drums comme le break pour les black keys") the break's black keys on the
                                          * snare, the hat and the clap too: dsp/drum_keys.h */
#define LB_KD !LB_CUT_DRUMS
#endif
#ifndef LB_DP2                           /* (29 Dec 2026, FLEXOR: "améliorer le système de drop ... plusieurs kicks possibles dans une banque") a drop's EFFECT and BANK parts: ui/drop2.c,
                                          * dx.dp */
#define LB_DP2 LB_KM2
#endif
#ifndef LB_FX2                           /* (26 Dec 2026, FLEXOR: "Et pourquoi pas faire une deuxième page de [ARP FX] si on trouve des trucs qui sont
                                          * pertinents") ARP's second sixteen, tab EFFECTS 2: the list dsp/ovl2.h, a line an effect. The CUSTOM BLACK's
                                          * alone (tools/custom_commit.py): at 0 the image is byte for byte the one without it */
#define LB_FX2 LB_BIGX
#endif
#ifndef LB_VIS                           /* (27 Dec 2026, FLEXOR: "rajouter des visuels sur les effets de touche noires quand c'est pertinent") a picture for
                                          * the black keys held that had none (ui/pads.c fx_bar). Every firmware's since 28 Dec 2026 (FLEXOR's page to
                                          * tick, "De la CUSTOM à la publique"); LB_FX2 or not */
#define LB_VIS 1
#endif
#ifndef LB_KM3                           /* (27 Dec 2026, FLEXOR, "Go kick ultracode", to the offer of a clip that evolves along the kick, several
                                          * characters for LAST, REESE and GRAVEL on the tempo) the kick's second round: the last four bytes of
                                          * kick_src_t (dsp/kick.h: evo, lch, tmp, mov; each 0: nothing). Every firmware's since 28 Dec 2026
                                          * (FLEXOR's page to tick) */
#define LB_KM3 1
#endif
#ifndef LB_KM4                           /* (28 Dec 2026, FLEXOR's ear on the second round: SWELL and TORN to be done again, KNOCKS not answered) the kick's third
                                          * round, six sounds (docs/notes/kick-sound.md). Every firmware's since 28 Dec 2026 (FLEXOR's page to tick): 0,
                                          * nothing of it. A line each under it: 0 instead of LB_KM4 takes that one out alone; its number (kick_src_t's mov, lch)
                                          * stays its own, kept in a save and not heard */
#define LB_KM4 1
#endif
#ifndef LB_KEQ                           /* (27 Dec 2026, FLEXOR: "améliorer les EQ de l'onglet eq du kick pour me permettre d'aller plus loin en terme de
                                          * sonorités") the bands of the PRE EQ and of the MID EQ, further. Every firmware's since 28 Dec 2026 (FLEXOR's page to
                                          * tick): 0, nothing of it. Its four things under it, a line each: 0 instead of LB_KEQ takes that one out alone, the
                                          * others as they are; a kick saved with it keeps its bytes and plays as its band was before */
#define LB_KEQ 1
#endif
#ifndef LB_KEQ_GAIN
#define LB_KEQ_GAIN LB_KEQ               /* PRE EQ, K1 DB: to +-30 dB (18 before) */
#endif
#ifndef LB_KEQ_SHELF
#define LB_KEQ_SHELF LB_KEQ              /* .. K3 Q, under the widest bell: a SHELF, all under its FREQ (dsp/kick.h KICK_EQ_SH) */
#endif
#ifndef LB_KEQ_CLIP
#define LB_KEQ_CLIP LB_KEQ               /* MID TYPE, a band of the MID EQ a CLIP: cut flat before the next one (dsp/kick.h kick_me_t's ty) */
#endif
#ifndef LB_KEQ_PHASE
#define LB_KEQ_PHASE LB_KEQ              /* .. a PHASE: its wave turned round, its colour kept. The two at 0: no page MID TYPE */
#endif
#define LB_KEQ_TY (LB_KEQ_CLIP || LB_KEQ_PHASE)
#ifndef LB_K4_SLAM
#define LB_K4_SLAM LB_KM4                /* MOVE (TAIL, END): the dirt leaves, the SUB goes on bare, the dirt slams back in */
#endif
#ifndef LB_K4_STROKES
#define LB_K4_STROKES LB_KM4             /* .. the dirt in strokes, each harder than the last */
#endif
#ifndef LB_K4_SWELL
#define LB_K4_SWELL LB_KM4               /* .. the dirt leaves, the SUB itself breaks up, more and more */
#endif
#ifndef LB_K4_332
#define LB_K4_332 LB_KM4                 /* .. 3+3+2: two blows against the beat, the note falls again */
#endif
#ifndef LB_K4_TORN
#define LB_K4_TORN LB_KM4                /* LAST's TYPE (DIST, LAST): the wave sticks, then jumps */
#endif
#ifndef LB_K4_RIPS
#define LB_K4_RIPS LB_KM4                /* .. it cracks closer and closer up to the next kick */
#endif
#define LB_K4_MOVE (LB_K4_SLAM || LB_K4_STROKES || LB_K4_SWELL || LB_K4_332)
#define LB_K4_TEAR (LB_K4_TORN || LB_K4_RIPS)
#if LB_BIGX || (LB_FX2 && LB_CUSTOM && !LB_KICKER && !LB_BREAK && !LB_GABBER)
#define LB_BLACK 1                       /* (the CUSTOM BLACK, whole) */
#else
#define LB_BLACK 0
#endif
/* (27 Dec 2026) HOME's MY KEYS: a white key any white key of another page (ui/mykeys.c). The CUSTOM BLACK's, always there; since 28 Dec 2026 the public
 * firmware's too, behind an option (FLEXOR: "Il faut rajouter dans GLO quelque part, l'activation du mode MY KEYS pour la version publique une petite option
 * cachée mais ouverte a n'importe qui qui voudrait avoir un layout bien custom"): LB_MYOPT, GLO, SETUP, PRESETS: OFF, TAB, ALL. The VST's core too */
#if !LB_CUSTOM && !LB_BIGX
#define LB_MYOPT 1
#else
#define LB_MYOPT 0
#endif
#if LB_BLACK || LB_MYOPT
#define LB_MYK 1
#else
#define LB_MYK 0
#endif
#ifndef LB_BK4
#define LB_BK4 LB_BLACK                  /* (27 Dec 2026) the black keys' fourth row, SEL and REC both under a finger; the clear three presses of the two */
#endif
#ifndef LB_KRK
#define LB_KRK LB_BLACK                  /* (28 Dec 2026, FLEXOR: "fais en sorte que les touches de séquence de kick (l'onglet kick et les assignations ailleurs) ne jouent
                                          * rien si le kick est killed afin de pouvoir me préparer a jouer des séquences et tout lâcher pour jouer") KIL quiets a white
                                          * key's rhythm whatever K2 says, so R KILL leaves the list; key 16's one kick plays through it, as before */
#endif
#ifndef LB_BHIT
#if LB_CUT_DRUMS || LB_NOBRK
#define LB_BHIT 0
#else
#define LB_BHIT 1                        /* (27 Dec 2026, FLEXOR: "que les snares et hh soient des instruments que je peux choisir dans le drum
                                          * lab") the snare and the hat, any of any break's, whatever break plays (ui/perchit.c); the public firmware's too since 28 Dec 2026 */
#endif
#endif
#include "lb_layout.h"                 /* (what left the pages, a switch a line) */
