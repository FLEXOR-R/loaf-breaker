# SPDX-License-Identifier: MPL-2.0
"""What was gained for room on 27 and 28 Dec 2026 that only an FM-1 can prove right: a line each, False (or 0) takes it out of the next build, nothing
else to change; the others go on without it. In the order to try them, the one most likely to be at fault first (docs/notes/room-cores.md says what each
does, what it frees and how a fault of it would look). The C code, the simulator, the VST and the site don't know any of them."""

R15 = True           # the CUSTOMs: r15 holds one address in the UI's functions (tools/outline_pass.py Block, KEPT)
NEAR = True          # the CUSTOMs: functions laid to go on into one another (outline_pass.py Near)
TEXTS = True         # the CUSTOMs: the screens' texts coded in the flash (tools/text_pass.py); False: 14,500 B of them in the packed RAM image
TEXTS_PUBLIC = True  # .. in the public firmware too; False: plain in the flash
SHARE = True         # the CUSTOMs: buffers never in use together share their SRAM (tools/ram_share.py)
TAIL = True          # both: the application's slot to the end of its area, 584,336 B (tools/fm1_build.py); False: 581,564
