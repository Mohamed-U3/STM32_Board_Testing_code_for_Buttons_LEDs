/**
 * @file main.cpp
 * @brief Application entry points (`setup()` and `loop()`) for the FCS Gunner
 *        Console STM32F103 Blue Pill firmware (V2.1).
 *
 * @defgroup app Application Entry Point
 * @brief Boot initialization sequence and non-blocking main scheduler loop.
 * @{
 */
#include <Arduino.h>
#include <Wire.h>
#include "Config.h"
#include "Console.h"
#include "LedController.h"
#include "InputManager.h"
#include "KeypadController.h"
#include "DisplayController.h"

static uint32_t s_lastHeartbeatMs = 0;  ///< Timestamp of last PC13 heartbeat toggle
static bool s_heartbeatState = false;   ///< Current logical state of onboard heartbeat LED

/**
 * @brief Arduino startup entry point.
 *
 * Initializes `PC13` heartbeat LED, `Serial1` (`9600` baud), `I2C1` (`PB6`/`PB7`),
 * the 3x `PCA9685PW` LED drivers, `InputManager` (JTAG remap + 20 switches +
 * 5-pos rotary ammo selector), `TCA8418` keypad, optional LCD, runs the startup
 * pull-resistor diagnostic report, and triggers a 2-flash POST sequence.
 */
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

/**
 * @brief Non-blocking Arduino main scheduler loop.
 *
 * Services the `Serial1` CLI, polls the 20 GPIO switches and 5-position rotary
 * ammunition selector, processes `TCA8418` matrix keypad events, updates
 * non-blocking `LedController` blinks, and toggles `PC13` at 1 Hz.
 */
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
/** @} */
