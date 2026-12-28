# Breaks: the bank, the library, their order, the split, changes without a gap, the rolls, BREAK TIME

(Notes for Claude sessions, by subject: CLAUDE.md has the rules and the index. Newest facts win over older ones in the same file.)

- **HOME › ROLLS, TRIED AND TAKEN OUT** (VERSION 11, 26 Dec 2026, FLEXOR's ask of the 25th: a roll on each white key, lit the other way round from KICKS; out in VERSION 12: "Tu peux aussi supprimer complètement le nouvel onglet Roles. Je l'ai essayé,
  il n'est pas pertinent, il ne rajoute pas grand-chose"). Not to propose again. Its code: git show d141767c. The repairs of the rolls made on its way stay (PLAY pressed with a roll key held).
- **Coded shorter once more, the same samples bit for bit** (27 and 28 Dec 2026, room for the black keys' pictures; in the simulator, not on an FM-1 yet): 2.7 bits a sample in the public bank, 3 in the BLACK's; the figures:
  room-cores.md. It replaces the code of 26 Dec (next entry: its slots, who reads them, when and how the keys are read meanwhile are as told there).
  - *How* (tools/prep_breaks.py, CODED, tells it whole; app/dsp/adpcm.c `rd_coded` and tools/alike.c do the same whole numbers: **a change in one is a change in the three**, and in bank_data.h's `CH_BANK_CODE`):
    the guess of the next move takes four moves of the earlier place instead of three; the odds are no longer 48 rows counted, but one curve (`ADPCM_CURVE`, 129 numbers) laid on the guess and stretched by the
    error to expect (two running means, a long one and a short); a cell of it for each of the sixteen moves; the coder in 4096ths. The places (breaks/alike.txt, looked for again by 32 samples, 32 ways side by side)
    go **across both bars**, 53,000 samples back at most (`ADPCM_FAR`). `CH_BANK_ODDS` and `CH_BANK_MID` are gone.
  - *A break is read from its start alone, then*: a bar 2 by itself (a split's A or B on BAR 2, a drum's hit taken from a break) has bar 1 written before it, round and round in the half of pcm_a where it goes (`bar_set`:
    the reader's room, `lo` `hi`), overwritten as it goes. Twice the samples for that bar, as before 10 Dec 2026; `glide_need` counts them, so the change begins that much earlier; a hit is taken in the
    loop's steps 2 to 5 (2 to 10 before). A break as it is: the same samples read as before.
  - *What it costs*: 252 instructions a sample for 178 (the FM-1's own code counted), one of them a division, whose length isn't known: 1.4 times, 1.6 if it takes 32 cycles. 45 to 60 ms for a whole break [estimates],
    in the main loop, by pieces, as before.
  - *The lead of a long read* (main.c break_poll, `once`): never begun when it is already too late to write it frame by frame (a split's, on a loaded FM-1: written at once each time until then).
  - *Not taken*: starting weights that aren't 0: 30 B; a fifth and a sixth term in the guess: 100 to 300 B; the bars kept apart: some 5 KB less gained in the BLACK, 9 to 11 in the public version (measured with the code of 26 Dec).
- **The built-in breaks' samples coded shorter, the same samples bit for bit** (26 Dec 2026; its code replaced on 27 Dec, the entry above; room for the live effects; in the simulator, not on an FM-1 yet): 3.1 bits a sample in the public
  bank, 3.2 in the BLACK's (3.66 with the Huffman code of 17 Dec, 4 plain); the figures: room-cores.md. The player's own breaks, the site's library, the VST's bank: plain, untouched.
  - *How* (told whole in tools/prep_breaks.py, CODED): the IMA ADPCM nibbles are the same; a small predictor that learns as it goes (the last two moves, the level, three moves of a place
    earlier in the same bar where the same hit was played) guesses the next move, the guess picks one of 48 rows of odds, a range coder writes the nibble with them. bank_data.h: `CH_BANK_ODDS`
    (769 B, the whole bank's counts), `CH_BANK_MID` (each break's reader as it stands where its second bar begins, 36 B: either bar is read alone, a split's too). brk_bank.h `BANK_CODED`.
  - *breaks/alike.txt*: where each break sounds like an earlier place of its own bar, a line a break (the 133 of breaks.txt). **`python3 tools/alike.py` by hand when a break comes in or its
    samples change** (its level, its cut): a C compiler, a few seconds a break, no build needs it. A break without its line plays the same and takes about 1.8 KB more; nothing says so but the image.
  - *The reader*: dsp adpcm.c `adpcm_read(r, tab, dst, n)` (`rd_plain`, `rd_coded`), an `adpcm_reader_t` that carries all it needs. app.c: one way in for a glide, a split's A and its B, which had
    their own each: `bar_set`, `bar_read` (`bar_a`, `bar_b`); `rd_set` puts a reader on a slot's start or its second bar; `bank_coded` says who is coded. A break written whole: `break_begin`,
    then `break_more` n samples at a time (`break_load` both at once, a power-on's; split_load, split_tail, break_post, brk_post_later gone).
  - *It costs four times the old one* (178 instructions a sample, 34 for a plain slot), in the main loop, only as a break is read; never in the audio interrupt. Some 30 to 40 ms for a whole
    break, up to 130 at a 70 % load [estimates]. So: (1) what a frame writes (GL_CHUNK) goes `GL_BIT` 2,048 samples at a time as the frame begins, **the keys read between two pieces**
    (`glide_ahead`, main.c app_frame; `bar_keys` for what break_poll writes at once as the break plays: in a drop's GAP, asked too late); (2) a break asked while one is read isn't lost
    (`brk_again`); (3) break_poll counts the read when it chooses to write at once (`brk_ld_ms` in `late`), and what it writes at once isn't taken for a slow frame (`brk_fr_at`);
    the lead counts the frames that write as long as they last on the machine (`brk_gl_ms`, 27 Dec 2026: 500 ns a sample is a guess, a cycle an instruction; read twice as slow, 42 of 64 changes
    came a 16th late at 70 % load, 3 with it, in the slow simulator); (4) a drop with
    BARS NONE asks for its break in the loop's last beat, as it does for its kick, no longer in the last 16th alone (`drop_near`, scene.c): 72 ms at 160 BPM weren't enough to write its first bar
    on a loaded FM-1; never while a break is asked or browsed already (27 Dec 2026, found by random hands against the firmware before: ALGORITHM turned, then a drop with BREAK NEXT before the loop is
    round, landed on NEXT's and the one turned was never heard; now it comes in on the drop and NEXT's the loop after, as ever: scenario dropturn). What stays: ALGORITHM turned within that last beat starts
    from the break the header names by then, NEXT's. **Never `bar_keys` in what the input may call** (break_load: a RESET tells every page): the input would run inside itself; the build's stack check refuses it.
  - *Proof*: tests/bank_same.sh (the built bank read back to the plain one: whole, in random pieces, from the second bar; in CI's rest), engine tests of the reader. A simulator whose reads and
    frames take the time they would on an FM-1 (500 ns a sample, a frame 6 ms, both longer by the audio's load: 30, 50, 70 %): 40 changes by ALGORITHM or a drop at 145, 170 and 200 BPM, 0 or 1
    a 16th late, as before; a late one is the old break's first 16th, then the new one, never a silence.
  - *Not taken*: places across both bars (5 KB more in the BLACK, 11 in the public one: a split's bar 2 would need bar 1 first); no places at all and a shorter guess (half the gain, 135
    instructions a sample) if the read ever proves too long on an FM-1.
- Breaks (10 Nov 2026, 0.193; 0.9.43, FLEXOR: the bank always sorted by BPM, slowest first, by prep_breaks.py whatever breaks.txt's order, the same BPM in its order: a new FM-1 starts on the slowest; a saved one on the break it was left on, scenario brkorder): FLEXOR chose the bank on a listening page of all 70 breaks as the FM-1 holds them
  (https://claude.ai/artifact/MCakoDjuGTXjMLFiobM1k3; the choice in its store, `tri/choix`): 9 breaks, NUSKOOL first (FLEXOR's order; LO-FI out in 0.200 for room; AMEN15 174 out in 0.9.30, FLEXOR, for the drums' 64 steps: 8 breaks, 298 KB). 0.9.34 (14 Nov 2026, FLEXOR's Break Lab https://claude.ai/artifact/RqYzxYRDr9nMWw98PXnesW, store `lab/choix`: names, order, the ones out): AMEN20 164, AMEN19 172, UPDOWN 165, DETEST 175, LOUDER 175, SATAN 200, PANTHER 170, SHUFFLE 190 (0.9.38; OBEDIENC165 in 0.9.37, now the library's, `-=`), FOCUZ 175 and TIMES 175 (0.9.43, FLEXOR's Break Lab 2 https://claude.ai/artifact/PgZpqM7PwiTPx4qCi6AsPD, store `lab2/choix`: the library's 98 as the FM-1 holds them, the flash left worked out live; AKIRA 190 out in 0.9.40, THINK 114 out in 0.9.43, both the library's: ten; 0.9.50, FLEXOR: DETEST 175 out, TIMES 175 out for Dolphin's BANGPHS 155, the slowest so a new FM-1's first: nine, 548-552 KB image; 0.9.67, FLEXOR: SHUFFLE 190 out (the library's) for DJ Hidden's NIGHT 175: 272.6 KB, image 567,356 B), his seven of `breaks/flexor/` on an even grid (`*=`) louder than the others: every break of `breaks/flexor/` at -12 LUFS (0.9.42, FLEXOR "tout mieux égaliser": the level as heard, BS.1770 K-weighted and gated, prep_breaks.py `loudness_db` and the page's `loudnessDb` alike; -12 dBFS RMS before, up to 5 dB apart heard; prep_breaks.py `FOLDER_LOUD`, FLEXOR: his DJ library, mastered alike; a line's `@X` overrides; `@0` in 0.9.35, their files' level, too loud; tests/lib_same.sh holds the site's library to the firmware's); THEWORM, NUSKOOL, JUNGLE, APACHE out; 282.3 KB. `breaks/flexor/` (14 Nov 2026): FLEXOR's own breaks, sampled from artists' records (not royalty free), sliced on an even grid (breaks.txt `*=` / `-=`, FLEXOR: EVEN GRID); his first three were in a TEST, then taken out for him to make them again; his choosing page https://claude.ai/artifact/JqvNy6DuTPBk6WBZVDZHww (store `choix/breaks`; he wants more options on it). The bank is not final (FLEXOR, 14 Nov 2026): PANTHER, AKIRA and others will go as he samples more; the aim is the best set later (keep the out ones in the library, `-=`). Every break added to `breaks/flexor/` (in the firmware or the library): a row in breaks/flexor/README.md's table (`Artist, "Track" (kind)`: the site library's full name, 0.9.40, FLEXOR; break_lib.py `titles`, index.json `title`; the FM-1 keeps the short name), its artist named in `fmhub.json`'s `sounds` line too, at most 300 characters (FLEXOR, 14 Nov 2026; docs/hub/SUBMIT.md).
- BUCK 120 (17 Dec 2026, FLEXOR: "les kicks de la track Pass The Buck de The Outside Agency sont bien à 240, mais les
  rythmes ... plutôt du 120 BPM ... qu'il garde son identité"): the library's flexor/the_outside_agency_pass_the_buck.wav,
  BUCK 240 until then (2 bars at 240), is BUCK 120, the same file as one bar at 120 (breaks.txt `120 1 1`): played
  at its own tempo under BREAK TIME HALF at 230-240. Its id and file unchanged; a player's FM-1 sent it before keeps
  the old name until it is sent again.
- CHOPPAH's breaks followed (24 Nov 2026, FLEXOR: "les breaks mis à jour par profikid dans CHOPPAH doivent être à jour
  sur LOAF BREAKER"; "tous les breaks ... ON GRID et pas ON HIT"): CHOPPAH 1.5.3's AMEN (bars 3+4 of the record, cut at
  the drummer's own tempo, 144.72 BPM: prep_breaks.py `pick_bars` / `downbeat`, BARS "3+4" in breaks.txt; break_lib.py
  reads it) in the library as AMEN 145, on an even grid (CHOPPAH's are on the hits: `played_slices` not taken); THINK
  114 at 22 kHz again (16 kHz: never). Every line of breaks.txt `*=` / `-=`: the firmware's, the site's library and the
  VST's bank all on the grid.
- Bank and strip (20 Nov 2026, 0.9.70, FLEXOR's Break Lab 3, https://claude.ai/artifact/XTFcM7rNcos7EK8c2hDHQw, store `lab3/choix`; supersedes the bank above): 8 breaks, by BPM: AMEN10 135 (a new FM-1's first), AMEN05 158, AMEN20 164, UPDOWN 165, AMEN06 169, AMEN19 172, AMEN13 173, FOCUZ 175 (LOUDER, SATAN, PANTHER, BANGPHS, NIGHT to the library; 0.9.93, FLEXOR: AMEN06 169 to the library too, for the REC layer's room; then his Break Lab 4, https://claude.ai/artifact/4Bd5DR4RP3YbkUxENmBpCg, store `lab4/choix`: AMEN10 135, AMEN20 164, UPDOWN 165, AMEN19 172, FOCUZ 175, DETEST 175, AMEN14 175, SATAN 200, AMEN05 and AMEN13 to the library, image 573,380 B, ~8 KB left; 0.9.95, FLEXOR: "enlève le break satan 200 pour gagner de la place": SATAN 200 to the library, seven, bank 220.9 KB; 30 Nov 2026, FLEXOR, for POLY: AMEN20 164 to the library, six; 8 Dec 2026, FLEXOR: "enlève detest", DETEST 175 to the library for room, five: AMEN10 135, UPDOWN 165, AMEN19 172, FOCUZ 175, AMEN14 175, bank 159.7 KB, image 551,116 B, ~30 KB left); every break of breaks.txt on an even grid (`*=` / `-=`, FLEXOR: "absolument tous") and at -12 LUFS (prep_breaks.py / break_lib.py default, -16 before; the BREAKS page's level and EVEN GRID defaults too); never 16 kHz (FLEXOR: "terriblement naze"). Image 550,628 B. The strip over the master's wave (screen.c draw_wave): SYSTEM › DISPLAY's PRESETS, RGB (the start), 3 BAND, BLUE, SERATO, GREY (as before), common.c `strip_style` in set.bta_codec (0xC0 | it, untagged RGB; RESET SCREEN), coloured from app.c `wave_b` (pool: each column's level as heard^0.8 and its three bands, wave_build) over the beats' grid; WAVE TYPE (set.wstyle) RGB, SERATO, 3 BAND, BLUE (`WS_*`, common.c `wave_col`: the CDJ view, the kick's and the drums' pictures, the strip; the Studio's editor.js `colOf` / drawRGB alike). Scenario strip.
- The breaks' order (1 Dec 2026, FLEXOR: "un système d'ordre afin de pouvoir les mettre et les ranger comme on le
  souhaite ... glisser, déposer ... afin de mieux régler l'enchaînement des breaks souhaités dans le live"): set2.bord_tag
  (BORD_TAG 0xB0) / bord_n / bord[24][12] the names in the player's order (names: a break sent again keeps its place);
  app.c `bord_list` (the names first, the first break of each name not yet placed; the rest in the FM-1's own order),
  `bord_step` (ALGORITHM's break_turn, DROP's DBRK_NEXT, SPLIT's B and split_b_of's default); none set or more than
  BORD_N 24 breaks (the VST's bank): the FM-1's own order. SysEx (zone 0) 0E ORDER read {1, n, set.brk, custom, the order,
  the names}, 0F ORDER written {n, the numbers} (n 0: as built; stopped only; klab_save at once): 7-13 are the Studio's.
  The site's BREAKS page: card 1's "The order on ALGORITHM", tiles dragged with pointer events (flip: the others slide
  aside), ‹ › for the keyboard, SAVE THE ORDER / BY TEMPO / AS BUILT. A real drag and drop since 2 Dec 2026 (FLEXOR: "vraiment avoir un
  effet drag & drop"): the tile taken follows the pointer (position fixed, the window's pointer events), a dashed place
  shows where it lands, the nearest tile's middle decides, the page scrolls at its edges; the tiles follow the list at
  once (`syncOrder` from renderMine, FLEXOR: "sans que j'ai à refresh"): a break added shows dashed, NOT SENT YET, and
  lands where it was dragged at the send (`keepOrder`, by name), one taken off the list struck through until then. Tests break_order.sh (firmware), order_page.sh
  (the page, an FM-1 stand-in in Chromium). RESET ALL clears it. The breaks built in as the FM-1 holds them (14 Dec 2026,
  FLEXOR, a CUSTOM on it: "les breaks ne correspondent pas"): once read, breaks.html `fwBuilt` takes ORDER's names before
  the player's as the built-in ones (the library's IN THE FIRMWARE marks, its "+ Add", "Built in", NB), not index.json's
  `built`; `builtWhere` says so when they differ from the site's. order_page.sh checks it (a small library of its own).
- The split (21 Nov 2026, 0.9.71, FLEXOR, from CHOPPAH 1.5 / 1.5.1, with profikid's go-ahead (taken out a few hours, the branch `split`, until he agreed); his choices: HOME's third tab, EXPERT only, the white keys the split's own): PG_SPLIT (common.c, after PG_HSET; `HOME_PG`), global.c `split_value` / `split_turn` / `draw_split`, main.c `split_key` (a white key latched its half: brk_half) and `break_turn` (ALGORITHM: B with bar 2 latched) until 0.9.73 (FLEXOR: "je reste bloqué sur un seul loop", "aucun verrouillage": both gone, the loop always A + B, ALGORITHM A's break, B K2's; brk.c's half kept, never set); brk.c CHOPPAH's two key lanes (`kl[]`, `lv`, `lane_for`, `fold`, `half_on`; LOAF's DECAY and BREAK TIME's `bsl` kept), brk_break_t.split; app.c `split_on`, `split_b_of`, `bar_decode` (gone 17 Dec 2026: split_head / split_tail since the gapless split), `split_slices`, `split_load` (A's bar, B's repitched, both in pcm_a), each break A its own split since 0.9.72 (FLEXOR: "chaque break a un split indépendant en mémoire", OFF by hand only): `kx2.sp[24]` (SP_TAG2 0x5C, in the KITS' old bytes; bit 7 on, bits 0-4 B + 1, bits 5-6 the bars; `sp_get` / `sp_put` / `split_on_of` / `split_bars_of`; 0.9.71's one split, SP_TAG 0x5B and split / split_b / split_bars, read once into the break it was saved on) and its own keys `kx2.wks[24][16]` (appended; `wk_row`, rows 25..48; wk's row 24 unused since); a break change clears the latched half (break_ask); screen.c `hdr_brk_name` "A+B"; probes split split_at half half_ask layer split_b; engine test test_split; scenario split. RAM 97,900 of 98,304 after it; then (0.9.71, FLEXOR: "comment libérer de la ram", his choice) the dub line 0.55 s (CH_DUB_LEN 24256: 3/8 down to 123 BPM, 0.70 s before), the drums' room (perc.c rm_c / rm_a, brk_math.h `BRK_POOL`) and the kicks' FX sections (`kfxm`) in the pool: RAM 88,012 of 98,304, pool 336,724 of 344,064.
- Break changes without the 16th's silence (29 Nov 2026, FLEXOR: "quand je change de break y'a toujours une micro
  coupure ... que le break change a la fin de la mesure qui joue"): main.c break_poll: the next break (a bank break in
  ADPCM, no split: app.c `break_bg_ok`) decoded into pcm_a during the bar's last 16th round the samples the old one still
  reads there (`break_bg_start` / `break_bg_step` 24,576 a frame / `break_bg_end`: [lo, hi) from st.pos and the speed,
  x2 + 0.1 s + 1024, its ADPCM state kept at lo and decoded last), dsp brk.c `brk_guard(lo, hi)` (pcm_at: silence outside
  them, a key pressed meanwhile reads nothing new); muted only `brk_fr_ms` + 18 ms + what is left to decode before the
  bar; else (a split, the VST's 16-bit bank, a key / pad / roll / layer at that 16th, BREAK TIME HALF) the old way but
  muted as late as the measured decode (`brk_ld_ms`) and two frames allow; the roles and the strip's wave after the swap
  (`brk_post_later`, break_post). Engine test test_guard. Host: the silence 76 ms -> 42 ms (its frames are 20 ms apart).
  Image 579,740 B (~1.8 KB left).
- Break changes at the loop's end, gapless (8 Dec 2026, FLEXOR: "que le break soit effectif à la fin du break en
  cours ... que tous les changements de break soient très fluides ... qu'il n'y ait pas cette micro-coupure"; it replaced
  the 29 Nov write-around above, break_bg_* gone): every bank / player's break centred in pcm_a (app.c `pcm_mid`, its
  second bar from pcm_a's middle; break_hdr, break_load; split_load still at pcm_a's start); playing, main.c break_poll
  waits for the loop's second bar and its last steps (time for one frame's decode), then app.c `glide_begin` writes the
  next break's first bar before the middle (nothing reads there but the old first bar's slices a sequence calls: they
  hear the new break a step early) and hands it to dsp brk.c `brk_swap_at_loop`: the render takes it on the loop's first
  step (`swap_keep`: v[] rebased to the same samples, none killed, no mute; lv[] stopped); `glide_poll` then writes its
  second bar over the old one (brk_guard on it meanwhile), `break_after` its roles and strip; `glide_cancel` if the loop
  came round first (in at the next step). `glide_ok`: a slot, no split, two bars, after a centred break; else the old
  way, muted just before the loop's end. Engine test test_swap_loop; scenario brkglide (its wav: 35 ms of silence
  before, none now). Next (FLEXOR, same day): split further (A B A B by quarters), a progressive change; SONG's last two
  tabs (break changes, CHAIN: patterns chained, 8 x 8 as TRACKS, up to 256 steps).
- SPLIT and SPLIT+ (8 Dec 2026, a TEST, FLEXOR, the Split Lab https://claude.ai/artifact/AsrkLhyKh3spvFyvdFRFby
  proposal 1: "avec split et split plus ... demi, quart, 8e, 16e, et ensuite tes dispositions ... preset, change
  complètement de mode de split ... la grille AB"): HOME's tabs PERFORM GEN SPLIT SPL+ CHAOS CHS+ SHRED BRK SEQ (main.c
  HOME_N 8, home_pos 3 = PG_SPLIT with ui.sppg 1; the scenarios' HOME counts past SPLIT one more). global.c: settings by
  number 0 ON, 1 BREAK B, 2 BAR OF A, 3 BAR OF B (the SPL key's), 4 DISPO, 5 B PITCH, 6 B LEVEL, 7 CHANGE; `split_at`
  the knob's (SPLIT 0 1 4 5, SPLIT+ 2 3 6 7), `SPD_NAME`, `split_mode` (PRESETS: ui.spgrid, the GRID from the DISPO
  picked), `split_key` (a white key its 16th of the bar ui.spbar), `split_keys_lit`, draw_split (the loop's 32 16ths,
  each box the wave that plays there from wave_b, framed C_GRAY A / C_AMB B, FLEXOR: "la waveform créée par la découpe
  ... un cadre"; the breaks' names in those colours; the GRID one bar). app.c: kfxm.spg[WK_NB] (GRID, a bit a 16th, 1 B), spd (bits 0-3 SPD_*, bit 4 B ITS
  OWN), spl (1 + %, 0 100), spc (CHANGE, every break's); KFXM_SPL, an older kfxm none; DISPO 11 8TH SN A (AAAA ABBB), 12 16TH SN B (AABB BABB), 13 8TH SN B (BBBB BAAA), 14 16TH SN A (BBAA ABAA) (20 Dec 2026, FLEXOR: "des variations avec 8th avec les snares de A sur 5 et 13, puis ceux de B et pareil pour 16th ... il me faut les A et B pour 8 et A et B pour 16": each the other's mirror; the 8TH's own 5 and 13 are B's, the 16TH's A's, so SN B of the 8TH would be the 8TH), after GRID as saved, K3 turns them beside 8TH / 16TH (global.c SPD_ORD, spd_next); an older firmware reads them HALF; `SPD_MASK`, `spd_of`, `sp_mask`,
  `split_push` (dsp brk.c `brk_split_disp(on, mask, level)`: `sp_map` after the step's slice, the slice of the other
  half at the same place; HALF none, bit for bit; B's level in role_gains on slices >= split); split_load B ITS OWN its
  bar as decoded, m = its length. CHANGE BY SPLIT: break_ask sets `spv_a` (1 + the old, a bank break, playing, nothing
  pending), break_load then split_load(old, new) (DEMI, no level), break_poll keeps brk_next for the loop after
  (`spv_hold` until its second bar), `spv_on` meanwhile. BLEND 2 / 4 / 8 (20 Dec 2026, FLEXOR: "un changement
  progressif ... oui a mettre quelque part"): kfxm.spc 2..4 (`SPC_N` 5, global.c SPC_NAME; an older firmware reads
  them BY SPLIT), app.c `spv_l` L (spv_begin, as spv_on is set), `spv_j` the loop, `spv_ps` the step last seen:
  break_poll holds the split loop old + new for L - 1 loops, its DISPO `spv_mask` (each bar's last 16 j / L 16ths the
  new's; split_push, B LEVEL 100 %), j moving on as the step comes round (the first beat's bits the same in every mask,
  so a frame late is exact), then glides to the new as BY SPLIT does; another break asked meanwhile or STOP: spv_l 0
  (the loop playing the last; stopped, the new at once). Probes spvl spvj (spheard the mask); scenario splitblend.
  Gapless since 9 Dec 2026 (FLEXOR: "plus fluide ... des knobs
  ne s'enregistrent pas ... des problèmes avec certains rolls"): a split centred too (app.c `SP_MID`, A's bar ending at
  pcm_a's middle, B's from it), `split_head` (A, the descriptor; `spx`) / `split_tail` (B) / split_load both; glide_ok
  takes splits and CHANGE BY SPLIT's loop (the old one's second half at SP_MID), glide_begin split_head, glide_poll
  split_tail; dsp brk.c swap_keep turns the DISPO off (`p_spon`) until the app pushes it once B is written; roll_catch's
  slice through sp_map; DISPO round both ways. Probes spd sppg spgrid spmask spl
  spc spv brklen spown; scenario splitdispo (split recounted); engine test test_split_disp. brk_half (one half alone,
  never set since 0.9.73) removed. Room: draw_keq and the PG_KEQ input paths LB_BIG only (common.c `KEQ_PG`: the
  FM-1 never shows PG_KEQ, the Studio passes through it headless). Image 581,516 B: 48 B left; then DETEST 175 out of
  the bank (FLEXOR): 551,116 B, ~30 KB left.
- The break change spread over frames (9 Dec 2026, FLEXOR: "quand le break change et que je lance un kick ça loupe
  l'input"; callgrind: bk_fn 32 % of the host's run, ~13,000 calls a frame from input()'s PAD_BIT, and the swap's frame
  doing the second bar, the roles, wave_build (~5.6 M instructions) and a whole redraw): common.c bkf_mask keeps each key's
  function (`bkm_f`) while the frame (`bkm_seq`, bumped by input() and each enc_one detent), bk_sel_dn and bk_rec_dn
  stay; app.c wave_build a stepper (`wv`, `wave_later`, `wave_step` a column a call), glide's first bar (stage 3,
  `glide_bar1`, the split's `split_head_step`) and second (`gl.w`, `split_tail_step`) GL_CHUNK 12,288 samples a frame,
  the reads guarded up to what is written; main.c `post_poll` (break_after: the roles the frame after, then the
  pictures 3 ms a frame), break_poll's lead from `glide_need` (the first bar's samples, a split's bars before it too),
  too late for that: `glide_now` (at once, as before). Scenario spglide-like checks: no gap; dropnext.
- The split's decode halved (its CH_BANK_MID holds the whole reader since 26 Dec 2026: the entry at the top) (10 Dec 2026, FLEXOR: "le split ... va vers le FX bypass, overload ... alléger ça sans
  impacter la qualité"; "juste calculé différemment, oui"): IMA ADPCM reads forwards only, so a split's bar 2 (A's or
  B's) was reached by decoding bar 1 and throwing it away. tools/prep_breaks.py writes into bank_data.h CH_BANK_MID
  (each ADPCM slot's data_off, its second bar's first sample bar_from(s, 1), the decoder's pred | index << 16, and
  since 17 Dec 2026 the bit it begins at from data_off: four columns; flash, no RAM: a RAM cache cost 288 B, over the
  3,072 B spare), app.c `rd_set` (`aq_get` until 17 Dec 2026) reads it in split_head, split_tail_begin and glide_need
  (the lead then a bar shorter); the player's breaks (flash zones) the old way. The
  strip's wave (wave_step) one pass fewer: the peaks in the bands' first pass. Bit for bit: every scenario's shots and
  wavs identical to before (a split on bar 2 across break changes too). Not done: smaller GL_CHUNK writes (begun
  earlier, the old first bar's slices called late would hear the new break sooner).
- The bank Huffman-coded (its code replaced on 26 Dec 2026, the entry at the top; the slots and who reads them as here) (17 Dec 2026, room for functions,
  nothing heard or seen changed: the long-term goal below):
  the bank built into the image (bank_data.h CH_BANK, `--header`) keeps each slot's IMA ADPCM nibbles in one canonical
  Huffman code made from the whole bank's own nibble counts (tools/prep_breaks.py `huf_bank`: codes of 3 to 6 bits,
  ~3.66 bits a sample for 4; a break -7.7 to -10.2 % in the banks built: the public five -8.3 to -9.4, CUSTOM BLACK's
  eight -7.7 to -8.9, ORANGE's -7.9 to -10.2, a library break made a sixth -5.2 to -10.2; a slot that wouldn't gain
  stays plain), its bits from each byte's lowest, a byte more after the last code (the reader looks one ahead:
  data_len the coded bytes and that one);
  a coded slot's rsv has BANK_HUF (brk_bank.h, bit 1; bit 0 PCM16); the decoder's table CH_BANK_HUF (64 B of flash,
  CH_BANK_HUF_W 6 = adpcm.h ADPCM_HUF_W, asserted in app.c: the next 6 bits, the first lowest -> nibble | its
  length << 4); CH_BANK_MID's fourth column the bit bar 2 begins at. Every read of a slot is a reader, dsp adpcm.c
  `adpcm_read(st, &p, huf, dst, n)` (dst 0: decoded and let go; st.rsv ADPCM_HUF | the bit in the byte): app.c
  `rd_set` puts one on a slot's start or its bar 2 (CH_BANK_MID), `bank_huf` says coded (CH_BANK's slots only: the
  player's zones, the VST's bank (lb_bank_ptr, PCM16), the drum kit, -o's bank.bin and the site's library stay plain,
  build_bank's), bank_check's least data_len for a coded one len / 8 + 1; IMAGE_CAPACITY counts the coded bank.
  (25 Dec 2026: that bank's slots are 36 bytes, bank_data.h `CH_BANK_SLOT`: no slice[], every built-in break being on the even
  grid; app.c `slot_cut(s, j)` gives any slot's, never `s->slice[]` read from one that may be the bank's; one break off the grid
  and they all keep their tables.)
  bar_decode out (dead since the gapless split; the compiler had dropped it already: 0 B). The same int16 samples bit
  for bit: every slot of the public and the CUSTOM BLACK banks, whole and in random chunks, from the start and from
  bar 2 (17.8 M samples, a harness against the plain bank); the engine test (adpcm_read against adpcm_decode, plain
  and coded, from the middle too); every CI scenario's shots, wavs and logs; glide_holes; the CUSTOM's scenario and 48
  of its glide changes; the VST core's coretest. On the FM-1 a sample costs fewer instructions than before (pi32v2's
  loops: coded 37 and 4 a byte taken in, 38.8 on the bank; plain 34; adpcm_decode 41), so GL_CHUNK (12,288 a frame)
  and glide_need's lead stay; on the host a glide frame 786k -> 685k instructions, break_load 12.8 M -> 13.1 M (its
  decode +7 %: the main loop's; the VST reads its own PCM16 bank). Image 569,784 -> 556,344 B (CH_BANK 163,376 ->
  149,493 B): ~25.2 KB left; CUSTOM BLACK 575,932 -> 555,832 B (~25.7 KB left); SRAM free (3,284 B; the CUSTOM 21,424)
  and RAM code (35,968 B; 27,952) as before. A sixth break (18 Dec 2026, every library line built into the device
  image beside the five, one at a time): two bars at 205-220 BPM leave 1.3-3.2 KB, at 195-200 0.2-0.9 KB (under the
  1 KB to spare), at 190 and slower none fits (175: 2.5-3.4 KB over); the one-bar DISTORT 173, ONBREAK 172, LO-FI 165
  and BUCK 120 (the slowest: a new FM-1 would start on it) leave 5-11 KB; NEWDAY 95's line is refused as it stands (2
  bars are 111,634 samples, over CH_PCM_MAX; at the library's 21,035 Hz, 23.9 KB over). The image is the bank's growth
  + 16 B a CH_BANK_MID row + -14 .. +12 B (the alignment after CH_BANK, the LZMA-packed RAM code): build to know.
  With the LEVEL fix (18 Dec 2026, +2,896 B: image 559,240 B, ~22.3 KB left): two bars at 220 BPM leave 60-332 B
  (under the 1 KB to spare), at 205-215 they are 0.4-1.6 KB over, 195-200 2.0-2.7 KB, 190 3.1-3.3 KB, 175 4.9-6.3 KB;
  the one-bar ONBREAK 172, DISTORT 173 and LO-FI 165 leave 7.5-8.2 KB, BUCK 120 2.1 KB.
- A slice of the new break's second bar during the glide (16 Dec 2026: 28-57 ms of silence ~16 ms into the new loop in
  ~1-3 % of the gapless changes, no key pressed: FILL, CHAOS, SHRED, BRK SEQ's PICK, SEQ's break lane, a key or a roll
  called a slice of bar 2 on the loop's first steps while glide_poll still wrote it, brk_guard silent there; it can't be
  written sooner: the old break's bar 2 plays there until the swap, no room for both): brk_break_t `wr` (its padding:
  the samples written in units of 32, `BRK_WR_SH`, so the VST's breaks of up to 2^21 samples fit its 16 bits; 0 whole;
  app.c `glide_hand` / `glide_wr` set it as the break is handed over, glide_poll moves it on after brk_guard, 0 once
  whole), dsp brk.c `rdy_twin` (voice_start_in, key_begin's window too): a start whose samples aren't written yet plays
  its twin a bar earlier (the same 16th of bar 1), on time; written, the slice asked; a slice across the bars' seam
  (slices on the hits) as asked; the generator's repeats (`last_slice`) go on from the slice asked, not its twin.
  `pcm_twin` (pcm_at): a read past brk_guard (a voice running on into bar 2, a reversed one wrapping round the break's
  end, a key's or FREEZE's loop) reads the same place a bar earlier, never silence. swap_keep: a voice running on round
  the loop whose place falls past the new break's ends (come round ahead of the grid, a longer old bar 2) goes on as far
  into the new loop as it was into the old (it was cut: a click, or silence while HALF holds the sequencer); every
  carried voice's lo / hi within the new break, KEEP LENGTH's grains (`g_pos`) moved with it, a slice index past the new
  break's last (more slices before) the new one's at its place (FREEZE on it made a loop 2^32 samples long). `carry_twin`
  at the swap's step when nothing began a slice (a REST, BRK SEQ's hold, a key or FREEZE looping, a roll caught, HALF
  held): the voice carried over, either way round, where a dry run on the new break would be (its twin while unwritten;
  in bar 1's last slice it loops bar 1, never into bar 2's unwritten start). glide_cancel's break (in at the next step)
  leaves the old bar 2 alone until the swap. Engine test
  tests/engine/test_glide.c; host check tests/glide_holes.sh (CI: 360 changes between the firmware's breaks without
  holes of their own, FILL, CHAOS, BRK SEQ PICK RANDOM; dev 6 holes, none now). Flash +1,252 B (572,812 B). Not yet in
  VST-X's own engine. Left as it was (dev too): HALF held, FREEZE pressed and let go, the voice stops at its slice's end
  until HALF is let go; a break whose file begins with digital silence plays it at each loop's start (2-3 ms at 230
  HALF).
- The split at power-on (19 Dec 2026, FLEXOR: "les splits sont mal remis quand je sauvegarde et que j'éteins ... comme si
  ça m'avait remis un split de base"): app_init loaded the break (split_load, A and B) but never told the engine its DISPO,
  GRID and B LEVEL (split_push came only with a split setting turned or a break change): it played HALF. split_push after
  the boot's break_load; dsp brk.c brk_init clears p_spon / p_spm / p_splv (the host's reboot kept the engine's).
  brk_split_now, probe spheard (the DISPO the engine plays); scenario splitsave.
- Breaks browsed while playing (9 Dec 2026, FLEXOR: "scroller sur les noms des breaks sans que ça refresh au bout d'un
  cran ... attendre un peu après une sélection"): main.c break_turn playing sets app.c `brk_pick` (NEXT BREAK?, the header's
  name grey: screen.c), break_poll asks it once ALGORITHM rests BRK_PICK_MS 700 (or stopped); stopped, at once. Probe
  bpick; scenario brkpick (tutorial dropbreak dropkpick dropppat brkglide splitdispo wait for it).
- The slices' roles on HOME (29 Nov 2026, FLEXOR, from CHOPPAH's PERFORM in a player's video): screen.c draw_blocks
  writes each slice's role from brk_get_break()->roles (brk_auto_roles, CHAOS's Slice Map) top left, K S H P (in that
  order when several), black in a band of seq.c's DR_COL (FLEXOR: "les lettres sont un peu par dessus le gris"), the
  shape 9/10 high, centred lower (y 24). Scenario hset's home_slices.png.
  In colour (15 Dec 2026, FLEXOR: "les cases du break soient aussi avec la waveform couleur comme la petite waveform du
  haut"): each column wave_col'd from wave_b's columns of the slice's span in the strip's style (strip_style, SS_WS;
  GREY the plain shape), as ROLL VIEW's COLOR.
- The rolls' presses (3 Dec 2026, FLEXOR: "les input des rolls sont incohérents", then in 0.9.114's TEST "plus aussi
  accurate qu'avant ... toujours pas fixé"): the real cause, there since CHOPPAH: a roll asked (`roll_arm`) began only
  in on_step's paths that triggered a hit; a step that plays none of its own (a slice two steps long: follow_slice -1,
  the pattern's step off, a REST, BRK SEQ's empty step, a chance missed, FREEZE / TAPE suppressed) returned first, so the
  roll waited one step more, or several: 1, 2, 3 steps late from one press to the next. dsp brk.c: on_step a wrapper
  round `on_step_in`: still armed after it, `roll_catch` begins the roll on that step from what sounds (the voice's
  slice and its place, `c->pos`; nothing sounding: the break's own audio at that step, voice_start). Quantised as
  before 0.9.114 (its start at once in a step's first half taken out: FLEXOR heard the rolls change, the step before's
  slice caught); `roll_tap`: let go before its step came, the roll for that one step, ended at the next on_step (the
  wrapper), the sequencer back there; let go once begun, at once as ever. Engine tests (quantised, a tap, a step with
  no hit). START (6 Dec 2026, FLEXOR: "un paramètre K2 sur les touches noires roll pour régler quand le roll s'active ...
  next grid"): each roll key's K2 (BRK FLT there 0.9.40-0.9.126: HOME's K2 still), NOW / NEXT GRID (the start, as ever) /
  NEXT 1/8 / NEXT BEAT, set.pads.rsv[1] (brk.h BRK_RS_TAG 0x80 | two bits a key, BRK_RS_*; untagged NEXT GRID); pads.c
  `RS_NAME`, `RS_ORD`, `roll_start_of` / `roll_start_turn`; dsp brk.c `roll_start` (the pressed pad's), pads_changed NOW
  roll_catch at once, on_step's wrapper holds an armed roll (`roll_hold`, suppressed() as while armed) until the break's
  next 8th / beat (step + 1 even / a multiple of 4). Probe rstart; scenarios pads kroll rollview; engine test (NOW step 2,
  NEXT 1/8 and NEXT BEAT from step 4).
- BREAK TIME's guard (5 Dec 2026, FLEXOR: "jongler entre le half et le half fast sans retomber sur le normal ... une
  petite sécurité avec un nombre de millisecondes pertinent ... mais il faut que je puisse y retourner rapidement"):
  global.c hset_turn: come down from HALF FAST onto HALF, a detent left within BT_GUARD_MS 400 of the last is held there
  (each held one restarts the wait); after a pause, NORMAL. Every way it turns (REC + SELECT, BTM held, DISPLAY's K4);
  off_hold (the VST's lb_options) skips it. Scenario breaktime.
- Loops too (15 Dec 2026, FLEXOR: "c'est pour des breaks, mais c'est aussi pour des loops ... mettre l'accent sur le fait
  que c'est aussi pour des loops"; "sampling", not sure: not used): the front page's title "Hardcore kicks, breakbeats
  and loops on your FM-1", its CHOP card, the BREAKS page (its title, card 4 "A loop of your own"), the manual's opening,
  README, fmhub.json's `what`, fm1.toml's tagline. Say "breaks and loops" where the player's own sound is meant.
  The break as a drum kit (same day, FLEXOR: "utiliser les breaks comme instruments et de les mixer ... les breaks sont
  reconnus comme étant des kicks, des snares ... c'est pour ça que dans ma version custom, je n'utilise pas de snare, de
  hi-hat et de clap"): the front page's section "Your break is your drum kit" (#kit: the Slice Map, BRK SEQ, BREAK MIX,
  CROSS; home-slices, brkseq, mix-brkmix) and the manual's opening paragraph. Tell it so: the break's hits first, the
  built-in drums an extra.
- The rolls never cut (15 Dec 2026, FLEXOR: "des micro coupures en utilisant les touches noires de rolls", SMTHC4 and
  others): dsp brk.c voice_start_in: a start never cuts the louder voice still fading (a tapped roll's last repeat a sample
  before the step it ends on overwrote it at full: a click and 1 ms of nothing, ~2-4 % of short taps at 230 HALF);
  roll_begin / roll_catch: the roll owns its voice (no GATE, CUT or REST on it; a tape stop ended, bc_tape moved up);
  swap_keep: a roll held across the gapless change caught again on the new break's first step. Everything else bit for
  bit (engine wavs, every CI scenario). Engine test tests/engine/test_rolls.c (run.sh). Not yet in VST-X's own engine.
- HALF SPEED (HLF) crawls (7 Dec 2026, FLEXOR: "le half speed sur la touche noire ne fonctionne pas correctement"):
  since CHOPPAH the steps went on starting a slice each 16th while it was held, each read slowed for its 16th alone (the
  break moved on at full speed, the slices' starts slowed); dsp brk.c suppressed() takes PAD_HALF (the sequencer
  quiet, as the rolls), pads_changed: on, the voice playing runs on (no gate, round the break) or, none, the break's own
  audio from its place; let go, the next step on the grid. Engine test half_run (about 4 slices in 8 steps at 0.5).
- BREAK TIME (11 Nov 2026, 0.256, FLEXOR): HOME › SETTINGS K4 (SYSTEM › MIDI K4 until 0.9.1) NORMAL / HALF, `set.bkeys.bk[BK_BHALF]` (the STAB's old
  bytes again: bk[14] BK_VIEW since 0.9.2, bk[15], bk[16] the latches and FILTER's THRU (0.9.26), bk[17..23] still free); brk.c `p_bhalf` (`brk_half_time`): the break a step every other 16th at half
  ratio, the drums' step events, the swing and the clock at the tempo (they count `steps_total - pat_org`, not `step`).
- **TOASPC 175 in UPDOWN 165's place, in the public version** (26 Dec 2026, VERSION 21 too; FLEXOR: "on enlève updown et a la place on met TOASPC"). **The six now: AMEN10 135, TOASPC 175, BANGPHS 155, FOCUZ 175, AMEN14 175, POLYCHR 190**, TOASPC with
  `#2`: what was on UPDOWN plays it, the others keep their numbers; a split that never chose its B, on AMEN10, plays TOASPC. UPDOWN is in the library. The image 570,624 B, 10,940 free. Two Amens left, four breaks of FLEXOR's records.
- **BANGPHS 155 in AMEN05 158's place, in the public version** (26 Dec 2026, VERSION 21; FLEXOR: "on va changer amen05", then "break choisi" on « Remplacer AMEN05 », https://claude.ai/artifact/Nf6cUjM3PSpAET17LbeNnn, store
  `choix/amen05`: `pick`, `final` empty, « C'est lui » not pressed, as for the six). It takes `#3` in breaks.txt: what was on AMEN05 (on AMEN19 172, 0.9.137) plays it, the
  others keep their numbers. AMEN05 is in the library. The image 572,352 B, 9,212 free (AMEN05: 571,568). The BLACK had BANGPHS already; its bank doesn't move.
- **THE SIX, FLEXOR'S** (25 Dec 2026, branch next, VERSION 7; "Breaks choisis"; « Les 6 breaks », https://claude.ai/artifact/64WvAqmiiKr9BCjRLQEJjC, store `choix/six`): AMEN10 135, UPDOWN 165,
  AMEN05 158, FOCUZ 175, AMEN14 175, POLYCHR 190. Out to the library: AMEN19 172 and SATAN 200. `final` was empty (« C'est mon choix » not pressed): the cases as they stood when they said it.
  - *A break's number stays its own*: a save knows a break by its number and prep_breaks.py sorts the bank by tempo, so AMEN05 158 would have been the second and moved UPDOWN. A line of breaks.txt
    may say `#N` after the name (AMEN05 158 #3: `line_place`, `:at=N` in the spec): put there after the sort, in the public bank only (custom_commit.py takes it off, --all, the VST's, leaves it out).
    AMEN05 has AMEN19's number, UPDOWN FOCUZ AMEN14 theirs: what was on AMEN19 plays AMEN05, the rest is as saved. The next break to go in one's place: the same `#N`.
  - *The wheel goes in the numbers' order* (165, then 158: the cases' order on FLEXOR's page), not by tempo: a split that never chose its B plays the next break of that order, and AMEN10's must stay UPDOWN.
    The site's BREAKS page, BY TEMPO, for whoever wants it.
  - *Room*: the image 563,244 B of 581,564, 18,320 free (VERSION 6: 559,488), the page's own figure to the byte; the bank 176,889 B.
- **The sixth break and the player's own** (24 Dec 2026, the next LOAF BREAKER; the sixth is POLYCHR 190 since VERSION 7): the numbers are the bank's first five (`BK_FIRST`), the player's own, then SATAN 200:
  its number moves when they add or take out one, and everything saved on it follows (`un_fix`, midi-saves.md). ALGORITHM's order (app.c `bk_nth`, `bord_list`) is the ear's,
  not the numbers': AMEN14, SATAN, then the player's own (it went AMEN14, theirs, SATAN).
- HOME, SPLIT on the next LOAF BREAKER (24 Dec 2026, TEST 1 played as FLEXOR plays, their hands on 0.9.138's page): K1 is SPLIT, OFF / ON, again. The page of
  TEST 1 had BREAK TIME there (the plan gives it back at S5): the turn that takes B out did nothing, the one that puts it in halved the break. OFF was on
  K2's round, at the break's own name, and turned right gave the same B back: the breaks after it were never reached. K2 is every other break now, both
  ways, and only gets B ready while the split is off. BREAK TIME: REC + SELECT, the BTM key. Left to S5: B PITCH on K4 (CHANGE is there until EDIT, BREAK
  has it), the bars on PRESETS, the line under the picture. Scenario splitknobs.
- **HOME, SPLIT, one page** (24 Dec 2026, the next LOAF BREAKER, S5; SPEC 2.1): the door `ST_DOOR` (ui/global.c, ui/page.h). K1 SPLIT, K2 BREAK B, K3 A / B (DISPO until
  now; GRID its last, so K3 goes round all fifteen), K4 B PITCH; PRESETS the two bars at once (`SPT_BARS`: A1+B1, A1+B2, A2+B1, A2+B2, round), on GRID the
  bar the white keys write (`ui.spbar`). The settings have names (`SPT_*`), asked by number everywhere (SPL held, the Studio's page 12, EDIT, BREAK's CHANGE).
  - A GRID nobody wrote for this break (`kfxm.spg` 0) starts from the arrangement K3 left for it; one written is never begun again. (PRESETS' GRID mode of
    SPLIT+ did it from the DISPO; the wheel alone gave an all-A grid.)
  - The picture is the two bars always, GRID too, its bar marked: the sixteenths' waves, B's frames amber, A's grey; OFF, B's dim over the break's own wave, so what K2 to
    K4 and PRESETS get ready is seen, and the line says K1: ON, B PLAYS TOO.
  - B's LEVEL has no knob on the FM-1 (`SPT_LEVEL`: the Studio's, page 12 2; saved ones play, and the picture says it right of B's name, AT 80%); CHANGE is
    EDIT, BREAK's (S3).
  - Scenarios split, splitdispo, splitsave (rewritten; what they checked is checked), splitknobs, splitblend, splkey. The host's `spt N D` turns one by its number.
- **EDIT, BREAK, one page** (25 Dec 2026, the next LOAF BREAKER, S3; SPEC 2.2): the door `BP_DOOR` (ui/brkpage.c). K1 STRETCH, PITCH and GRAIN of before in one: at its left
  end SPEED (a pitch makes a slice shorter or longer), then KEEP 10MS to 80MS, its length kept by grains of that size, 5 ms a detent. SPEED's own detent, either
  way, keeps the grain a save holds (`set.pitch_keep`, `set.grain_ms`): a break left at SPEED with 45 ms saved comes to KEEP 45MS at the first detent. K2 CHANGE, how the
  next break comes in, one for all: SPLIT's (global.c `split_value` / `split_turn`, `SPT_CHANGE`): CUT, BY SPLIT, BLEND 2 4 8. K3 SNAP, where a white key lands while playing. K4
  BREAK TIME, the same setting as REC + SELECT's and the BTM key's (`hset_value` / `hset_turn` 3). Its LEVEL is LFO's (LEVELS).
  - *The picture*: the break's own wave and its sixteen slices (LY_WAVE's strip), under it its pitch large with SEMITONES: OCT- OCT+ (no knob: the two buttons, on
    every page; 0 at every start), then two lines in words: what STRETCH does to a slice, where a white key lands and how long it plays (in the tempo's time, as the engine
    has it: HALF twice, DOUBLE half).
  - PRESETS the pattern, ALGORITHM the break, the white keys its slices: page.c's own for a line of one part. The Studio's page 3.1 answers what the page shows.
  - Scenario breakpage (both builds); splitblend and breaktime find CHANGE and BREAK TIME here too. What STRETCH does to a held key is read in the engine (probe `bread`: how far into its slice it reads, % of how far it has played it: 200 an octave up in SPEED, 100 in KEEP), not by a level: the BLACK's breaks are others. Host commands `bpsave KEEP GRAIN` (the two bytes as a save holds
    them), `bpoct N` (the pitch at once).
- **Which breaks, more or less for good: to be chosen later** (25 Dec 2026, FLEXOR: "si y'a déjà 5 breaks c'est parfait mais on determinera plus tard lesquels mettre
  dans le firmware plus ou moins définitivement"). The next LOAF BREAKER keeps its six: AMEN10 135, UPDOWN 165, AMEN19 172, AMEN14 175, FOCUZ 175, SATAN 200. No seventh, no SUB
  taken out for one. A save knows a break by its number (the first five are 0.9.138's, then the player's own, then the sixth): another break in one's place plays in every
  save that had it, so the choice is best made before "publie", or a break swapped in the place it had. Measured that day on `next` 3def7c11 (FM-1 builds, 22,092 B free):
  GROWL to GRIND all out 3,632 B (CRACKLE and GRIND 1,232; PITCH DN, PITCH UP, MOTOR UP 844), the LABs and ROOM out 6,792 B. A break more, two bars: 21.9 KB at 220 BPM, 24.2 at
  200, 25.5 at 190, 28.3 at 170, 30.4 at 160, 33.4 at 145; one bar at 173 (DISTORT) 14.0. (KB of 1,000 B.) The LABs and ROOM out with PANTHER 170 in: 568 B free, too few.
- **The sixth break will not be SATAN 200** (25 Dec 2026, FLEXOR: "En tout cas ce sera pas satan 200 le nouveau"). Theirs to choose; until then `next` has SATAN, the public
  one isn't released with it: another in its place, or five. To do with the choice: breaks.txt's `*`; app.c `BK_FIRST` counts on the bank's first five being the slowest, so a
  sixth slower than FOCUZ 175 and AMEN14 175 needs prep_breaks.py to put it last whatever its BPM (else every save's breaks move by one); ui/scene.c's two lines that name
  SATAN; NEXT.md, MANUAL.md, landing.md, older.html, README.md, PRD A-150; tests unfix, wheelpast, custom_break.sh, sitepics and the pictures. Room without SATAN: 46 KB.
- **The page to choose the six** (25 Dec 2026, FLEXOR: "Pourquoi pas mettre un break lent, ce sera a déterminer, prépare moi un artefact pour déterminer des 6
  breaks"): « Les 6 breaks », https://claude.ai/artifact/64WvAqmiiKr9BCjRLQEJjC (theirs, private), store `choix/six`: `slots` (six files of breaks.txt or null, in the
  places' order), `names`, `fav`, `free`, `final` (the six of « C'est mon choix », empty until pressed), `at`. The first five are today's, the sixth empty; SATAN 200 isn't in
  its list. It plays each break's own ADPCM decoded as the FM-1 does (132 held sample for sample), at its tempo or FLEXOR's (HALF too, pitch following), with KICK 12 if
  wanted. Its room is prep_breaks.py's own sum (seven sets: 0 byte off) on VERSION 6 without its bank, 386,259 B of 581,564. Beside today's five, 46.4 KB are left: every slow
  break fits as the sixth but the two at 100 BPM (DRUMMER, LIFECOU: 48.5 KB); THINK 114 leaves 3.4 KB, BEASTY 127 8.2 KB, BUCK 120 (one bar) 26 KB. When they say
  "breaks choisis": read the store, then what is listed just above.
  FLEXOR, the same day: "Je pensais a un break a minimum 145 jusqu'à plus haut, je répondrai a l'artefact après": the sixth is 145 BPM or more; the page opens on those
  (115 of 132). Any of them fits beside the five: 11.3 to 13.4 KB left at 145, about 16 at 160, 17 at 165.
  **CHOSEN** (25 Dec 2026, "Breaks choisis"): AMEN10 135, UPDOWN 165, AMEN05 158 (AMEN19 172's place and its number), FOCUZ 175, AMEN14 175, POLYCHR 190; AMEN19 and SATAN 200 to
  the library. In on `next` b109af77, VERSION 7, 18,320 B free, its notes there (breaks.md, *THE SIX, FLEXOR'S*): a line of breaks.txt may end in `#N`, its place in the public bank.
- **The break in runs** (26 Dec 2026, branch fxl/space, the same samples bit for bit): `brk_render` looked at every counter (the step, the clock's tick, both lanes' repeats, the roll, SHRED's roll, the ratchet, the tape, the gate) for every sample and called its voices a sample at a time. Now `run_len` says how many samples
  come before the next thing that begins: the counters go down by as many at once (exact: whole numbers off floats over them) and `voice_run` renders a voice's whole run, one voice after the other (v[0], v[1], then the layer's two: the order the sums always had). The sample where something begins goes through the whole loop as ever.
  While the tape turns (VINYL BREAK's, SHRED's: `ts`) a run is `TV_N` (16) samples at most, each at its own speed (`tv`, `iv`). The gate and the mute glide sample by sample, but once at rest one gain serves the run. **A new counter that begins something must be in `run_len`**, or it is late by a run.
  Cost (`brk_render`, thousands of host instructions a block): 76 to 47 playing plain, 108 to 80 KEEP LENGTH or HALF, 85 to 47 a key held, 82 to 57 GATE, 81 to 67 the vinyl stopping, 33 to 12 stopped; 81 to 46 on FLEXOR's P1. About 640 B of flash (brk_render itself is built for size, its voices for speed), no SRAM.
  Proof: a harness on both engines (steps, CHAOS, SHRED, BRK SEQ, keys, the layer, rolls, every pad, the vinyl to its end, DOUBLE and HALF time, break changes and one half written, the sends, the DUCK's spared share, TRICKS with the BLACK's switches), all it tells the app hashed too: 840,000 blocks, none differs; seventeen wrong versions all seen.
