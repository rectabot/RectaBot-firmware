# RectaBot v1.0 — Build Instructions

**Kako kompajlovati grblHAL firmware iz source-a za RectaBot v1.0.**

Procena: **1-1.5h** (uključujući installaciju toolchain-a prvi put).

---

## 🛠️ Preduslovi (instaliraj prvi put)

### Windows setup

1. **VS Code** — https://code.visualstudio.com/
2. **Raspberry Pi Pico extension** za VS Code:
   - Otvori VS Code → Extensions (Ctrl+Shift+X)
   - Pretraži: `Raspberry Pi Pico`
   - Instaliraj official extension od Raspberry Pi (verified ID)
3. **Pico SDK** će extension automatski instalirati pri prvom build-u (Pico SDK 2.2.0)

**Total install time:** ~15-30 min (zavisno od interneta).

---

## 🔧 Build procedura — VS Code (preporučeno)

### Korak 1: Otvori projekat
1. VS Code → **File → Open Folder**
2. Selektuj: `C:\Users\Filip\Desktop\RectaBot\Firmware`
3. VS Code Pico extension auto-detektuje `CMakeLists.txt`

### Korak 2: Konfiguriši build options

Pre prvog build-a, otvori `CMakeLists.txt` i proveri:

```cmake
# Line 29
set(PICO_BOARD pico2 CACHE STRING "Board type")  # ✅ pico2 = RP2350

# Line 20
option(ADD_ETHERNET "Add Ethernet networking" OFF)  # ⚠️ Promeni u ON
```

**Izmeni line 20 u:**
```cmake
option(ADD_ETHERNET "Add Ethernet networking" ON)
```

### Korak 3: Konfiguriši my_machine.h

Otvori `my_machine.h` i **uncomment** sledeće linije:

```c
#define ETHERNET_ENABLE         1   // Line 61, uncomment
#define _WIZCHIP_            5500   // Line 62, uncomment
#define SDCARD_ENABLE           2   // Line 67, uncomment (2 = sa YModem upload)
```

### Korak 4: Configure project (prvi put)

1. VS Code → **Command Palette** (Ctrl+Shift+P)
2. Ukucaj: `Raspberry Pi Pico: Configure CMake`
3. Sačekaj da konfiguriše (~2-5 min)
4. **Output panel** ne sme imati errore — ako ima, vidi Troubleshooting

### Korak 5: Build

1. VS Code → **Command Palette** (Ctrl+Shift+P)
2. Ukucaj: `Raspberry Pi Pico: Compile Project`
3. Sačekaj (~3-7 min, prvi put duže zbog SDK download-a)

**Build output:** `build/grblHAL.uf2` (~500 KB)

### Korak 6: Rename i premesti

```powershell
Copy-Item build/grblHAL.uf2 release/grblHAL_RectaBot_v1.0.uf2
```

---

## 🔧 Build procedura — Command Line (alternativa)

Ako ne želiš VS Code, koristi direktno cmake + ninja:

### Setup
```powershell
# Postavi Pico SDK path (ako nije globalno)
$env:PICO_SDK_PATH = "$env:USERPROFILE\.pico-sdk\sdk\2.2.0"
$env:PICO_TOOLCHAIN_PATH = "$env:USERPROFILE\.pico-sdk\toolchain\14_2_Rel1"
```

### Configure
```powershell
cd C:\Users\Filip\Desktop\RectaBot\Firmware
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

## 🧪 Verifikacija build-a

Pre flash-a, proveri da firmware sadrži RectaBot board name:

```powershell
# Ako imaš strings.exe (Sysinternals):
strings build/grblHAL.uf2 | Select-String "RectaBot"
```

Trebao bi videti:
```
RectaBot v1.0
```

---

## 🆘 Troubleshooting

### "Pico SDK not found"
- VS Code Pico extension treba prvi put da skine SDK
- Output panel → **Pico** tab → vidi progress
- Restart VS Code ako se zaglavi

### "CMake error: PICO_BOARD pico2 not found"
- Pico SDK verzija je < 2.0 (ne podržava RP2350)
- Update Pico SDK na minimum 2.1.0
- VS Code → Command Palette → `Pico: Switch SDK version`

### "Error in driverPIO.pio"
- PIO assembler problem
- Verovatno conflict sa custom PIO modifikacijama
- Ako ne menjaš driverPIO.pio → reset to default sa git

### "linker error: too many GPIO pins"
- RP2350**A** (QFN-60) ima 30 GPIO-a, RP2350**B** ima 48 GPIO-a
- RectaBot koristi GPIO 0-47 → MORA biti RP2350B
- Proveri: `PICO_BOARD` mora biti `pico2` (NE `pico` ili `pico_w`)
- Možda treba custom board file ako Pico SDK ne podržava QFN-80 default

### Build prošao ali UF2 ne radi (RP2350B QFN-80)
- Mogući problem: Pico SDK default `pico2` board file definiše samo GPIO 0-29
- **Solution:** Kreiraj custom board file u `$PICO_SDK_PATH/src/boards/include/boards/rp2350b.h`
- Ili setuj `PICO_PLATFORM=rp2350-arm-s` direktno

**Vidi reference board:** [boards/RP2350B_5X_map.h](../boards/RP2350B_5X_map.h) — to je grblHAL stock RP2350B 5-axis template.

---

## 📋 Build checklist

Pre prvog flash-a:

- [ ] VS Code + Pico extension instalirani
- [ ] Pico SDK 2.2.0+ instaliran
- [ ] `CMakeLists.txt` line 20: `ADD_ETHERNET ON`
- [ ] `my_machine.h` ETHERNET, SDCARD, WIZCHIP uncomment
- [ ] `CMakeLists.txt` line 29: `PICO_BOARD pico2`
- [ ] Configure CMake → 0 errors
- [ ] Build → `build/grblHAL.uf2` postoji (~500 KB)
- [ ] Rename → `release/grblHAL_RectaBot_v1.0.uf2`
- [ ] File size > 200 KB (manje = build je failed)

---

## 📊 Expected build output

```
[100%] Linking C executable grblHAL.elf
Memory region         Used Size  Region Size  %age Used
           FLASH:     483 KiB        2 MB     23.59%
            RAM:      48 KiB      264 KiB    18.18%
[100%] Built target grblHAL
```

Build prošao = `grblHAL.uf2` u `build/` folderu.

---

*Sledeći korak: [FLASH.md](FLASH.md)*
