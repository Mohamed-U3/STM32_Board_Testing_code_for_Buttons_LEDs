#include <Arduino.h>
#include <Wire.h>
#include "Config.h"
#include "Console.h"
#include "LedController.h"
#include "InputManager.h"
#include "KeypadController.h"
#include "DisplayController.h"

static uint32_t s_lastHeartbeatMs = 0;
static bool s_heartbeatState = false;

void setup() {
  // 1. Initialize Onboard LED
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH); // Off initially (active LOW on Blue Pill)

  // 2. Initialize Serial Console & Display Startup Banner
  Console::init(DEBUG_BAUD_RATE);
  Console::printBanner();

  // 3. Initialize I2C Bus (PB6 SCL, PB7 SDA on STM32F1)
  Wire.begin();
  Console::info("I2C Bus initialized on PB6 (SCL) / PB7 (SDA).");

  // 4. Initialize Subsystems
  ledCtrl.begin();
  inputMgr.begin();
  keypadCtrl.begin();
  displayCtrl.begin();

  // 5. Run Initial Switch Pull-Resistor Diagnostic Report
  inputMgr.diagnosePullResistors();

  // 6. Power-On Self-Test (POST) Flash Sequence
  Console::info("Running Power-On Indicator Test (POST)...");
  ledCtrl.startBlink(2, 100, 100);

  Console::success("System initialized. FCS Gunner Console ready.\r\n");
}

void loop() {
  uint32_t now = millis();

  // 1. Interactive Serial Command CLI (type 'help' in serial terminal)
  Console::pollCommands();

  // 2. Process Hardware Inputs (20 switches + 5-position rotary ammo selector)
  inputMgr.update();

  // 3. Process TCA8418 Matrix Keypad Events
  keypadCtrl.update();

  // 4. Update Non-Blocking LED Animations & Blinks
  ledCtrl.update();

  // 5. Onboard Heartbeat LED (1 Hz toggle on PC13)
  if (now - s_lastHeartbeatMs >= 500) {
    s_lastHeartbeatMs = now;
    s_heartbeatState = !s_heartbeatState;
    digitalWrite(LED_BUILTIN, s_heartbeatState ? LOW : HIGH);
  }
}
