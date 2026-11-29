/**
 * @file Config.h
 * @brief Hardware pinout, I2C address map, IS31IO7326 register definitions,
 *        and timing constants for the Data Entry Panel test firmware.
 *
 * @defgroup config Hardware Configuration
 * @brief Compile-time pin assignments, peripheral addresses, and timing macros.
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
#define CLR_GREEN   "\033[32m"  ///< Green foreground (success / key press)
#define CLR_YELLOW  "\033[33m"  ///< Yellow foreground (warnings / key release)
#define CLR_BLUE    "\033[34m"  ///< Blue foreground
#define CLR_MAGENTA "\033[35m"  ///< Magenta foreground (raw debug)
#define CLR_CYAN    "\033[36m"  ///< Cyan foreground (info / section headers)
#define CLR_WHITE   "\033[37m"  ///< White foreground (status values)
/** @} */

// =============================================================================
// I2C PERIPHERAL ADDRESSES (I2C1: PB6 SCL / PB7 SDA)
// =============================================================================
/**
 * @name I2C Bus & Peripheral Addresses
 * @brief STM32F103 I2C1 (`PB6` SCL / `PB7` SDA) clock speed and 7-bit addresses.
 * @{
 */
/// Maximum shared bus speed: 400 kHz Fast Mode (STM32F103 I2C1 & IS31IO7326 max)
#define I2C_CLOCK_HZ                400000UL

// IS31IO7326 7-bit address = 0b10110[AD1][AD0] -> 0x58..0x5B
#define I2C_ADDR_IS31IO7326         0x58  ///< Default IS31IO7326 address (AD1=GND, AD0=GND)
#define I2C_ADDR_IS31IO7326_MIN     0x58  ///< Lowest valid IS31IO7326 7-bit address
#define I2C_ADDR_IS31IO7326_MAX     0x5B  ///< Highest valid IS31IO7326 7-bit address

// Three PCA9685PW 16-channel PWM LED Drivers
#define I2C_ADDR_PCA9685_1          0x40  ///< PCA9685PW #1: COL0 & COL1 buttons (LED0..15)
#define I2C_ADDR_PCA9685_2          0x41  ///< PCA9685PW #2: COL2 & COL3 buttons (LED0..15)
#define I2C_ADDR_PCA9685_3          0x42  ///< PCA9685PW #3: COL4 buttons (LED0..7; 8..15 spare)
#define I2C_ADDR_PCA9685_ALL        0x70  ///< PCA9685 All-Call broadcast address
/** @} */

// =============================================================================
// PCA9685 PWM LED DRIVER CONFIGURATION
// =============================================================================
/**
 * @name PCA9685PW PWM Driver Settings
 * @{
 */
#define PCA9685_FREQ_HZ             1000  ///< PWM carrier frequency in Hz
#define PCA9685_NUM_DRIVERS         3     ///< Number of PCA9685PW chips on I2C1
#define PCA9685_CHANNELS_PER_IC     16    ///< Channels per PCA9685PW IC
#define TOTAL_PWM_CHANNELS          (PCA9685_NUM_DRIVERS * PCA9685_CHANNELS_PER_IC) ///< Total global PWM channels (48)
#define LED_PWM_INVERT_DEFAULT      false ///< Default PWM polarity (false = active HIGH, true = active LOW)
/** @} */

// =============================================================================
// IS31IO7326 8x5 KEYPAD MATRIX & REGISTER MAP
// =============================================================================
/**
 * @name IS31IO7326 Matrix & Register Definitions
 * @brief 8x5 matrix wiring (`ROW0..7 -> PP0..7`, `COL0..4 -> OD0..4`), register
 *        addresses, and bit masks per Lumissil IS31IO7326 Datasheet Rev. B.
 *
 * Table 5 Key Mapping (`D5:D0`): `KM = (OD_index << 3) | PP_index`.
 * @{
 */
#define KEYPAD_ROWS                 8     ///< Matrix row count (ROW0..ROW7 on PP0..PP7)
#define KEYPAD_COLS                 5     ///< Matrix column count (COL0..COL4 on OD0..OD4)
#define KEYPAD_TOTAL_KEYS           (KEYPAD_ROWS * KEYPAD_COLS) ///< Total keypad buttons (40: BTN1..BTN40)
#define IS31IO7326_ROWS_ON_PP       1     ///< 1: rows on PP0..7 & cols on OD0..4; 0: swapped

#define IS31IO7326_REG_CONFIG       0x08  ///< Configuration Register address (Table 3)
#define IS31IO7326_REG_KEY_STATUS   0x10  ///< Key Status Register address (Table 4)

// Register 0x08 (Configuration Register) bit masks
#define IS31IO7326_CFG_ACI_OFF      0x00  ///< Auto-clear INT disabled (bits 6:5 = 00)
#define IS31IO7326_CFG_ACI_5MS      0x20  ///< Auto-clear INT after 5 ms (bits 6:5 = 01)
#define IS31IO7326_CFG_ACI_10MS     0x40  ///< Auto-clear INT after 10 ms (bits 6:5 = 10)
#define IS31IO7326_CFG_DE           0x10  ///< Input port glitch filter (<100 ns) enable (bit 4)
#define IS31IO7326_CFG_SD_NORMAL    0x08  ///< Scan debounce: 1 = 3ms/4ms (9ms), 0 = 6ms/8ms (16ms) (bit 3)
#define IS31IO7326_CFG_LE           0x04  ///< Long-pressed key detect enable (bit 2)
#define IS31IO7326_CFG_LT_20MS      0x00  ///< Long-press repeat delay: 20 ms (bits 1:0 = 00)
#define IS31IO7326_CFG_LT_40MS      0x01  ///< Long-press repeat delay: 40 ms (bits 1:0 = 01)
#define IS31IO7326_CFG_LT_1S        0x02  ///< Long-press repeat delay: 1 s (bits 1:0 = 10)
#define IS31IO7326_CFG_LT_2S        0x03  ///< Long-press repeat delay: 2 s (bits 1:0 = 11)

/**
 * @brief Default value written to Configuration Register `0x08` (`0x15`).
 *
 * Enables the input glitch filter (`DE=1`), 16 ms double debounce (`SD=0`), and
 * 40 ms long-press repeat (`LE=1`, `LT=01`) so `K0` (`PP0-OD0` / `BTN1`) release
 * can be detected cleanly without an MCU `INT` pin (since register `0x10` reads
 * `0x00` both when idle and when `K0` is released alone with `DN=0`).
 */
#define IS31IO7326_CFG_DEFAULT      (IS31IO7326_CFG_DE | IS31IO7326_CFG_LE | IS31IO7326_CFG_LT_40MS)

#define IS31IO7326_POLL_INTERVAL_MS       5    ///< Non-blocking I2C poll period in milliseconds
#define IS31IO7326_K0_RELEASE_TIMEOUT_MS  180  ///< Repeat silence timeout (ms) to detect BTN1 (K0) release
/** @} */

// =============================================================================
// PARALLEL 16x2 LCD PIN CONFIGURATION (HD44780 4-Bit Mode)
// =============================================================================
/**
 * @name 16x2 Parallel LCD Pinout (HD44780 4-Bit Mode)
 * @{
 */
#define PIN_LCD_RS                  PA2  ///< LCD Register Select (`J2` Pin 4)
#define PIN_LCD_RW                  PA1  ///< LCD Read/Write (`J2` Pin 5, driven LOW)
#define PIN_LCD_EN                  PA3  ///< LCD Enable strobe (`J2` Pin 6)
#define PIN_LCD_D4                  PA4  ///< LCD Data bit 4 (`J3` Pin 6)
#define PIN_LCD_D5                  PA5  ///< LCD Data bit 5 (`J3` Pin 5)
#define PIN_LCD_D6                  PA6  ///< LCD Data bit 6 (`J3` Pin 4)
#define PIN_LCD_D7                  PA7  ///< LCD Data bit 7 (`J3` Pin 3)

#define LCD_COLS                    16   ///< Character columns on 16x2 display
#define LCD_ROWS                    2    ///< Character rows on 16x2 display
/** @} */
/** @} */ // end of config group
