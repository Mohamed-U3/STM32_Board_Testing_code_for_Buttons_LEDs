/**
 * @file InputManager.cpp
 * @brief Implementation of GPIO switch debouncing, pull-resistor auto-diagnosis,
 *        AFIO JTAG pin remapping, and 5-position rotary ammunition selection.
 */
#include "InputManager.h"
#include "Console.h"
#include "LedController.h"

InputManager inputMgr;

/// Table of all 20 direct GPIO pushbuttons, toggle switches, and external grip switches
static ButtonInput s_buttons[] = {
  // Left Wing Buttons (Sight video adjustments)
  { PIN_CONTRAST_P,   "PB13", "BTN 1",  "Left Wing",      "CONTRAST_P",    HIGH, HIGH, HIGH, 0 },
  { PIN_CONTRAST_N,   "PB14", "BTN 2",  "Left Wing",      "CONTRAST_N",    HIGH, HIGH, HIGH, 0 },
  { PIN_BRIGHTNESS_P, "PB15", "BTN 3",  "Left Wing",      "BRIGHTNESS_P",  HIGH, HIGH, HIGH, 0 },
  { PIN_BRIGHTNESS_N, "PA8",  "BTN 4",  "Left Wing",      "BRIGHTNESS_N",  HIGH, HIGH, HIGH, 0 },
  { PIN_EXPOSURE_P,   "PA11", "BTN 5",  "Left Wing",      "EXPOSURE_P",    HIGH, HIGH, HIGH, 0 },
  { PIN_EXPOSURE_N,   "PA12", "BTN 6",  "Left Wing",      "EXPOSURE_N",    HIGH, HIGH, HIGH, 0 },
  { PIN_COLOR,        "PA15", "BTN 7",  "Left Wing",      "COLOR",         HIGH, HIGH, HIGH, 0 },
  { PIN_AUTO,         "PB3",  "BTN 8",  "Left Wing",      "AUTO",          HIGH, HIGH, HIGH, 0 },

  // Camera Focus Buttons
  { PIN_FOCUS_P,      "PB11", "BTN 9",  "Camera Focus",   "FOCUS_P",       HIGH, HIGH, HIGH, 0 },
  { PIN_AUTO_FOCUS,   "PB10", "BTN 10", "Camera Focus",   "AUTO_FOCUS",    HIGH, HIGH, HIGH, 0 },
  { PIN_FOCUS_N,      "PB1",  "BTN 11", "Camera Focus",   "FOCUS_N",       HIGH, HIGH, HIGH, 0 },

  // Combat & General Switches
  { PIN_BATTLE_RANGE, "PA6",  "BTN 12", "General",        "BATTLE_RANGE",  HIGH, HIGH, HIGH, 0 },
  { PIN_LAMP_TEST,    "PA7",  "BTN 13", "General",        "LAMP_TEST",     HIGH, HIGH, HIGH, 0 },

  // Toggle Switches
  { PIN_ZOOM_X3,      "PB0",  "BTN 14", "Toggle 3 Zoom",  "X3_ZOOM",       HIGH, HIGH, HIGH, 0 },
  { PIN_THERMAL,      "PA5",  "BTN 15", "Toggle 2 Therm", "THERMAL_PIN",   HIGH, HIGH, HIGH, 0 },
  { PIN_LRF_2ND_ECHO, "PA4",  "BTN 16", "Toggle 1 LRF",   "LRF_2ND_ECHO",  HIGH, HIGH, HIGH, 0 },
  { PIN_LRF_OFF,      "PA3",  "BTN 17", "Toggle 1 LRF",   "LRF_OFF",       HIGH, HIGH, HIGH, 0 },
  { PIN_ZOOM_X16,     "PA2",  "BTN 18", "Toggle 3 Zoom",  "X16_ZOOM",      HIGH, HIGH, HIGH, 0 },

  // External Grip / Trigger Switches
  { PIN_LASER_FIRE,   "PA1",  "SW_1IN", "External Grip",  "Laser_fire_pin",HIGH, HIGH, HIGH, 0 },
  { PIN_ENCODER_SW,   "PA0",  "SW_2IN", "External Grip",  "Encoder_pin",   HIGH, HIGH, HIGH, 0 }
};

/// Table of the 5 rotary ammunition selector contacts (`RW 1..RW 5`)
static const RotaryPosition s_rotaryPins[] = {
  { PIN_ROTARY_COAX,     "PB12", "RW 1", "COAXIAL_GUN"   },
  { PIN_ROTARY_HEP,      "PB4",  "RW 2", "HEP"           },
  { PIN_ROTARY_SABOT,    "PB5",  "RW 3", "SABOT"         },
  { PIN_ROTARY_HEAT,     "PB8",  "RW 4", "HEAT"          },
  { PIN_ROTARY_HIGH_EXP, "PB9",  "RW 5", "HIGH_EXPOSURE" }
};

/// Number of entries in `s_buttons` (`20`)
constexpr size_t NUM_BUTTONS = sizeof(s_buttons) / sizeof(s_buttons[0]);
/// Number of entries in `s_rotaryPins` (`5`)
constexpr size_t NUM_ROTARY_POS = sizeof(s_rotaryPins) / sizeof(s_rotaryPins[0]);

InputManager::InputManager()
    : _rotaryActiveLevel(LOW),
      _currentRotaryIndex(-1),
      _candidateRotaryIndex(-1),
      _rotaryDebounceMs(0) {}

void InputManager::remapJtagPins() {
  // On STM32F103, PA15, PB3, PB4 default to JTAG functions (JTDI, JTDO, JNTRST).
  // Disabling JTAG while keeping SWD (SWCLK/SWDIO on PA13/PA14) frees them as GPIOs.
#if defined(AFIO_MAPR_SWJ_CFG_JTAGDISABLE)
  __HAL_RCC_AFIO_CLK_ENABLE();
  __HAL_AFIO_REMAP_SWJ_NOJTAG();
#endif
}

void InputManager::begin() {
  remapJtagPins();
  initButtons();
  initRotarySwitch();
}

void InputManager::initButtons() {
  uint32_t now = millis();
  for (size_t i = 0; i < NUM_BUTTONS; i++) {
    pinMode(s_buttons[i].pin, INPUT_PULLUP);
    delayMicroseconds(50);
    uint8_t state = digitalRead(s_buttons[i].pin);
    s_buttons[i].idleState = state;
    s_buttons[i].lastStableState = state;
    s_buttons[i].lastRawState = state;
    s_buttons[i].lastDebounceMs = now;
  }
}

void InputManager::initRotarySwitch() {
  uint8_t highCount = 0;
  uint8_t lowCount = 0;

  for (size_t i = 0; i < NUM_ROTARY_POS; i++) {
    pinMode(s_rotaryPins[i].pin, INPUT_PULLUP);
    delayMicroseconds(100);
    if (digitalRead(s_rotaryPins[i].pin) == HIGH) highCount++;
    else lowCount++;
  }

  // Active level: in a 1-of-5 rotary switch with pull-ups, 4 pins are HIGH and 1 is LOW.
  uint8_t idleLevel = (highCount >= lowCount) ? HIGH : LOW;
  _rotaryActiveLevel = (idleLevel == HIGH) ? LOW : HIGH;

  _currentRotaryIndex = readRawRotaryIndex();
  _candidateRotaryIndex = _currentRotaryIndex;
  _rotaryDebounceMs = millis();
}

int8_t InputManager::readRawRotaryIndex() {
  for (size_t i = 0; i < NUM_ROTARY_POS; i++) {
    if (digitalRead(s_rotaryPins[i].pin) == _rotaryActiveLevel) {
      return (int8_t)i;
    }
  }
  return -1; // Between detents
}

const char* InputManager::getActiveAmmoName() const {
  if (_currentRotaryIndex >= 0 && (size_t)_currentRotaryIndex < NUM_ROTARY_POS) {
    return s_rotaryPins[_currentRotaryIndex].functionName;
  }
  return "TRANSIT / NONE";
}

size_t InputManager::getButtonCount() const { return NUM_BUTTONS; }
size_t InputManager::getRotaryPosCount() const { return NUM_ROTARY_POS; }
const ButtonInput& InputManager::getButton(size_t index) const { return s_buttons[index]; }
const RotaryPosition& InputManager::getRotaryPos(size_t index) const { return s_rotaryPins[index]; }

void InputManager::diagnosePullResistors() {
  remapJtagPins();

  Console::printlnColor(CLR_CYAN, "\r\n================ GPIO BUTTON PULL DIAGNOSTIC REPORT ================");
  Console::printlnColor(CLR_BLUE, "PIN   | LABEL  | FUNCTION         | ELECTRICAL PULL STATUS");
  Console::printlnColor(CLR_BLUE, "------+--------+------------------+----------------------------------");

  for (size_t i = 0; i < NUM_BUTTONS; i++) {
    pinMode(s_buttons[i].pin, INPUT_PULLUP);
    delayMicroseconds(200);
    uint8_t readPU = digitalRead(s_buttons[i].pin);

    pinMode(s_buttons[i].pin, INPUT_PULLDOWN);
    delayMicroseconds(200);
    uint8_t readPD = digitalRead(s_buttons[i].pin);

    pinMode(s_buttons[i].pin, INPUT);
    delayMicroseconds(300);
    uint8_t raw = digitalRead(s_buttons[i].pin);

    if (readPU == HIGH && readPD == HIGH) {
      Console::printfColor(CLR_GREEN, "%-5s | %-6s | %-16s | EXT PULL-UP   (Idle: HIGH -> Active: LOW)\r\n",
                           s_buttons[i].pinName, s_buttons[i].label, s_buttons[i].functionName);
      s_buttons[i].idleState = HIGH;
      pinMode(s_buttons[i].pin, INPUT);
    } else if (readPU == LOW && readPD == LOW) {
      Console::printfColor(CLR_YELLOW, "%-5s | %-6s | %-16s | EXT PULL-DOWN (Idle: LOW  -> Active: HIGH)\r\n",
                           s_buttons[i].pinName, s_buttons[i].label, s_buttons[i].functionName);
      s_buttons[i].idleState = LOW;
      pinMode(s_buttons[i].pin, INPUT);
    } else {
      pinMode(s_buttons[i].pin, INPUT_PULLUP);
      s_buttons[i].idleState = HIGH;
      Console::printfColor(CLR_MAGENTA, "%-5s | %-6s | %-16s | FLOATING -> Enabled MCU Internal PULL-UP\r\n",
                           s_buttons[i].pinName, s_buttons[i].label, s_buttons[i].functionName);
    }

    s_buttons[i].lastStableState = s_buttons[i].idleState;
    s_buttons[i].lastRawState = s_buttons[i].idleState;
    s_buttons[i].lastDebounceMs = millis();
  }

  Console::printlnColor(CLR_CYAN, "\r\n================ ROTARY AMMO SWITCH REPORT =========================");
  for (size_t i = 0; i < NUM_ROTARY_POS; i++) {
    uint8_t state = digitalRead(s_rotaryPins[i].pin);
    bool isSelected = (state == _rotaryActiveLevel);

    Console::printfColor(
        isSelected ? CLR_GREEN : CLR_CYAN,
        "%-5s | %-6s | %-16s | Level: %-4s | %s\r\n",
        s_rotaryPins[i].pinName, s_rotaryPins[i].label, s_rotaryPins[i].functionName,
        (state == HIGH) ? "HIGH" : "LOW",
        isSelected ? "<-- ACTIVE AMMO DETENT" : "Inactive");
  }
  Console::printlnColor(CLR_CYAN, "====================================================================\r\n");
}

void InputManager::update() {
  uint32_t now = millis();

  // 1. Poll Pushbuttons & Toggles
  for (size_t i = 0; i < NUM_BUTTONS; i++) {
    uint8_t rawState = digitalRead(s_buttons[i].pin);

    if (rawState != s_buttons[i].lastRawState) {
      s_buttons[i].lastRawState = rawState;
      s_buttons[i].lastDebounceMs = now;
    }

    if ((now - s_buttons[i].lastDebounceMs) >= BUTTON_DEBOUNCE_MS) {
      if (rawState != s_buttons[i].lastStableState) {
        s_buttons[i].lastStableState = rawState;

        bool isPressed = (rawState != s_buttons[i].idleState);

        if (isPressed) {
          Console::printfColor(
              CLR_GREEN,
              "[PRESSED]  %-6s (%-4s) | %-12s | Function: %-15s\r\n",
              s_buttons[i].label, s_buttons[i].pinName,
              s_buttons[i].category, s_buttons[i].functionName);

          // Integrated FCS Logic: LAMP_TEST activates PCA9685 lamp test mode
          if (s_buttons[i].pin == PIN_LAMP_TEST) {
            ledCtrl.setLampTest(true);
            Console::warn("LAMP TEST ACTIVE (All indicators forced ON)");
          } else {
            // Give short feedback blink on PCA9685 LEDs
            ledCtrl.startBlink(1, 60, 60);
          }
        } else {
          Console::printfColor(
              CLR_YELLOW,
              "[RELEASED] %-6s (%-4s) | %-12s | Function: %-15s (Returned to Idle)\r\n",
              s_buttons[i].label, s_buttons[i].pinName,
              s_buttons[i].category, s_buttons[i].functionName);

          if (s_buttons[i].pin == PIN_LAMP_TEST) {
            ledCtrl.setLampTest(false);
            Console::info("LAMP TEST RELEASED (Normal indicator mode)");
          }
        }
      }
    }
  }

  // 2. Poll 5-Position Rotary Switch
  int8_t rawRotary = readRawRotaryIndex();

  if (rawRotary != _candidateRotaryIndex) {
    _candidateRotaryIndex = rawRotary;
    _rotaryDebounceMs = now;
  }

  if ((now - _rotaryDebounceMs) >= ROTARY_DEBOUNCE_MS) {
    if (rawRotary != -1 && rawRotary != _currentRotaryIndex) {
      _currentRotaryIndex = rawRotary;

      Console::printfColor(
          CLR_GREEN,
          "[ROTARY]   Position #%d (%s) Selected: %-15s\r\n",
          _currentRotaryIndex + 1,
          s_rotaryPins[_currentRotaryIndex].pinName,
          s_rotaryPins[_currentRotaryIndex].functionName);

      // Brief double-flash on LEDs when ammunition selector changes
      ledCtrl.startBlink(2, 80, 80);
    }
  }
}
