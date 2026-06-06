# RectaBot v1.0 — grblHAL Firmware Release

**Ready to flash to the RP2350B when the boards arrive.**

---

## 📦 What's in this folder

| File | Purpose |
|---|---|
| `README.md` | This document |
| `BUILD.md` | How to compile the firmware from source |
| `CONFIG.md` | Sample `$$` configuration for the 5-axis RectaBot |
| `FLASH.md` | Procedure for flashing the firmware |
| `grblHAL_RectaBot_v1.0.uf2` | Pre-built firmware (already compiled, ready to flash) |

---

## 🚀 Quick Path for bring-up day

1. **Before the board arrives:** Read [BUILD.md](BUILD.md) and compile the firmware (~1h)
2. **When the board arrives:** Follow [FLASH.md](FLASH.md) (~15 min)
3. **After flashing:** Follow [CONFIG.md](CONFIG.md) (~20 min)

---

## ⚙️ Build configuration (verified)

| Parameter | Value | Where it's set |
|---|---|---|
| **PICO_BOARD** | `pico2` (for RP2350) | `CMakeLists.txt` line 29 |
| **BOARD_MY_MACHINE** | enabled | `my_machine.h` line 37 |
| **ADD_ETHERNET** | `ON` (W5500) | CMake build flag |
| **ADD_SDCARD** | `ON` (microSD) | `my_machine.h` line 67 (SDCARD_ENABLE 2) |
| **N_AXIS** | 5 (X/Y/Z/A/B) | grbl/config.h |
| **Y_GANGED + Y_AUTO_SQUARE** | enabled | `my_machine.h` line 121-122 |
| **WIZCHIP** | 5500 | `my_machine.h` line 62 |

---

## ✅ Verified

- ✅ `my_machine_map.h` is consistent with [Pinout.md](../../Docs/Pinout.md)
- ✅ STEP/DIR/EN pins are consecutive (PIO requirement)
- ✅ INVERT_MASK ($2=31, $3=31, $4=1) needed for the 74HC14D Schmitt inverter
- ✅ SPI0 (W5500) and SPI1 (microSD) are separate
- ✅ The B axis works as a Y2 tandem for auto-square

---

## ⚠️ What to do BEFORE flashing

1. **Compile the firmware** — see [BUILD.md](BUILD.md)
2. **Configure `my_machine.h`** for all enabled options:
   - `ETHERNET_ENABLE` → uncomment + W5500
   - `SDCARD_ENABLE` → 2 (with YModem upload)
3. **Configure `CMakeLists.txt`**:
   - `option(ADD_ETHERNET ... ON)` → change OFF to ON
4. **Build → `grblHAL.uf2`** in the `build/` folder
5. **Rename to** `grblHAL_RectaBot_v1.0.uf2`
6. **Move into** this `release/` folder

---

## 📊 Build verification

Before you flash, verify that the firmware contains the correct pins:

```
$pins
```

You should see a list like:
```
[PIN:X_LIMIT:GP33]
[PIN:Y_LIMIT:GP34]
[PIN:Z_LIMIT:GP35]
...
```

If a line doesn't match Pinout.md → the build is misconfigured.

---

*See also: [../README.md](../README.md) (Firmware folder) and [../my_machine_map.h](../boards/my_machine_map.h)*
