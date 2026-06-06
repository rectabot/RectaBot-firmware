# RectaBot v1.0 — grblHAL Configuration

**Sample `$$` parameters for the 5-axis RectaBot with DM556 drivers.**

Estimated: **15-20 min** the first time, **5 min** for subsequent boards.

---

## ⚠️ CRITICAL parameters for RectaBot v1.0

**These parameters MUST be set — otherwise the motors will NOT work correctly.**

### INVERT_MASK ($2, $3, $4)

The 74HC14D is a **Schmitt INVERTER**. All STEP/DIR/EN signals are inverted at the output:

```
$2=31      ; STEP_INVERT_MASK = 31 = 0b11111 (X|Y|Z|A|B)
$3=31      ; DIRECTION_INVERT_MASK = 31 (X|Y|Z|A|B)
$4=1       ; STEPPER_ENABLE_INVERT_MASK = 1
```

**Without these settings:**
- Motors don't move (STEP signal is inverted)
- or run in the wrong direction
- or idle-disable does not work

### Coolant Invert

Coolant signals also pass through the 74HC14D:

```
$5=63      ; LIMIT_INVERT (X|Y|Z|A|B + probe)
           ; May need adjustment after testing with the actual opto circuits
```

---

## 📋 Full sample configuration

**Copy-paste into the serial monitor (one line at a time, wait for `ok`):**

```
; ==========================================
; RectaBot v1.0 — base configuration
; Compatible with DM556 drivers
; ==========================================

; --- Step / direction / enable ---
$0=10           ; Step pulse, microseconds (DM556 requires min 2.5µs)
$1=25           ; Step idle delay, ms (holds the motor locked for 25ms after a move)
$2=31           ; STEP INVERT (CRITICAL for the 74HC14D)
$3=31           ; DIR INVERT (CRITICAL for the 74HC14D)
$4=1            ; ENABLE INVERT (CRITICAL for the 74HC14D)

; --- Limit & probe ---
$5=0            ; LIMIT INVERT (NPN opto = active LOW → 0 means active LOW)
$6=0            ; PROBE INVERT
$7=2            ; CONTROL INVERT (ESTOP NC normal = invert)

; --- Reporting ---
$10=895         ; Status report mask: MPos + Buf + RX + Limits + Pins + WCO + Override
$11=0.010       ; Junction deviation, mm (smoothness vs. accuracy trade-off)
$12=0.002       ; Arc tolerance, mm
$13=0           ; Report inches (0 = mm)
$14=0           ; INVERT CONTROL pins (if PNP instead of NPN opto)

; --- Limits & homing ---
$20=0           ; Soft limits OFF (turn on after homing)
$21=1           ; Hard limits ON
$22=1           ; Homing cycle ON
$23=3           ; Homing direction invert mask (X-, Y-, Z+ = 3 = 0b011)
$24=25.000      ; Homing locate feed, mm/min
$25=500.000     ; Homing search seek, mm/min
$26=250         ; Homing debounce, ms
$27=1.000       ; Homing pull-off, mm

; --- Spindle ---
$30=24000       ; Max spindle RPM (for a 24,000 RPM VFD)
$31=0           ; Min spindle RPM
$32=0           ; Laser mode (0 = spindle, 1 = laser)
$33=5000        ; Spindle PWM freq (Hz, 1-50000)
$34=0.0         ; Spindle PWM off value (%)
$35=0.0         ; Spindle PWM min value (%)
$36=100.0       ; Spindle PWM max value (%)
$37=0           ; Stepper deenergize mask

; --- X axis (e.g. ball screw 5mm pitch, 8 microsteps) ---
; Steps per mm = (steps_per_rev × microsteps) / lead_screw_pitch
; Example: (200 × 8) / 5 = 320 steps/mm
$100=320.000    ; X steps/mm
$110=2000.000   ; X max rate, mm/min
$120=200.000    ; X acceleration, mm/sec²
$130=300.000    ; X max travel, mm

; --- Y axis (with B as Y2 tandem auto-square) ---
$101=320.000    ; Y steps/mm
$111=2000.000   ; Y max rate, mm/min
$121=200.000    ; Y acceleration, mm/sec²
$131=200.000    ; Y max travel, mm

; --- Z axis ---
$102=400.000    ; Z steps/mm (ball screw 4mm pitch)
$112=1000.000   ; Z max rate, mm/min (slow, gravity)
$122=150.000    ; Z acceleration
$132=100.000    ; Z max travel

; --- A axis (rotation, 360°) ---
$103=88.888     ; A steps/° (200×8 / 18°/rev gearbox)
$113=3600.000   ; A max rate, °/min
$123=500.000    ; A acceleration, °/sec²
$133=360.000    ; A max travel, ° (full rotation)

; --- B axis (Y2 tandem — mirrored Y) ---
$104=320.000    ; B = same as Y
$114=2000.000
$124=200.000
$134=200.000

; --- Network (if Ethernet is available) ---
$70=0           ; Telnet enable
$71=23          ; Telnet port
$72=80          ; HTTP port
$73=81          ; Websocket port
$74=0           ; FTP enable
```

---

## 🧮 Steps/mm calculation for your setup

| Component | Formula |
|---|---|
| Stepper motor | 1.8° = **200 steps/rev** (standard) |
| DM556 microstep | configure via DIP switches (1, 2, 4, 8, 16, 32) |
| Ball screw pitch | e.g. 5mm, 10mm pitch |

### Formula:
```
steps_per_mm = (steps_per_rev × microsteps) / pitch
```

### Examples:

| Setup | Steps/mm |
|---|---|
| NEMA17 (200) + DM556 (8 µstep) + 5mm pitch | **320** |
| NEMA17 (200) + DM556 (16 µstep) + 5mm pitch | **640** |
| NEMA17 (200) + DM556 (8 µstep) + 10mm pitch | **160** |
| NEMA17 (200) + DM556 (4 µstep) + 5mm pitch | **160** |

### For belt-driven (GT2):
```
steps_per_mm = (steps_per_rev × microsteps) / (belt_pitch × pulley_teeth)
            = (200 × 8) / (2 × 20)
            = 40 steps/mm  (GT2 belt + 20T pulley + 8 microstep)
```

---

## 🏠 Homing configuration ($22-$27)

### Default ($23=3) — assumes:

| Axis | Homing direction | Sensor position |
|---|---|---|
| X | **negative** (home to X_MIN) | left |
| Y | **negative** (home to Y_MIN) | front |
| Z | **positive** (home to Z_MAX) | top |
| A | n/a (continuous rotation) |  |
| B | **negative** (home to B_MIN, Y2 tandem) | front |

### If your sensor positions don't match:

```
$23=mask
```

Mask bits: X(1) + Y(2) + Z(4) + A(8) + B(16)
- 0 = home to MAX (+)
- 1 = home to MIN (-)

Examples:
- `$23=0` → all axes home to MAX
- `$23=3` → X,Y to MIN, Z to MAX
- `$23=31` → all axes home to MIN

### Auto-square Y and B:

Since Y and B are tandem (each with its own limit switch), homing will **automatically square** if the limit switches are calibrated correctly.

**Procedure:**
1. `$H` → home cycle
2. Y and B move until their limits trip
3. If one is already on its limit, the other continues until it trips its own
4. Result: gantry perfectly squared

---

## 🌐 Ethernet configuration (if used)

```
$70=1                     ; Telnet ON
$71=23                    ; Telnet port (standard)
$72=80                    ; HTTP port
$73=81                    ; Websocket port

; DHCP vs Static
$300=rectabot             ; Hostname
$301=0                    ; 0 = DHCP, 1 = static, 2 = AutoIP
; If static ($301=1):
$302=192.168.1.100        ; IP
$303=192.168.1.1          ; Gateway
$304=255.255.255.0        ; Netmask
```

After reset (RP2350B reboot):
- Connect to `telnet rectabot.local` (mDNS, if enabled)
- Or `telnet 192.168.1.100` (DHCP IP, see your router)

---

## 🎮 Test the first axis (X)

### 1. Verify the motor works:

```
$J=G91 X1 F100        ; Jog +1mm @ 100mm/min
```

The motor moves 1mm to the right (or left, depending on $3=31 invert).

If it doesn't work:
- **0 pulses** → $2=31 not set (STEP_INVERT)
- **Constant tone** → $4 not set (EN inverted)
- **Wrong direction** → flip $3=15 (or `$3=31` → `$3=23` for X direction)

### 2. Verify steps/mm:

```
$J=G91 X100 F500      ; Jog 100mm
```

**Measure the actual displacement with a ruler.**

If it travels **102mm** instead of 100mm:
```
new_steps_per_mm = old × (100 / 102) = 320 × 0.98 = 313.7
$100=313.7
```

### 3. Verify max speed:

```
$J=G91 X100 F3000     ; Jog fast
```

If the motor "skips":
- Reduce `$110` (max rate)
- Or reduce `$120` (acceleration)
- Or increase `$0` (step pulse width) — maybe the DM556 needs more time

---

## 💾 Save configuration as a backup

After configuring, **back up** all settings:

```
$$ > rectabot_v1_config.txt
```

You can use this file to:
- Send it to another board (`$$<paste>` in serial)
- Keep it in the repo (`Firmware/release/sample_config.txt`)
- Share with collaborators (if you sell boards)

---

## 🆘 Troubleshooting

### Motor doesn't move
- Are $2=31 and $4=1 set? (CRITICAL for the 74HC14D)
- Do the DM556 DIP switches match the steps/mm formula?
- Is the DM556 ENABLE jumper on "always ON" or software controlled?

### Motor works but skips at high speed
- Reduce `$110` (max rate)
- Reduce `$120` (acceleration)
- DM556 current setting might be too low — check DM556 SW5-7
- DM556 microstep too high (256) → use 8 or 16

### Homing doesn't work
- Are $21=1, $22=1 set?
- Are the limit switches active? Test with the `?` command — see the Limit Pins state
- Is the $23 direction mask correct?
- Optocoupler invert: try $5=0 ↔ $5=63

### Spindle does not respond
- Is the VFD in BFA (analog) mode configured?
- Does $30 (max RPM) match the VFD config?
- VFD_EN pin set as DM556 ENABLE active LOW? (open-drain 2N7002)

---

*Next step: see [Quick_Start_Guide.md](../../Docs/Quick_Start_Guide.md) for the first G-code test.*
