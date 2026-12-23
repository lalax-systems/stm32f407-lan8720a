#!/usr/bin/env python3
"""Patch the STM32duino core for the Black F407VE + LAN8720A Ethernet example.

Tested with STMicroelectronics:stm32 3.1.0 and LAN8720A modules whose PHY
address is 1 (PHYAD0 strap high).

The script is idempotent and changes these files in the installed core:

1. variants/.../variant_BLACK_F407VX.h
   Enables HAL_ETH_LEGACY_MODULE_ENABLED. The STM32Ethernet library uses the
   legacy HAL ETH API; without this define the sketch does not compile
   (ETH_InitTypeDef has no DuplexMode/Speed, HAL_ETH_ConfigMAC missing...).

2. variants/.../PeripheralPins_BLACK_F407VX.c
   Restricts PinMap_Ethernet to the RMII pins used by the LAN8720A. The stock
   table lists every MII pin and HAL_ETH_MspInit configures all of them.

3. system/STM32F4xx/stm32f4xx_hal_conf_default.h
   Changes LAN8742A_PHY_ADDRESS from 0x00U to 0x01U. Most LAN8720A modules
   answer at MDIO address 1. With address 0 the library cannot talk to the
   PHY and the MAC stays at 10 Mbps while the PHY links at 100 Mbps.

4. platform.local.txt (workaround for Arduino IDE 1.8.19)
   Arduino IDE 1.8.19's Java uploader does not expand {busybox} or
   {openocd_dir} from the STM32 core platform.txt. The file pins them to the
   local busybox and to the installed xpack-openocd tool directory.

Usage:
    python3 scripts/patch_stm32_core.py
    python3 scripts/patch_stm32_core.py --core-dir ~/.arduino15/packages/STMicroelectronics/hardware/stm32/3.1.0
"""

import argparse
import os
import re
import shutil
import sys
from pathlib import Path

VARIANT_SUBDIR = Path("variants/STM32F4xx/F407V(E-G)T_F417V(E-G)T")
VARIANT_H = "variant_BLACK_F407VX.h"
PINMAP_C = "PeripheralPins_BLACK_F407VX.c"
HAL_CONF = Path("system/STM32F4xx/stm32f4xx_hal_conf_default.h")

MII_ONLY_PINS = {
    "PA_0", "PA_3", "PB_0", "PB_1", "PB_5",
    "PB_8", "PB_10", "PC_2", "PC_3", "PE_2",
}

ETH_BLOCK = (
    "#if !defined(HAL_ETH_MODULE_DISABLED)\n"
    "  #define HAL_ETH_LEGACY_MODULE_ENABLED\n"
    "#endif\n"
)


def version_key(path: Path):
    parts = re.findall(r"\d+", path.name)
    return tuple(int(p) for p in parts) if parts else (0,)


def find_core_dir(explicit: str | None) -> Path:
    if explicit:
        core = Path(explicit).expanduser().resolve()
        if not (core / "boards.txt").exists():
            sys.exit(f"error: {core} does not look like an STM32 core (boards.txt missing)")
        return core

    base = Path.home() / ".arduino15/packages/STMicroelectronics/hardware/stm32"
    candidates = [p for p in base.glob("*") if (p / "boards.txt").exists()]
    if not candidates:
        sys.exit(
            "error: STM32duino core not found under "
            f"{base}. Install it from the Arduino Boards Manager first."
        )
    candidates.sort(key=version_key)
    return candidates[-1]


def patch_variant_header(core: Path) -> str:
    path = core / VARIANT_SUBDIR / VARIANT_H
    text = path.read_text()

    if "HAL_ETH_LEGACY_MODULE_ENABLED" in text:
        return f"already patched: {path}"
    if "HAL_ETH_MODULE_ENABLED" in text:
        return f"already has HAL_ETH_MODULE_ENABLED (check manually): {path}"

    anchor = "#if !defined(HAL_SD_MODULE_DISABLED)\n  #define HAL_SD_MODULE_ENABLED\n#endif"
    if anchor in text:
        text = text.replace(anchor, ETH_BLOCK + anchor, 1)
    else:
        anchor = "/* Extra HAL modules */\n"
        if anchor not in text:
            sys.exit(f"error: could not find an insertion point in {path}")
        text = text.replace(anchor, anchor + ETH_BLOCK, 1)

    path.write_text(text)
    return f"patched: {path}"


def patch_pinmap(core: Path) -> str:
    path = core / VARIANT_SUBDIR / PINMAP_C
    lines = path.read_text().splitlines(keepends=True)

    start = end = None
    for i, line in enumerate(lines):
        if "PinMap_Ethernet[]" in line and "{" in line:
            start = i
        elif start is not None and line.strip().startswith("};"):
            end = i
            break
    if start is None or end is None:
        sys.exit(f"error: PinMap_Ethernet not found in {path}")

    changed = False
    for i in range(start + 1, end):
        stripped = lines[i].lstrip()
        if stripped.startswith("//"):
            continue
        if not stripped.startswith("{"):
            continue
        m = re.match(r"\{([A-Za-z0-9_]+),", stripped)
        if not m or m.group(1) not in MII_ONLY_PINS:
            continue
        indent = lines[i][: len(lines[i]) - len(stripped)]
        lines[i] = indent + "// " + stripped
        changed = True

    if not changed:
        return f"already patched: {path}"
    path.write_text("".join(lines))
    return f"patched: {path}"


def patch_hal_conf(core: Path) -> str:
    path = core / HAL_CONF
    text = path.read_text()

    if re.search(r"#define\s+LAN8742A_PHY_ADDRESS\s+0x0*1U", text):
        return f"already patched: {path}"

    new_text, n = re.subn(
        r"#define\s+LAN8742A_PHY_ADDRESS\s+0x0*0U",
        "#define LAN8742A_PHY_ADDRESS            0x01U",
        text,
        count=1,
    )
    if n == 0:
        sys.exit(f"error: LAN8742A_PHY_ADDRESS 0x00U not found in {path}")
    path.write_text(new_text)
    return f"patched: {path}"


def patch_platform_local(core: Path) -> str:
    lines = []

    busybox = "/usr/bin/busybox" if Path("/usr/bin/busybox").exists() else shutil.which("busybox")
    if busybox:
        lines.append(f"busybox={busybox}")

    tools_base = Path.home() / ".arduino15/packages/STMicroelectronics/tools/xpack-openocd"
    openocd_dirs = sorted(
        (p for p in tools_base.glob("*") if (p / "bin/openocd").exists()),
        key=version_key,
    )
    if openocd_dirs:
        openocd_dir = str(openocd_dirs[-1])
        lines.append(f"openocd_dir={openocd_dir}")
        lines.append(f"tools.openocd_upload.path={openocd_dir}")

    if not lines:
        return "skipped: no busybox/xpack-openocd found (IDE 1.8.19 workaround not written)"

    path = core / "platform.local.txt"
    content = "\n".join(lines) + "\n"
    if path.exists() and path.read_text() == content:
        return f"up to date: {path}"
    path.write_text(content)
    return f"written: {path}"


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--core-dir", help="STM32 core directory (autodetected if omitted)")
    args = parser.parse_args()

    core = find_core_dir(args.core_dir)
    print(f"STM32 core: {core}")

    for fn in (patch_variant_header, patch_pinmap, patch_hal_conf, patch_platform_local):
        print(" -", fn(core))

    print("\nDone. Restart the Arduino IDE before compiling/uploading.")


if __name__ == "__main__":
    main()
