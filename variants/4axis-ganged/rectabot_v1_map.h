/*
  rectabot_v1_map.h — RectaBot v1.0 — 4-AXIS GANGED VARIANT pin map for grblHAL

  Axis/motor layout (N_AXIS=4, set compile-wide in CMakeLists.txt):
    X  -> motor0  STEP GP8  DIR GP13 EN GP18   limit X_MIN GP33 (home -)
    Y  -> motor1  STEP GP9  DIR GP14 EN GP19   limit Y_MIN GP34 (home -)
    Z  -> motor2  STEP GP10 DIR GP15 EN GP20   limit Z_MAX GP35 (home +)
    A  -> M3      STEP GP11 DIR GP16 EN GP21   NO LIMIT (rotary, no homing)
    Y2 -> M4      STEP GP12 DIR GP17 EN GP22   NO LIMIT (Y_GANGED, shares Y MIN)
  GP42 (ex-DOOR) -> X_LIMIT_PIN_MAX = combined NC over-travel chain of all far-end
                    switches. Any open -> hard-limit alarm (needs $21=1). Pure
                    safety (lost-steps protection), never used for homing.

  Hardware: RP2350B (QFN-80) + W5500 Ethernet + W25Q128 Flash
  Stepper level shift: 74HC14D (Schmitt INVERTER) → STEP/DIR/EN INVERT_MASK required!
  Inputs: LTV-217-B-G optocouplers × 10, isolated 24V_ISO domain
  Coolant: through 74HC14D → SSR (inverted!)

  SPI buses (two separate buses!):
    - SPI0: W5500 Ethernet (spi.c, generic SPI_PORT)
    - SPI1: microSD card   (sd_spi.c, SD_SPI_PORT)

  Pinout reference: Docs/Pinout.md
*/

#if RP_MCU != 2350
#error "Board has a RP2350 processor!"
#endif

#if N_ABC_MOTORS > 2
#error "RectaBot supports maximum 2 ABC motors (A + B for Y2 tandem)!"
#endif

#define BOARD_NAME "RectaBot v1.0"
#define BOARD_URL "https://github.com/kingort/RectaBot"

// =============================================================
// STEPPER OUTPUTS (through 74HC14D Schmitt inverter → DM556 Common Anode)
// PIO requires consecutive pins for STEP!
// =============================================================

#define STEP_PORT               GPIO_PIO
#define STEP_PINS_BASE          8  // GP8..GP12 (X, Y, Z, A, Y2)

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
// GP33-35: X_MIN, Y_MIN, Z_MAX (home switches)
// GP42   : SAFETY DOOR input (AUXINPUT4) — opening the door holds until closed.
// A (M3): no limit (rotary). Y2 (M4): no limit (ganged, shares Y MIN).
// GP36/GP37 left free in this variant.
// =============================================================

#define X_LIMIT_PIN             33
#define Y_LIMIT_PIN             34
#define Z_LIMIT_PIN             35
#define LIMIT_INMODE            GPIO_MAP

// NOTE: A (M3) and Y2 (M4) intentionally have NO limit pins in this variant.
//       GP42 is the SAFETY DOOR input (AUXINPUT4) — see control inputs below.
//       M3_LIMIT_PIN / M4_LIMIT_PIN are deliberately not defined.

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
// $$ SETTINGS to apply after flashing (4-axis ganged variant)
// =============================================================

#define DEFAULT_STEPPER_IDLE_LOCK_TIME 25
#define DEFAULT_STEP_PULSE_DELAY       0
#define DEFAULT_STEP_PULSE_MICROSECONDS 4

// Validated on bench (74HC14D + Common Anode, see Docs/Pinout.md):
//   $2=0   STEP invert  — 0 is correct for Common Anode (idles HIGH, pulse low)
//   $3=0   DIR  invert  — baseline; set per-axis bit so X+/Y+/Z+/A+ move correctly
//   $4     ENABLE invert — NOT yet validated; verify once ENA wired (likely 1)
//   $5     LIMIT invert  — verify opto polarity for the X/Y/Z home switches
//   $6     PROBE invert  — verify on machine
//   $14    CONTROL invert — set the DOOR bit (GP42) to match your switch (NO/NC);
//          neutral default does not trip with nothing connected
// Required for this variant:
//   $21=1  HARD LIMITS ON — optional, for the X/Y/Z over-travel switches
//   $23    homing dir mask — Z bit set (Z homes to MAX/up); X,Y home to MIN
//   $44/$45/... homing cycles — do NOT include A (no limit, rotary)
//   Mark A as rotary in $$ (rotary axes mask) so it is not scaled as linear.
