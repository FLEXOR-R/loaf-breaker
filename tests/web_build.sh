#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The emulator of the site (base/web/emu, the app in the browser) is built by the CI at a release alone, with Emscripten: a line that the FM-1 and
# the simulator take and the browser's build doesn't would be found on the day of the release (24 Dec 2026: ui/page.c named the framing check's
# own words, which the browser's build hasn't). The same code read by the plain compiler, half a second, nothing built. Needs ./build.sh --host
# (app/build/gen, and the simulator for the second check). The emulator itself: ./build.sh --web.
#   tests/web_build.sh
set -e
cd "$(dirname "$0")/.."
cc -fsyntax-only -w -std=gnu99 -DPLAT_HOST -DPLAT_WEB -DFM1B_MIRROR=1 -DFM1B_BACKUP=1 -Ibase/host -Ibase/device -Ibase/include -Ibase/lib \
    -Iapp -Iapp/dsp -Iapp/build/gen base/web/emu/emu_web.c
echo "web_build: the browser's build takes the app"

# And the simulator: base's plat_host.c defines __attribute__ away before it reads the app, so a system header that an app file is the first to
# include (25 Dec 2026: <unistd.h>, for a scenario's command) gives its inline functions out as the simulator's own, each calling itself: read,
# confstr .. Under the sanitizers it then hung before its first line. None of the C library's names may be the simulator's. (Declare by hand
# what is needed: ui/studio.c, fork.)
L=$(cc -print-file-name=libc.so.6)
if [ -f "$L" ]; then
    O=app/build/web_build
    mkdir -p "$O"
    nm -D --defined-only "$L" | awk '{sub(/@.*/, "", $3); print $3}' | sort -u > "$O/libc"
    nm app/build/host/loaf-breaker_host | awk '$2 == "T" {print $3}' | sort -u > "$O/host"
    [ -s "$O/libc" ] && [ -s "$O/host" ] || { echo "web_build: no names read"; exit 1; }
    B=$(comm -12 "$O/libc" "$O/host" | tr '\n' ' ')
    rm -rf "$O"
    [ -z "$B" ] || { echo "web_build: the simulator has the C library's own names: $B"; exit 1; }
    echo "web_build: the simulator gives out none of the C library's names"
fi
