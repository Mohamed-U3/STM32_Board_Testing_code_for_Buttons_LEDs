/**
 * @file Config.h
 * @brief Hardware pinout, I2C peripheral addresses, debounce timings, and
 *        optional LCD configuration for the FCS Gunner Console firmware (V2.1).
 *
 * @defgroup config Hardware Configuration
 * @brief Compile-time pin assignments, I2C addresses, and timing macros.
 * @{
 */
#pragma once

#include <Arduino.h>

// =============================================================================
// SERIAL & DEBUG CONFIGURATION
// =============================================================================
/**
 * @name Serial Console Configuration
 * @brief UART1 (`PA9` TX / `PA10` RX) console settings and ANSI escape colors.
 * @{
 */
// Use Serial1 (PA9 TX / PA10 RX) by default.
// If USB CDC is used on the Blue Pill, Serial is the USB Virtual COM Port.
#ifndef DEBUG_SERIAL
#define DEBUG_SERIAL Serial1  ///< Hardware serial port used for diagnostic CLI
#endif

#define DEBUG_BAUD_RATE 9600  ///< UART console baud rate (8N1)

// ANSI Color Escape Sequences for Terminal Output
#define CLR_RESET   "\033[0m"   ///< Reset terminal attributes
#define CLR_BOLD    "\033[1m"   ///< Bold terminal text
#define CLR_RED     "\033[31m"  ///< Red foreground (errors)
#define CLR_GREEN   "\033[32m"  ///< Green foreground (success / active switch)
#define CLR_YELLOW  "\033[33m"  ///< Yellow foreground (warnings / release)
#define CLR_BLUE    "\033[34m"  ///< Blue foreground (table headers)
#define CLR_MAGENTA "\033[35m"  ///< Magenta foreground (floating pin notice)
#define CLR_CYAN    "\033[36m"  ///< Cyan foreground (info / section headers)
#define CLR_WHITE   "\033[37m"  ///< White foreground (status values)
/** @} */

// =============================================================================
// I2C PERIPHERAL ADDRESSES
// =============================================================================
/**
 * @name I2C Peripheral Addresses & Matrix Dimensions
 * @brief 7-bit I2C addresses on STM32F103 `I2C1` (`PB6` SCL / `PB7` SDA).
 * @{
 */
#define I2C_ADDR_TCA8418        0x34  ///< TCA8418 8x5 I2C keypad matrix controller
#define I2C_ADDR_PCA9685_1      0x40  ///< PCA9685PW #1 PWM LED driver (Global CH 00-15)
#define I2C_ADDR_PCA9685_2      0x41  ///< PCA9685PW #2 PWM LED driver (Global CH 16-31)
#define I2C_ADDR_PCA9685_3      0x42  ///< PCA9685PW #3 PWM LED driver (Global CH 32-47)
#define I2C_ADDR_PCA9685_ALL    0x70  ///< PCA9685 All-Call broadcast address
#define I2C_ADDR_LCD_BACKPACK   0x27  ///< Standard PCF8574 I2C LCD backpack address

#define PCA9685_FREQ_HZ         1000  ///< PWM carrier frequency in Hz
#define TOTAL_PWM_CHANNELS      48    ///< Total PWM channels (3 ICs x 16 channels)

// TCA8418 Keypad Matrix Dimension
#define KEYPAD_ROWS             8     ///< TCA8418 keypad row count
#define KEYPAD_COLS             5     ///< TCA8418 keypad column count
/** @} */

// =============================================================================
// INPUT PIN DEFINITIONS
// =============================================================================
/**
 * @name Left Wing Controls (Sight Video Adjustments)
 * @{
 */
#define PIN_CONTRAST_P          PB13  ///< BTN 1: Sight video contrast +
#define PIN_CONTRAST_N          PB14  ///< BTN 2: Sight video contrast -
#define PIN_BRIGHTNESS_P        PB15  ///< BTN 3: Sight video brightness +
#define PIN_BRIGHTNESS_N        PA8   ///< BTN 4: Sight video brightness -
#define PIN_EXPOSURE_P          PA11  ///< BTN 5: Exposure + (shares USB D- if USB CDC is active)
#define PIN_EXPOSURE_N          PA12  ///< BTN 6: Exposure - (shares USB D+ if USB CDC is active)
#define PIN_COLOR               PA15  ///< BTN 7: Color mode (JTAG JTDI — remapped via AFIO)
#define PIN_AUTO                PB3   ///< BTN 8: Auto sight mode (JTAG JTDO — remapped via AFIO)
/** @} */

/**
 * @name Camera Focus Controls
 * @{
 */
#define PIN_FOCUS_P             PB11  ///< BTN 9: Camera focus +
#define PIN_AUTO_FOCUS          PB10  ///< BTN 10: Camera auto-focus
#define PIN_FOCUS_N             PB1   ///< BTN 11: Camera focus -
/** @} */

/**
 * @name Combat & General Switches
 * @{
 */
#define PIN_BATTLE_RANGE        PA6   ///< BTN 12: Battle range override switch
#define PIN_LAMP_TEST           PA7   ///< BTN 13: Lamp Test (BIT) switch (forces all 48 LEDs ON)
/** @} */

/**
 * @name Toggle Switches
 * @{
 */
#define PIN_ZOOM_X3             PB0   ///< BTN 14: Toggle 3 — 3x optical zoom
#define PIN_THERMAL             PA5   ///< BTN 15: Toggle 2 — Thermal imaging mode
#define PIN_LRF_2ND_ECHO        PA4   ///< BTN 16: Toggle 1 — LRF 2nd echo select
#define PIN_LRF_OFF             PA3   ///< BTN 17: Toggle 1 — LRF OFF
#define PIN_ZOOM_X16            PA2   ///< BTN 18: Toggle 3 — 16x optical zoom
/** @} */

/**
 * @name External Grip / Trigger Switches
 * @{
 */
#define PIN_LASER_FIRE          PA1   ///< SW_1IN: External grip laser fire trigger
#define PIN_ENCODER_SW          PA0   ///< SW_2IN: External grip encoder pushbutton
/** @} */

/**
 * @name 5-Position Rotary Ammunition Selector
 * @{
 */
#define PIN_ROTARY_COAX         PB12  ///< RW 1 (Pos 1): Coaxial Machine Gun
#define PIN_ROTARY_HEP          PB4   ///< RW 2 (Pos 2): High-Explosive Plastic (JTAG JNTRST)
#define PIN_ROTARY_SABOT        PB5   ///< RW 3 (Pos 3): Armor-Piercing Sabot (APFSDS)
#define PIN_ROTARY_HEAT         PB8   ///< RW 4 (Pos 4): High-Explosive Anti-Tank
#define PIN_ROTARY_HIGH_EXP     PB9   ///< RW 5 (Pos 5): High Exposure Mode
/** @} */

/**
 * @name Debounce Timing Constants
 * @{
 */
#define BUTTON_DEBOUNCE_MS      30    ///< Pushbutton / toggle debounce interval (ms)
#define ROTARY_DEBOUNCE_MS      35    ///< Rotary selector detent settle time (ms)
/** @} */

// =============================================================================
// PARALLEL LCD CONFIGURATION (OPTIONAL)
// =============================================================================
/**
 * @name Optional Parallel 1602 LCD Pinout
 * @note If `USE_PARALLEL_LCD` is enabled, pins `PA1–PA7` overlap with combat,
 *       toggle, and grip switches. Leave `USE_PARALLEL_LCD` commented out on
 *       the Gunner Console hardware, or use an I2C LCD backpack on `PB6`/`PB7`.
 * @{
 */
// #define USE_PARALLEL_LCD
#ifdef USE_PARALLEL_LCD
#define PIN_LCD_RS              PA2   ///< Optional parallel LCD RS pin
#define PIN_LCD_RW              PA1   ///< Optional parallel LCD RW pin
#define PIN_LCD_EN              PA3   ///< Optional parallel LCD EN pin
#define PIN_LCD_D4              PA4   ///< Optional parallel LCD D4 pin
#define PIN_LCD_D5              PA5   ///< Optional parallel LCD D5 pin
#define PIN_LCD_D6              PA6   ///< Optional parallel LCD D6 pin
#define PIN_LCD_D7              PA7   ///< Optional parallel LCD D7 pin
#endif
/** @} */
/** @} */ // end of config group
