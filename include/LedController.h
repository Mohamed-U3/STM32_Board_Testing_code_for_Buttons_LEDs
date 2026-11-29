/**
 * @file LedController.h
 * @brief Multi-chip PCA9685PW PWM LED driver manager, button-to-LED mapper,
 *        and non-blocking blink/chase/lamp-test controller.
 *
 * @defgroup leds PCA9685PW LED Controller
 * @brief Controls 3x PCA9685PW ICs (`0x40`, `0x41`, `0x42`, 48 total channels).
 * @{
 */
#pragma once

#include "Config.h"
#include <Adafruit_PWMServoDriver.h>

/**
 * @class LedController
 * @brief Coordinates three 16-channel PCA9685PW ICs on I2C1, maps 8x5 keypad
 *        coordinates to physical button LEDs, and runs non-blocking animations.
 */
class LedController {
public:
  /// Total number of PCA9685PW drivers managed on the I2C bus
  static constexpr size_t NUM_DRIVERS = PCA9685_NUM_DRIVERS;

  /// Ordered 7-bit I2C addresses of the three PCA9685PW chips
  static constexpr uint8_t DRIVER_ADDRESSES[NUM_DRIVERS] = {
      I2C_ADDR_PCA9685_1,
      I2C_ADDR_PCA9685_2,
      I2C_ADDR_PCA9685_3
  };

  /** @brief Construct the controller with 3 `Adafruit_PWMServoDriver` instances. */
  LedController();

  /**
   * @brief Probe and initialize all 3 PCA9685PW chips at @ref PCA9685_FREQ_HZ.
   * @return `true` if at least one PCA9685PW responded on I2C1.
   */
  bool begin();

  /**
   * @brief Advance non-blocking POST/feedback blink and 48-channel chase animations.
   */
  void update();

  /**
   * @brief Map keypad matrix coordinates `(row, col)` to a PCA9685 LED channel.
   *
   * Mapping rules:
   * - `COL0..1` -> `0x40`, local channel `row * 2 + col`
   * - `COL2..3` -> `0x41`, local channel `row * 2 + (col - 2)`
   * - `COL4`    -> `0x42`, local channel `row` (`0..7`)
   *
   * @param[in]  row           Matrix row (`0..7`).
   * @param[in]  col           Matrix column (`0..4`).
   * @param[out] globalChannel Global channel index (`0..47`).
   * @param[out] driverAddr    Target PCA9685PW 7-bit I2C address (`0x40..0x42`).
   * @param[out] localChannel  Local channel on that IC (`0..15`).
   * @return `true` if `(row, col)` is within the 8x5 matrix.
   */
  static bool mapButtonToLed(uint8_t row, uint8_t col,
                             uint8_t& globalChannel,
                             uint8_t& driverAddr,
                             uint8_t& localChannel);

  /**
   * @brief Set a single global channel (`0..47`) and persist it in saved state.
   * @param globalChannel Global PWM channel (`0..47`).
   * @param value         12-bit PWM duty (`0` = OFF, `4095` = 100% ON).
   */
  void setChannel(uint8_t globalChannel, uint16_t value);

  /**
   * @brief Set a channel by driver index (`0..2`) and local pin (`0..15`).
   * @param driverIdx    Driver index (`0` = `0x40`, `1` = `0x41`, `2` = `0x42`).
   * @param localChannel Local channel (`0..15`).
   * @param value        12-bit PWM duty (`0..4095`).
   */
  void setDriverChannel(size_t driverIdx, uint8_t localChannel, uint16_t value);

  /**
   * @brief Set all 48 channels to a uniform PWM level and persist it in saved state.
   * @param value 12-bit PWM duty (`0..4095`).
   */
  void setAll(uint16_t value);

  /** @brief Set all 48 LED channels to 100% ON (`4095`). */
  void allOn();

  /** @brief Set all 48 LED channels to 0% OFF (`0`). */
  void allOff();

  /**
   * @brief Start a non-blocking full-panel blink sequence; restores saved levels when finished.
   * @param flashes Number of ON/OFF flash cycles (default `2`).
   * @param onMs    ON duration per flash in milliseconds (default `120`).
   * @param offMs   OFF duration per flash in milliseconds (default `120`).
   */
  void startBlink(uint8_t flashes = 2, uint16_t onMs = 120, uint16_t offMs = 120);

  /**
   * @brief Start a non-blocking 48-channel walking LED sweep across all 3 drivers.
   * @param stepMs Step dwell time in milliseconds (minimum clamped to `20 ms`).
   */
  void startChase(uint16_t stepMs = 80);

  /** @brief Stop an active LED chase sweep and restore saved channel levels. */
  void stopChase();

  /** @brief Query whether an LED chase sweep is currently running. @return `true` if active. */
  bool isChasing() const { return _chaseActive; }

  /**
   * @brief Enable or disable Lamp Test mode (forces all 48 LEDs ON without altering saved states).
   * @param enabled `true` activates Lamp Test, `false` restores saved states.
   */
  void setLampTest(bool enabled);

  /** @brief Query whether Lamp Test mode is active. @return `true` if active. */
  bool isLampTestActive() const { return _lampTestActive; }

  /**
   * @brief Toggle PWM output polarity inversion (Active HIGH vs Active LOW / common-anode).
   * @param invert `true` for inverted (Active LOW), `false` for normal (Active HIGH).
   */
  void setInvert(bool invert);

  /** @brief Query current PWM output polarity inversion setting. @return `true` if inverted. */
  bool isInverted() const { return _invertOutput; }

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
  Adafruit_PWMServoDriver _drivers[NUM_DRIVERS];  ///< Hardware driver objects (`0x40`, `0x41`, `0x42`)
  bool _driverOnline[NUM_DRIVERS];                ///< Per-driver I2C presence flags
  bool _lampTestActive;                           ///< Lamp Test override active flag
  bool _invertOutput;                             ///< PWM polarity inversion flag

  // Non-blocking blink state machine
  bool _blinking;                  ///< Blink animation active flag
  uint8_t _blinkFlashesRemaining;  ///< Remaining flash cycles
  bool _blinkLedState;             ///< Current phase (`true` = ON, `false` = OFF)
  uint32_t _lastBlinkToggleMs;     ///< Timestamp of last phase toggle
  uint16_t _blinkOnMs;             ///< ON phase duration (ms)
  uint16_t _blinkOffMs;            ///< OFF phase duration (ms)

  // Non-blocking channel chase state machine
  bool _chaseActive;         ///< Chase sweep active flag
  uint8_t _chaseIndex;       ///< Current global channel (`0..47`)
  uint16_t _chaseStepMs;     ///< Dwell time per channel (ms)
  uint32_t _lastChaseStepMs; ///< Timestamp of last chase step

  uint16_t _savedChannelLevels[TOTAL_PWM_CHANNELS]; ///< Persistent duty levels restored after overrides

  /** @brief Probe and initialize one PCA9685PW driver and restore 400 kHz I2C clock. @param index Driver index (`0..2`). */
  void initSingleDriver(size_t index);

  /** @brief Write a raw PWM level to one online driver pin. @param driverIdx Driver (`0..2`). @param localChannel Pin (`0..15`). @param value Duty (`0..4095`). */
  void writeDriverPin(size_t driverIdx, uint8_t localChannel, uint16_t value);

  /** @brief Write a raw PWM level to all 48 outputs without altering `_savedChannelLevels`. @param value Duty (`0..4095`). */
  void writeAllRaw(uint16_t value);

  /** @brief Re-apply `_savedChannelLevels` across all 48 hardware outputs. */
  void restoreSavedLevels();
};

/// Global LedController singleton instance
extern LedController ledCtrl;
/** @} */
