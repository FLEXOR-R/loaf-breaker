#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Build CHOPPAH with fm1-base (base/: run scripts/bootstrap.sh once first).
#   ./build.sh                    app/build/loaf-breaker.fwsc (the firmware package)
#   ./build.sh --release X.Y      app/build/loaf-breaker-X.Y.fwsc
#   ./build.sh --host             the host simulator: app/build/host/loaf-breaker_host
#   ./build.sh --web              the browser emulator: app/build/emu/
#   ./build.sh test               the engine's tests (plain cc, no toolchain needed)
#   ./build.sh bank               the break bank again: app/bank_data.h from breaks/breaks.txt (every build makes it
#                                 when the list, a WAV or tools/prep_breaks.py is newer)
#   ./build.sh info               what the connected FM-1 is running
#   ./build.sh flash [FILE]       install over USB-MIDI (default app/build/loaf-breaker.fwsc)
# JIELI_TOOLCHAIN, AC79_SDK and PYTHON override the defaults (~/.jieli/toolchain, ~/fw-AC79_AIoT_SDK, python3).
set -e
cd "$(dirname "$0")"
export JIELI_TOOLCHAIN="${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}"
export AC79_SDK="${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}"
PY="${PYTHON:-python3}"

bank() {   # the breaks marked * in breaks/breaks.txt -> app/bank_data.h (built into the firmware and the emulator)
    [ -f breaks/breaks.txt ] || return 0
    if ! grep -q '^\*' breaks/breaks.txt; then   # (18 Dec 2026: LOAF KICKER, no break built in: the synthesised one, its clock)
        rm -f app/bank_data.h
        echo "build.sh: no break built in"
        return 0
    fi
    if [ "$1" = force ] || [ ! -f app/bank_data.h ] ||
       [ -n "$(find breaks tools/prep_breaks.py -newer app/bank_data.h \( -name '*.wav' -o -name breaks.txt -o -name alike.txt -o -name prep_breaks.py \) | head -1)" ]; then
        echo "build.sh: the break bank, from breaks/breaks.txt"
        "$PY" tools/prep_breaks.py --list breaks/breaks.txt --break-slices 16 --transients \
            --header app/bank_data.h -o app/build/bank.bin
    fi
}

case "$1" in
    bank)
        bank force; exit ;;
    test)
        exec sh tests/engine/run.sh ;;
    info)
        exec "$PY" base/tools/fm1_install.py --info ;;
    flash)
        PKG="${2:-app/build/loaf-breaker.fwsc}"
        [ -f "$PKG" ] || { echo "build.sh: no $PKG (./build.sh first)"; exit 1; }
        echo "Installing $PKG. Keep the FM-1 plugged in and charged until it restarts."
        exec "$PY" base/tools/fm1_install.py "$PKG" ;;
esac
[ -f base/tools/build.py ] || { echo "build.sh: no fm1-base in base/ (scripts/bootstrap.sh)"; exit 1; }
bank
"$PY" -c 'import PIL' 2>/dev/null || { echo "build.sh: $PY has no Pillow (scripts/bootstrap.sh)"; exit 1; }
# CHOPPAH's update screen (app/loader/ldr_screen.c) in place of felucca-bsp's while the firmware builds: the update
# loader (which draws "UPDATING", "DO NOT UNPLUG" and the bar while the flash is rewritten) is built from felucca-bsp
# and has no hook of its own. The original is put back when the build ends, however it ends.
case "$1" in
    --host|--web) ;;
    *)
        LS=base/bsp/loader/ldr_screen.c
        if [ -f app/loader/ldr_screen.c ] && [ -f "$LS" ]; then
            mkdir -p app/build
            cp "$LS" app/build/ldr_screen.felucca.c
            # (LOAF BREAKER: its picture beside it, ldr_loaf.h, taken away again after)
            trap 'cp app/build/ldr_screen.felucca.c "$LS"; rm -f base/bsp/loader/ldr_loaf.h' EXIT
            trap 'exit 1' INT TERM
            cp app/loader/ldr_screen.c "$LS"
            [ -f app/loader/ldr_loaf.h ] && cp app/loader/ldr_loaf.h base/bsp/loader/ldr_loaf.h
        fi ;;
esac
# (27 Dec 2026) base/tools/build.py with 2,772 B more for the application: the end of its area, empty until then (tools/fm1_build.py)
"$PY" tools/fm1_build.py app "$@"
# (23 Dec 2026) tools/outline_pass.py keeps the instruction sequences that come back once: each is put back in its place and
# the image compared, instruction by instruction, with the same code sharing nothing. No package with a difference.
# (24 Dec 2026) tools/stack_calls.py: the stacks' static worst with every call counted: the build's own check misses those the
# disassembler doesn't name (about a hundred, the deepest path among them). No package over a stack or short of its margin.
# (23 Dec 2026) Its update loader, loader/ota.bin, over 20,000 B: every FM-1 out there would refuse the package (felucca-bsp
# chip/ota.c ota_stage, its error 7: 5 sectors staged, less 512 B) and nothing before it would say so. No package then.
case "$1" in
    --host|--web) ;;
    *)
        "$PY" tools/outline_check.py app/build || { rm -f app/build/*.fwsc; exit 1; }
        "$PY" tools/stack_calls.py app/build || { rm -f app/build/*.fwsc; exit 1; }
        N=$(wc -c < app/build/loader/ota.bin)
        if [ "$N" -gt 20000 ]; then
            rm -f app/build/*.fwsc
            echo "build.sh: the update loader is $N B (app/loader/, 20,000 at most): the FM-1 would refuse this update; no package"
            exit 1
        fi
        echo "  ok    update loader $N B of 20000" ;;
esac
