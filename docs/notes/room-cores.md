# Room in flash and SRAM, what was tried to gain some, the two cores

(Notes for Claude sessions, by subject: CLAUDE.md has the rules and the index. Newest facts win over older ones in the same file.)

- **VERSION 36** (28 Dec 2026): the public image 566,456 B of 581,564 (15,108 free), SRAM 19,408 free of which 3,072 kept spare; the BLACK 570,180 B, 9,512 free. What each function of the CUSTOM weighs in the public: evolution.md.
- **kl2/bugs ON VERSION 34** (28 Dec 2026): v11 merged in (TRICKS out, MY KEYS in the public version): **BLACK 569,124 B, 12,440 free, SRAM 9,528 free; public 545,116 B, 36,448 free, SRAM 26,376**. Stacks: BLACK main 4,632, interrupt 4,952; public 4,244, 5,668.
  Found by reading the whole and by random play on the sanitized simulators: RESET, EVERYTHING with a MY KEYS key held let its slice go on (reset.c: `my_clear` before the settings go; scenario myreset); MY KEYS' effect names, four letters in the public
  version, wrote a byte past their array (mykeys.c `t[5]`); and, in the simulator alone, a "reboot" while a break was on its way in kept `gl` as it was, the next read past the bank's end (host.c `app_host_reboot`: a power-on clears it).
- **kl2/bugs ON VERSION 33** (28 Dec 2026): v11 merged in (the kick's EQs and third round), BLACK 578,368 B; four more faults (#96, #97, #99, #100: +224 B, public +256): **BLACK 578,592 B, 2,972 free, SRAM 9,464 free; public 538,208 B, 43,356 free, SRAM
  26,424**. Stacks: BLACK main 4,632, interrupt 4,960, second core 1,496; public 4,244, 5,668, 1,476.
- **THE FAULTS REPAIRED (kl2/bugs, 96 commits) ON VERSION 32** (28 Dec 2026): BLACK 574,600 B, SRAM 9,880 free; public 537,920 B, SRAM 26,440. `RAM_TEXTS_CUSTOM` is v11's again (5,640: `TEXTS` is False; the branch had taken it to 7,168 for want of room).
  Nine more the same day (custom.md *A third pass*, keys.md, midi-saves.md): **BLACK 575,188 B, 6,376 free, SRAM 9,752 free; public 537,952 B, 43,612 free, SRAM 26,440**. Stacks: main 4,520, interrupt 4,896, second core 1,496.
- **VERSION 32 (28 Dec 2026): the plain part of the room below, and the black keys' pictures (`LB_VIS`) on it.** `R15`, `NEAR` and `TEXTS` are False in tools/room_on.py: only an FM-1 can prove them, and nothing needs them yet. BLACK 572,004 B,
  9,560 free, SRAM 9,944 free; public 536,920 B, 44,644 free, SRAM 26,456. What VERSION 32 does ask an FM-1 to prove: the main stack of 6,400 B (4,520 used at most, static) and the shorter code and data. The figures below are with the three on.
- **ROOM: the BLACK 32,452 B lighter, 580,360 -> 547,908 B, 33,656 free of 581,564; SRAM 6,600 -> 15,344 free. The public 10,260 lighter, 547,180 -> 536,920 B, 44,644 free; SRAM 22,440 -> 26,456** (27 and 28 Dec 2026, on
  VERSION 31, branch kl2/room; SRAM with 3,072 kept spare). No page, sound, light nor save changed; real FM-1 builds, played in the simulator; **nothing of it has started on an FM-1 yet**. Several seekers' work, brought together, then attacked:

  | in the order merged | BLACK | public | what it is |
  |---|---|---|---|
  | code | -7,116 | -7,024 | the C written shorter |
  | data | -4,136 | -3,268 | page doors, faces, splash, tables |
  | main stack 6,400 B, its SRAM spent on texts | -6,008 | 0 | the public keeps the 3,840 B of SRAM |
  | texts coded in the flash (in place of the line above's) | -6,052 | 0 (off: some -13,100 if on) | and SRAM back in the BLACK |
  | r15, functions laid to go on | -9,388 | 0 | the CUSTOMs alone |
  | kept off: SHARE, TAIL; the crash screen's faces kept in the flash | +some 90 | 0 | below |

  (a line's figure is what it gave when it was merged, the bank's shorter code in then: they don't add up to the byte.)

  - **THE BANK'S SHORTER CODE, IN THEN OUT** (28 Dec 2026, merge b5b5acf3 reverted; it is on branch kl2/rm-bank). It gave 9,840 B more in the BLACK, 20,764 in the public version, the same samples once a break is whole, and two attackers proved what the lists of
    scenarios don't see:
    - *The sound changed*: a break split on BAR 2 (A or B) read its BAR 1 first, over the half of pcm_a where the old break's first bar still played: slices of it called then (white keys, BRK SEQ, a reordered pattern) were something else for 10 to 537 ms, in 8 changes
      of 12 at 170 BPM with keys played (public), in 5 of 12 with none (BLACK).
    - *The time changed*: split BAR 2 with BAR 2 on a loaded FM-1 (slow simulator), 38 changes of 480 came a 16th late for 5 before; every kind of split 12 of 300 for 2; plain breaks 16 of 480 for 8. Chosen while stopped, such a split is one frame of 40.1 millions of
      instructions for 16.3, the keys unread all along: 0.15 to 0.35 s [a guess at an FM-1's time].
    - *The FM-1's own fault* (felucca-bsp docs/CPU.md): the reader worked a 64-bit product out among loads, once a sample, where a register is now and then left one bit off: a crash, or noise to the break's end. Put apart in a noinline function (branch kl2/room-att,
      e977b03c, 80 B) it is clear of it.
    - *To take it again one day* (the room needed): the product apart; where each second bar begins kept (as `CH_BANK_MID` does) with that bar's places looked for in itself alone, which leaves some 5 KB of gain in the BLACK, 10 in the public version; the plain change's time weighed on an FM-1; the scenarios
      below in its proof.
  - **The switches: tools/room_on.py, a line each, True or False** (each built both ways in the BLACK, every check of the images passing; the figure is the image with that one line changed):
    `R15` on (off: 552,168 B), `NEAR` on (off: 552,692), both off 557,064, `TEXTS` on (off: 558,944, SRAM 9,664), **the three off: 568,256 B, 13,308 still free**. `TEXTS_PUBLIC` off: once an FM-1 has started a BLACK with TEXTS. `SHARE` off (on: some 28 B and
    5,376 of SRAM; it lends the saves' and the update's buffers, and SRAM isn't short). `TAIL` off (on: 2,772 B more slot; not needed, and the only one whose fault would be an FM-1 that doesn't start).
  - **What to try once on an FM-1, in this order**, at home, the cable in, the save backed up first:
    1. *The BLACK as it is.* It starts; every button's pages and EDIT, HOME's tabs, GLO held, a few words read on each, knobs turned, a save, off and on. A crash screen in the menus: `R15 = False`, then `NEAR = False`. Wrong or missing words, or a restart as a
       page opens: `TEXTS = False`. None of the three is run by the audio; the start's, safe mode's, the crash's and the update's
       screens keep their texts plain.
    2. *The smaller main stack*: VINYL BREAK, the KICK's EDIT pages, the Studio's kick reads, an update over USB. Too small shows as the crash screen: `main_stack` in app/fm1.toml (10,240 before), and the build says the depth.
    3. *Time*: KICK › MORE › CPU as before with all on; a page's first opening.
    4. Then, each in a version of its own: `TEXTS_PUBLIC`; `SHARE`, only for SRAM (after it an update over USB with the screen's mirror open, and saves while a page moves); `TAIL` the last, the day an image nears 581,564 B.
  - **How bad it could be** (read in base/device/main_fm1.c and bootguard.h, not tried): the start arms its watchdog first; two failed starts (a crash or a hang in the first 30 s) bring safe mode, which has the USB and takes an update; two more, or a packed image
    that doesn't unpack, the chip's own update mode. So a fault of the code or texts leaves a way in. `TAIL` (and the longer slot) is judged before any of that: refused, only m-bootloader's own recovery menu is left. Never first before playing out.
  - **Time, measured** (instructions counted on a PC, VERSION 31 against this, 28 Dec 2026): a block of sound +0.4 % on a full save's heavy kick (worst block +0.4), +0.7 to 0.9 % on arpover and overspace. A still frame +0.4 %, the split scenario's median +5.4 % in the BLACK
    (50,512 for 47,909). The worst frame, a break read whole: +0.4 % (16.30 -> 16.36 millions). The splash's frames +7 %, at the start alone. The start unpacks some 203,500 coded bits for 222,265 (counted before the bank went back). The coded texts, by their seeker: +0.26 % of the main loop.
    Stacks, BLACK: main 4,512 of 6,400 B, interrupt 4,880 of 7,168 (4,840 before), second core 1,484 of 2,624; public: 4,244, 5,660 (5,616 before) and 1,476.
  - **Proof** (all of it again on 28 Dec 2026, on what is here): against VERSION 31 with the repair just below, in the simulator, every picture, block of sound, light, MIDI, SysEx and store write hashed: **the BLACK 346 of 346 scenarios the same, the public 299 of 299, what they print
    too**; 24 random plays of 8 and 10 minutes, both editions, own breaks sent and SysEx at random, from a full save too: 24 of 24; 480 changes of break heard sample by sample, split four ways or not, 170 and 230 BPM, keys played or not: 0 differ. The coded texts against the plain ones, a
    simulator each: 360 of 360 in both editions. `./build.sh test`; tools/ci_rest.sh, the package there (layout, breaks' holes, own breaks, pages, atelier_page): BLACK 11 of 11, public 22 of 22; the bank, its reader and its writer are VERSION 31's files;
    outline_check.py (every instruction, address and number of the image against the plain one) and stack_calls.py in each build.
    *Not run*: the CI; the ORANGE, KICKER, BREAK and GK; anything on an FM-1.
  - *A fault from before, repaired on the way*: KICK › MORE › CPU's VOICE a tenth more or less by chance (dsp/kick.c `kc_cost` read REESE's place in the tempo where nothing had worked it out: whatever the stack held). No sound read it.
  - **Rules it makes**
    - *New code*: use the helpers, a page written the long way costs 10 to 20 B a line more. ui/common.c: a value's text (`num_unit`, `cat_num`, `num_sgn`, `off_pct`, `on_off`, `cat_two`), a knob's turn (`by_one`, `u8_by`, `u8_one`, `u8_pct`, `u8_bit`, `f1_by`,
      `f1_pct`), a strip (`cv_new`, `cv_put`), a line (`cv_hl`, `cv_vl`), a text (`cv_xs`, `cv_t`, `cv_mid`, `cv_right`), `dirty`, `redraw_bf`, `changed_bf`; app.c `ks_now`; dsp/kick.c `p100`, `ex50`, `svf3`, `lab_n`.
    - *"text_pass: a text's letters held too long"*: a function reads a text, calls something that draws another, then reads the first again. Read it before, copy it on the stack, or, if what lies between lays out less than 144 letters, name it in text_pass.py `KEPT`
      (`HANDED` for letters handed to another function).
    - *A big local array in the main loop* stops the build (stack_calls.py; base/tools/stack_depth.py doesn't see functions that go on into another: don't read it).
    - *A coded table* (`TAB(t, s)`, tools/tab_pass.py) is open in the canvas's last bytes, good until something is drawn; never in the interrupt; worth it over some 150 B. ui/pads.c `face_decode` uses the canvas too: `lcd_sync` first.
    - *With SHARE on*: nothing reads or writes an object, nor opens a TAB, between a strip's cv_begin and its blit; what stays in the canvas between strips uses its first 24,960 bytes. Off, each build still says whether it would hold.
    - *A new sign* in a text: font_cut.py's list.
    - *"a 64-bit product among loads"* stops the build (tools/stack_calls.py, 28 Dec 2026; fm1-base only says it, on a line that begins with "ok", and it went by unread): the product in a small noinline function of its own.
    - *What the crash screen draws with stays in the flash* (outline_pass.py `Block`, `early`): the two faces' records had gone to r15's block, in SRAM, where the fault that brings the screen may have written.
    - *A change that touches how a break comes in* is proved with splits on BAR 2, keys played and breaks changed: no scenario of the lists hears it (tests/scenarios/splitbar2.txt since).
  - **How each works**, for who touches it (the details are at the top of each file):
    - *Texts* (tools/text_pass.py, ir_points.py, ir_read.py, app/ui/tx_open.c): 1,834 texts, 20,030 B, in 9,848 and 384 B of pairs; a text's address becomes a number under 65,536, laid out in a ring of 384 B by `tx_open` where a function begins to read
      it; 236 tables at 2 B a text. Who reads what is worked out from the code; what goes to the platform, the engine, the audio, the crash and update screens stays plain (56). A simulator whose unit went through the same pass proves the readers.
    - *r15* (outline_pass.py `Block`, `KEPT`): the middle of W15, 16 KB of SRAM with the UI's most used variables, all the time the UI runs: 2 or 4 B an address for 6. The platform enters by 24 doors that set r15 and give it back; a new one gets its door by itself. Small tables and
      numbers used six times are there too (`TABLE, OFTEN`: 448 B of SRAM). *NEAR* (`Near`): a last `goto X` goes when X comes next.
    - *Data*: page.c `pg_place` (door_pass.py: the pages' doors without the empty ones), common.c `face_gl` (the three faces in one), `gt_decode` (a letter by the row above: **to give back first if a page opens too slowly**, 656 B), `ac_row` (splash, VINYL's face).
  - **Left out, for the day it is full**: the longer slot, 16,384 B (branch kl2/rm-far, `SLOT` and `MOVE`, told in its own notes): fm1-base's documented setting, but it takes 16 KB from the player's own breaks, needs two versions in a row, and a fault is an FM-1 that doesn't start.
    SRAM into flash: 59 number tables in RAM_TABLES give 1,436 B for 2,812 (`python3 tools/ram_tables.py app/build ROOM`). The public's r15 and NEAR (never built alone); its wavetable's other tables coded, if SRAM allows.
  - **Tried, nothing in it**: twenty compiler switches (228 B at most, by an allocator nobody uses here); more rounds of the outliner (40 B); same functions merged (150 B); near twins in the C (under 100 B each); no dead code left (16 functions of the BLACK never run by the
    scenarios, each reached by a hand); tables of texts without numbers (679 B at best); Huffman over the pairs (nothing); starting weights or more terms in the bank's guess (30 to 500 B: what is left is noise to it); a splash with counted rates (20 to 90 B); a
    letter's advance in its box (166 B, but gfx.c reads it); cold code kept packed (packs at 0.69 to 0.87, 1.5 KB at best for a new way to crash); another coder for the RAM image (100 to 1,000 B, in the code that starts the FM-1); a built-in break outside the image (25 KB, but over a
    player's own).
- **The BLACK's room, a little of the reserve** (28 Dec 2026; tools/size_pass.py, the CUSTOMs alone; the public image is not concerned): nine repairs of the screen's words and pictures did not fit in the 32 B left. `OUT_CUSTOM` has bh_poll, hdr_brk_name, kpre_rest more (size_tune.py on the code as it is:
  -136 B; what else it proposed gave the image nothing, kick_keys_poll made it larger: only the image line says so) and `RAM_TEXTS_CUSTOM` is 6,152 for 5,640: -272 B for 512 of SRAM. BLACK 581,532 -> 581,408 B with the nine in, SRAM free 6,568 -> 6,072. Two more the same day (TRICKS under DOUBLE, the header): 581,488.
  Then the effects' eight repairs (keep.c, +200 B) and the backup's: `RAM_TEXTS_CUSTOM` 6,656, 581,420 B, SRAM free 5,592 (the public 547,964 B as it was). kl2/rm-text makes that number 0: take its own at the merge.
  Then nine more (keys, RESET, a drum on the break's hit, the site's order: +380 B, the most MY KEYS' SETTINGS and the drum's, 108 and 120): `RAM_TEXTS_CUSTOM` 7,168: 581,500 B, 64 free, SRAM free 5,080. The next repair needs room first.
  Then four (KICK KEYS' undo, GONE and NONE, the strip's names, the white key's wipe: +32 B, the last two smaller than what they replace): 581,532 B, 32 free.
- **The BLACK 2,940 B lighter, its code made smaller and nothing else: 577,484 -> 574,544 B, 7,020 free** (27 Dec 2026, room for the black keys' pictures; SRAM as it was, 12,816 free with 3,072 kept).
  No C file touched: the same simulator byte for byte, so every frame and every sample. The public image byte for byte as it was (546,888 B): all three are behind `size_pass.custom()`.
  - *Six other switches than the three of before, and a function's code chosen by what it weighs once shared: -1,868* (tools/outline_pass.py `CODEGENS` in the CUSTOMs, `Match`, `NO_MERGE`). The best of
    them takes each variable by its own address instead of its place in a block the compiler makes; the data stay where the usual code puts them (its `.set` lines say where: `merged`; 711 addresses of 273
    functions read back in the linked image, once, all right). More codes give less and less: the six -1,868, five more of the forty tried some 250; the choice made twice over: 24.
  - *The two lists measured on the BLACK's own code: -632* (size_pass.py `OUT_CUSTOM`, `IN_CUSTOM`, by tools/size_tune.py): the public's were measured before EFFECTS 2, TRICKS and MY KEYS.
  - *Four functions the audio or the pass runs once: -440* (outline_pass.py `ONCE`: input, kx_hits, dbl_hits, edx_sysex): the smallest code too, their loops left alone. The interrupt's stack as deep
    as before (4,836 B), the main's 208 less.
  - An FM-1's build of a CUSTOM takes some 20 s more (seven codes to make for each unit).
  - On VERSION 28 (EFFECTS 2's times in): 577,960 -> 574,976 B; with the black keys' pictures (`LB_VIS`, 3,612 B: keys.md) **578,588 B, 2,976 free**. **Merged with VERSION 30 (kl2/mykeys c5afd65a, 580,016 B by itself): 583,720 B, 2,156 over
    the slot**: the pictures went in with VERSION 32, on the room above.
  - **Reserve, one number** (taken 28 Dec, above): `RAM_TEXTS_CUSTOM` 5640 -> 9640: **-2,492 B more for 4,000 of SRAM** (8,816 free then); measured, not taken: the SRAM is the scarcer. The tables that would pack best in their turn: BC_SEG
    (345 B gained of 595), AT (319 of 581), KN_KICK (314 of 624), XL_RANGE (360 of 960), ROW (299 of 564), PL_PRE (191 of 288): no better than the texts.
  - Looked for and not there: BLACK's code nothing reaches (a coverage over all 354 scenarios: what never ran is the Studio's, the saves of before, moments no scenario makes); the middle end's
    switches: only `-enable-gvn-hoist`, -180, still an experiment in this compiler, left.
- **The CUSTOM BLACK with its seventeen live effects, all merged: 561,600 B, 19,964 free; SRAM 14,440 free (3,072 kept spare)** (27 Dec 2026, custom.md): 15,860 B and 968 of SRAM over the same build with LB_FX2 at 0. The largest: keep.c some 6,900, dsp/fx2_hits.h and
  fx2_kick.h 2,700, their pictures 1,180 and TRK 1,056. The public image as it was, 546,156 B, byte for byte. To give back first: the pictures (pads.c `fx_bar`: the first sixteen's box for all).
- **The texts in the packed RAM image: on in the CUSTOMs, the public firmware as it was, byte for byte** (26 Dec 2026; tools/size_pass.py `RAM_TEXTS_CUSTOM` 5640 and `RAM_TABLES`,
  `RAM_TEXTS` 0; not started on an FM-1 yet): **BLACK 570,416 -> 565,572 B for 8,064 B of SRAM**. The compiler's `@.str` texts, the longest first, go to .data; the image keeps .data
  LZMA-packed after the RAM code (fm1.toml `boot_pack`), the start unpacks both.
  No code changes: a text is read by its address, in the SRAM instead of the flash. Measured on VERSION 21 (image, SRAM free with 3,072 kept):

  | texts | BLACK | gain | SRAM free | public | gain | SRAM free |
  |---|---|---|---|---|---|---|
  | 0 | 570,416 | | 23,952 | 570,624 | | 23,976 |
  | 4,000 | 568,468 | 1,948 | 19,952 | 568,564 | 2,060 | 19,976 |
  | **8,000** | **565,840** | **4,576** | **15,952** | 565,992 | 4,632 | 16,008 |
  | 12,000 | 563,608 | 6,808 | 11,984 | 563,784 | 6,840 | 12,008 |
  | 16,000 | 561,684 | 8,732 | 8,016 | 561,604 | 9,020 | 8,040 |
  | 20,000 (all) | 561,184 | 9,232 | 6,544 | 561,396 | 9,228 | 7,304 |

  - *Eight tables with them* (`RAM_TABLES`: PRESET, PL_NEW, KT_X, the FX's defaults, K2_ST, LP_SAY, XL_HI; 2,360 B): they repeat themselves, a byte of them packs to 0.13-0.37 where a text's
    takes 0.43: 268 B more for the same 8,000 (each tried in, one at a time, on the image's own bytes). A choice worked out at each build over all 532 tables and 1,549 texts gave 200 B less than
    this list: what is left out no longer helps the rest pack. outline_check.py now compares .data too (a fault put in a text's address and in a number: both seen).
  - *At the start*: 34,567 coded bits to unpack instead of 1,904 on top of the RAM code's 185,000 (counted with the start's own decoder, base/device/boot_lzma.h, on the real images): some 4 ms more
    after some 25 [an estimate, 45 cycles a bit]. Its tables (8,270 B) are the pool's, cleared after: no memory of its own, whatever the size. A bad unpack ends in the chip's update mode, as today.
  - *Who could read a text too early*: only what fm1_cstart runs before fm1_main, and `before_unpack` (size_pass.py) finds it at each build and leaves its texts in the flash: 27 functions, no text
    (one table, fm1_enter_uboot.k, that stays in the flash). The interrupts, the second core, safe mode and update screens run after. The crash screen doesn't always (found by the check of 27 Dec 2026):
    the start takes the faults (fm1_irq_init) before it unpacks, and only the assembly names `fm1_fault_c`: `before_unpack` begins there too. The same image today, byte for byte (its two texts weren't among
    those moved); at 20,000 its title and its digits would have been: they stay in the flash. The update loader is another binary, after a reset. The installers'
    mark FELUCCA-LOADER-1 is found in the loader's own part of the package.
  - *What changes*: a wild write could spoil a word on the screen until the next start (the flash can't be written so); a text is read while the flash is busy, better than today.
- **The built-in breaks' samples coded shorter, the same samples bit for bit: public 570,256 -> 545,452 B (-24,804), BLACK 565,204 -> 545,120 B (-20,084)** (26 Dec 2026; 36,112 and 36,444 B free; SRAM 32 and 64 B more; in the
  simulator, not started on an FM-1 yet; breaks.md's first entries say how). The bank: public 149,526 B for its six breaks, BLACK 149,738. It is reserve (3) below ("the same samples by a range coder"), done with a reader four
  times the old one's work instead of seven, and more gained: a guess of the next move, places of the same bar that sound alike. The price: 30 to 40 ms for a whole break read by the main loop [estimates], so the keys are read as it goes.
  - *The breaks' nibbles chosen by ear* (reserve (2), task "breaks", their strengths A and B) on top of it free much less than alone, measured on the bank with this code: A 5,050 B public, 6,152 BLACK; B 8,188 and 9,362
    (alone, over the Huffman code: 20,128 and 19,680; 31,584 and 30,604).
  - *With so much flash back, the texts in the packed RAM image are the dearer trade* (4,856 B of flash for 8,064 of SRAM, measured, the scarcer of the two once live effects come): `RAM_TEXTS_CUSTOM` and `RAM_TABLES` can go back to 0, one line.
- **fm1-base's code that only answers a computer, shared as app/'s: -368 B in both builds** (26 Dec 2026; tools/outline_pass.py `PLATFORM`; public 570,624 -> 570,256 B, BLACK 565,572 ->
  565,204): the crash report (log_frame, -240 of it), the backup, the restore, the start's announcement. The submodule isn't touched: the pass takes these ten names as it takes app/'s cold functions.
  The rest of fm1-base's cold code, measured, not taken: the update over USB and the restore's check at the start -128 B more, with fm1_main and safe_main -308, all 223 cold functions -528, the interrupts' outside their loops too -736
  (1,104 in all; 1,488 on the firmware of before): the code that starts, updates and saves an FM-1, for 700 B.
- **VERSION 21: public 570,624 B, 10,940 free** (26 Dec 2026, BANGPHS 155 for AMEN05 158, TOASPC 175 for UPDOWN 165); the BLACK as VERSION 20's.
- **VERSION 20: public 571,568 B, 9,996 free, SRAM 23,976 free (VERSION 19's); BLACK, its drums and LABs back and a break less, 570,416 B, 11,148 free, SRAM 23,952 free** (26 Dec 2026).
- **VERSION 13: public 570,316 B, 11,248 free, SRAM 28,104 free; BLACK 562,048 B, 19,516 free, SRAM 31,648 free** (26 Dec 2026): the nine effects' pictures and words, +1,232 B.
- **VERSION 12: public 569,084 B, 12,480 free, SRAM 28,104 free; BLACK 560,780 B, 20,784 free** (26 Dec 2026).
- **VERSION 11 (HOME › ROLLS): public 570,980 B, 10,584 free; SRAM 28,120 free** (25 Dec 2026). ROLLS is 3,648 of it. Under 8,000 B free, the reserves below come first (the texts in the packed
  image: 8,636 B for 15,776 of SRAM), then the LABs' and the ROOM's sound (about 7,000).
- **How the big sessions made the room** (FLEXOR asked, 25 Dec 2026), the public image: MOTEUR 2 whole in the old firmware, everything kept, 580,128 B, 1,436 free: it only fitted because
  tools/outline_pass.py keeps once what the compiled code repeats (-23,000). The old pages out (148 of them in EXPERT, BEGINNER, TRACKS, the LABs' pages): 540,392. Everything new on top (the
  pages, a sixth break, DROP, CHAIN, SPACE, MAKE, a new FM-1's start): 563,944. The old code out and the two size tools repaired (S6b, below): 552,552. The first starts, the black keys'
  pictures, the last breaks: 567,268, VERSION 10. Before those sessions, the breaks' own coding: about 9 % less for the same samples (17 Dec, breaks.md).
- **The next LOAF BREAKER, version 4 (everything merged): public 559,432 B, 22,132 free; SRAM 29,896 free; BLACK 554,240 B, 27,324 free, SRAM 33,424** (25 Dec 2026, evolution.md). With the LABs' and the ROOM's sound out, about 7,000 B and 2,264 B of SRAM more.
- **The next LOAF BREAKER, its old code out: 563,944 -> 552,552 B, 29,012 free** (25 Dec 2026, step S6b, branch `next-s6b`, FLEXOR: "pour vraiment faire évoluer le firmware"; the
  same pictures, sounds, lights, MIDI and saved bytes, evolution.md says how it was proved). SRAM 459,928 of 489,984 (30,056 free, 3,072 of them kept), stacks 5,944 of 10,240, 5,652 of
  7,168, 1,596 of 2,624. With the drums' LABs and ROOM out (`LAY_NO_LAB`, `LAY_NO_ROOM` at 1, FLEXOR to say): 545,572 B, 35,992 free, SRAM 32,320. Where it came from:
  - *Code no page reaches any more: -2,860 B*, seven commits, a subject each. Far under the 44 KB of the functions that asked which page is shown: most of their code is alive.
  - *The faces hold only the letters the screens write: -1,762 B* (`tools/font_cut.py`, fm1.toml `gen`: BEBAS the capitals, digits and signs, the two others those and the few small ones
    drawn). **A new text with another sign or a small letter stops the build and names it**: put it in font_cut.py's KEEP.
  - *The two size passes were blind: -4,198 B, then -1,856.* tools/size_pass.py and outline_pass.py leave alone what the audio interrupt may run, and took any function whose name is in a
    table for that. Since a page is a row of functions in a table (the doors), 1,375 of the 1,998 functions were "the audio's". Now `audio_path` (size_pass.py, for both) follows a table
    only from the interrupts, the second core, the RAM code and what the platform is handed: 307. `app_names` had also missed 52 functions written after a #define or an attribute.
    outline_pass.py's HOT and LOOPS (what keeps the usual code) were made again from a coverage of 287 scenarios, 597,237 frames.
  - *size_pass.py's OUT_TOO and LEFT_IN measured again*: `python3 tools/size_tune.py` after an FM-1's build (some 7 minutes a round, one process; on this tree a round more finds 14 B,
    nothing), to do once more when the steps are merged, and whenever the code has moved a lot. kpx_at, k2_at, kme_at (a kick's settings found) were copied into every page of the KICK: 1.4 KB of it.
  - *The built-in breaks' slots without a slice table: -716 B*, 132 B less for each break more (brk_bank.h `CH_BANK_SLOT`, app.c `slot_cut`: all on the even grid, worked out; one break
    off the grid and prep_breaks.py keeps every table).
  - **Reserves measured, not taken** (each FLEXOR's or the main session's to say): (1) the texts in the packed RAM image: a number in tools/size_pass.py,
    `RAM_TEXTS`, 0 today: 20000 (all of them) **-8,636 B of flash for 15,776 of SRAM**, 8000 -4,676 B for 7,968 (measured on the steps of TEST 4 put together); a text that ends another is read
    inside it; no code changes; to be started once on an FM-1 before a release. (2) The breaks' ADPCM nibbles
    chosen by ear: -15,344 B on five breaks, today's reader; the sound changes a little, so only once FLEXOR has heard it (they said no to it unheard, 20 Dec 2026). (3) The same samples by a range
    coder: -17,950 B on five, but a decoder seven times slower at a break change. (4) fm1-base's cold functions in the outline pass: -1,488 B, the code that starts and saves an FM-1: last.
  - *Looked for and not there*: near copies in the whole image, 1,246 B at most in nine families; tables that could be smaller: after the bank, the wavetable, the splash and the faces none
    is over 820 B; the order of `ui`'s fields once more: some 100 B.

- **Long-term goal: room** (9 Dec 2026, FLEXOR: "le but, à inscrire sur les buts à long terme, c'est d'optimiser sans
  avoir peur de revenir sur des trucs, afin d'essayer d'espacer et de pouvoir rajouter des fonctions, et aussi
  probablement de rajouter au moins un break pour revenir jusqu'à 6"): keep looking for flash to free, simplifications
  and roll-backs included (proposed to him first, what each frees), so new functions fit; and get back to six built-in
  breaks (five since DETEST went), maybe faster ones (FLEXOR to pick, from 9 Dec 2026; 17 Dec 2026, the bank
  Huffman-coded: ~25.2 KB left, a sixth break of 205-220 BPM fits with more than 1 KB to spare, 195-200 with less,
  one of 175 needs 2.5-3.4 KB more; 18 Dec 2026, the LEVEL fix (+2.9 KB): ~22.3 KB left (~19.6 KB with KICK KEYS' TEST), the one-bar ones with 1 KB
  to spare, the 220s with 60-332 B, the 175s 4.9-6.3 KB over; his choosing page, 18 Dec 2026:
  https://claude.ai/artifact/RxwMjUNN5LpJy95Ji7ERc6,
  store `choix/sixieme`: pick, name, keep, keepNames, room, at; its data.json from the measured choice.json, `room`
  to set again when the room changes; nothing added before he picks). Not to propose
  again (FLEXOR, 9 Dec 2026: "non pour tes pistes"): the Studio's SysEx, the splash, FONT_B, MOTION.
- Room, FLEXOR's standing go (9 Dec 2026: "ok pour que tu me demande pour des trucs similaires, pourquoi pas retourner
  en arrière sur certaines choses si ça nous fait gagner de la place"): when room runs short, propose (and ask before
  doing) simpler views, features rolled back or taken out, with what each frees. Done: DETEST 175 out of the bank
  (551,116 B); the MB COMP's page simpler (fx.c draw_mbcomp: the bands as blocks at their splits dipping by their
  reduction, each band's level / reduction bars and ratio, threshold, gain; the spectrum's response curve, mb_resp_db,
  and each band's in / out curve gone): 550,028 B, ~31.5 KB left; the fonts packed (A2): 548,832 B. Candidates he turned down: the Studio's SysEx, the
  splash, FONT_B, MOTION.
- Room (29 Nov 2026, FLEXOR: "comment gagner de la place"): the start screen's lettering is the splash's own last rows
  (screen.c grey_draw's r0, SPLASH_LOGO_ROW, 162 since 28 Dec 2026): app/title_data.h (6.2 KB) gone. Image 574,292 B (~7.2 KB left).
  The splash range coded (5 Dec 2026, FLEXOR: "on optimise le firmware en terme de place", "grapiller un peu de mémoire
  partout ... sans enlever les fonctionnalités"): each pixel's grey (4 bits, MSB first, a 16-node tree) by LZMA's binary
  range coder, 12-bit probabilities adapting by 1/16, in 80 contexts: the grey on the left x 5 + the step to the grey
  above clamped to -2..+2 (0 outside the picture). app/splash_data.h SPLASH_AC (5,223 B; Huffman runs 8,717, RLE
  12,695), screen.c `ac_bit` / grey_draw: decoded once a drawing (the strips go on from the same decoder), its
  probabilities and two rows on the stack (2.9 KB; the main stack is 24 KB), the same pixels (ui.txt's shots
  identical). tools/make_egg.py `--ac` (`--huff` kept), `--from-header RLE.h OUT --ac` re-codes an RLE header (the
  RLE one is in git before 5 Dec 2026). Image 577,396 -> 573,928 B (581,112 before both).
  The same day, the rest without taking anything out: VINYL BREAK's face range coded too (app/face_data.h FACE_AC,
  783 B; 2,048 before; tools/make_face.py, `--from-header`), common.c `ac_open` / `ac_grey` / `ac_bit` shared with the
  splash, pads.c `face_decode` into vn_band's own 2 KB (both noinline: inlined into app_frame, their arrays made all of
  app_frame's code longer, +1.3 KB); the engine's event-rate functions BRK_COLD (brk.c bc_at bc_role brk_sync ch_apply
  key_begin key_press pl_tok trigger voice_start_in, brk_fx.c rv_clear, kick.c kv_hit: a step's or a hit's work in the
  audio interrupt, never per sample: -1 KB); fm1.toml `ir_pass = "../tools/size_pass.py"`: the UI's functions with 16 B
  or more of local arrays noinline (114; never on the audio path: what app_render, the interrupts, the second core's
  job, the RAM code and any function whose address is taken reach), app_frame's frame smaller: -2.3 KB. Image 569,624 B
  (~11.9 KB left), SRAM free 3,076 B; the stacks (stack_check, with the pass: main 8,236 of 24,320 B, interrupt 3,468
  of 7,936; its recursion check fails on off_turn / selk_turn, as before, so it stays off). Tried and left: font_pack
  without a cache (-1.3 KB, text 3x the work), every UI function noinline (+284 B), the name tables as fixed-width
  arrays (~1 KB at best).
  The RAM the same day (FLEXOR: "go pour ta recommandation", point 2): SRAM free 3,076 -> 6,908 B, nothing taken out.
  The KICK LAB and set2 one struct in RAM (app.c `kls`, `#define klab kls.k`, `#define set2 kls.s`, asserted
  contiguous) and km2 and the motions one in the pool (`kmo`, `km2` / `mo` the same way; pads.c's local `mo` renamed):
  klab_save / km2_save write them as they are, no copy. `lb_bu_buf` (APP_BACKUP_BUF) is the parked group's place now:
  `park_d_t` (its patterns, notes, step bytes) in lb_bu_buf, `parkd` reads it, `park` keeps only on / g; the power-on
  reads go through it (no group parked then) and a USB restore (backup.c's bu_buf): app_backup_playing writes a parked
  group first (park_save). Never use lb_bu_buf while park.on. The VST's core builds and passes as before.
- Two cores, the kick from RAM, the packed SRAM (30 Nov 2026, FLEXOR: "ok pour les deux coeurs et le mode de secours,
  et pour la voix du kick en ram rapide"): fm1.toml `ram_layout = "packed"` (device/app_packed.ld: RAM code, .data/.bss
  and the pool one SRAM budget, 3,072 B kept spare; the 32 KiB of .ram_text was full), `cpu2 = true`,
  `cpu2_fallback = true` (a misread, a fault, a late job, a failed start: one core until power-off, never a restart),
  `cpu2_stack = 4096`. kick.c `kv_tick_in` (BRK_INL) in `kv_tick_ram` (BRK_RAM), reached through `kv_tick_p` (the
  `kv_tick` macro: kk_tick and the pictures). app.c `pj` / `perc_job` / `cpu2_go` / `cpu2_done` / `cpu2_state`
  (`CPU2_ON`: FM1B_CPU2, off in the VST's core): app_render hands perc_render to the second core before kick_render
  (the drums' hits filtered first), waits after it, or renders it there (off, given up, dropped); app_init
  plat_cpu2_set(1) unless set2.cpu1 (SYSTEM › SETUP PRESETS 2ND CORE, no knob since 24 Dec 2026 but the CUSTOMs' to come, S2: left off at once, plat_cpu2_set(0); right on from
  the next power-on; the page's PRESETS CORE line says 2 CORES / 1 CORE and why; the skin on PRESETS until then); the
  METER's "2C" / "1C". The simulator runs a job at once (plat_host.c). Probes cpu1 cores; scenario selcombo. Image
  579,512 B (577,304 with the kick in RAM alone), SRAM free 7,496 B.
- The drums from RAM (30 Nov 2026, FLEXOR: "avec le snare, le hh et le clap, j'atteins plus facilement le fx bypassed
  due to overload"): dsp/perc.c perc_render a voice at a time over the block (`voice_loop`: its hits, the vinyl's
  steps `tk`, its declick and room send; the same sums in the same order; a quiet voice with no hit costs nothing),
  the synthesis in `voice_run_ram` (BRK_RAM, .ram_text, everything BRK_INL, reached through `voice_run_p`, as
  fx_samples) and a sample voice in `voice_run_smp` (flash: adpcm_at); the pictures through the same (`pic_run`,
  `PIC_EACH`, `pic_c`: SOFT, no LIFT), no voice_tick any more; the settings (`pc_c`, RAM) worked out only when a setter
  moved `p_gen`, not each block; the HAT LAB's oscillators by wave, its sweep's exp2 only while it moves. Host:
  258k -> 222k instructions a block with the three labs; .ram_text 20,480 -> 28,300 of 32,768 (packed: the image
  580,264 -> 580,008 B), RAM 96,860 of 98,304. The noise's order changes (a voice at a time): the same sound, another
  draw.
- Dead code out (29 Nov 2026, FLEXOR: "Enlève le code des fonctions retirées"): the REC key as a black key (rec_key_on,
  rec_fn, REC_KEY; kx2.selrec and rsv[50..51] stay in the layout, unread), ui/bta.c and ui/demo.c, screen.c mark / title,
  pads.c fx_ring / fx_line (-248 B). The compiler already drops unreferenced statics: what saves flash is code still
  reachable; a coverage build of the host over every scenario (gcov) lists what never runs (most of it the SysEx paths
  the page tests drive, the first start's question, RESET ALL).
- The RAM put to use (28 Nov 2026, 0.9.99, FLEXOR: "ok pour 1 ... ok pour + de motion. ok pour le dub delay plus long"):
  (1) a changed group left while playing is parked: app.c `park` (on, g, its pats.p / kn+hits / steps.b), seq.c
  pat_go (playing and changed: copied there, the other group read in; back to it: `park_swap`, `grp_unsaved` keeps it
  changed), `park_save` once stopped (main.c app_frame) and in store_all; `grp_parked(g)` for the readers of another
  group (track.c's drop pattern, the Studio's edx_bank); one at a time: grp_blocked refuses past it (SAVE OR STOP, the
  parked one named); RESET ALL forgets it. Probe parked; scenarios grppark, pat64. (2) Eight motions: MO_N 8, motion_t
  fn[8][4], v[8][4][64] (km2 + mo 3,812 of 3,840 B); track.c's kinds are codes as saved (0-7 as before, 8-11 M5-M8, 12
  M5+M6, 13 M7+M8, 14 M5>M8), turned in `MO_ORD`'s order, `mo_code`, `mo_chain`; an older save's four read through
  MO_OLD_SIZE; COPY's pairs 56; M SET's eight blocks. (3) The DUB line CH_DUB_LEN 28666, 0.65 s (3/8 down to 104 BPM):
  perc.c's room combs `rm_c` and `kfxm` back in RAM, their pool to it. Taken back (30 Nov 2026, FLEXOR: "repasse-la comme avant"): 0.55 s, `rm_c`
  and `kfxm` in the pool again, RAM 87,868 of 98,304 with the drums from RAM. RAM 94,160 of 98,304 (4,144 B free), pool
  340,216 of 344,064.
- Flash: the app slot is 581,564 B (`APP_SLOT` 0x8DFBC in base/tools/fm1pkg_make.py: not 581 KiB); 577,288 B used at
  0.192 with a 357 KB bank; 561,424 B at 0.220 (9 breaks); 568,492 B at 0.225 (the drums' extras): **~13 KB left**. **580,660 B at 0.9.26 (the latches and FILTER's THRU): ~0.9 KB left; 581,312 B at 0.9.30 (GLO EFFECTS' cards): 252 B left; then AMEN15 174 out (FLEXOR): 554,144 B with the drums' 64 steps and VINYL BREAK's platter (its face 2 KB, app/face_data.h from tools/make_face.py): ~27 KB left; RAM 96,396 of 98,304; .ram_text 17,200 of 32,768. 556,928 B at 0.9.32 (the player's breaks in two zones, TERROR and SPINE): ~24.6 KB left; 557,160 B with KICK 7-8 TERROR, SPINE; 540,896 B at 0.9.34 with FLEXOR's five breaks (9, 282.3 KB): ~40 KB left; 573,120 B with his sixth, OBEDIENC165 (10, 313.8 KB): ~8.2 KB left; 560,368 B at 0.9.37 with THINK at 16 kHz (breaks.txt NAME `16000Hz`, a line's own rate; FLEXOR): ~20.7 KB left; 556,144 B at 0.9.38 with SHUFFLE 190 for OBEDIENC165: ~24.8 KB left; RAM 96,508; .ram_text 17,400. 557,312 B at 0.9.39 (the eleven built-in kicks): ~24.2 KB left; 529,044 B at 0.9.40 with AKIRA 190 out (9 breaks, 269.8 KB): ~51.3 KB left; 555,956 B at 0.9.43 (10 breaks, 296.1 KB: THINK out, FOCUZ and TIMES in): ~25.6 KB left; 573,148 B at 0.9.45 (TOK, TAIL GATE, the ARP keys, the drum samples): ~8.4 KB left; RAM 97,372 of 98,304; 573,832 B at 0.9.48 (X2): ~7.7 KB left; 574,520 B at 0.9.49 (SEL KEYS): ~7 KB left; 576,524 B at 0.9.50 (SEL WHITE): ~5 KB left; 578,052 B with ARP › SETTINGS and the keys' DECAY: ~3.5 KB left; RAM 97,436; 578,736 B with SONG › BREAK: ~2.8 KB left; 552,240 B with DETEST and TIMES out, BANGPHS 155 in (9 breaks): ~28.6 KB left. LFO held + K4: the FX fader (0.9.50, FLEXOR), the FX page's tabs FX MIX nn%.**
  RAM .data+.bss 93,292 of 98,304 B at 0.225 (the drums' room, 5.8 KB of 16-bit lines, is in RAM): ~5 KB left; the
  pool has ~10.8 KB (it could take the room's lines). The break bank (`CH_BANK`) is most of it (Huffman-coded since
  17 Dec 2026: 149,493 B for the five; image 556,344 B, ~25.2 KB left; 559,240 B with the LEVEL fix of 18 Dec 2026,
  ~22.3 KB left; 561,924 B on dev dc5200f, 18 Dec 2026, with HOME › KICKS' TEST and the optimisations merged: ~19.6
  KB left; SRAM free 4,356 B of the 3,072 kept spare).
  New features are welcome before 1.0 (FLEXOR, 11 Nov 2026: "not that close to 1.0, I want to perfect the firmware");
  anything big needs something taken out first (ask FLEXOR what).
  Block-rate engine code is `BRK_COLD` (built for size) and calls the shared maths (`brk_exp2f_c` and the like,
  brk_math.c; the UI too) instead of an inline copy; the FX chain's per-sample loop (`fx_samples`) is `BRK_RAM`:
  .ram_text on the FM-1 (fast, packed in flash), so nothing it reaches may be a call (`BRK_INL` in brk_fx.c forces
  inlining; the build fails on "ram_text contains calls"; flash code reaches it through a pointer). CPU: the render
  must stay under its 5.8 ms block, or audio glitches and the watchdog resets the FM-1 (0.9.26: brk_fx.c's slot_run works out
  one side while the two are the same, `mono`; an effect that makes them differ must be in `FX_STEREO`); `APP_OVERLOAD` sheds FX slots
  as a last resort (PRD E-7). Compare an engine change's cost on the host against the last release before shipping (`APP_SYS_TEXT` in app.h draws the platform's screens in CHOPPAH's faces,
  saving fm1-base's fonts): check `./build.sh`'s image line;
  the canvas is 240×60 (`APP_CANVAS_PX`), so draw in strips of ≤ 60 rows (draw_fx / draw_key draw two bands).
- **What the FM-1's block takes, counted on a PC** (25 Dec 2026, TEST 3): the instructions of `app_render`, a block of sound at a time, FLEXOR's save playing in the simulator under `valgrind --tool=callgrind --toggle-collect=app_render --dump-before=app_render`. The one reading there is of the machine itself
  to set them against: perso/stress (a3eec73e, everything on; FLEXOR, 8 Dec 2026: "CPU 98 % / PK 104 %"), counted the same way: 1,219,000 a block, 171,000 of them the second core's; with its six effects shed, as the guard leaves them there, 897,000 and 88,000. So **the whole block is about 830,000 to 1,070,000 instructions of the
  first core**, and the guard acts at 90 % of it. In the next LOAF BREAKER's BLACK FLEXOR's P1 is 477,000 (58,000 the chain's first pass, the second core's): 39 to 51 %; KICK 2, the heaviest of their twenty, 717,000 at worst: 62 to 80 %; with SPACE's DUB over it 796,000: 69 to 89 %. Another processor, its own caches: a scale, no more;
  the CUSTOMs' METER (EDIT, MORE) reads the true one.
    About 11,000 of `app_render` itself are the simulator's own ear (factory.c `host_out`): not on the FM-1.
  - **SPACE on the second core** (26 Dec 2026, built and proven in the simulator; it was *to do* here): `brk_fx_pre`, the second core's job while the first makes the kick, now makes all the break does without the drums: the chain, its wet mix, the delay after
    the chain (SPACE's ECHO, DUB, KILL BREAK's) and the plate (SPACE's REVERB, KILL BREAK's tail). `brk_fx_post`, the first core's, adds the drums, then the echoes, then the plate, then the limiter: the order they always had, for floats summed in another round another way. So the
    shares are kept apart, not summed: the chain in `l` and `r`, the echoes in `in` and `echo`, the plate in `verb` and `room` (app.c `cj.room`: `kl`, nobody's before the overlays): no memory. A share at rest is -0.0f, which leaves what it is added to as it is, a zero's sign too. The FILTER pad's THRU no longer
    sends the whole chain back to the first core: it filters the drums alone, in their buffer (`drums_thru`), as they join.
    Not split, as before: the drums THROUGH the chain (MIX, `drums_chain`; AROUND it by default): the chain, the echo and the plate then hear the kick, so all of it stays on the first core, after the kick (P1 with DUB: 555 / 579 before, 520 / 544 now, the break's relief alone).
    **Nothing the job reads or writes is touched by the first core before `cpu2_done`** (its lines, `rv_*`, `dl_*`, `dub_*`, `pre_q`; the kick's own slots are never a DELAY nor a REVERB). The first core's pass over the KICK FX reads five or six of its words ahead of a test (`dj_s`, `dl_taken` ..) and throws them away, as it always
    did; it writes none of them: walked in the FM-1's own machine code, both editions. One case isn't the same as before, and it never was right: a job that comes back LATE (over 8 ms: the block is lost
    already) or faulted is made again on buffers half used: one block, then one core until power-off.
    The path of a block (before the hand-over + the longer of the kick and the job + after), thousands of instructions, the BLACK, FLEXOR's save, mean / worst of 340 blocks, with the two reliefs just below in:

    | | the path before | now | the job before | now |
    |---|---|---|---|---|
    | P1, SPACE at OFF | 426 / 450 | 378 / 401 | 67 / 68 | 76 / 77 |
    | P1, ROOM | 481 / 505 | 378 / 402 | 69 / 70 | 132 / 133 |
    | P1, DUB | 505 / 529 | 379 / 402 | 69 / 70 | 154 / 156 |
    | KICK 2, DUB | 575 / 601 | 449 / 474 | 69 / 70 | 154 / 156 |
    | a STACK kick, SPACE at OFF | 530 / 667 | 442 / 571 | 67 / 68 | 76 / 77 |
    | a STACK kick, DUB | 608 / 745 | 442 / 572 | 69 / 70 | 154 / 156 |

    A room costs the first core nothing any more as long as the kick is the longer of the two: each of FLEXOR's twenty is with DUB on, but for the quiet moments of KICK 19 and 20. The job is the longest with four heavy effects in the chain and DUB (TAPE, FLANGER, COMP, EQ: 375 / 378 for a
    kick's 239 / 245): the path is then 515 / 533, where it was 558 / 576. That is not the longest job there is (checked again on 27 Dec 2026): four TAPEs, their settings, the drums and the filters at random and DUB take it to 527 in the BLACK and 421 in the public version, 39 to 63 % of a full block (the version before, the same programmes: 443 and 335). The path is never worse than before, since what the job took on came off the first core's end. What the two cores cost each other in memory isn't counted there: SETUP's CPU and METER on an FM-1 say it.
    Proof: engine test test_passes (the chain in two passes against one, random programmes); a harness on both engines (620,000 blocks), random programmes of 60 s in both editions' simulators (1,888,000 blocks, three hours of sound) and the eight rooms one by one (714,000 blocks), the job made at once, at the wait, on a true thread, dropped in the middle (one core from then
    on), one core from the start: no block differs.
  - **Two more reliefs, the same samples bit for bit** (26 Dec 2026): STACK's two voices in runs (kick-sound.md: -46,000 a block on a STACK kick) and the break in runs (breaks.md: -36,000 a block, always). Left as ideas: the guard takes SPACE off first, which frees the first core of nothing now while the
    kick is the longer: it could take off what the late core has; the break's voices on the second core too, once its events are known (-38,000).
