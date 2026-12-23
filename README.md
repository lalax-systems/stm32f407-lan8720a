# STM32F407 (Black F407VE) + LAN8720A — Ethernet, web server & examples

Working project for the **MCUDev Black F407VE** board (STM32F407VET6,
Cortex-M4F @ 168 MHz, 512 KB flash, 128 KB SRAM + 64 KB CCM) with a
**LAN8720A** Ethernet module over **RMII**.

It also serves a **real-time web dashboard** (self-contained HTML/CSS/JS in
flash, no external assets) with chip telemetry and PWM LED control, plus a JSON
API (`/api/status`, `/api/led`).

Tested with: STM32duino core 3.1.0, STM32duino LwIP 2.2.1, STM32duino
STM32Ethernet 1.6.1, Arduino IDE 1.8.19 / arduino-cli 1.5.1, pyOCD 0.47.0,
OpenOCD 0.12.0 and xpack-openocd 0.12.0+dev (bundled with the core),
CMSIS-DAP "Keil ULINK2 CMSIS-DAP" clone (FW 1.0).

## Contents

- `ethernet_test/` — STM32duino sketch: DHCP client with static fallback
  (`192.168.1.177`), HTTP dashboard, JSON API and PWM LED control on port 80.
- `scripts/patch_stm32_core.py` — idempotent core patches required for this
  board + LAN8720A and for Arduino IDE 1.8.19 uploads.
- `openocd.cfg` — OpenOCD SWD configuration.
- `docs/images/` — setup photos and dashboard screenshot.

## Wiring (LAN8720A module labels → STM32F407)

| LAN8720A | STM32F407 | RMII signal |
|---|---|---|
| TX-EN | PB11 | ETH_RMII_TX_EN |
| TX0 | PB12 | ETH_RMII_TXD0 |
| TX1 | PB13 | ETH_RMII_TXD1 |
| RX0 | PC4 | ETH_RMII_RXD0 |
| RX1 | PC5 | ETH_RMII_RXD1 |
| CRS | PA7 | ETH_RMII_CRS_DV (shared with LED D3, remove R14) |
| nINT/REFCLK | PA1 | ETH_RMII_REF_CLK (50 MHz output from PHY) |
| MDIO | PA2 | MDIO |
| MDC | PC1 | MDC |
| VCC | 3V3 | power |
| GND | GND | common ground |
| NC | — | not connected |

Notes: the module must output 50 MHz on `nINT/REFCLK`; PB12/PB13/PC5 are also
connected to the TFT connector, so don't use the TFT at the same time. The
tested module answers at **PHY address 1** (`PHYID1=0x0007`, `PHYID2=0xC0F1`).

## Gallery

| | |
|---|---|
| <img src="docs/images/board-f407ve-connected.jpg" width="320" alt="Black F407VE wired to LAN8720A"> | <img src="docs/images/lan8720a-module.jpg" width="320" alt="LAN8720A module with Ethernet cable"> |
| *Black F407VE wired to the LAN8720A, LEDs on* | *LAN8720A module with the Ethernet cable connected* |
| <img src="docs/images/setup-overview.jpg" width="320" alt="Setup overview"> | <img src="docs/images/setup-overview-2.jpg" width="320" alt="Setup overview with CMSIS-DAP probe"> |
| *Complete setup: board, module and CMSIS-DAP probe* | *Another overview* |
| <img src="docs/images/cmsis-dap-probe.jpg" width="320" alt="CMSIS-DAP probe (Keil ULINK2 clone)"> | <img src="docs/images/board-f407ve-jtag.jpg" width="320" alt="Black F407VE with flat SWD/JTAG cable"> |
| *CMSIS-DAP probe "Keil ULINK2 CMSIS-DAP"* | *Black F407VE with the SWD/JTAG ribbon connected* |

![Web dashboard served by the board](docs/images/dashboard.png)

*Dashboard served by the STM32F407 (real screenshot): network, internal temperature, VDDA, PWM LED D2 and MCU info.*

## Quick start (Arduino IDE / arduino-cli)

1. Add the STM32 boards URL and install core 3.1.0:
   `https://github.com/stm32duino/BoardManagerFiles/raw/main/package_stmicroelectronics_index.json`
2. Install libraries **STM32duino LwIP** (2.2.1) and **STM32duino
   STM32Ethernet** (1.6.1).
3. Apply the core patches:

   ```bash
   python3 scripts/patch_stm32_core.py
   ```

4. In Arduino IDE select: *Generic STM32F4 series* → *Black F407VE* →
   *Upload method: OpenOCD DapLink (SWD)* → *USB support: Enabled (generic
   'Serial')*. Upload `ethernet_test/ethernet_test.ino` and open Serial Monitor
   at 115200.
5. Direct PC connection: set the PC Ethernet interface to `192.168.1.100/24`
   and test:

   ```bash
   ping 192.168.1.177
   curl http://192.168.1.177/
   ```

   Connected to a router instead, the board gets an IP via DHCP and prints it
   on the Serial Monitor.

## Web dashboard & API

Open `http://192.168.1.177/` in a browser. The self-contained page polls
`/api/status` every second and shows link/IP/MAC, request latency, **internal
chip temperature** (calibrated with `TS_CAL1`/`TS_CAL2`, compensated with
`VREFINT`), **VDDA** derived from VREFINT, uptime, HTTP request counter, a
temperature sparkline, the 96-bit UID, flash size, device ID and a **PWM
brightness slider for LED D2 (PA6, TIM3, active-low)**. D3 (PA7) is used by
`CRS_DV` and is not available as GPIO.

| Method | Path | Description |
|---|---|---|
| `GET` | `/` | HTML dashboard (CSS/JS embedded in flash) |
| `GET` | `/api/status` | JSON: `ip`, `mac`, `link`, `uptime_ms`, `temp_c`, `vdda_v`, `led_brightness`, `requests`, `uid`, `flash_kb`, `device_id` |
| `GET` | `/api/led?b=0..100` | Set LED D2 PWM brightness (also accepts `on=1` / `on=0`) |
| `GET` | `/favicon.ico` | `204 No Content` |

Example `/api/status`:

```json
{"ip":"192.168.1.177","mac":"02:00:00:12:34:56","link":true,"uptime_ms":11882,"temp_c":30.5,"vdda_v":3.29,"led_brightness":0,"requests":1,"uid":"001D001F3336471636363339","flash_kb":512,"device_id":"413"}
```

Decimal values are formatted with integer math (`formatFixed`) because
Newlib Nano's `snprintf` does not implement `%f` by default.

Alternative with arduino-cli + pyOCD:

```bash
arduino-cli compile --fqbn "STMicroelectronics:stm32:GenF4:pnum=BLACK_F407VE,usb=CDCgen" \
  --build-path build ethernet_test
python3 -m venv ~/.local/share/pyocd-venv
~/.local/share/pyocd-venv/bin/pip install pyocd
~/.local/share/pyocd-venv/bin/pyocd pack install STM32F407VETx
~/.local/share/pyocd-venv/bin/pyocd flash --target stm32f407vetx build/ethernet_test.ino.elf
```

## Core patches (what and why)

| Core file | Change | Why |
|---|---|---|
| `variant_BLACK_F407VX.h` | `#define HAL_ETH_LEGACY_MODULE_ENABLED` | STM32Ethernet uses the legacy HAL ETH API; otherwise it does not compile. |
| `PeripheralPins_BLACK_F407VX.c` | Keep only the 9 RMII pins in `PinMap_Ethernet` | `HAL_ETH_MspInit()` configures every pin in the map; the stock table includes all MII pins. |
| `system/STM32F4xx/stm32f4xx_hal_conf_default.h` | `LAN8742A_PHY_ADDRESS` `0x00U` → `0x01U` | The LAN8720A responds at MDIO address 1; with 0 the MAC stays at 10 Mbps while the PHY links at 100 Mbps and ping fails. |
| `platform.local.txt` | `busybox`, `openocd_dir`, `tools.openocd_upload.path` absolute paths | Arduino IDE 1.8.19's Java uploader does not expand `{busybox}`/`{openocd_dir}` from STM32 core 3.x `platform.txt`. |

## OpenOCD / flashing notes

- `openocd.cfg` uses `interface/cmsis-dap.cfg`, SWD, `target/stm32f4x.cfg` at
  500 kHz. Example: `openocd -f openocd.cfg` (GDB :3333, telnet :4444).
- With the tested CMSIS-DAP clone, JTAG DAP transactions failed
  (`Invalid ACK (4)`); SWD works.
- The distro OpenOCD 0.12.0 crashed when writing flash through this clone
  (`CMSIS-DAP transfer count mismatch`); use **pyOCD** or the bundled
  xpack-openocd 0.12.0+dev from the STM32 core (Arduino IDE *OpenOCD DapLink*).
- Optional USB DFU (no debug): on header J3, jumper **BT0 ↔ 3V3** (the 3V3 row
  right above) and **BT1 ↔ GND** (the GND row right below), reset → device
  `0483:df11`; flash a `.bin` at `0x08000000` with `dfu-util`; then jumper
  BT0/BT1 back to GND and reset. Useful to recover the board if an SWD flash is
  interrupted and leaves the flash corrupted.

## Troubleshooting highlights

- `{busybox}` / `{openocd_dir}` errors in Arduino IDE 1.8.19 → rerun
  `scripts/patch_stm32_core.py`.
- PHY not answering MDIO → check 3.3 V/GND, MDC→PC1, MDIO→PA2. MDIO registers:
  `ETH_MACMIIAR` at `0x40028010` (PA bits 15:11, MR bits 10:6),
  `ETH_MACMIIDR` at `0x40028014`.
- No `/dev/ttyACM` → use a data-capable USB cable and enable USB support
  *Enabled (generic 'Serial')*.
- Ethernet links at 100 Mbps but ping fails → PHY address mismatch (patch it to
  address 1).
- `temp_c` / `vdda_v` empty in JSON → Newlib Nano `%f` issue; the sketch uses
  `formatFixed()` with integers.
- Board stops responding after an interrupted SWD flash → flash may be
  corrupted; recover through USB DFU (`0483:df11` + `dfu-util`).
- Board does not boot with BT0/BT1 jumpers removed → BOOT0 floats; jumper
  BT0/BT1 to GND for normal flash boot.

## License

MIT — see `LICENSE`.
