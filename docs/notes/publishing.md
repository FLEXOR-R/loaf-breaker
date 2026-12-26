# Publishing: dev, TEST, release, numbers, what goes out when

(Notes for Claude sessions, by subject: CLAUDE.md has the rules and the index. Newest facts win over older ones in the same file.)

- **1.0.1** (26 Dec 2026, 23:15 UTC; FLEXOR: "Oui" to "Je publie la 1.0.1 pour tout le monde ?"): f55cb18d on `loaf`, run 52026115000. One repair, the first install after CHOPPAH (midi-saves.md), and the manual's
  paragraph on a silent slice. The VSTs aren't concerned: they read no other firmware's saves at a start.
- **The VSTs followed the 1.0.0 the same evening** (26 Dec 2026, FLEXOR: "Publie absolument tout"): VST 0.9.138, VST-X 0.1.4, then the site alone (site-studio-vst.md).
- **1.0.0 IS OUT** (26 Dec 2026, 17:55 UTC, run 51985398308): a2c26eb0 on `loaf` and dev, tag loaf-v1.0.0, the file downloaded and the live site read after it (install says 1.0.0, the atelier has CUSTOM BLACK
  and the next public version, no ORANGE). NEXT.md emptied, the changelog's row written. Left: the hub's card (it reads fmhub.json by itself), GitHub's description line (FLEXOR's to paste), then the VST.
- **1.0.0: "Allez, vas-y, publie, c'est bon"** (FLEXOR, 26 Dec 2026, 17:40 UTC), and "il faut que tu mettes à jour très consciencieusement et en profondeur le manuel, le GitHub, et que tu
  mettes à jour ... la description sur le [Firmware Hub] et que tu t'occupes de tout ce qui gravite autour en faisant un scan complet". Read whole before the push: the manual, README, the site's pages, the hub's card, the
  release's text. Out of date and written again: README's "work in progress" paragraph (1.0 is out, how to update, where to say a bug), its SEQ row, its engine's files; landing.md ("beta", "eight tracks"); docs/FLASHING.md
  (CHOPPAH's until then); vst.html (MB DRIVE, gone since 0.9.129; the VST 0.9.136 and an FM-1 on 1.0, said there and in the manual's chapter 14); fm1.toml's tagline and description; fmhub.json's `what`; the 63 pictures.
  The hub reads fmhub.json on `loaf` every three hours; a 0.x number wore its beta tag, 1.0.0 doesn't. **GitHub's own description line and topics can't be changed from a session (403)**: FLEXOR's to paste.
  README's pictures say the version: write app/loaf_version.h (git-ignored), ./build.sh --host, site_shots.sh, take it out.
- **THE RELEASE OF THE NEW ONE, MADE READY** (25 Dec 2026, late evening, FLEXOR: "Ok maintenant quoi ? J'aimerais release au public mais je suis sur que y'aurais deux trois trucs a faire avant").
  Not said "publie" yet: nothing is on `loaf`. It goes out as **1.0.0** (package 2.20.0, FM-1_2623022000), "théoriquement" (FLEXOR, 26 Dec 2026, 08:16 UTC: "Le firmware va
  théoriquement donc passer en 1.0 mais les vst non"): *The 1.0*, below. The TESTs up to VERSION 11 are called 0.9.138, a number no player ever had.
  - *Rehearsed whole, in a copy, nothing sent*: loaf.yml's own steps on VERSION 10's code with the number 0.9.138: the firmware (567,284 B), the 64 pictures, the emulator (Emscripten 3.1.74; it starts, on the
    first start's window), the site (16 pages, 190 links, tests/site_page.mjs). dev -> loaf is a fast-forward; tests/ci_falls.txt is empty, as CI_STRICT wants it.
  - *Saves of 0.9.137 and 0.9.138* opened in it: thirteen evenings of thirteen keep every byte they had; what plays otherwise is what was on AMEN19 172 (AMEN05 158 now, said in NEXT.md) and the repairs already told:
    with AMEN19 put back in a copy, every evening and the player's own breaks are explained to the sample. The new Studio driven against 0.9.137's simulator: all passed (it knows both generations).
  - *Mended on the way*: the hub's card still said "a BEGINNER mode" and "songs" (fmhub.json: "chains with drops, a tutorial"; tests/site_words.py reads its `what` now, 300 characters at most, no link). NEXT.md is a
    list, **one line a paragraph**: GitHub breaks a release's text at each of the file's own line ends. Two pictures said VERSION DEV.
  - *Only an FM-1 can say* (asked of FLEXOR): MAKE's twelve DIRTs, made again in VERSION 10 and heard by nobody; an update from 0.9.137 with something SAVEd, what every player will do; the tutorial to its end; whether
    SPACE is loud enough under a big kick (evolution.md: a louder table is ready).
  - *The last round before the release* (26 Dec 2026, FLEXOR: "On fait une dernière vérification, on fait un dernier tour"), on VERSION 19, in the simulator, a long version name and the memory checker on: every page and
    tab, every knob to both ends, stopped and playing, on four used machines (one with breaks of its own): nothing; twelve random evenings of fifteen minutes (tools/soak_wide.py, seeds 2601 to 2612, six on an owner's save, four with
    random SysEx): nothing; 0.9.137's saves: the three known differences, all AMEN19's; the rehearsal: GOOD. README.md still opens on "A work in progress" while its Status says "1.0, out of beta": FLEXOR's to choose.
  - *Being prepared while they play it* (FLEXOR, the same evening: "Prépare tout, y'aura des petites modifs quand j'aurais testé"): what they play is **VERSION 12** since 26 Dec (evolution.md); that evening VERSION 11 (dev d141767c: HOME › ROLLS, which they asked for
    that evening, and the small repairs), the BLACK made on it; SPACE louder waits for their ear on a local branch, `v11-space`. **tools/version.sh** does the rest: `check` (everything that can fall, in copies, three things
    at a time), `push` (dev, perso/next, perso/next-black, TEST_NO; used for VERSION 11), `links`, and **`rehearse`** (loaf.yml's release on a copy, nothing sent: 3 min 25). Rehearsed on VERSION 11 at 23:18 UTC, all of
    it passed: 0.9.138, package 2.10.38, image 570,980 B, 65 pictures of the site and 7 of the README, the emulator, 16 pages walked at 1280 and 390 px, 190 links followed. Run it again after any change, before "publie".
    *The pages' tests run here only* (26 Dec 2026): GitHub's machine has no browser, so studio_page, live_page, order_page, atelier_page, moved_page and backup_page are "skipped" there, at a release too: `check`
    before "publie" is their only run. atelier_page was skipped in `check` as well (no package in that copy): it takes the fm1 lane's now (AT_PKG). Each of them made the BREAKS page's 134 breaks one after the other,
    a minute and a half each time: break_lib.py makes them four at a time, 27 s, the 135 files the same to the byte, and so does the release.
    Rehearsed again on 2f827df3 (26 Dec 2026, 08:12 UTC; VERSION 11's firmware, the site's repairs): all of it passed, 1 min 51.
    *To see the update as a player does, on an FM-1 that has had the new one* (26 Dec 2026, in the simulator, one flash image passed from one firmware to the other): back on 0.9.137 it keeps "WHAT'S NEW seen", so the
    window doesn't come again; GLO, RESET, K4 EVERYTHING, K2 five clicks, GLO on 0.9.137 first, then a pattern, SAVE and the new one: WHAT'S NEW, their kicks and patterns as they were. (0.9.137's own RESET leaves the two ARP
    keys on DIVE, RISE and CHOP on an FM-1 out of its box: shown as saved.) RESET, EVERYTHING on the new one gives the same new FM-1 whatever was there before.
  - ***The VST of today and an FM-1 on the new one*** (measured, 25 Dec 2026, the 0.9.136 core on a backup of the new firmware): it takes the backup (the same version number, 1), and **FM-1 to VST to FM-1 loses every
    kick's MOTEUR 2 settings, its MID EQ and GLUE** (OBJ_DX 1272 bytes to 772, OBJ_KFXM 3712 to 3256: it keeps what it knows); MENU's MANAGER, a kick sent, leaves the FM-1's old SUB, PUNCH and HIT types under the
    new kick. Nothing on the FM-1 can tell such an image from an old .bak. So NEXT.md tells the players not to send from the VST until its update, and the VST should follow the firmware closely.
  - *On "publie"*: `git push origin dev:loaf`; the changelog's row; NEXT.md emptied; then S8 and S9b (evolution.md), the VST after the firmware.
  - *1.0.0 and the hub* (26 Dec 2026): its catalogue (thefirmwarehub.com/catalog.json, `ident`) knows LOAF BREAKER by `FM-1_262302` and four digits, and 1.0.0 was to be package 3.0.0, FM-1_2623030000, outside it. So 1.0.0
    is package **2.20.0** (scripts/loaf_version.sh: 1.B.C is 2 . 20 + 10 B + C/100 . C%100): inside, above every 0.9.x, and so is every number up to 1.7.999: nobody to tell. Its card loses its "beta" by itself (the hub
    puts that on 0.x numbers), and the site's front page its "(beta)" (tools/site_style.py `home`, the same rule).
- The repository is FLEXOR-R/loaf-breaker (public from 11 Nov 2026, FLEXOR). **Work goes to `dev`** (12 Nov 2026, FLEXOR:
  not twenty public versions a day): each push there replaces the one **draft** release "LOAF BREAKER TEST" (loaf-breaker-A.B.C-testN.fwsc; a draft,
  seen by FLEXOR only: the hub looks at the newest release, pre-releases too, and a TEST pre-release made its check fail;
  the splash "A.B.C TEST N"; no site, no soak, no tag). **A release only when FLEXOR asks** ("release", "publie"): dev
  pushed to `loaf` (`git push origin dev:loaf`, a fast-forward), whose every push is a release `loaf-vA.B.C` (0.9.1 on; 0.02-0.267 were X.YY)
  (`.github/workflows/loaf.yml`; CLAUDE.md alone releases nothing) and updates the site, https://flexor-r.github.io/loaf-breaker/ (0.261: the firmware on it
  open, no install code; tools/site_lock.py and the secret LOAF_INSTALL_CODE no longer used). Never write that old code anywhere.
- **Publish only what changed** (27 Nov 2026, FLEXOR: "pousser juste le site internet, juste le firmware ou juste le VST
  quand ça a du sens. Il faut pas publier pour rien ... garder cette logique à partir de maintenant"): the site, the
  firmware and the VST each go out on their own, and only when they changed. A push to `loaf` whose changes since the
  last `loaf-v` tag are all outside the firmware (loaf.yml `SITE_ONLY`: app/site, app/docs, docs, art, the site's tools
  and page tests, fmhub.json, README, CLAUDE.md, loaf.yml, breaks' READMEs; and, loaf.yml `lib_only`, 17 Dec 2026, breaks.txt and the breaks' WAVs while its `*` lines are the
  same, breaks/CUSTOM*.txt always: the library alone is no firmware) puts the site up (and the hub's card, read on
  `loaf`) under the last release's number: no release, no tag, no new number, no changelog row (`SITE=1`); a dev push of
  such files alone keeps the TEST draft. So site and hub changes go to `loaf` when they're ready (FLEXOR's go-ahead
  given once for this, 27 Nov 2026), firmware changes still wait for his "publie". docs/NEXT.md holds the firmware's
  news only (the players' release notes). The VST is published only when the firmware change reaches it (the sound, the
  menus, the shared code) or the VST itself changed; its number then jumps to the firmware's of the time.
- **Download links** (26 Nov 2026, FLEXOR: "j'apprécie quand tu me mets un lien de téléchargement directement ici pour
  les tests du firmware ou VST"): every reply that brings a TEST (or a release) gives its direct download link (the
  draft's asset: `gh api repos/FLEXOR-R/loaf-breaker/releases?per_page=1`, the VST's `vst-test` likewise) once its
  run has finished.
- **Ultracode runs restart on their own** (17 Dec 2026, FLEXOR: "Oui relance auto", after a run had waited a whole
  night for him behind the 5-hour usage limit): while a long Workflow run is in flight, the hourly scheduled task
  "Filet ultracode (relance auto)" (create_trigger into this session, cron hourly) reads `workflows/filet.json` in the
  session's folder (/root/.claude/projects/...: each run's id, script, args file, `open` / `done`): a run still going
  (no `workflows/<run>.json` yet) is left alone; one that ended with its result never handled (the limit or an error
  cut it, or the turn that would have read it) is resumed, Workflow({scriptPath, resumeFromRunId, args}) (its finished
  agents from the cache), or its result handled; none open, the task deletes itself. So: put a long run's context in
  its script rather than in args (else save its args as JSON beside the script); add each long run to filet.json as
  it starts (and create the task if there is none), mark it `done` once its result is handled; push verified work to
  dev as it lands (a container recycled while waiting loses what isn't pushed).
- **The CI's lists are files** (24 Dec 2026, the next LOAF BREAKER): `tests/ci_list.txt`, the public firmware's scenarios, a name a line, what its
  run needs after it (`firstplay LOAF_FRESH=1`); `tests/ci_custom.txt`, the CUSTOMs'; `tests/ci_falls.txt`, what falls for now and the step that
  repairs it (`custom:NAME` on the CUSTOMs' build alone; `layout S1d 42`: 42 texts left at most). `tools/ci.py` reads them for everybody: loaf.yml,
  `tools/ci_sc.sh . 2` (every scenario), `tools/ci_rest.sh .` (the framing, a break change's holes, the loader's screen, the pages' branches
  that may not come back: `doors_grep`, the site's tests),
  `tools/layout_check.sh`, `tools/san_sc.sh` (the sanitizers), `tools/scen_sound.py OLD NEW OUT` (every scenario's whole sound on two trees).
  They stood in one line of loaf.yml, taken out with a sed: the line moved, the framing check said "0 left" having looked at nothing. Now an
  empty list, a name without its file, a scenario that doesn't end are errors, and each tool says how much it looked at. A fall that is in
  ci_falls is a warning (the TEST still comes out, at the end of the same job), one that isn't is the error, one that is there and passes is
  said, TAKE ITS LINE OUT; on `loaf` nothing may fall (CI_STRICT). A new scenario: its file and its line at the end of the list (.gitattributes: two
  branches' lines merge by themselves).
  `tools/layout_check.sh` also says which tabs of ui/page.c's `ROW[]`, and which of their parts, no scenario opened, and on the public list that is a
  fall too (a stand-in's page, `trial`, doesn't count): a text nobody saw isn't framed.
  **Trap, the simulator's millisecond**: it draws every 16 ms from its first one on, so always on an odd one. A time kept as `t = now | 1u` (0: none)
  and compared with `now` in the same pass is -1 on an even one, so "long ago": on the FM-1 one touch in two had the next hint said at once, and no
  scenario could show it; older than that, a drop landing there had no strobe, RESET's clicks went back to 0. Since then the clock of a pass is read
  odd, and after the input (main.c `app_frame`, `input`): a function that reads its own and compares it with a time kept `| 1u` reads it `| 1u` too.
  `tools/san_sc.sh`'s simulator draws on the even ones, and its falls are judged as the plain one's: run both.
- The changelog, in French, is FLEXOR's Claude Doc (project 6f32699a-06f8-4eaa-a41a-6f03a8b20dc9, node 1fc2737b-3a82):
  after each release (not a TEST) add a row (everything since the last one) (version, date, what changed) above the top one and put the version in the intro's
  "LOAF BREAKER 0.9.x". Keep its first part current whenever it is relevant: the summary paragraph, "Les grandes
  étapes", and "Les modifs importantes" (where things are, what was removed or replaced, shortcuts, "À savoir").
- Identity (9 Nov 2026): its own, `FM-1_2623` (fm1.toml `id_prefix`; CHOPPAH's is FM-1_86), files `loaf-breaker*`
  (`name`: loaf-breaker.fwsc, app/build/host/loaf-breaker_host), `fmhub.json` LOAF BREAKER's (author FLEXOR). CHOPPAH
  stays credited (README, site credits, the card's text, fm1.toml). The hub checklist: docs/hub/SUBMIT.md.
- Numbers: LOAF_FROM 1.0.0 (26 Dec 2026; 0.9.101 before: 29 Nov 2026, FLEXOR: "la prochaine version ne sera pas .100 mais .101").
- Release notes (24 Nov 2026, FLEXOR: "mettre à jour aussi le github"; this session can't edit releases): docs/NEXT.md
  lists, for the players, what the next firmware release adds (not the site's changes: they go up on their own); loaf.yml puts it at the top of the release's notes (its
  comment stripped). Add a line there with each change worth telling; empty it (the comment kept) after a release.
- Testing (27 Nov 2026, FLEXOR: "la machine est testée quotidiennement et pendant les sessions de clauding"): FLEXOR
  plays every TEST on his FM-1 daily and during the sessions; no separate stabilisation phase or hand testing to
  propose, the CI's scenarios and engine tests besides.
- tools/soak.py ends with the headphones in (24 Dec 2026): a seed whose hands turned MIX › LEVELS K4 SPEAKER to OFF
  ended "silent", which is that setting, not a fault.
- Releases are automatic: every push to `loaf` is a release. Numbers A.B.C since 12 Nov 2026 (FLEXOR: "on passe en
  0.9.1"): the last `loaf-vA.B.C` tag's patch + 1 (`scripts/loaf_version.sh next`), or `./LOAF_FROM` if higher
  (1.0.0 now; then 1.0.1 ... by itself; write 1.1.0 or 2.0.0 there for a new minor or major). Before: X.YY, 0.02 to 0.267. The package's own
  number (fm1-base's X.Y.Z, two digits each) is `scripts/loaf_version.sh pkg`: 0.267 is 1.0.68, 0.9.1 is 2.9.1, 0.9.137 is 2.10.37, 1.0.0 is
  2.20.0, 1.1.0 is 2.30.0, 2.0.0 is 4.0.0 (a thousand releases a minor), always above the one before and, up to 1.7.999, among
  the hub's (`check` in CI). After 0.9.99 (28 Nov 2026, FLEXOR: "on reste en 0.9 dans tous les cas") came 0.9.100, 0.9.101 ...;
  never a 0.10.x, it would sort under them. Don't tag by hand. (`scripts/next_version.sh` and
  `VERSION` are CHOPPAH's main branch's.)
- **The 1.0** (FLEXOR, the night of 24 to 25 Dec 2026, after forty minutes on the next LOAF BREAKER and the pictures of its kick menu: "Ok c'est super
  on continue comme ça et la 1.0 sortira bien assez tôt"). **Decided on 26 Dec 2026** (FLEXOR: "Le firmware va théoriquement donc passer en 1.0 mais les vst non"):
  the new LOAF BREAKER goes out as 1.0.0, on "publie" as any release; `./LOAF_FROM` says it, so the TESTs made from VERSION 12 on are called 1.0.0 too. **The VST and VST-X keep numbers of their own**, 0.x: VST-X has its VERSION
  file, the VST gets one (its branch `next`: 0.9.138 first, then its last release's + 1; a release's title says which firmware it carries). The way back, if they change their mind: 0.9.101 in LOAF_FROM, README's
  "Status" line. What the PRD wanted before a 1.0 (M8): installs over M-VAVE's own firmware and over another one, and another firmware put back over it (done by FLEXOR with 0.9.1, 12 Nov 2026, docs/hub/SUBMIT.md; fm1-base
  has moved since, on 24 Dec: worth doing once more), an hour's play, the breaks' rights (FLEXOR answers for them).
- **Always push to GitHub after changes** (Laurens' standing rule, 4 Nov 2026): commit and push as soon as a change is
  done, before moving on: to `dev` (a TEST build for FLEXOR), never straight to `loaf` (FLEXOR, 12 Nov 2026); `loaf`
  takes dev when FLEXOR asks for a release. Work that doesn't build or fit yet goes to a branch of its own.
