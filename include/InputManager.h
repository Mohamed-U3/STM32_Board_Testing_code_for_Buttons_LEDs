#pragma once

#include "Config.h"

struct ButtonInput {
  uint32_t pin;
  const char* pinName;
  const char* label;
  const char* category;
  const char* functionName;
  uint8_t idleState;
  uint8_t lastStableState;
  uint8_t lastRawState;
  uint32_t lastDebounceMs;
};

struct RotaryPosition {
  uint32_t pin;
  const char* pinName;
  const char* label;
  const char* functionName;
};

class InputManager {
public:
  InputManager();

  void begin();
  void update();

  // Runs full pull-up/pull-down auto-diagnosis and prints formatted report
  void diagnosePullResistors();

  // Query states
  int8_t getActiveRotaryIndex() const { return _currentRotaryIndex; }
  const char* getActiveAmmoName() const;
  bool isRotaryActiveHigh() const { return _rotaryActiveLevel == HIGH; }

  size_t getButtonCount() const;
  size_t getRotaryPosCount() const;
  const ButtonInput& getButton(size_t index) const;
  const RotaryPosition& getRotaryPos(size_t index) const;

private:
  void remapJtagPins();
  void initButtons();
  void initRotarySwitch();
  int8_t readRawRotaryIndex();

  uint8_t _rotaryActiveLevel;
  int8_t  _currentRotaryIndex;
  int8_t  _candidateRotaryIndex;
  uint32_t _rotaryDebounceMs;
};

extern InputManager inputMgr;
