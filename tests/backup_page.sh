#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The site's Backup page (base/web/backup, dressed by tools/site_style.py) asks before a restore where the file's breaks have other numbers
# than the FM-1's, a CUSTOM's file on everybody's version and the other way round, and only there: tests/backup_page.mjs, in Chromium, on
# the host simulator. Needs ./build.sh --host and Playwright; without Playwright it says so and passes. STUDIO_HOST: another simulator.
#   tests/backup_page.sh
set -e
cd "$(dirname "$0")/.."
if ! node -e "require('playwright')" 2>/dev/null; then
    echo "backup_page: no Playwright here, skipped"
    exit 0
fi
O=app/build/backup_page
S="$O/site"
rm -rf "$O"; mkdir -p "$S/backup"
cp -r app/site/img base/web/fonts "$S/"
python3 - "$S" <<'P'
import sys
from pathlib import Path
sys.path[:0] = ["base/tools", "tools"]
import make_site, site_style
S = Path(sys.argv[1])
(S / "backup/index.html").write_text(make_site.tool_pages("app")["backup/index.html"], encoding="utf-8")
site_style.rebrand(S)
site_style.backup(S)
P
timeout -k 5 200 node tests/backup_page.mjs "$S" "$O"
