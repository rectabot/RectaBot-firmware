/*
  rectabot_v1_map.h — RectaBot v1.0 5 Axis CNC Controller pin map for grblHAL

  Copyright (c) 2026 Filip Perić

  grblHAL is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  grblHAL is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with grblHAL. If not, see <http://www.gnu.org/licenses/>.

  "RectaBot" and the Recta product-family names are trademarks of the project and
  are NOT covered by this licence — see the brand notice in the hardware repository.

  Hardware: RP2350B (QFN-80) + W5500 Ethernet + W25Q128 Flash
  Stepper level shift: 74HC14D (Schmitt INVERTER) → Common Anode drivers, so STEP
                       needs NO invert ($2=0); ENABLE inverted per axis ($4=15 for 4-axis)
  Inputs: LTV-217-B-G optocouplers × 10, isolated 24V_ISO domain
  Coolant: through 74HC14D → SSR (inverted!)

  SPI buses (two separate buses!):
    - SPI0: W5500 Ethernet (spi.c, generic SPI_PORT)
    - SPI1: microSD card   (sd_spi.c, SD_SPI_PORT)

  Pinout reference: Docs/Reference/Pinout.md
*/

#if RP_MCU != 2350
#error "Board has a RP2350 processor!"
#endif

// RectaBot v1.0 is an RP2350B (QFN-80, 48 GPIO). It MUST be built for the RP2350B target
// so NUM_BANK0_GPIOS=48 and the 64-bit DIGITAL_IN macro is used. If the build slips to the
// RP2350A target ("pico2", 30 GPIO) — e.g. the VSCode Pico extension rewrote PICO_BOARD —
// every input on GP32-47 (ALL limits + ESTOP/probe/cycle-start/hold/door) silently reads the
// wrong register and never triggers. Fail LOUD here instead of shipping dead inputs.
// Fix: PICO_BOARD=weact_studio_rp2350b_core (see CMakeLists.txt). Builds via Claude use it.
#if defined(PICO_RP2350A) && PICO_RP2350A
#error "Wrong target: RP2350A ('pico2'). RectaBot v1.0 is RP2350B — set PICO_BOARD=weact_studio_rp2350b_core (inputs on GP32-47 would be dead otherwise)."
#endif
#if defined(NUM_BANK0_GPIOS) && (NUM_BANK0_GPIOS < 48)
#error "NUM_BANK0_GPIOS < 48: not an RP2350B target. RectaBot uses GP32-47 for limits/controls; set PICO_BOARD=weact_studio_rp2350b_core."
#endif

#if N_ABC_MOTORS > 2
#error "RectaBot supports maximum 2 ABC motors (A + B for Y2 tandem)!"
#endif

#define BOARD_NAME "RectaBot v1.0"
#define BOARD_URL "https://rectabot.org"

// =============================================================
// STEPPER OUTPUTS (through 74HC14D Schmitt inverter → DM556 Common Anode)
// PIO requires consecutive pins for STEP!
// =============================================================

#define STEP_PORT               GPIO_PIO
#define STEP_PINS_BASE          8  // GP8..GP12 (X, Y, Z, A, B)

#define DIRECTION_PORT          GPIO_OUTPUT
#define DIRECTION_OUTMODE       GPIO_MAP
#define X_DIRECTION_PIN         13
#define Y_DIRECTION_PIN         14
#define Z_DIRECTION_PIN         15

#define ENABLE_PORT             GPIO_OUTPUT
#define X_ENABLE_PIN            18
#define Y_ENABLE_PIN            19
#define Z_ENABLE_PIN            20

#if N_ABC_MOTORS > 0
#define M3_AVAILABLE
#define M3_DIRECTION_PIN        16
#define M3_ENABLE_PIN           21
#endif

#if N_ABC_MOTORS == 2
#define M4_AVAILABLE
#define M4_DIRECTION_PIN        17
#define M4_ENABLE_PIN           22
#endif

// =============================================================
// LIMIT SWITCHES (via LTV-217 optocouplers, 24V_ISO)
// GP33-37: X_MIN, Y_MIN, Z_MAX, A_MIN, B_MIN
// =============================================================

#define X_LIMIT_PIN             33
#define Y_LIMIT_PIN             34
#define Z_LIMIT_PIN             35
#define LIMIT_INMODE            GPIO_MAP

// Extra motor limit inputs (GP36/GP37) are claimed ONLY for an auto-squared axis,
// whose 2nd motor needs its own home switch. Rotary A/B (4/5-axis) are not homed and
// plain ganged Y2 shares the Y switch -> leave GP36/GP37 free (no phantom hard-limit trips).
//
// Which motor channel Y2 lands on depends on N_AXIS (grbl assigns the ganged motor to the
// highest channel — see grbl/motor_pins.h Y2_MOTOR_IDX):
//   3-axis (XYZ)   -> A/B absent   -> Y2 = motor3 (M3) -> home switch on GP36 ("A_MIN" pad)
//   4/5-axis (…A…) -> A occupies M3 -> Y2 = motor4 (M4) -> home switch on GP37 ("B_MIN" pad)
// grbl derives Y2_LIMIT_PIN from M3_LIMIT_PIN / M4_LIMIT_PIN accordingly, so define the one
// that matches Y2's channel and leave the other free.
#if Y_AUTO_SQUARE
 #if N_AXIS >= 4
  #define M4_LIMIT_PIN          37  // 2nd Y switch (Y2 auto-square; Y2 = motor4 when A present)
 #else
  #define M3_LIMIT_PIN          36  // 2nd Y switch (Y2 auto-square; Y2 = motor3 when N_AXIS=3)
 #endif
#endif

// =============================================================
// CONTROL INPUTS (preko LTV-217 optokaplera)
// =============================================================

#define AUXINPUT0_PIN           38  // ESTOP
#define AUXINPUT1_PIN           39  // PROBE
#define AUXINPUT2_PIN           40  // CYCLE_START
#define AUXINPUT3_PIN           41  // FEED_HOLD
#define AUXINPUT4_PIN           42  // DOOR (safety door input; set $14 invert per switch type)

#if CONTROL_ENABLE & CONTROL_HALT
#define RESET_PIN               AUXINPUT0_PIN
#endif

#if PROBE_ENABLE
#define PROBE_PIN               AUXINPUT1_PIN
#endif

#if CONTROL_ENABLE & CONTROL_CYCLE_START
#define CYCLE_START_PIN         AUXINPUT2_PIN
#endif

#if CONTROL_ENABLE & CONTROL_FEED_HOLD
#define FEED_HOLD_PIN           AUXINPUT3_PIN
#endif

#if SAFETY_DOOR_ENABLE
#define SAFETY_DOOR_PIN         AUXINPUT4_PIN
#elif MOTOR_FAULT_ENABLE
#define MOTOR_FAULT_PIN         AUXINPUT4_PIN
#endif

// =============================================================
// SPINDLE / LASER (PWM via GP27, shared between spindle and laser)
// =============================================================

#define AUXOUTPUT0_PORT         GPIO_OUTPUT  // Spindle enable
#define AUXOUTPUT0_PIN          30
#define AUXOUTPUT1_PORT         GPIO_OUTPUT  // Spindle direction
#define AUXOUTPUT1_PIN          31
#define AUXOUTPUT2_PORT         GPIO_OUTPUT  // Spindle PWM (shared with laser)
#define AUXOUTPUT2_PIN          27

#if DRIVER_SPINDLE_ENABLE
#define SPINDLE_PORT            GPIO_OUTPUT
#endif
#if DRIVER_SPINDLE_ENABLE & SPINDLE_ENA
#define SPINDLE_ENABLE_PIN      AUXOUTPUT0_PIN
#endif
#if DRIVER_SPINDLE_ENABLE & SPINDLE_DIR
#define SPINDLE_DIRECTION_PIN   AUXOUTPUT1_PIN
#endif
#if DRIVER_SPINDLE_ENABLE & SPINDLE_PWM
#define SPINDLE_PWM_PIN         AUXOUTPUT2_PIN
#endif

// =============================================================
// COOLANT / AUXILIARY (via 74HC14D → SSR — INVERTED!)
// =============================================================

// CN40 silkscreen order (pin1..5): +5V / VAC / FLOOD / MIST / GND → GP0=VAC, GP1=FLOOD, GP2=MIST
#define AUXOUTPUT3_PORT         GPIO_OUTPUT  // MIST (M7)
#define AUXOUTPUT3_PIN          2
#define AUXOUTPUT4_PORT         GPIO_OUTPUT  // FLOOD (M8)
#define AUXOUTPUT4_PIN          1
#define AUXOUTPUT5_PORT         GPIO_OUTPUT  // VAC (M62/M63)
#define AUXOUTPUT5_PIN          0

#if COOLANT_ENABLE
#define COOLANT_PORT            GPIO_OUTPUT
#endif
#if COOLANT_ENABLE & COOLANT_MIST
#define COOLANT_MIST_PIN        AUXOUTPUT3_PIN
#endif
#if COOLANT_ENABLE & COOLANT_FLOOD
#define COOLANT_FLOOD_PIN       AUXOUTPUT4_PIN
#endif

// =============================================================
// COMMUNICATION
// =============================================================

// UART0 — RS422 Pendant (Full Duplex via SP3485)
#define SERIAL_PORT             0
#define UART_0_TX_PIN           28
#define UART_0_RX_PIN           29

// UART1 — RS485 Modbus (Half Duplex via SP3485)
#define SERIAL1_PORT            1
#define UART_1_TX_PIN           24
#define UART_1_RX_PIN           25
// Bind Modbus RTU to this stream (uart1, instance 1). Without this it defaults to
// -1 (auto) and claims the FIRST modbus_ready stream = uart0 (GP28/29, pendant),
// so VFD frames never reach the RS485 transceiver -> constant "VFD timeout".
#define MODBUS_RTU_STREAM       1

// RS485 DE/RE direction control
#define AUXOUTPUT6_PORT         GPIO_OUTPUT
#define AUXOUTPUT6_PIN          26  // RS485 DE/RE (communication direction)
#define MODBUS_DIR_AUX          6   // reference to AUXOUTPUT6

// =============================================================
// SPI0 — W5500 Ethernet (driven by spi.c via generic SPI_PORT)
// =============================================================

#if ETHERNET_ENABLE
#define SPI_PORT                0
#define SPI_MISO_PIN            4
#define SPI_CS_PIN              5
#define SPI_SCK_PIN             6
#define SPI_MOSI_PIN            7
#define SPI_IRQ_PIN             23  // W5500 INTn
#define SPI_RST_PIN             32  // W5500 RSTn (4.7k pull-up)
#endif

// =============================================================
// SPI1 — microSD card (driven by sd_spi.c via SD_SPI_PORT)
// Separate physical bus from the W5500 — do NOT route through spi.c/SPI_PORT.
// =============================================================

#if SDCARD_ENABLE
#define SD_SPI_PORT             1
#define SD_SPI_MOSI_PIN         43
#define SD_SPI_MISO_PIN         44
#define SD_CS_PIN               45
#define SD_SPI_SCK_PIN          46
#define SD_DETECT_PIN           3   // Card Detect switch
#endif

// =============================================================
// USB
// =============================================================

#define VBUS_DETECT_PIN         47  // USB VBUS via 10k/10k divider (2.5V when connected)

// =============================================================
// INVERT MASKS
// The 74HC14D is a Schmitt INVERTER, but the drivers are wired Common Anode,
// so the inversion is already accounted for on STEP — no step-invert is needed.
// Values below are the ones validated on the reference board ($$ dump).
// =============================================================

#define DEFAULT_STEPPER_IDLE_LOCK_TIME 25
#define DEFAULT_STEP_PULSE_DELAY       0
#define DEFAULT_STEP_PULSE_MICROSECONDS 4

// $6 and $14 defaults are NOT set here — see CMakeLists.txt. This file is included
// from driver.h, which grbl/settings.c never includes; the defaults table is built
// there, from config.h alone, so a #define in this header would be compiled into
// the driver and silently ignored by the code that actually uses it.

// Board-determined (from the 74HC14D level-shifter + LTV-217 opto inputs). These
// describe the PCB, not the machine, so they are compiled in as defaults rather
// than left for someone to type after flashing:
//   $2=0    STEP invert OFF   — Common Anode already accounts for the 74HC14D
//                               inversion; $2!=0 holds the opto on at idle (missed steps)
//   $4=15   ENABLE invert     — the 74HC14D inverts EN, so invert on every axis:
//                               7 = 3-axis, 15 = 4-axis, 31 = 5-axis
//   $5=0    LIMIT invert OFF  — the opto inputs already read active-low
//   $6=1    PROBE invert ON
//   $14=14  CONTROL invert    — feed hold + cycle start + safety door
//
// $2, $4 and $5 already match the core's own defaults ($4 via AXES_BITMASK), which
// is luck rather than design. $6 and $14 did not, and $14 is the one that bites:
// with it at 0 the safety door input reads ajar the moment the board comes up on
// defaults, grblHAL enters STATE_SAFETY_DOOR, and the core suspends the line
// parser. The board then answers '?' and every realtime byte while ignoring $I,
// $$, $X and even a bare newline — alive, greeting, and deaf to every command.
//
// That is the exact failure of 29 Jul 2026, and it was never a poisoned settings
// image: flashing a variant wiped NVS, the board came up on defaults, and defaults
// do not describe this PCB. Reflashing could not fix it because reflashing does not
// restore settings; what fixed it was the settings coming back. Reproduced
// deliberately on 30 Jul by erasing NVS on purpose — the board came up in
// Door:1 / Pn:HSDP, where H, S and D are precisely the three bits of $14=14 and P
// is $6. Same reasoning as the network defaults: a board booting on defaults has to
// land somewhere a person can talk to it from.
//
// Machine-specific (depend on wiring/mechanics — the user sets these, NOT fixed):
//   $3      DIRECTION invert  — jog each axis; flip that axis's bit if it runs backwards
//   $23     HOMING direction  — which end each axis homes toward
//   $100.. steps/mm, rates, accel, travel
