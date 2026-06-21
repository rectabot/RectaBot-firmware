# RectaBot firmware variants

Each subfolder is a self-contained firmware configuration: its own `my_machine.h`,
`rectabot_v1_map.h`, an optional `build.conf`, and the **prebuilt `.uf2`** so you can
re-flash without rebuilding.

## Building a variant

```powershell
# from the Firmware/ folder
./scripts/build-variant.ps1 <variant-name>
```

The script temporarily copies the variant's `my_machine.h` + `rectabot_v1_map.h` over
the root files, builds into `build-<variant>/`, copies out
`grblHAL_RectaBot_<variant>.uf2`, and then **always restores** the root files
(even on failure). `build.conf` may set `N_AXIS=<n>` (passed compile-wide as
`-DRECTABOT_N_AXIS`, required because grbl core sees only `config.h`, not `my_machine.h`).

## Flashing (UF2 / BOOTSEL)

1. Hold **BOOT** (SW2), tap **RUN** (SW3), release BOOT — board mounts as a USB drive `RPI-RP2`.
2. Copy the variant's `.uf2` onto that drive. The board reboots into the new firmware.

(RectaControl's Firmware panel automates steps — it detects the `RPI-RP2` drive and
copies the selected `.uf2`.)

---

## `current-bringup/`

The configuration as flashed during the June 2026 hardware bring-up: **X / Y / Z** with
Y auto-square (grbl core at default `N_AXIS=3`). Two prebuilt images are kept:
`grblHAL_RectaBot_current.uf2` (released) and `grblHAL_RectaBot_bringup_jun17.uf2`.

## `4axis-ganged/`

**X, Y, Z, A** with a ganged second Y motor. For the workshop machine (1480×750mm).

| Axis | Motor | STEP | DIR | EN | Limit |
|------|-------|------|-----|----|-------|
| X | 0 | GP8 | GP13 | GP18 | X_MIN GP33 (home −) |
| Y | 1 | GP9 | GP14 | GP19 | Y_MIN GP34 (home −) |
| Z | 2 | GP10 | GP15 | GP20 | Z_MAX GP35 (home +) |
| A *(rotary)* | M3 | GP11 | GP16 | GP21 | none (no homing) |
| Y2 *(ganged)* | M4 | GP12 | GP17 | GP22 | none (shares Y_MIN) |

- `N_AXIS=4`, `Y_GANGED` (not auto-square — one shared Y limit switch).
- **GP42** (was DOOR) → `X_LIMIT_PIN_MAX`: a single **NC over-travel chain** of all far-end
  switches wired in series. Any switch opening (or a broken wire) trips a **hard-limit
  alarm** — protects against lost steps. Never used for homing.

### `$$` settings to apply after flashing
- `$2=0`, `$3=0` — STEP/DIR invert (validated for the 74HC14D + Common Anode wiring).
  Set the per-axis bit in `$3` so each axis moves `+` in the right direction.
- `$4` — enable invert: verify on the machine (likely `1`).
- `$5` — limit invert: set so the **intact** NC chain reads as *not triggered*.
- `$21=1` — **hard limits ON** (required for the GP42 chain to halt the machine).
- `$22` homing enable; `$23` homing dir mask with the **Z bit set** (Z homes up/MAX).
- Homing cycles (`$44`/`$45`): home X, Y, Z — **do not** include A (no limit switch).
- Mark **A as rotary** so it isn't scaled like a linear axis.
