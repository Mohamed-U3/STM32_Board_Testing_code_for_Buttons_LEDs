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
// I2C PERIPHERAL ADDRESSES
// =============================================================================
#define I2C_ADDR_TCA8418        0x34
#define I2C_ADDR_PCA9685_1      0x40
#define I2C_ADDR_PCA9685_2      0x41
#define I2C_ADDR_PCA9685_3      0x42
#define I2C_ADDR_PCA9685_ALL    0x70
#define I2C_ADDR_LCD_BACKPACK   0x27  // Standard PCF8574 I2C LCD backpack address

#define PCA9685_FREQ_HZ         1000
#define TOTAL_PWM_CHANNELS      48    // 3 ICs x 16 channels

// TCA8418 Keypad Matrix Dimension
#define KEYPAD_ROWS             8
#define KEYPAD_COLS             5

// =============================================================================
// INPUT PIN DEFINITIONS
// =============================================================================
// Left Wing Controls (Sight video adjustments)
#define PIN_CONTRAST_P          PB13
#define PIN_CONTRAST_N          PB14
#define PIN_BRIGHTNESS_P        PB15
#define PIN_BRIGHTNESS_N        PA8
#define PIN_EXPOSURE_P          PA11  // Note: Shares USB D- line if USB CDC is active
#define PIN_EXPOSURE_N          PA12  // Note: Shares USB D+ line if USB CDC is active
#define PIN_COLOR               PA15  // JTAG pin (JTDI) - remapped via AFIO
#define PIN_AUTO                PB3   // JTAG pin (JTDO) - remapped via AFIO

// Camera Focus Controls
#define PIN_FOCUS_P             PB11
#define PIN_AUTO_FOCUS          PB10
#define PIN_FOCUS_N             PB1

// Combat & General Switches
#define PIN_BATTLE_RANGE        PA6
#define PIN_LAMP_TEST           PA7

// Toggle Switches
#define PIN_ZOOM_X3             PB0
#define PIN_THERMAL             PA5
#define PIN_LRF_2ND_ECHO        PA4
#define PIN_LRF_OFF             PA3
#define PIN_ZOOM_X16            PA2

// External Grip / Trigger Switches
#define PIN_LASER_FIRE          PA1
#define PIN_ENCODER_SW          PA0

// 5-Position Rotary Ammunition Selector
#define PIN_ROTARY_COAX         PB12  // Position 1: Coaxial Machine Gun
#define PIN_ROTARY_HEP          PB4   // Position 2: High-Explosive Plastic (JTAG JNTRST)
#define PIN_ROTARY_SABOT        PB5   // Position 3: Armor-Piercing Sabot (APFSDS)
#define PIN_ROTARY_HEAT         PB8   // Position 4: High-Explosive Anti-Tank
#define PIN_ROTARY_HIGH_EXP     PB9   // Position 5: High Exposure Mode

// Timing Constants
#define BUTTON_DEBOUNCE_MS      30
#define ROTARY_DEBOUNCE_MS      35

// =============================================================================
// PARALLEL LCD CONFIGURATION (OPTIONAL)
// =============================================================================
// NOTE: If using parallel 1602 LCD, pins PA1-PA7 overlap with combat switches.
// Leave USE_PARALLEL_LCD commented out if switches are connected to PA1-PA7,
// or use an I2C LCD Backpack on PB6/PB7 (I2C1).
// #define USE_PARALLEL_LCD
#ifdef USE_PARALLEL_LCD
#define PIN_LCD_RS              PA2
#define PIN_LCD_RW              PA1
#define PIN_LCD_EN              PA3
#define PIN_LCD_D4              PA4
#define PIN_LCD_D5              PA5
#define PIN_LCD_D6              PA6
#define PIN_LCD_D7              PA7
#endif
