# RectaBot v1.0 — grblHAL configuration

Starter `$$` settings per build variant. Values below are **machine-specific examples** —
set steps/mm, rates and travels for your own mechanics. The few **CRITICAL / validated**
values are called out explicitly.

> Tip: after tuning, back up with `$$` and keep the output; re-send to a new board by
> pasting the lines back (wait for `ok` after each).

---

## ✅ CRITICAL / validated values (RectaBot v1.0 hardware)

### STEP / DIR invert — `$2=0`, `$3=0`
The 74HC14D is a Schmitt **inverter**, but the stepper drivers run in **Common Anode**,
which already accounts for the inversion. **Validated on the bench (TB6600 + NEMA17,
smooth both directions up to F2000):**
```
$2=0     ; STEP_INVERT_MASK  — 0 is correct for Common Anode (output idles HIGH,
         ;                     each step pulse briefly pulls the opto LOW)
$3=0     ; DIRECTION_INVERT  — baseline; set the per-axis bit so X+/Y+/Z+/A+ move
         ;                     the correct way on YOUR machine
```
> Do **not** set `$2`≠0 — it holds the input opto ON at idle and causes missed steps.

### ENABLE invert — `$4=15` (4-axis)
The 74HC14D inverts EN on every axis, so enable-invert is set on each used axis.
The mask value follows the axis count — **validated on the running board (4× DM556): `$4=15`.**
```
$4=15    ; STEPPER_ENABLE_INVERT — 7 = 3-axis, 15 = 4-axis, 31 = 5-axis
```

### Limits / probe / control
```
$5=...   ; LIMIT invert — depends on switch type. NO (normally-open) switches -> invert
         ;   the used axis bits (e.g. $5=7 for X|Y|Z). NC -> usually 0. Verify with ?.
$6=1     ; PROBE invert — verify on the machine
$14=6    ; CONTROL invert — feed_hold + cycle_start (bits 1,2). Add the DOOR bit (8)
         ;   -> $14=14 if you wire a door switch (GP42). Neutral default does not trip.
```
Control-signal bits ($14): reset(1) feed_hold(2) cycle_start(4) **safety_door(8)** e_stop(64).

### Coolant outputs (CN40, through 74HC14D → SSR)
No firmware invert needed — pick polarity by wiring (Common Anode). M-codes:
```
M8 / M9   ; FLOOD  (GP1, CN40 pin3)
M7 / M9   ; MIST   (GP2, CN40 pin4)
M62 / M63 ; VAC    (GP0, CN40 pin2)  — generic digital aux output
```
CN40 order: `+5V / VAC / FLOOD / MIST / GND`. Wire SSR(+)→+5V pin, SSR(−)→the function pin.

### Spindle selection ($395)
Every build ships the full spindle set — the 0-10V analog PWM spindle **and all seven
Modbus VFD drivers** (Huanyang v1/v2, Delta GS20, YASKAWA/YL620A, generic MODVFD, H100,
Nowforever). Only one is active at a time; choose it with `$395`:
```
$395=0          ; PWM spindle (0-10V analog) — the default; a fresh board runs this
$395=<vfd id>   ; a Modbus VFD driver — run `$spindles` to list the ids on your build
```
Default is the analog PWM spindle, so nothing talks Modbus (no "VFD timeout") until you
pick a VFD. Run `$spindles` to see the exact id for your VFD, then set `$395`.

### Modbus VFD (RS485 on CN, UART1 GP24/25)
```
$374=3   ; Modbus baud: 0=2400 1=4800 2=9600 3=19200 4=38400 5=115200  (default 19200)
```
8N1, VFD slave address **1**. Set the VFD's own params to match (Huanyang: PD163=1 addr,
PD164=baud, PD165=8N1, PD001/PD002=2 for RS485 run+freq source). After wiring, select the
matching driver with `$395` (see above).

### Network (Ethernet) — baked static default
The firmware ships with a fixed default so the board comes up at a known IP after every
flash: **192.168.5.1 / 255.255.255.0**, hostname `rectabot`, static (`$301=0`). Change via
`$300..$304` if needed.

Two things worth knowing. The default only applies when NVS is reset — a board that already
has network settings stored keeps them. And it is genuinely baked in only **from the
2026-07-29 builds onward**; before that the setting lived in `my_machine.h` under the WiFi
names, the Ethernet driver never read it, and grblHAL's own default (DHCP) applied instead.
On an older image, a wiped board comes up on an unknown address and only USB gets you back in.

---

## 🔢 Steps/mm (per axis)
```
steps_per_mm = (steps_per_rev × microsteps) / lead_pitch_mm        (linear)
steps_per_deg = (steps_per_rev × microsteps) / degrees_per_motor_rev (rotary A)
```
| Setup | steps/mm |
|---|---|
| NEMA (200) + 8 µstep + 5 mm screw | 320 |
| NEMA (200) + 16 µstep + 5 mm screw | 640 |
| NEMA (200) + 8 µstep + 10 mm screw | 160 |
| GT2 belt + 20T pulley + 8 µstep | 40 |

Example linear axis (X): `$100=320  $110=2000  $120=200  $130=300` (steps/mm, rate, accel, travel).

---

## 🧭 Per-variant axis notes

| Variant | Axis config | Notes |
|---|---|---|
| **3axis** | X Y Z | `$23` for homing dir (X-,Y-,Z+). |
| **3axis-ganged-y** | X Y Z + Y2 | Y2 shares the Y switch. Match `$3` so both Y motors agree; set `$8` (ganged dir invert) if one runs backwards. |
| **3axis-autosquare-y** | X Y Z + Y2 | Wire 2nd Y switch to **GP36**. Set `$nn` Y auto-square offset after a square test (`$H`). |
| **4axis-rotary-a** | X Y Z A | A rotary: `$376=1` (mark A rotary), `$103` steps/deg, no A homing. |
| **4axis-a-ganged-y** | X Y Z A + Y2 | A rotary (as above) **and** Y2 ganged (shares Y switch). Validated: `$I`→`[AXS:4:XYZA]`. |
| **4axis-a-autosquare-y** | X Y Z A + Y2 | A rotary (as above) **and** Y2 auto-square. Wire 2nd Y switch to **GP37** (Y2 = M4 here, since A takes M3). Set Y auto-square offset after a square test (`$H`). |
| **5axis** | X Y Z A B | A,B not homed by default; set `$103`/`$104` and rates. |

Homing direction `$23` (bit set = home toward MAX): typical X-,Y- (toward MIN) + Z+ (toward
MAX). Verify each axis with a careful first `$H` (hand on E-stop). Enable in order: motor
direction (jog) → `$23` → `$22=1` homing → `$21=1` hard limits once `Pn` is clean.

---

## 🆘 Quick checks
- **Motor doesn't move:** confirm `$2=0` (NOT 31), `$4` enable invert, DM/TB driver current + microstep DIPs.
- **Wrong direction:** flip the axis bit in `$3`.
- **Phantom limit / Pn shows a limit at idle:** check `$5` invert for your switch type (NO vs NC).
- **VFD timeout:** VFD addr/baud/format must match (`$374`, addr 1, 8N1); RS485 A↔A B↔B + common GND.
- **Door holds the machine:** that's `SAFETY_DOOR` on GP42 — set `$14` DOOR bit (8) for your switch.

*Next: [Quick_Start_Guide.md](../../Docs/Quick_Start_Guide.md) and [Docs/Pinout.md](../../Docs/Pinout.md).*
