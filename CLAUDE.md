# LOAF BREAKER: notes for Claude sessions

Firmware for the M-VAVE FM-1 (JieLi AC791N): breaks chopped and hardcore kicks made on four knobs, 27 keys and a 240 x 240
screen. FLEXOR's fork of CHOPPAH (an Amen break chopper; it stays credited). Spec: `docs/PRD.md` (feature IDs A-*, B-*,
E-*, N-*). Keep the PRD in step when scope changes.

**How these notes are arranged** (24 Dec 2026: they were one file of 314 KB, carried whole by every session and every
subagent). This file: what binds everybody, and where things stand; keep it under 30 KB. `docs/notes/*.md`: all that is
known, by subject, word for word: FLEXOR's asks in their own words, what was decided or refused, the fields, functions,
probes, scenarios, measures. **Before touching a subject, read its file whole. After a change, write it there** (dated,
FLEXOR's words quoted; the newest fact wins), and here only a rule for everybody.

| docs/notes/ | read it before touching |
|---|---|
| **sessions.md** | **every task**: two sessions work on this at once (28 Dec 2026); who holds what, how they tell each other, FLEXOR's habits |
| evolution.md | the new LOAF BREAKER (23 to 25 Dec 2026): what was asked, its versions one by one, what is decided, what is left |
| publishing.md | a push, a TEST, a release, a version number, the changelog, the players' notes, an ultracode run |
| custom.md | the CUSTOMs BLACK and ORANGE, LOAF BREAKER GK, the editions KICKER and BREAK, app/lb_custom.h |
| kick-sound.md | dsp/kick.c, kick_wt.h: a stage, MOTEUR 2, the wavetable, the built-in kicks; FLEXOR's kicks and taste |
| kick-menu.md | ui/kick.c, kick2.c, make2.c, autogain.c: the pages, the twenty memories, COPY, the pictures, CPU, LEVEL, AUTO GAIN |
| kick-keys.md | HOME › KICKS, KICK KEYS, their banks and CHAIN, the scrolling wave |
| breaks.md | dsp/brk.c's playing, the bank, prep_breaks.py, break changes, SPLIT, the rolls, BREAK TIME |
| brkseq-chaos.md | BRK SEQ (poly_, pl_), CHAOS, CHAOS+, SHRED (bc_, brkcore) |
| seq-song.md | SEQ, patterns, STEP, DROP, BUILD, DROP BANK, CHAIN |
| keys.md | the black keys (BKF_*), the SEL, REC and OCT layers, layouts, a held key's knobs, the white keys' settings |
| knobs-motion.md | the knob functions (SK_*), ARP › ASSIGN, HOME K4, MOTION |
| drums.md | dsp/perc.c, ui/perc.c: snare, hat, clap, the LABs, presets, samples |
| mix-fx.md | MIX's tabs, dsp/brk_fx.c, BREAK MIX, DUCK, CROSS, the reverb, SPEAKER |
| ui.md | pages and tabs, a page's knobs, the hints, WHAT'S NEW, SETUP, LIGHTS, RESET, skins, texts in boxes, a frame's cost |
| midi-saves.md | clocks and notes in, the store's objects, set2, backup, another firmware's saves |
| room-cores.md | flash, SRAM, the second core: before anything big |
| site-studio-vst.md | the site, the Studio, the VST, VST-X, CONTROLLER |
| ideas.md | the goals, ideas on hold, what to check on the FM-1 together |

Names the code kept: TERROR, TERROR 2, TERROR + are DISTO, SCREAM, DISTO + on the screen; POLY is BRK SEQ; BRKCORE is SHRED;
OVERLAY is ARP; XBREED is CROSS; TAPESTOP is VINYL BREAK; "he" in older notes is FLEXOR (now they).

## How the work goes

- Repository FLEXOR-R/loaf-breaker, public. **Work goes to `dev`**, committed and pushed as soon as a change is done: each push
  replaces the one draft release "LOAF BREAKER TEST" (only FLEXOR sees it). Work that doesn't build or fit yet, or waits for
  their word: a branch of its own (`perso/NAME` makes a draft "LOAF BREAKER PERSO NAME").
- **A release only when FLEXOR asks** ("publie"): `git push origin dev:loaf`, a fast-forward; every push to `loaf` is a
  release loaf-vA.B.C, numbered by itself (1.0.0 and 1.0.1 out on 26 Dec 2026, 1.0.2 next; `./LOAF_FROM` the lowest), and updates the site https://flexor-r.github.io/loaf-breaker/.
  Publish only what changed: the site, the firmware, the VST each on its own (publishing.md). After it: a row in the
  changelog (their Claude Doc), docs/NEXT.md emptied.
- **Links**: a reply that brings a TEST or a release gives its direct download link, once its CI run has finished.
- **FLEXOR plays the BLACK on one FM-1, the public version on the other** (25 Dec 2026; ORANGE on hold): every firmware push to dev
  goes to perso/next too, and perso/next-black is made again on it at once (*Where things stand*); the reply gives both links. A CUSTOM's or an edition's code never goes on loaf, the site or the VST: app/lb_custom.h's CUSTOM switches stay 0 on
  dev (FLEXOR ticks what passes to everyone: VERSION 36, evolution.md), and CUSTOM-only work leaves the public build byte for byte the same. GK's kick engine is GPL: never copied into dev.
- **The 1.0 is out: the VSTs may be worked on again**, published when FLEXOR says so (until then it was the firmware alone: FLEXOR, 26 Dec 2026: "full focus sur le firmware FM1. On laisse tomber la VST. À partir du moment où on posera la 1.0, tu pourras faire les modifications sur les VST").
- **Order**: the FM-1 first, its TEST; then ask FLEXOR whether to publish, and about the VST; VST-X last. A firmware function
  that makes or changes sound goes to all three in time.
- With each change: the subject's notes, app/docs/MANUAL.md, app/site/controlmap.html, docs/PRD.md, docs/NEXT.md (the players'
  news alone), a scenario in tests/scenarios (and in loaf.yml's list), new pages' texts through tools/layout_check.sh.
- Testing: FLEXOR plays every TEST on the FM-1 the same day; no soak nor hand-testing phase to propose. Nothing here runs on an
  FM-1: say "in the simulator".
- Long ultracode runs restart by themselves after a usage limit: workflows/filet.json (publishing.md).

## What FLEXOR has decided

- **A saved setting never changes at a restart** (FLEXOR, 12 Nov 2026): defaults are for a new FM-1 and resets only;
  never force a value at power-on once it has been saved. The one exception, his own (0.9.73): the breaks' PITCH (`set.pitch`, OCT- / OCT+, SOUNDS ›
  BREAK K1) is 0 at every start (app_init; probe bpitch, scenario pitchboot).
- No Bluetooth, ever (FLEXOR's rule). The GLOUPI BREAKS start-up photo must never come back into the repository. FLEXOR's
  sleeping photo (art/egg_sleep.png, commit afbbd5c, 6 Nov) stays in the history: FLEXOR, 12 Nov 2026, no purge.
- The old install code of the site: never write it anywhere.
- **No kick of FLEXOR's in anything public** (25 Dec 2026: "Il ne faut pas que mes kicks soient dans les versions publiques ce sont mes kicks ... le but c'était de trouver des
  sonorités mais pas de les servir toutes prêtes"): firmware, site, VSTs, nor their numbers in this repository, tests included. Never propose one as a preset (kick-sound.md).
- **No setting of FLEXOR's in the public version either** (26 Dec 2026: "il y a des paramètres à moi que tu as laissés, et ça, il faut absolument pas le faire"): a new FM-1 starts plain, as 0.9.137's; theirs are the CUSTOMs' (factory.c `FACT_HIS`; evolution.md, *VERSION 12*).
- Kicks, breaks and drums only: no melody. The public firmware keeps **at least five built-in breaks**, on an even grid, at
  -12 LUFS, never at 16 kHz.
- Not to propose again: in kicks, vowels, FM / metal, room, width, "wah", acid; LOAF KICKER 2; HOME › ROLLS (tried, out); TRICKS (28 Dec 2026, out); for room, the Studio's SysEx,
  the splash, FONT_B. When something new disappoints at first, make its settings reach further rather than take it out;
  functions leave the public firmware only with FLEXOR's yes, each with what it frees and what replaces it.
- **A knob always turns** (FLEXOR, 25 Dec 2026: "J'aime pas trop le délire des paramètres grisés"): its value moves, shows and is saved whatever is off, the header says what isn't heard and why; grey only
  where nothing can move (another setting or the mode in play decides). A turn never switches anything on or off by itself (ui.md, *A knob turns*).
- **The name is set in LOAF LORD's own face**, Violent Brave, never in letters made up (FLEXOR, 28 Dec 2026: "de vraies polices et pas celles que tu a imaginé"): tools/make_lettering.py. The font's file never goes in the repository (ui.md, *THE NAME*).
- **No BEGINNER mode** (FLEXOR, 25 Dec 2026, the for and against weighed: "Ok on laisse sans mode débutant"): one firmware for everybody, the first start's window
  (TUTORIAL / JUST PLAY) and each button's first page do its work. Not to propose again (evolution.md).
- Pick with knobs, never with unnumbered white keys. A held black key leaves K3 to the page when it can. SEL must be held to
  copy (not locked). A drop lands at the loop's end, a break change makes no gap. No jump of a value or a sound that a hand
  didn't make.
- Every text in a box is framed (common.c `text_in`, `text_fit`); the waves are in colour everywhere (RGB to start).
- Listening pages start from FLEXOR's own kicks (kick-sound.md), moderate, never from a built-in pushed hard; "pas brouillon":
  few things at a time, each clearly different.
- The goal: "à terme une machine de kick ultime qui va piocher dans tous les styles de hardcore et qui a une versatilité et
  aussi une facilité relative d'utilisation" (23 Dec 2026).

## Where things stand (26 Dec 2026, evening)

- **1.0.1 is out**, 1.0.0 and one repair, the first install after CHOPPAH (midi-saves.md). **1.0.0** (26 Dec 2026, FLEXOR: "Allez, vas-y, publie, c'est bon"): the new LOAF BREAKER, one for everybody, 79 pages at most, each button one row of tabs, MOTEUR 2 whole, six breaks, no
  BEGINNER. dev and `loaf` are the same firmware; the next releases number themselves 1.0.1, 1.0.2 ...; 1.1.0 for a big novelty takes a word of theirs (./LOAF_FROM). The way there, version by version: evolution.md.
- The VST and VST-X stay in 0.x, numbers of their own (FLEXOR, 26 Dec 2026: "Le firmware va théoriquement donc passer en 1.0 mais les vst non").
- What FLEXOR installs: the site's atelier. Its card **CUSTOM BLACK** is the new LOAF BREAKER's custom version (`next-black`: dev and one commit, custom_commit.py BLACK SPLASH SFX VINYL STUDIO DRUMS; force-pushed to
  perso/next-black); the second, the next public version (perso/next, which is dev). ORANGE's card is out (FLEXOR, 26 Dec 2026). docs/TEST_NO is the number they are told (VERSION 41 now), one more at each firmware change.
- perso/custom-black (0.9.138's pages), perso/custom-orange and GK keep their branches, not rebuilt on dev. GK, KICKER and BREAK don't build on dev (the KICK's pages need MOTEUR 2).
- **The VST 0.9.138 (the firmware 1.0.0 inside) and VST-X 0.1.4 are out** (26 Dec 2026, FLEXOR: "Publie absolument tout"). An older VST (0.9.136) must not send kicks to an FM-1 on 1.0. VST-X keeps its own engine
  of before MOTEUR 2 (a kick preset of FLEXOR's is out of it, that is all). S8, a borrowed page, is built and off (evolution.md, S9b).
- What is not in the repository (the plan page by page, the checking tools, FLEXOR's words): their private page "Dossier LOAF BREAKER", https://claude.ai/artifact/MUo3ribixwy1c88rcqdKQL.
  What is left: FLEXOR's arrangements after playing it, in lighter sessions; their answers (evolution.md).

## Layout

Porting to other hardware (FLEXOR's question, 10 Nov 2026): `docs/PORTING.md` (the 31 `plat_*` the app calls, 18
without Bluetooth; the screen, the controls, the order of the work). Keep it current when the app calls a new one.


`app/app.c` is the core (settings, patterns, MIDI, the render); it ends by including `app/ui/*.c` in order (common,
fx, pads, keys, global, ovl, seq, kick, perc, mixer, track, tutor, screen, cdj, main; bta.c and demo.c, CHOPPAH's Bluetooth
audio page and demo, removed 29 Nov 2026): one unity build, so a page file sees what the
files before it define. `app/dsp/*.c` are separate `o2` units (brk, brk_fx, kick, perc, ovl, …).

## Hard rules

- `app/dsp/` stays platform-free: no `plat_*`, no fm1-base headers, no libc beyond `<stdint.h>`. It must build with
  plain `cc` (tests/engine) and as fm1-base `o2` units.
- **No double precision** anywhere in `app/` (the device build rejects it): `f` suffix on every float literal,
  no `math.h` in dsp (use `brk_math.h`). `tests/engine/run.sh` builds with `-Wdouble-promotion -Werror`.
- No 64-bit division on the device (no libgcc `__udivdi3`): keep sample maths in 32 bits.
- The render (`app_render`, `brk_render`) runs in the audio interrupt: no flash writes, no blocking, no
  allocation. Main loop → render through `brk_*` setters (single words) and the key queue.
- Pool RAM budget (PRD 8.2): canvas 240×60 (28 KB) + PCM buffers; the build wants 8 KB of the 344 KB spare.
- Flash writes stall audio: only on SAVE or while stopped.
- Settings (`settings_t`, magic CHP7) only grow at the end: append new fields after the last one (`fxx`, each FX slot's extras) and
  give them defaults in `settings_defaults()`; a shorter (older) save loads into the front (`SET_SIZE_MIN`: the
  offset of the first appended field, `rsv2`, the dropped fills' bytes; keep it there).
  Anything else needs a new magic (saves lost). Patterns are their own object (`OBJ_PAT`, 0xDA000, magic PAT1).
- No Bluetooth in LOAF BREAKER (FLEXOR's rule): app/fm1.toml has `ble = false` and `bt_audio = false` (CHOPPAH's
  were true: ~40 KB and ~37 KB of flash). Their app hooks (`APP_BLE_AT_BOOT`, `BP_MQ_ATTR` in app.h) stay as
  CHOPPAH's, inert; never turn either back on.
- **Flash**: the app slot is 581,564 B; **SRAM**: 3,072 B kept spare: read `./build.sh`'s image line after every change, the
  CUSTOM BLACK's too (it has the least room). What was measured and tried: room-cores.md.
- Block-rate engine code is `BRK_COLD` (built for size) and calls the shared maths (`brk_exp2f_c` and the like, brk_math.c; the
  UI too) instead of an inline copy; what runs from RAM (`BRK_RAM`, .ram_text: the FX chain's loop, the kick's and the drums'
  voices) may call nothing (`BRK_INL` in what it uses; the build fails on "ram_text contains calls"), reached from the
  flash through a pointer.
- CPU: the render must stay under its 5.8 ms block, or audio glitches and the watchdog resets the FM-1; `APP_OVERLOAD` sheds FX
  as a last resort. Compare an engine change's cost on the host against the last release before shipping. An effect that
  makes the two sides differ must be in `FX_STEREO`.
- The canvas is 240 x 60: draw in strips of 60 rows at most. No encoder handler may lose a detent (main.c `enc_one`, one call
  each). Never a whole picture worked out in one frame (a slice a frame, KV_BUDGET_MS).
- Breaks: `breaks/breaks.txt` (paths relative to `breaks/`) marks with `*` the WAVs built into the firmware;
  `./build.sh` regenerates `app/bank_data.h` (never commit it, never edit it). The bank has 400 KB (`IMAGE_CAPACITY`
  in `tools/prep_breaks.py`, the bank as built into the image: coded since 17 Dec 2026) and 16 slots, a break at most `CH_PCM_MAX` 106,496 samples (pool ~326 of 344 KB). The breaks are the bank's only: brk_synth is the no-bank fallback (and
  the tests'). The player's own breaks (0.9.32, FLEXOR, from CHOPPAH 1.4's custom break): two banks (zones, `CU_ZB`, `CU_MAX` 4 each, FLEXOR 14 Nov 2026): zone 0 0x93000 (XDATA0 + the data area up to OBJ_KLAB, 35 sectors, 140 KB), zone 1 0xE5000 (XDATA1, 23 sectors, 92 KB), five to seven breaks; in XDATA never "AT" at a sector's 0xF06 (the update loader's record: the page's `atFix`, the FM-1's `cu_at_ok`); a 0.9.32 TEST's bank at 0x97000 (`CU_OLD`) read until zone 0 is written, written whole over USB SysEx from the site's BREAKS page (`app/site/breaks.html` -> breaks/, its library breaks/lib/ made by `tools/break_lib.py` from breaks.txt's 70 at site build; `app_sysex` in ui/main.c, the canvas as scratch); present, they come AFTER the bank's, zone 0's then zone 1's (`slot_of`, `n_user`, `n_uz`, `n_bank`: saved break numbers keep theirs); tests/custom_break.sh and tests/page_parity.sh in CI. FLEXOR: no hiding of the built-in ones. The breaks stay 2 bars (32 steps; a one-bar break plays twice, LO-FI 165 was one in 0.196-0.199).

## The update screen

The screen the FM-1 shows while an update is written ("UPDATING", "DO NOT UNPLUG", the bar) is the update loader's,
built from felucca-bsp (`base/bsp/loader/`), which has no hook: `build.sh` copies `app/loader/ldr_screen.c` over
`base/bsp/loader/ldr_screen.c` for a device build and puts the original back when it ends (never commit the
submodule changed). Keep its function names, the panel's start and RAM-only buffers as felucca-bsp's: the loader runs
while the app area is rewritten. It ships in the package, so it shows when that package is installed.

## Site

`base/tools/make_site.py` builds the GitHub Pages site, `tools/site_style.py` gives it its look and its own pages
(app/site/). When a page's controls change, update app/site/controlmap.html's `PAGES` and the manual. Screenshots come from
the host scenarios (tools/site_shots.sh). More: site-studio-vst.md.

## Commands

```
./build.sh test        # engine tests (fast, run after every dsp change)
./build.sh             # firmware (needs scripts/bootstrap.sh, Docker/OrbStack on macOS)
./build.sh --host      # host simulator
./build.sh flash       # macOS Terminal only: the sandboxed shell has no USB access
```

## Platform facts (fm1-base 2d8ed74, Nov 2026)

44.1 kHz stereo, 256-frame blocks; 581,564 B app flash; 96 KB RAM + 336 KB pool; 240×240 screen; 27 keys
(16 white / 11 black, `PLAT_WHITE_KEYS` / `PLAT_BLACK_KEYS`); 14 buttons (`B_*`), 7 encoders (`EN_*`), MASTER pot.
Store objects ≤ 3840 B; data area 0x97000–0xDFFFF, XDATA0 0x93000–0x96FFF, XDATA1 0xE5000–0xFBFFF (keep bytes
0xF00–0xF07 of each XDATA sector erased).
