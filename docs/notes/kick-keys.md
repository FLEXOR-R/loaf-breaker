# HOME › KICKS: the white keys that play kicks, their rhythms, banks and chain, the scrolling wave

(Notes for Claude sessions, by subject: CLAUDE.md has the rules and the index. Newest facts win over older ones in the same file.)

- **TO DO: KIL's hold on the white keys, a setting** (28 Dec 2026, asked, not done; FLEXOR: "pour kil qui coupe aussi les touches blanches il faudrait que ce soit paramétrable (a voir après)"). An option, for the BLACK, and for the
  public version if this passes there (their page to tick, evolution.md). What a saved FM-1 does today must not change.
- **KIL quiets every rhythm of the white keys** (28 Dec 2026, VERSION 34, the CUSTOM BLACK's alone, `LB_KRK`; FLEXOR: "Dans la custom fais en sorte que les touches de séquence de kick (l'onglet kick et les assignations
  ailleurs) ne jouent rien si le kick est killed afin de pouvoir me préparer a jouer des séquences et tout lâcher pour jouer"). KIL held or latched (its WHAT KICKS or ALL, not DRUMS): a rhythm of HOME › KICKS (REPLACE, ADD,
  KEYS ONLY, CHAIN, its 1/8T, under DOUBLE too) or of MY KEYS (in place or added) is silent; the key is lit, latched, in the chain as ever, and its rhythm plays in its place in the bar as KIL lets go. Stopped, such a key's one kick
  is quiet under KIL too. Key 16 (KICKS' and MY KEYS'), one kick by hand and its REPEAT, plays through KIL, as FLEXOR asked on 19 Dec; the ROLL keys too. R KILL says what REPLACE does there, so K2's list has five (`KK_ORD`): a
  saved R KILL (code 5) reads REPLACE and isn't written over. The public firmware is as before: REPLACE through KIL, R KILL quiet. Scenario krkil (ci_custom.txt); custom.txt's R KILL part is out.
- **RESET, EVERYTHING FORGETS THE UNDO** (28 Dec 2026, both editions, in the simulator): SEL + SAVE on SEQ, KICK KEYS put the rhythm of before the RESET (a bank pasted: all of it) back into the new bank. reset.c clears `undo_bn` with the banks; not the page's
  load, which would lose a good undo at a page change. Scenario undoreset.
- **A white key held from another page starts nothing here** (28 Dec 2026, both editions, in the simulator): an effect of EFFECTS, a trick or a MY KEYS key held as KICKS came on the screen played the rhythm of its number too, key 16 its REPEAT and its knobs.
  `kick_keys_poll` counts a key pressed on KICKS alone (`ui.pgw` R_KK + 1); one held there stopped, then PLAY, plays as ever. Scenario heldkicks.
- **The tiles of the lit white keys are a little lighter** (26 Dec 2026, FLEXOR, of TRICKS, then "Fais sur kick aussi": "de la même façon que les white keys sont allumés par intermittence, il faudrait qu'il y ait une légère différence de couleur sur l'écran aussi"):
  REPLACE and R KILL, where 1 3 .. 15 are lit (`kk_lights`): their ground C_LINE, their empty 16ths C_BLOCK (screen.c `hk_tile`, seq.c `kr_dots`'s e). The other modes light no such marks: the tiles as before. Public and CUSTOMs.
- **SEQ › KICK KEYS, their editor, on its door** (24 Dec 2026, step S1c: seq.c KQ_DOOR; it was SEQ's page 2): ALGORITHM the key (SELECT is the tabs), the white
  keys its steps, K1 BANK, K2 GRID, K3 ROTATE (SHIFT until then), K4 RESET; key 16's knobs are HOME › KICKS's: K1 TIMING, K2 REPEAT, K4 PITCH (one knob
  to the right until then). On BASE a step, ROTATE, GRID, RESET, SEL + REC say BASE STAYS: K1, A BANK (`kk_wait`), nothing written. SEL + REC empties the key in
  hand; SEL + ARP copies the bank, on another pastes it, or puts a KICK's bar copied on PATTERN onto the key in hand, 1-15 (`kq_copy`, `clip_bar`,
  `clip_bank`: what was copied last). SEL + SAVE takes a paste, an emptied key and RESET back, again: redo (`kk_mark`, `kk_undo`: a bank, or a key's steps and
  its GRID); it never touches a pattern from there. Scenarios kickbank, barcopy.
- KICK KEYS **CHAIN** (18 Dec 2026, FLEXOR: "une fonction qui permette ... de chain les patterns ... si j'appuie sur
  1, 3, 5, 7 ... ces patterns à la suite ... que 4 en même temps"): HOME › KICKS K2's fifth (KK_ORD OFF REPLACE ADD
  KEYS ONLY CHAIN; kx2.kkb_rsv[0] bit 2, tag mask 0xF8: an older firmware reads REPLACE), public and editions: keys
  1-15 pressed join app.c `kk_chn` (KK_CN 4, RAM; again: out), playing a bar each in turn from the first's next 16th,
  round, replacing the pattern's kicks on every page: the render's `kick_rch` / `kick_rcn` / `kick_rcg` (restart) /
  `kick_rci` (the one playing), each step's rhythm from it (its 1/8T through kick_rtri from the main loop); draw_kkeys
  frames the chain's tiles with their place 1-4, the one playing lit blinking, its key blinking. Probe kkchain (keys x
  10 + the one playing); scenario kickkeys (kickkeys_chain.png).
- HOME › KICKS's scrolling waveform (19 Dec 2026, a TEST, FLEXOR: "sur l'onglet Kicks, je puisse avoir la waveform
  défilante ... un mode où ... en haut, la waveform statique devient la waveform défilante. Et ... un mode où j'ai juste
  la waveform défilante"; "le petit carré avec la séquence"): SYSTEM › DISPLAY's ALGORITHM KICKS VIEW TILES / TOP /
  SCROLL (app.c `kkv_view` / `kkv_put`, `KKV_NAME`: set2.ptest[6] bits 1-2 beside BRK SEQ's 16 in bit 0, PLV_TAG;
  untagged TILES; pl_v16 reads bit 0 alone; RESET SCREEN TILES), BRK SEQ's 16 / 32 moved to DISPLAY's SEL + ALGORITHM
  (main.c, before SEL + ALGORITHM's break). TOP: the scrolling wave (cdj.c `cdj_picture(st, w, top, ht)`, ht the
  picture's rows: 104 HOME's CDJ view as ever) in the strip's 44 rows, the tiles as ever; SCROLL: the wave 44..191 in
  three strips, the key playing (held, latched, the chain's) its tile (screen.c `hk_tile`, draw_kkeys' tile) at the
  bottom left and its rhythm's name (kr_name_s) boxed beside it. cdj.c `draw_kkscroll` (main.c's RG_BLOCKS on KICKS when
  kkv_view(); ui.cdj on then: redrawn every 33 ms), draw_wave returns at once there; the chain's bands screen.c
  `chain_bands` (both). Probe kkview; scenario kickscroll (kickscroll_top / _scroll / _tri / _tiles / _disp.png); plview
  turns SEL + ALGORITHM. Image 573,196 B (+612). The CUSTOM BLACK needed room (581,324 -> 581,500 B with it, 64 B under
  the slot; ORANGE 577,948 B): in the CUSTOM only, texts it can't show taken out (seq.c SEQ_LANE_NAME's drum lanes,
  NULL: main.c's page name reads "" then; DROP BANK's TRACKS line; draw_help's TRACKS column; RST_WHAT of DRUMS and
  TRACK) and RESET's DRUMS and TRACK parts passed over (track.c reset_pick). The public build's those unchanged.
- KICK KEYS, HOME › KICKS (18 Dec 2026, a TEST, issue #10, a player (slcr303): "make the kick page like the home page
  but ... the kicks play when a key is held down"; FLEXOR: "avec K2 ... quand on est sur Kick dans Home, activer ou non
  la fonction pour remplacer le séquenceur"; first on the KICK menu (test34), then here): HOME's ninth and last tab
  KICKS (main.c HOME_N 9, home_pos 8 = PG_HOME with `ui.hkick`; BEGINNER too since 18 Dec 2026 (FLEXOR: "accessible et assez facile": HOME PERFORM GENERATOR BRK SEQ KICKS, main.c home_next, HB[4]; scenario beginnertour bt_kicks.png); HOME + SELECT one left from PERFORM; EXPERT on the FM-1 page 1 PERFORM KICKS SPLIT GEN BRK SEQ),
  screen.c `draw_kkeys` (the slices' tiles, each key's rhythm in dots, a row a beat: four 16ths, key 4's triplets three, layout_ok as draw_blocks). K2 KICK KEYS (app.c
  `kk_mode`: OFF the keys the slices, REPLACE, KEYS ONLY, ADD; saved since 18 Dec 2026 (FLEXOR: "par défaut kick keys
  soit sur replace, ou sur le paramètre sauvegardé"): kx2.kkb_rsv[0] KKM_TAG 0xC0 | it, untagged REPLACE, `kk_mode_of`,
  probe kkmode, scenario kickbank; turned in `KK_ORD`'s order OFF REPLACE ADD
  KEYS ONLY, FLEXOR); K1 K3 K4 HOME's.
  Key 16 (18 Dec 2026, FLEXOR: "la touche 16 ... toujours une touche pour jouer le kick ... pas une séquence ... quand
  je reste appuyé dessus ... un menu contextuel ... le fameux on grid"): never a rhythm; through the render (app.c
  `k16_n`, the presses; `k16_seen`, FREE or stopped first in the block, else on the step its TIMING's grid gives, a kick
  there already that one), held (main.c `k16_down`) K1 TIMING FREE 1/16 1/8 BEAT (`k16_q`), K2 REPEAT OFF 1/4 1/8 1/16
  (`k16_rep`, held and playing, added after its first), K4 PITCH -12..12 (`k16_pf`), K3 the page's; main.c `k16_cfg` /
  `k16_pitch` / `k16_turn` / `k16_value` / `k16_push`; saved in kx2.rsv[29..31] (`K16_RSV`, K16_TAG 0xB6, [30] TIMING |
  REPEAT << 2, [31] PITCH + 12; SEL WHITE's old bytes: selk_clear clears rsv[0..28] now). REC playing: midi_drum as
  ever. Probes k16 k16dn; scenario kickkeys (kickkeys_k16.png). Playing, keys 1-15 held: the
  kicks in a rhythm (app.c `KR_MASK` / `KR_NAME`: 1 4/4, 2 1/8, 3 1/16, 4 1/8T, 5 HALF, 6 1 7, 7 1 7 11, 8 1 3 7 11,
  9 1 7 11 15, 10 1 11, 11 1 4 7 10 13, 12 1 4 7 9 12 15, 13 OFFBEAT, 14 1 2 5 9 13, 15 4/4 + FILL), from the next 16th,
  the last pressed; key 16 kick_hit at once (stopped, every key). The render: `kick_rhy` a bit a 16th, `kick_rtri`
  TRI's roll, `kick_rmode` (0 replace, 1 the pattern's kicks out (KEYS ONLY, on the tab), 2 added); X2 / X4 not on a
  rhythm, a KICK ROLL wins. KIL quiets the pattern's kicks, never the keys' (18 Dec 2026, FLEXOR: "même si le kick est
  tué ... cette page bypass ce truc-là"): the render's `kkm` a bit a kick of ka[] the keys put (a rhythm, ADD's and the
  pattern's kick on the key's step, key 16 and its REPEAT), kept by KIL's filter; KICK KEYS' 1/8T (kick_rtri) too. main.c `kr_key`, `kick_keys_poll`. Scenario kickkeys (hometabs, chaos
  recounted). K1 LATCH (18 Dec 2026, FLEXOR: "une fonction pour latcher sur les touches blanches"; GATE stays PERFORM's):
  app.c `kk_lat` (RAM only) OFF / ON, `kr_lat` the latched key: a press latches it (main.c's key loop), the same key
  again unlatches, held keys play nothing more; the rhythm on every page (kick_keys_poll: kick_rmode while kr_lat);
  STOP, K2 OFF, LATCH OFF end it; draw_kkeys frames the latched tile. Scenario kickkeys (kickkeys_latch.png).
  The white keys' LEDs (18 Dec 2026, FLEXOR: "en replace ... la première est allumée, la deuxième est éteinte ... pour
  avoir un repère ... sur le keys only ... la touche latchée qui reste allumée"): main.c leds() on kick_keys_page():
  REPLACE keys 1 3 .. 15 lit (`kk_ref`) and 2 4 .. 16 off, no glow (`kk_off`; FLEXOR, the same day: "moins allumer
  ... plus allumer les autres ... un effet 1-2, 1-2"), the key playing (kr_key, else kr_lat) blinking there (125 ms),
  lit in KEYS ONLY and ADD (`kk_act`); probes kkref kkact kkoff.
  HOME's two pages by HOME twice: a TEST of 18 Dec 2026, replaced the same day by the page buttons' pages (below).
  The CUSTOMs (19 Dec 2026, FLEXOR: "pour changer le BPM, ce soit SEL + Select ... la molette select ... dans Home ...
  naviguer dans les différents onglets ... aller dans Perform et dans Kicks à droite et à gauche"; "mets Replace et R
  KILL ... R kill sera affecté par le kill ... à part sur le play qui est sur la 16e touche blanche"): LB_CUSTOM only
  (every edition), SELECT on every HOME tab HOME's tabs as HOME held + SELECT (main.c, before LFO + K; BRK SEQ's bar
  then by ALGORITHM), the tempo SEL + SELECT, REC + SELECT BREAK TIME there as on every page (21 Dec 2026, FLEXOR: "il
  faut que ça fasse break time": it moved the tabs, the CUSTOM's SELECT read before REC's; now `!rec_mod()` there;
  custom.txt checks it); K2's R KILL after REPLACE (app.c `kk_rkil`, `KK_ORD6`, code 5: kk_mode
  and the public firmware read it as REPLACE), kick_rmode 3: the held or latched key's rhythm as REPLACE's but no kkm
  bit, so KIL quiets it (its 1/8T too), and it plays as KIL is let go; key 16 and its REPEAT through KIL as ever.
  Scenario custom.txt (custom_rkill.png). The public build byte for byte the same. **R KILL is everybody's since 24 Dec 2026** (the next
  LOAF BREAKER): no LB_CUSTOM around it any more, `KK_ORD` has the six in FLEXOR's order (OFF, REPLACE, R KILL, ADD, KEYS ONLY, CHAIN), so ADD is
  two detents after REPLACE; scenario kickkeys has its check.
  Keys 1-15's own sequences, if built (18 Dec 2026, FLEXOR: "les séquences interchangeables des 15 white keys plus de
  la white key qui sert au play, ça on le mettra dans le mode expert"): EXPERT only; KICKS itself BEGINNER too.
  Image 561,404 B (+2,164 B). FLEXOR's mock-up page: https://claude.ai/artifact/8btW4XXJXNLGerpYw2eQAK
  (store `choix/kickkeys`: where, look, source, rec, knobs, rhythms, note; not chosen yet). FLEXOR to say: keep, the
  look, the rhythms, saved or not, the VST.
- **SEQ › KICK KEYS**, SEQ's page 2 (18 Dec 2026, a TEST, FLEXOR: "un onglet pour créer les patterns des kick white
  keys, ça sera la deuxième page d'onglets de SEQ ... les patterns des 15 white keys + le play kick et choisir parmis 4
  banques modifiables + celle de base"; EXPERT only, SEQ again in BEGINNER HOME): common.c `SV_KK` 4 (ui.seqv; seq.c
  pat_tab_pos 10, pb_list(PB_SEQ) 0..4 / 10, pb_last {0, 10}), `ui.kk_edit` the key 0..15. app.c `kk_bank_t` {m[15] a bit
  a 16th, tri a bit a key (1/8T, TRI's roll), k16[2] key 16's [30] / [31] bytes}, appended to kx2_t: kkb_tag (KKB_TAG
  0xA5), kkb_sel (0 BASE, 1..4 BANK n: the one HOME › KICKS plays and the one edited), kkb[4]; `kkb_fix` (untagged: the
  four made from BASE, sel BASE), `kkb_base`, `kkb_sel`, `kr_tri` / `kr_mask` (every reader of a key's rhythm: the
  render's kick_rhy / kick_rtri from kick_keys_poll, draw_kkeys, the names `kr_name`); key 16's TIMING / REPEAT / PITCH
  the bank's k16 (main.c k16_cfg / k16_pitch / k16_turn; BASE kx2.rsv[K16_RSV..] as before). seq.c `kk_*`: ALGORITHM and
  SELECT the key (`kk_key_turn`, main.c's SELECT on SV_KK before the paged branch), the white keys its steps
  (`kk_step`), K1 BANK, K2 GRID, K3 SHIFT (round), K4 RESET (five detents within 2 s: right as BASE, left none;
  `kk_rn` / `kk_rt`), key 16 K2-K4 its three; BASE read only (BASE: BUILT IN / K1: A BANK TO EDIT); `sv_kk_picture`
  (the key's steps large, kk_tile's sixteen keys). SEL + ARP main.c `kk_clip` (`clip_kkb`: copy, paste on another bank;
  BASE pastes kkb_base). WHAT'S NEW NEWS_V 3 (its SEQ row). Probes kksel kkedit kkm kktri; scenario kickbank (SAVE,
  reboot), homepages. Image 571,768 B, SRAM free 4,108 B.
- The tile held, latched or playing (24 Dec 2026): seq.c `kr_dots` draws its rhythm, on HOME › KICKS (hk_tile: TILES,
  TOP, SCROLL, the chain's) and SEQ › KICK KEYS (kk_tile): on a bright tile the 16ths without a kick are 3/4 of the
  skin's bright, the kicks black, the 16th playing white in a black ring. Before, C_LINE on the bright tile: 14 to 32
  of 255 apart, the rhythm gone while held. Scenario kicktile (four skins; the host's `expect_lum X Y X2 Y2 MIN`: two
  pixels at least MIN apart in brightness).
- **PERFORM and KICKS, each its door** (24 Dec 2026, branch `next`; ui/home.c `PF_DOOR`, ui/kkeys.c `KK_DOOR`, page.h's head for what a door is):
  main.c's branches for them are out. HOME from anywhere: PERFORM; there KICKS; there PERFORM (FLEXOR, 19 Dec: "aller dans Perform et dans Kicks à
  droite et à gauche"); a press less than 300 ms after the one that came changes nothing (main.c `home_in`): two in a hurry land on PERFORM. K1 K2 are
  each page's, K3 DRUM FLT and K4 (`home_k4`) both's: home.c `pf_*`, asked by KICKS too. SEL + HOME the page's other view, saved: PERFORM the wave or the
  slices (`bk[BK_VIEW]`), KICKS TILES TOP SCROLL (`kkv_put`, set2.ptest[6]). home.c `home_probe`: `hdraw` how often HOME's picture is drawn (tens).
  The views that scroll are drawn every 33 ms (`home_frame`), the still ones every 200 ms and at each step or key: ROW[]'s `ms`.
- **KICK KEYS OFF is a pause** (24 Dec 2026, from the players' repairs `PF_KK`): the keys are the slices again and a latched rhythm waits, its tile still
  framed white, the others dim; K2 on again, it plays again from the next 16th. Until then OFF forgot it. STOP, LATCH OFF, the key again end it, as ever;
  leaving CHAIN empties the chain, as ever. **LATCH** turns while KICK KEYS is OFF too (25 Dec 2026, FLEXOR: no more greyed settings; NOT HEARD: KICK KEYS IS OFF; turned OFF, what it held is let go) and is refused, grey, on
  CHAIN alone, which keeps its keys by itself (CHAIN KEEPS ITS KEYS). LATCH isn't saved: turning it no longer lights SAVE, nor sends every
  setting to the engine again at each detent (`changed()`, in 0.9.138: the samples showed it for 0.17 s, 0.00 dB heard; FLEXOR's backup, tools' set.py). Scenario
  kickspause (public and CUSTOM).
- **SEL + a white key plays that key** (24 Dec 2026): a rhythm under one hand, the SEL layer under the other. An older prototype wrote the pattern's kicks
  over the key there (`kk_take`): gone; that is SEQ › KICK KEYS' now.
- The rolls' THRU (`set.pads.rsv[0]`: BREAK, KICK, BOTH) has no page any more; a save that has it plays it. The simulator sets it by `rollthru 0|1|2`:
  scenario kroll.
- **KICK KEYS under LFO held** (25 Dec 2026, TEST 3 played by hand): LFO held shows LEVELS over KICKS, and the keys are in force on KICKS' page alone, so the
  rhythm held under the other hand stopped and the pattern's kicks came back. `bw_kk` (kkeys.c, asked by `kick_keys_page`) says the page under LEVELS is KICKS
  while LFO is down: anything new that asks whether the kick keys are in force asks `kick_keys_page`, never `ui.page`. The rest is in mix-fx.md, "LFO held, on stage"; scenario lfohold.
