#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""base/tools/build.py with the application's slot carried to the end of its area (27 Dec 2026). build.sh calls it, same arguments.

The flash gives the application [0x4000, 0x93000). fm1-base's package (fm1pkg_make.py) puts there the area's directory, app.bin in a slot of
581,564 B, then JieLi's two small files that its directory names (cfg_tool.bin, cfg/eq_cfg_hw.bin: 1,102 B with their heads, which nothing of
ours reads), then nothing: 2,774 B of 0xFF up to 0x93000. Here the two files are at the very end and the slot is what is left before them:
584,336 B. The same area, the same files, the same heads, their offsets and CRCs counted by the same function; the update loader writes the
same sectors with the same length. fm1-base's own longer areas (fm1.toml app_end) move the same files the same way.

After a build for the FM-1 the package is read back as the FM-1's boot code will (check()): no package with a doubt."""
import runpy
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "base" / "tools"))
import fm1pkg_make as pk  # noqa: E402
import room_on            # noqa: E402

FILES = ("cfg_tool.bin", "cfg/eq_cfg_hw.bin")


def app_slot(app_hi):
    """app.bin's room: the area less its directory, the two files and the second one's two heads (32 B each), to a word"""
    return (app_hi - 0x4000 - pk.APP_HEAD - 0x40 - sum(len(pk.sdk_file(f)) for f in FILES)) & ~3


def head(b):
    """a 32-byte head: its size field and its name; its CRC right"""
    if struct.unpack_from("<H", b)[0] != pk.crc16(b[2:32]):
        raise SystemExit("fm1_build: a head's CRC in the package")
    return struct.unpack_from("<HIIBBH16s", b, 2)


def check(pkg, img, app_hi=pk.FLASH_SIZE):
    """the package's flash.bin: the application's area whole, up to app_hi and no further, each file where its head says and right"""
    raw = b"".join(pkg[i * 0x30:i * 0x30 + 0x2F] for i in range(20)) + pkg[20 * 0x30:]
    e = bytearray(raw[0x40:0x90])
    pk.enc(e, 0, 0x50)
    typ, _, crc, _, off, size, _ = struct.unpack_from("<HHHHIII", e)
    fl = bytearray(raw[off:off + size])
    if typ or size != app_hi or pk.crc16(fl) != crc:
        raise SystemExit("fm1_build: the package's flash.bin")
    area = fl[0x4000:]
    end = 0x4000 + pk.APP_HEAD + app_slot(size) + 0x40 + sum(len(pk.sdk_file(f)) for f in FILES)
    if any(b != 0xFF for b in fl[end:]):
        raise SystemExit("fm1_build: bytes after the application's area")
    pk.sfc(area, 0, end - 0x4000, 0, pk.KEY)
    crc, at, n, *_, name = head(area)
    if (at, name[:14]) != (0x02000120, b"app_area_head\0") or pk.crc16(area[32:n]) != crc:
        raise SystemExit("fm1_build: the application's area")
    crc, at, size, *_ = head(area[32:])
    if at != pk.APP_HEAD or area[at:at + size] != img + b"\xFF" * (size - len(img)) or pk.crc16(area[at:at + size]) != crc:
        raise SystemExit("fm1_build: app.bin")
    crc, at, size, *_ = head(area[64:])
    if at + size != n or area[at:n] != pk.sdk_file(FILES[0]) or pk.crc16(area[at:n]) != crc:
        raise SystemExit("fm1_build: cfg_tool.bin")
    crc, at, size, *_ = head(area[n:])
    if pk.crc16(area[n + at:n + size]) != crc or area[n + size - len(pk.sdk_file(FILES[1])):n + size] != pk.sdk_file(FILES[1]):
        raise SystemExit("fm1_build: eq_cfg_hw.bin")
    print(f"  ok    the application's area, read back: a slot of {app_slot(app_hi)} B, {app_slot(app_hi) - len(img)} B of it free")


if __name__ == "__main__":
    if room_on.TAIL:             # (False: base/tools/build.py as it is, the slot of 581,564 B)
        pk.app_slot = app_slot
        image, ufw = pk.flash_image, pk.ufw
        apps = []

        def flash_image(app, key, app_hi=pk.FLASH_SIZE):
            apps.append((app, app_hi))
            return image(app, key, app_hi)

        def package(*a, **k):
            pkg = ufw(*a, **k)
            check(pkg, *apps[-1])     # (before build.py writes it: a doubt leaves no package)
            return pkg

        pk.flash_image, pk.ufw = flash_image, package
    sys.argv[0] = str(ROOT / "base" / "tools" / "build.py")
    runpy.run_path(sys.argv[0], run_name="__main__")
