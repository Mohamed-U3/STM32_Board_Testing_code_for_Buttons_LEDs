/**
 * @file LedController.h
 * @brief Multi-chip PCA9685PW PWM LED controller with non-blocking blink and
 *        Lamp Test (BIT) support for the Gunner Console.
 *
 * @defgroup leds PCA9685PW LED Controller
 * @brief Controls 3x PCA9685PW ICs (`0x40`, `0x41`, `0x42`, 48 PWM channels).
 * @{
 */
#pragma once

#include "Config.h"
#include <Adafruit_PWMServoDriver.h>

/**
 * @class LedController
 * @brief Manages three 16-channel PCA9685PW PWM drivers on `I2C1`, maintains
 *        saved channel duty levels, runs non-blocking feedback/POST flashes,
 *        and enforces Lamp Test (Built-In Test) overrides.
 */
class LedController {
public:
  /// Total number of PCA9685PW chips on I2C1
  static constexpr size_t NUM_DRIVERS = 3;

  /// Ordered 7-bit I2C addresses for the three PCA9685PW drivers
  static constexpr uint8_t DRIVER_ADDRESSES[NUM_DRIVERS] = {
      I2C_ADDR_PCA9685_1,
      I2C_ADDR_PCA9685_2,
      I2C_ADDR_PCA9685_3
  };

  /** @brief Construct the controller with 3 `Adafruit_PWMServoDriver` instances. */
  LedController();

  /**
   * @brief Probe and initialize all 3 PCA9685PW ICs safely with bounded retries.
   * @return `true` if at least one PCA9685PW responded on `I2C1`.
   */
  bool begin();

  /**
   * @brief Advance the non-blocking blink animation state machine; call once per `loop()`.
   */
  void update();

  /**
   * @brief Set one global channel (`0..47`) and store its duty in `_savedChannelLevels`.
   * @param globalChannel Global PWM channel index (`0..47`).
   * @param value         12-bit PWM duty (`0` = OFF, `4095` = 100% ON).
   */
  void setChannel(uint8_t globalChannel, uint16_t value);

  /**
   * @brief Write a uniform PWM duty to all 48 hardware channels directly.
   * @param value 12-bit PWM duty (`0..4095`).
   */
  void setAll(uint16_t value);

  /** @brief Drive all 48 PCA9685 channels to 100% ON (`4095`). */
  void allOn();

  /** @brief Drive all 48 PCA9685 channels to 0% OFF (`0`). */
  void allOff();

  /**
   * @brief Trigger a non-blocking multi-flash blink across all 48 LED channels.
   * @param flashes Number of ON/OFF flashes (default `2`).
   * @param onMs    ON duration per flash in milliseconds (default `120`).
   * @param offMs   OFF duration per flash in milliseconds (default `120`).
   */
  void startBlink(uint8_t flashes = 2, uint16_t onMs = 120, uint16_t offMs = 120);

  /**
   * @brief Enable or disable Lamp Test (BIT) mode (forces all 48 LEDs ON; restores
   *        `_savedChannelLevels` when deactivated).
   * @param enabled `true` activates Lamp Test, `false` restores saved levels.
   */
  void setLampTest(bool enabled);

  /** @brief Query whether Lamp Test mode is currently active. @return `true` if active. */
  bool isLampTestActive() const { return _lampTestActive; }

  /**
   * @brief Query whether a specific PCA9685PW driver is online.
   * @param index Driver index (`0..2`).
   * @return `true` if the driver responded during @ref begin().
   */
  bool isDriverOnline(size_t index) const {
    return (index < NUM_DRIVERS) ? _driverOnline[index] : false;
  }

  /** @brief Count how many of the 3 PCA9685PW drivers initialized online. @return Count (`0..3`). */
  size_t getOnlineDriverCount() const;

private:
  Adafruit_PWMServoDriver _drivers[NUM_DRIVERS];    ///< Hardware driver instances (`0x40`, `0x41`, `0x42`)
  bool _driverOnline[NUM_DRIVERS];                  ///< Per-driver I2C presence flags
  bool _lampTestActive;                             ///< Lamp Test (BIT) active override flag

  // Non-blocking blink state machine
  bool _blinking;                  ///< Blink animation active flag
  uint8_t _blinkFlashesRemaining;  ///< Remaining flash cycles
  bool _blinkLedState;             ///< Current blink output phase (`true` = ON, `false` = OFF)
  uint32_t _lastBlinkToggleMs;     ///< `millis()` timestamp of last toggle
  uint16_t _blinkOnMs;             ///< Flash ON duration (ms)
  uint16_t _blinkOffMs;            ///< Flash OFF duration (ms)
  uint16_t _savedChannelLevels[TOTAL_PWM_CHANNELS]; ///< Saved per-channel levels restored after Lamp Test

  /** @brief Probe and initialize one PCA9685PW driver with 3 retries. @param index Driver index (`0..2`). */
  void initSingleDriver(size_t index);
};

/// Global LedController singleton instance
extern LedController ledCtrl;
/** @} */
