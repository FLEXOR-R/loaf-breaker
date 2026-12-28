# The site, the Studio, the VST and VST-X, CONTROLLER

(Notes for Claude sessions, by subject: CLAUDE.md has the rules and the index. Newest facts win over older ones in the same file.)

## The site's name, in the real face (28 Dec 2026)

- FLEXOR asked for the horned logo there ("change le logo sur le site avec "les cornes""), then, before it was up: "On annule, remet le truc qui prend la place de base, sauf que tu mets la nouvelle police, celle avec la vraie police que je
  t'ai envoyée ... avec le texte qui s'obscurcit sur le dessous, comme c'était déjà le cas". So VERSION 40's two pictures, the site alone on `loaf` (1.0.1 stays), then merged into dev: img/lb_title.png on the front page, LOAF LORD's fill, dark at
  its foot; img/lb_name.png in every page's header, one bone colour. The hub's card and the README's banners the same evening (FLEXOR, with the hub's page: "faudrait changer ça sur le hub aussi"): the same files at the same paths (docs/img/loaf_breaker_card.png, square, 300 KB at most); the hub copies the picture by itself within three hours. **The horned logo is not for the site**; the logos and their t-shirt versions are files sent to FLEXOR, not in the repository.

## The VST on the new LOAF BREAKER (released 26 Dec 2026: 0.9.138)

- **The VST at VERSION 39, in two editions** (28 Dec 2026, FLEXOR: "je veux une version de la VST aussi avancée que notre avancée actuelle (elle devra fonctionner coompletement avec ma custom)"): in the VST's repository, branch `next` (everybody's)
  and `perso/custom` (FLEXOR's own, "LOAF BREAKER BLACK"), a draft each; its CLAUDE.md says all of it. Here: `LB_BIGX` (lb_custom.h, 0; only the VST's core sets it, with LB_BIG): EFFECTS 2, the fourth row, HQ (with MORE's SYSTEM: LAY_CPU) and nothing taken out.
  Under LB_BIG alone: kfxm keeps `bk4` and `o2k` (a BLACK's save goes through the public VST whole); BRK hits up to 12,288 / 8,192 bytes and the breaks heard at half rate (`brk_roles_half`, dsp/brk.c: the same snares counted as on the FM-1); the
  FX chain in two passes (LB_CPU2K) with `brk_tap` left alone by the kick's. The FM-1's images are the same bytes with and without. **A change of a saved object, a menu or a door's number must be carried there** (core/fm1sync.c, coretest.c).
- **The Studio after VERSION 36** (28 Dec 2026): a card for EQ's MID TYPE, the PRE EQ's curve to 30 dB when the FM-1's goes there, a SHELF drawn as one. The KICK's parts after EQ's third and MORE's after SCREAM have other numbers than 1.0.1's (91 was
  KICK EQ, 110 SCREAM): the page reads which is which from the FM-1 (ED_INFO); its values, OPTN, are made with `tools/studio_opts.py --keep`: 1.0.1's lists stay after the new ones, so an FM-1 that isn't updated keeps its knobs.
- **OUT** (26 Dec 2026, FLEXOR: "Publie absolument tout"): vst-v0.9.138, the submodule on loaf-v1.0.0, and lbx-v0.1.4. What it asked, in the VST's CLAUDE.md: two tests brought up to the 1.0.0 (SEL's K1-K4 empty on a new
  machine; ARP's KICK X2 / X4 / TRI made OCTAVE, SMASH, LOW CUT in an older save), two overlaps in its window mended. The site after it, a site-only push: vst.html's texts and its eleven pictures, all 1400 x 850 but
  manager.png (1422 x 736), taken in English on that core; README's two; which VST an FM-1 on 1.0 wants (vst.html, the manual's chapter 14, README).

- FLEXOR, of the release: "Prépare tout, y'aura des petites modifs quand j'aurais testé". On the branch `next` of FLEXOR-R/loaf-breaker-vst (bb8d3a7: the core, both windows, its CLAUDE.md's entry says all of it), the submodule on
  dev's d141767c. After the firmware's release: the submodule on its tag, main (a TEST), FLEXOR's word, then its release. A change of menu, of a saved object or of a door's numbers made here before then is to be carried there too:
  its test (core/coretest.c: 93 checks, two FM-1 backups in and out byte for byte) says what broke.
- What it needed of the firmware is in it already, under LB_BIG (63933fdf). What it reads by itself and must keep reading: `pg_sent`, `held_at`, ui/studio.c's numbers, ui/make2.c's lists (it calls a kick by its BASE and its DIRT).

## The site of the next LOAF BREAKER (25 Dec 2026, its step S9a; nothing of it published before FLEXOR's "publie")

- **The Studio reads the KICK as the FM-1 has it** (ui/studio.c, the page's own files): ED_INFO (cmd 7) lists the seven tabs with their parts, `64 +
  KD_*` (FX1 FX2 stay 13 and 14), then MORE's settings `96 + MR_*`; a part's last byte is 1 plus `in use << 1`; the answer ends `{0xC5, flags}`: 1 the
  drums cut, 2 FAT FOLD DIGITAL, 4 MOTION, 8 TRACKS, 16 the screen's effects, 32 the metronome, 64 BEGINNER, 128 not a CUSTOM. The old numbers 0-48
  still answer (an old Studio, the VST): new numbers beside the old, none given twice. **What no page of the FM-1 turns any more** has an address of its own,
  ED_X 14 "rest" `{14, what, i, v lo, v hi}`: 0-3 a slot's MORE and MOD, 4 5 the kick's FX1 FX2, 8-13 COMP's three bands, 16 the mix's bytes (COMP's
  RATIO and times, KICK SWITCH, the drums THRU the chain); the number asked says which page answers a knob (a drum's, or 64 and over: ui/page.h's door;
  the others the page of before), never what is on the screen; raw numbers, their words in the page's own table (tools/studio_opts.py makes
  app/site/editor_opts.js: OPTS for the older firmwares, OPTN for this one). The effect in hand moves along the chain by knob 6. 104 bytes of the FM-1's.
- **A tab clicked is the one reached, however late the FM-1 answers** (26 Dec 2026, found by the whole check run while the computer had other work): HOME's tabs are HOME held + SELECT, turned one by one with a look
  50 ms after each, and a look taken while another was still out was no look at all: one turn too many, 15 clicks of 40 on another tab when they followed each other quickly. editor.js `goTab`: on this firmware the
  whole way at once, on those before one by one, and either way asked again until the FM-1 is there (`there`, 0.6 s at most): 0 of 40, in 0.22 s instead of 0.55. studio_page.mjs clicks twelve in a row. The rule: after a
  press or a turn, wait for what it changes (`tapGo`, `there`), never for a time.
- **One page for three firmwares**: editor.js asks and shows what each says; editor_now.js (new) holds the pages of this one, the eight buttons, their tabs,
  the P row, MORE, SPLIT with its B LEVEL, the 64 patterns and MOTION pinned beside the FM-1's own; a firmware of before (no 0xC5, or BEGINNER in it) gets the
  pages it had. A card turned only from the Studio has a dashed border and says ONLY FROM THE STUDIO. Every word that comes from the FM-1 goes in as text.
  tests/studio_page.sh (tests/studio_sim.mjs the simulator as an FM-1 over USB): `STUDIO_HOST=` another simulator: 0.9.137's, 0.9.138's and the CUSTOM's pass.
- **What moved** (app/site/moved.html -> moved/; SPEC 8.3): two tables, it was here / it is there, the same knob another job; a word typed keeps the lines that
  have it (a word's beginning; a row's `data-k` holds the old names its text doesn't say), `moved/?q=SHRED` asks from a link. Held by tests/moved_page.sh: the
  107 pages of 0.9.137 with their knobs (tests/moved_old.txt, read from its simulator), 1,071 words typed, each finds a line; each `<b class=at>` is a place of
  the control map. **A line about something FLEXOR hasn't said yes to turns with app/lb_layout.h's switch**: `<!--IF LAY_NO_LAB-->` .. `<!--ELSE-->` ..
  `<!--END-->` in any page of app/site/ (site_style.py `switched`).
- **The control map is held to the simulator** (app/site/controlmap.html PAGES; tests/map_page.sh, no browser, 12 s): tests/map_page.mjs walks every page, tab
  and part with a hand's gestures and compares the four cards' names both ways, MORE's sixteen settings, HIT's and TAIL's names by kind, the effects, a step held
  and MOTION too (tests/sim_model.mjs, the simulator asked by the Studio's MODEL). A page renamed in the firmware falls here; the map right, What moved is checked
  against it. An entry: `g` EDIT's three rows of tabs, `tab`, `n` the part, `k` the four names (a list where a card has several, "" where it comes and goes).
- **Start in 5 minutes** (app/site/start.html -> start/; SPEC 11.3's ten-minute test): eight things in a stranger's order, a screen each: PLAY and the ready
  tracks, a kick then its MAKE, a break, a slice held and bent, a pattern of one's own with its kick and its break, a drop, a chain, SAVE; then ONLY HERE FOR THE
  BREAK? (KIL held; LFO K2 to 0; the P row's THE BREAK; CHOPPAH named and linked: the place for whoever wants only the chopping) and YOU HAD LOAF BREAKER BEFORE?.
  tests/scenarios/start5.txt (LOAF_FRESH=1) makes every press the page tells and takes its pictures: change one, change the other.
- **The manual, one LOAF BREAKER** (app/docs/MANUAL.md, written anew: half its length, 18 chapters, a button each from 4 to 13): what a hand does and what is
  heard, nothing about how it is made; no BEGINNER, EXPERT, TUTORIAL. It opens on start/ and moved/, whole addresses (GitHub shows it too) that site_style.py
  `manual()` makes relative on the site; a page's name there is the screen's: **tests/site_words.sh** (no build, no browser) reads every name in capitals of the
  manual, start/, home, landing, tools and the README and falls on one no text of app/ holds (its `OK`: the makers, the machine, a computer's words). A line about
  something FLEXOR hasn't said yes to (the LABs, ROOM) is left to moved/, which turns with the switches. The control map's big table is folded.
  app/docs/QUICKSTART.md is gone (nothing read it): start/ is it. The README's front (its list, its panel table, one line a button) and home, landing, tools,
  import and vst.html say the same pages; the VST's page still tells the VST as it is, 0.9.136, with one line on a kick from a newer FM-1.
- **The pictures** (tools/site_shots.sh, 62 of the FM-1 and the update's screen): three scenarios, tests/scenarios/sitepics.txt (all but the kick; it writes its own
  pattern on P9, so what a new FM-1's tracks are doesn't matter), site_kick.txt, start5.txt; each asks first for what its picture's words promise, and one that
  falls copies nothing. A picture's name is the manual's (`shot man_NAME.png`); a page's words changed: its picture's too. tests/site_words.sh: no picture named that
  isn't there, none there that no page shows. Another build's: `LB_HOST=PATH`. home_seq.png and its scenario are gone: the front page's GO HARD is
  the manual's seq-bar, FLEXOR's four to the floor with the snare, the hat and the clap. Taken on 25 Dec 2026 with a trial merge of S6a, S6b and `next` (ee7684c9, TEST 3 finished): once more after the real one.
- **The whole site, walked** (25 Dec 2026, tests/site_page.mjs SITE: by hand, before a release): each of its 16 pages at 1280 and 390 px, no error on the console,
  nothing wider than the screen, every picture there, every link on it followed, its place on the page too. The site is built as the CI does: `./build.sh --web
  --release X` (Emscripten), `./build.sh --release X`, `python3 base/tools/make_site.py app app/build/loaf-breaker-X.fwsc X SITE`, `python3 tools/site_style.py
  SITE`. **The emulator didn't build** since 24 Dec: ui/page.c's scenario commands named the framing check's variables, which the browser's build hasn't
  (`PLAT_WEB`), and the CI builds it at a release alone. tests/web_build.sh (in tools/ci_rest.sh) reads the same code with the plain compiler, half a second, at every push.
  **No system header in an app file, the host's lines included** (25 Dec 2026; the Studio's scan had <unistd.h>): base's plat_host.c defines `__attribute__` away before it reads
  the app, so the header's inline functions come out as the simulator's own (read, confstr ..), each calling itself; nothing shows in the plain simulator, and under the
  sanitizers none starts. What is needed is declared by hand (studio.c, fork); the same test says when one of the C library's names is the simulator's.
- **Back to an older LOAF BREAKER** (app/site/older.html, older.js; site_style.py `older`, the Install page once the atelier has taken its copy: install/#older):
  the site had no way back but the GitHub list and a terminal. The steps (a backup, AUTO SAVE off, the .fwsc from the releases), a file chosen, checked as the
  site's own and put in by the installer's `run()` under its own identity, as the atelier's; beside it what an older version reads of today's saves, measured
  (a kick's new ways, SCREAM and CLEAN SUB 2 to 4 dB lower, a pattern's kick and break, THEN, SPACE, SATAN 200 -> the first break) and that it is all back as
  long as nothing is SAVEd there. tests/atelier_page.sh, its end.
- **The Backup page asks before a restore only where something plays otherwise** (app/site/backup.js, put in by site_style.py `backup`; tests/backup_page.sh, 2 s, the
  simulator the FM-1, STUDIO_HOST= the CUSTOM's, 0.9.138's, 0.9.137's: all pass): the file's `set2.un_base` (OBJ_KLAB, byte 3620) against the FM-1's, asked by
  the Breaks page's INFO and ORDER and by ED_INFO's last two bytes (128 everybody's: its sixth break stands after the player's own, so its base is 5; a CUSTOM's is
  its whole bank, 7 the BLACK's, 6 the ORANGE's). Other numbers: its patterns, drops and splits call other breaks here, and a CUSTOM has no drums; the file made
  by a version with the sixth break (UN_SIX) on one without: what that one doesn't know. Measured, both ways, restored, SAVEd and backed up again: the CUSTOM's
  and the public's save come back to the byte but for the marks (un_base, UN_SIX, the news seen), so nothing is lost and nothing is renumbered.

- **VST-X** (7 Dec 2026, FLEXOR: "dès que je rajoute une fonction pertinente au firmware de la FM1, il soit reporté donc
  sur la VST comme c'est déjà le cas, et sur la VST-X ... une fonction ... qui rajoute de l'audio, qui rajoute un effet
  sur le kick, etc."): VST-X is FLEXOR's independent plugin (LOAF BREAKER X, the repository FLEXOR-R/LOAF-BREAKER-X, public, LOAF-LORD-S-DEN until 7 Dec 2026, its
  own engine: nothing of this code, its notes in its CLAUDE.md). Every firmware function that makes or changes sound (a
  kick effect, a break move, a drum, an FX, a live key) goes to the FM-1 first, then the VST as below, then VST-X:
  rethought for it (anti-aliased, its own windows with a picture of what it does), its tests, its TEST. Menus, the
  FM-1's screen, its storage and its hardware stay the firmware's. A change to CONTROLLER's protocol (app.c `ctl_on`)
  goes to VST-X's controller too (its Processor::fm1*). Not on the site (8 Dec 2026, FLEXOR: "reviens à ce qu'était la
  VST juste avant, sans dire qu'il y a 2 VST à choisir ... la VSTX ne sera plus sur le site, mais le dépôt sera toujours
  public"): vst/ the one VST as before 7 Dec 2026 (vstx.html, vstx_img/ and the VST entry's tabs gone). The VST gets a
  second mode, X, VST-X's window over the firmware's core (the VST's CLAUDE.md), "pour pouvoir éditer mes kicks comme sur
  la VSTX, mais sans avoir les menus de la FM1".
- **The VST** (24 Nov 2026, FLEXOR: "synchroniser la VST et loaf breaker pour la fm1 ... toujours d'abord s'occuper de la
  fm1, me demander si il faut publier, et ensuite faire les modifs et possiblement la publication de la vst"): this
  firmware also runs as FLEXOR's plugin, in his repository FLEXOR-R/loaf-breaker-vst (public, seen 22 Dec 2026; this
  repository as its `firmware` submodule, run through fm1-base's host core, host/rfm1.c with PLAT_RFM1). The order, every time: the
  FM-1 first (dev, its TEST), then ask FLEXOR whether to publish; then the VST (its submodule moved to the firmware's
  commit, the VST's changes, its TEST), published only if he wants (its version is the firmware's). Keep the host
  build (`./build.sh --host`) working: the VST is built from it. LB_BIG (the VST only): SELECT never the tempo (HOME's tabs there,
  nothing elsewhere; the VST's header and lb_tempo have it, FLEXOR: "certaines commandes ... montent le BPM").
- The app (21 Nov 2026, 0.9.71, FLEXOR: "une application pour Android"; his choices: the site installable (a PWA, not a native app), all of it, Live first): app/site/app.html (site app/, the start page; its Update tile the installer, install/, 0.9.74, FLEXOR: "pas possible de mettre a jour le firmware"), app/site/live.html (site live/: fm1-base's mirror decoder copied, its remote cmd 0x54 for every button, key, knob, MASTER; DROP = SEL + ENV; nothing in the firmware: mirror = true already), app/site/manifest.webmanifest and sw.js (the site's root; network first; never firmware/ or breaks/lib/), img/app-192.png, app-512.png (tools/make_site_logo.py); tools/site_style.py `page_of`, `pwa` (every page: the manifest, theme-color, the worker) and the nav's Live, App. Over USB only (Chrome Android's Web MIDI), never Bluetooth. Test tests/live_page.sh (tests/live_page.mjs: Chromium at a phone's size against `loaf-breaker_host --serve`; skipped without Playwright).
- The site's VST page (24 Nov 2026, FLEXOR: "faire un onglet VST sur le site, et mettre en avant le côté VST"):
  app/site/vst.html at vst/ (site_style.py page_of, its pictures app/site/vst_img/ copied there), first in the nav
  (`header`, `restyle`), and the front page's first link. Its Download points at the VST's releases (FLEXOR-R/loaf-
  breaker-vst). Its pictures in the VST's base colours, skin LOAF LORD (26 Nov 2026, FLEXOR), the sequencer its
  link preview (vst.html's og:image / twitter:image). Public docs checked against these notes the same day (README, landing, MANUAL, QUICKSTART, controlmap,
  breaks/ READMEs, SUBMIT, fmhub.json; QUICKSTART gone since): keep them in step when a control moves.
- CONTROLLER (25 Nov 2026, 0.9.79, FLEXOR: "contrôler les touches du clavier et les knobs du VST avec la machine ...
  les touches actionnées visibles sur le daw et sur la machine (rétroéclairage) ... toutes les optimisations
  possibles"): the FM-1 as the VST's hands, channel 16 both ways in short messages (app.c's comment at `ctl_on` the
  protocol: CC 127 on / keepalive / off, LED notes in, key / button notes, encoder CCs, MASTER CC 25 + 24 out);
  main.c `ctl_*` (ctl_input before input()'s work, ctl_leds in leds() and as each LED note comes in (0.9.80, FLEXOR:
  "la latence très minimale"), ctl_draw once, app_frame does nothing else),
  app.c: app_loop hands all MIDI to `ctl_midi` while on, app_render silent. RAM only, never saved; 3 s without the VST
  (`CTL_KEEP`): off. In the VST (LB_BIG), SELECT turned on the FM-1 itself is the tempo as on the FM-1 (FLEXOR:
  "SELECT change le tempo en mode contrôleur"; main.c `lb_hw_sel`, set by lbcore's lb_turn_hw; the VST's own tabs still
  never the tempo); and its white keys the slices on SEQ too, as on HOME (FLEXOR: "ne pas commander les pas du
  séquenceur de la VST en mode controleur avec les 16 white keys": common.c `lb_ctl_slices` / LB_SEQ_KEYS, set by lbcore's
  lb_ctl_keys while the FM-1 plays the VST). PRD A-76; probes ctl ctln ctllast ctllitk ctlmidk ctlmaster; scenario ctl. Image 561,688 B, RAM
  94,764.
- **The atelier's cards sorted** (26 Dec 2026, the 1.0's evening; FLEXOR: "tu peux faire le tri sur les cartes de l'atelier. Tu remplaces la custom black par ça s'appellera toujours la custom black, mais à la place ce sera le
  nouveau [LOAF BREAKER] version custom. Tu supprimes la custom orange et pour l'instant ce sera bien déjà"): CUSTOM BLACK, first, is perso/next-black's build (custom-build-next-black), its breaks in memory as before; the card of its
  own that build had and the ORANGE's are gone (the branches perso/custom-black, custom-orange stay). Then: the next public version (perso/next), KICKER, BREAK, GK.
- ATELIER (24 Nov 2026, 0.9.75, FLEXOR: "un onglet secret sur le site pour ... installer les firmware de test ou les firmwares perso du git"): the site's atelier/ (in no menu, noindex; the app page shows its tile after five taps on its title, kept in localStorage `loaf-atelier`): tools/site_style.py `atelier` copies the restyled install/ and puts app/site/atelier.js in its module: a .fwsc or a zip holding one (an Actions artifact) dropped or chosen, LOAF BREAKER's identity only (meta.product), then fm1-base's own install. PERSO builds: loaf.yml on any branch but loaf / dev (pushed as `perso/NAME`, or Run workflow on it; before, a hand run on another branch made a loaf-v release): a draft "LOAF BREAKER PERSO NAME" (tag loaf-perso-NAME), its splash "A.B.C PERSO". Test tests/atelier_page.sh.
- **The atelier's first card is the next LOAF BREAKER** (24 Dec 2026, FLEXOR, a TEST of it just given by its draft's link: "J'ai besoin que tu mettes la
  dernière version sur l'atelier"): `next` in atelier.js AT_CU / AT_NM ("Nouvelle version"), its card in site_style.py (one of their two FM-1s, a backup
  first, the CUSTOM BLACK under it to go back), fed by the branch custom-build-next-black (loaf.yml's atelier step, PERSO next-black: perso/next-black's
  latest build; the first one put there by hand). A draft's link asks for GitHub's sign-in, the atelier doesn't: every TEST of it goes there too, and the
  reply says so. Site only: committed on loaf alone (113de139, no release), then loaf merged into dev. When it is everybody's version: the card out.
- **Its second card is the same for everybody** (25 Dec 2026, FLEXOR: "mets moi une nouvelle carte pour la version destinée au public"): what "publie" would
  put out, to be tried on an FM-1 before it. perso/next -> custom-build-next (loaf.yml's atelier step, PERSO next), atelier.js `AT_CU.pub`, site_style.py `atc-pub`.
  It says that its breaks aren't theirs (a backup first). It goes, like the first, once the version is public.
- BREAKS page, a tile dragged (24 Dec 2026): app/site/breaks.html place() measures the tiles at rest (offsetLeft,
  offsetTop), the dashed one among them, one move while the pointer rests (under 6 px): measured in the middle of
  their slide, the tile landed a place off on a busy computer, and between two rows 15 % of the resting places never
  settled. tests/order_page.mjs makes the slides 20 times longer.
- The VST's host tempo (3 Dec 2026, FLEXOR: "sur ableton mac le bpm ne se synchronise pas et ne s'actualise pas
  correctement avec la vst ... pour tous les supports imaginables"): the core fitted the tempo from the host clock's
  ticks stamped by the PC's wall clock (plat_ticks24 on the host): stopped it kept its own tempo, at a start it played
  two beats at the old one (48 ticks before a fit; nearly a 16th ahead, back in 1.5 s), uneven callbacks moved it, a
  bounce faster than real time could not fit at all. LB_BIG only (the FM-1's image the same): app.c `lb_hbpm` (lbcore
  lb_host_tempo, every block, playing or stopped, SYNC on) set as the engine's tempo in app_loop, no fit; each tick's
  frame (`lb_tk_ring`, pushed by lbcore's lb_midi_in at lb_frames, lb_audio's count) its time: the 250 ms gap and
  the sync's age (`sync_fr`) in the core's own samples.
- The VST's own outputs (3 Dec 2026, FLEXOR: "met tout"): LB_BIG only (the FM-1's image the same): app.c `lb_stem[3]
  [APP_BLOCK]` KICK, DRUMS, BREAK, each as it goes into the chain (the kick after its KICK EQ / FX and the drums' filter,
  the drums after it, the break after HOME's DJ filter: dsp brk_fx.c `brk_fx_tap`, fx_samples writing x there), the GAP's
  gating on them too, at the main's scale (gain / 8388608); the main output untouched. lbcore reads them (lb_audio_ex).
- The Studio 1:1 with the VST (5 Dec 2026, FLEXOR: "la molette de la souris ne change pas de paramètres ... copies
  vraiment la VST le plus possible ... échelle 1 sur 1"): editor.js's Panel is the VST's card (chip, title, ui::subtitle's
  words, the live part framed white with K1-K4); each setting drawn after its values (app/site/editor_opts.js, OPTS,
  generated from the VST core: lb_scan / lb_options / lb_fx_list over every page, the dumper the VST's core/optdump.c;
  keys K|PART|KNOB, SN/HH/CP|PART|KNOB, FX|EFFECT|PAGE|KNOB, P|DOMAIN|TAB|KNOB; site_style.py inlines it before
  editor.js; regenerate it when a knob's values change): the VST's kindOf, iconAt's tiles, a slider's OFF hatched, a
  click there turning the FM-1 by the difference (Panel.go / answered: on again when a detent is no value, OFF's safety
  waited). No wheel handler anywhere: it scrolls. The KICK view the VST's hero (soundPic: chips RGB SERATO 3 BAND BLUE
  FM-1, 60 MS 400 MS 1.5 S AUTO; the kick card: 20 memories, ÉCOUTER, COPIER / COLLER as SEL + ARP, SAVE, the layers'
  levels dragged) and the tab's parts as cards; EQ's PRE LOW and LOW the curves (eqView, the VST's eqGain); DIST the D+
  TYPE curve (drawDtype); FX1 / FX2 and EFFECTS fxGroup (the effects listed, the effect's pages as cards). DRUMS its
  picture and SN HH CP cards (pickDrum: EDIT presses), the section's pages (PSECT, the firmware's tables). MIX, SYSTEM,
  SONG's other tabs, the break: their card through ED_X 2 (pageAddr from MODEL) and the FM-1's screen live (fm1-base's
  mirror decoded as live.html's, kept on while shown). Firmware: ED_KNOB's drums every perc_pg (perc_pg_set, the labs
  too), ed_kpart WRECK / the KICK EQ / MB DRIVE / HARMONICS / DRIVE ENV (they read TERROR's places before).
- Studio (0.9.43, FLEXOR: "une interface efficace et complète", then "gérer séquenceur, banque de patterns et tracks ...
  comme si j'utilisais un DAW", the RGB waveforms as on the machine): the site's editor/ page (app/site/editor.html, its
  script app/site/editor.js inlined by tools/site_style.py `editor` at SCRIPT; the nav's "Studio"). SysEx (ui/main.c):
  ED_INFO 7 / ED_KNOB 8 (the kick's parts, FX1/FX2 with a fifth byte the part, knob 4 the effect, 5 on/off; the drums'
  pages) / ED_ACT 9 / ED_WAVE 10 (`ed_sysex`, headless: `ed_enter`/`ed_leave`, EXPERT forced); ED_SEQ 11 / ED_STEP 12
  (`ed_seq`, `ed_step`: SEQ's own lane_toggle / lane_knob / seq_turn, patterns as PRESETS, undo); ED_X 13 (`edx_sysex`):
  1 STATUS (early in app_sysex, no canvas: the transport, the track, `scope` columns since a count for the page's live
  deck; `ed_live_t` keeps `scope_on`), 2 any page's knobs through `knob_turn` / `knob_value` / `knob_name` (draw_foot's
  names, its own function since) / `foot_norm` (MIX, SONG's DROP and BUILD, SYSTEM but RESET, ARP and its black keys,
  the FX chain's slots, HOME, GENERATOR, SETTINGS), 3/4/5 a track read, written whole (each item checked), played, 6 a
  group's 16 patterns' pictures (another group read into the canvas, `dx_tp` for its bars 3-4), 7 RGB waveforms
  (kick_pic_*, perc_pic_*, the pages' own, whole; the break from pcm_a with its slices), 8 transport (tempo, break, PLAY as the button, the breaks'
  names). 0.9.65 (FLEXOR: "très laggy"): knobs and faders move at once in the page (`Panel.loc`, `paint`, `learn`: a
  click's worth learned), the FM-1's value back `SETTLE` 450 ms after the hand stops; status, view reads and waves wait
  while it turns (`busyNow`); `ready` and `ask1` (an older request fails, never hangs) keep connecting clean. tests/editor_link.sh in CI. A local test bench (not in the repository): the host simulator reading its
  scenario from a FIFO (sysex, wait, sysex_log, said_none as a marker) drives the page live in Playwright.
- **A number given to the Studio or the VST is never renumbered, nor given to another function** (24 Dec 2026, the next LOAF BREAKER, whose pages move):
  a page and its part (`edx_page`'s a, b), a part of the KICK (`ed_kpart`'s 0-48), a drum's part, as 0.9.137 gave them. ui/studio.c `EDX_DOOR[]`, a
  line a number: the line of ui/page.c's `ROW[]` and the part that have the function now. While that door is empty the page of before answers, or nothing
  where it is gone (code 2: "nothing", never another page's texts); filled, it is asked and turned unseen, one detent at a time. The KICK's:
  ui/kick.c `KP_NUM[]` (`kp_by_number`); `KP_LIST[]`, the parts ED_INFO listed under nine names, went with S9a (the Studio asks for the tabs, 25 Dec 2026). **Whoever
  moves a function changes its line there and nothing else**, then looks at each line of tests/edxall.lst that changes and keeps the list again (its head
  says how; it also says which numbers come back with which step, and which are gone for good). Scenario edxall: 310 answers against that list, the
  screen and every setting the same after; the command `edxall` alone prints them.
- The Studio in the VST's look (27 Nov 2026, 0.9.87, FLEXOR: "quelque chose qui ressemble le plus possible à la VST ...
  contrôlé avec la machine ... mettre une emphase ... la VST c'est beaucoup mieux pour éditer"): app/site/editor.html
  restyled as the plugin (LOAF LORD skin, Barlow Condensed, the VST's skins BLOOD TOXIC ICE RUST PAPER in the theme menu;
  Studio's Loaf / Nexus / Acid gone, an old choice read as LOAF LORD), its header (the LOAF LORD, app/site/studio_img/face.png,
  copied by site_style.py `editor`; PLAY, TEMPO, BREAK, PATTERN, the master's live scope as the VST's), `CATS` the eight
  categories and `TABNAME` their tabs (editor.js buildNav; the views as before), every knob a card row with a value bar
  (Panel.knob: dragged sideways or up), the pads (the drums by ED_ACT 2, the black keys' functions by their short names
  BK_SHORT, a click their settings in ARP; the keys themselves stay on the FM-1: the mirror's remote needs the mirror on),
  the VST's word (`vstbar`, hidden for the visit by its ✕) and the welcome's STUDIO / VST side by side. Test
  tests/studio_page.sh (tests/studio_page.mjs: the simulator driven as a scenario through a FIFO, "sysex", "wait 30",
  a "sysex_log" file a cycle: --serve hands the app no SysEx), in CI.
- The Studio follows the FM-1 (4 Dec 2026, FLEXOR: "mettre à jour le studio ... contrôler la machine avec plus de visuel
  ... le calquer sur la VST le plus possible ... les patterns de break et tout"): main.c ED_X 9 MODEL (`edx_model`:
  draw_foot run with `ex_cap` set, `cap_tab` / `cap_part` / `cap_card` noting the tabs, the part and the foot's cards with
  their context, as the VST's lb_cap_*; the black keys, lit, where the hands are: seq_lane, pl_row, mo_lane ...), 10 VIEW
  {kind, op, a, b, c} (`edx_vedit` then `edx_view`: 1 black keys, 2 ARP, 3 MOTION, 4 CHAOS, 5 SPLIT, 6 DROP / BUILD, 7
  STEP, 8 BRK SEQ: lbcore's lb_view / lb_bseq in bytes), 11 NAMES (`EX_TBL`: BKF_NAME, BKF_LONG, OVL_NAME, SK_NAME,
  PL_FX_NAME, SROLL_NAME, BKG_FAM, BKP_NAME, MO_KIND_NAME), 12 INPUT (the Studio's hands: `ex_btn` / `ex_keys` OR'ed in,
  `ex_enc` added, through main.c's plat_keys / plat_buttons / plat_enc wrappers; let go 2 s after its last request, `ex_t`).
  global.c `pl_toggle` (poly_key's, the Studio's step). editor.js: `M` the model (~3 a second), `viewFor` the view its
  page wants (followed: categories its page buttons, tabs SELECT by the difference, LIVE HOME held + SELECT, SOUNDS SEL +
  EDIT, as the VST's goDomain / goSource), the K1-K4 bar `#kbar` (turns as EN_K1..), the pads (black keys, REC, white
  keys; Shift + click held), the views bseq bkeys arpfx motion chaos split drop step gen brk groove page; `.fm1` the FM-1's
  place framed, `.glow` what moved. An older firmware (no MODEL): the Studio's own views as before. Image 578,052 B
  (~3.5 KB left). Test tests/studio_page.sh (each view reached from the page, a BRK SEQ step, the row).
- Studio X (9 Dec 2026, FLEXOR: "un mode Studio X avec le layout de la VST X ... un petit menu ... discret sur le côté
  ... changer le layout"): app/site/editor_x.js (inlined after editor.js by site_style.py `editor`), the view "x":
  VST-X's one page (the break and its roles, the pattern grid BREAK / BRK SEQ's five / the four drums, the black keys,
  the step's settings, KICK DRUMS MIX cards, VST-X's floating windows: KICK, PRE EQ, KICK EQ, DISTO, SUB, SCULPT, the
  drums' editors, BRK MIX, CHAOS, SPLIT, BUILD, ARP, DUCK, CROSS, FILTER, MASTER, FX) over the same SysEx as the Studio,
  never moving the FM-1's page (ED_X 2's page, the ctx put back). The gear on the right edge (#xGear): LAYOUT STUDIO /
  STUDIO X, kept in localStorage `lb.layout`; body.studiox hides the Studio's rows. Firmware (dev, after 0.9.128): ED_X 2
  on PG_CHAOS / PG_SPLIT takes a = 1 + chpg / sppg (o[2] says which), ED_X 10 kind 9 COPY / PASTE (main.c `ed_clip`: the
  kick, a drum, the drop, as SEL + ARP); an older firmware: those parts say UPDATE THE FM-1. The replies checked (same
  day, FLEXOR: "le studio ... m'affiche des caractères qui n'existent pas ... quand la machine est très chargée"):
  editor.js `answers` (each request's answer head: a late one for an older request is dropped, never read as another's),
  `str` printable bytes only, the wait longer while answers come late (`slowMs`). Test tests/studio_page.mjs (Studio X
  after the Studio's checks; its firmware parts only when main.c has them).
- Site stats (27 Nov 2026, FLEXOR: "connaître la fréquentation du site"; his choice GoatCounter: no cookies, no consent
  banner): tools/site_style.py `GOATCOUNTER` (the account's code; empty: nothing added) and `stats`: its counter on every
  page but atelier/, and an event (`download: NAME`) for each link to a .fwsc, a .zip or a release page clicked. The
  dashboard: https://loafbreaker.goatcounter.com (FLEXOR's account, code loafbreaker).
- Start in 5 minutes (27 Nov 2026, FLEXOR: "la page start in 5 minutes ... un bouton blanc comme install ... dans la page
  d'accueil"): app/site/start.html at start/ (site_style.py page_of "Start", PAGE_OF, SECTIONS' Manual tab): the tutorial,
  five steps with the manual's screens (../manual/img/), three things to remember, the way on; the front page's hero and
  "Three steps" a white button to it (.btn.p); fmhub.json's `cheat` link to it. Keep its steps true when a control moves.
- The site in look A (27 Nov 2026, 0.9.88, FLEXOR: "une identité visuelle un petit peu plus marquée, un petit peu plus
  LOAF BREAKER, avec des onglets un peu plus digestes"; "des choses plus claires et plus simples"; "publie le site"):
  the VST's LOAF LORD look (app/site/site.css: near black, bone, a halftone grain; Barlow Condensed, Barlow, JetBrains Mono, the
  name a picture in LOAF LORD's own face since 28 Dec 2026, img/lb_name.png, tools/make_lettering.py; CHOPPAH's variable names kept, --amber the bone accent). tools/site_style.py `top`: every
  page's header, the LOAF LORD and the name, five entries (`SECTIONS`: VST; Firmware: Install · Update, Try it (emu/),
  Backup; Sounds: Breaks, Drum samples (import/); Tools: tools/, Studio, Live, Mirror, App; Manual: Start in 5 minutes,
  The manual, Control map), INSTALL, the entry's pages as tabs under it; `FOOT` the footer; its own CSS (TOP_CSS) so it
  holds on fm1-base's backup/ and mirror/ (`fm1_page`: their colours over theirs, a plain title) and the Studio (compact).
  The front page is app/site/home.html (`home`: make_site.py's replaced, its version read from it): the LOAF LORD's
  title and face (app/site/img/lb_title.png, made by tools/make_lettering.py, lord_face.png, the VST's), "Hardcore kicks and breakbeats on your FM-1",
  three things you do, three steps, the VST, the genres; the machine's own words (DISTO, PRE EQ, R8 ...) stay in the
  manual. Every page opens on a plain sentence (`.intro-lb`, `.steps-lb`: install, emu, backup, mirror, breaks, import,
  vst, tools). app/site/tools.html (tools/): the four tools, the VST "far better" for editing. Still to come (FLEXOR's
  pages artifact): Start in 5 minutes as its own page, the manual's contents by task, What's new, Kicks.
## Site

`base/tools/make_site.py` builds the GitHub Pages site; `tools/site_style.py` then gives it CHOPPAH's look
(`app/site/site.css`; the installer and the emulator, fm1-base's pages, also `app/site/install.css` and
`app/site/emu.css`: only their style, never their markup, ids or script) and puts the interactive control map (`app/site/controlmap.html`) into the manual's section
"The control map". When a page's controls change, update that file's `PAGES` list with the manual. The manual (app/docs/MANUAL.md) was remade
on 7 Dec 2026 (FLEXOR: "une refonte TOTALE et pertinente"): 18 sections by task (Start in five minutes, install, the
FM-1 and its modes, getting around, HOME, the black keys by family, ARP, the sequencer, SONG, the kick, the drums, MIX,
EFFECTS, SYSTEM, the site and the plugins, every shortcut, the control map (site_style.py fills section 16 by its
title), saving, troubleshooting), each page a K1-K4 table from the code's own names; keep it so: a new page or knob
goes in its section's table, a new shortcut in §15. **All the pictures, one command** (25 Dec 2026): `./build.sh --host && sh tools/site_shots.sh`, at
every release too: app/docs/img (the manual's, start/'s, the front page's) and the README's seven grids (docs/img, tools/readme_shots.py, run by it).

**The VST's core on the new LOAF BREAKER** (25 Dec 2026, prepared while FLEXOR tries VERSION 10; the VST's local branch `next`, nothing released). What it asks of the
firmware is all under `LB_BIG`, no byte of an FM-1's image: app/lb_layout.h's last block keeps the VST what its players have and the FM-1's pages gave up (TRACKS' arranger,
the thirteen effects with their MORE and MOD, the drums' LABs and ROOM), dsp/perc.c's `perc_rgb` (a drum's coloured picture in one go), main.c's `SEL_BPM` (the window's own
SELECT moves HOME's tabs; a hardware one is the tempo, as on the FM-1).
- **A project of 0.9.134 to 0.9.136 lost its breaks' white keys, splits and kicks' LAB in the new core** (found by opening one): app.c's `kx2_load` and `kfxm_load` took every
  shorter save for one of 128 breaks. Told apart by their length now (`KX2_GROW`, `KFXM_ME`). To test again whenever an object grows: a project written by the released
  core, opened by the new one, both exported to an FM-1's backup and compared.
