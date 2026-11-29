/**
 * @file LedController.cpp
 * @brief Implementation of multi-chip PCA9685PW LED control, button-to-LED
 *        mapping, and non-blocking blink/chase/lamp-test state machines.
 */
#include "LedController.h"
#include "Console.h"
#include "DisplayController.h"
#include <Wire.h>
#include <string.h>

constexpr uint8_t LedController::DRIVER_ADDRESSES[NUM_DRIVERS];

LedController ledCtrl;

LedController::LedController()
    : _drivers{
          Adafruit_PWMServoDriver(DRIVER_ADDRESSES[0]),
          Adafruit_PWMServoDriver(DRIVER_ADDRESSES[1]),
          Adafruit_PWMServoDriver(DRIVER_ADDRESSES[2])},
      _driverOnline{false, false, false},
      _lampTestActive(false),
      _invertOutput(LED_PWM_INVERT_DEFAULT),
      _blinking(false),
      _blinkFlashesRemaining(0),
      _blinkLedState(false),
      _lastBlinkToggleMs(0),
      _blinkOnMs(120),
      _blinkOffMs(120),
      _chaseActive(false),
      _chaseIndex(0),
      _chaseStepMs(80),
      _lastChaseStepMs(0) {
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
    // Adafruit_PWMServoDriver::begin() calls Wire.begin(), which resets STM32
    // I2C1 back to 100 kHz; restore configured Fast Mode clock speed immediately.
    Wire.setClock(I2C_CLOCK_HZ);
    _drivers[index].setPWMFreq(PCA9685_FREQ_HZ);
    _driverOnline[index] = true;
    Console::success("PCA9685 #%u found at 0x%02X (Global CH %02u-%02u)",
                     index + 1, address, index * PCA9685_CHANNELS_PER_IC,
                     (index * PCA9685_CHANNELS_PER_IC) + 15);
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

bool LedController::mapButtonToLed(uint8_t row, uint8_t col,
                                   uint8_t& globalChannel,
                                   uint8_t& driverAddr,
                                   uint8_t& localChannel) {
  if (row >= KEYPAD_ROWS || col >= KEYPAD_COLS) {
    return false;
  }

  size_t driverIdx = 0;
  if (col < 2) {
    // 0x40 drives COL0 & COL1 (16 LEDs): even = COL0, odd = COL1
    driverIdx = 0;
    localChannel = (uint8_t)(row * 2 + col);
  } else if (col < 4) {
    // 0x41 drives COL2 & COL3 (16 LEDs): even = COL2, odd = COL3
    driverIdx = 1;
    localChannel = (uint8_t)(row * 2 + (col - 2));
  } else {
    // 0x42 drives COL4 (8 LEDs): channels 0..7 for ROW0..ROW7
    driverIdx = 2;
    localChannel = row;
  }

  driverAddr = DRIVER_ADDRESSES[driverIdx];
  globalChannel = (uint8_t)(driverIdx * PCA9685_CHANNELS_PER_IC + localChannel);
  return true;
}

void LedController::writeDriverPin(size_t driverIdx, uint8_t localChannel, uint16_t value) {
  if (driverIdx >= NUM_DRIVERS || localChannel >= PCA9685_CHANNELS_PER_IC) return;
  if (_driverOnline[driverIdx]) {
    _drivers[driverIdx].setPin(localChannel, value, _invertOutput);
  }
}

void LedController::writeAllRaw(uint16_t value) {
  for (size_t d = 0; d < NUM_DRIVERS; d++) {
    if (_driverOnline[d]) {
      for (uint8_t ch = 0; ch < PCA9685_CHANNELS_PER_IC; ch++) {
        _drivers[d].setPin(ch, value, _invertOutput);
      }
    }
  }
}

void LedController::restoreSavedLevels() {
  for (uint8_t ch = 0; ch < TOTAL_PWM_CHANNELS; ch++) {
    writeDriverPin(ch / PCA9685_CHANNELS_PER_IC,
                   ch % PCA9685_CHANNELS_PER_IC,
                   _savedChannelLevels[ch]);
  }
}

void LedController::setChannel(uint8_t globalChannel, uint16_t value) {
  if (globalChannel >= TOTAL_PWM_CHANNELS) return;

  _savedChannelLevels[globalChannel] = value;

  if (_lampTestActive || _chaseActive) return;

  writeDriverPin(globalChannel / PCA9685_CHANNELS_PER_IC,
                 globalChannel % PCA9685_CHANNELS_PER_IC,
                 value);
}

void LedController::setDriverChannel(size_t driverIdx, uint8_t localChannel, uint16_t value) {
  if (driverIdx >= NUM_DRIVERS || localChannel >= PCA9685_CHANNELS_PER_IC) return;
  setChannel((uint8_t)(driverIdx * PCA9685_CHANNELS_PER_IC + localChannel), value);
}

void LedController::setAll(uint16_t value) {
  for (uint8_t ch = 0; ch < TOTAL_PWM_CHANNELS; ch++) {
    _savedChannelLevels[ch] = value;
  }

  if (_lampTestActive || _chaseActive) return;

  writeAllRaw(value);
}

void LedController::allOn() {
  setAll(4095);
}

void LedController::allOff() {
  setAll(0);
}

void LedController::startBlink(uint8_t flashes, uint16_t onMs, uint16_t offMs) {
  if (flashes == 0) return;
  _chaseActive = false;
  _blinking = true;
  _blinkFlashesRemaining = flashes;
  _blinkOnMs = onMs;
  _blinkOffMs = offMs;
  _blinkLedState = true;
  _lastBlinkToggleMs = millis();
  writeAllRaw(4095);
}

void LedController::startChase(uint16_t stepMs) {
  _blinking = false;
  _lampTestActive = false;
  _chaseActive = true;
  _chaseIndex = 0;
  _chaseStepMs = (stepMs < 20) ? 20 : stepMs;
  _lastChaseStepMs = millis();

  writeAllRaw(0);
  writeDriverPin(0, 0, 4095);
  Console::info("LED Chase started (%u ms/step across 48 channels). Type 'chase' to stop.", _chaseStepMs);
  displayCtrl.showLedChase(DRIVER_ADDRESSES[0], 0, 0);
}

void LedController::stopChase() {
  if (!_chaseActive) return;
  _chaseActive = false;
  restoreSavedLevels();
  Console::info("LED Chase stopped. Restored channel states.");
}

void LedController::setLampTest(bool enabled) {
  _chaseActive = false;
  _blinking = false;
  _lampTestActive = enabled;

  if (_lampTestActive) {
    writeAllRaw(4095);
  } else {
    restoreSavedLevels();
  }
}

void LedController::setInvert(bool invert) {
  _invertOutput = invert;
  if (_lampTestActive) {
    writeAllRaw(4095);
  } else if (!_blinking && !_chaseActive) {
    restoreSavedLevels();
  }
}

void LedController::update() {
  uint32_t now = millis();

  if (_blinking) {
    uint16_t currentDuration = _blinkLedState ? _blinkOnMs : _blinkOffMs;
    if (now - _lastBlinkToggleMs >= currentDuration) {
      _lastBlinkToggleMs = now;

      if (_blinkLedState) {
        _blinkLedState = false;
        writeAllRaw(0);
        _blinkFlashesRemaining--;
        if (_blinkFlashesRemaining == 0) {
          _blinking = false;
          if (_lampTestActive) {
            writeAllRaw(4095);
          } else {
            restoreSavedLevels();
          }
        }
      } else {
        _blinkLedState = true;
        writeAllRaw(4095);
      }
    }
    return;
  }

  if (_chaseActive) {
    if (now - _lastChaseStepMs >= _chaseStepMs) {
      _lastChaseStepMs = now;

      // Turn off previous channel
      writeDriverPin(_chaseIndex / PCA9685_CHANNELS_PER_IC,
                     _chaseIndex % PCA9685_CHANNELS_PER_IC,
                     0);

      _chaseIndex++;
      if (_chaseIndex >= TOTAL_PWM_CHANNELS) {
        _chaseActive = false;
        restoreSavedLevels();
        Console::success("LED Chase sweep complete (48/48 channels).");
        displayCtrl.showStatus("LED CHASE DONE  ", "PRESS ANY KEY...");
        return;
      }

      size_t drvIdx = _chaseIndex / PCA9685_CHANNELS_PER_IC;
      uint8_t localCh = _chaseIndex % PCA9685_CHANNELS_PER_IC;
      writeDriverPin(drvIdx, localCh, 4095);
      displayCtrl.showLedChase(DRIVER_ADDRESSES[drvIdx], localCh, _chaseIndex);
    }
  }
}
