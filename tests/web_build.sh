#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The emulator of the site (base/web/emu, the app in the browser) is built by the CI at a release alone, with Emscripten: a line that the FM-1 and
# the simulator take and the browser's build doesn't would be found on the day of the release (24 Dec 2026: ui/page.c named the framing check's
# own words, which the browser's build hasn't). The same code read by the plain compiler, half a second, nothing built. Needs ./build.sh --host
# (app/build/gen). The emulator itself: ./build.sh --web.
#   tests/web_build.sh
set -e
cd "$(dirname "$0")/.."
cc -fsyntax-only -w -std=gnu99 -DPLAT_HOST -DPLAT_WEB -DFM1B_MIRROR=1 -DFM1B_BACKUP=1 -Ibase/host -Ibase/device -Ibase/include -Ibase/lib \
    -Iapp -Iapp/dsp -Iapp/build/gen base/web/emu/emu_web.c
echo "web_build: the browser's build takes the app"
