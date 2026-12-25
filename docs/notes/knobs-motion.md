# Knob functions (SEL + K, ARP › ASSIGN, HOME K4) and MOTION

(Notes for Claude sessions, by subject: CLAUDE.md has the rules and the index. Newest facts win over older ones in the same file.)

- **ARP, KNOBS and MOTION: one tab each** (25 Dec 2026, the next LOAF BREAKER, SPEC 2.7; assign.c `kn_*`, KN_DOOR; motion.c `md_*`, MO_DOOR). KNOBS' parts: 0 SEL + (each kick's own four: KICK 7'S OWN), 1 REC + (`rl_at(11 + k)`, one set:
  ALL KICKS; 0 ITS OWN, the page's knob), 2 HOME K4 (K1 alone). `kn_does(p, k)` 1 + SK_*, `kn_put` writes it, `sk_give(k, f)` finds the code SEL + K is saved by. The wheel is `AS_ORD` as it was (thirty-five of SK_NAME's
  thirty-eight: DUCK, COMP, TUNE are no knob's), stopping at its ends; a knob not lit is only lit by its first detent, 400 ms (FLEXOR, 0.9.86). The picture is a tile a function by family (`kn_cell`: four a row, PRE EQ a band a row), the chosen
  ones tagged K1-K4 on their left, the knob touched last's lit. ALGORITHM is the part now (a family on until then), PRESETS the pattern: the styles and PRESET 1-4 (`kstyle_*`, `kpre_*`, steps.kpre) are out, unread.
  SK_NAME has the words of the KICK's pages, one name each: GAIN (DISTO +), TYPE (D+ TYPE), SCREECH, X FREQ (XSUB FREQ), TONE (DARK RAW), SUB DECAY (DECAY); SK_SHORT is gone; `sk_short(f)` is its word on a card (PRE EQ's FREQ and Q without PRE: MID FREQ). MOTION is today's two pages, its parts MOTION and SETTINGS; its tab there
  while a motion holds a lane or REC is on (`mo_here`); the CUSTOMs, without it: a door whose cards are blank for the Studio's old number. Scenarios knobspage (every function on each part, its byte, its card), arpassign, homek4, skpreq, motion, mset.
- Knob presets (10 Nov 2026, 0.203): STYLE's PRESETS goes on past the eight styles to PRESET 1-4 (track.c, `KPRESETS`):
  `steps.kpre[4][9]` (appended to steps_t: four codes, four values 0..200, stored), the same for every kick; an empty
  one gives back `kcust` (the knobs before PRESETS turned); SAVE on STYLE with one picked stores them (`kpre_store`).
- Knob style FLEXOR (16 Nov 2026, 0.9.62, FLEXOR): ASSIGN's ninth, last before PRESET 1-4 (track.c KSTYLE, KSTYLES 9): DRIVE, D+ TYPE, SUB DRIVE, DISTO; SUB DRIVE a knob function of its own (SK 21, code 22: the SUB layer's DRIVE gain `fa`; 0.9.66, FLEXOR: the gain alone, never the switch: SDR turns it on and off). On KNOBS and ASSIGN PRESETS the knobs' presets (styles, PRESET 1-4), on K1-K4 SET the knob's function, SEL + PRESETS the kick there (0.9.66, FLEXOR).
- The PRE EQ and BRK FLT as knob functions (26 Nov 2026, 0.9.85, FLEXOR: "les db+ et db- des trois fréquences du pre-eq
  ainsi que les low freq, med freq, high freq ... sculpter les kicks en direct ou grâce à une motion"): track.c SK 22-24
  PRE LOW / MID / HIGH (kx2.px eq_g, 1 dB a detent), 25-27 their frequencies (eq_f, a semitone; KPX_FLO..FHI), 28 BRK FLT
  (set.fx.dj, brk_flt_turn: its own say); SK_N / SK_CODES 29 (codes to 29: selk_hi's fifth bit holds up to 31; two more
  at most), `SK_PRE`, `SK_BFLT`. Scenario skpre.
- ARP › ASSIGN (26 Nov 2026, 0.9.85, FLEXOR: "dans ARP un nouvel onglet Knob assign ... avant motion ... ne modifie
  pas l'autre"): ui.opage 3 (OPAGE_NAME "ASSIGN", the header KNOB ASSIGN), track.c `as_value` / `as_turn` (selk_assign_k)
  / `draw_assign`; PRESETS kstyle_turn; ALGORITHM nothing; KICK › MORE's KNOBS, ASSIGN, K1-K4 SET untouched. MOTION is
  opage 4 since. Scenario arpassign. 0.9.86 (FLEXOR: "une liste déroulante ... pas de menu diving"): the four knobs left
  (`as_foc` the one touched last), every function right by family (`AS_ORD`, `AS_FAM_AT`, `AS_FAM_NAME`: DIST SHAPE PRE
  EQ XSUB FILTER; this page's own order, SK_CODE's untouched so the saved codes keep), the others' tagged K1-K4; K1-K4
  every row a full tile with a stripe of its family's colour, the families alternating amber and white (FLEXOR:
  "des délimitations pleines pour toutes les tuiles"); `as_turn` a place on (a knob not lit: lit only, its detents ignored AS_LOCK_MS 400 after, FLEXOR: "se débloque au bout
  d'un temps pertinent"), ALGORITHM `as_fam_turn` a family on. SK 29 XSUB FREQ (`SK_XO`, kx2.px xo, OFF / 40-300 Hz),
  SK_N / SK_CODES 30: code 31, one function more at most.
- MOTION chains, M SET, MOT (26 Nov 2026, 0.9.86, FLEXOR: "un rec qui rec de M1 à M4 pour que tous les M s'enchaînent ...
  256 steps propre et on time"; "un onglet motion setting ... raccourcir le nom de certains trucs dans arp"; "une touche
  noire motion on off"): mo.pat 0..7 (`MO_KINDS`: OFF, M1-M4, 5 M1+M2, 6 M3+M4, 7 M1>M4; `mo_base` / `mo_len`), the place
  `mo_pos` from the engine's own count (dsp brk_status_t `pat_pos` / `play_pos`, appended: steps since the pattern began /
  since PLAY; never a count of the frames'), `mo_cur` the motion playing in its chain (the page, REC); `mo_write`; LATCH
  (`mo_latched`, written each step until REC off or stop). ARP's tabs ARP BLK SEL BLK ASSIGN K4 MOTION M SET (ui.opage 6,
  the header says BLACK, SEL BLACK, KNOB ASSIGN, HOME K4, MOTION SETTINGS in full); track.c `ms_*`, `draw_mset`: K1
  LENGTH, K2 RESTART (PATTERN / PLAY), K3 REC MODE (TOUCH / LATCH), K4 COPY (left the pair `mo_cp`, five right);
  motion_t rsv[0] MO_SET_TAG 0x50 | bit 0 PLAY, bit 1 LATCH, bit 2 MOT off. `BKF_MOT` last in BKF_* (after XSB): the
  motions played or not, lit while on. Probes mocur mused moset (mofn0, mon0 the motion playing); scenario mset; the K3
  left-of-R8 scenarios one more again.
- ARP › HOME K4 (26 Nov 2026, 0.9.86, FLEXOR: "un onglet K4 dans arp pour assigner au K4 sur la page HOME un Knob
  assign en particulier (les options gate, Break Filter, et drum filter doivent être des knob assignables aussi)"):
  ui.opage 4 (OPAGE_NAME "HOME K4"; MOTION 5 since), track.c `home_k4` / `home_k4_set` (kx2.rsv[HK4_RSV 0]: HK4_TAG 0xA0 |
  1 + SK_*; untagged: 10, DECAY, the SUB's, as HOME's K4 was), `hk_value` / `hk_turn` / `hk_fam_turn`, `draw_list(1)`
  (draw_assign's list, HOME's K4 on the left); main.c HOME K4: selk_turn / selk_value / sk_norm of home_k4(), its name
  SK_NAME (SUB DECAY kept for 10); RESET ALL clears it. SK 30 GATE (`SK_GATE`, set.gate, 5 % a detent, OFF at the top):
  SK_N / SK_CODES 31, code 31: the knobs' five bits are full, a new function needs more bits. SUB DECAY there (17 Dec 2026, FLEXOR: "2,5 fois plus
  vite dans un sens comme de l'autre"; 18 Dec 2026: "2 fois plus rapide") 4 % a detent (track.c `sk_home`, set by main.c knob_turn round HOME K4's
  selk_turn), 2 % everywhere else; probe subdk, scenario subdkhome. ASSIGN's family FILTER is
  HOME (GATE, BRK FLT, DRUM FLT). Probes hgate homek4; scenario homek4.
- The PRE Qs as knob functions (27 Nov 2026, 0.9.94, FLEXOR: "réglages mid q low q et high q sur les knobs aussi"): track.c
  SK_N 34, `SK_PREQ` 31 + b (PRE LOW Q, PRE MID Q, PRE HIGH Q: kpx_q, a step a detent, -8 .. 12, shown as kpx_qv); SEL + K
  reaches them by SK_CODE's places 0, 2, 9 (codes 1, 3, 10: DUCK, COMP, TUNE, which no knob could be given since long
  before; a knob saved with one of those now gets a Q); KICK › MORE's K SET walks them last (selk_assign_k, QAT), the
  others' order as before; ARP › ASSIGN's PRE EQ family each band's gain, frequency, Q (AS_FAM_AT 0 8 18 27 28); HOME K4
  stores them as 0xC0 | band (home_k4, its five bits full); REC + K's bytes and the motions' 1 + SK_* hold them as
  any. Scenario skpreq (arpassign, skpre recounted). Image 573,792 B.
- MOTION (26 Nov 2026, 0.9.85, a TEST, FLEXOR, from issue #5: "motion control recording ... in Edit Mode ... and for the
  white/black key effects"; his choices: SEL + K1-K4 and BRK FLT, four motions, each pattern its own, "utiliser un motion
  sur l'étendue d'un pattern de 64 steps"; he wants feedback before more): ARP's fifth tab (ui.opage 4 since ASSIGN, OPAGE_NAME,
  EXPERT), track.c's end `mo_*`: REC (`mo_arm`, RAM only) and playing, main.c's SEL + K1-K4 turn calls `mo_rec`: the
  function's sk_norm 0..254 written at st.bar64 into the pattern's motion (none: the first free taken; a lane with another
  function cleared first); main.c's frame `mo_frame`: each new step, the lanes' written values put back (`mo_put`:
  sk_set_norm, DRUM FLT and BRK FLT straight), a lane the hand turned within 400 ms left alone. app.c `motion_t` `mo`
  (tag MO_TAG, fn[4][4] 1 + SK_*, pat[64] 0 OFF / 1..4, v[4][4][64] MO_NONE nothing), RAM 1,108 B (the pool had no room),
  saved after km2 in OBJ_KMEM2 through lb_bu_buf (`km2_save`; read back the same way; an object of km2 alone: no motion);
  RESET ALL mo_defaults. K1 MOTION, K2 REC, K3 LANE (ALGORITHM too) K1-K4 / ALL, K4 CLEAR (five detents right within 2 s of each other, FLEXOR: `MO_CLR_N`, `mo_clr_n`). Probes mo morec mofn0
  mon0; scenario motion (blackkeys: four ARP tabs now). Image 574,188 B (~7.4 KB left), RAM 96,060 of 98,304.
- PRESET 1-4 stored where PRESETS says SAVE STORES (24 Dec 2026; track.c `kpre_store`): KICK › MORE › ASSIGN writes
  over the one it names, as ever; ARP › ASSIGN (its SAVE said DONE and stored nothing) and KICK › MORE › KNOBS store
  an empty one only: a stored one is never written over from a page that doesn't name it. Scenario assignpre.
- MOTION in the next LOAF BREAKER (24 Dec 2026, branch next): its engine back (app.c `kmo.m`, saved with km2; the prototype that had cut it lost the
  motions at SAVE), whole and as 0.9.138 plays it. Its tabs (MOTION, M SET) are in ARP's row where a motion holds a lane or REC is on (`mo_here`,
  LAY_MO_TAB): whoever has recorded one has them, nobody else. The MOT key is off the grid; a key that has it plays it. A scenario that records a first
  one: `motab 1`; `bkput K NAME` puts any function on black key K. The CUSTOMs without it, as before.
