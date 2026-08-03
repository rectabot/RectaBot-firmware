# RectaBot Firmware (grblHAL fork)

**grblHAL fork with RectaBot v1.0 board configuration for RP2350B (QFN-80).**

This is a fork of [grblHAL/RP2040](https://github.com/grblHAL/RP2040) with custom board map
and configuration for the **RectaBot v1.0** CNC controller.

🌐 Website: **[rectabot.org](https://rectabot.org)** — product, docs and firmware configurator.

---

## 🚀 Quick Start

### Option A: Use a pre-built image (recommended)

[`variants/`](variants/) holds one ready-to-flash `.uf2` per machine layout — the axis
count and how the gantry is driven are compile-time, so pick the one that matches your
machine rather than configuring it afterwards:

| Variant | Machine |
|---|---|
| [`3axis`](variants/3axis/) | X Y Z |
| [`3axis-ganged-y`](variants/3axis-ganged-y/) | two Y motors sharing one home switch |
| [`3axis-autosquare-y`](variants/3axis-autosquare-y/) | two Y motors, one switch each, gantry squared on homing |
| [`4axis-rotary-a`](variants/4axis-rotary-a/) | X Y Z + rotary A |
| [`4axis-a-ganged-y`](variants/4axis-a-ganged-y/) | rotary A + ganged Y |
| [`4axis-a-autosquare-y`](variants/4axis-a-autosquare-y/) | rotary A + auto-squared Y |
| [`5axis`](variants/5axis/) | X Y Z A B |

Each folder carries its `.uf2` and the `build.conf` it was built from. Flash procedure:
[`variants/FLASH.md`](variants/FLASH.md). Settings to start from:
[`variants/CONFIG.md`](variants/CONFIG.md).

### Option B: Build from source

See [`variants/BUILD.md`](variants/BUILD.md) — VS Code + Pico SDK 2.2.0 setup.

---

## 📂 RectaBot-specific files

- **`boards/rectabot_v1_map.h`** — RectaBot v1.0 pin mapping (5-axis, Ethernet, SD), selected by `BOARD_RECTABOT`
- **`my_machine.h`** — feature flags (ETHERNET, SDCARD, WIZCHIP enabled)
- **`CMakeLists.txt`** — build configuration (ADD_ETHERNET=ON)
- **`variants/`** — one pre-built image per machine layout, plus the build, flash and settings guides

Everything else in this repository is **unmodified grblHAL upstream code**.

---

## 🔧 RectaBot v1.0 Pin Map (summary)

| Function | GPIO | Notes |
|---|---|---|
| Stepper STEP (X/Y/Z/A/B) | GP8-12 | PIO state machine, via 74HC14D Schmitt inverter |
| Stepper DIR | GP13-17 | Same buffer |
| Stepper EN | GP18-22 | Same buffer |
| Limit switches | GP33-37 | X_MIN, Y_MIN, Z_MAX, A_MIN, B_MIN via LTV-217 opto |
| Controls | GP38-42 | ESTOP, PROBE, CYCLE_START, FEED_HOLD, DOOR |
| Spindle PWM | GP27 | → LM358 op-amp → 0-10V (CN39) |
| Spindle EN/DIR | GP30/31 | → 2N7002 MOSFETs → open-drain (CN39) |
| Coolant (M/F/V) | GP0-2 | → 74HC14D → SSR (CN40) |
| Ethernet | SPI0 (GP4-7) | W5500 + RJ45 |
| SD Card | SPI1 (GP43-46) | microSD push-push |
| Pendant (RS-422) | UART0 (GP28-29) | SP3485 dual chip |
| Modbus VFD (RS-485) | UART1 (GP24-26) | SP3485 single |
| USB VBUS detect | GP47 | 10k/10k divider |

**Critical — invert masks (validated on the running board, 4× DM556):** the 74HC14D
is a Schmitt **inverter**, but the drivers are wired **Common Anode**, so the inversion
is already accounted for on STEP. Do **not** blanket-invert:
- `$2=0` (STEP invert **OFF** — correct for Common Anode; `$2`≠0 holds the opto ON at idle → missed steps)
- `$3=` per machine (DIRECTION; set only the per-axis bit needed — reference board = `$3=1`)
- `$4=15` (ENABLE invert, 4-axis; `7`=3-axis, `15`=4-axis, `31`=5-axis)

See [`variants/CONFIG.md`](variants/CONFIG.md) for the complete `$$` configuration.

---

## 🔄 Syncing with grblHAL upstream

To pull new grblHAL upstream changes:

```bash
git remote -v
# Should show:
# origin    https://github.com/rectabot/RectaBot-firmware.git
# upstream  https://github.com/grblHAL/RP2040.git

git fetch upstream
git merge upstream/master
# Resolve any conflicts in:
#   - my_machine.h
#   - CMakeLists.txt
#   - boards/rectabot_v1_map.h
git push origin master
```

---

## 📋 Build Verification

Successful build produces `build/grblHAL.uf2` (~820 KB).

Verify firmware contains RectaBot identifier:
```bash
strings build/grblHAL.elf | grep -i "RectaBot\|grblHAL.*1\."
```

Expected output includes:
```
RectaBot v1.0
https://rectabot.org
GrblHAL 1.1f ['$' or '$HELP' for help]
```

---

## 📜 License

- **grblHAL core, drivers, and submodules** retain their original licenses (GPL-3.0).
- **RectaBot-specific board map and configuration** (this fork) are **GPL-3.0** as well.
  They are compiled into grblHAL and derive from it, so they carry its licence — the same
  copyleft that keeps this fork open keeps anything built on it open too.
- See `COPYING` for the full licence text.

**The name is not part of the licence.** "RectaBot", the Recta product-family names and
the logo are the project's brand, reserved — build this firmware, fork it, ship it on your
own board, but under your own name. See
[the brand notice](https://github.com/rectabot/RectaBot/blob/main/Docs/Brand_Assets/README.md)
in the hardware repository. Same arrangement Arduino and Raspberry Pi use: open technology,
reserved mark, so a buyer can tell whose board they are holding.

---

## 🔗 Related links

- **[rectabot.org](https://rectabot.org)** — Official website: product, docs, firmware configurator
- **[rectabot/RectaBot](https://github.com/rectabot/RectaBot)** — Hardware design, documentation, web configurator
- **[rectabot/RectaControl](https://github.com/rectabot/RectaControl)** — Desktop sender; flashes these `.uf2` images from inside the app and tunes the machine afterwards
- **[grblHAL/RP2040](https://github.com/grblHAL/RP2040)** — Upstream grblHAL driver

---

*For the original upstream README, see [`README.upstream.md`](README.upstream.md).*
