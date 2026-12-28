# MIX and effects: FILTERS, BREAK MIX, DUCK, CROSS, the reverb, SPEAKER, VINYL BREAK

(Notes for Claude sessions, by subject: CLAUDE.md has the rules and the index. Newest facts win over older ones in the same file.)

- **ARP's TAKES has BRK+DRUMS** (28 Dec 2026, VERSION 35): drums.md, first entry. The old BREAK is that; BREAK is the break alone.
- **A new effect of ARP's is a line of app/dsp/ovl2.h** (26 Dec 2026, the CUSTOM BLACK alone: custom.md, *ARP's second sixteen*) and its function, in ovl.c, brk.c, kick.c or keep.c (on the echo's line: one at a time, and against a DUB or SPACE's ECHO the newest wins; custom.md). The sixteen, one by one: keys.md.
- **OCTAVE, SMASH, LOW CUT: ARP's effects 14, 15, 16** (26 Dec 2026, VERSION 14, chosen by Claude for FLEXOR to judge on the FM-1, none heard by them yet; dsp/ovl.c). OCTAVE (`ov_oct`): each 16th of the beat is taken as it comes and read slower, so a hit is on its
  16th and 1 kHz comes out at 500 Hz; AMOUNT 0 to an octave; mono, a line of its own (2,048 samples, 4 KB of SRAM); TAKES BREAK to start. A kick's sub goes to 25 Hz with it. SMASH (`ov_smash`): a level follower, 1 ms up, 40 down, what is quiet up to 24 dB louder,
  then soft; +2.5 LU on a break at 70, -0.4 on a kick. LOW CUT: RISE's filter still, 60 to 380 Hz by AMOUNT, at once in, at once out. OCTAVE runs before the others, SMASH after DIST and before CHOP. Not taken: a noise riser (NOISE was refused), an echo (no room for its
  line, DUB does it), a comb and vowels (never again). Measured on UPDOWN 165 and a built-in kick at -14 LUFS: DIST is +6 LU on a break, the loudest of the sixteen, PAN +2: left as they are, to FLEXOR's ear.
- **THE THIRTEEN EFFECTS ARE BACK ON PRESETS, MAGIC EQ AND MAGIC MBC OUT** (26 Dec 2026, VERSION 13; FLEXOR, on the public version: "tu peux enlever le magic EQ et le magic MBC ... est-ce qu'il y a des FX qui ont été
  supprimés? Parce que j'ai l'impression qu'il y en a quand même un peu moins"). FILTER PUNCH FLANGER RING MOD TREMOLO REVERB DELAY TAPE CLIP had left the wheel in VERSION 4 (S4, `MFX_HID`) without FLEXOR being told so plainly; told, they said "tu peux faire
  les modifs dont on a parlé". `MFX_HID` 0: the engine never lost them, their pictures and their words cost 1,232 B. The kick's FX1, FX2: all but REVERB, DELAY. Their MORE and MOD pages stay out (`MFX_NOMORE`, `MFX_NOMOD`), a save's play. A slot saved with one of the two
  MAGIC plays as it was, under EQ or COMP (their marks rsv[0] are read by nothing but the scenarios' `mb_pre`). Scenarios fxplain (was magic), fxeasy, fxsaved, fxmem.
- **A new FM-1's LEVELS: BREAK 80 %, KICK 100 %, DRUMS 100 %** (28 Dec 2026, VERSION 37, FLEXOR: "Il faut qu'une machine neuve commence sur 80% pour le break, 100% pour le kick et 100% pour le drum"; 100 80 80 before): factory.c `fact_mix`, the public one's, and so RESET's FX AND
  MIX and EVERYTHING; the CUSTOMs keep FLEXOR's own, 55 100 100; a saved FM-1 its own. Four kicks on each beat, stopped at none: 0.6 to 0.9 dB louder than before, no clipping (simulator). Scenarios fresh, sitepics, freshkeys (nothing held differs by 0.2 dB from one take to the next now: its limits 3).
  The same day FLEXOR: "il faut aussi qu'une machine neuve ne démarre pas sur des FX déjà attribués, mais pas de FX. Et il faudra descendre pour en mettre": it was so already (next line), checked on a blank FM-1 and on a 0.9.137 save after RESET, EVERYTHING. What shows four effects is an FM-1
  UPDATED from 0.9.137: its own saved CRUNCH FILTER FLANGER RING MOD, off, which a restart never touches; RESET, FX AND MIX empties them.
- **A new FM-1's FX slots are EMPTY, their tabs FX1 FX2 FX3 FX4** (26 Dec 2026, VERSION 18, FLEXOR: "il n'y a rien à la base, les FX soient vides, mais qu'il y a, au lieu d'un petit trait où il n'y a rien, FX1, FX2, FX3, FX4, comme c'était
  le cas avant"): fx.c `fx_tab`, page.c `page_say` (the header FX1, not FX FX1), factory.c `fact_fx` (the CUSTOMs too, and RESET's FX AND MIX). An effect put in gives its tab its name. A saved FM-1 keeps its four. Scenarios fresh, freshcustom, reset, sitepics.
- **Until VERSION 17, a new FM-1's FX slots: DRIVE, CRUNCH, EQ, COMP, all OFF** (26 Dec 2026, VERSION 12, factory.c `fact_fx`): the wheel's four, as it brings them, SPACE OFF. 0.9.137's were DRIVE FILTER FLANGER RING MOD, three of which had left the wheel (back since VERSION 13). LFO's tabs are 0.9.137's, plain (`fact_mix`): DUCK OFF, BRK MIX all 0 dB and WHEN OFF, CROSS OFF, MASTER clean; until VERSION 11 they were FLEXOR's (evolution.md, *VERSION 12*).
- MIX › FILTERS (28 Nov 2026, 0.9.97, FLEXOR: "go pour la page filter dans LFO", the page stored on the menus page,
  `choix/menus` filters): MIX's fifth tab (ui.mpage 4, EXPERT; the tabs tab_pad 2/2 so five fit): K1 BREAK FLT, HOME's
  break filter's kind (set2.bft, BRK_DFT_*: CLASSIC as it always was, SMOOTH a Butterworth with a mixer's taper, SOFT one
  pole (fx_samples' dj_b1..dj_d1, q.soft / q.g1), RESO a peak; brk_fx.c `brk_fx_brk_type`, `brk_fx_brk_hz` (pads.c
  dj_text's Hz too); the FILTER pad's throw stays CLASSIC with its own RESO), K2 DRUM FLT (dft_kind, SCREEN FX's K3
  until 0.9.96), K3 RESO (set2.freso 0..100, 2 % a detent, `brk_fx_reso`: `res_of` adds it to both filters' 12 dB
  kinds, 0 bit for bit as before, 100 k 0.2), K4 KICK SWITCH (SCREEN FX's K4 until 0.9.96); SCREEN FX's K3 and K4
  empty. Probes bft freso; scenario filters (drumflt, kill moved there); engine test (each kind at the cutoff).
- BREAK MIX (5 Dec 2026, FLEXOR: "rajoute un FX ... mixer le break ... le kick, le snare, le hi-hat plus fort ou moins
  fort ... un fader qui commence à 0"; then, the same day, "break mix tu peux mettre dans LFO (un onglet brk mix avec
  exactement le même truc) ... une touche noire pour régler le FX break mix ... rajoute une option OFF parmi les options
  de k4 ... tu peux enlever le break mix des FX"; "le même principe que les filtres ... par rapport au cran de sûreté ...
  1,5x plus vite"): MIX's sixth tab BRK MIX (ui.mpage 5, EXPERT; mixer.c its faders from 0 dB in DR_COL and ACTIVE's
  four) and the black key `BKF_BMX`, last in BKF_* (BKF_N 49; the grid's DRUMS row after KCP; the K3 left-of-R8
  scenarios one more): a press OFF / back to its ACTIVE before (`bmx_last`), held K1-K4 its four (bk_more), lit while
  on. K1 KICK, K2 SNARE, K3 HAT 0..100 (50 0 dB, 0 OFF, below 0 dB x 0.48, above x 0.24: -24 .. +12 dB; 3 a detent),
  back at 0 dB held there while turned the same way until the knob rests 500 ms (HOME's filters' flt_turn; `BMX_LK`,
  `BMX_LT`); K4 ACTIVE OFF (the start) / WITH KICK / NO KICK / ALWAYS (named KICK PLAYS / KICK KILLED since 15 Dec 2026, FLEXOR: "si on ne lit pas le manuel, on ne sait pas la différence" with ON KICK; `bmx_heard`: KIL holding the kicks, app.c
  `bmix_kq`; main.c kil_link_poll applies the chain again when it changes). Stored in set2.ptest's unread bytes (30 Nov
  TEST's; no room in SRAM for set2 to grow by 4: the merged globals' padding took 32): [8..10] the hold (RAM in effect),
  [11] bmx_last, [12] BMX_TAG 0xB7, [13..16] `bmx_b` (1 + level, ACTIVE); untagged all 0 (`bmx_tag`, set2_defaults and
  load). fx.c `bmx_value` / `bmx_turn` / `bmx_norm`, `BMX_KNOB`, `BMX_ACT_NAME`. app.c fx_apply hands `bmx_gain(j)` to dsp
  brk.c `brk_role_gain` (each slice by its Slice Map role, a snare's first, then a kick's, then a hat's; `role_gains`
  once a block, ~80 ms glide; 1, 1, 1 bit for bit). 0.9.123 had it as an effect of the chain (brk_fx.h `FXT_BMIX` 16,
  kept for this): app.c `bmx_from_fx` at power-on moves a saved one here (when ACTIVE is still OFF), its slot EMPTY.
  Probes mpage bmkick bmsnare bmhat (the gains as heard, x 100); scenario breakmix; engine test test_break_mix.
  The DUCK spares a raised role (5 Dec 2026, FLEXOR's go for option 1 of four: "le duck suit BREAK MIX
  automatiquement"): dsp brk.c `rg_pr` (each slice's share, its role's dB / 12, 0 .. 1, only with `kk`), voice_tick's
  fourth sum `pa`, `brk_duck_part(p)` the render's `duck_pt[APP_BLOCK]` (set while DUCK is on and takes the break), the
  BREAK fader's and KILL BREAK's gains on it as on mono; the DUCK then mono * g + depth * de * duck_pt (all 0 at 0 dB:
  bit for bit as before). Engine test test_duck_part (none, +12 all, +6 half, a kick slice none). SRAM free 5,740 B.
  A choice since (5 Dec 2026, FLEXOR: "que le snare soit affecté ou non par le duck par un paramètre ... par une
  sélection plutôt que d'office"): MIX › DYNAMICS K4 D SPARE (DUCKS there before; ROUTING's K3 and the knob function
  DUCK's K4 still DUCKS): OFF (the start: nothing spared), SNARE, HAT, SN+HAT (those slices whole, the role as BREAK MIX
  takes it, a snare's first), RAISED (the dB share above); set2.ptest[5] app.c `DS_TAG` 0xD0 | it, `dspare`, `DSP_NAME`,
  brk_duck_part(p, mode) (dsp brk.c `ds_mode`; RAISED with `kk`, the others not); RESET MIX OFF. Probe dspare; scenario
  duckpick; engine test (OFF, SNARE at 0 dB whole, SN+HAT a kick slice none). LOW (20 Dec 2026, FLEXOR: "DUCK sur
  les basses seulement ... oui si c'est paramètrable"): past RAISED, LOW 63 80 100 125 160 200 250 315 400 (DS_TAG |
  5..13, app.c `DSP_LOW`, `DSP_HZ`, `DSP_LG`; an older firmware reads them OFF): the render's DUCK block splits the
  break (a Simper state-variable low-pass, Q 0.707, file-scope `lw1` / `lw2` / `lw_on`, from nothing when DUCK was off)
  and takes (1 - g) x (LP + 0.414 BP) off it: its lows ducked, the knee never over +0.8 dB (1 - LP alone was +1.8),
  g 1 the break exactly; the throws and the drums as ever, brk_duck_part none (`dsp_blk`, D SPARE read once a block);
  OFF .. RAISED the old loop, bit for bit (every CI scenario's shots, wavs, logs). Probe ducklw; scenario ducklow.
  Image +604 B, SRAM -16 B.
  ACTIVE's sixth, ON 5+13 (6 Dec 2026, FLEXOR: "les active snare soient juste effectifs sur le step 5 et 13 pour avoir cet
  effet snare sur la moitié de la mesure"): bmx_b[3] 5 (an older firmware reads OFF), brk_role_onkick(2, ..): dsp brk.c
  `rg_bb`, a voice's kk on the break's own 16ths 4 and 12 of a bar ((steps_total - pat_org) >> p_bslow: BRK SEQ's),
  `rg_slx` / `rg_prx` the gains of a voice begun elsewhere (every role's but the snare's); engine test bb_run; scenario
  breakmix (breakmix_on513.png). Heard only while the kicks play (7 Dec 2026, FLEXOR: "que le réglage 5 plus 13
  dépende des kicks ... ça monte pas le volume quand les kicks sont tués"): app.c bmx_heard ON 5+13 as WITH KICK.
  The page laid out (6 Dec 2026, FLEXOR: "le texte sort des cases ... que tout soit parfaitement cadré ... la ligne en
  bas qui montre les touches noires pour l'enlever"): common.c `BMX_PAGE`, mixer.c draw_mixer 118 rows (88..205) there,
  main.c draw_foot its cards alone from 206 (as SEQ); ACTIVE's six boxes 55 x 16, 17 apart from y 15, their names
  centred (FONT_T only past 51 px); the faders 100 rows from 15. Scenario breakmix.
  ACTIVE's fifth, ON KICK (5 Dec 2026, FLEXOR: "seuls les snares qui se joueront sur des kicks qui sont placés dans les
  steps du séquenceur seront plus forts ... un effet un peu crossbreed"): bmx_b[3] 4; the render hands dsp brk.c
  `brk_role_onkick` the pattern's kick steps each block (drum_now[DR_KICK]'s four bars, X2 / X4 as they add; KIL holding
  the kicks: none), `rg_km[2]` (all ones but in ON KICK, brk_init too); a voice begun keeps `kk` (its step's bit,
  voice_start_in), voice_tick takes the gains only with it. Probe bmact; engine test (no kick step, every step, every
  other).
- CROSS (5 Dec 2026, named XBREED in its first TEST, FLEXOR: "une fonction qui remplace ou invisibilise plus ou moins l'attaque du kick par un snare
  quand c'en est un, pour faire comme du crossbreed et garder bien la tail du kick"): MIX's seventh tab (ui.mpage 6,
  EXPERT; the tabs short LEVEL ROUTE MASTER DYN FILTER BRK MIX CROSS unless the long ones fit; the header CROSS):
  K1 AMOUNT OFF / 5-100 % (off_turn's safety detent), K2 LENGTH, K3 RETURN (XB_MS 2 .. 200 ms), K4 ON SNARE / SN+GHOST
  (the PERC role too) / ANY HIT / BRK MIX (same day, FLEXOR: "que le cross fonctionne avec le break mix ... sur les
  snares concernés par le break mix": a snare slice while bmx_gain(1) > 1, BREAK MIX heard and its SNARE above 0 dB;
  ON KICK's snares fall on the kick's steps anyway). dsp brk.c `brk_hit_events` (each step's slice begun by on_step, its offset and roles:
  voice_start_in's `hs_new` on the main voice); app.c after kick_render: a kick hit within XB_NEAR (12.5 ms) of such a
  slice (this block's or the last one's, `xb_sn`) lowers the kick buffer 1 - AMOUNT (1 ms in), held LENGTH, back over
  RETURN (smoothstep), the rest untouched (OFF: no work); not when the role is silent (bmx_gain < 0.06), the break's
  fader at 0, KILL BREAK or the GAP. A snare starting in the next block after a kick (a NUDGE earlier) is missed.
  The first kick back after KIL never lowered (5 Dec 2026, FLEXOR: "à la première activation et au premier kick, le kick
  passe avant le snare et même l'attaque"): the render's `xb_first` (set while kil_k, cleared by the next kick, CROSS
  OFF clears it), `xb_skips`; probe xbskip; scenario xbreed (KIL held and let go twice, ANY HIT).
  Stored in set2.ptest[0..4] (the 30 Nov TEST's unread bytes): XB_TAG 0xC8, AMOUNT 0..20, LENGTH, RETURN, ON (`xb_tag`,
  set2_defaults). ui/fx.c `xb_value` / `xb_turn` / `xb_norm`, `XB_KNOB`; mixer.c's picture. Probes xbamt xbhits;
  scenario xbreed.
- **CROSS TAKES THE DRUMS' SNARE** (28 Dec 2026, VERSION 39, FLEXOR: "il faudrait aussi que les snares ddes drums puissent passer par le cross comme les snares du break"): WHEN's two more, at the end (a saved WHEN sounds as it did): DRUM SN (4), the
  drums' snare alone (SEQ, a key, a roll, MIDI: `who[]` after the drums' mutes; DRUMS at 0 % takes nothing), BOTH SN (5), it and the break's SNARE. `XB_ONS` 4 where the drums are cut. An older firmware reads the two as SNARE. CRACK still takes the break's snare
  only. The VST and VST-X: after the release. Scenarios crossdrum, mixtabs.
- The reverb at 11.025 kHz (28 Nov 2026, 0.9.99, FLEXOR: "garder une reverb quand même même si elle est simplifiée",
  his choice A): brk_fx.c's plate (Dattorro) runs every fourth sample, `RV_SR` 11025 (RV() its lengths, RV_PRE 662,
  RV_EXC 6), `rv_step` (the input through a one-pole at ~7 kHz, summed over four, the outputs between two ticks
  interpolated; damping's pole squared, the low cut and the wobble at RV_SR): the REVERB slot and KILL BREAK's tail
  alike. rv_mem 18,048 B (36,034 before): RAM 78,608 of 98,304. The tail's decay as before to 0.1 dB, 2-5 kHz ~3.7 dB
  under. The engine test's second-slot check allows 3 % (an impulse's place among the four samples).
- SPEAKER (28 Nov 2026, 0.9.98, a player's ask through FLEXOR, "une petite fonction pour aider ce monsieur": recording
  on a laptop over USB, the speaker played too): MIX › LEVELS K4 ON / USB OFF / OFF (set2.spk, `SPK_NAME`); app.c
  `spk_poll` (each frame): cut when OFF, or USB OFF and a computer connected (`usb_pc`: plat_battery 4 on the device,
  plat_usb_session on the host), never with headphones in (fm1.toml `headphones = true`, plat_headphones 1). Cut:
  `app_spk_cut` (app.h APP_GAIN 0) then plat_usb_audio_full(1); app_render puts MASTER's gain on itself, so the USB
  recording's level never moves; the speaker silent. LB_BIG: never. Probes spk spkcut; scenario speaker (its wavs: the
  speaker 0, the USB as ON).
- Smoother for live (27 Nov 2026, 0.9.92, FLEXOR: "le changement se fait trop brut ... des settings adaptés au live ...
  plus doux"; for every player, no option for now): brk_fx.c HOME's DJ filter (`dj_s`) and the drums' (`djk_s`) 0.07 a
  block (~80 ms, 0.3 before); each slot's p[0..2] and MIX (p[3]: mix follows p[] in brk_fxslot_t, `pm`) glide in
  mod_block (`ps_s`, 0.15 a block, `glide()` lands exactly within 1e-3), before its MOD (a LFO as fast as ever); a new
  effect, or brk_fx_init (`ps_t` 0xFF), takes them as set. kick.c: the PRE EQ runs its bells by band (a band at 0 dB is
  no bell, bit for bit; one switched no longer shifts the others' state); the SUB SPLIT going OFF (X FREQ or XSB) keeps
  its last X FREQ (`xo_last`, kc_make) while a voice's weight (`kv_t.xw`, kv_tick, ~15 ms a sample at a time) sends
  its lows back into the drive. Engine tests: HOME's filter glides; X FREQ OFF mid-kick no step (1.04 a sample without
  the fade). The FX amount (MIX's FX) and the kick's other settings still step (flash: 581,468 B locally, ~96 B left).
- VINYL BREAK and the drums (17 Nov 2026, 0.9.67, FLEXOR: "le vinyl stop coupe le kick"): held with THRU BOTH or KICK,
  the drums' steps come from the render's record clock (app.c `v_pos`, from the pattern's last step `v_idx` + `v_since`,
  advancing by the tape's speed `spd`): kicks and drums further apart down to the stop, slowed by kick_speed/perc_speed.
- The FX page's row (24 Dec 2026, the next LOAF BREAKER): five tabs, the chain's four slots by the name of what is in them (an empty one
  `-`, MB COMP as COMP), then SPACE (`draw_tabs`, `tabs_row`: they share the row). The names were drawn one after the other: the four an FM-1 in use has
  had since 0.9.138 and before, CRUNCH FILTER FLANGER RING MOD, pushed SPACE's tab off the screen; nobody saw it while the simulator started with
  a new owner's DRIVE CRUNCH EQ COMP (tools/layout_check.sh says it as CLIP now that it doesn't).
- The kick's TREMOLO (24 Dec 2026, S7, the next LOAF BREAKER): `brk_fx_kick(x, n, hit)` is told where the last kick of the block begins (+ 1; 0 none), so its cycle
  starts again there, from the shape's open side: each kick the same, its attack whole. The chain's TREMOLO runs on as before. (And a SUB SPLIT
  switched off or on as a kick sounds leaves, or comes, at the next one, no longer after 95 ms: kick-sound.md; tests/engine/test_hits.c)
- **LFO is a door of five parts** (25 Dec 2026, S4, SPEC 2.6, the next LOAF BREAKER): `MIX_DOOR`, ui/mixer.c, parts M_LV M_BX M_DK M_CR M_MA: LEVELS (BREAK, KICK,
  DRUMS, FX), BRK MIX (KICK, SNARE, HAT, WHEN), DUCK (DUCK, RELEASE, TAKES), CROSS (AMOUNT, LENGTH, RETURN, WHEN), MASTER (COMP, MAX OUT, FILTERS,
  RESO). ALGORITHM the break, PRESETS the pattern. LFO held + K1-K4 on any page: LEVELS' four (`lvl_fast`: 5 % a detent, 2 on the page itself). SPEAKER is GLO,
  SETUP's (S5b). ROUTING, DYNAMICS and FILTERS above are gone; what they held is saved, plays, and moves by no hand here: RATIO, COMP's and DUCK's
  attack, KICK SWITCH, the drums' THRU.
  - **A saved pair, one word** (SPEC 2.0): TAKES is DUCKS (`set.duck_what`) and D SPARE (`dspare`) in one wheel, ALL, BREAK, NO SNARE, LOW 400 .. LOW 63 (`TK_ORD`, `tk_put`);
    FILTERS the kind of the break's DJ filter and the drums' both (`FT_ORD`, `ft_put`). A pair the wheel hasn't reads DRUMS ONLY, NO HAT, SN+HAT, RAISED, with +D when the drums
    are ducked too; SMTH/CLAS, the break's then the drums'. Nothing writes it before a hand turns, and past the wheel's end it is found again (common.c `wheel_step`, the
    ground's). Scenario mixpairs, every pair.
  - **A card that isn't heard turns, and the header says why** (`mx_wait`; 25 Dec 2026, FLEXOR: "je pense que ce serait quand même mieux de pouvoir y toucher": ui.md, *A knob turns*; until TEST 3 these waited, dim):
    BRK MIX's K1-K3 while WHEN is OFF (NOT HEARD: WHEN IS OFF; the BMX key held plays them), DUCK's RELEASE and TAKES (DUCK IS OFF), CROSS's three (AMOUNT IS OFF), LEVELS' FX while no effect is on (NO EFFECT
    ON), MASTER's FILTERS and RESO while BRK FLT and DRUM FLT are both OFF (HOME FILTERS ARE OFF: they are HOME's two filters', made ready for the next sweep). SPLIT's cards, SPLIT OFF, the same (SPLIT IS OFF).
    TAKES, WHEN, FILTERS have no bar: they are lists.
  - DUCK's picture keeps four rows of ground over the keys' strip (`dk_pic` RH 98: its last bar stood a pixel over it). Scenario stranger3.
  - Pictures: LEVELS' four faders and their meters, FX's five lights (the four slots, SPACE); BRK MIX's faders from 0 dB, an empty one says OFF; DUCK the drums, the break, its lows
    over one kick at this tempo, what each gives up in red, the snare or the hat left alone standing; CROSS a kick over 300 ms; MASTER COMP and its meter, IN (app.c `meter_in`,
    the level that reaches the last limiter), the ceiling, OUT, the four kinds, RESO.
  - A new FM-1's mix is FLEXOR's of 23 Dec 2026 (factory.c `fact_mix`, SPEC 4.1): BREAK 55,
    KICK and DRUMS 100, DUCK 32 % 52 ms NO SNARE, the snare +6 dB ON 5+13, CROSS 20 % 200 / 200 ms on BRK MIX, SMOOTH; the four slots DRIVE CRUNCH EQ COMP, off; SPACE OFF. Scenarios
    mixtabs, mixpairs, ducklow, duckpick, filters, drumflt, breakmix, xbreed, lfomix, fresh.
- **FX's four slots are a door** (25 Dec 2026, S4, SPEC 2.5): `FX_DOOR`, ui/fx.c. PRESETS: OFF (an empty slot), then the thirteen, DRIVE CRUNCH EQ COMP first (`fx_type_turn`; VERSION 4 to 12: those four and, last, the one the slot was saved with);
  the slot's own, come back to, as it was (`fx_was[]`, RAM: its settings, extras and bands whole, to the bit, until the power goes); picked, it is on. A new EQ comes in flat, a new COMP plain (MAGIC EQ, MAGIC MBC until VERSION 12). DRIVE's K2 is SHAPE (`fxx[].x[0]`, on MORE before), its LEVEL as saved. `MFX_HID` takes an effect off the wheel (0 now); the slot it is in keeps its name, its sound, its four knobs. ALGORITHM moves nothing there (K1 TO K4): **MORE, MOD and COMP's bands turn nowhere in this version**, the Studio neither (it answers one part); a save's play.
  - **The wheel has two ends** (25 Dec 2026, VERSION 9, FLEXOR: "Dans la FX, fais en sorte que si je remonte tout en haut, je sois sur off et que ça revienne pas, que ce soit pas une roue infinie"): OFF
    all the way left, CLIP all the way right (the slot's own older effect until VERSION 12), a turn past an end says it again and moves nothing; the kick's FX1 and FX2 the same, as SPACE's wheel already was. In VERSION 4 to 8 a
    slot saved with FILTER, FLANGER, RING MOD (FLEXOR's) went round through it. OFF is the header's word for the empty type, whose name stays EMPTY (KIL's LINK TO, the Studio). The Studio counts its turns
    the same way (editor_now.js `fxNowList`). Scenario fxsaved.
  - **A slot off** (25 Dec 2026, FLEXOR, after TEST 3): its cards are lit, a turn moves the value and **the slot stays off**, as on 0.9.138: one gets an effect ready in silence, then switches it on. Its picture says
    OFF: SEL + FX (`FX_OFF`), the header the same behind NOT HEARD: . PRESETS, which picks an effect, still puts it on. (TEST 3: the first knob put it on.) A save of BEGINNER's kept slots 3 and 4 silent whatever
    their switch said: they show OFF until SEL + FX or PRESETS on that tab (`fx_quiet`, `fx_wake`: `set.novice` goes, the other of the two switched off as it was heard); no knob wakes them. One that KIL's LINK TO
    holds says ON, or OFF, WHILE KIL IS ON.
  - SEL + FX on it: this effect off or on; elsewhere `fx_mute`, all silent, RAM alone, EFFECTS MUTED or BACK, NO EFFECT ON when there is nothing. Silent, FX's knobs turn (since 25 Dec 2026) and the picture and the header say why
    (`fx_why`: THE FX FADER IS AT 0: LFO, EFFECTS MUTED: SEL + FX), and SEL + FX there gives everything back first. SPACE's TIME with ECHO OFF, its SIZE with REVERB OFF: NOT HEARD: ECHO IS OFF, REVERB IS OFF. LEVELS'
    FX fader turned while muted still ends the silence. SEL + REC: the effect as it comes (`fx_reset`),
    again within 4 s: as it was (`fx_undo`), the kick's FX1 and FX2 the same.
  - Pictures: the curve in and out (DRIVE, CRUNCH, CLIP), the EQ's over the sound's lows, mids and highs, COMP's three bands dipping, the nine others theirs of 0.9.137 (`x_plot`); an effect off the wheel: the mix going by. Scenarios fxsaved
    (all thirteen, saved, read back, to the bit), fxwake, fxeasy, fxmem, fxplain, fxmute, kfx. `fxold K TYPE` in a scenario puts one in as an older version's save had it.
  - What is in a slot is `fx_ty(k)`, never the byte itself in a table nor in a shift: a number this version hasn't (another version's save) is EMPTY to every reader, as the engine plays it;
    the byte stays as saved until PRESETS turns, and is found again where OFF is (alien, fxsaved; `fxold K NUMBER`). The undo of SEL + REC and the wheel's own copy know whose they are
    (`fx_of()`: the slot, the kick): a pattern can bring another kick meanwhile.
- **SPACE is saved, and has eight rooms** (25 Dec 2026, S4): `SP_DOOR`, ui/fx.c `spc_*` (`sp_*` is SPLIT's); `set2.space[4]`, last in set2: ECHO, REVERB, SIZE, TAKES, each 1 + its value, 0 an older save's
  (OFF, OFF, 60, ALL); TIME is `set.fx.dub_div`, the DUB key's. `spc_push` hands them to dsp/brk_fx.c `brk_fx_sends(e, v, size, some)` and dsp/brk.c `brk_space(roles, e, v)` (gains, set by app.c `fx_apply`): it
  obeys LEVELS' FX fader and `fx_mute` as the chain does, and doesn't go through the four slots. PRESETS `SP_ROOM[8]`: OFF ROOM HALL DUB SNARE ROOM SNARE DUB KICK HALL HAT DUB; turned finer the room reads YOURS, takes
  what it took, and is the last on the right from then on (`spc.own`, RAM; saved as the four are): since the afternoon of 25 Dec a wheel with two ends, OFF the first (it went round: one
  detent too many to the right of HAT DUB fell into silence). SEL + FX and SEL + REC: OFF, and back as it was (REC within 4 s). It rings the
  break, never the kick nor the snare, hat and clap. OFF, not a sample moves: 0.9.138's public evening and FLEXOR's save, the same file.
  - A save made here, then SAVEd by 0.9.138 (which plays it dry): its set2 ends after the first of the four bytes (3,800 B of the object), and the ECHO came back without its REVERB.
    app_init: an object that ends before the last of the four has SPACE OFF, whole (25 Dec 2026; counted to `space`'s end, never `sizeof set2`: a field added after it would put out every SPACE saved today).
  - **The rooms' values were raised after a measure** (AMEN14 175, FLEXOR's save, the kicks held out; the room alone against the break in the break's quietest quarter): by the SPEC's guesses ROOM -24.6 dB, SNARE ROOM -24.1, HAT DUB -22.4, SNARE DUB
    -17.8: nobody hears that. ROOM's REVERB 28 to 60, SNARE ROOM's 46 to 70, HAT DUB's ECHO 40 to 60, SNARE DUB's 56 to 66, and what TAKES picks goes in twice as strong (`spc_push`, x 2: a few hits a bar, the rest of
    the break covers what rings): all seven are 8 to 13 dB under. In FLEXOR's own mix (BREAK 55, KICK 100) their kick is 17 dB over the break and covers any room: it is heard in a KIL. To be judged by FLEXOR on the TEST.
  - **Measured again on a new FM-1** (25 Dec 2026, TEST 3 played as a stranger: AMEN10 135 at 170, its own mix, the kick 12 dB over the break; third octaves by 23 ms, the share of them that
    moves by more than 1.5 dB): SNARE ROOM 4.1 %, ROOM 0.7, SNARE DUB 0.6, HALL 0.2, DUB and KICK HALL 0.1, HAT DUB 0.0, where ARP's sixteen effects move 27 to 94 %: **with the kick on, six rooms
    of seven aren't heard** (the break alone: 5 to 35 %). A stranger turns seven presets and hears nothing. Proposal, left to FLEXOR and measured on a build of its own: twice the gain in `spc_push` and
    HALL 44, DUB 60 / 20, SNARE ROOM 60, SNARE DUB 70 / 20, KICK HALL 44, HAT DUB 90 / 16: 1.2 to 8.3 % with the kick, 20 to 44 without. Before a room has been saved, not after: the
    four values are what is saved, and a table that moved would read them YOURS.
  - **Left, to ask FLEXOR** (28 Dec 2026, read, not measured): since the second core makes SPACE and the chain, the guard still takes them off first, which gives the first core (the kick's) nothing, and the KICK FX last,
    FLEXOR's order of 9 Dec. A way that keeps their word: when the second core's part was over before the first came to wait for it, only the KICK FX are taken off. To be judged on an FM-1 near its limit alone.
  - **What it costs, and the overload guard** (25 Dec 2026, TEST 3, step last3; nobody had measured it): a block of sound of FLEXOR's save playing is 477,000 instructions (today's BLACK 471,000) with SPACE at OFF, 532,000 with a room
    that has the REVERB alone, 555,000 with the ECHO: +12 to +17 %, for as long as a room is on; with their KICK 2, the heaviest of the twenty, the worst block goes from 717,000 (today's BLACK 703,000) to 796,000 with DUB (721,000 once the guard has taken SPACE off). And the guard
    (`fx_process`, PRD E-7: two renders over 90 % within 0.19 s) took off the four slots, then the kick's two, never SPACE. **It takes SPACE off first** (`shed_sp`: the plate and the delay after the chain at rest, but for what a hand holds:
    KILL BREAK's tail, its echo, DUB's), then the slots from the last, then the kick's; each back after 2 s clear; nothing moves while the render is in time, or with SPACE at OFF. Its words (app_frame): SPACE BYPASSED, FX SLOT BYPASSED, KICK FX
    BYPASSED, CPU FULL: FEWER SOUNDS; this last couldn't come since 9 Dec: KICK FX BYPASSED was said with none on. `brk_fx_shed_space`; engine test test_overload_space; scenario overspace (command `overload`: a render over its time).
  - **On the second core since 26 Dec 2026** (room-cores.md): the echo after the chain and the plate are made with the chain's first pass, while the first core makes the kick; the drums, the echoes and the plate are joined after, in the same order, so not a sample changes. A room adds 66,000 (the REVERB) to 87,000 (DUB) to the second core's
    job and nothing to the first core's. The guard is as it was: it takes SPACE off first.
  - The Studio knows them by number: page 2, 0-3 the chain's slots, 4 and 5 the kick's, 6 SPACE (studio.c, tests/edxall.lst). Scenario spacesave; probes sproom, sp0-3, fxlit; command `spaceold a,b,c,d`.
- **LFO held, on stage** (25 Dec 2026, TEST 3 played by hand): with SEL locked (their black keys' SEL layer under one hand) LFO held + K1 left the hand on LEVELS instead of the page of before: `bw_before` put a page aside under no layer, which only
  "hold to borrow" for every button (LB_BORROW 1) needs. And a page asked for before LFO was quite up (HOME, EDIT) was taken back as it went up: `bw_after` gives the page of before back only while the held button's own page is on the screen. A black key held under LFO kept its own cards (RATE, START ..) over the levels
  K1-K4 were turning: while LFO is held the cards are the page's (`held_nth`, foot; and SEL's or REC's four, locked or held, step back the same way: app_frame's `sf`), the key's again as LFO goes up; and SELECT turned before LFO is up no longer leaves the title of the page that is left. **LFO held borrows K1-K4 alone**: a white key pressed under it, the level turned already or not yet,
  played a slice (LEVELS' keys) where today the page of before plays it (KICKS a rhythm, SEQ a step): `bw_before` gives that page back as the key goes down (`bw_back`), the next turn shows LEVELS again, LFO let go with nothing turned opens its page all the same
  (`bw_key`). And what KICKS plays goes on under LFO: KICK KEYS were in force
  on HOME's page alone, so LFO held stopped a rhythm held under the other hand and let the pattern's kicks back in (KEYS ONLY too): `bw_kk`, kkeys.c `kick_keys_page`; on the CUSTOMs the break recorded step by step isn't ended by it either. The
  page comes back as if never left (page.c `pg_back`: its `in` isn't asked): SEQ keeps its row (it opened on the first one again), a drum its OWN
  (the wheel away, LFO held once: the drum was lost), and a step held on SEQ whose key comes up under LFO is written. From 28 pages with six kinds of key held, LFO held and a
  level that moves nothing now leave every sample as it is without LFO. Found by ten minutes of two hurried hands at 230 BPM compared sample by sample with FLEXOR's BLACK of the day. Scenario lfohold.
- **KIL's LINK TO on the effect's page** (25 Dec 2026, TEST 3 played by hand): KIL let go, LATCH OFF, the effect was heard again but its four cards stayed dimmed until something else drew them: the foot was drawn before `fx_apply` had moved
  `kil_linked`. `fx_lit` asks `kil_link_now()`. Scenario kilcards.
