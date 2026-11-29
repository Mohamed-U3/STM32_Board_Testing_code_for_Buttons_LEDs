#pragma once

#include <Arduino.h>

// =============================================================================
// SERIAL & DEBUG CONFIGURATION
// =============================================================================
// Use Serial1 (PA9 TX / PA10 RX) by default.
// If USB CDC is used on the Blue Pill, Serial is the USB Virtual COM Port.
#ifndef DEBUG_SERIAL
#define DEBUG_SERIAL Serial1
#endif

#define DEBUG_BAUD_RATE 9600

// ANSI Color Escape Sequences for Terminal Output
#define CLR_RESET   "\033[0m"
#define CLR_BOLD    "\033[1m"
#define CLR_RED     "\033[31m"
#define CLR_GREEN   "\033[32m"
#define CLR_YELLOW  "\033[33m"
#define CLR_BLUE    "\033[34m"
#define CLR_MAGENTA "\033[35m"
#define CLR_CYAN    "\033[36m"
#define CLR_WHITE   "\033[37m"

// =============================================================================
// I2C PERIPHERAL ADDRESSES (I2C1: PB6 SCL / PB7 SDA)
// =============================================================================
// Maximum shared bus speed: 400 kHz Fast Mode (STM32F103 I2C1 & IS31IO7326 max)
#define I2C_CLOCK_HZ                400000UL

// IS31IO7326 7-bit address = 0b10110[AD1][AD0] -> 0x58..0x5B
#define I2C_ADDR_IS31IO7326         0x58  // AD1=GND, AD0=GND
#define I2C_ADDR_IS31IO7326_MIN     0x58
#define I2C_ADDR_IS31IO7326_MAX     0x5B

// Three PCA9685PW 16-channel PWM LED Drivers
#define I2C_ADDR_PCA9685_1          0x40  // COL0 & COL1 buttons (LED0..15)
#define I2C_ADDR_PCA9685_2          0x41  // COL2 & COL3 buttons (LED0..15)
#define I2C_ADDR_PCA9685_3          0x42  // COL4 buttons (LED0..7)
#define I2C_ADDR_PCA9685_ALL        0x70  // PCA9685 All-Call broadcast address

// =============================================================================
// PCA9685 PWM LED DRIVER CONFIGURATION
// =============================================================================
#define PCA9685_FREQ_HZ             1000
#define PCA9685_NUM_DRIVERS         3
#define PCA9685_CHANNELS_PER_IC     16
#define TOTAL_PWM_CHANNELS          (PCA9685_NUM_DRIVERS * PCA9685_CHANNELS_PER_IC) // 48
#define LED_PWM_INVERT_DEFAULT      false

// =============================================================================
// IS31IO7326 8x5 KEYPAD MATRIX & REGISTER MAP
// =============================================================================
// Matrix wiring:
//   ROW0..ROW7 -> PP0..PP7 (push-pull scan outputs)
//   COL0..COL4 -> OD0..OD4 (open-drain inputs with external 100k pull-ups)
//
// Table 5 Key Mapping (D5:D0): KM = (OD_index << 3) | PP_index
#define KEYPAD_ROWS                 8
#define KEYPAD_COLS                 5
#define KEYPAD_TOTAL_KEYS           (KEYPAD_ROWS * KEYPAD_COLS) // 40 buttons (BTN1..BTN40)
#define IS31IO7326_ROWS_ON_PP       1

#define IS31IO7326_REG_CONFIG       0x08
#define IS31IO7326_REG_KEY_STATUS   0x10

// Register 0x08 (Configuration Register) bit masks
#define IS31IO7326_CFG_ACI_OFF      0x00  // Auto-clear INT disabled
#define IS31IO7326_CFG_ACI_5MS      0x20
#define IS31IO7326_CFG_ACI_10MS     0x40
#define IS31IO7326_CFG_DE           0x10  // Input port glitch filter (<100ns) enable
#define IS31IO7326_CFG_SD_NORMAL    0x08  // 1: 3ms/4ms debounce (9ms scan), 0: 6ms/8ms (16ms scan)
#define IS31IO7326_CFG_LE           0x04  // Long-pressed key detect enable
#define IS31IO7326_CFG_LT_20MS      0x00
#define IS31IO7326_CFG_LT_40MS      0x01
#define IS31IO7326_CFG_LT_1S        0x02
#define IS31IO7326_CFG_LT_2S        0x03

// Enable input filter (DE=1), 16ms double debounce (SD=0), and long-press
// repeat every 40ms (LE=1, LT=01) so K0 (PP0-OD0) release is also detected
// cleanly without a dedicated MCU INT pin (since 0x10 returns 0x00 for both
// idle and K0 release when DN=0).
#define IS31IO7326_CFG_DEFAULT      (IS31IO7326_CFG_DE | IS31IO7326_CFG_LE | IS31IO7326_CFG_LT_40MS)

#define IS31IO7326_POLL_INTERVAL_MS       5
#define IS31IO7326_K0_RELEASE_TIMEOUT_MS  180

// =============================================================================
// PARALLEL 16x2 LCD PIN CONFIGURATION (HD44780 4-Bit Mode)
// =============================================================================
#define PIN_LCD_RS                  PA2
#define PIN_LCD_RW                  PA1
#define PIN_LCD_EN                  PA3
#define PIN_LCD_D4                  PA4
#define PIN_LCD_D5                  PA5
#define PIN_LCD_D6                  PA6
#define PIN_LCD_D7                  PA7

#define LCD_COLS                    16
#define LCD_ROWS                    2
