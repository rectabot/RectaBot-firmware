# RectaBot v1.0 firmware — variant CHANGELOG

All variants share `boards/rectabot_v1_map.h` + `my_machine.h`; the only per-variant
file is `build.conf` (compile-wide `N_AXIS` + `DEFINES`). Flash the highest version of
the variant that matches your machine. A new version must be an improvement — if it
regresses, delete it and step back to the previous one.

## 2026-07-29 — build identity, alarm codes, and a network default that was never applied

All seven rebuilt. No version bump: the filenames and the machine configurations are
unchanged, only the firmware behind them.

- **Every build stamps itself into `$I`** — `[PLUGIN:RectaBot firmware v1.0 <variant> <date>]`.
  Until now nothing on the board said which image it was running: `[VER:]` moves only with
  grbl core, `[BOARD:]` is a constant, and `[AXS:4:XYZA]` reads *identically* for
  `4axis-rotary-a` and `4axis-a-ganged-y`. That gap cost a gantry on 29 Jul — the single-Y
  image went onto a dual-Y machine, homing "succeeded" twice on one motor, and the job was
  E-stopped on its first Y move. The stamp is what let the log say so afterwards.
- **`$10` bit 10 on by default** (`DEFAULT_REPORT_ALARM_SUBSTATE=1`): the status report
  carries the alarm CODE, not just the word "Alarm", so a sender that connects to a machine
  already in alarm can still name the fault and offer the procedure.
- **Ethernet defaults are finally real**: `NETWORK_HOSTNAME="rectabot"`, `NETWORK_IPMODE=0`
  (static), `NETWORK_IP/GATEWAY/MASK` — set compile-wide in `CMakeLists.txt`. The line below
  claiming a static 192.168.5.1 default was **wrong until today**: `my_machine.h` set the
  `NETWORK_STA_*` names, which are WiFi-only and read by `wifi.c`, while the W5500 driver
  reads the unprefixed `NETWORK_*` in `networking/wiznet/enet.c` — a file that never sees
  `my_machine.h`. grblHAL's own default therefore applied, and that is `NETWORK_IPMODE 1` =
  **DHCP**. Any static address lived in NVS alone, so every settings wipe put the board on an
  unknown address, off the network, reachable only over USB. It takes effect on the next NVS
  reset; boards with settings already stored keep what they have.

**Reminder that earned its place here:** flashing a variant whose axis count *or* motor count
differs from the running one relays grblHAL's settings and **resets NVS to factory** —
including the spindle and the network. Same axis count is not enough: `4axis-a-ganged-y` →
`4axis-rotary-a` wiped a fully tuned machine. Export `$$` first (RectaControl does it on every
read, into `Documents\RectaControl\settings`).

## v1.0 — 2026-07-23 — initial variant matrix

First official multi-variant release: seven builds covering the kinematics the RectaBot
v1.0 hardware supports. All compile clean (pico-sdk 2.2.0).

| Variant | N_AXIS | compile defines | UF2 size | validation |
|---|---|---|---|---|
| 3axis | 3 | — | 858 KB | compile |
| 3axis-ganged-y | 3 | `Y_GANGED=1` | 858 KB | compile |
| 3axis-autosquare-y | 3 | `Y_AUTO_SQUARE=1` | 859 KB | compile |
| 4axis-rotary-a | 4 | — | 874 KB | compile |
| 4axis-a-ganged-y | 4 | `Y_GANGED=1` | 874 KB | **HW** (Modbus sniff OK, `$I`→`[AXS:4:XYZA]`) |
| 4axis-a-autosquare-y | 4 | `Y_AUTO_SQUARE=1` | 876 KB | compile (Y2→M4/GP37 verified via preprocessor) |
| 5axis | 5 | — | 884 KB | compile |

Common to all (carried over from the bring-up fixes):
- **Fully-loaded spindle set** (`SPINDLE0_ENABLE = SPINDLE_ALL_VFD`, `N_SPINDLE=8`): the
  0-10V analog PWM spindle **plus every Modbus VFD driver** (Huanyang v1/v2, Delta GS20,
  YASKAWA/YL620A, generic MODVFD, H100, Nowforever) are compiled into every build. Pick the
  active one at runtime with `$395`; the default is the analog PWM spindle, so a fresh board
  runs the 0-10V output and never spams "VFD timeout" until a VFD is chosen. This is what
  grew the UF2 by ~130 KB vs. the earlier analog-only + Huanyang builds.
- **Coolant** pins match CN40 silk: `VAC=GP0`, `FLOOD=GP1`, `MIST=GP2` (M62/M63, M8, M7).
- **GP42 = safety door** (`SAFETY_DOOR`, neutral default; set `$14` DOOR bit for polarity).
- **Modbus VFD** bound to UART1 / GP24-25 (`MODBUS_RTU_STREAM=1`) — fixes the constant
  "VFD timeout" caused by frames defaulting to the pendant UART. Default 19200 8N1, addr 1.
- **Static network** default 192.168.5.1 — *not actually in effect until 2026-07-29; see above.*

Architecture: variants are **build.conf-only** (no per-variant copies of the board map /
my_machine.h). Limit inputs GP36/GP37 are claimed **only** for an auto-squared axis, so
rotary A/B (4/5-axis) and plain ganged Y2 no longer risk phantom hard-limit trips. The
auto-squared Y2 home switch follows the motor channel grbl assigns it: **GP36 (M3)** on the
3-axis variant, **GP37 (M4)** on `4axis-a-autosquare-y` (A occupies M3).
