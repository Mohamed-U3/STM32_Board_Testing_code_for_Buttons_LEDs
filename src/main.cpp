#include <Arduino.h>
#include <Wire.h>
#include "Config.h"
#include "Console.h"
#include "LedController.h"
#include "KeypadController.h"
#include "DisplayController.h"

static uint32_t s_lastHeartbeatMs = 0;
static bool s_heartbeatState = false;

void setup() {
  // 1. Initialize Onboard LED (PC13, active LOW on Blue Pill)
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);

  // 2. Initialize Serial Console & Display Startup Banner
  Console::init(DEBUG_BAUD_RATE);
  Console::printBanner();

  // 3. Initialize Parallel 16x2 LCD (PA1-PA7)
  displayCtrl.begin();

  // 4. Initialize I2C Bus (PB6 SCL / PB7 SDA on STM32F103) at Fast Mode (400 kHz)
  Wire.begin();
  Wire.setClock(I2C_CLOCK_HZ);
  Console::info("I2C Bus initialized on PB6 (SCL) / PB7 (SDA) @ %lu kHz.",
                (unsigned long)(I2C_CLOCK_HZ / 1000UL));
  Console::scanI2C();

  // 5. Initialize Subsystems (3x PCA9685PW + 1x IS31IO7326)
  ledCtrl.begin();
  keypadCtrl.begin();
  displayCtrl.showInitSummary(keypadCtrl.isOnline(), ledCtrl.getOnlineDriverCount());

  // 6. Power-On Self-Test (POST) Flash Sequence
  Console::info("Running Power-On Indicator Test (POST)...");
  ledCtrl.startBlink(2, 100, 100);

  Console::success("System initialized. Data Entry Panel Test ready.\r\n");
}

void loop() {
  uint32_t now = millis();

  // 1. Interactive Serial Command CLI (type 'help' in serial terminal)
  Console::pollCommands();

  // 2. Poll IS31IO7326 8x5 Matrix Keypad Events
  keypadCtrl.update();

  // 3. Update Non-Blocking LED Animations (POST blink / chase)
  ledCtrl.update();

  // 4. Onboard Heartbeat LED (1 Hz toggle on PC13)
  if (now - s_lastHeartbeatMs >= 500) {
    s_lastHeartbeatMs = now;
    s_heartbeatState = !s_heartbeatState;
    digitalWrite(LED_BUILTIN, s_heartbeatState ? LOW : HIGH);
  }
}
