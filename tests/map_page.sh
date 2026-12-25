#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The site's control map (app/site/controlmap.html, PAGES) held to the firmware: every page, tab and part of the host simulator walked with a
# hand's gestures, its four cards' names compared with the map's, both ways (tests/map_page.mjs). Needs ./build.sh --host; no browser.
#   tests/map_page.sh      SEEN=1: prints what the FM-1 says, page by page
set -e
cd "$(dirname "$0")/.."
timeout -k 5 300 node tests/map_page.mjs
