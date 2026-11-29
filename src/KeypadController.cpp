/**
 * @file KeypadController.cpp
 * @brief Implementation of the TCA8418 8x5 I2C matrix keypad driver wrapper.
 */
#include "KeypadController.h"
#include "Console.h"
#include "LedController.h"
#include "DisplayController.h"
#include <Wire.h>

KeypadController keypadCtrl;

KeypadController::KeypadController() : _online(false) {}

bool KeypadController::begin() {
  Wire.beginTransmission(I2C_ADDR_TCA8418);
  if (Wire.endTransmission() != 0) {
    _online = false;
    Console::warn("TCA8418 Keypad not detected at 0x%02X (Offline).", I2C_ADDR_TCA8418);
    return false;
  }

  if (!_keypad.begin(TCA8418_DEFAULT_ADDR, &Wire)) {
    _online = false;
    Console::error("Failed to configure TCA8418 driver registers.");
    return false;
  }

  _keypad.matrix(KEYPAD_ROWS, KEYPAD_COLS);
  _keypad.flush();
  _online = true;
  Console::success("TCA8418 Keypad Controller ready (%ux%u matrix @ 0x%02X).",
                   KEYPAD_ROWS, KEYPAD_COLS, I2C_ADDR_TCA8418);
  return true;
}

void KeypadController::update() {
  if (!_online) return;

  if (_keypad.available() > 0) {
    int k = _keypad.getEvent();
    bool pressed = (k & 0x80) != 0;
    uint8_t key = (k & 0x7F);

    if (key == 0) return;
    key--;

    uint8_t row = key / KEYPAD_COLS;
    uint8_t col = key % KEYPAD_COLS;
    uint8_t ledChannel = row * KEYPAD_COLS + col;

    Console::printfColor(
        pressed ? CLR_GREEN : CLR_YELLOW,
        "[KEYPAD]  %-7s Key #%02u (Row: %u, Col: %u) -> LED Channel %02u\r\n",
        pressed ? "PRESSED" : "RELEASE",
        key + 1, row, col, ledChannel);

    displayCtrl.showKeypadEvent(pressed, row, col);

    // Map keypad buttons to corresponding PCA9685 indicator LEDs
    if (ledChannel < TOTAL_PWM_CHANNELS) {
      ledCtrl.setChannel(ledChannel, pressed ? 4095 : 0);
    }
  }
}
