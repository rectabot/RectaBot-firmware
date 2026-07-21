# RectaBot v1.0 firmware — variant CHANGELOG

All variants share `boards/rectabot_v1_map.h` + `my_machine.h`; the only per-variant
file is `build.conf` (compile-wide `N_AXIS` + `DEFINES`). Flash the highest version of
the variant that matches your machine. A new version must be an improvement — if it
regresses, delete it and step back to the previous one.

## v1.0 — 2026-06-21 — initial variant matrix

First official multi-variant release: six builds covering the kinematics the RectaBot
v1.0 hardware supports. All compile clean (pico-sdk 2.2.0).

| Variant | N_AXIS | compile defines | UF2 size | validation |
|---|---|---|---|---|
| 3axis | 3 | — | 855 KB | compile |
| 3axis-ganged-y | 3 | `Y_GANGED=1` | 856 KB | compile |
| 3axis-autosquare-y | 3 | `Y_AUTO_SQUARE=1` | 856 KB | compile |
| 4axis-rotary-a | 4 | — | 852 KB | compile |
| 4axis-a-ganged-y | 4 | `Y_GANGED=1` | 852 KB | **HW** (Modbus sniff OK, `$I`→`[AXS:4:XYZA]`) |
| 5axis | 5 | — | 860 KB | compile |

Common to all (carried over from the bring-up fixes):
- **Coolant** pins match CN40 silk: `VAC=GP0`, `FLOOD=GP1`, `MIST=GP2` (M62/M63, M8, M7).
- **GP42 = safety door** (`SAFETY_DOOR`, neutral default; set `$14` DOOR bit for polarity).
- **Modbus VFD** bound to UART1 / GP24-25 (`MODBUS_RTU_STREAM=1`) — fixes the constant
  "VFD timeout" caused by frames defaulting to the pendant UART. Default 19200 8N1, addr 1.
- **Static network** default 192.168.5.1.

Architecture: variants are now **build.conf-only** (no per-variant copies of the board
map / my_machine.h). Limit inputs GP36/GP37 are claimed **only** for an auto-squared axis,
so rotary A/B (4/5-axis) and plain ganged Y2 no longer risk phantom hard-limit trips.
