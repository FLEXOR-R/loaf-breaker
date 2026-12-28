# MIDI and clocks, what is saved and where, backup, the screen mirror

(Notes for Claude sessions, by subject: CLAUDE.md has the rules and the index. Newest facts win over older ones in the same file.)

- **A NOTE'S END LEAVES THE FINGER'S SLICE** (28 Dec 2026, both editions, in the simulator, #101): notes 48 to 63 are the slices; a note-off stopped the slice whatever held it. `midi_slice` (seq.c): a white key down on that slice (`ui.pgw` 0: no
  other page's) keeps it till it is let go. *Left*: the finger lets go while the note is held, the slice stops (the note isn't asked); on MY KEYS, a key given another slice. Scenario midisame.
- **A SAVE THAT FAILED IS NO SAVE** (28 Dec 2026, both editions, in the simulator): `save_now` (app.c) for SAVE, AUTO SAVE, the Studio's SAVE and RESET EVERYTHING's: refused by the flash, `set_dirty` stays (SAVE lit) and AUTO SAVE, if on, tries again a minute
  later, once stopped 20 s; it says FAILED each time. After WIPE MEMORY nothing is left to save, as before. Scenario savefail.
  A backup's own save too (`app_backup_flush`, the same day): SAVE stayed lit after it and AUTO SAVE wrote it all a second time. Scenario backupdirty.
- **RESET, EVERYTHING leaves nothing of the patterns' scene** (28 Dec 2026, both editions): `kfxm.sck`, `scb`, `cth` (each pattern's own KICK and BREAK, the chains' THEN) outlived it: from sck to kfxm's end, all at 0 (the CUSTOM BLACK's fourth row and EFFECTS 2's
  K3 with them; MY KEYS set again after). A field added there goes too. Scenarios resetscene, resetwhat (`rsw play` gives the three a value).
- **CLOCK IN WITH BREAK TIME ON HALF** (28 Dec 2026, everybody; in the simulator): brk_sync read HALF's place in its 16th on two 16ths' length (step_in_len), so the loop, kick included, was held 3 to
  19 ms late and moved from a 16th to the next. It takes `len_16`, the 16th's own swung length: HALF and HALF FAST follow the clock as NORMAL does, to the sample; NORMAL and
  DOUBLE as before. test_engine (*clock in, BREAK TIME*). Left as it is: key_snap reads the same length for a key whose SNAP is under a 16th at HALF.
- BACKUP (24 Nov 2026, FLEXOR: "de quoi envoyer ce que j'ai fait sur le VST sur la machine ... un système de traduction
  et de synchronisation"): fm1-base's backup and restore over USB, fm1.toml `backup = true` (device/backup.c; the site's
  backup/ page, tools/fm1_backup.py; the VST sends and fetches through it). app.h APP_BACKUP_OBJS (every saved object
  but OBJ_PANEL and OBJ_BLE: settings, patterns, steps, the four groups, NG0..NG0+3, KLAB), magic "LBRK" version 1,
  APP_BACKUP_BUF `lb_bu_buf` (3840 B of RAM: the pool has no room), app.c `app_backup_*` (playing: refused, STOP FIRST;
  flush: store_all; hold: `bu_held` stops store_all; restored: plat_restart, APP_RESTART). Not the player's breaks nor
  the drum samples (their own pages). Image 559,572 B, RAM 94,716. Scenario backup.
- FINE TEMPO and TAP (26 Nov 2026, 0.9.81, FLEXOR, from issue #3 (a player: CHOPPAH's 0.1 BPM and tap tempo); his choices: SYSTEM › MIDI, the white keys there, no TAP black key): SYSTEM › MIDI K4 BPM FINE TUNE 0.1 BPM a detent (FLEXOR's name; BPM FINE on the foot, too narrow; global.c global_turn / global_value gpage 0, main.c KN); every white key on that page a tap (global.c `tap_tempo`, `tap_t` / `tap_n` / `tap_last`: the mean of the last four gaps, 2 s a new count, 40-300; main.c's white keys loop, common.c slices_page false there, seq.c keys_lit the beat); EXT CLOCK while ext_active(). Nothing saved but set.tempo_x10 as ever. Scenario taptempo (its waits allow the simulator's ~4 ms for two key lines). Image 562,764 B, RAM 94,780. The page
  redrawn (0.9.83, FLEXOR: "pas très jolie ... un petit métronome, l'accent sur la fonction tap ... joli et digeste"):
  global.c `draw_midi`, the tempo in FONT_B doubled with a metronome (its pendulum at an end each beat: playing the
  bar's 16ths, `mt_t16`, stopped the tempo by plat_ms), the bar's beats, the TAP card (tap_n's taps, flashing 130 ms),
  CLOCK IN / CLOCK OUT / NOTES IN cards, USB / TRS in and out; redrawn 20 times a second (main.c, as LIGHTS).
- set2, the settings past settings_t (27 Nov 2026, 0.9.95, FLEXOR: "tu peux faire le nouvel objet de réglages"): app.c
  `set2_t set2` (S2_MAGIC "LBS2"), saved after the KICK LAB in OBJ_KLAB (`klab_save`, through lb_bu_buf; read back the
  same way: an older firmware reads klab alone, the store cuts the rest; OBJ_KLAB is in the backup and the VST copies
  objects whole). It grows at its end, every field 0 by default (`set2_defaults`, RESET ALL). Holds: `skx[4]` the SEL +
  K1-K4 function codes' bits 5-7 (track.c sk_code / sk_code_set: codes up to 255 now; SK_CODES may grow past 31),
  `skxm[20][4]` each kick's (kx_put / kx_get), `hk4` HOME K4 as 1 + SK_* (home_k4 reads it first; kx2.rsv's still
  written for an older firmware), `ch[8]` CHAOS+. A new setting: append a field before `rsv` and shrink `rsv`. The
  VST's kick blobs (.lbkick) carry skx (its fm1sync sy_kick_t). Scenario homek4 (SAVE,
  reboot). A new save format (1 Dec 2026, FLEXOR: "on ne fait rien pour l'instant", the pros and cons weighed): none; klab + set2 is
  3,008 of 3,840 B (832 left); when it nears full, a keyed object for the new settings only, nothing converted.
- Copies with SEL held only (29 Nov 2026, FLEXOR: "il faut que SEL soit appuyé et non pas latché (double cliqué) ça
  évitera les fausses copies"): main.c's SEL + ARP (kick_clip, drop_clip, perc_clip) and SEL + SEQ (pat_copy_paste) on
  `sel_now` (the physical SEL; btn carries B_SEL while locked); locked, they say COPY HOLD SEL and do nothing. Probe
  clipk; scenario copyhold. The same day (FLEXOR: "ok pour sel save, et les raccourcis sel + rec dans seq et
  effects"): SEL + SAVE (undo; locked: SAVE HOLD SEL, no save either) and SEL + REC on SEQ, EFFECTS, a kick's FX (REC
  HOLD SEL). The others (SEL + ENV, PRESETS, FX, SELECT) left as they are: PRD §12, "to settle one day".
- MIDI clock in without a Start (2 Dec 2026, issue #6, a player: Koala on an iPad and Ableton over USB, "bpm on fm1 flicker
  ... in 1 minute of playing it goes off beat"; the same on CHOPPAH, whose code it is; FLEXOR's own, started from the
  master, fine): the loop's phase (brk_sync every beat) only ran after FA / FB (`ext.run`), so a clock with no Start gave
  the tempo alone and drifted. app.c: transport(1) with a clock coming and no run sets `ext.pend` (and sends FA with CLOCK
  OUT): the next F8 starts the loop on itself, ext.n 0, run; a loop already playing when ticks come (FOLLOW turned on,
  the cable plugged in) takes them from brk_status play_pos (ext.n = play_pos x 6 + 3), nothing restarted; a clock gone
  250 ms clears run with its fit (its old count never jumps the loop). Probes extrun, clkerr (dsp brk.c `brk_sync_err`,
  thousandths of a 16th); scenario clocknostart (172 BPM, 1.5 ms of jitter: about -0.15 of a 16th, steady). The host's
  plat_midi_in_t24 is real time, not the script's: the simulator never fits the tempo (its EXT tempo stays as it was),
  only the phase is tested there. The BPM shown moving 0.1-0.2: the fit over an uneven USB / iPad clock, as it was.
  Then (3 Dec 2026, FLEXOR: "fais la correction ... qu'on en finisse"; the player on USB, FLEXOR on TRS, fine; SHRUB
  V1.59, which he follows well, read from its package: every tick stamped, queued, put at its sample + SYNC DELAY, the
  sequencer held to each): brk_sync each 8th (ext.n % 12; not a 16th: the swing moves the odd ones), the 8th's time in
  plat_ticks24's clock (`sync_t24`, the fit's `at` unrounded ms) and the render's age signed from plat_ticks24 (plat_ms's
  whole ms, unsigned, made an 8th the line put ahead of now ~4e9 ms old: that correction dropped, often with USB's
  uneven ticks); the 250 ms gap between the ticks' stamps (a main loop held while the clock ran restarted it all);
  the loop adopted at play_pos + its 16th's phase. SYSTEM › MIDI's CLOCK IN card SYNC +n MS (brk_sync_err). Untested
  on a USB clock by Claude (the host's stamps are real time): FLEXOR's FM-1 on USB, then the player's word.
- CLOCK IN X2 and /2 (3 Dec 2026, issue #7, a player: "an ext master running at 85 bpm ... while loaf runs double time";
  FLEXOR: "ok go pour le X2 et /2"): SYSTEM › MIDI K1 OFF / FOLLOW / FOLLOW X2 / FOLLOW /2, set.clk_in 0..3 (an older
  firmware follows 2 and 3 as FOLLOW); app.c `clk_mul` (the fitted tempo, or the VST's lb_hbpm, times 2 or 0.5: ext.bpm is
  the FM-1's tempo) and `clk_tp` (ticks a 16th: 6, X2 3, /2 12; the sync each 8th of the FM-1's, ext.n % 2tp; ext.n from
  play_pos x tp); a ratio turned: ext.run and the fit afresh. CLOCK OUT the FM-1's tempo. global.c CLK_IN_NAME. Probe
  clkin; scenario clockx2 (the simulator's frames give a steady offset growing with the ticks' rate, X1 the same at the
  same rate; a wrong ratio is never steady, so it holds clkerr between -0.2 and 1.2 16ths).
- Another firmware's saves (3 Dec 2026, issue #6, FLEXOR: "oui pour la protection des sauvegardes"; the player's kicks,
  claps and hats silent, no wave, after trying CHOPPAH: its settings share LOAF BREAKER's magic CHP7 and places): a
  mark, set2.ltok[2] ([0] 0x10..0xFF, never CHOPPAH's bta_on 0 / 1), made once at a SAVE (store_all) and copied into
  settings_t's unused bta_on and mel_vol; RESET ALL keeps it (set2_defaults). app_init: settings with SET_MAGIC but
  another mark than OBJ_KLAB's set2 has -> `st_alien`: the magic cleared (a new FM-1's start), every object read through
  app.c `lbs_size` / `lbs_load` refused this session (not OBJ_PANEL, OBJ_BLE: the drum samples), the store untouched
  until a SAVE; set2.lgrp the groups still another's (0x0F), cleared as each group is saved (grp_save, park_save: then
  klab_save at once). The screen says ANOTHER FIRMWARE'S SAVE / NOT READ: A FRESH START. Every new read of a store object
  in app.c goes through lbs_* (st_size / st_load are fm1-base's names on the device). No mark (a save before 0.9.113): read
  as before. The VST's fm1sync copies settings and OBJ_KLAB whole: their marks travel together. Probes alien lgrp ltok;
  the host's `alien_settings`; scenario alien.
- **The first install after CHOPPAH** (26 Dec 2026, a player on 1.0.0; FLEXOR: "la première moitié du break ne se joue pas, que ce soit en jouant sur les white
  keys ou en étant sur play", then "l'utilisateur a fait un reset et maintenant apparemment ça marche, et il n'avait pas eu le prompt pour le tutoriel ... je
  soupçonne que ce soit des données de firmware précédent"): the mark above only tells once LOAF BREAKER has SAVEd. Never installed before: no OBJ_KLAB, CHOPPAH's
  settings (same magic) were read as an old LOAF BREAKER save: no first window, its `slx` (each slice's own effect and level) at LEVEL 0 for slices 1-8, which
  no page of 1.0.0 shows (a red tag in the held key's title does). app_init now wants the settings whole (`sizeof set`) with `pxv` PX_OK at
  their end, as every release since 0.9.1 writes them (compared: 0.9.1, .2, .30, .70, .113, .137: the same bytes); else, or longer than ours: st_alien. Lost by it:
  nothing released, only saves of the tests before 11 Nov 2026. Who already SAVEd on 1.0.0 with those settings has them as their own: RESET › KEYS AND KNOBS (kicks and patterns stay) or EVERYTHING, or the
  key held + SEL, slice by slice; never undone by itself (a saved setting never changes). Host command `choppah_first 0|1|2`; scenario alienfirst.
- The switches kept with SAVE (2 Dec 2026, FLEXOR: "quand je sauvegarde et que je rallume la machine le kick ou les drums
  se sont unmute"): set2.sw (its old rsv[2], set2's last bytes now): [0] SW_TAG 0x80 | bit 0 KIL (kick_hold), bit 1 KBR
  (kbrk_hold), bits 2-4 X2 X4 TRI (kick_x2), each only with its LATCH on; [1] `drum_lat`, the switches (KDR KSN KHH KCP; 28 Dec 2026). app.c
  `sw_put` (store_all, before klab_save) / `sw_get` (power-on, set2 read; untagged: all on as before); a latched toggle
  sets set_dirty (AUTO SAVE takes it). Scenario drumkill (SAVE, reboot).
- The player's breaks named in the save (4 Dec 2026, FLEXOR: "utiliser le fichier back de ma FM1 pour transférer
  absolument tous mes paramètres"): set2.un_tag (UN_TAG 0xD5), un_base (n_synth + n_bank), un_n, uname[8][12], written
  at each SAVE (app.c un_put in store_all): a backup read by the VST maps the player's own breaks by name (its 98)
  instead of its first break. klab + set2 3,720 of 3,840 B.
- Issue #9 (10 Dec 2026, a player slaving the FM-1 dawless; FLEXOR: "si je lance un play en MIDI alors que je suis sur
  le menu Home, ça ne déclenche pas la track. Mais si je suis sur le menu track et sur le menu play, oui"): a MIDI Start
  / Continue (CLOCK IN on, as ever) on SONG › TRACKS or PLAY plays the track picked there from its first item (TRK_FROM)
  as PLAY pressed there (track.c `track_ext_start` / `track_play_ex(home, ext)`: ext the transport started without a
  Start sent back; app.c's 0xFA calls it first, forward-declared); elsewhere or an empty track, the pattern as before.
  The notes' channel: SYSTEM › MIDI's ALGORITHM (CLOCK IN, K1's twin, until then), ANY / 1-16, set2.ptest[7] app.c
  `NCH_TAG` 0xA0 | 1..16 (`notes_ch`, global.c `notes_ch_turn`), the NOTES IN card "ALL CH5"; a note on another channel
  no note-on (its note-off still lets a held slice go); the clock, Start, Stop any channel; the VST's core (LB_BIG) never
  filters. Probe notesch; scenario midistart (btmkey's MIDI ALGORITHM now the channel).
- NOTES IN (16 Nov 2026, 0.9.64, FLEXOR, a TR-8S cutting the break: its crash 49, high tom 50, ride 51 held slices): SYSTEM ›
  MIDI's PRESETS (the four knobs taken), ALL / DRUMS / OFF, app.c `notes_in` (set.rsv6[2]: 0xA0 | bits 0-1 it, bit 2
  VINYL BREAK's LATCH, `vnl_lat`; untagged ALL, no latch); app_loop's `mid_held`: a slice a note holds is let go by its
  note-off whatever NOTES IN says since. VINYL BREAK's K2 its LATCH since 0.9.64 (FLEXOR: HOME's break filter before):
  `lat_bit(PAD_TAPESTOP)` 4, `bk_lat` bit 4, write through `bk_lat_put`.
- Screen mirror (0.9.43, FLEXOR: a computer interface, then a bigger sequencer and kick editor on it later): fm1-base's
  `mirror = true` (fm1.toml; its web page at the site's mirror/, tools/fm1_mirror.py), `APP_REDRAW` (main.c app_redraw);
  for the RAM: app.h MR_SEGW 240 (whole rows), MRQ 2048 (4096 again since 0.9.74, FLEXOR: artefacts on the mirror; RAM 90,060), the CDJ `scope` in the pool: RAM 97,116 of 98,304, pool 340,712 (fm1.toml `pool_spare` 3072: the 8 KB margin spent on it, 3,352 B left; more in the pool frees room first). Image 566,192 B with the Studio: ~15.4 KB left.
- **ANOTHER VERSION'S SAVE** (24 Dec 2026, the next LOAF BREAKER, step S1d; SPEC 4.5, 7). Breaks are saved by their number, and each firmware has its own number of built-in ones: a save whose
  `set2.un_base` isn't this firmware's (`own_at()`: 5 here; 7 on the BLACK and the GK, 6 on the ORANGE and on a public firmware of 4 to 8 Dec 2026, 8 on BREAK) has patterns and splits that call other
  breaks here. Nothing is renumbered (one SAVE would lose them on the way back): the header says it, once a power-on, ANOTHER VERSION'S SAVE / ITS BREAKS HAVE OTHER NUMBERS (main.c `alien_due`, `HD_ALIEN`), and back
  on that firmware all is as it was. A save without the tag (before 4 Dec) says nothing. Scenario headsay (`save_base N`, host.c: the kept set2 as such a firmware writes it).
  Scenario **oldsave**: a save of 0.9.138 made by hand with what this firmware no longer shows (the SNARE's and the HAT's LAB with ROOM, a TRACK, a MOTION, the GENERATOR, effects off the
  wheel with their MORE and MOD, KNOBS' PRESET 1-4, the pairs one card can't say), opened, every page and every part looked at, SAVEd, played, SAVEd again: not a byte of it has moved. It
  holds what the thirty-two scenarios dropped the same day checked of a save. `obj N+AT HEX` puts bytes in an object of the store, `objs keep` / `objs same WHAT` holds every object to its bytes.
- **What ENV's step keeps** (24 Dec 2026, the next LOAF BREAKER, step S1e; no field moved, 0.9.138 reads all of it as before and ignores the rest): `set2.chp`,
  one byte: bits 0-3 the chain picked, 1 + C, 0 none (seq-song.md); bit 6 `UN_SIX`, saved by a firmware whose sixth break stands after the player's own; bit 7,
  who had a TRACK has been told of CHAIN. `steps.dm[n][11]` bit 2, `DM_NEXT`: that drop's NEXT never lands on a pattern nobody wrote (bits 0-1 GAP KEEPS, as before).
- **The sixth break's number follows the player's own breaks** (24 Dec 2026, SPEC 4.5; app.c `un_fix`; the sixth is POLYCHR 190 since VERSION 7): SATAN 200 is number 5 + how many the player has, so that
  nobody's own break changed its number; the day they add one or take one out, SATAN's number moves, and every number saved as SATAN's with it: set.brk,
  set.drop_brk, steps.dm[][2], kfxm.scb[64] (a pattern's own), the B of kx2.sp[], and the rows kept a break (kx2.sp wk wks, kfxm.spg spd spl: its split, its white
  keys). The two numbers are exchanged, SATAN's old one and its new one: a break of theirs taken out then reads SAME, and is back the day it is put back.
  When: at a power-on and a restore (`un_load`, after OBJ_KLAB is read, before the patterns: how many there were is set2.un_n), before a SAVE (`store_all`), and
  after the site's BREAKS page has written or taken out a bank (studio.c, its COMMIT and DELETE). Only in a save marked `UN_SIX` whose un_base is this firmware's:
  0.9.138 had five breaks, every number past the fifth there is one of the player's, and a CUSTOM's save (another base) is left as it is, the header saying ANOTHER
  VERSION'S SAVE (S1d). A break played that is gone: the first one, with its own white keys. Scenario unfix; tests/custom_break.sh (P5 on SATAN through writes,
  a delete and a restart). VST and CUSTOM: BK_FIRST 255, nothing moves.
