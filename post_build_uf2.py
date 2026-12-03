#!/usr/bin/env python3
"""
Post-build script for RP2040 (Raspberry Pi Pico W) environments.

The ESP32 boards use post_build_merge.py to produce *_factory.bin files. The
Pico flashes a single .uf2 file instead (hold BOOTSEL, plug in USB, copy the
file onto the RPI-RP2 drive), so this copies it into firmware/<version>/ next
to the ESP32 images, named after the environment.
"""

import shutil
import subprocess
from pathlib import Path

Import("env")


def firmware_version():
    try:
        r = subprocess.run(["git", "describe", "--tags", "--dirty"], stdout=subprocess.PIPE,
                           text=True, cwd=env.subst("$PROJECT_DIR"))
        if r.returncode == 0 and r.stdout.strip():
            return r.stdout.strip().replace("Release", "").replace("release", "")
    except Exception:
        pass
    return "dev"


def copy_uf2(source, target, env):
    build_dir = Path(env.subst("$BUILD_DIR"))
    uf2 = build_dir / "firmware.uf2"
    if not uf2.exists():
        print(f"UF2 not found: {uf2}")
        return
    out_dir = Path(env.subst("$PROJECT_DIR")) / "firmware" / firmware_version()
    out_dir.mkdir(parents=True, exist_ok=True)
    dest = out_dir / f"{env.subst('$PIOENV')}_firmware.uf2"
    shutil.copy2(uf2, dest)
    print(f"UF2 firmware: {dest}")


# The platform writes firmware.uf2 in a post-action on the ELF; ours is added
# later (post: script), so it runs after the UF2 exists.
env.AddPostAction("$BUILD_DIR/${PROGNAME}.elf", copy_uf2)
