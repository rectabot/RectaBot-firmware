# RectaBot v1.0 firmware — variant CHANGELOG

All variants share `boards/rectabot_v1_map.h` + `my_machine.h`; the only per-variant
file is `build.conf` (compile-wide `N_AXIS` + `DEFINES`). Flash the highest version of
the variant that matches your machine. A new version must be an improvement — if it
regresses, delete it and step back to the previous one.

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
- **Static network** default 192.168.5.1.

Architecture: variants are **build.conf-only** (no per-variant copies of the board map /
my_machine.h). Limit inputs GP36/GP37 are claimed **only** for an auto-squared axis, so
rotary A/B (4/5-axis) and plain ganged Y2 no longer risk phantom hard-limit trips. The
auto-squared Y2 home switch follows the motor channel grbl assigns it: **GP36 (M3)** on the
3-axis variant, **GP37 (M4)** on `4axis-a-autosquare-y` (A occupies M3).
