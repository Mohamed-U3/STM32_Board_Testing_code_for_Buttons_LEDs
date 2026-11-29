/**
 * @file LedController.cpp
 * @brief Implementation of multi-chip PCA9685PW PWM LED control, non-blocking
 *        blinking, and Lamp Test (BIT) overrides for the Gunner Console.
 */
#include "LedController.h"
#include "Console.h"
#include <Wire.h>

constexpr uint8_t LedController::DRIVER_ADDRESSES[NUM_DRIVERS];

LedController ledCtrl;

LedController::LedController()
    : _drivers{
          Adafruit_PWMServoDriver(DRIVER_ADDRESSES[0]),
          Adafruit_PWMServoDriver(DRIVER_ADDRESSES[1]),
          Adafruit_PWMServoDriver(DRIVER_ADDRESSES[2])},
      _driverOnline{false, false, false},
      _lampTestActive(false),
      _blinking(false),
      _blinkFlashesRemaining(0),
      _blinkLedState(false),
      _lastBlinkToggleMs(0),
      _blinkOnMs(120),
      _blinkOffMs(120) {
  memset(_savedChannelLevels, 0, sizeof(_savedChannelLevels));
}

bool LedController::begin() {
  Console::info("Initializing PCA9685 PWM LED Drivers (%u drivers, %u channels)...",
                NUM_DRIVERS, TOTAL_PWM_CHANNELS);

  for (size_t i = 0; i < NUM_DRIVERS; i++) {
    initSingleDriver(i);
  }

  size_t onlineCount = getOnlineDriverCount();
  if (onlineCount == NUM_DRIVERS) {
    Console::success("All %u PCA9685 drivers initialized at %u Hz.", NUM_DRIVERS, PCA9685_FREQ_HZ);
  } else if (onlineCount > 0) {
    Console::warn("%u of %u PCA9685 drivers online.", onlineCount, NUM_DRIVERS);
  } else {
    Console::error("No PCA9685 drivers detected! Check I2C bus wiring.");
  }

  allOff();
  return (onlineCount > 0);
}

void LedController::initSingleDriver(size_t index) {
  uint8_t address = DRIVER_ADDRESSES[index];
  bool found = false;

  // Probe with retry limit (avoid infinite hang)
  for (uint8_t attempt = 0; attempt < 3; attempt++) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() == 0) {
      found = true;
      break;
    }
    delay(20);
  }

  if (found) {
    _drivers[index].begin();
    _drivers[index].setPWMFreq(PCA9685_FREQ_HZ);
    _driverOnline[index] = true;
    Console::success("PCA9685 #%u found at 0x%02X (Channels %u-%u)",
                     index + 1, address, index * 16, (index * 16) + 15);
  } else {
    _driverOnline[index] = false;
    Console::warn("PCA9685 #%u not found at 0x%02X (Offline)", index + 1, address);
  }
}

size_t LedController::getOnlineDriverCount() const {
  size_t count = 0;
  for (size_t i = 0; i < NUM_DRIVERS; i++) {
    if (_driverOnline[i]) count++;
  }
  return count;
}

void LedController::setChannel(uint8_t globalChannel, uint16_t value) {
  if (globalChannel >= TOTAL_PWM_CHANNELS) return;

  _savedChannelLevels[globalChannel] = value;

  if (_lampTestActive) return; // In lamp test mode, outputs are locked ON

  size_t driverIdx = globalChannel / 16;
  uint8_t pinIdx = globalChannel % 16;

  if (_driverOnline[driverIdx]) {
    _drivers[driverIdx].setPin(pinIdx, value);
  }
}

void LedController::setAll(uint16_t value) {
  for (size_t d = 0; d < NUM_DRIVERS; d++) {
    if (_driverOnline[d]) {
      for (uint8_t ch = 0; ch < 16; ch++) {
        _drivers[d].setPin(ch, value);
      }
    }
  }
}

void LedController::allOn() {
  setAll(4095);
}

void LedController::allOff() {
  setAll(0);
}

void LedController::startBlink(uint8_t flashes, uint16_t onMs, uint16_t offMs) {
  if (flashes == 0) return;
  _blinking = true;
  _blinkFlashesRemaining = flashes;
  _blinkOnMs = onMs;
  _blinkOffMs = offMs;
  _blinkLedState = true;
  _lastBlinkToggleMs = millis();
  setAll(4095);
}

void LedController::setLampTest(bool enabled) {
  _lampTestActive = enabled;
  if (_lampTestActive) {
    setAll(4095);
  } else {
    // Restore saved levels
    for (uint8_t ch = 0; ch < TOTAL_PWM_CHANNELS; ch++) {
      size_t driverIdx = ch / 16;
      uint8_t pinIdx = ch % 16;
      if (_driverOnline[driverIdx]) {
        _drivers[driverIdx].setPin(pinIdx, _savedChannelLevels[ch]);
      }
    }
  }
}

void LedController::update() {
  if (!_blinking) return;

  uint32_t now = millis();
  uint16_t currentDuration = _blinkLedState ? _blinkOnMs : _blinkOffMs;

  if (now - _lastBlinkToggleMs >= currentDuration) {
    _lastBlinkToggleMs = now;

    if (_blinkLedState) {
      // Was ON, turn OFF
      _blinkLedState = false;
      setAll(0);
      _blinkFlashesRemaining--;
      if (_blinkFlashesRemaining == 0) {
        _blinking = false;
        // Restore steady state
        if (_lampTestActive) {
          setAll(4095);
        }
      }
    } else {
      // Was OFF, turn ON
      _blinkLedState = true;
      setAll(4095);
    }
  }
}
