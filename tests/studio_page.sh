#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The Studio (app/site/editor.html, editor.js, editor_now.js, editor_x.js) end to end, in Chromium at a computer's size, its Web
# MIDI wired to the host simulator as an FM-1 over USB (tests/studio_page.mjs, tests/studio_sim.mjs): connect, every button and tab, the
# values turned, the settings only the Studio turns, the pads, PLAY, the Studio X, an FM-1 whose names are markup; a screenshot of each
# page. The site's pages built first (tools/site_style.py on a bare site). Needs ./build.sh --host and Playwright with its Chromium;
# without Playwright it says so and passes. STUDIO_HOST: another simulator (0.9.137's, 0.9.138's, a CUSTOM's); STUDIO_TIME=1: the seconds.
#   tests/studio_page.sh
set -e
cd "$(dirname "$0")/.."
if ! node -e "require('playwright')" 2>/dev/null; then
    echo "studio_page: no Playwright here, skipped"
    exit 0
fi
O=app/build/studio
S="$O/site"
mkdir -p "$S"
cp -r app/site/img "$S/"
python3 tools/site_style.py "$S" > /dev/null
timeout -k 5 400 node tests/studio_page.mjs "$S" "$O"
