#!/usr/bin/env python3
"""Check the two images post_build_merge.py writes for one board.

post_build_merge.py only prints a warning when a part is missing or does not
fit, so a build can succeed and still leave an image that will not boot.

Usage: check_firmware.py <env>   (run from the project root after `pio run`)
"""

import configparser
import struct
import sys
from pathlib import Path

PARTITION_TABLE = 0x8000
APP = 0x10000
IMAGE_MAGIC = 0xE9
# Chip id (byte 12 of an image header) -> where the ROM looks for the bootloader
BOOTLOADER_OFFSET = {0x00: 0x1000, 0x02: 0x1000, 0x05: 0x0, 0x09: 0x0}


def first_app_partition(factory):
    """Return (offset, size) of the first app partition in the merged image."""
    for pos in range(PARTITION_TABLE, PARTITION_TABLE + 0xC00, 32):
        entry = factory[pos:pos + 32]
        if entry[:2] != b"\xaa\x50":
            break
        if entry[2] == 0x00:
            return struct.unpack("<II", entry[4:12])
    return None


def has_dashboard(env):
    config = configparser.ConfigParser(strict=False, interpolation=None)
    config.read("platformio.ini")
    flags = config[f"env:{env}"].get("build_flags", "").splitlines()
    return any("ENABLE_WEBUI" in f for f in flags if not f.strip().startswith((";", "#")))


def check(env, root=Path("firmware")):
    images = {}
    for kind in ("factory", "firmware"):
        found = list(root.glob(f"*/{env}_{kind}.bin"))
        if len(found) != 1:
            return [f"expected one {env}_{kind}.bin under {root}/, found {len(found)}"]
        images[kind] = found[0].read_bytes()
    factory, app = images["factory"], images["firmware"]

    if len(app) < 16 or app[0] != IMAGE_MAGIC:
        return ["the firmware is not an ESP32 app image"]

    errors = []
    chip = app[12]
    offset = BOOTLOADER_OFFSET.get(chip)
    if offset is None:
        errors.append(f"unknown chip id {chip:#x}")
    elif factory[offset:offset + 1] != bytes([IMAGE_MAGIC]) or factory[offset + 12] != chip:
        errors.append(f"no matching bootloader at {offset:#x} in the factory image")

    partition = first_app_partition(factory)
    if partition is None:
        errors.append("no app partition in the factory image")
    elif partition[0] != APP:
        errors.append(f"first app partition is at {partition[0]:#x}, not {APP:#x}")
    elif len(app) > partition[1]:
        errors.append(f"the firmware ({len(app)} bytes) exceeds its partition ({partition[1]})")

    if factory[APP:APP + len(app)] != app:
        errors.append("the factory image does not contain the whole firmware")
    if has_dashboard(env) and b"api/status" not in app:
        errors.append("ENABLE_WEBUI is set but the web dashboard is missing")
    return errors


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    problems = check(sys.argv[1])
    for problem in problems:
        print(f"::error::{sys.argv[1]}: {problem}")
    if problems:
        sys.exit(1)
    print(f"{sys.argv[1]}: images OK")
