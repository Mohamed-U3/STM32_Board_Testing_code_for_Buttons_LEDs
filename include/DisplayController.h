#pragma once

#include "Config.h"

#ifdef USE_PARALLEL_LCD
#include <LiquidCrystal.h>
#endif

class DisplayController {
public:
  DisplayController();

  void begin();
  void showSplash();
  void showStatus(const char* line1, const char* line2);
  void showAmmo(const char* ammoName);
  void showKeypadEvent(bool pressed, uint8_t row, uint8_t col);
  void clear();

  bool isEnabled() const {
#ifdef USE_PARALLEL_LCD
    return true;
#else
    return false;
#endif
  }

private:
#ifdef USE_PARALLEL_LCD
  LiquidCrystal _lcd;
#endif
};

extern DisplayController displayCtrl;
