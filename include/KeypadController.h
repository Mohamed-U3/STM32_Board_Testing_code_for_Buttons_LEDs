#pragma once

#include "Config.h"

class KeypadController {
public:
  KeypadController();

  bool begin();
  void update();

  bool isOnline() const { return _online; }
  uint8_t getAddress() const { return _address; }

  // Register diagnostics & mode controls
  bool readRegister(uint8_t reg, uint8_t& value);
  bool writeRegister(uint8_t reg, uint8_t value);
  bool readConfigRegister(uint8_t& value) { return readRegister(IS31IO7326_REG_CONFIG, value); }
  bool writeConfigRegister(uint8_t value);

  void setRawDebug(bool enabled) { _rawDebug = enabled; }
  bool isRawDebugEnabled() const { return _rawDebug; }

  void setToggleLedMode(bool enabled) { _toggleLedMode = enabled; }
  bool isToggleLedMode() const { return _toggleLedMode; }

  void setLongPressMode(bool enabled);
  bool isLongPressEnabled() const { return _longPressEnabled; }

  bool isKeyPressed(uint8_t row, uint8_t col) const;
  uint8_t getPressedCount() const;
  void clearTrackedStates();

private:
  uint8_t _address;
  bool _online;
  bool _rawDebug;
  bool _toggleLedMode;
  bool _longPressEnabled;

  uint32_t _lastPollMs;
  uint32_t _k0LastRepeatMs;
  uint8_t _i2cErrorCount;

  bool _keyPressed[KEYPAD_ROWS][KEYPAD_COLS];
  bool _ledToggleState[KEYPAD_ROWS][KEYPAD_COLS];

  void processDecodedKey(uint8_t row, uint8_t col, bool pressed, uint32_t now);
  void onKeyStateChanged(uint8_t row, uint8_t col, bool pressed);
};

extern KeypadController keypadCtrl;
