/**
 * @file KeypadController.cpp
 * @brief Implementation of the Lumissil IS31IO7326 8x5 I2C key-scan driver.
 */
#include "KeypadController.h"
#include "Console.h"
#include "LedController.h"
#include "DisplayController.h"
#include <Wire.h>
#include <string.h>

KeypadController keypadCtrl;

KeypadController::KeypadController()
    : _address(I2C_ADDR_IS31IO7326),
      _online(false),
      _rawDebug(false),
      _toggleLedMode(false),
      _longPressEnabled(true),
      _lastPollMs(0),
      _k0LastRepeatMs(0),
      _i2cErrorCount(0) {
  clearTrackedStates();
}

void KeypadController::clearTrackedStates() {
  memset(_keyPressed, 0, sizeof(_keyPressed));
  memset(_ledToggleState, 0, sizeof(_ledToggleState));
  _k0LastRepeatMs = 0;
}

bool KeypadController::writeRegister(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(_address);
  Wire.write(reg);
  Wire.write(value);
  return (Wire.endTransmission() == 0);
}

bool KeypadController::readRegister(uint8_t reg, uint8_t& value) {
  Wire.beginTransmission(_address);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) {
    return false;
  }

  if (Wire.requestFrom(_address, (uint8_t)1) != 1) {
    return false;
  }

  value = Wire.read();
  return true;
}

bool KeypadController::writeConfigRegister(uint8_t value) {
  if (!_online) return false;
  if (!writeRegister(IS31IO7326_REG_CONFIG, value)) {
    return false;
  }
  _longPressEnabled = (value & IS31IO7326_CFG_LE) != 0;
  return true;
}

void KeypadController::setLongPressMode(bool enabled) {
  uint8_t cfg = IS31IO7326_CFG_DE | IS31IO7326_CFG_LT_40MS;
  if (enabled) cfg |= IS31IO7326_CFG_LE;
  writeConfigRegister(cfg);
}

bool KeypadController::begin() {
  _address = I2C_ADDR_IS31IO7326;
  bool found = false;

  // Probe default address (0x58) first with retry limit
  for (uint8_t attempt = 0; attempt < 3; attempt++) {
    Wire.beginTransmission(_address);
    if (Wire.endTransmission() == 0) {
      found = true;
      break;
    }
    delay(20);
  }

  // Fallback check across AD1/AD0 address range (0x58..0x5B) for prototype diagnostics
  if (!found) {
    for (uint8_t addr = I2C_ADDR_IS31IO7326_MIN; addr <= I2C_ADDR_IS31IO7326_MAX; addr++) {
      if (addr == I2C_ADDR_IS31IO7326) continue;
      Wire.beginTransmission(addr);
      if (Wire.endTransmission() == 0) {
        _address = addr;
        found = true;
        Console::warn("IS31IO7326 not at 0x%02X, detected at alternate AD1/AD0 address 0x%02X.",
                      I2C_ADDR_IS31IO7326, _address);
        break;
      }
    }
  }

  if (!found) {
    _online = false;
    Console::error("IS31IO7326 Keypad Controller not detected at 0x%02X (Offline).",
                   I2C_ADDR_IS31IO7326);
    return false;
  }

  // Configure scan filter (DE=1), 16ms debounce (SD=0), and 40ms long-press repeat (LE=1, LT=01)
  if (!writeRegister(IS31IO7326_REG_CONFIG, IS31IO7326_CFG_DEFAULT)) {
    _online = false;
    Console::error("Failed to write IS31IO7326 config register (0x%02X).", IS31IO7326_REG_CONFIG);
    return false;
  }

  uint8_t cfgReadback = 0;
  if (!readRegister(IS31IO7326_REG_CONFIG, cfgReadback)) {
    _online = false;
    Console::error("Failed to read back IS31IO7326 config register.");
    return false;
  }

  if (cfgReadback != IS31IO7326_CFG_DEFAULT) {
    Console::warn("IS31IO7326 config mismatch: wrote 0x%02X, read 0x%02X",
                  IS31IO7326_CFG_DEFAULT, cfgReadback);
  }

  _longPressEnabled = (cfgReadback & IS31IO7326_CFG_LE) != 0;

  // Flush any pending stale key events from Key Status Register (0x10)
  for (uint8_t i = 0; i < 64; i++) {
    uint8_t raw = 0;
    if (!readRegister(IS31IO7326_REG_KEY_STATUS, raw)) break;
    if (raw == 0x00 || (raw & 0x80) == 0) break;
  }

  clearTrackedStates();
  _i2cErrorCount = 0;
  _lastPollMs = millis();
  _online = true;

  Console::success("IS31IO7326 Keypad ready (%ux%u matrix @ 0x%02X, CFG=0x%02X).",
                   KEYPAD_ROWS, KEYPAD_COLS, _address, cfgReadback);
  return true;
}

void KeypadController::update() {
  if (!_online) return;

  uint32_t now = millis();
  if ((now - _lastPollMs) < IS31IO7326_POLL_INTERVAL_MS) return;
  _lastPollMs = now;

  // Read queued key events from Key Status Register (0x10) while DN (bit 7) == 1
  for (uint8_t iter = 0; iter < 16; iter++) {
    uint8_t raw = 0;
    if (!readRegister(IS31IO7326_REG_KEY_STATUS, raw)) {
      _i2cErrorCount++;
      if (_i2cErrorCount == 5) {
        Console::error("IS31IO7326 I2C read error at 0x%02X!", _address);
      }
      break;
    }
    _i2cErrorCount = 0;

    // On first read, 0x00 indicates empty event register (unless K0 release was queued
    // after a DN=1 byte on iter > 0).
    if (iter == 0 && raw == 0x00) {
      break;
    }

    bool moreData = (raw & 0x80) != 0; // Bit 7 (DN): 1 = more events follow
    bool pressed  = (raw & 0x40) != 0; // Bit 6 (KS): 1 = pressed, 0 = released
    uint8_t km    = (raw & 0x3F);      // Bits 5:0 (KM): (OD_index << 3) | PP_index

    uint8_t pp = (km & 0x07);
    uint8_t od = ((km >> 3) & 0x07);

#if IS31IO7326_ROWS_ON_PP
    uint8_t row = pp;
    uint8_t col = od;
#else
    uint8_t row = od;
    uint8_t col = pp;
#endif

    if (_rawDebug) {
      Console::printfColor(
          CLR_MAGENTA,
          "[IS31 RAW] 0x%02X | DN=%u KS=%u KM=0x%02X (K%02u) | PP%u-OD%u -> R%u C%u\r\n",
          raw, moreData ? 1 : 0, pressed ? 1 : 0, km, km, pp, od, row, col);
    }

    processDecodedKey(row, col, pressed, now);

    if (!moreData) {
      break;
    }
  }

  // Since INT is not wired to MCU, K0 (PP0-OD0, KM=0) release byte (0x00) cannot be
  // distinguished from empty register when it is the sole event (DN=0). Detect K0 release
  // when long-press repeat frames stop arriving within IS31IO7326_K0_RELEASE_TIMEOUT_MS.
  if (_longPressEnabled && _keyPressed[0][0]) {
    if ((now - _k0LastRepeatMs) >= IS31IO7326_K0_RELEASE_TIMEOUT_MS) {
      _keyPressed[0][0] = false;
      onKeyStateChanged(0, 0, false);
    }
  }
}

void KeypadController::processDecodedKey(uint8_t row, uint8_t col, bool pressed, uint32_t now) {
  if (row >= KEYPAD_ROWS || col >= KEYPAD_COLS) {
    Console::warn("IS31IO7326 out-of-range key %s: R%u C%u (expected R0-%u, C0-%u)",
                  pressed ? "PRESS" : "RELEASE", row, col, KEYPAD_ROWS - 1, KEYPAD_COLS - 1);
    return;
  }

  if (row == 0 && col == 0 && pressed) {
    _k0LastRepeatMs = now;
  }

  // Ignore duplicate pressed frames produced by long-press repeat (LE=1)
  if (_keyPressed[row][col] == pressed) {
    return;
  }

  _keyPressed[row][col] = pressed;
  onKeyStateChanged(row, col, pressed);
}

void KeypadController::onKeyStateChanged(uint8_t row, uint8_t col, bool pressed) {
  uint8_t btnNum = (uint8_t)(row * KEYPAD_COLS + col + 1); // BTN1..BTN40

  uint8_t globalCh = 0;
  uint8_t pcaAddr  = 0;
  uint8_t pcaLed   = 0;
  if (!LedController::mapButtonToLed(row, col, globalCh, pcaAddr, pcaLed)) {
    return;
  }

  Console::printfColor(
      pressed ? CLR_GREEN : CLR_YELLOW,
      "[KEYPAD]  %-8s BTN%02u (R%u, C%u) -> PCA 0x%02X LED%02u (Global CH %02u)\r\n",
      pressed ? "PRESSED" : "RELEASE",
      btnNum, row, col, pcaAddr, pcaLed, globalCh);

  displayCtrl.showKeypadEvent(pressed, btnNum, row, col, pcaAddr, pcaLed, globalCh);

  if (_toggleLedMode) {
    if (pressed) {
      _ledToggleState[row][col] = !_ledToggleState[row][col];
      ledCtrl.setChannel(globalCh, _ledToggleState[row][col] ? 4095 : 0);
    }
  } else {
    ledCtrl.setChannel(globalCh, pressed ? 4095 : 0);
  }
}

bool KeypadController::isKeyPressed(uint8_t row, uint8_t col) const {
  if (row >= KEYPAD_ROWS || col >= KEYPAD_COLS) return false;
  return _keyPressed[row][col];
}

uint8_t KeypadController::getPressedCount() const {
  uint8_t count = 0;
  for (uint8_t r = 0; r < KEYPAD_ROWS; r++) {
    for (uint8_t c = 0; c < KEYPAD_COLS; c++) {
      if (_keyPressed[r][c]) count++;
    }
  }
  return count;
}
