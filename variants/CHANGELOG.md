# RectaBot v1.0 firmware — variant CHANGELOG

All variants share `boards/rectabot_v1_map.h` + `my_machine.h`; the only per-variant
file is `build.conf` (compile-wide `N_AXIS` + `DEFINES`). Flash the highest version of
the variant that matches your machine. A new version must be an improvement — if it
regresses, delete it and step back to the previous one.

## 2026-12-19 — what a bare board shows, as opposed to a wired machine

No rebuild; the images are the ones from 30 Jul. A `3axis` image went onto a new board
with 24 V, USB and Ethernet and nothing else connected, and two statements made here and
in the docs turned out to describe the reference machine rather than the board.

- **A bare board comes up in `Alarm:10` with `Pn:XYZE`, not in `Idle` with an empty `Pn:`.**
  The 30 Jul check below was made on the reference machine, where normally-closed limit
  switches and an E-stop close those circuits. `$14=14` inverts feed hold, cycle start and
  door — those three do stay quiet unwired — but leaves E-stop as it is, so an open CN26
  reads as pressed; bridging `GND`–`SIG` there clears it and the board jogs. That is the right polarity for a normally-closed button and the default
  stays; a board with no E-stop yet needs `$14=78`. `CONFIG.md` said `$14=6`, which would
  bring back the unwired-door lockout of 29 Jul; it now gives the factory value and the
  E-stop bit.
- **The YL620-A spindle takes its range from `$31`…`$30`.** The driver locks no range of its
  own, so the factory `$30=1000` caps every `S` word at 1000 RPM. With `$30=24000`,
  `$31=6000` and a restart, `$SPINDLESH` reads `6000.0,24000.0`; against a stand-in drive on
  CN32, `M3 S12000` goes out as 200.0 Hz and reads back as 12000. Written up in the main
  repo's `VFD_Modbus_Setup.md` §4a.

## 2026-07-30 — the 29 Jul "dead board" explained, and a way back into one

All seven rebuilt. No version bump. Everything below was proven on hardware the same day,
including by deliberately breaking a working machine and recovering it over the wire.

- **The 29 Jul failure was never a corrupted settings image.** A board that booted, greeted
  over both links, and then ignored `$I`, `$$`, `$X` and even a bare newline was running on
  **factory defaults that do not describe this PCB**. `$14` (control signal inversion)
  defaulted to 0, so the safety door input — which nothing is wired to, on any normal machine
  — read as ajar behind the LTV-217 optos. grblHAL entered `STATE_SAFETY_DOOR` and the core
  suspends the line parser in that state. Realtime bytes still worked, which is why `?`
  answered while every command was met with silence. A sender that never receives `[AXS:]`
  falls back to three axes, so the machine appeared to lose one too.
  Reproduced on demand by erasing NVS on purpose: the board came up `Door:1` / `Pn:HSDP`,
  where H, S and D are exactly the three bits of `$14=14` and P is `$6`.
  Reflashing could never have fixed it — flashing does not touch NVS. What fixed it in July
  was the settings coming back, not `picotool erase -a`.
- **`$14=14` and `$6=1` are now compiled in** (`CMakeLists.txt`, not the board map — see the
  note there). A board coming up on defaults now lands in `Idle` with an empty `Pn:`, with
  nothing wired to its control inputs. `$2`, `$4` and `$5` already matched upstream's
  defaults; that was luck, and the comment now says where the fix goes if it runs out.
- **Two realtime byte pairs reach a board the parser cannot** — `8D 8D 8E` enters the UF2
  bootloader, `8D 8D 8F` erases settings and reboots. Both are dispatched from the receive
  interrupt, ahead of the parser and ahead of the blocking-event gate that makes a halted
  machine refuse `$` commands. `$UF2` remains the normal way in; it is not enough when the
  board is wedged, which is precisely when it is needed. The prefix is required twice and
  expires after 250 ms: a file streamed from the SD card is read as raw bytes and passes
  through this same interrupt, and a file put on the card by hand answers to nobody.
  Verified on hardware that a single prefix, a timed-out prefix, an interrupted sequence and
  a G-code line with the raw bytes embedded all do nothing.
- **`$REBOOT` no longer hard-faults the board.** `hal.reboot` was never set on this driver and
  `grbl/system.c` calls it without checking, so the documented command was a jump through a
  null pointer: MCU dead where it stood, Ethernet gone, USB enumerated and mute. It looked
  exactly like a firmware hang, and the 19-second hang before the socket dropped was the dead
  MCU never tearing it down — not, as first assumed, a sender bug. Now a plain watchdog
  reset: the connection drops in half a second and the board comes back. `$I` advertises
  `REBOOT` in `[NEWOPT:]` when this is present, which is the quickest way to tell the images
  apart. This also revived `ESC`+`0x14` and the WebUI's `RESTART`, both silently dead for the
  same reason.

**All seven verified on hardware**, the same evening, on the reference machine — the
first time anything but `4axis-a-ganged-y` had ever run on a board. Each was flashed in
turn and checked for: the build stamp naming that variant, the axis count, `Idle` with an
empty `Pn:` on a freshly wiped NVS, and limit / E-stop / probe inputs responding. No
motion was commanded at any point.

| Variant | `[AXS:]` | ganged flag in `[OPT:]` | |
|---|---|---|---|
| `3axis` | `3:XYZ` | — | ✓ |
| `3axis-ganged-y` | `3:XYZ` | `2` | ✓ |
| `3axis-autosquare-y` | `3:XYZ` | `2` | ✓ ¹ |
| `4axis-rotary-a` | `4:XYZA` | — | ✓ |
| `4axis-a-ganged-y` | `4:XYZA` | `2` | ✓ |
| `4axis-a-autosquare-y` | `4:XYZA` | `2` | ✓ ¹ |
| `5axis` | `5:XYZAB` | — | ✓ |

¹ Both auto-square images sit with `Pn:Y` permanently asserted on this machine, because
auto-square wants a second Y limit switch and a ganged gantry has one. An unconnected limit
input reads as triggered, so **anyone flashing an auto-square variant without that second
switch gets a limit that never clears and a machine that cannot home.** It looks exactly
like a broken board. Confirmed as wiring rather than image by `3axis-ganged-y`, which is
clean on the same hardware.

The two four-axis variants report an identical `[AXS:4:XYZA]` — the build stamp is the
primary way to tell them apart, and the `2` in `[OPT:]` (`hal.stepper.get_ganged`) is a
real secondary, now checked on hardware. That is the gap that cost a gantry on 29 Jul.

**Recovering a board that answers `?` but nothing else:** send `8D 8D 8E` over USB to reach the
bootloader, flash, then `8D 8D 8F` to clear NVS so the corrected defaults are written — in that
order, because a compiled default is only used when there is nothing to read, and flashing
leaves the old settings standing. Then restore `$$` from a backup: defaults are usable, but
they are not your machine, and homing on factory steps/mm and homing direction is how a gantry
meets its own frame.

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
