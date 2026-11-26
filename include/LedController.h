#pragma once

#include "Config.h"
#include <Adafruit_PWMServoDriver.h>

class LedController {
public:
  static constexpr size_t NUM_DRIVERS = 3;
  static constexpr uint8_t DRIVER_ADDRESSES[NUM_DRIVERS] = {
      I2C_ADDR_PCA9685_1,
      I2C_ADDR_PCA9685_2,
      I2C_ADDR_PCA9685_3
  };

  LedController();

  // Initializes all 3 PCA9685 ICs safely (non-blocking scan with retry limit)
  bool begin();

  // Update routine for non-blocking animations/blinking
  void update();

  // Output controls
  void setChannel(uint8_t globalChannel, uint16_t value);
  void setAll(uint16_t value);
  void allOn();
  void allOff();

  // Non-blocking blink
  void startBlink(uint8_t flashes = 2, uint16_t onMs = 120, uint16_t offMs = 120);

  // Lamp test mode (forces all LEDs ON)
  void setLampTest(bool enabled);
  bool isLampTestActive() const { return _lampTestActive; }

  bool isDriverOnline(size_t index) const {
    return (index < NUM_DRIVERS) ? _driverOnline[index] : false;
  }

  size_t getOnlineDriverCount() const;

private:
  Adafruit_PWMServoDriver _drivers[NUM_DRIVERS];
  bool _driverOnline[NUM_DRIVERS];
  bool _lampTestActive;

  // Non-blocking blink state machine
  bool _blinking;
  uint8_t _blinkFlashesRemaining;
  bool _blinkLedState;
  uint32_t _lastBlinkToggleMs;
  uint16_t _blinkOnMs;
  uint16_t _blinkOffMs;
  uint16_t _savedChannelLevels[TOTAL_PWM_CHANNELS];

  void initSingleDriver(size_t index);
};

extern LedController ledCtrl;
