# RectaBot v1.0 — firmware build variants

Same board (RectaBot v1.0), different machine kinematics. Pick the variant that matches
your machine and flash its `.uf2`. All variants share **one** board map
(`boards/rectabot_v1_map.h`) and **one** `my_machine.h`; a variant is just a `build.conf`
that passes compile-wide options (`N_AXIS`, ganging) so grbl core and the driver agree.

## Variant matrix

| Variant | Axes | Extra motor | Homing switches | Use case |
|---|---|---|---|---|
| **3axis** | X Y Z | — | X-(33) Y-(34) Z+(35) | standard 3-axis router/mill |
| **3axis-ganged-y** | X Y Z | Y2 (M3) | X- Y- Z+ (Y2 shares Y34) | dual-Y gantry, one Y switch |
| **3axis-autosquare-y** | X Y Z | Y2 (M3) | X- Y- Z+ **+ Y2(36)** | dual-Y gantry, self-squaring |
| **4axis-rotary-a** | X Y Z A | A rotary (M3) | X- Y- Z+ (A not homed) | 3-axis + rotary A |
| **4axis-a-ganged-y** | X Y Z A | A (M3) + Y2 (M4) | X- Y- Z+ (Y2 shares Y34) | rotary A **and** dual-Y |
| **4axis-a-autosquare-y** | X Y Z A | A (M3) + Y2 (M4) | X- Y- Z+ **+ Y2(37)** | rotary A **and** self-squaring dual-Y |
| **5axis** | X Y Z A B | A (M3) + B (M4) | X- Y- Z+ (A,B not homed) | five independent axes |

Motor channels: X/Y/Z = motor0/1/2 (STEP GP8/9/10). M3 = GP11/16/21, M4 = GP12/17/22.
GP42 = **safety door**. Coolant on CN40 (`+5V / VAC / FLOOD / MIST / GND`). Modbus VFD on
UART1 (GP24/25), default 19200 8N1.

## Flashing
Pick `grblHAL_RectaBot_<variant>_v<x.y>.uf2` for your machine and flash it
(BOOTSEL + copy, or via RectaControl's Firmware panel). See `CHANGELOG.md` here for
what changed per version.

## Rebuilding a variant
```
./scripts/build-variant.ps1 <variant-name>
```
The script reads `variants/<name>/build.conf`:
```
N_AXIS=4                 # optional, default 3
DEFINES=Y_GANGED=1       # optional, space-separated compile-wide -D defines
VERSION=1.0              # used in the output .uf2 filename
```
No file swapping — options are passed compile-wide via `-DRECTABOT_N_AXIS` /
`-DRECTABOT_DEFINES` (see `CMakeLists.txt`). Output lands back in the variant folder.

## Per-machine setup notes
- **auto-square (Y):** wire the 2nd Y home switch to the Y2 motor's limit terminal —
  **GP36 ("A_MIN" pad)** on the 3-axis variant (Y2 = M3), or **GP37 ("B_MIN" pad)** on the
  4-axis `4axis-a-autosquare-y` variant (A takes M3, so Y2 = M4). `$pins` confirms it.
- **rotary A:** mark A as rotary and set steps/deg (`$376`, `$103`); A is not homed.
- **safety door (GP42):** opening the door holds until closed; set `$14` DOOR bit to
  match your switch (neutral default does not trip with nothing connected).
- **dual-Y ganged (no square):** both Y motors share the single Y switch (GP34).
