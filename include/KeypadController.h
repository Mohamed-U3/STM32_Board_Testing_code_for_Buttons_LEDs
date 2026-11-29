/**
 * @file KeypadController.h
 * @brief TCA8418 8x5 I2C keypad matrix controller wrapper for the Gunner Console.
 *
 * @defgroup keypad TCA8418 Keypad Controller
 * @brief Interfaces with the TI TCA8418 keypad scanner at I2C address `0x34`.
 * @{
 */
#pragma once

#include "Config.h"
#include <Adafruit_TCA8418.h>

/**
 * @class KeypadController
 * @brief Probes and configures the TCA8418 matrix keypad controller (`8x5`),
 *        reads FIFO key press/release events, updates the optional LCD, and
 *        drives corresponding PCA9685 indicator LEDs.
 */
class KeypadController {
public:
  /** @brief Construct the keypad controller in offline initial state. */
  KeypadController();

  /**
   * @brief Probe `I2C_ADDR_TCA8418` (`0x34`), configure the 8x5 matrix, and flush the FIFO.
   * @return `true` if the TCA8418 responded and configured cleanly, `false` otherwise.
   */
  bool begin();

  /**
   * @brief Poll the TCA8418 event FIFO and process the next press/release event if present.
   */
  void update();

  /**
   * @brief Check whether the TCA8418 initialized online.
   * @return `true` if online, `false` if offline/not detected.
   */
  bool isOnline() const { return _online; }

private:
  Adafruit_TCA8418 _keypad;  ///< Underlying Adafruit TCA8418 driver object
  bool _online;              ///< `true` if TCA8418 responded at startup
};

/// Global KeypadController singleton instance
extern KeypadController keypadCtrl;
/** @} */
