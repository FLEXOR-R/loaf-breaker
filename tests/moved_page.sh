#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The site's "What moved" page (app/site/moved.html), in Chromium at a computer's and a phone's width (tests/moved_page.mjs): every page and knob
# of 0.9.137 (tests/moved_old.txt) typed finds its line, every place it names is on the control map. The site's own pages built first
# (tools/site_style.py on a bare site). Needs Playwright with its Chromium; without it, it says so and passes.
#   tests/moved_page.sh
set -e
cd "$(dirname "$0")/.."
if ! node -e "require('playwright')" 2>/dev/null; then
    echo "moved_page: no Playwright here, skipped"
    exit 0
fi
S=app/build/moved_site
rm -rf "$S"; mkdir -p "$S"
cp -r app/site/img "$S/"
python3 -c 'import sys, pathlib; sys.path.insert(0, "tools"); import site_style as s; s.page_of(pathlib.Path(sys.argv[1]), "moved", "Moved")' "$S"
timeout -k 5 200 node tests/moved_page.mjs "$S"
rm -rf "$S"
