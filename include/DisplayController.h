#pragma once

#include "Config.h"
#include <LiquidCrystal.h>

class DisplayController {
public:
  DisplayController();

  void begin();
  void showInitSummary(bool keypadOk, size_t onlinePwmDrivers);
  void showStatus(const char* line1, const char* line2);
  void showKeypadEvent(bool pressed, uint8_t btnNum, uint8_t row, uint8_t col,
                       uint8_t pcaAddr, uint8_t pcaLed, uint8_t globalCh);
  void showLedChase(uint8_t pcaAddr, uint8_t localCh, uint8_t globalCh);
  void runSelfTest();
  void clear();

private:
  LiquidCrystal _lcd;
  void writeLine(uint8_t row, const char* text);
};

extern DisplayController displayCtrl;
