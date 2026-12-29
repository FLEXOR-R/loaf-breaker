# Snare, hat, clap: engine, LABs, presets, samples, their filter

(Notes for Claude sessions, by subject: CLAUDE.md has the rules and the index. Newest facts win over older ones in the same file.)

- **THE BREAK'S BLACK KEYS ON THE SNARE, THE HAT AND THE CLAP** (29 Dec 2026, VERSION 42, both editions, in the simulator; FLEXOR: "j'ai besoin d'avoir une option pour traiter les drums comme le break pour les black keys des drums (gate, dub, roll etc)"). The rolls, VINYL, FILTER and ARP had their
  choice since the entry below; GATE, DUB, REVERSE, FREEZE, HALF SPEED and RANDOM had none. app/dsp/drum_keys.h (part of app.c, before `pub_job`), `LB_KD` (0 without drums: ORANGE, GK, BREAK).
  - *One switch* (`kd_opt`, kx2.rsv[RL_RSV] bit 1, beside REC MODE's): ARP › KEYS, K4 **TAKES** on one of the six, BREAK (a new FM-1's, every save's) or BRK+DRUMS (`kdo_turn`, ui/pads.c). The roll keys' ROLLS, VINYL's and FILTER's THRU go with it where they were BREAK or BRK+DRUMS (BRK+KICK
    and ALL for the rolls); a KICK, a DRUMS stay. Each can still be turned on its own after. Header: BLACK KEYS / BRK+DRUMS.
  - *The drums are made as they play*, there is no recording to cut: each key does to their hits what it does to a slice. **GATE**: the engine's own gain, sample for sample (`brk_gate_to`, `brk_gate_on`, into `kr`). **DUB**: into the same echo line, after the DUCK (`kd_dub`, the break's own glide);
    MIX's drums THRU the chain: they already go there, nothing added. **REVERSE**: each 16th is made one 16th ahead, unheard, kept (`kv_b`, 2,304 bytes, one buffer read from its end while the next is written where it was read; every other sample from 144 BPM up, more below), then read backwards: the
    attack lands at the 16th's end, as a slice's. **FREEZE**: the hits of the slice playing (up to 4) go round at LENGTH; none in that slice, none heard. **HALF SPEED**: the pattern's own place crawls at SPEED, back on the grid let go; MASTER TEMPO off, the drums lower too (`perc_speed`). **RANDOM**: AMOUNT is the
    chance that a 16th plays another 16th of the pattern.
  - *Not the drums'*: FREEZE's and RANDOM's PITCH, REVERSE's SPEED. HALF SPEED, RANDOM and FREEZE play the pattern's steps without their NUDGE, HITS and chance. A build's roll is left alone. A roll held with REVERSE: its repeats are the pieces turned round (`kd_rolls`).
  - *Measured*: BREAK, every scenario of the list the same sample for sample as VERSION 41 (but clocknostart, chainclock, clockx2 and bchclock, which vary from one run to the next on VERSION 41 too: the host's clock). 3.3 KB of flash, 2.4 KB of SRAM. Scenario bkdrums, probe `kdo`.
- **BRK+DRUMS, WHEREVER BREAK OR KICK CAN BE CHOSEN** (28 Dec 2026, VERSION 35, both editions, in the simulator; FLEXOR: "Je recommence a pas mal utiliser les drums avec les breaks etc j'aurais besoin d'options pour choisir sur les choses ou je peux choisir kick / break, une option break + drums (sur tous les trucs ou c'est pertinent, les rolls, les effets etc)"). The break, the snare, the
  hat and the clap, never the kick. One order on every wheel: BREAK, BRK+DRUMS, KICK, ALL (`tk_turn`; app.c `TK_*`: 0 ALL, 1 BREAK, 2 KICK, 3 BRK+DRUMS; the tiles of EFFECTS say B+DRUMS, 36 px).
  - *ARP's TAKES, the first sixteen, DOUBLE, SWAP*: their BREAK has always taken the drums too (0.9.50). Nothing saved changes its sound: a saved 1 is read as BRK+DRUMS, the free 3 is the BREAK alone, new (`TK_SAVED`, there and back; LO-FI's
    and OCTAVE's BREAK of a new FM-1 are BRK+DRUMS). BREAK alone: `dr_dry`, the drums join after those effects (render: `mbo`, then the drums, then `mb`). MIX's drums THRU the chain: no telling them apart, BREAK is BRK+DRUMS there.
  - *EFFECTS 2's others* (keep.c's): their 1 was the break alone and stays; 3 is new (`kp_t` 3). TAIL CUT has no BRK+DRUMS (slices, kick tails). FOLLOW, CLIMB, SUB DROP: the kick, always.
  - *The roll keys* (ARP › KEYS K4 ROLLS): BREAK, BRK+DRUMS, KICK, BRK+KICK (was BOTH), ALL; `roll_tk`, `droll`, `krd`, `kr_drums`. The drums rolled: those of the step the roll begins on, else the last heard; the pattern's wait. KIL's MUTES lets a
    held roll through, as the kick's; the drums' own switches (KDR KSN KHH KCP) quiet it.
  - *VINYL's THRU*: BREAK, BRK+DRUMS (new, 3: the kick goes on), KICK+DRUMS (was KICK, the drums always slowed with it), ALL (was BOTH).
  - *FILTER's THRU*: BREAK, BRK+DRUMS (was BOTH: with OCTAVE on the break, a new FM-1's, the kick was never filtered), DRUMS, ALL (new, 3: the kick too, `brk_fx_late_flt`).
  - *Not done*: NTE's TARGET (KICK, BREAK, BOTH): the drums' TUNE has not the kick's and the break's 24 semitones. The VST and the Studio's EFFECTS list read the new number at their next version.
  - *Measured* (the drums alone, the kick alone, through each choice): each takes what it says and leaves the rest sample for sample in level; settings saved by VERSION 34 give the same recording, bit for bit. Scenario takesbd (both lists).
- **ANY BREAK'S SNARE OR HAT AS A DRUM** **In the public version too since VERSION 36** (28 Dec 2026, FLEXOR's page to tick; evolution.md). (27 Dec 2026, VERSION 30, in the simulator; the CUSTOM BLACK alone, `LB_BHIT`, ui/perchit.c; FLEXOR: "que je puisse choisir tous les
  snares présents dans mes breaks dans le snare lab, par exemple break 1 puis un autre setting avec snare 1,2 3 etc"; "J'ai besoin que les snares et hh soient des instruments
  que je peux choisir dans le drum lab"). EDIT, SNARE or HAT, the part BREAK (the second): K1 the break (OFF at the left: the drum as it was), K2 which of its hits (n / how many),
  DECAY, LEVEL. The built-in breaks and the player's own.
  - *The engine*: PX_RSV = PX_HIT, PX_PRE the hit from 0, PX_DTIME the break + 1: the voice plays as PX_SAMPLE from a second sample place (perc.h PS_N: 4 the snare's, 5 the
    hat's), silent until it is there. SHAPE, ROOM, the mix as for a sample; CRACK, BODY and METAL act on synthetic drums alone.
  - *Taking it*: which are snares or hats is BREAK MIX's own reading (`brk_auto_roles`), bar by bar. A coded slot is read from a bar's start only: the break playing, from its own
    samples at once; another, its bars over pcm_a's second half while the first bar plays or stopped (`gl.stage` 4, as a gapless change), then the break's second bar is written
    again. The break heard is bit for bit the same (measured: stopped, playing, several asked in a row). Kept in RAM, ADPCM at 22 kHz: 6,144 samples of the snare (279 ms), 4,096
    of the hat (186), 5,120 B. Taken again at power-on.
  - *Limits*: playing, another break's hit comes at the next first bar; with a break of one bar in play (one of the player's), at the next two-bar one; the player's bank written
    again: a break's number may be another's. A firmware without it plays the drum's own sound.
  - *A break that is gone, or has none* (28 Dec 2026): silent, and the page said nothing or 1. K1 and the title say GONE (app.c `break_name`, wherever the BLACK names a break by a number that isn't there any more), K2 NONE once looked for. Turn K1. Scenario hitgone.
  - *A drum on the break's own hit (SOUND, BREAK n) ringing as another break's hit is fetched* (28 Dec 2026) played some 0.1 s of that other break: perc.c lets go of a hit that would read past `wr` in this block (at a gapless change too), and `bh_step` writes nothing
    before two renders have seen `wr` (`bh.off` 2). The tail ends sooner, in a fade. test_brkhit.c; the hits fetched are the same (breakhits).
  - *Repaired on the way*: `bh.at` cleared before the coder is primed (the same hit was coded two ways).
  - In the BLACK the LAB's part numbers after SOUND are one more (`DR_Q`). Probes bhkey, bhn, bhsum; scenarios breakhits, labpages.
- **The LABs' pages are played again, in the CUSTOM BLACK alone** **In the public version too since VERSION 36** (28 Dec 2026, FLEXOR's page to tick; evolution.md). (26 Dec 2026, VERSION 20): custom.md, first entry; `LAY_NO_LABPG` is 1 but there and in the VST. Scenario labpages.
- **EDIT's DRUMS, a door** (25 Dec 2026, the next LOAF BREAKER's S3, branch `next-s3`; the plan's 2.2). **Where an entry below names a page, a tab, a
  part or a knob, it is of the menu before** (P, SOUND, SHAPE, SPACE, TONE, CLAP, GATE, MAKE, the LABs, SECT, BEGINNER's, CLASSIC); what it says of
  the engine, of the bytes saved, of a preset's numbers holds.
  - *The map*: SELECT SNARE HAT CLAP, ALGORITHM two parts each. SOUND: SOUND, DRIVE, DECAY, LEVEL. SHAPE: TUNE, TONE (the synthetic hat: NOISE), SNAP (the
    hat's CUT, the clap's SPREAD; a hit of the break or a sample has no such card), DIRT (the hat's place: OH DECAY, the open hat's; its LEVEL stays 92 % or
    what a save has, the Studio's old part 2 turns it). PRESETS is the KIT, the three drums' memories of one number, 1 to 10: one drum's memory
    alone is no longer on the FM-1 (each drum keeps the number a save left it on, the wheel brings all three to the next of the one shown; the Studio's SEQ still
    turns one, `perc_mem_turn`). SEL + ARP copies the drum whole, its LAB's bytes and its extras too, SEL + REC clears nothing here and says
    where (`DR_WHOLE`: GLO, RESET). The white keys, stopped: 1 the kick, 2 3 4 the drums (`kp_white`). EDIT on a drum's row of SEQ opens that drum.
  - *The picture shows DECAY* (25 Dec 2026, TEST 3 played as a stranger): the wave stood on a window of 1.4 x the decay, so every DECAY drew the same wave. It has a time of its own now, 200 ms
    for the hat, 400 for the others, doubled while the hit is longer (900 at most): shorter is shorter (`draw_perc`). Scenario stranger3.
  - *A drum the pattern doesn't play* (25 Dec 2026, the same): a new FM-1's patterns have no drum yet, so EDIT, SNARE turned while it plays was heard nowhere and nothing
    said so. Under the picture now: NO SNARE IN P1: SEQ (`perc_picture`; every bar the drum plays, `drum_bars`), as the keys' NO KICK IN P5: SEQ (held.c). It goes
    with the drum's first step. Scenario stranger3.
  - *SOUND's wheel begins with OWN*, an end each side, as the kick's PRESET: OWN, BREAK 1-4, the four of the engine, FLEXOR's (`PP_SN PP_HH PP_CP`), the sample
    last. OWN is the drum as it was when the wheel LEFT it (`dr_own`: the six knobs, the extras, the LAB's 24 bytes), given back to the byte at the
    left end; forgotten when the page is opened from another one, when another memory comes in hand, and by a paste. A sound picked clears that memory's LAB, as it
    did on 0.9.138: OWN is the way back. Browsing never loses a drum.
  - *How it is written* (ui/perc.c, `DR_DOOR`): a card is a function, `DF_*`, not a number of a page: `dr_f(p, k)` says which; name, value, norm, turn ask
    it. `dr_in` runs before the page notes which line was shown (page.c `pg_seen`: it asks `ui.pgr`, the line before + 1).
  - *The Studio's numbers*: 0 to 3 are 0.9.138's four parts of each drum, their knobs where they were (`dr_old`, set by studio.c `ed_enter`), 11 and 12
    (`DR_NUM`) are SOUND and SHAPE, 4 to 10 were the LABs' and are refused (code 2), like TRACK's. tests/edxall.lst, editor_link.sh, drum_kit.sh say it.
  - *The ten KITS* a new FM-1 has (and GLO, RESET, THE DRUMS): 909, BREAK, GABBER, 808, DNB, CROSS, SHRAPNEL, CONCRETE, AMEN SNAP, GABBER BITS (`KITS`, the wheel's
    places; `KITL`, a LEVEL each). As the presets come, the same drum stood up to 13 dB apart from a kit to the next; each is within 2 dB of its like in the nine
    others now, heard by the drums' own render over 200 ms as BS.1770 weighs them (host `kitlevels 2`; a sound changed: its LEVEL measured again). `fact_drums` asks
    `drum_kits`. **A saved kit never moves**: these are the levels of a new one's memories, not the presets' (the wheel's own LEVELs are as FLEXOR heard them).
- **The LABs, MAKE and ROOM: out of the pages, in the sound** (25 Dec 2026; the plan's 5.1 and its question 4; FLEXOR is asked with TEST 3). What a save holds of
  them plays as it was made and comes back from a SAVE byte for byte: `set2.slab hlab clab`, `set.smem`'s PX_ROOM. The first time such a drum's memory is on the
  page since the power-on, the foot says so (`DR_LAB`: MADE IN THE LAB: PLAYS AS BEFORE); one its MAKE made is called MADE (PX_PRE 0xFE).
  - *One switch each* (lb_layout.h `LAY_NO_LAB`, `LAY_NO_ROOM`: 0 on the public build, 1 on the CUSTOMs, which have no such drum). At 1 the sound goes too: a drum of a
    LAB plays its base sound (and the foot says that), one with ROOM is dry, the bytes stay: 563,596 B become 556,608, 31,048 B of SRAM free become 33,312 (the LABs 6,248 and
    1,176 of it, ROOM 772 and 1,088). Three answers of tests/edxall.lst and one of editor_link.sh say ROOM=OFF then: `-` in their place.
  - *Their pages*, behind `LAY_NO_LABPG` (1 everywhere): ui/perclab.c, 0.9.138's own functions word for word (`snl_*`, `xl_*`: values, turns, the STYLEs' ranges, MAKE, MUTATE,
    CLAP IN, RESET, a turn left the drum before), hung on the door: at 0, parts more in each drum's row after SHAPE: ROOM (the old SPACE: DROP TIME LIFT ROOM), then the snare's CRACK BODY NOISE CLAP CL+
    GATE MAKE, the hat's METAL FILTER CRACK MOVE GATE MAKE, the clap's BURSTS BAND CRACK BODY GATE MAKE; the Studio's 4 to 10 answer again (editor_link.sh says they are refused: its lines to change).
    + 7,800 B, 80 B of SRAM (571,396 B); at 1 the image is the same to the byte. Built and tried in the simulator (each part's cards, MAKE there and back on the three drums, on a hit of the break MAKE's alone, no card
    elsewhere), in no list of the CI.
  - *The code*: dsp/perc_lab.h (the bytes' names, a voice's and a setting's struct), dsp/perc_lab.inc, inside perc.c; all of it runs from the flash (`BRK_COLD`), reached
    from the voices' loop through a pointer: a LAB's drum is one in a hundred, the RAM's code dear. All bytes 0: not a sample's difference, not a call.
  - *Four faults of 0.9.138 that didn't come back*: a LAB's hat or clap with its PING or SLAP at 0 was worked out for ever once hit (CPU, no sound); a snare's
    clean clap taken away while it rang left a steady level under everything; a byte past 100 (another firmware's save) made the drum not a number, silent for good; a
    LAB's clap of one to three bursts was worked out for ever.
  - *Proved*: six hundred drums drawn at random over every byte, new code against 0.9.138's with those faults mended: the same samples, within half a bit of 16
    (evo's out/next/s3/lf); an evening's save with a SNARE LAB in it: the same samples as 0.9.137's, 940,544 of them; with a HAT LAB, the same but the dice of its noise (the
    hat of before never ended, so it went on throwing them): 0 differ from 0.9.138 with the repairs alone, the simulator tools/hosts/v138_lab that owners.py tries last.
- *Host commands*: `drold V.PART.K.D NAME=VALUE` (0.9.138's part and knob, as the Studio asks), `kitlevels [R]`, `drsum keep|same` (every byte that is the drums'), `drlab V N`
  (a memory with a LAB in it; 254: its MAKE's). Probes `psn phh pcp` (the memories in hand), `pown`, `plab`. Scenarios drumpage, drumkits, drumown, drumfx, hatopen, drum909, clap;
  gone with their pages (b1b8e023, the ground): drumbig, drumlab, snarelab, hatlab; what they checked of the sound is in the engine's tests (test_snare_lab, test_hat_clap_lab,
  back from 0.9.138, and test_drum_room), of the save in oldsave and drumown.

- MELODY and KEYS (0.198-0.208) removed in 0.209 (FLEXOR: "kicks and drums only"): perc.c's PV_STAB is an empty place
  (perc_t's layout in the saves), DR_STAB gone (NDRUMS 4; `NDRUMS_SAVED` 5 for pats.hits), OBJ_NG0 + g no longer
  saved or read (SAVE wrote 7 objects; 8 since 0.9.2, OBJ_NG0 holding KICK 11-20), settings' pstab/smem/sslot/mel_vol/mel_ver unused, st[k][2] bits 3-7 unused.
  Don't bring a melody back without FLEXOR asking.
- HH / OH (28 Nov 2026, 0.9.97, FLEXOR: "pouvoir choisir entre OH et HH, remplace donc les mentions high hat dans le
  firmware par hat"): each hat step closed or open, app.c `hat_open` / `hat_open_set` (a bit a step 1-32, 33-64 share
  them as stepb; steps.b[pi][HO_AT 160..163], 164-165 'O' 'H' the tag: the MELODY's old stepb bytes, an older save's
  leftovers read as closed; with the groups, undo, copy, clear, RESET STEPS, the rotation); the render's hat hit
  carries bit PV_STAB (1u << 3) when open; perc.c pc_make(PV_HAT, &s.v[PV_STAB]) its settings (perc_t's fourth voice,
  the MELODY's place: app.c perc_apply puts the hat there with OH DECAY and OH LEVEL), pv_t `op` the hat voice open or
  closed (one voice: each hit chokes the last), perc_hit(PV_STAB) the hat open (MIDI 46, seq.c `midi_ohat`, REC writes
  it open); KHH's filter drops the bit with the hat. set2.ohd / ohl (1 + 0..100, 0 the starting 68 / 92 %: `oh_dec`,
  `oh_lvl`), the hat's SPACE K1 OH DECAY, K2 OH LEVEL (perc.c). SEQ: a hat step held, K1 HH / OH (main.c's knob name),
  an open step's upper half hollow. Screens: HI-HAT now HAT (BKF_LONG, PAD_TITLE, KHH's say, the Studio). Probes hopen
  ohd ohl; scenario hatopen; engine test.
- 909 drums (28 Nov 2026, 0.9.97, FLEXOR: "les drums une base de 909"; "ok go kit A" on his 909 Lab,
  https://claude.ai/artifact/QKvcX2fZQJvTg8SfTah86C, store `lab909/choix`, rendered by tests' own perc.c, no host): perc.c
  PRESET's snare 909 (0.80 0.36 0.50 0.60 0.60 0.10), the hat's 909 CH and 909 OH (CLOSED and OPEN before, their places
  0 and 2 kept), the clap's 909 (its place 1); `PERC_DEF` {0, 0, 1}: perc_defaults and the memories (app.c defaults,
  track.c RESET DRUMS: memory m the preset (m + PERC_DEF) % 4, its PX_PRE named so, RESET DRUMS its extras off too). A
  saved drum never changes. Probe ppre; scenario drum909.
- Drums Lab DnB & crossbreed (28 Nov 2026, 0.9.99, FLEXOR: "des drums qui claquent comme dans la drum & bass ou le
  crossbreed"; on https://claude.ai/artifact/39HJdwyqZhs5C739TwZNz3, store `labdnb/choix`, his note "rajoute tous les
  presets"): ui/perc.c PP_SN's DNB TIGHT ROLLER DNB FAT AMEN SNAP CROSS CROSS FOLD CROSS SMASH after GABBER BITS, PP_CP's
  DNB CLAP CROSS CLAP, PP_HH (the hat's first presets past its four: DNB HAT DNB METAL CROSS HAT; pp_nb / pp_ext); the
  engine as it is, rendered by tests' own perc.c (no host), each LEVEL brought to the 909's loudness (the page heard them
  level). A saved drum never changes; a sample's PRESET name follows PX_RSV, not the index. Scenario drumlab.
- SNARE LAB (28 Nov 2026, FLEXOR: "crée un SNARE LAB avec la possibilité de layer le snare avec un clap dans un onglet
  du snare lab ou c'est pertinent, le but va être d'essayer de créer un système de fabrication de snares"): the snare
  page's parts after SPACE, EXPERT (ui.ppage 3..9, perc_pg 4..10, `perc_npg` ALGORITHM's round; the hat and clap keep
  three): CRACK, BODY, NOISE, CLAP, CLAP +, GATE, MAKE (ui/perc.c `SNL_*`, `snl_value` / `snl_turn` / `snl_norm`; the
  picture's title LAB). dsp/perc.h SNL_* (24 bytes, the int8 ones signed around as it was), perc_set_lab,
  `perc_lab_ms`; perc.c `snare_lab_tick` (taken only when a byte is set: all 0 snare_tick, bit for bit), `lay_tick` (the
  clap layer, clap_tick's, its own state in pv_t, LW_NEW its delay; GLUE CLEAN through `lx`, added after voice_out),
  RING a Chamberlin SVF (RING_G), the GATE `sgate` / `gg`. Each snare memory's in set2.slab[10] (`snl_of`, `snl_cur`),
  set2.sl_style MAKE's STYLE; a PRESET (pp_apply), RESET DRUMS, RESET ALL clear it; SEL + ARP copies it (`clip_snl`).
  MAKE: `SNL_RANGE` each style's ranges (a range below the least: off that often), PX_PRE `PP_MADE` 0xFE named MADE,
  `snl_undo` (a turn left swaps back); MUTATE keeps what is off; CLAP IN the CLAP voice's TUNE SNAP DECAY TONE (CLAP
  turned on from nothing does it too). Probes ppg snl0 snlclap snlgate snlstyle snlany; scenario snarelab; engine test
  test_snare_lab. Image 562,976 B, RAM 94,792. Next (FLEXOR to say): the ranges by ear.
- HAT LAB and CLAP LAB (29 Nov 2026, FLEXOR: "on va faire un hi-hat et un clap lab ... de la même façon que le snare ...
  avec plein de façons de les modifier, de les transformer"): their parts after SPACE, EXPERT, six each (ui.ppage
  3..8, perc_pg 4..9; `lab_np`): the hat METAL FILTER CRACK MOVE GATE MAKE, the clap BURSTS BAND CRACK BODY GATE MAKE
  (ui/perc.c `XL_*`, `xl_value` / `xl_turn` / `xl_norm`, `ppage_name`; page n's K1-K4 the bytes 4n .. 4n + 3).
  dsp/perc.h PL_N 24, HHL_* / CPL_* (20 bytes each, GATE FADE HOLD CURVE the snare's), perc_set_lab(voice, l),
  perc_lab_ms(voice, l, ms); perc.c `hat_lab_make` / `hat_lab_tick`, `clap_lab_make` / `clap_lab_tick`, `lab_common`
  (CRACK, the GATE), taken only when a byte is set (`lab_any`: all 0 the old code, bit for bit). Each memory's in
  set2.hlab[10] / clab[10] (app.c `lab_of`, `lab_cur`), set2.hl_style / cl_style; MAKE's K4 RESET (the lab off, left
  back), `XL_RANGE` each style's ranges; `snl_undo` holds its voice. PRESET, RESET DRUMS, RESET ALL clear it, SEL + ARP
  copies it. SELECT past a sound's last tab (main.c's EN_SELECT on PG_KICK and PG_PERC): the next sound's first, KICK
  SNARE HAT CLAP round, before the first the one before's last (kick scenarios that wrapped SELECT recounted). Probes
  hlany clany hlwave hlsweep clburst clthump hlstyle clstyle esound; scenario hatlab; engine test test_hat_clap_lab.
  Image 573,848 B (~7.7 KB left), RAM 95,416.
  The tabs' arrow (29 Nov 2026, FLEXOR: "des petits > après le dernier onglet pour inciter a passer sur la fenêtre
  d'après"): main.c `tab_next` after the KICK's sections (pad 3 gap 2 now) and the drums' (pad 2 gap 2), lit on the last
  tab, and `tab_prev` before them (FLEXOR: "des flèches des deux côtés"), lit on the first; the drums' PRESET tab named P, as the kick's, for the room.
- The drums' pages as the KICK menu (29 Nov 2026, FLEXOR: "quand je clique sur Edit, ça m'envoie sur une page avec
  seulement les snares ... en haut des onglets et en bas des sous-onglets ... j'ai plus besoin d'avoir un menu où en
  haut il y a marqué Snare, hi-hat et clap"): EXPERT only (BEGINNER keeps KICK SN HH CP, SELECT round them): EDIT the
  next drum as before (KICK SN HH CP round), SELECT the drum's sections (ui/perc.c `PSECT_NAME` / `PSECT_PG0` /
  `PSECT_NP`, `psects`, `psect_cur`, `perc_sect_turn`, `perc_pg_set`: the snare SOUND SHAPE SPACE TONE (CRACK BODY
  NOISE) CLAP (CLAP CLAP +) GATE MAKE, the hat and clap theirs: HAT LAB below), main.c draw_tabs those tabs (no DRUMS
  label), perc_picture the section's parts at the foot where the four drums' row was (keys 1-4 stopped still play
  them); ALGORITHM every part in turn as before (lb_scan unchanged). The VST's drum card picks SN HH CP by EDIT
  presses (its pickDrum). Scenarios drumbig, domains.
- Drum presets (11 Nov 2026, in progress): FLEXOR picks styled presets by ear on listening pages (rendered on the
  host); his picks, the prototype engine and the plan in `docs/sounds/PERC_PRESETS.md`. His aim: BEGINNER's drum pages
  only a PRESET and an FX, EXPERT every setting (accessibility: surf the machine first, the depth after).
  0.225: the engine's extras (perc.h PX_*: DROP, DTIME, DIRT, LIFT, ROOM; `perc_set_x`), per memory in `smem` (the
  MELODY's old place, `perc_x()`, `set.pxv` = PX_OK), FLEXOR's presets PP_SN / PP_CP in ui/perc.c with their FX,
  pages SOUND / SHAPE (K4 DIRT) / MORE, BEGINNER's PRESET / FX / LEVEL / TUNE.
- DRUM FILTER (17 Nov 2026, 0.9.67, FLEXOR: "moins agressifs, comme sur une DJM-A9"): SYSTEM › EFFECTS K3, the drums'
  filter's kind (brk_fx.c `brk_fx_drum_type` / `brk_fx_drum_hz`, BRK_DFT_*): CLASSIC (as always; untagged), SMOOTH
  (Butterworth, a mixer's taper, narrower), SOFT (6 dB one pole), RESO (a peak); app.c `dft_kind` in set.click_gone
  (0x60 | it: the metronome's old byte), pushed each block before `brk_fx_drums_dj`; the screen's Hz through
  `brk_fx_drum_hz` (pads.c kick_flt_text). SMOOTH: a detent two steps (0.9.68, FLEXOR: "pas assez réactif", kick_flt_turn). Free bytes left: the BT bytes (rsv6[2] bit 3 SEL WHITE's since 0.9.70) `bta_on` / `bta_codec`.
- Drum samples (15 Nov 2026, 0.9.45, FLEXOR: "importer des samples type snare, hi-hat, clap", the site's IMPORT tab): a kit
  of three in OBJ_BLE's two sectors (0xDE000, 8 KB: no Bluetooth, nothing else writes there; app.c `KIT_AT`, `kit_scan`,
  `kit_ent`, `kit_name`, `kit_has`), IMA ADPCM read from flash as it plays (perc.c `perc_set_sample`, `sample_tick`;
  adpcm.c `adpcm_at`); a drum plays its sample while its perc_x PX_RSV is PX_SAMPLE (the last PRESET, ui/perc.c
  `pp_nb` / `pp_n`, `perc_smp`); SysEx zone 2 (`kit_sysex`: 1 INFO, 2 BEGIN, 3 DATA, 4 COMMIT, 5 READ, 6 DELETE);
  app/site/import.html (site_style.py `imp`, the nav's Import), tools/kit_frames.py the same kit in Python; tests
  drum_kit.sh, import_page.sh. WIPE MEMORY erases it (the store map's), RESET ALL keeps it.
- A drum's page opened from anywhere (24 Dec 2026): edit_open alone sets its view (`ui.pbig`; from SEQ's snare lane it
  opened the CLASSIC one), the CLASSIC view asked by hand (EDIT held) kept; main.c redraws the strip on leaving
  PG_PERC too (its picture stayed on HOME, MIX, EFFECTS and ARP). Scenario drumpage.
- (Out since 26 Dec 2026, VERSION 18: ui.md, NOTHING TURNED PLAYS BY ITSELF.) **A drum turned is heard** (25 Dec 2026, branch next): with no pattern written on a new FM-1 the SNARE, HAT and CLAP pages were silent while it played (the TUTORIAL's step 13
  too). While it plays and the pattern in hand has no step of the drum, a turn on its page, or the KIT, plays it once, 80 ms after the last detent, each 250 ms of a long turn
  (ui/perc.c `dr_hear`, `dr_hear_poll`, called by the main loop). A drum the pattern plays is not doubled; stopped, the white keys 2 to 4 as before. Probe dheard, scenario tutorial.
