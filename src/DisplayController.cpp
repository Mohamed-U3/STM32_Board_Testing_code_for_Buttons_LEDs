/**
 * @file DisplayController.cpp
 * @brief Implementation (or no-op stubs) of the optional parallel 1602 LCD controller.
 */
#include "DisplayController.h"
#include "Console.h"

DisplayController displayCtrl;

#ifdef USE_PARALLEL_LCD
DisplayController::DisplayController()
    : _lcd(PIN_LCD_RS, PIN_LCD_EN, PIN_LCD_D4, PIN_LCD_D5, PIN_LCD_D6, PIN_LCD_D7) {}

void DisplayController::begin() {
  pinMode(PIN_LCD_RW, OUTPUT);
  digitalWrite(PIN_LCD_RW, LOW);

  _lcd.begin(16, 2);
  _lcd.clear();
  _lcd.setCursor(0, 0);
  _lcd.print("FCS CONSOLE V2.1");
  _lcd.setCursor(0, 1);
  _lcd.print("SYSTEM READY");
  Console::success("Parallel 1602 LCD initialized on PA1-PA7.");
}

void DisplayController::showSplash() {
  _lcd.clear();
  _lcd.setCursor(0, 0);
  _lcd.print("FCS GUNNER UNIT");
  _lcd.setCursor(0, 1);
  _lcd.print("STM32 BLUEPILL");
}

void DisplayController::showStatus(const char* line1, const char* line2) {
  _lcd.clear();
  _lcd.setCursor(0, 0);
  _lcd.print(line1);
  _lcd.setCursor(0, 1);
  _lcd.print(line2);
}

void DisplayController::showAmmo(const char* ammoName) {
  _lcd.setCursor(0, 0);
  _lcd.print("AMMO:           ");
  _lcd.setCursor(6, 0);
  _lcd.print(ammoName);
}

void DisplayController::showKeypadEvent(bool pressed, uint8_t row, uint8_t col) {
  _lcd.setCursor(0, 1);
  _lcd.print(pressed ? "KEY DN " : "KEY UP ");
  _lcd.print("R");
  _lcd.print(row);
  _lcd.print(" C");
  _lcd.print(col);
  _lcd.print("    ");
}

void DisplayController::clear() {
  _lcd.clear();
}

#else

// Stubs when parallel LCD is disabled (freeing PA1-PA7 for combat switches)
DisplayController::DisplayController() {}
void DisplayController::begin() {}
void DisplayController::showSplash() {}
void DisplayController::showStatus(const char*, const char*) {}
void DisplayController::showAmmo(const char*) {}
void DisplayController::showKeypadEvent(bool, uint8_t, uint8_t) {}
void DisplayController::clear() {}

#endif
