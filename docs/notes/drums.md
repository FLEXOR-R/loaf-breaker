# Snare, hat, clap: engine, LABs, presets, samples, their filter

(Notes for Claude sessions, by subject: CLAUDE.md has the rules and the index. Newest facts win over older ones in the same file.)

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
