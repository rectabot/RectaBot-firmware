# RectaBot v1.0 — Firmware Flash Procedure

**How to flash the grblHAL firmware to the RP2350B via USB-C BOOTSEL mode.**

Estimated: **5-10 min**.

---

## 📦 What you need

- ✅ RectaBot v1.0 PCB (with TH components soldered)
- ✅ USB-C cable (data, not just charging!)
- ✅ Windows PC with Explorer
- ✅ `grblHAL_RectaBot_v1.0.uf2` file (see [BUILD.md](BUILD.md))

---

## 🔌 Step 1: Power-On (24V)

**REQUIRED — perform [First_Power_On_Procedure.md](../../Docs/First_Power_On_Procedure.md) the FIRST TIME.**

After a successful power-on, leave the 24V supply on.

---

## 🎯 Step 2: BOOTSEL mode

The RP2350 has a specific procedure to enter USB Mass Storage mode:

### Procedure:

1. **Press and hold the BOOT button** (marked B on the PCB)
2. **Press and release the RESET button** (marked R on the PCB)
3. **Wait ~1 second**
4. **Release the BOOT button**

### What to expect:

Windows plays a **"USB connected"** sound and opens a **new drive**:

```
RPI-RP2 (E:)  ← drive letter may differ
```

**Drive contents:**
- `INDEX.HTM` (Raspberry Pi info page)
- `INFO_UF2.TXT` (chip info)

### If BOOTSEL doesn't work:

| Problem | Likely cause | Solution |
|---|---|---|
| Drive doesn't appear | USB cable is charging-only | Try a different USB-C (data) cable |
| Drive doesn't appear | BOOT/RESET buttons poorly soldered | Continuity test with multimeter |
| Drive appears then disappears | Firmware is invalid | Verify the `.uf2` file |
| "Unknown USB Device" | RP2350 not in BOOTSEL mode | Repeat procedure, hold BOOT more firmly |

---

## 💾 Step 3: Flash firmware

### Procedure:

1. Open **File Explorer**
2. Find the `.uf2` for YOUR machine:
   `Firmware/variants/<variant>/grblHAL_RectaBot_<variant>_v<x.y>.uf2`
   (e.g. `variants/4axis-a-ganged-y/grblHAL_RectaBot_4axis-a-ganged-y_v1.0.uf2`).
   See [variants/README.md](README.md) for the matrix.
3. **Drag-and-drop** the file into the `RPI-RP2` drive

> Or skip BOOTSEL entirely: use RectaControl's **Firmware** panel — it lists the
> variants, sends `$UF2` to enter the bootloader, and flashes for you.

### What to expect:

1. Copy progress bar (1-2 seconds)
2. The `RPI-RP2` **drive disappears** automatically
3. The RP2350B **reboots with the new firmware**
4. A new USB device appears: **"USB Serial Device (COMx)"**

---

## 🔍 Step 4: Verify firmware

### Open a Serial Monitor

Options:
- **PuTTY** (simple) — https://putty.org/
- **Arduino IDE Serial Monitor** (if you have Arduino)
- **VS Code Serial Monitor extension**

### Configuration:

| Parameter | Value |
|---|---|
| **Port** | COMx (see in Device Manager) |
| **Baud rate** | **115200** |
| **Data bits** | 8 |
| **Parity** | None |
| **Stop bits** | 1 |
| **Flow control** | None |

### Connect

Press Open / Connect.

### Expected output:

```
GrblHAL 1.1f ['$' for help]
[VER:1.1f.20260101:RectaBot v1.0]
[OPT:VNMSL,35,1024,16,7]
[NEWOPT:ENUMS,RT+,HOME,RTC,ETH,SD]
[FIRMWARE:grblHAL]
[BOARD:RectaBot v1.0]
[URL:https://github.com/rectabot/RectaBot]
ok
```

**What this means:**

| Line | Meaning |
|---|---|
| `GrblHAL 1.1f` | grblHAL version |
| `[VER:...:RectaBot v1.0]` | **Your custom board is recognized!** ✅ |
| `[OPT:VNMSL,35,1024,16,7]` | Compile options: V=valid, N=NV storage, M=ManualToolChange, S=safety door, L=2nd limit pin |
| `[NEWOPT:...ETH,SD]` | **Ethernet and SD card enabled** ✅ |
| `[BOARD:RectaBot v1.0]` | Board name from `my_machine_map.h` ✅ |
| `ok` | grblHAL is ready for commands |

### If you see different output:

| Problem | Solution |
|---|---|
| `[BOARD:RP2350]` instead of RectaBot | `BOARD_RECTABOT` is not active in `my_machine.h` |
| No `[NEWOPT:ETH]` | Ethernet not compiled — verify `ADD_ETHERNET ON` |
| No `[NEWOPT:SD]` | SD card not compiled — verify `SDCARD_ENABLE 2` |
| Garbage characters | Wrong baud rate — must be **115200** |

---

## 🔌 Step 5: $pins verification

Type in the serial monitor:

```
$pins
```

You should see a list of pins:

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

**Cross-check with [Pinout.md](../../Docs/Pinout.md):**
- If all pins match → firmware is correctly configured ✅
- If something is off → see BUILD.md

---

## 🎯 Next step

After a successful flash → [CONFIG.md](CONFIG.md)

There you will:
1. Set the invert masks: `$2=0` (STEP off — Common Anode), `$3` per machine, `$4=15` (ENABLE, 4-axis)
2. Configure steps/mm, max rate, acceleration
3. Test the first axis jog

---

## 🆘 Recovery — if something breaks

### Re-flash with new firmware:

1. Cut power (24V off)
2. Power on
3. BOOTSEL procedure (BOOT + RESET)
4. Drag-and-drop a new `.uf2`

### Wipe + bare metal:

If you want to fully reset (e.g. corrupt flash):

1. Download from Raspberry Pi: **`flash_nuke.uf2`**
2. URL: https://datasheets.raspberrypi.com/soft/flash_nuke.uf2
3. Flash it → wipes Flash and RAM
4. After restart, flash grblHAL again

### SWD recovery (advanced)

If BOOTSEL no longer works (rare):
- Use the **SWD interface** via the H1 header (4-pin)
- Cable: picoprobe (RP2040 Pico) or J-Link
- Tool: OpenOCD or pyOCD

---

*Next step: [CONFIG.md](CONFIG.md) — grblHAL configuration*
