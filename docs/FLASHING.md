# Installing LOAF BREAKER, and going back

**The easy way is the site**: [Install](https://flexor-r.github.io/loaf-breaker/install/), in Chrome or Edge, the FM-1 plugged in by USB.
It installs, updates, and puts an older version or M-VAVE's own firmware back. This page is for the command line, and for when something goes wrong.

The FM-1 has a single flash bank and no debug header: a write cut off half way is finished by installing again, but do charge it first and
don't unplug it while the screen says DO NOT UNPLUG.

## Before the first install

1. **Charge the FM-1**, and use a USB-C cable that carries data, straight into the computer (no hub).
2. **You had LOAF BREAKER already?** [Back up](https://flexor-r.github.io/loaf-breaker/backup/) what it holds. An update keeps it; the file is for the day something goes wrong.
3. **What is on it now?** `./build.sh info` says:
   - `FM-1_0xx`: M-VAVE's own firmware. Install over it.
   - `FM1_OFFICIAL_OPEN`, `FM1_COMMUNITY_nn`, `FM-1_80000xx`: M-VAVE's FM1 Open, which takes M-VAVE's packages only. **Put M-VAVE's original back
     first**: their workbench (`open.m-vave.com/fm1-workbench`), Device update, Recovery & force update, *Restore original*.
   - `FM-1_2623...`: LOAF BREAKER (`FM-1_2623022000` is 1.0.0). Another firmware built on Felucca or fm1-base: install over it.

## Install

A release's file, from [the releases](https://github.com/FLEXOR-R/loaf-breaker/releases):

```
python3 base/tools/fm1_install.py loaf-breaker-A.B.C.fwsc
```

Your own build:

```
./build.sh            # app/build/loaf-breaker.fwsc
./build.sh flash      # the same installer, on that file
```

The installer finds the FM-1 over USB MIDI, starts the update loader, writes the package, waits for the restart and checks the identity. Don't
unplug until it says `done`. If the firmware on it can't be reached, put the FM-1 in **update mode**: hold **OCT− and OCT+ for 5 seconds**, then run it again.

## Back to M-VAVE's firmware

On the FM-1, GLO › RESET › WIPE MEMORY first: it leaves the memory blank for the next firmware (what you saved is erased: back it up).
Then the Install page, or M-VAVE's workbench (above), puts the original back.

## If something goes wrong

| What you see | What to do |
| --- | --- |
| It fails to start twice in a row | It comes up in **safe mode**, where the installer still reaches it: install LOAF BREAKER again, or another version |
| A crash screen, with lines of figures | Press a key: it restarts. A photo of the screen in [an issue](https://github.com/FLEXOR-R/loaf-breaker/issues) says where it happened |
| The install stopped half way | Run the same install again: it finishes what was cut off |
| Nothing on screen, but USB shows `4C4A:8057` | The chip's own update mode: `base/bsp/tools/fm1_rescue.sh`, on a Mac, puts M-VAVE's firmware back |
| Nothing at all | The [FM-1-RE recovery notes](https://github.com/AL-255/FM-1-RE) |
