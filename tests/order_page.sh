#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The BREAKS page's order on ALGORITHM (1 Dec 2026) in Chromium against an FM-1 stand-in (tests/order_page.mjs): drag
# and drop, save, by tempo, as built. The site's pages built first (tools/site_style.py on a bare site). Needs
# Playwright with its Chromium; without it says so and passes. The firmware's side: tests/break_order.sh.
#   tests/order_page.sh
set -e
cd "$(dirname "$0")/.."
if ! node -e "require('playwright')" 2>/dev/null; then
    echo "order_page: no Playwright here, skipped"
    exit 0
fi
O=app/build/order
S="$O/site"
rm -rf "$S"
mkdir -p "$S"
cp -r app/site/img "$S/img"
python3 tools/site_style.py "$S" > /dev/null
timeout -k 5 120 node tests/order_page.mjs "$S" "$O"
