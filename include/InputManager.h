/**
 * @file InputManager.h
 * @brief GPIO switch/toggle manager, 5-position rotary ammunition selector,
 *        JTAG pin remapper, and pull-resistor auto-diagnostics.
 *
 * @defgroup inputs GPIO & Rotary Input Manager
 * @brief Manages 20 direct GPIO switches, 5 rotary ammo detents, debouncing,
 *        and electrical pull-up/pull-down auto-detection.
 * @{
 */
#pragma once

#include "Config.h"

/**
 * @struct ButtonInput
 * @brief Descriptor and runtime debounce state for a single GPIO button or toggle switch.
 */
struct ButtonInput {
  uint32_t pin;             ///< STM32 Arduino pin identifier (e.g., `PB13`, `PA7`)
  const char* pinName;      ///< Human-readable pin name (e.g., `"PB13"`)
  const char* label;        ///< Schematic / panel silkscreen label (e.g., `"BTN 1"`)
  const char* category;     ///< Functional switch group (e.g., `"Left Wing"`)
  const char* functionName; ///< Signal / FCS function name (e.g., `"LAMP_TEST"`)
  uint8_t idleState;        ///< Detected resting logic level (`HIGH` or `LOW`)
  uint8_t lastStableState;  ///< Last debounced logic level
  uint8_t lastRawState;     ///< Last raw sampled logic level
  uint32_t lastDebounceMs;  ///< `millis()` timestamp of last raw edge
};

/**
 * @struct RotaryPosition
 * @brief Descriptor for one detent contact of the 5-position rotary ammunition switch.
 */
struct RotaryPosition {
  uint32_t pin;             ///< STM32 Arduino pin identifier (`PB12`, `PB4`, `PB5`, `PB8`, `PB9`)
  const char* pinName;      ///< Human-readable pin name
  const char* label;        ///< Schematic rotary wire label (`"RW 1"`..`"RW 5"`)
  const char* functionName; ///< Selected ammunition / mode name (e.g., `"SABOT"`)
};

/**
 * @class InputManager
 * @brief Handles AFIO JTAG-to-GPIO remapping (`PA15`, `PB3`, `PB4`), electrical
 *        pull-resistor diagnostics, non-blocking switch debouncing, `LAMP_TEST`
 *        interlock, and 5-position rotary ammunition selection.
 */
class InputManager {
public:
  /** @brief Construct the input manager with default rotary tracking state. */
  InputManager();

  /**
   * @brief Remap JTAG pins to GPIO and initialize all 20 switches and 5 rotary contacts.
   */
  void begin();

  /**
   * @brief Non-blocking input scanner and debouncer; call once per `loop()` iteration.
   */
  void update();

  /**
   * @brief Probe all 20 switches with `INPUT_PULLUP` / `INPUT_PULLDOWN` to detect
   *        external pull resistors, configure idle levels, and print a full report.
   */
  void diagnosePullResistors();

  /**
   * @brief Return the currently latched rotary detent index.
   * @return Index `0..4` for `RW 1..RW 5`, or `-1` if between detents.
   */
  int8_t getActiveRotaryIndex() const { return _currentRotaryIndex; }

  /**
   * @brief Return the name of the active ammunition selection.
   * @return Ammunition name string, or `"TRANSIT / NONE"` if between detents.
   */
  const char* getActiveAmmoName() const;

  /**
   * @brief Check whether the rotary switch uses active-HIGH logic.
   * @return `true` if active HIGH, `false` if active LOW.
   */
  bool isRotaryActiveHigh() const { return _rotaryActiveLevel == HIGH; }

  /** @brief Return total number of configured GPIO switches (`20`). @return Button count. */
  size_t getButtonCount() const;

  /** @brief Return total number of rotary selector positions (`5`). @return Rotary count. */
  size_t getRotaryPosCount() const;

  /**
   * @brief Retrieve a read-only reference to a configured button descriptor.
   * @param index Button table index (`0..19`).
   * @return Const reference to the @ref ButtonInput entry.
   */
  const ButtonInput& getButton(size_t index) const;

  /**
   * @brief Retrieve a read-only reference to a rotary detent descriptor.
   * @param index Rotary table index (`0..4`).
   * @return Const reference to the @ref RotaryPosition entry.
   */
  const RotaryPosition& getRotaryPos(size_t index) const;

private:
  /** @brief Disable JTAG (keeping SWD enabled) so `PA15`, `PB3`, and `PB4` act as GPIOs. */
  void remapJtagPins();

  /** @brief Configure all 20 pushbuttons/toggles as `INPUT_PULLUP` and capture initial states. */
  void initButtons();

  /** @brief Configure rotary pins, infer active level from 1-of-5 majority, and read initial detent. */
  void initRotarySwitch();

  /** @brief Sample the 5 rotary pins and return the active detent index (`0..4`) or `-1`. @return Detent index. */
  int8_t readRawRotaryIndex();

  uint8_t _rotaryActiveLevel;   ///< Auto-detected active logic level (`LOW` or `HIGH`)
  int8_t  _currentRotaryIndex;  ///< Debounced active rotary detent (`0..4`, or `-1`)
  int8_t  _candidateRotaryIndex;///< Candidate rotary detent awaiting settle time
  uint32_t _rotaryDebounceMs;   ///< `millis()` timestamp when candidate detent changed
};

/// Global InputManager singleton instance
extern InputManager inputMgr;
/** @} */
