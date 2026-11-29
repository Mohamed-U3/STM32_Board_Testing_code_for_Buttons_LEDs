/**
 * @file DisplayController.h
 * @brief Optional parallel 16x2 HD44780 LCD wrapper for the Gunner Console.
 *
 * @defgroup display Optional LCD Display
 * @brief Parallel 16x2 LCD controller (compiled as no-op stubs unless
 *        `USE_PARALLEL_LCD` is defined in Config.h).
 * @{
 */
#pragma once

#include "Config.h"

#ifdef USE_PARALLEL_LCD
#include <LiquidCrystal.h>
#endif

/**
 * @class DisplayController
 * @brief Abstracts status, ammunition, and keypad event rendering for an
 *        optional parallel 1602 LCD without conflicting with `PA1–PA7` switches
 *        when disabled.
 */
class DisplayController {
public:
  /** @brief Construct the display controller (or no-op stub when disabled). */
  DisplayController();

  /** @brief Initialize the parallel 1602 LCD if `USE_PARALLEL_LCD` is enabled. */
  void begin();

  /** @brief Display the FCS Gunner Unit splash screen on the LCD. */
  void showSplash();

  /**
   * @brief Clear the LCD and print two status lines.
   * @param line1 Text for row 0.
   * @param line2 Text for row 1.
   */
  void showStatus(const char* line1, const char* line2);

  /**
   * @brief Display the currently selected rotary ammunition name on row 0.
   * @param ammoName Null-terminated ammunition label (e.g., `"SABOT"`).
   */
  void showAmmo(const char* ammoName);

  /**
   * @brief Display a TCA8418 keypad press/release event on row 1.
   * @param pressed `true` for key down (`KEY DN`), `false` for key up (`KEY UP`).
   * @param row     Matrix row (`0..7`).
   * @param col     Matrix column (`0..4`).
   */
  void showKeypadEvent(bool pressed, uint8_t row, uint8_t col);

  /** @brief Clear the LCD display. */
  void clear();

  /**
   * @brief Check whether parallel LCD support is compiled in.
   * @return `true` if `USE_PARALLEL_LCD` is defined, `false` otherwise.
   */
  bool isEnabled() const {
#ifdef USE_PARALLEL_LCD
    return true;
#else
    return false;
#endif
  }

private:
#ifdef USE_PARALLEL_LCD
  LiquidCrystal _lcd;  ///< Underlying LiquidCrystal 4-bit HD44780 instance
#endif
};

/// Global DisplayController singleton instance
extern DisplayController displayCtrl;
/** @} */
