# Goals, ideas waiting, things to check together

(Notes for Claude sessions, by subject: CLAUDE.md has the rules and the index. Newest facts win over older ones in the same file.)

- **TRICKS: refused in the end, out of the CUSTOM BLACK** (28 Dec 2026, FLEXOR: "Supprime complètement tricks, on ne gardera pas cette page / fonctionnalité"). Not to propose again, under another name neither.
- **A TAB AFTER KICKS WHERE THE WHITE KEYS PLAY THE LITTLE EFFECTS, CUSTOM ONLY: done, TRICKS (custom.md)** (26 Dec 2026, FLEXOR: "à la place de cette page de roles, j'aimerais une page avec le même principe, mais avec ... les effets de fil ... tout ce qui est pitch dive, gate chop ... les avoir sur un
  menu où je peux les jouer avec les touches blanches. Et aussi ... comme ARP, c'est-à-dire choisir que sur telle touche j'ai un fill et sur telle touche je peux mettre un tape stop, sur l'autre un drill burst"; "que je puisse les jouer avec les touches blanches et les régler individuellement"; "pour
  l'instant, tu vas la mettre seulement dans la custom"; the name is Claude's to find, FILL says too little).
- **NEW EFFECTS FOR THE BLACK KEYS AND FOR ARP: seventeen made, in the BLACK (VERSION 23), for FLEXOR to hear (custom.md, keys.md)** (26 Dec 2026, FLEXOR, while filling the layouts' page (keys.md): "Pour l'instant, on ne fait rien, prends juste mes idées". Nothing to build nor to search before they open that session,
  which they want heavier: "peut-être que je te mette sur une session un peu plus intense en termes de moyens et de tokens"). Their words: "des touches noires comme celles de Chopa à la base, avec des effets qui seraient utiles à rajouter soit au
  kick, soit au break, soit aux deux, parce qu'il y a des effets comme le filtre, le dub, ou etc., qui seraient bien sur les deux, mais il y a des effets comme le reverse qui servent uniquement au break ... pour avoir une gamme un peu plus
  complète". "le x2, x4 et le triangle [TRI] pour le kick, ils sont dans les [ARP FX], mais il ne faut plus qu'ils soient dans les [ARP FX] et qu'ils soient remplacés par 3 [ARP FX] différents. Et pourquoi pas faire une deuxième page de [ARP FX] si on
  trouve des trucs qui sont pertinents".
  To bring to it: (1) new live effects for black keys; (2) for each, old or new, whether it goes to the KICK, the BREAK or BOTH (today VNL, FLT, NTE and the rolls choose; DUB is the break's alone); (3) X2 X4 TRI out of ARP, EFFECTS (white keys 14, 15,
  16), black keys still, three new effects in their place, and what an FM-1 that has one of them on an ARP key, a MOTION or a recorded lane then plays; (4) a second page of sixteen, only if enough of them are worth it. (Same day, FLEXOR: no second page, "Tu peux commencer à opérer": (3) done, OCTAVE SMASH LOW CUT, mix-fx.md; (1) and (2) wait, DUB on the kick too among them.) Limits: the render's block, 11 KB of
  flash in the public one, CLAUDE.md's *Not to propose again*.
- MAKE could say what a kick is made of (25 Dec 2026, found on the VST, not asked): after a restart MAKE says OWN / OWN on every kick, a new FM-1's KICK 12-20 too, which are BASE + DIRT pairs (KICK 14: TERROR + SOLID). The VST
  reads the pair back from the kick's own settings (its core/fm1sync.c `sy_half`: each list's entry against them, about 40 lines, no byte more in a save): the same here would show a new player at once what MAKE does. To weigh: its
  flash, and what K1 does at the first detent from a pair it has read (its OWN is not there to give back). Propose it with the next changes, not before FLEXOR has played VERSION 11.
- To check on the FM-1 together (5 Dec 2026, FLEXOR: "met de côté pour les choses à vérifier sur la machine et d'ici
  pas longtemps on s'occupe de faire le test ensemble"): a session with FLEXOR at his FM-1, not before he says so. The
  list: MB DRIVE and HARMONICS' CPU (SYSTEM › MIDI K3 METER: CPU with several on, the drums' labs, two cores); the MIDI
  clock in over USB (issue #6: SYNC +n MS on SYSTEM › MIDI's CLOCK IN card, steady over minutes) and CLOCK IN X2 and /2
  (issue #7); then the players' replies on those two issues (drafted for FLEXOR to approve before posting).
- Two FM-1s, theory only (15 Dec 2026, FLEXOR: "dans la théorie la plus pure ... un love breaker sur deux firmware
  qui communiquent entre eux ... pour un setup live"; "garde tout ça en mémoire ... continuons à théoriser, une machine
  break et une machine kick serait sympa"; nothing to build until he says so). Facts checked: no audio between two FM-1s
  (no audio input at all; USB audio is to a computer only: each FM-1 a sound card, a mixer or a laptop joins them); the
  TRS jack is MIDI in only (no MIDI out jack); fm1-base's USB MIDI host (fm1.toml `usb_host = true`, plat.h
  plat_usb_host, base/bsp/docs/USB_HOST.md) links two FM-1s directly, both ways, through a powered hub or powered USB-C
  adapter (the FM-1 gives no VBUS); the host then has no computer (no USB audio, site, VST) and its USB input ignores
  SysEx (notes, CCs, clock only). Measured: usb_host +3,776 B flash, +448 B RAM (the build refuses: SRAM free 2,628 of
  the 3,072 kept spare; ~450 B to free first), the link's own code besides. Without it: his gear (a USB-MIDI host box
  or a phone into the other's TRS), one way. Ideas given him: a BREAK machine and a KICK machine (his pick to theorise
  on), the break's DUCK on the other's kicks, shared SEL + ENV / KIL / pattern / tempo, the second FM-1 as a control
  surface (as CONTROLLER), the two trading bars. The split's sizes (15 Dec 2026 image): dsp kick.o 28.7 KB + its UI
  ~18 KB + tables, the drums 32.4 KB, dsp brk.o 20.6 KB, the bank 159.7 KB (five); the render's CPU kick ~46 %, break
  ~22 %, FX chain ~15 %.
  Live KITS, an idea (16 Dec 2026, FLEXOR: "un système de kit ... je choisis un paramètre et ça me choisit directement
  plein de trucs qui sont déjà faits ... un split en particulier, avec un kick en particulier, des breaks en
  particulier"; "probablement une fonction que je vais mettre dans un custom"; "il faudra réfléchir à ça"): his setup,
  two FM-1s on LOAF BREAKER on tracks 1 and 2 of a Teenage Engineering mixer (his "KO sidekick"), both on one MIDI
  clock: while one plays, pick a kit on the other quickly, to change its sound and move the live on. A kit a snapshot
  (to settle with him: the kick memory, the break(s) and their SPLIT, the BRK SEQ pattern, the pattern, maybe the FX
  chain, the layout), picked by a knob (not unnumbered keys), in at the loop's end like a break change. The 0.9.54-
  0.9.70 KITS (kick, break, tempo, pattern; ovl.c, kx2.kit) were its seed. Nothing built until he says so.
- The goal, long term (23 Dec 2026, FLEXOR): LOAF BREAKER "à terme une machine de kick ultime qui va piocher dans tous les styles de hardcore
  et qui a une versatilité et aussi une facilité relative d'utilisation ... On va faire beaucoup de sessions"; later, perhaps, other
  machines with other hardware (docs/PORTING.md).
