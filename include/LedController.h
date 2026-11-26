#pragma once

#include "Config.h"
#include <Adafruit_PWMServoDriver.h>

class LedController {
public:
  static constexpr size_t NUM_DRIVERS = PCA9685_NUM_DRIVERS;
  static constexpr uint8_t DRIVER_ADDRESSES[NUM_DRIVERS] = {
      I2C_ADDR_PCA9685_1,
      I2C_ADDR_PCA9685_2,
      I2C_ADDR_PCA9685_3
  };

  LedController();

  // Initializes all 3 PCA9685 ICs safely (non-blocking scan with retry limit)
  bool begin();

  // Update routine for non-blocking blinks and LED chase tests
  void update();

  // Maps keypad (row 0..7, col 0..4) to PCA9685 global channel, I2C addr, and local pin
  static bool mapButtonToLed(uint8_t row, uint8_t col,
                             uint8_t& globalChannel,
                             uint8_t& driverAddr,
                             uint8_t& localChannel);

  // Output controls
  void setChannel(uint8_t globalChannel, uint16_t value);
  void setDriverChannel(size_t driverIdx, uint8_t localChannel, uint16_t value);
  void setAll(uint16_t value);
  void allOn();
  void allOff();

  // Non-blocking blink & chase test animations
  void startBlink(uint8_t flashes = 2, uint16_t onMs = 120, uint16_t offMs = 120);
  void startChase(uint16_t stepMs = 80);
  void stopChase();
  bool isChasing() const { return _chaseActive; }

  // Lamp test mode (forces all LEDs ON without overwriting saved keypad states)
  void setLampTest(bool enabled);
  bool isLampTestActive() const { return _lampTestActive; }

  // Optional PWM polarity inversion (for common-anode vs active-high LED wiring)
  void setInvert(bool invert);
  bool isInverted() const { return _invertOutput; }

  bool isDriverOnline(size_t index) const {
    return (index < NUM_DRIVERS) ? _driverOnline[index] : false;
  }

  size_t getOnlineDriverCount() const;

private:
  Adafruit_PWMServoDriver _drivers[NUM_DRIVERS];
  bool _driverOnline[NUM_DRIVERS];
  bool _lampTestActive;
  bool _invertOutput;

  // Non-blocking blink state machine
  bool _blinking;
  uint8_t _blinkFlashesRemaining;
  bool _blinkLedState;
  uint32_t _lastBlinkToggleMs;
  uint16_t _blinkOnMs;
  uint16_t _blinkOffMs;

  // Non-blocking channel chase state machine
  bool _chaseActive;
  uint8_t _chaseIndex;
  uint16_t _chaseStepMs;
  uint32_t _lastChaseStepMs;

  uint16_t _savedChannelLevels[TOTAL_PWM_CHANNELS];

  void initSingleDriver(size_t index);
  void writeDriverPin(size_t driverIdx, uint8_t localChannel, uint16_t value);
  void writeAllRaw(uint16_t value);
  void restoreSavedLevels();
};

extern LedController ledCtrl;
