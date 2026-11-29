/**
 * @file DisplayController.h
 * @brief Controller for the 16x2 HD44780 parallel LCD on pins `PA1–PA7`.
 *
 * @defgroup display 16x2 LCD Display
 * @brief Parallel 4-bit HD44780 LCD driver wrapper and status views.
 * @{
 */
#pragma once

#include "Config.h"
#include <LiquidCrystal.h>

/**
 * @class DisplayController
 * @brief Manages fixed-width flicker-free rendering on the 16x2 parallel LCD.
 */
class DisplayController {
public:
  /** @brief Construct the display controller bound to `PIN_LCD_*` pins. */
  DisplayController();

  /** @brief Drive `RW` (`PA1`) LOW, initialize the 16x2 LCD, and show the boot banner. */
  void begin();

  /**
   * @brief Display peripheral initialization readiness on the LCD.
   * @param keypadOk         `true` if the IS31IO7326 initialized successfully.
   * @param onlinePwmDrivers Count of detected PCA9685PW drivers (`0..3`).
   */
  void showInitSummary(bool keypadOk, size_t onlinePwmDrivers);

  /**
   * @brief Display two arbitrary 16-character status lines.
   * @param line1 Text for LCD row 0 (truncated/padded to 16 chars).
   * @param line2 Text for LCD row 1 (truncated/padded to 16 chars).
   */
  void showStatus(const char* line1, const char* line2);

  /**
   * @brief Display a keypad press/release event and its mapped PCA9685 channel.
   * @param pressed  `true` for press (`PRS`), `false` for release (`RLS`).
   * @param btnNum   1-based button number (`1..40`).
   * @param row      Matrix row index (`0..7`).
   * @param col      Matrix column index (`0..4`).
   * @param pcaAddr  7-bit I2C address of the mapped PCA9685PW (`0x40..0x42`).
   * @param pcaLed   Local channel (`0..15`) on that PCA9685PW.
   * @param globalCh Global LED channel (`0..47`).
   */
  void showKeypadEvent(bool pressed, uint8_t btnNum, uint8_t row, uint8_t col,
                       uint8_t pcaAddr, uint8_t pcaLed, uint8_t globalCh);

  /**
   * @brief Display the currently active channel during an LED chase sweep.
   * @param pcaAddr  7-bit I2C address of the active PCA9685PW.
   * @param localCh  Local channel (`0..15`).
   * @param globalCh Global LED channel (`0..47`).
   */
  void showLedChase(uint8_t pcaAddr, uint8_t localCh, uint8_t globalCh);

  /** @brief Write a full 16x2 character verification pattern to the LCD. */
  void runSelfTest();

  /** @brief Clear the LCD screen. */
  void clear();

private:
  LiquidCrystal _lcd;  ///< Underlying Arduino LiquidCrystal 4-bit HD44780 instance

  /**
   * @brief Write a space-padded 16-character string to a single LCD row.
   * @param row  Target row (`0` or `1`).
   * @param text Null-terminated text to render.
   */
  void writeLine(uint8_t row, const char* text);
};

/// Global DisplayController singleton instance
extern DisplayController displayCtrl;
/** @} */
