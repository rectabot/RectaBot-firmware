# RectaBot Firmware (grblHAL fork)

**grblHAL fork with RectaBot v1.0 board configuration for RP2350B (QFN-80).**

This is a fork of [grblHAL/RP2040](https://github.com/grblHAL/RP2040) with custom board map
and configuration for the **RectaBot v1.0** CNC controller.

🌐 Website: **[rectabot.org](https://rectabot.org)** — product, docs and firmware configurator.

---

## 🚀 Quick Start

### Option A: Use pre-built firmware (recommended)

Download from [`release/`](release/) folder:
- **`grblHAL_RectaBot_v1.0.uf2`** — ready to flash (820 KB)
- **`sample_config.txt`** — copy-paste configuration for serial monitor
- **`CHECKSUMS.txt`** — SHA256 verification

Flash procedure: see [`release/FLASH.md`](release/FLASH.md)

### Option B: Build from source

See [`release/BUILD.md`](release/BUILD.md) — VS Code + Pico SDK 2.2.0 setup.

---

## 📂 RectaBot-specific files

- **`boards/my_machine_map.h`** — RectaBot v1.0 pin mapping (5-axis, Ethernet, SD)
- **`my_machine.h`** — feature flags (ETHERNET, SDCARD, WIZCHIP enabled)
- **`CMakeLists.txt`** — build configuration (ADD_ETHERNET=ON)
- **`release/`** — pre-built firmware + comprehensive setup guides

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
#   - boards/my_machine_map.h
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
- **RectaBot-specific board map and configuration** (this fork) are licensed under MIT.
- See `COPYING` for grblHAL license terms.

---

## 🔗 Related links

- **[rectabot.org](https://rectabot.org)** — Official website: product, docs, firmware configurator
- **[rectabot/RectaBot](https://github.com/rectabot/RectaBot)** — Hardware design, documentation, web configurator
- **[rectabot/RectaBot-pendant](https://github.com/rectabot/RectaBot-pendant)** — SmartPendant firmware
- **[grblHAL/RP2040](https://github.com/grblHAL/RP2040)** — Upstream grblHAL driver

---

*For the original upstream README, see [`README.upstream.md`](README.upstream.md).*
