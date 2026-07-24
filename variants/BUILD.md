# RectaBot v1.0 — Build Instructions

**How to compile the grblHAL firmware from source for RectaBot v1.0.**

Estimated: **1-1.5h** (including the first-time toolchain install).

---

## 🛠️ Prerequisites (first-time install)

### Windows setup

1. **VS Code** — https://code.visualstudio.com/
2. **Raspberry Pi Pico extension** for VS Code:
   - Open VS Code → Extensions (Ctrl+Shift+X)
   - Search: `Raspberry Pi Pico`
   - Install the official extension from Raspberry Pi (verified ID)
3. The **Pico SDK** is installed automatically on first build (Pico SDK 2.2.0)

**Total install time:** ~15-30 min (depending on internet speed).

---

## 🔧 Build procedure — VS Code (recommended)

### Step 1: Open the project
1. VS Code → **File → Open Folder**
2. Select your clone of this repo, e.g. `C:\path\to\RectaBot-firmware`
3. The VS Code Pico extension auto-detects `CMakeLists.txt`

### Step 2: Configure build options

Before the first build, open `CMakeLists.txt` and check:

```cmake
# Line 29
set(PICO_BOARD pico2 CACHE STRING "Board type")  # ✅ pico2 = RP2350

# Line 20
option(ADD_ETHERNET "Add Ethernet networking" OFF)  # ⚠️ Change to ON
```

**Change line 20 to:**
```cmake
option(ADD_ETHERNET "Add Ethernet networking" ON)
```

### Step 3: Configure my_machine.h

Open `my_machine.h` and **uncomment** the following lines:

```c
#define ETHERNET_ENABLE         1   // Line 61, uncomment
#define _WIZCHIP_            5500   // Line 62, uncomment
#define SDCARD_ENABLE           2   // Line 67, uncomment (2 = with YModem upload)
```

### Step 4: Configure project (first time)

1. VS Code → **Command Palette** (Ctrl+Shift+P)
2. Type: `Raspberry Pi Pico: Configure CMake`
3. Wait for configuration (~2-5 min)
4. The **Output panel** must show no errors — if there are any, see Troubleshooting

### Step 5: Build

1. VS Code → **Command Palette** (Ctrl+Shift+P)
2. Type: `Raspberry Pi Pico: Compile Project`
3. Wait (~3-7 min, longer on the first run due to SDK download)

**Build output:** `build/grblHAL.uf2` (~500 KB)

### Step 6: Build a named/versioned variant (recommended)

Instead of a one-off build, use the variant script so the output is named and versioned:
```powershell
./scripts/build-variant.ps1 4axis-a-ganged-y
```
It reads `variants/<name>/build.conf` (`N_AXIS` + compile-wide `DEFINES`) and drops
`grblHAL_RectaBot_<name>_v<x.y>.uf2` into the variant folder. See [variants/README.md](README.md).

---

## 🔧 Build procedure — Command line (alternative)

If you don't want VS Code, use cmake + ninja directly:

### Setup
```powershell
# Set the Pico SDK path (if it isn't global)
$env:PICO_SDK_PATH = "$env:USERPROFILE\.pico-sdk\sdk\2.2.0"
$env:PICO_TOOLCHAIN_PATH = "$env:USERPROFILE\.pico-sdk\toolchain\14_2_Rel1"
```

### Configure
```powershell
cd C:\path\to\RectaBot-firmware
mkdir build
cd build
cmake -G Ninja -DPICO_BOARD=pico2 -DADD_ETHERNET=ON ..
```

### Build
```powershell
ninja
```

**Build output:** `build/grblHAL.uf2`

---

## 🧪 Build verification

Before flashing, verify that the firmware contains the RectaBot board name:

```powershell
# If you have strings.exe (Sysinternals):
strings build/grblHAL.uf2 | Select-String "RectaBot"
```

You should see:
```
RectaBot v1.0
```

---

## 🆘 Troubleshooting

### "Pico SDK not found"
- The VS Code Pico extension needs to download the SDK the first time
- Output panel → **Pico** tab → see progress
- Restart VS Code if it gets stuck

### "CMake error: PICO_BOARD pico2 not found"
- Pico SDK version is < 2.0 (does not support RP2350)
- Update Pico SDK to 2.1.0 minimum
- VS Code → Command Palette → `Pico: Switch SDK version`

### "Error in driverPIO.pio"
- PIO assembler problem
- Probably a conflict with custom PIO modifications
- If you didn't modify driverPIO.pio → reset it to default via git

### "linker error: too many GPIO pins"
- RP2350**A** (QFN-60) has 30 GPIOs, RP2350**B** has 48 GPIOs
- RectaBot uses GPIO 0-47 → MUST be RP2350B
- Verify: `PICO_BOARD` must be `pico2` (NOT `pico` or `pico_w`)
- A custom board file may be needed if the Pico SDK does not support QFN-80 by default

### Build succeeded but UF2 doesn't work (RP2350B QFN-80)
- Possible issue: the Pico SDK default `pico2` board file only defines GPIO 0-29
- **Solution:** create a custom board file at `$PICO_SDK_PATH/src/boards/include/boards/rp2350b.h`
- Or set `PICO_PLATFORM=rp2350-arm-s` directly

**RectaBot board map:** [boards/rectabot_v1_map.h](../boards/rectabot_v1_map.h) — the actual RectaBot v1.0 pin map, shared by all build variants.

---

## 📋 Build checklist

Before the first flash:

- [ ] VS Code + Pico extension installed
- [ ] Pico SDK 2.2.0+ installed
- [ ] `CMakeLists.txt` line 20: `ADD_ETHERNET ON`
- [ ] `my_machine.h` ETHERNET, SDCARD, WIZCHIP uncommented
- [ ] `CMakeLists.txt` line 29: `PICO_BOARD pico2`
- [ ] Configure CMake → 0 errors
- [ ] Build → `build/grblHAL.uf2` exists (~500 KB)
- [ ] Renamed → `release/grblHAL_RectaBot_v1.0.uf2`
- [ ] File size > 200 KB (smaller = build failed)

---

## 📊 Expected build output

```
[100%] Linking C executable grblHAL.elf
Memory region         Used Size  Region Size  %age Used
           FLASH:     483 KiB        2 MB     23.59%
            RAM:      48 KiB      264 KiB    18.18%
[100%] Built target grblHAL
```

Build succeeded = `grblHAL.uf2` in the `build/` folder.

---

*Next step: [FLASH.md](FLASH.md)*
