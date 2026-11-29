/**
 * @file DisplayController.cpp
 * @brief Implementation of 16x2 HD44780 parallel LCD rendering helpers.
 */
#include "DisplayController.h"
#include "Console.h"
#include "LedController.h"
#include <stdio.h>

DisplayController displayCtrl;

DisplayController::DisplayController()
    : _lcd(PIN_LCD_RS, PIN_LCD_EN, PIN_LCD_D4, PIN_LCD_D5, PIN_LCD_D6, PIN_LCD_D7) {}

void DisplayController::writeLine(uint8_t row, const char* text) {
  if (row >= LCD_ROWS) return;
  char buf[LCD_COLS + 1];
  snprintf(buf, sizeof(buf), "%-16.16s", text ? text : "");
  _lcd.setCursor(0, row);
  _lcd.print(buf);
}

void DisplayController::begin() {
  // RW pin is wired to PA1; drive LOW for write-only HD44780 operation
  pinMode(PIN_LCD_RW, OUTPUT);
  digitalWrite(PIN_LCD_RW, LOW);

  _lcd.begin(LCD_COLS, LCD_ROWS);
  _lcd.clear();
  writeLine(0, "DATA ENTRY TEST");
  writeLine(1, "LCD 16x2 READY");
  Console::success("Parallel 16x2 LCD initialized (RS=PA2, RW=PA1, EN=PA3, D4-D7=PA4-PA7).");
}

void DisplayController::showInitSummary(bool keypadOk, size_t onlinePwmDrivers) {
  char line1[LCD_COLS + 1];
  snprintf(line1, sizeof(line1), "KP:%s PCA:%u/%u",
           keypadOk ? "OK " : "ERR",
           (unsigned)onlinePwmDrivers,
           (unsigned)LedController::NUM_DRIVERS);

  const char* line2 = (keypadOk && onlinePwmDrivers == LedController::NUM_DRIVERS)
                          ? "PRESS ANY KEY..."
                          : "CHECK SERIAL1!";
  showStatus(line1, line2);
}

void DisplayController::showStatus(const char* line1, const char* line2) {
  writeLine(0, line1);
  writeLine(1, line2);
}

void DisplayController::showKeypadEvent(bool pressed, uint8_t btnNum, uint8_t row, uint8_t col,
                                        uint8_t pcaAddr, uint8_t pcaLed, uint8_t globalCh) {
  char line1[LCD_COLS + 1];
  char line2[LCD_COLS + 1];

  snprintf(line1, sizeof(line1), "%s BTN%02u R%u C%u",
           pressed ? "PRS" : "RLS", btnNum, row, col);
  snprintf(line2, sizeof(line2), "0x%02X LED%02u CH:%02u",
           pcaAddr, pcaLed, globalCh);

  showStatus(line1, line2);
}

void DisplayController::showLedChase(uint8_t pcaAddr, uint8_t localCh, uint8_t globalCh) {
  char line2[LCD_COLS + 1];
  snprintf(line2, sizeof(line2), "0x%02X LED%02u CH:%02u", pcaAddr, localCh, globalCh);
  showStatus("LED CHASE TEST", line2);
}

void DisplayController::runSelfTest() {
  showStatus("0123456789ABCDEF", "LCD 16x2 TEST OK");
  Console::success("LCD self-test pattern written to 16x2 display.");
}

void DisplayController::clear() {
  _lcd.clear();
}
