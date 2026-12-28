# SPDX-License-Identifier: MPL-2.0
"""What was gained for room on 27 and 28 Dec 2026 that only an FM-1 can prove right: a line each, True or False, and nothing else to change: the others
go on without it (each was built so). docs/notes/room-cores.md, first entry: what each frees, how a fault of it would look, the order to try them in. The
C code, the simulator, the VST and the site know none of them.

On: what the CUSTOM BLACK's next pages need. Off: what nothing needs yet, so what an FM-1 needn't risk yet."""

R15 = True            # the CUSTOMs: r15 holds one address in the UI's functions (tools/outline_pass.py Block)
NEAR = True           # the CUSTOMs: functions laid to go on into one another (outline_pass.py Near)
TEXTS = True          # the CUSTOMs: the screens' texts coded in the flash (tools/text_pass.py); False: 5,640 B of them in the packed RAM image, as before
TEXTS_PUBLIC = False  # .. in the public firmware too: once an FM-1 has started a BLACK with TEXTS
SHARE = False         # the CUSTOMs: 5,376 B of SRAM shared by buffers never in use together, the saves' and the update's (tools/ram_share.py)
TAIL = False          # both: the application's slot to the end of its area, 584,336 B for 581,564 (tools/fm1_build.py)
