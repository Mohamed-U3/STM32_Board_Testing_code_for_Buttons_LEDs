/**
 * @file KeypadController.h
 * @brief Lumissil IS31IO7326 8x5 I2C key-scan matrix driver and state tracker.
 *
 * @defgroup keypad IS31IO7326 Keypad Controller
 * @brief Register-level I2C driver for the 8x5 (40-button) key matrix.
 * @{
 */
#pragma once

#include "Config.h"

/**
 * @class KeypadController
 * @brief Polls the IS31IO7326 Key Status Register (`0x10`), decodes matrix
 *        coordinates, tracks key states (including `BTN1`/`K0` timeout release),
 *        and drives synchronized LCD, UART, and PCA9685 LED feedback.
 */
class KeypadController {
public:
  /** @brief Construct a KeypadController defaulting to @ref I2C_ADDR_IS31IO7326. */
  KeypadController();

  /**
   * @brief Probe the IS31IO7326 on I2C1, write Configuration Register `0x08`,
   *        verify readback, and flush stale queued key events.
   * @return `true` if the chip responded and initialized cleanly, `false` otherwise.
   */
  bool begin();

  /**
   * @brief Non-blocking periodic keypad poller; call once per `loop()` iteration.
   */
  void update();

  /** @brief Return whether the IS31IO7326 was detected and initialized. @return Online status. */
  bool isOnline() const { return _online; }

  /** @brief Return the active 7-bit I2C slave address (`0x58..0x5B`). @return 7-bit I2C address. */
  uint8_t getAddress() const { return _address; }

  /**
   * @brief Read one byte from an IS31IO7326 register using I2C repeated START.
   * @param[in]  reg   Register address (`0x08` or `0x10`).
   * @param[out] value Byte read from the chip.
   * @return `true` on successful I2C transaction.
   */
  bool readRegister(uint8_t reg, uint8_t& value);

  /**
   * @brief Write one byte to an IS31IO7326 register.
   * @param reg   Register address (`0x08`).
   * @param value Byte value to write.
   * @return `true` if the chip ACKed the write.
   */
  bool writeRegister(uint8_t reg, uint8_t value);

  /**
   * @brief Read Configuration Register `0x08`.
   * @param[out] value Register contents.
   * @return `true` on success.
   */
  bool readConfigRegister(uint8_t& value) { return readRegister(IS31IO7326_REG_CONFIG, value); }

  /**
   * @brief Write Configuration Register `0x08` and update internal `LE` tracking.
   * @param value New configuration byte.
   * @return `true` on success.
   */
  bool writeConfigRegister(uint8_t value);

  /** @brief Enable or disable raw hex key-event logging on `Serial1`. @param enabled Raw log state. */
  void setRawDebug(bool enabled) { _rawDebug = enabled; }

  /** @brief Check whether raw hex key-event logging is enabled. @return `true` if enabled. */
  bool isRawDebugEnabled() const { return _rawDebug; }

  /** @brief Switch keypad LED feedback between Momentary (`false`) and Toggle (`true`). @param enabled Toggle mode flag. */
  void setToggleLedMode(bool enabled) { _toggleLedMode = enabled; }

  /** @brief Query current keypad LED mode. @return `true` for TOGGLE, `false` for MOMENTARY. */
  bool isToggleLedMode() const { return _toggleLedMode; }

  /**
   * @brief Enable or disable hardware long-press repeat (`LE` bit in reg `0x08`).
   * @param enabled `true` enables 40 ms repeat (recommended for `K0` release detection).
   */
  void setLongPressMode(bool enabled);

  /** @brief Query whether long-press repeat (`LE`) is currently active. @return `true` if enabled. */
  bool isLongPressEnabled() const { return _longPressEnabled; }

  /**
   * @brief Check whether a specific matrix key is currently tracked as pressed.
   * @param row Matrix row (`0..7`).
   * @param col Matrix column (`0..4`).
   * @return `true` if pressed, `false` if released or out of bounds.
   */
  bool isKeyPressed(uint8_t row, uint8_t col) const;

  /** @brief Count how many keys in the 8x5 matrix are currently held down. @return Active key count. */
  uint8_t getPressedCount() const;

  /** @brief Reset all tracked pressed and toggle-LED state arrays to `false`. */
  void clearTrackedStates();

private:
  uint8_t _address;          ///< Active 7-bit I2C address (`0x58..0x5B`)
  bool _online;              ///< `true` if IS31IO7326 initialized successfully
  bool _rawDebug;            ///< Verbose raw `0x10` byte logging toggle
  bool _toggleLedMode;       ///< `false` = momentary LED, `true` = toggle LED on press
  bool _longPressEnabled;    ///< Mirrors `LE` bit in register `0x08`

  uint32_t _lastPollMs;      ///< Timestamp (`millis()`) of last I2C poll
  uint32_t _k0LastRepeatMs;  ///< Timestamp of last `K0` (`BTN1`) press/repeat frame
  uint8_t _i2cErrorCount;    ///< Consecutive I2C read error counter

  bool _keyPressed[KEYPAD_ROWS][KEYPAD_COLS];      ///< Debounced logical key press matrix
  bool _ledToggleState[KEYPAD_ROWS][KEYPAD_COLS];  ///< Latched LED state matrix for toggle mode

  /**
   * @brief Validate bounds, suppress duplicate long-press frames, and dispatch state changes.
   * @param row     Decoded matrix row (`0..7`).
   * @param col     Decoded matrix column (`0..4`).
   * @param pressed `true` if key pressed, `false` if released.
   * @param now     Current `millis()` timestamp.
   */
  void processDecodedKey(uint8_t row, uint8_t col, bool pressed, uint32_t now);

  /**
   * @brief Emit console log, LCD update, and mapped PCA9685 LED update on a real key edge.
   * @param row     Matrix row (`0..7`).
   * @param col     Matrix column (`0..4`).
   * @param pressed New logical key state.
   */
  void onKeyStateChanged(uint8_t row, uint8_t col, bool pressed);
};

/// Global KeypadController singleton instance
extern KeypadController keypadCtrl;
/** @} */
