# Screens and controls: tabs and pages, BEGINNER, the TUTORIAL, SETUP, LIGHTS, RESET, skins, framing, fonts, the frame's cost

(Notes for Claude sessions, by subject: CLAUDE.md has the rules and the index. Newest facts win over older ones in the same file.)

- **THE NAME IN LOAF LORD'S OWN FACE** (28 Dec 2026, FLEXOR, with the link of the font: "voici la police d'écriture de loaf lord (l'image de base) il va falloir mettre a jour loaf breaker avec de vraies polices et pas celles que tu a imaginé"; then "propose moi plusieurs
  rendus avec les différents types de lettrage"; of six, "Le 1 comme LOAF LORD"). BREAKER, KICKER and BREAK were letters imagined after LOAF LORD's; the site's header was Pirata One. All are Violent Brave (Alit Design) now, set as FLEXOR set LOAF LORD, measured on it: tools/make_lettering.py
  (its first lines: the recipe, how to run it, what it writes). The face under it didn't change by a pixel (loaf_breaker.webp is lossless since).
  - *On the FM-1*: app/splash_data.h 227 x 228 (196 before: the name is wider), 4,980 B (4,771), the image +216 B; SPLASH_LOGO_ROW 162 (KICKER 159, BREAK 157: the two scripts print them). The BLACK has the same picture.
  - **The font's file never goes in the repository**: free for personal use alone, not to be handed out. Its licence before a release is FLEXOR's to settle (told them 28 Dec).
  - *The five not taken*: all tall letters; fangs everywhere; a horned B; two lines on the chin, plain or horned. The screens' own text is Barlow, a real face: untouched.
- **A WHITE KEY'S PICTURE HAS ALL OF THE PAGE'S ROWS** (28 Dec 2026, both editions, in the simulator): what was wiped before it was rows 86 to 191; ARP KEYS, SYNC, SETUP, RESET, DROP, CHAIN start higher, BRK MIX ends lower: cut pieces of them stayed around it. main.c wipes `pg_top()` to
  `pic_end()` for every held picture and card. The simulator's copy of the screen (`lc_fb`: expect_ink, pix) now sees what is wiped. Scenario keyover.
- **The scrolling wave fills its room** (27 Dec 2026, FLEXOR, with a photo of PERFORM where it took half of its height: "les waveform sont toutes petites je sais pas pourquoi"). It was drawn at the mix's real level, so a mix some 6 dB under full scale took half
  the rows. cdj.c `cdj_gain`: the loudest of the last 480 columns fills it, three times taller at most (what is quiet stays small), up slowly, down at once. PERFORM, KICKS' TOP and SCROLL, every firmware. It no longer tells the level: the header's meter does.
- **NOTHING TURNED PLAYS BY ITSELF** (26 Dec 2026, VERSION 18, FLEXOR: "je ne souhaite pas que dans le kick edit, dès que je bouge un truc, ça fasse jouer le kick ... Il y a déjà des touches pour ça"): `LAY_HEAR` 0 for everybody: `hear_ask` (stopped,
  EDIT's knobs and PRESETS) and perc.c `dr_hear` (playing, a drum the pattern hasn't) are out of the build. White keys 1-4, stopped, play them; 3 is the open hat once OH DECAY was the last knob turned (kkeys.c `drum_hear`, `dr_open`). Scenarios heard, doors, hatopen. Not to propose again.
- **THE TUTORIAL NEVER SPEAKS OF LEAVING IT** (26 Dec 2026, VERSION 18; FLEXOR, on a new FM-1: "le truc de GLO pour quitter le tutoriel, enlève, annule ... parce que là ça s'applique trop souvent et j'aime pas. Donc on oublie cette idée-là"): GLO alone is
  GLO again, its question and the reminder (25 s on a step, 6 s off its page, the first step's line) are out, GLO never blinks for it. SEL + GLO leaves it, as before VERSION 12, or SETUP K4; the first start's window says LATER: GLO, SETUP, K4. Not to propose again.
- **THE TUTORIAL: TWELVE STEPS** (26 Dec 2026, VERSION 12; its way out: the entry above; FLEXOR, on an empty FM-1: "aller jusqu'au séquenceur de break, c'est pas nécessaire"; the kick's switch "bien dans le tutoriel"; "au bout d'un moment, faudrait quand même
  l'afficher et trouver un moyen de quitter le tutoriel"). words.c TUT: 1 PLAY; 2 the white keys; 3 the first black key held (the roll); 4 ALGORITHM, another break; 5 SELECT, the tempo; 6 SEQ, KICK: K1 up to 4; 7 two white keys, kicks in, out; 8 the last
  black key, KIL off, on; 9 EDIT, PRESETS; 10 a knob, K1 to K4; 11 FX, PRESETS; 12 SAVE. GLO asks LEAVE THE TUTORIAL? / GLO AGAIN: YES for 4 s; the way out is shown, GLO blinking, after 25 s on a step or 6 s off its page. Steps 3 and 8 only where those keys
  hold R8 and KIL (`ky_roll1`, `ky_kil11`). It replaces the eighteen steps below.
- **HOME'S SELECT ON THE CUSTOMS: THE TABS; THE TEMPO IS SEL + SELECT** (26 Dec 2026, VERSION 12; FLEXOR: "dans la custom, il faut que le BPM soit modifiable par SEL plus select. Mais il faut que select uniquement dans la custom ... me serve à
  naviguer dans les onglets de home"). The public one keeps SELECT = the tempo there. Scenarios homeselect (public), homeselcustom.
- **SETUP has a row under its picture**: ALGORITHM, REC MODE (keys.md). HOME has five tabs again (ROLLS out: breaks.md), SEQ seven (seq-song.md).
- **HOME'S THREE WHEELS: THE TEMPO, THE BREAK, THE PATTERN** (25 Dec 2026, branch next, VERSION 6; FLEXOR: "Avec le nouveau système de navigation, le problème c'est que on a perdu en
  fonctionnalité sur le menu Home, c'est-à-dire par exemple le BPM simplement avec le knob Select ... Il faudrait trouver un arrangement en fait pour que sur le menu Home il y ait quand
  même un BPM accessible facilement et rapidement ... pour un nouvel utilisateur c'est pas forcément bien"). It ends, for HOME alone, "SELECT the tabs on every page": on its five tabs
  SELECT is the tempo (main.c `enc_one`), SEL + SELECT the tempo anywhere, HOME held + SELECT the tabs both ways (their rule of 4 Dec 2026, kept; it ends, on the CUSTOMs too, that of 19 Dec: SELECT HOME's tabs, SEL + SELECT the BPM), REC + SELECT BREAK TIME. HOME again is the
  next of the five, as every button (was PERFORM, KICKS and back); held 0.4 s and let go, PERFORM. What HOME had and lost with the one row of tabs is so back: tempo, tabs by HOME
  held. TABS / THE TEMPO: SEL + SELECT (`tabs_say`) is out. Scenarios homeflip, hometabs, doors, sellock, whatsnew.
- **What every page has** (24 Dec 2026, the next LOAF BREAKER, step S1d; FLEXOR: "Select pour les onglets du haut, Algorithme pour les onglets du bas, c'est un
  truc que j'aime bien, donc si on pouvait garder ce genre de navigation et un truc logique et uniforme partout, ce serait bien"). One row of tabs a button, no second page,
  nothing behind a long press (LFO held with K1-K4 stays: LEVELS from anywhere).
  - *The three wheels* are one table, main.c `enc_one`, and nothing else reads them: SELECT the tabs (SEL the tempo, `tempo_turn`; REC BREAK TIME); ALGORITHM the row under
    them, page.c `pg_algo` (SEL the break; REC the BRK SEQ pattern); PRESETS a ready one or the pattern, `pg_presets` (SEL the kick, REC the pattern; on EDIT's KICK but its FX,
    where PRESETS alone is the kick, `kick_wheel`: the other way round). A detent a step, round, both ways, none lost.
  - *The lower row* is one drawing, `pg_chips()` (y 174..188), for every line of ROW[] with two parts or more (`pg_parts`, `pg_low`); a page never draws it, its picture ends at
    `pg_end()`. Where a line has none, ALGORITHM is the break; on FX's four effects, SETUP and SCREEN, nothing.
  - *A page's button again*: `pg_button()`, its next tab; HOME PERFORM and KICKS (300 ms guard, home.c); EDIT the round KICK, drums, BREAK, each on its tab; SEL + EDIT the BREAK and back.
  - *The header*: `page_say()` gives it, 3.5 s, the printed name and the tab, then the part's sentence (ui/words.c), by `head_say(a, b, ms)`: two texts of the flash, nothing
    copied. Any key, button or knob gives the live header back (`head_off`); a build's progress stays.
  - *The cards*: `foot_card` and, on EDIT, `page_cards` (`big_card`). An empty name draws nothing and its knob turns nothing.
  - **A knob turns** (25 Dec 2026, FLEXOR, after playing TEST 3: "les paramètres grisés, je suis pas sûr que ce soit une bonne idée, parce que même si ça ne sert à rien de les bouger, si les
    paramètres de base ne sont pas activés, je pense que ce serait quand même mieux de pouvoir y toucher. Voilà, de pouvoir les bouger. J'aime pas trop le délire des paramètres grisés. Après,
    s'il y a des paramètres qui sont pas disponibles parce qu'il y a un sub qui fonctionne pas avec et tout, pourquoi pas, ça peut être intéressant. Mais il y a des cas où c'est pas
    pertinent."). It takes the place of TEST 1 to 3's "a card that waits is dimmed, turned, nothing moves". Three rules, for every page and every hand:
    1. *A card is lit, and its value moves, is shown and is saved*, whatever else is off or at 0. **A turn switches nothing on or off by itself**: a stage's black key, an FX slot, KICK KEYS, CHAOS, BRK
       SEQ stay as the hand left them; one gets a thing ready in silence, then switches it on.
    2. *What isn't heard says so while it turns*, and hides nothing: the header's two small lines (`head_say`), the knob and its value, then why, for 1.5 s after the last detent, then the live header:
       `GAIN  +2` / `NOT HEARD: OFF BY THE DST KEY`. IS OFF where the card in question reads OFF, IS AT 0 where it reads 0 % or 0 DB. Never the foot's line: it covers the four cards. What isn't heard
       isn't auditioned either (EDIT's kick once the hand rests, LAY_HEAR).
    3. *Grey, and unmoved, only where nothing can move*: something else decides in its place, or nothing there holds a value. `foot_say` says which, 1.5 s. All of them: the fall's DROP, TIME,
       CURVE under an 808 PUNCH at DEPTH 100 %; the PUNCH's and the GRIT's PITCH in MODE CLEAN; FILL's LENGTH and LANDS with a SHUFFLE (the SHR key held too); BRK SEQ on THE BREAK (but the FX row's
       EFFECT); ROTATE on a row with no step (BRK SEQ, PATTERN, KICK KEYS); KICK KEYS' BASE and 1/8T; LATCH on CHAIN; DROP's BREAK under STUTTER; the BPM while a clock comes in; KEYS' FUNCTION on a ready
       layout while YOURS is the player's; the CUSTOMs' SYSTEM: ON / OFF of the VOICE.
  - *How* (common.c, page.c): a door's `wait()` gives the reason; given through **`nh()`** it is only a hint, known by its pointer (`nh_is(w)`: ask at once, before anything else calls `nh`), any other text is a
    refusal. `page_why(k)` is what the door says, `page_wait(k)` the refusals alone (what dims a card: main.c `fc_see`), `page_turn` turns, then asks again and says the hint (`nh_say`), so what the turn
    itself put right says nothing. In a door what decides in its place comes first, then what keeps it from being heard. The hands that pass by elsewhere: a black key held whose knob is a page's card (held.c
    `bk_card`, `on_page`: its refusal and its hint), the Studio (studio.c, by `on_page`). The texts are words.c's (NOT_HEARD, `NH_*`; the lines marked (NH) serve a picture or the foot too), measured
    behind NOT HEARD: by tools/words_check.py (212 px).
  - *A new page*: write its `wait()` with those rules; then `turnall LINE` in a scenario (page.c, host): every card of that line turned both ways in the state the FM-1 is in, and put back. A fall: a card that
    neither moves nor refuses, a refused one that moves, a hint the header doesn't say or that is wider than it, and, for the KICK, a card that says NOT HEARD and is heard (kickpage.c `kp_ear`: two hits by the
    render's own voice, sample for sample). `turnall LINE N`: N refused, no more; `turnall LINE e` prints the KICK's cards that change nothing to the ear and say nothing: that is how MORPH's reason, and the WAVE
    heard through STACK's attack, were found. `nh K2 WORDS|-` a card's hint, `waits K2 WORDS|-` its refusal, `ear keep | same WHAT | other WHAT`. Scenarios **turnfree** (every page, twelve states), kickwait,
    stageoff, fxeasy, fxwake, breakmix, mixtabs, chaoswhere, brkcore, thebreak, gapkeep, chainwheel, kickspause.
  - *A black key held* shows its picture again (25 Dec 2026, VERSION 8, FLEXOR: "On a perdu en chemin les effets visuels des touches noires"). S5 had taken them out on 24 Dec for 3,448 B
    (LAY_NO_HPIC, gone) and nobody had asked FLEXOR: a picture is a function too, none leaves without their yes. pads.c `pad_pic` says which keys have one: R8 R16 R32 (but ROLL VIEW's WAVE), REV FRZ HLF
    VNL GAT RND FLT DUB, KBR, ARP, BMX (the BLACK, 27 Dec 2026: ARP's second sixteen and TRK too, one drawing for all, `fx_bar`, keys.md); the others were a name alone on black in 0.9.138, so the page stays (main.c `foot_pad_hidden`), as it does on ARP, KEYS, whichever is held: the key pressed is the one
    picked and the page says which. The picture (`draw_pic_band`, 240 x 104; `draw_fx_key` the three that are no PAD_*: with them in its switch the build's stack check couldn't read the table's end) is in the middle
    of the rows the page has (`fx_top`, from pg_top to `pic_end`), those rows cleared when it comes and goes. While it is up the page draws nothing under it (`blkdraws`). ROLL VIEW is GLO, SCREEN's
    ALGORITHM (`gl_algo`), two boxes under the eight effects, on both builds: ROLL (0; 1, COLOR's, reads as it) or PAGE (2, WAVE until then): FLEXOR's own save has 2, so their rolls leave the page.
    Scenarios keypics, rollview, heldpage, bkflicker.
    The BLACK (`LB_VIS`, 27 Dec 2026, FLEXOR: "rajouter des visuels sur les effets de touche noires quand c'est pertinent"): SPL CHS BSQ SHR BTM, X2 X4 TRI AIR and ARP's first sixteen have one too, GAT RND KBR are made again
    in the same look (keys.md, *Every black key that has something to show*). A switch or a played key waits 300 ms (`vis_of`): a tap never flashes a picture over the page, nor the page over a held key's picture. Scenario keypics2.
  - *A held key's wave is PERFORM's* (25 Dec 2026, VERSION 8, FLEXOR: "Les waveform grisées doivent être dans le même format que la waveform du mode perform"): nothing grey in R8 R16 R32, REV, FRZ, HLF,
    DUB, nor in a white key held (keys.c `draw_key_band`). One function draws a column, common.c `wave_full` (the peak its height, the bands its colour, WAVES' style), PERFORM's `cdj_picture` with it. The
    break in the scope's own columns, 15 a 16th, is app.c `wave_f` (480 x 4, 1,920 B of the pool), measured in `wave_step`'s first pass; pads.c `fx_wcol` draws one, `fx_cpx` columns a pixel (ZOOM), `fx_cms`
    columns a millisecond at the tempo (REV and HLF run as fast as they are heard). A roll's hits are as wide as its RATE is long, the one playing over a white bar; FREEZE's and a white key's loop repeats,
    the one playing framed, the playhead in it (a loop wider than the screen a screen at a time; ONE SHOT once); DUB's echoes as far apart as TIME says. Words over a wave are on black (`fx_label`). The Studio has no card for it (it has none for a wheel). SYNC's METER and SETUP's KICK EQ stay out: nothing left to turn,
    their assignments cut by the merge: every card of the fifty-three pages and parts was turned both ways to find them. A card that turns nothing is a lie (rule 1): look for it when a page changes.
  - *SEL's card, REC's* (`draw_help`, `ui.help` 1, 2): a tap, up in 400 ms alone, opens it once no second tap can come; the same button closes it, anything else closes it and does its
    job. Pressing one lets go of the other's card to come (`sel_card`, `rm_card`: 24 Dec 2026, SEL's opened over REC's strip). A hand that holds one plays: no card. Held longer, no card at the end.
    SEL + REC, ARP, FX, HOME on a page of ROW[] take the click before them with them (`pg_sel`, 25 Dec 2026: SEL tapped, then SEL + ARP, and the card opened over the kick just copied).
    A page with nothing to copy or to clear says so: COPY, CLEAR: NOTHING HERE (it was silent).
    Its line of ARP is what the press will do (25 Dec 2026, main.c `sel_paste`): COPY THIS KICK, PASTE ON THIS KICK while another kick's copy waits (a drum, a drop, a BRK SEQ pattern
    the same). It said COPY both times, and the press wrote over the one in hand, which nothing brings back. A bar, a KICK KEYS' bank: SEL + SAVE does, so their line stays COPY.
    Its page's own two lines: `sel_own()`. THE BREAK, THE KICK beside KEYS stand while the layout is FLEXOR's, until S5's LAYOUT reads LOAF.
  - *REC* is one rule for everybody (REC MODE is gone, `rec_bk()` always 1, the bit saved is left as it is): keys.md.
  - *SEL + FX off FX's page*: `fx_mute`, a byte in RAM, in app.c `fx_apply` where the wet goes to the chain, never `set.fx.wet`, which AUTO SAVE would keep at 0; FX blinks; the fader
    turned ends it; never on at a power-on. SEL locked, FX opens its page: a layer locked to play with one hand never mutes the set.
  - *A PLAY without a sound* says why, once a PLAY: `play_why()` (SPEAKER IS OFF: LFO, MASTER, where the knob is until S5 moves it to GLO, SETUP: `MU_SPK` moves with it; only when nothing else can be heard; MASTER IS AT ZERO; BREAK AND KICK ARE AT 0: LFO).
  - (Out since 26 Dec 2026, VERSION 18: the entry on top.) *What is turned is heard* (public alone, `LAY_HEAR`): stopped, on EDIT's KICK or a drum, 140 ms after a knob rests, once; the level's knobs too; never while playing, never from the Studio's hand.
  - Switches in app/lb_layout.h: LAY_NO_PG2, LAY_SEL_TABS, LAY_REC1, LAY_REC_TAP (0 on the CUSTOMs), LAY_NO_HOLD, LAY_HEAR (0 there), LAY_MO_TAB.
  - Scenarios: **stage** (rule 8 on the thirty-eight tabs: what ALGORITHM moved is what the lower row, the row or the line lit says; round, both ways, ten detents), stagekick (the same, the KICK's
    seventeen parts: waits for S2), recrule, headsay, fxmute, heldpage, heard, homeflip, editround, oldsave (midi-saves.md). Probes `chip` `chips` (the lower row as last drawn), `prow` `ppart` `prows`,
    `title` `footsay` `ptop` `pend`, `fxmute`, `heard`, `blkdraws`, `shown`, `lb_NAME` (a button's light) and `ln_NAME` (how often it changed since asked: a blink); commands `pg TAB [part]`, `at TAB [part]`, `cards` (each knob
    without a card turns nothing), `texts` then `expect_text` / `expect_no_text`, `sum keep` / `sum same WHAT` (not a byte of what is saved moved), `pix keep` / `pix same` / `pix other` / `pix lit`.
- **Where the code is** (24 Dec 2026, the next LOAF BREAKER: ui/main.c, 8,480 lines, and ui/track.c, 3,316, cut into files a hand can hold;
  the older notes say main.c or track.c of what is now elsewhere). Each file is included at the place its code left, so it sees what is above
  it there. Out of main.c: `home.c` (HOME's four knobs: `home_turn`, `home_value`), `scene.c` (what a pattern and a drop bring: `build_on` ..
  `scene_poll`, `drop_kick_target`, `kick_pick_at_drop`, `drop_ppick*`, `pbp_poll`, `break_ask`), `kkeys.c` (HOME's KICKS: `drum_hear_key`, `k16_*`, `kk_take`,
  `kick_keys_poll`), `held.c` (a key held: `held_press`, `held_turn`, `held_foot`, `bk_more*`, `bk_kick_knob`, `bk_k2`, `kil_link_poll`), `studio.c` (the site's pages
  over SysEx: `cu_*`, `ed_*`, `edx_*`, `kit_*`, `app_sysex`), `host.c` (the simulator's: `app_host_cmd`, `app_expect`). Out of track.c: `reset.c` (`RST_*`, `wipe_*`, `reset_do`, `kick_fresh`,
  `reset_all`, `draw_lobotomy`), `selk.c` (the knob functions: `SK_*`, `sk_*`, `selk_*`, the styles), `motion.c` (`mo_*`, `ms_*`), `assign.c` (`as_*`, `hk_*`, `draw_list`).
  `mix_turn` and `lvl_step` are in mixer.c. A move is proved by `tools/img_same.py OLD NEW`: the FM-1's image the same but for the build's number.
- **The simulator starts as the FM-1 does** (24 Dec 2026). It walked HOME, SEQ, ENV, GLO and ARP in one round, opened SEQ on a grid no tab
  has, and had REC MODE CLASSIC: 152 of the 242 scenarios stood on a machine nobody owns. Now its buttons, its tabs, SEQ on BAR and REC MODE
  BLACK KEYS (FLEXOR LAYOUT's, `flexor_lay_fix`) are the FM-1's, a restart (`reboot`, `power`, `crash`) opens HOME (`app_host_reboot` forgets
  `ui`; the other statics stay, unlike a real power-on), and a new FM-1 has nothing to be told (`set2.news` NEWS_SAID in app_init when fresh, and
  after RESET ALL: without it the first press of every scenario, and of every new owner, went to WHAT'S NEW). What a scenario needs otherwise it
  asks for, by a command of ui/host.c: `go TAB` (PERFORM KICKS SPLIT BRK_SEQ CHAOS, PATTERN BAR KICK_KEYS, DROP CHAIN BRK_CHAIN, LEVELS BRK_MIX
  DUCK CROSS MASTER, MIDI SETUP DISPLAY SCREEN_FX SCREEN_SET LIGHTS RESET, ARP BLACK SEL_BLACK REC_BLK REC_K ASSIGN HOME_K4 MOTION M_SET), `go K2`
  (SEQ on that row: BRK1 BRK2, K S H C 1-4), `recmode 0` (REC records), `news 0` (WHAT'S NEW unseen, in the save too). `go` is for a scenario about
  what is on a tab; one about the way there presses the buttons. A probe that nothing sets in the build is now a FAIL that says so (it answered
  what the stack held).
- **What a new FM-1 has in it is ui/factory.c's; the defaults are 0.9.138's and never change again** (24 Dec 2026). `settings_defaults`,
  `bk_defaults`, `set2_defaults`, `kx2_defaults`, `brk_fx_defaults` and the drums' first four presets are what a shorter, older save is completed
  with, and what the simulator starts from: a new function's default for a new owner is never written there, or somebody's old save plays
  otherwise. Over them, on a new FM-1 (neither settings nor patterns ever saved: `fact_new`) and after RESET, EVERYTHING, `fact_all()` writes a new owner's:
  `fact_drums` (KIT 1-10), `fact_mix` (DRIVE, CRUNCH, EQ, COMP in the four slots, all off; RESET's FX CHAIN calls it too), `fact_keys` (FLEXOR
  LAYOUT), `fact_scenes` and `fact_chains` (the ready patterns, the two chains; an argument for "the empty ones only"), `fact_rest` (no mode, the hints from
  the first one: `set.tut` 0x80), `fact_kicks` (KICK 1-20 and the one playing, a kick each by `fact_kick`: kick-sound.md's last lines), and one empty for now, `fact_drops`. They write what is saved and apply nothing: `app_init` calls them after
  the last loader (before, P2-P8 were gone the first time another group was opened), `reset_all` after the four groups are saved empty. The simulator
  has it with the environment's LOAF_FRESH=1 alone (`FACT_RUN`), and after RESET, EVERYTHING always: the scenarios stand on 0.9.138's defaults, and what a new
  owner finds can change without moving one of them. Proved on the first SAVE of a new simulator: byte for byte 0.9.138's, but the save's own mark, REC
  MODE BLACK KEYS (the FM-1's own start) and WHAT'S NEW seen. The drums' presets are hundredths divided by 100, not times 0.01, for that reason: the last bit.
  Scenario fresh (LOAF_FRESH=1: a power-on, then a RESET). RESET, EVERYTHING over FLEXOR's save of 23 Dec, then SAVE, against a new FM-1's first SAVE
  (24 Dec 2026, evening): the same byte for byte, but the save's own mark and an effect's last settings nobody reads (`fx_ok` 0). It wasn't: KICK KEYS kept
  its mode, its bank, its four banks, key 16's own and its LATCH, KICK 15 its SYNTH (0.9.137's and 0.9.138's `reset_all` too), and FLEXOR LAYOUT's two ARP
  keys (5 RISE, 9 CHOP), the layout a RESET gives here, both played the ARP page's. Now `kx2.rsv` is cleared whole, `kkb_tag` with it (the banks made again from BASE), `kmem_extra` clears a
  memory's SYNTH itself, and `flexor_lay_fix` runs after `fact_all`. A new saved byte that RESET should clear: do that comparison again, not a list.
- Menus (9 Nov 2026, 0.177): ENV is the song (TRACKS, PLAY, DROP, BUILD); RESET is GLO's sixth part (`RST_ON`, ENV's
  reset code in track.c); the knobs' functions are EDIT KICK › KNOBS only. SYSTEM › SETUP K3 MODE (`set.novice`): BEGINNER keeps
  the essentials, as FLEXOR chose them on a checklist (0.229; https://claude.ai/artifact/75VV4U2fH5iouT8789feZN, its
  store `choix/beginner`): the KICK three pages on OUT's part (`kick_easy`, `KEASY[]`, `keasy_pg`: KICK, SHAPE, MIX; the foot's tabs, the
  header's KICK SN HH CP with SELECT round them, 0.230), the
  drums PRESET / FX / LEVEL / DECAY, SEQ as EXPERT's but the break's two halves always on top (0.233), no step menu, no GROOVE in its lanes' round (0.231) and K4 LENGTH the kick's alone (16/32/64, a drum
  lane 16; BEGINNER turned on sets every drum 32 (0.9.32, FLEXOR; the kicks 16 in 0.246-0.9.31), `novice_lengths`; a new pattern's every drum 32 too, whatever the mode, `PAT_ALL32`), the FX chain two slots (`fx_nslots`, the others
  muted in `fx_apply`) and a short list (`FX_EASY`) then MAGIC EQ, MAGIC MBC; SONG whole since 0.9.22 (FLEXOR; `trk_knob_ok` always 1), `glo_knob_ok`, the
  held white keys (no knobs), the black keys' knobs as EXPERT's (0.232); blank knobs say EXPERT MODE (`easy_no`; the DST and SUB keys' restriction gone in 0.244); `KP_ADV` no
  longer reached. Gone in 0.229: the FX scenes, SEQ's BEAT presets, MB KICK and MB OTT. A new FM-1 asks its mode
  (tutor.c `TUT_ASK`, set.tut 0xFD; the simulator with LOAF_ASK=1), and so does RESET ALL, as a first start (0.236:
  after its screen, `ui` cleared and `app_ui_init`: the start screen, then the question). The host simulator starts EXPERT (scenarios, the
  manual's screens), the FM-1 and the web emulator BEGINNER. The manual opens with "Start in five minutes" (the hub card's `cheat` link).
- Screen and knobs (0.178): the screen's rows are remembered as hashes (`rows_send` in common.c): a full-width strip
  sends only its changed rows. Anything drawing on the screen other than through `cv_blit` must forget its rows
  (`rows_forget`; `lcd_fill` is wrapped). `changed()` applies once a pass (`apply_flush`); a kick-only or FX-only change
  uses `changed_kick()` / `changed_fx()`. Every encoder detent is its own step (0.9.83, FLEXOR: "tous les inputs des potards ne
  sont pas pris"): input()'s loop calls main.c `enc_one(k, ±1)` once a detent (the FM-1's counts are raw, no speed in
  them), so a handler using the turn's sign alone (the tabs, parts, lists) loses none that came in while a page drew;
  write new handlers for d = ±1 or linear in d. Scenario encfast. The KICK menu's and the drums' pictures (0.9.83, FLEXOR: "optimiser tout ça à
  tout prix"; callgrind: kick_rgb was 79 % of the KICK page's frames, ~17 M instructions a change) are worked out a
  slice at a time: dsp kick_pic_start / kick_pic_step, perc_pic_*, ui kv_poll / pw_poll each frame (KV_BUDGET_MS 3),
  into kv_rgb_n / kv_px_n / kv_wave_n (pool), copied over the picture shown when whole; one at a time, the next begun
  when the kick changed meanwhile; none while not shown (PRE EQ, SUB SPLIT: in frequency). On the host plat_ms stands
  still in a frame: a picture is whole in one, as before. Never put a whole render back in a frame. SYSTEM › MIDI K3 METER (EXPERT only, 0.213) shows CPU / IMG / FR on the device. CI's 30-minute
  random soak (`tools/soak.py`, seed = run number) at every release is off since 16 Nov 2026 (FLEXOR: "pas besoin des soak test, juste publie"; loaf.yml `if: false`).
- **Framing, every time** (15 Dec 2026, FLEXOR: "que tout soit bien cadré ... une erreur qui ne se reproduise pas ...
  que tu vérifies systématiquement ... ça fait partie de l'esthétique du firmware"): a text in a box is drawn with
  common.c `text_in(x, y, w, h, s, colour, big, left)` (the font by tier: big 2 FONT_B, then XS, then T, up to 2 px
  tighter a letter; centred on its own letters, `text_ink`, or 2 px in with left) or `text_fit(font, ...)` (the font
  given), never cv_text at a guessed offset. tools/layout_check.sh (CI, after the scenarios; ./build.sh --host first):
  the host's checker (common.c lc_*, LOAF_LAYOUT=file, LOAF_LAYOUT_CROPS=dir for crops) looks at every text of every
  scenario in the strip it goes out in: TOUCH (a side at 0 px from an edge), VCENTER (2 px or more off), HCENTER (3 px
  or more, not for text_in's left), CLIP; tests/layout_ok.txt the cases on purpose (labels over pictures: KIND
  @function, KIND "TEXT"), LC_LOOSE round a mark in a cell too small to frame (BRK SEQ's FX letters). Run it after any
  change to a page; fix what it prints, never add a box's text to layout_ok.txt. Shots for FLEXOR: look at them too.
  A value that is no number (a save damaged in its bytes, or another firmware's; 25 Dec 2026): `pct_text` says 0%, `hz_text` 0HZ, a card's
  bar (`card_bar`) is empty, and a table it would point into (`note_name`) is asked after a check. Scenario oldsave, run under the sanitizers.
- **The page buttons' two pages** (18 Dec 2026, FLEXOR: "quand je reclique dessus, ça va pas m'envoyer sur Home, ça va
  m'envoyer sur le deuxième onglet ... la deuxième page du séquenceur, ce sera la page avec split plus, chaos ... pour
  les gens qui utilisaient déjà le firmware avant, comment faire pour qu'ils comprennent"; "Construis les pages"):
  EXPERT, SEQ / ENV / LFO / GLO / ARP pressed again on their domain open its other page, on the tab it was left on
  (main.c `pb_*`: PB_HOME .. PB_ARP, `pb_dom`, `pb_tab` (SEQ's codes: pat_tab_pos 0..4, 10 + home_pos), `pb_side`,
  `pb_list`, `pb_go`, `pb_note` each frame into `pb_last`, `pb_flip`, `pb_open` from another domain, page 1); SELECT the
  page's own tabs (`pb_turn`); tabs drawn by page (`pb_tabs`, `tabs_r` 222) with `pb_mark` 1/2 or 2/2 at the right.
  The mark a white box, black letters, PB_MX 216 to the right (FLEXOR, the same day: "on ne voit pas bien le 1/2 ou 2/2"). HOME (the same day, FLEXOR: "dans home en mode expert, laisser le split, Gen et le BRK SEQ après perform et Kick, et
  ensuite avec un double clic avoir derrière Split+, Chaos+, et SHRED"; GEN .. BRK SEQ were SEQ's page 2 in test88
  only): PERFORM KICKS SPLIT GEN BRK SEQ DISPLAY / SPL+ CHAOS CHS+ SHRED (PB_HOME, pb_list's HO[] codes 0 8 2 1 7 9 / 3 4
  5 6, `home_pg` the second page), HOME alone or HOME held + SELECT the page's next tab (pb_turn), HOME held `HM_HOLD_MS`
  400 the other page (the same day, FLEXOR: "double-cliquer et aller sur la page d'après sans faire exprès, ça se fait
  très facilement ... rester appuyé sur Home pour aller sur la deuxième page"; a double click in test88 only; main.c's
  CDJ block, cdj_skip: not after HOME + SELECT / PLAY; from another page PERFORM, held on page 2; the view HOME held
  flipped is DISPLAY's K1 there, BEGINNER as before), DISPLAY code 9: PG_HSET with `ui.hdisp`
  (home_go; global_part clears it; `home_here`; the LIVE domain, the HOME light, SELECT the tempo, GLO SYSTEM's MIDI),
  SELECT the tempo, BRK SEQ's the bar; the LIVE domain, the HOME light. SEQ P1+BP1 BAR LANE FULL STEP
  GROOVE / KICK KEYS (below); ENV DROP BUILD BUILD BRK DROP BANK / TRACKS PLAY
  CHAIN BRK CHAIN (opens on page 1; CUSTOM's page 2 CHAIN BRK CHAIN); LFO 0-3 / 4-6; GLO MIDI SETUP LIGHTS RESET /
  DISPLAY SCREEN FX SCREEN SET (GLO still confirms RESET); ARP 0 1 2 7 8 / 3 4 5 6 (CUSTOM: ASSIGN HOME K4). FX again
  HOME, EDIT as before. `pb_split` (not BEGINNER, the TUTORIAL, the VST) draws by page and changes the buttons and SELECT (in the simulator too
  since 24 Dec 2026: below). WHAT'S
  NEW (main.c `news_up` / `news_draw` / `news_done`): once in EXPERT after the update, set2.news (appended, NEWS_V 2 since HOME's two pages; a
  first start's mode question sets it, tutor.c ask_pick), any press lets it go (written at once stopped: klab_save).
  Probes pbs (domain x 10 + page), news; scenario homepages. The manual's §3 "What moved". The Studio follows the FM-1
  by its page buttons and SELECT: a tab on the other page may not be reached from it yet (to check). Image 566,712 B.
- Domains (10 Nov 2026, 0.201; 0.200 is the layout before, FLEXOR may want it back): the header and the tabs name the
  domain (`DOM[]`, `dom_name()` in main.c): LIVE, SOUNDS, PATTERN, SONG, MIX, EFFECTS, SYSTEM. SOUNDS' sources: KICK,
  DRUMS (einst 1-3), BREAK (PG_GLOBAL `GP_BREAK`, GLO's old PITCH code, K4 LEVEL); SEL + EDIT the
  next; EDIT again: the KICK's sections only (0.227, FLEXOR: the 0.226 round to the drums taken back), a drum's the next drum. PATTERN's GROOVE is PG_GLOBAL `GP_FILL` (SWING alone since 0.244: FILL gone), reached from SEQ's ALGORITHM and SEL + ARP;
  ARP itself is the OVERLAY page again (0.244, FLEXOR: ovl.c, PG_OVL; its 16 effects since 0.9.55, FLEXOR: DIVE RISE RADIO CRUSH LO-FI DIST RING CHOP GATE DUCK PAN BOOM JET, then KICK X2 X4 TRI (OV_KX2..: the render's `kick_ovl`, as the black keys; no sound in dsp/ovl.c), WAH WOBBLE REESE gone; an older save remapped by app.c `ovl_order_fix` (bk[23] ARPR_TAG 0x7D, 0x7C the order before); 0.9.27: its effect touched last is the ARP key's, `ovl_last` = set.ovl_pad & 15, and its keys of the effects on lit);
  LEDs light EDIT / SEQ for those two. EXPERT's SEQ (0.234): BREAK above the first lane (`ui.seq_brk`, `SEQ_BRK`), K4
  the break's rows shown (`brk_view()`, settings' `brkv`: the old mel_ver byte, tagged 0xB0, since settings_t is at
  3840 bytes: no field can be appended any more without a new magic or freeing one; `rsv2`'s 8 bytes hold the ARP keys since 0.9.45). SYSTEM's parts `GLO_ORD` (MIDI, SETUP, SETTINGS, EFFECTS, FX SET, LIGHTS, RESET; their tabs narrower, `tab_glo`, so the seven fit); RESET ALL is
  RESET's last item, EVERYTHING. RESET (0.239, FLEXOR): K4 picks, K2 five clicks, then GLO within 5 s (`ui.rst_ask`,
  `rst_confirm`); ALGORITHM (and SELECT, 0.9.2) there goes to SYSTEM's parts. MIX's second part is SENDS (FX, DRUMS, K3 DUCKS since 0.9.64 (FLEXOR: BREAK / PERC / BOTH, `set.duck_what` 0 / 2 / 1, DYNAMICS' K4 and the knob function DUCK's K4 the same; PERC the drums alone, the break untouched); nothing in 0.9.51-0.9.63 (VINYL BREAK's THRU there in a 0.9.54 TEST: FLEXOR took it back; VINYL's THRU stays its K1 held) (0.9.29-0.9.50 the ARP's THRU for all; now each ARP effect its own, the OVERLAY page's K2: app.c `arp_route` / `arp_route_set`, bk[19..22] two bits an effect, bk[23] ARPR_TAG, untagged the old ovl_pad bits 6-7 for all; the render's `ovl_process(..., mask)` three passes: the break's, the kick's, the whole mix's),  K4 ROLL, the three rolls' THRU BREAK KICK BOTH, `roll_thru_turn`, set.pads.rsv[0], 0.9.40, FLEXOR: the rolls' K2 is HOME's break filter, to roll and filter at once; LEVELS' K4 too until 0.9.30. Its BREAK / KICK route the kick around the chain: the limiter then after it joins, `brk_fx_late_limit` + `brk_fx_add_dry`, 0.9.31, FLEXOR: it sounded fatter, unlimited).
- Tab names (18 Nov 2026, 0.9.68, FLEXOR, on https://claude.ai/artifact/PDp6N5gHaMuANxmqZaihad, store `choix/menus`; "on touche pas au menu des kicks": the KICK menu's names stay): what these notes (and the code) call OVERLAY, SEQ's SETTINGS, SONG's BREAK and DROPS, MIX's SENDS and DYN, SYSTEM's SETTINGS (GLO_HSET), EFFECTS and FX SET, a drum's MORE, the screen and the docs call ARP, GROOVE, BUILD BRK, DROP BANK, ROUTING, DYNAMICS, DISPLAY, SCREEN FX, SCREEN SET, SPACE (main.c DOM, GPART, tab_glo (pad 1 now, the seven fit), draw_tabs (SONG's tabs pad 3 gap 2 since 0.9.69, DROP BANK in full), page_say (ARP's first tab: EFFECTS in the header, 0.9.69); track.c TPART; perc.c PPAGE_NAME). FLEXOR wants other pages' tabs reorganized later; the FILTERS page (MIX: break and drum filter kinds, resonance, KICK SWITCH) stored on that page, not confirmed yet.
- The tabs the screen's width (29 Nov 2026, FLEXOR: "ajuster les onglets en haut pour qu'ils prennent toute la place de
  gauche a droite de l'écran (hors edit) et peut-être optimiser certains noms d'onglets"): main.c `tabs_row` (the row
  from x to TABS_R 238, the room shared out as the tabs' padding, gap 2 or 1; the longer names when they fit with 2 px a
  side) on LIVE, SYSTEM (`glo_tabs`), ARP (`OPAGE_LONG`: BLACK, SEL BLACK, HOME K4 in full without the REC tabs), SONG,
  MIX and PATTERN; the KICK and drums' tabs (EDIT) and the FX page's slots as before.
- PRESETS as a key (30 Nov 2026, FLEXOR: "j'aimerais que PRESETS soit en blanc ou plus visible car là on dirait juste
  qu'il est marqué presets core"; "fais pareil pour les K1 K2 K3 etc"): common.c `cv_text_pr` (`#define cv_text
  cv_text_pr` for the UI after it), `key_tok`: in any text the words PRESETS (before a space, : or the end) and K1-K4
  (before a space or :), at its start or after a space, ( or , are drawn black on white within their own letters'
  room (FLEXOR: "priorité à ce que le reste ne soit pas dénaturé ou tronqué": the words keep their places as plain
  text, nothing over their neighbours) and as high as their lit rows a pixel round them (the font's FONT_TRIM boxes: gd[1] top, gd[2]
  rows; FLEXOR: "toutes les directions et surtout le bas et le haut"), never past the line ("HOME K4", a tab, and "K1-K4", a range, stay plain). New page words: write "K2 ..." or
  "PRESETS: ..." and the key comes with it. ALGORITHM the same since 19 Dec 2026 (FLEXOR: "que l'algorithme soit
  surligné en blanc comme preset, vu que c'est un knob"; common.c key_tok's KT_W, before a space, : or the end; +28 B: image 573,224 B, the
  CUSTOM BLACK 581,532 B, 32 B under the slot). What follows a boxed word is 2 px further right since 25 Dec 2026 (TEST 3): the box hid half of the colon in
  PRESETS: BREAKCORE and touched PUTS AN EFFECT HERE (cv_text_pr, LC_MORE for the layout check; scenario chaosyours, two expect_lum).
- HOME + SELECT, SEL + SELECT (4 Dec 2026, FLEXOR: "home + select pour naviguer dans les onglets de home. remplace sel +
  select (drum filter) par sel + select = bpm n'importe où"; HOME's SELECT stays the tempo, "le BPM c'est important"):
  main.c enc_one, HOME held + SELECT HOME's tabs both ways (home_next; ui.home_combo and cdj_skip: its release no next
  tab, no SLICES view; held from another page, PERFORM at once then the same), SEL + SELECT `tempo_turn` on any page
  (SELECT on HOME the same function); DRUM FLT HOME's K3 and a knob function. Probe hblocks; scenarios hometabs,
  sellock, trkflt (kill, drumflt by K3).
- The ergonomics' seven points (4 Dec 2026, FLEXOR, on his page https://claude.ai/artifact/21jTtfdQRRJueiD5rUtauQ and
  its questions): SEL + PRESETS the kick on every page but the KICK menu (PRESETS the kick there, SEL + PRESETS the
  pattern; KNOBS / ASSIGN / K SET / FX1 / FX2 the kick as before); SEL + ALGORITHM the break everywhere (main.c's
  sel_bt_page gone); REC + SELECT BREAK TIME from any page (hset_turn(3); REC + ALGORITHM's on 4 Dec only, then back to BRK SEQ's
  pattern, FLEXOR: "plus de raccourci qui me permet de changer de break pattern en live"); `BKF_BTM` last in BKF_* (a press NORMAL / the last other, `bt_last`; held K1 the
  three, bk_more; lit while not NORMAL; the K3 left-of-R8 scenarios one more); SYSTEM's ALGORITHM main.c `glo_algo`
  (MIDI CLOCK IN, SETUP SKIN, DISPLAY VIEW, SCREEN FX / SET the effect, LIGHTS GLOW, RESET what: K4); SHRED's PRESETS
  the MOVE (chaos_preset_turn); GROOVE's ALGORITHM and the page buttons pressed again kept, REC + PRESETS left free. Scenario btmkey; selcombo, reclayer, brkcore rewritten.
- BEGINNER reworked, the TUTORIAL shorter, BRK SEQ's grid in 32 (5 Dec 2026, FLEXOR: "enlève chaos+ et shred et rajoute
  break seq en mode presets ... plus d'options game changer au kick ... prends le temps de tester plus souvent le mode
  débutant"; then "enlève chaos en mode débutant", "mettre quand même sur le kick les EQ", "le graphique des eq pour la
  page eq et pour le pre eq", "refaire le tuto logiquement en évitant qu'il y ait trop d'étapes"): BEGINNER's HOME
  PERFORM GENERATOR BRK SEQ (main.c home_next skips 2-5 in BEGINNER and the TUTORIAL; HB[3]); BRK SEQ in BEGINNER its
  presets alone (global.c `pe_*`, `draw_pe`, PE_NAME: K1 / PRESETS OFF then the built-ins in the wheel's order, `pe_pos`,
  from OFF at once, playing at the bar's end through pl_next; K2 BRK FLT, K3 DRUM FLT, K4 PICK; the name large, K S H L
  drawn as they play; ALGORITHM the break, the white keys the slices: common.c slices_page, main.c); poly_value /
  poly_turn / pl_kname / chaos_preset_turn / draw_poly hand over in BEGINNER. The KICK's five pages (ui/kick.c KEASY,
  KE_PAGES 5): KICK SHAPE SCULPT (KE_PREL..KE_XSUB: kpx_value / kpx_turn / kpx_norm with ui.kpage set to KP_PREQ.. for
  the call, `ke_kpage`) EQ (KE_EQL..KE_EQLV: ps_* on KP_EQL.., `ke_ki`) MIX; `ke_fq`: SCULPT and EQ drawn in frequency
  (kpx_picture 0 / 1). Blank knobs: a white key held in BEGINNER leaves the knobs to the page (no blank cards); BREAK's
  PITCH (glo_knob_ok); the drums' lanes any LENGTH; common.c `easy_no(name)`: the knob's name, IN EXPERT: SETUP K3.
  Seven KICK pages since (5 Dec 2026, FLEXOR: "plus d'options pour le kick dans le mode débutant ... que ça reste
  relativement facile (drive, etc)"): KICK DIST SHAPE TONE SCULPT EQ MIX (`KEP_*`), DIST K1 SCREAM K2 D+ DRIVE K3 D+ TYPE
  K4 WRECK (its type; from OFF AMOUNT 50, MIX 100), TONE K1 TUNE K2 PUNCH K3 RUMBLE K4 REV BASS: `KE_SK` the knob
  function and its knob (selk_value / selk_turn / sk_norm: the EXPERT knob functions' own, their says and OFF's safety;
  WRECK wr_*); the tabs 33 px. Scenarios beginnertour (bt_dist, bt_tone: wrtype), novice (nv_dist, nv_tone).
  TUTORIAL 18 steps (tutor.c TUT[]: PLAY, slices, ALGORITHM, a black key, HOME twice to BRK SEQ (TC_BSQPG), K1 a preset
  (TC_BSQ), SEQ, two kicks, a snare, EDIT, K1, K2 DISTO, SELECT the SNARE, K1, FX + PRESETS (one step), SEL + ENV, SAVE,
  the end; playing all along: the kick and snare steps heard while playing, no key 1 / key 2; TC_PLAY's way back HOME;
  lesson BRK SEQ). BRK SEQ's grid (EXPERT, global.c poly_strip): two bars side by side (HX 19 / 131, 6 px a step, the beats
  2 apart), the window pl_dbar / 2 (bars 1-2, 3-4), the bar edited framed over the five lanes, the row underlined under
  it, a lane's bar past its own bars dim; poly_row_turn: the left bar's rows, the right's, MIX, the next window. Scenario
  beginnertour (every BEGINNER page, in CI); novice, beginner, seqbsq, poly, tutorial, tutaway updated.
- LOAF RAIN, named LOAF LORD on the screen and in the docs (26 Nov 2026, 0.9.87, FLEXOR: "une pluie de loaf lord pixélisés ... rebondir ... tomberont en bas de l'écran
  après leur premier rebond"): SYSTEM › SCREEN FX's eighth (`SFX_RAIN`, set.sfx_on bit 7: the byte is full, a ninth
  effect needs another byte; white key 8; the cards' help card gone for its card). common.c `LOAF_PX` (FLEXOR's choice C
  of five, "moins pixélisées": the VST's loaflord_face.png, its shadows lifted, the whole face to the chin (FLEXOR: "il manque un bout du bas de son visage"), its outline the photo's own, the dome over the slice (FLEXOR: "moins droits, comme sur le dessin original"; under the crust the right side the left's mirror, the dip under the cheek too, "exactement comme le coté gauche", "mirror aussi le renfoncement", a pixel lower: "un tout petit peu plus bas"), 32 x 32 at the screen's pixels, 4 bits a
  pixel: 0 none, 1..15 `LOAF_PAL` near black to bone; 512 B; 12 x 12 doubled in the first TEST), `rain[RAIN_N 8]` (RAM),
  `rain_put` in crt_blit before the other effects; main.c `rain_frame` (33 ms at most): AMOUNT / 25 a second, ON A KICK its chance a kick, AT THE DROP 1 +
  DROP / 20; 700 px/s², one bounce (0.6), then through the bottom; it returns the RG_* the loaves were and are in
  (`rain_mask`): RG_HEAD before draw_head, the rest after the rows' forgetting (never a whole resend). Probes rain
  rainhop; scenario loafrain. Image 580,720 B (844 B left), RAM 96,284.
- HOME (0.9.2, FLEXOR: the main page): PERFORM, GENERATOR (SETTINGS its third tab until 0.9.55; 0.9.56, FLEXOR: SYSTEM's part after SETUP, global.c `GLO_HSET` in GLO_ORD, PG_HSET still its page, SYSTEM's tabs drawn on it, no SYSTEM label so the six fit; the TUTORIAL's HOME lesson GENERATOR, PERFORM, HOME held twice: 30 steps) (PG_HSET, global.c hset_*: K1 VIEW `ui.blocks` kept in
  `bkeys.bk[BK_VIEW]`, K2 WAVE TYPE `wstyle`, K3 WAVE ZOOM `wzoom` (SETUP's K2 before), K4 BREAK TIME (MIDI's K4 before)).
  Navigation (0.9.2): on pages with tabs SELECT the top ones, ALGORITHM those below (EFFECTS: the slot / MAIN MORE MOD;
  SONG, MIX, SYSTEM, OVERLAY: their tabs; PATTERN: SELECT the lanes as ALGORITHM, 0.9.3); where those two move everywhere,
  the page's button again goes HOME (FX, ENV, LFO, GLO, ARP, SEQ (held: the clear, as before); not EDIT, not the kick's FX; GLO still confirms RESET and quits the TUTORIAL). The drums go AROUND the
  FX by default (`drums_chain` 0 in the defaults; a saved THRU stays). On HOME, SEL + PRESETS the kick (0.9.26, FLEXOR;
  elsewhere the pattern).
- TUTORIAL (0.211, FLEXOR: "a sober name"): ui/tutor.c (included before screen.c), TUT[] steps (lesson, condition TC_*,
  keys and buttons to blink, text), `set.tut` (appended: 0 off, 1..TUT_N the step, 0xFE done, 0xFD the mode asked (0.229); a new FM-1 asks,
  an older save not), the counters tut_* in common.c; the header draws the step (screen.c); SETUP K3 left of
  BEGINNER; GLO quits, SEL + GLO skips. 0.212 (FLEXOR): HOME first (on PERFORM already, HOME stays: tut_home_stay),
  OUT's K4 the built-in kicks (0.223: BEGINNER's KICK page, K1). 0.235: 23 steps in eight lessons (0.244: 25, the OVERLAY page; 0.246: 24, the ARP key's step gone, FLEXOR: not relevant; 0.252: 26, THE PATTERN before THE KICK, then the kick and the snare heard stopped on keys 1-4: `tut_heard`, a key after the last knob turn; 0.9.3: 31, lesson HOME after the break's: GENERATOR, SETTINGS, KNOB 1 the slices, PERFORM, HOME held, TC_HGEN..TC_HHOLD), BEGINNER as FLEXOR
  chose it (ALGORITHM a break, ARP + K1, K2 DISTO, EDIT to SHAPE and K3 TAIL, SELECT to the SNARE and its PRESET / FX,
  the FX page's PRESETS). 0.213: a step done waits 5 s (`TUT_WAIT`, the header counting) only where there is
  something to hear (TUT[].wait: slices, effects, kicks, DISTO, steps, the drop); a button step goes on at once. Off a step's page the header says the way back (0.248, `tut_away`); the page buttons a step doesn't ask for are held back (0.249, `tut_btn_ok`); the steps say KNOB 1, not K1. AUTO SAVE (0.250, FLEXOR): off while the tutorial runs, on at its end or quit; the first start's BEGINNER turns it on. Keep
  its steps true when a control they teach moves.
  The way out (18 Dec 2026, FLEXOR: "un moyen d'annuler le tutoriel ... un petit prompt qui apparaît au bon moment pour
  quitter le tutoriel et aller sur le mode débutant simple"): GLO asks (tutor.c `tut_glo`, QUIT THE TUTORIAL? GLO AGAIN:
  YES, TUT_GLO_MS 3 s, any other button lets it go), again: tut_quit (set.novice 1, BEGINNER MODE / TUTORIAL: SETUP K3)
  on PERFORM (home_back); a held-back button counts (`tut_stray`: FOLLOW THE STEP, from the second OR GLO: QUIT
  TUTORIAL); `tut_lost` (three held back, `tut_off_t` 8 s off the step's page, 90 s on one step): the header's second
  line LOST? GLO: QUIT THE TUTORIAL every other 2 s (`tut_lost_now`), GLO blinking. Scenario tutaway (tu_lost_a/b.png).
- Skins (0.237, FLEXOR's for 1.0): 24 in common.c (SKIN_NAME, SKIN_RGB; picked and named on the artifacts
  https://claude.ai/artifact/QpXSifxqofMdzMw1AM23yr, .../KuYXSJbwFsLJJUTTZRCUU6, .../PZo1tMVjmi2HcoLLJtY3tV), RED
  (SKIN_DEFAULT 10) to start; the third is AMBER again (26 Dec 2026, VERSION 15, FLEXOR: "Enlève le nom du skin choppah, remplace le par amber et supprime toute référence de choppah dans loaf breaker a part a l'allumage";
  its name was CHOPPAH from 0.237 to 0.9.138): on the FM-1's screen that name is on the start screen alone, BASED ON CHOPPAH (screen.c), and the old layout's card says LOAF 1 (keys.md); names in full (0.239: a foot value wider than 54 px is drawn in FONT_T, 2 px left;
  BREADCRUMBZ, 11 letters, is the widest that fits); set.skin
  carries SKIN_NEW (bit 7), an older save's 0..17 mapped by SKIN_OLD; read it with `skin_idx()`. SETUP shows two rows
  of twelve swatches.
- SETUP (0.213, FLEXOR): the knobs in the screen's order, K1 SKIN, K2 KICK EQ (0.9.57, FLEXOR, EXPERT: OFF leaves every kick's EQ out, flat, the EQs untouched; app.c `keq_flat`, never saved, ON at every start: app_init; WAVE ZOOM until 0.9.1: HOME SETTINGS), K3 MODE, K4 AUTO SAVE
  (0.9.26, FLEXOR, asked several times: never while PLAY runs, once PLAY has been stopped 20 s, `AS_REST`; touching the
  FM-1 stopped holds nothing, his choice; never make it sooner);
  the METER moved to MIDI's K3, EXPERT only (BEGINNER turns it off).
- LIGHTS (16 Nov 2026, 0.9.57, FLEXOR: brightness, levels with a meaning, "pour les pulsations il faut que ce soit
  réglable"): SYSTEM › LIGHTS (`GP_LIGHTS` 7, global.c `lights_*`), main.c `leds()`: four levels, off, the glow (every
  button and key at rest; K1 GLOW OFF / 1-7, `plat_dim_ns` with app.h `APP_DIM_LEVELS`, 6 = 3,200 ns, plat_leds' glow
  before), mid (`plat_lights_mid`: the step playing on a lane's page, seq.c `lit_head`; the SEL functions while SEL is
  held or locked), lit (the FM-1 has no other strength for lit LEDs). K2 PULSE (LP_*: OFF, KICK, 1/8, 1/4, 1/2, BAR,
  while playing, not in a build or a drop), K3 PULSE ON (LO_*), K4 STYLE (LS_*: FLASH FADE BREATHE BLINK CHASE). Stored
  in `set.leds[4]` (the STAB's sslot and rsv8: LED_TAG 0xD0 | GLOW, untagged the defaults; app.c `led_cfg` / `led_put`);
  RESET SCREEN puts them back. PLAY lights green through plat_lights (LED_PLAY_GREEN), as plat_leds did. The page draws
  the lights live (`lt_*`, 20 a second). Probes lglow lpulse lon lstyle llitk lmidk ldimk llitb lmidb ldimb; scenario
  lights.
- RESET (0.209; its list since 0.9.52, FLEXOR: DROP, BUILD (with SONG › BREAK), KNOB, KICK, KICK TONE, ALL KICKS, DRUMS, MIX, FX CHAIN, STEPS, BLACK KEYS (was PADS: padset, latches, VINYL and FILTER THRU; the layout kept), ARP (amounts, each effect's THRU, RATE, SWEEP, LATCH, the ARP keys' effects), WHITE KEYS (was KEYS), WHITE LENGTH (0.9.71, FLEXOR: the break playing's keys one slice each, the rest kept), SPLITS (0.9.73, FLEXOR: every break's split OFF, B and bars kept; `RST_SPLITS`), SEL KEYS (`selk_clear`: SEL BLK and SEL WHITE), KITS (0.9.54, `kits_clear`), TRACK, SCREEN, WIPE MEMORY, EVERYTHING: track.c RST_*; add an item when a new setting is worth putting back): after a reset its page's knobs do nothing for 3 s (`RST_COOL`, `ui.rst_done`, rst_cool()), DONE shown.
  RESET ALL's screen (screen.c draw_lobotomy, ui.lobo_t: the names kept) plain words since 4 Dec 2026 (FLEXOR: "quelque
  chose de plus simple, comme du texte"): RESET ALL, ALL SETTINGS CLEARED; the brain and ice pick, LOBOTOMIZED, before
  (656 B of flash). Scenario site's site_reset.png (the manual's screen-reset-all). (24 Dec 2026: the press that ends it does nothing more: `ui`
  starts again, what the hand still holds kept as seen; PLAY held over it started the machine. Scenario fresh)
  WIPE MEMORY (0.263, FLEXOR: V15 odd after LOAF BREAKER): RESET's item before EVERYTHING, erases every sector of the
  store map but the panel's (track.c `wipe_step`, a sector a frame, plat_data_erase), settings unreadable, `wiped`
  blocks saves until a restart; on the host the store is kept apart, so only the FM-1 really erases.
- Fonts: `font_trim` is on (fm1.toml, 9 Nov 2026); `font_pack` too since 9 Dec 2026 (FLEXOR: "ok pour A2", for room:
  each glyph's alphas Huffman-coded, -1,196 B), read by tables since 17 Dec 2026 (ui/common.c `gt_text` / `gt_decode`:
  each alpha and its code's length at once from `gt_tab`, 64 entries a code for T XS B, 576 B of RAM, made at a face's
  first glyph by `gt_long`, font_alpha's own walk; a code longer than 6 bits walked as before): app.h's APP_FONT_CACHE
  (the glyphs drawn lately kept decoded, 9-17 Dec 2026, 1,412 B of RAM) and gfx.c's cv_text / font_cached no longer
  built; the same pixels (200,000 random strings against gfx.c's, every scenario's shots). Any code reading a glyph's
  rows itself goes through `gt_decode` (or gfx.c's `font_alpha`) under FONT_PACK (common.c cv_textn, the big text: it
  read the rows as nibbles, noise from 9 Dec to 14 Dec 2026, FLEXOR: "un espèce d'artefact bizarre ... pas le chiffre");
  the box's three header bytes (left, top, rows) stay plain. LOAF BREAKER draws in FONT_T, FONT_XS and FONT_B only
  (cv_text2 for bigger: those doubled). fm1-base still generates S, M (~5 KB trimmed) and L (~9 KB trimmed, 31 px), left
  out of the image as never read. FLEXOR asked to be reminded of them whenever bigger or other text would help (a big
  tempo, a title): say what one would cost then.
- The main loop's frame (17 Dec 2026, the ui track: the keys' and knobs' latency, the main loop's time the gapless
  glide and the drop's kick need; nothing seen changed): measured on the host with callgrind, a tour of every page and
  tab playing (10,312 frames), clang -Oz the FM-1's stand-in: from c10bf64 a steady frame 233 k -> 119 k instructions
  (-49 %), a page's first frame 2.18 M -> 1.29 M (-41 %), a frame after a knob or key 2.61 M -> 1.97 M (-24 %: the
  kick's pictures whole in it on the host). How: the text by tables (Fonts); the canvas filled two pixels a word
  (common.c lb_begin, lb_rect) and rows_send's row hash a word at a time (`LB_ROWW`, little-endian), both through
  `lb_px2` (may_alias) between `LB_FENCE()`s: the empty compiler barrier spelt `__asm__ volatile("" ::: "memory")`,
  the one inline asm base/tools/build.py's checks let through (`__volatile__` fails the device build); SCREEN FX's
  cards an effect a loop (global.c sfx_cards); pl_empty a byte at a time; PLAY's radio discs the strip's rows alone;
  SYSTEM › RESET drawn again only as it changes (it never set panel_drawn: every frame before). SCREEN FX moves only as
  strips are sent again (GRAIN, VHS draw sfx_rand; RGB, SHAKE, STROBE follow the kicks and drops): a page's periodic
  redraw taken out must stay while set.sfx_on, as RESET's. Proof each time: every CI scenario's screen hashed at every
  frame (the host's clock shimmed), shots, wavs, logs the same (the blit counts apart). Device: image +1,488 B, SRAM
  free 3,284 -> 4,100 B, RAM code the same.
- The SEL card and the words (24 Dec 2026; main.c draw_help): ten combinations true on every page above, the page's
  own under them, SEL + K1-K4 where it has none (it said SETUP: K1, RESET: 15 TURNS, WHITE KEYS: PATTERNS and more
  that were wrong). A header's message holds 23 characters: the layout check's SAID kind lists any longer (eleven were
  cut). A layer's effect page (SFX PFX GFX CFX) with EFFECT OFF: K2-K4 empty and dead (K3 was PRESET there: a hand on
  it replaced the whole kick). Host checks: `texts`, then `expect_text T` / `expect_no_text T` (a text drawn since).
  Scenario words.
- One firmware, no mode (24 Dec 2026, branch next; the reason: evolution.md): BEGINNER and EXPERT are out (ui/tutor.c and its calls: `git show 250c5d5:app/ui/tutor.c`;
  `NOVICE` is 0, `set.novice` kept in the save as it was).
- **THE FIRST START'S WINDOW AND THE TUTORIAL** (25 Dec 2026, in the place of the six hints of 24 Dec, which said one thing to try after 7 s without a touch). FLEXOR:
  "Ok donc plus de mode débutant ? Il faudrait au moins un tutoriel bien rodé qui va a l'essentiel", then "Peut-être qu'un tutoriel avec plus d'étapes comme c'était
  le cas avant ce serait bien, mais à l'allumage, avoir une fenêtre comme c'était le cas avant, à choisir entre un tutoriel ou juste démarrer quoi".
  - *The window* (`ask_up` `ask_put` `ask_input` `ask_draw`, ui/screen.c; `ASK`, ui/words.c): a new FM-1, and one after RESET, EVERYTHING; TUTORIAL or JUST PLAY, any knob
    picks, PLAY takes it (and starts nothing), the white keys 1 and 2 take theirs at once. Nothing else is heard of the hand until then. An owner's save never sees it.
  - *No pattern ready* (FLEXOR, the same day, on "EIGHT TRACKS ARE READY": "j'ai l'impression que ça veut rien dire", then "Pas fan des patterns déjà écrits, justement, pas de
    pattern déjà écrit, c'est à l'utilisateur de faire ses propres patterns"): the eight scenes of S6a, their chains, their names in the header and on the P row, and RESET's READY
    SCENES are out (they are in dab6919c). Never to propose again. Every older line here and in evolution.md, seq-song.md that says a new FM-1 has eight tracks is ended by this one. The
    tests that need patterns write them: scenario word `eight` (ui/scene.c), the former eight as somebody's.
  - *The steps* (`TUT`, a line each: the page, the action, how many, whether it takes the sound, the time to hear it, what blinks, the words): PLAY; four white keys; ALGORITHM, a
    break; SEL + SELECT, the tempo; KICKS, a key held; BRK SEQ's PRESETS; SEQ, K1 HITS to 4, the player's first pattern; two steps in or out; the last black key held; another kick; K1
    to K4; DIST and ALGORITHM; the snare (not on the CUSTOMs: seventeen steps there); an effect; the break's level; SEL + ENV; PRESETS, another pattern, empty; SAVE. A _Static_assert
    holds the number ASK says.
  - *How* (`hint_frame` `tut_line` `tut_enc` `tut_press` `tut_head` `hint_leds`): in the header on C_HI, the player's own pages under it, nothing locked. Off the step's page
    it says the way there, stopped where the step takes the sound PRESS PLAY; done, OK and one thing to remember, the time to hear it. A message of the page's comes first. A step
    nobody does: after a minute, 4 s in 12. SEL + GLO: out; SETUP K4 TUTORIAL: from step 1. Left half way and saved, the step is kept.
  - *`set.tut`*: 0xFD the window, 0x80 + the step, 0xFE none; 1-18 an old TUTORIAL left half way: none; its AUTO SAVE stays as saved. TEST 4's hints (0x80 | bits) read as a step
    or as none. Gone with the hints: the one apart, REC + SELECT past 200 BPM. Scenarios tutorial, tutcustom (LOAF_FRESH=1), word `tutsay STEP LINE1 / LINE2`; a scenario on a new
    FM-1 answers the window first (`tapkey w1`), after RESET, EVERYTHING too, once the start screen is over.
- **WHAT'S NEW, and what a hand is told after it** (25 Dec 2026, SPEC 8.1, S6; the screen since 18 Dec). `NEWS` in ui/words.c, the public's thirteen lines and the
  CUSTOMs' (until now they had none), `news_up` `news_draw` `news_done` in ui/screen.c beside the hints (they were main.c's). Once, while `set2.news` < `NEWS_V`, 5; any
  button or key lets it go and does nothing else, a knob doesn't. *The one line this save needs* (`news_save`, `NEWS_SAVE`, the public's alone), the first that is true: a
  TRACK somebody wrote (`trk_wrote`): YOUR TRACKS NO LONGER PLAY: SEE CHAIN; a drum built in a LAB (only where `LAY_NO_LAB` is 1); one with a ROOM (only where `LAY_NO_ROOM` is
  1); a kick, of the twenty, with a SCREAM of 1 to 12 or a D+ TAIL, two knobs that a hand's next turn mends (kick-sound.md, KICK_FIX_): SCREAM, D+ TAIL: REPAIRED, ONCE TURNED; else READY
  SCENES. A BEGINNER's save (`set.novice`): GONE's row is HOME's, GENERATOR: NOW IN CHAOS, LAST. *Then* SELECT turned on one of HOME's tabs, which was the tempo: TABS / THE TEMPO:
  SEL + SELECT over the tab's title, three times (`tabs_say`; a turn of several detents once; `set2.news` 6, 7, 8, kept by the next SAVE), not on the CUSTOMs, theirs has turned the
  tabs since 19 Dec. A new FM-1, and RESET, EVERYTHING: `NEWS_SAID`, 8, nothing at all. **The next news begin at 9.** Scenarios whatsnew, newscustom (ci_custom.txt).
- **A page is a line of a table, and a door** (24 Dec 2026, the next LOAF BREAKER: what its steps build on, several at a time). `ROW[]` (ui/page.c), 38
  lines, the buttons' tabs from left to right: the word, the button, EDIT's group (SELECT goes round one button's, one group's), the door, its first part
  there and how many, the heights (`LY_*`), how often its picture is drawn again. `DOOR[]`, 21 tables of functions (`page_t`; the head of ui/page.h says
  what a door owes, what it may call, with an example), each in the file of whoever owns the page (`static const page_t XX_DOOR`: grep _DOOR): `name`
  `value` `turn` `norm`, and where the page has them `say` `part` `here` `in` `wait` `presets` `algo` `white` `lit` `black` `clear` `copy` `onoff` `view` `load`
  `draw`. **Every door owes `name` `draw` `value` `turn`** (25 Dec 2026: asked without a look, the code of before is gone); a page that an edition leaves
  out has `no_name` and `no_draw` (page.h: a black picture, no card), and the simulator says so at the start of one that has none. **No page's branch comes
  back in main.c**: `tests/doors_grep.sh` (tools/ci_rest.sh) falls on a page named there, on more questions about `ui.page` in another file than today, on a
  name of what went. SELECT, PRESETS, ALGORITHM, the sixteen and SEL's four are the door's. ui/page.c alone asks them
  (`pg_*`, `page_turn`, `page_wait`), for the knobs, the cards, the tabs, the keys, the lights, the picture and the Studio: main.c, common.c, app.c and
  screen.c aren't opened to change a page.
  Scenario doors: `trial 1` fills all 21 with a stand-in, `pg LINE [PART]` shows a line, `at LINE [PART]` checks it, `gone P` takes a part out.
  **A door has its page alone** (24 Dec 2026, the check of S1a). Its
  picture is drawn again as often as its line's `ms` says and by nothing else; a white key it took is told to it as it goes up, wherever the screen is by
  then. `tests/doors_alone.sh` (tools/ci_rest.sh `sim`, 2 s; once a door is filled, run it): a stand-in on each of the 38 lines takes every knob, wheel,
  key and SEL + button, stopped and playing, and not a byte of what is saved may move (33 did on ARP's EFFECTS: `ovl_keys` behind the door's back).
- **Where the screen is: `ui.pos`, once** (24 Dec 2026; three hand-made lists before, each short of the newest pages). Every byte that says which page,
  tab or part is shown is in `ui`'s `pos` (common.c), copied whole by `pos_get` and `pos_put`: a black key's page and back, the Studio asking unseen.
  `ui.page`, `ui.kpage` .. keep their names, and `trk_cur` is the last. A cursor that a page's own knob turns never goes in there. `AT[]` (page.c) reads
  those bytes as a line and a part, and writes them back; the KICK's are kick.c's `kp_where` and `kp_go`.
- **Written once for every page** (24 Dec 2026, common.c): `head_say(a, b, ms)` the header's two small lines for a time; `foot_say(s)` a line in the cards'
  place, 1.5 s; `wheel_step(v, d, list, n)` the next value of a short list, a saved one that isn't in it shown and kept until a hand turns, then found again
  past the end (a list of its own a wheel: it knows the wheel by it; four wheels at a time, a page's knobs); `hear_ask()` EDIT's sound once, stopped, 140 ms after its knob rests, never written by
  REC (page_turn asks it, on a filled door's lines that have LY_HEAR); app.c `pl_own_get(p)`, `pl_own_put(p, w)` the only ones to read and write a
  pattern's own BRK SEQ (`PL_SAME`, `PL_THEBREAK`).
- **Every text of the new screen is in ui/words.c** (24 Dec 2026), by a name, grouped by the step that shows it: the pages' sentences (`XX_SAY`), their
  parts' chips (`XX_PART`), what a black key that does nothing says (`WY_*`), the header's messages (`HD_*`, two lines each), the hints, the news. What
  nobody reads costs no flash. `tools/words_check.py HOST` (layout_check.sh runs it first; command `tw TEXT`) measures them all in the FM-1's own fonts
  against their box: a sentence 212 px. FONT_XS is larger than FONT_T.
- **A key held is a page too** (24 Dec 2026, ui/held.c): `HELD[]`, a line a key or a family of keys (`held_t`: its knobs' names, none = that knob stays the
  page's; value, turn; why it does nothing, `pad_mute_why`, empty for now). `held_key(foot)` the one held, `held_knob(k, foot)`: one rule for the cards
  shown and the knob turned (with X2 and a white key held together the foot showed one key's cards and K1 turned the other's). Scenario held.
- **No function with a door's types is given to another as a parameter** (24 Dec 2026): the FM-1's stack check takes a pointer received that way for any
  function of those types whose address is taken, and a build stops, or not, on a recursion that isn't there, by the order Python's sets gave.
  `tools/stack_loops.py`, after a device build, names every loop of calls that fm1.toml's `stack_bounds` doesn't bound, whatever the order.
- **The live header's places** (24 Dec 2026, `draw_head`): the break, the pattern, BRK SEQ's name, T1, REC, all left of the level meter, 3 px clear of it. The
  pattern's number and REC are always whole: a break's name too long beside them goes to FONT_XS (on FLEXOR's save TOAFIRE+BANGPHS hid the 1 of P1 under the
  meter, on every page; REC lost its C on AMEN10 135). What room is left is BRK SEQ's: BPn whole or not at all ("BP1" cut out of BP12 was another one),
  THE BREAK as BREAK, a ready one's name by its first letters, as FLEXOR asked on 7 Dec.
- Under a white key held on PERFORM, the sixteen squares of its repeats begin at x 130 (24 Dec 2026): the last one had 2 px past the screen's edge. Scenario homewhole.
- The header's level meter is drawn in the header's own pass too (24 Dec 2026): the header wipes it, and its own 33 ms clock brought it back a frame or two later, twice a beat. Scenario homewhole.
- PERFORM's bar and beat, over the wave, are on a black box of their own (24 Dec 2026, cdj.c): white on the kick's red they couldn't be read at the hit.
- A page cut from `KCM0` / `KCM1` (lb_layout.h) keeps its chip in the lower row, its knobs falling through to another part's (24 Dec 2026, TEST 1 played as a
  stranger): BODY's MACRO had four empty cards and dead knobs; DIST's WT showed the wavetable's names over the kick's volume, DISTO's and SCREAM's amounts and
  nothing. Both pages are in again (S2a's own change, aa0f968b). To cut one: its part out of the row too. Scenario kickpages (every part's four cards; it takes editparts' place since S2).
- **GLO, three pages** (24 Dec 2026, SPEC 2.8, S5b; ui/global.c `GL_DOOR`): SYNC, SETUP, SCREEN, twelve knobs in one table (`GLK_*`, `GLK_NAME`, `GLK_TOP`): `glk_get(i)`
  the knob's place in its list, `glk_put(i, v)` what that place saves, `gl_value` its words. **Two or more saved settings on one knob**: NOTES IN (`notes_in`, `notes_ch`),
  LIGHTS (`led_cfg` 0 to 3), WAVES (`wstyle`, the strip's `bta_codec`), EFFECT (`sfx_on`'s eight bits): a mix the list hasn't gets a place of its own after the list's end
  (`v >= GLK_TOP[i]`, made of the settings themselves, so `glk_put` writes it back whole), shown DRUMS CH10, YOURS, SERATO+; common.c's `wheel_step` finds it again past
  either end. PULSE is GLOW 6, KICK, ALL KEYS, FLASH. The old numbers of `gpage` left are 0, 1 (GP_BREAK), 2, 3, 5; the Studio's 7 (LIGHTS) and page 11 (DISPLAY) answer
  with SETUP's and SCREEN's cards (studio.c EDX_DOOR). BREAK TIME: `hset_value(3, t)`, `hset_turn(3, d)`. No knob any more, still played as saved: the effects'
  AMOUNT, KICK, DROP, LENGTH (`scrfx`, `sfx_kick`, `sfx_drop`, `sfx_len`), the strip's GREY. SETUP's picture is the FM-1 at a quarter of its size (its buttons in B_*'s
  order, `WK`, `BK` the keys) from `lt_lb` .. `lt_dk`, what main.c's leds() last lit. The simulator: `glo N PLACE` puts knob N at that place, or at a save's mix.
- **GLO, RESET: eight things** (24-25 Dec 2026, SPEC 2.8, S5b, READY SCENES S6; ui/reset.c whole: `RS_DOOR`, `RST_KICK` .. `RST_ALL`, words.c `RS_WHAT`, `RS_TELL`; `rst_has`
  leaves out what a build hasn't: THE DRUMS on the CUSTOMs). K1 or ALGORITHM picks, an end each side; K4 five detents to the right within 2 s of each
  other, `ui.rst_ask`, then GLO within 5 s (`rst_confirm`); a detent to the left, another item, the page left (RESET CANCELLED): asked no more; K2 and K3 do nothing. The
  waits are one call of app_frame's, `rst_poll`, on the clock read `plat_ms() | 1u` (scenario rstclick).
  - *What goes back is a new FM-1's own, and nothing the line doesn't name.* `settings_defaults()` is made of parts, `def_look` (the screen, the lights), `def_keys` (the black
    and white keys, ARP's sixteen), `def_mix` (FX's slots, DUCK, COMP, the levels), `def_kfx` (the kick's FX1, FX2), which RESET calls one by one, then the factory's own over
    them (`fact_kick`, `fact_kicks`, `fact_drums`, `fact_mix`, `fact_keys`, `fact_knobs`, `fact_look`), as `fact_all` does. Kept, though they sit among an item's bytes: BREAK
    TIME and a drop's break (`BK_BHALF`, `BK_BROLL`), NOTES IN beside VNL's LATCH (`rsv6[2]`), HOME's BRK FLT (`fx.dj`; 0.9.138's FX CHAIN put it at OFF and didn't say so), SWING, SPEAKER, a kick's volume (THIS KICK by AUTO GAIN is the kick's).
  - **A new saved byte that a RESET should put back**: its line in the `def_*` it belongs to, and in reset.c's `rw_item`, the list the proof reads. *The proof*, scenario
    resetwhat (`rsw`, host only): a new FM-1's eight saved structures; a much played one's, every setting an item names another value (`rw_play`: poke the new one there too;
    a region the same on both falls, it would prove nothing); each item, by its own gestures; then byte by byte: the item's as the new FM-1 has them, not one other moved, and
    nothing written by the restarts between. The player's own breaks and drum samples aren't in those eight: looked at in the flash by hand (24 Dec 2026), they stay, WIPE
    MEMORY's samples but.
  - EVERYTHING stops the sound before it writes, as WIPE MEMORY: all its objects were written while it played (0.9.138 too). HOME held + PLAY says FROM BAR 1, no longer RESET,
    the name of a page that wipes (main.c). Gone as items: DROP, BUILD, STEPS, SPLITS, BREAK PATTERNS, WHITE LENGTH, KICK TONE, KNOB, TRACK: inside the seven, or SEL + REC's.
  - **READY SCENES** (25 Dec 2026, S6; ui/factory.c `rdy_at`, `rdy_text`, `rdy_kick`, `fact_ready`): the one item that adds and puts nothing back. The first eight patterns
    together, by eights, with nothing in them (`pat_wrote`) and that no chain and no drop names; the first two chains with nothing in them (one, none: the chains there is room
    for; C1's X2 DROP only if the other new one is the next that plays, else LOOP). The page's first line says where, `TO P9-P16, C2, C3`, or NO EIGHT EMPTY PATTERNS TOGETHER; playing,
    STOP FIRST. It goes there as the wheel does, the first of them in with its scene. *The player's kicks don't move*: KICK 14, 15, 17 (MAKE's) are made only if that memory is,
    every byte of its sound, what 0.9.138's first start left there (it is made again beside it and compared), nothing asks for it (a pattern, a drop, another kick's MORPH or
    STACK) and it isn't the kick playing; it is the scene's already (a second READY SCENES, a new FM-1): named again; else SAME, and its bytes are put back as they were.
    *Nothing is written before a SAVE*, the group neither (the plan's 4.2 saved it: a restart then left eight patterns of bare steps, no kick, no break, no name, and their
    place gone). Scenarios scenesold (every case, then `rsw back 5`: not a byte moves but theirs), scenescustom (the BLACK's: its bank has SATAN 200 alone of the six breaks, the other
    scenes say SAME and wear no name). FLEXOR's save of 23 Dec: TO P25-P32, C2, C3; their KICK 15, as built, becomes DOOM's, the nineteen others the same bytes.
  - TEST 3 played as a stranger (25 Dec 2026): **WIPE MEMORY and EVERYTHING name the kicks and the patterns** (`RS_TELL`: EVERY SETTING, KICK, PATTERN AND SAMPLE; SETTINGS, KICKS,
    PATTERNS AND CHAINS OF A NEW FM-1): the first said EVERY SETTING AND SAMPLE, the other PATTERNS AND CHAINS, neither the twenty kicks. ALGORITHM walks the seven round as every
    page's lower row does (SPEC 1.2, rule 8); K1 keeps an end each side. SCREEN's wave is drawn at ZOOM's bars (`CDJ_Z`): the knob changed nothing on its own page. The header calls a thing
    as its card does: PERFORM's K2, BRK FLT, said DJ FILTER, now BREAK FILTER beside K3's DRUM FILTER; RSB says ON, IN ROLLS (nobody hears it until the kicks roll). Scenario stranger3.
