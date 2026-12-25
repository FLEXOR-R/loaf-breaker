#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Every name in capitals that the manual, the README and the site's pages write is a word the FM-1 writes (tests/site_words.py). No build needed.
set -e
cd "$(dirname "$0")/.."
python3 tests/site_words.py "$@"
