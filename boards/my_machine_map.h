/*
  RectaBot v1.0 — 5 Axis CNC Controller pin map for grblHAL

  Hardware: RP2350B (QFN-80) + W5500 Ethernet + W25Q128 Flash
  Stepper level shift: 74HC14D (Schmitt INVERTER) → STEP/DIR/EN INVERT_MASK obavezno!
  Inputs: LTV-217-B-G optokapler × 10, izolovan 24V_ISO domen
  Coolant: kroz 74HC14D → SSR (invertovano!)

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
// STEPPER OUTPUTS (kroz 74HC14D Schmitt inverter → DM556 Common Anode)
// PIO zahteva konsekutivne pinove za STEP!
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
// LIMIT SWITCHES (preko LTV-217 optokaplera, 24V_ISO)
// GP33-37: X_MIN, Y_MIN, Z_MAX, A_MIN, B_MIN
// =============================================================

#define X_LIMIT_PIN             33
#define Y_LIMIT_PIN             34
#define Z_LIMIT_PIN             35
#define LIMIT_INMODE            GPIO_MAP

#if N_ABC_MOTORS > 0
#define M3_LIMIT_PIN            36  // A osa
#endif

#if N_ABC_MOTORS == 2
#define M4_LIMIT_PIN            37  // B osa (Y2 auto-square)
#endif

// =============================================================
// CONTROL INPUTS (preko LTV-217 optokaplera)
// =============================================================

#define AUXINPUT0_PIN           38  // ESTOP
#define AUXINPUT1_PIN           39  // PROBE
#define AUXINPUT2_PIN           40  // CYCLE_START
#define AUXINPUT3_PIN           41  // FEED_HOLD
#define AUXINPUT4_PIN           42  // DOOR (NC serijski lanac MAX krajnika)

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
// SPINDLE / LASER (PWM kroz GP27, deljeno spindle+laser)
// =============================================================

#define AUXOUTPUT0_PORT         GPIO_OUTPUT  // Spindle enable
#define AUXOUTPUT0_PIN          30
#define AUXOUTPUT1_PORT         GPIO_OUTPUT  // Spindle direction
#define AUXOUTPUT1_PIN          31
#define AUXOUTPUT2_PORT         GPIO_OUTPUT  // Spindle PWM (deljeno sa laser)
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
// COOLANT / AUXILIARY (kroz 74HC14D → SSR — INVERTOVANO!)
// =============================================================

#define AUXOUTPUT3_PORT         GPIO_OUTPUT  // MIST (M7)
#define AUXOUTPUT3_PIN          0
#define AUXOUTPUT4_PORT         GPIO_OUTPUT  // FLOOD (M8)
#define AUXOUTPUT4_PIN          1
#define AUXOUTPUT5_PORT         GPIO_OUTPUT  // VAC (M62/M63)
#define AUXOUTPUT5_PIN          2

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

// UART0 — RS422 Pendant (Full Duplex preko SP3485)
#define SERIAL_PORT             0
#define UART_0_TX_PIN           28
#define UART_0_RX_PIN           29

// UART1 — RS485 Modbus (Half Duplex preko SP3485)
#define SERIAL1_PORT            1
#define UART_1_TX_PIN           24
#define UART_1_RX_PIN           25

// RS485 DE/RE direction control
#define AUXOUTPUT6_PORT         GPIO_OUTPUT
#define AUXOUTPUT6_PIN          26  // RS485 DE/RE (smer komunikacije)
#define MODBUS_DIR_AUX          6   // referenca na AUXOUTPUT6

// =============================================================
// SPI0 — W5500 Ethernet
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
// SPI1 — SD Card (microSD socket)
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

#define VBUS_DETECT_PIN         47  // USB VBUS preko 10k/10k razdelnika (2.5V kad povezano)

// =============================================================
// INVERT MASKS — KRITIČNO!
// 74HC14D je Schmitt INVERTER — sve signale kroz njega treba invertovati
// =============================================================

// STEP/DIR/EN idu kroz 74HC14D — moraju biti invertovani u firmware-u
#define DEFAULT_STEPPER_IDLE_LOCK_TIME 25
#define DEFAULT_STEP_PULSE_DELAY       0
#define DEFAULT_STEP_PULSE_MICROSECONDS 4

// Setting $2 (step port invert)  — sve ose invertovane
// Setting $3 (dir port invert)   — sve ose invertovane
// Setting $4 (step enable invert) — invertovano
// Ove postavke moraju se postaviti u $$ konfiguraciji nakon flash-a:
//   $2=31  (STEP X/Y/Z/A/B invert)
//   $3=31  (DIR X/Y/Z/A/B invert)
//   $4=1   (Enable invert)
//   $5=31  (Limit invert — proveriti polaritet opto kola)
//   $6=1   (Probe invert — proveriti)
