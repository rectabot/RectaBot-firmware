# RectaBot v1.0 — Firmware Flash Procedure

**Kako flash-ovati grblHAL firmware na RP2350B preko USB-C BOOTSEL mod.**

Procena: **5-10 min**.

---

## 📦 Šta ti treba

- ✅ RectaBot v1.0 PCB (sa zalemljenim TH komponentama)
- ✅ USB-C kabl (data, ne samo charging!)
- ✅ Windows PC sa Explorer-om
- ✅ `grblHAL_RectaBot_v1.0.uf2` fajl (vidi [BUILD.md](BUILD.md))

---

## 🔌 Korak 1: Power-On (24V)

**OBAVEZNO uradi [First_Power_On_Procedure.md](../../Docs/First_Power_On_Procedure.md) PRVI PUT.**

Posle uspešnog power-on-a, ostavi 24V napajanje uključeno.

---

## 🎯 Korak 2: BOOTSEL mod

RP2350 ima posebnu proceduru za ulazak u USB Mass Storage mode:

### Procedura:

1. **Pritisni i drži BOOT taster** (oznaka B na PCB-u)
2. **Pritisni i otpusti RESET taster** (oznaka R na PCB-u)
3. **Sačekaj ~1 sekundu**
4. **Otpusti BOOT taster**

### Šta očekivati:

Windows će napraviti **"USB connected"** zvuk i otvoriti **novi drive**:

```
RPI-RP2 (E:)  ← drive letter može biti različit
```

**Sadržaj drive-a:**
- `INDEX.HTM` (Raspberry Pi info page)
- `INFO_UF2.TXT` (chip info)

### Ako BOOTSEL ne radi:

| Problem | Verovatan uzrok | Rešenje |
|---|---|---|
| Drive se ne pojavljuje | USB kabl je samo charging | Probaj drugi USB-C kabl (data) |
| Drive ne pojavljuje | BOOT/RESET tasteri loše lemljeni | Multimeter continuity test |
| Drive nastaje pa odmah nestane | Firmware nije pravilan | Verifikuj `.uf2` fajl |
| "Unknown USB Device" | RP2350 nije u BOOTSEL mode | Ponovi proceduru, čvršće držite BOOT |

---

## 💾 Korak 3: Flash firmware

### Procedura:

1. Otvori **File Explorer**
2. Pronađi `grblHAL_RectaBot_v1.0.uf2` (verovatno u `Firmware/release/`)
3. **Drag-and-drop** fajl u `RPI-RP2` drive

### Šta očekivati:

1. Copy progress bar (1-2 sekunde)
2. **Drive `RPI-RP2` nestaje** automatski
3. RP2350B se **reboot-uje sa novim firmware-om**
4. Novi USB device se pojavi: **"USB Serial Device (COMx)"**

---

## 🔍 Korak 4: Verifikuj firmware

### Otvori Serial Monitor

Opcije:
- **PuTTY** (jednostavno) — https://putty.org/
- **Arduino IDE Serial Monitor** (ako imaš Arduino)
- **VS Code Serial Monitor extension**

### Konfiguracija:

| Parameter | Vrednost |
|---|---|
| **Port** | COMx (videćeš u Device Manager) |
| **Baud rate** | **115200** |
| **Data bits** | 8 |
| **Parity** | None |
| **Stop bits** | 1 |
| **Flow control** | None |

### Connect

Pritisni Open / Connect.

### Očekivani output:

```
GrblHAL 1.1f ['$' for help]
[VER:1.1f.20260101:RectaBot v1.0]
[OPT:VNMSL,35,1024,16,7]
[NEWOPT:ENUMS,RT+,HOME,RTC,ETH,SD]
[FIRMWARE:grblHAL]
[BOARD:RectaBot v1.0]
[URL:https://github.com/kingort/RectaBot]
ok
```

**Šta ovo znači:**

| Linija | Značenje |
|---|---|
| `GrblHAL 1.1f` | Verzija grblHAL-a |
| `[VER:...:RectaBot v1.0]` | **Tvoj custom board prepoznat!** ✅ |
| `[OPT:VNMSL,35,1024,16,7]` | Compile options: V=valid, N=NV storage, M=ManualToolChange, S=safety door, L=2nd limit pin |
| `[NEWOPT:...ETH,SD]` | **Ethernet i SD card enabled** ✅ |
| `[BOARD:RectaBot v1.0]` | Board name iz `my_machine_map.h` ✅ |
| `ok` | grblHAL spreman za komande |

### Ako vidiš drugačiji output:

| Problem | Rešenje |
|---|---|
| `[BOARD:RP2350]` umesto RectaBot | `BOARD_MY_MACHINE` nije aktivan u `my_machine.h` line 37 |
| Nema `[NEWOPT:ETH]` | Ethernet nije compiled — proveri `ADD_ETHERNET ON` |
| Nema `[NEWOPT:SD]` | SD card nije compiled — proveri `SDCARD_ENABLE 2` |
| Garbage characters | Pogrešan baud rate — mora **115200** |

---

## 🔌 Korak 5: $pins verifikacija

Kucaj u serial monitoru:

```
$pins
```

Trebao bi videti listu pinova:

```
[PIN:8,X:Step,GPIO.8]
[PIN:9,Y:Step,GPIO.9]
[PIN:10,Z:Step,GPIO.10]
[PIN:11,M3:Step,GPIO.11]
[PIN:12,M4:Step,GPIO.12]
[PIN:13,X:Direction,GPIO.13]
...
[PIN:33,X:Limit,GPIO.33]
[PIN:34,Y:Limit,GPIO.34]
[PIN:35,Z:Limit,GPIO.35]
[PIN:36,M3:Limit,GPIO.36]
[PIN:37,M4:Limit,GPIO.37]
...
[PIN:27,Spindle:PWM,GPIO.27]
[PIN:30,Aux Out 0,GPIO.30]
[PIN:31,Aux Out 1,GPIO.31]
```

**Cross-check sa [Pinout.md](../../Docs/Pinout.md):**
- Ako svi pinovi se slažu → firmware je ispravno konfigurisan ✅
- Ako nešto ne valja → vidi BUILD.md

---

## 🎯 Sledeći korak

Posle uspešnog flash-a → [CONFIG.md](CONFIG.md)

Tamo ćeš:
1. Postaviti INVERT_MASK ($2=31, $3=31, $4=1) za 74HC14D
2. Konfigurisati steps/mm, max rate, acceleration
3. Test prvi axis jog

---

## 🆘 Recovery — ako nešto pukne

### Re-flash sa novim firmware-om:

1. Cut power (24V off)
2. Power on
3. BOOTSEL procedure (BOOT + RESET)
4. Drag-and-drop novi `.uf2`

### Wipe + bare metal:

Ako želiš da resetuješ kompletno (npr. corrupt flash):

1. Skini sa Raspberry Pi: **`flash_nuke.uf2`**
2. URL: https://datasheets.raspberrypi.com/soft/flash_nuke.uf2
3. Flash to → wipe Flash i RAM
4. Posle restart-a, flash grblHAL ponovo

### SWD recovery (advanced)

Ako BOOTSEL više ne radi (rare):
- Koristi **SWD interfejs** preko H1 header-a (4-pin)
- Kabl: picoprobe (RP2040 Pico) ili J-Link
- Tool: OpenOCD ili pyOCD

---

*Sledeći korak: [CONFIG.md](CONFIG.md) — grblHAL konfiguracija*
