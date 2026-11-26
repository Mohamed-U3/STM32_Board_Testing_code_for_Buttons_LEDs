#pragma once

#include "Config.h"
#include <Adafruit_TCA8418.h>

class KeypadController {
public:
  KeypadController();

  bool begin();
  void update();

  bool isOnline() const { return _online; }

private:
  Adafruit_TCA8418 _keypad;
  bool _online;
};

extern KeypadController keypadCtrl;
