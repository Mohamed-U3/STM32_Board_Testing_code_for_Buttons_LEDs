/**
 * @file Console.cpp
 * @brief Implementation of the ANSI-colored Serial1 logger, I2C bus scanner,
 *        and non-blocking interactive Gunner Console CLI.
 */
#include "Console.h"
#include "LedController.h"
#include "InputManager.h"
#include "KeypadController.h"
#include <Wire.h>
#include <string.h>

static char s_cmdBuffer[64];  ///< Line-editing receive buffer for Serial1 CLI
static size_t s_cmdLen = 0;   ///< Current length of buffered CLI command

void Console::init(uint32_t baud) {
  DEBUG_SERIAL.begin(baud);
  delay(100);
}

void Console::print(const char* text) {
  DEBUG_SERIAL.print(text);
}

void Console::println(const char* text) {
  DEBUG_SERIAL.println(text);
}

void Console::printColor(const char* color, const char* text) {
  DEBUG_SERIAL.print(color);
  DEBUG_SERIAL.print(text);
  DEBUG_SERIAL.print(CLR_RESET);
}

void Console::printlnColor(const char* color, const char* text) {
  DEBUG_SERIAL.print(color);
  DEBUG_SERIAL.println(text);
  DEBUG_SERIAL.print(CLR_RESET);
}

void Console::printf(const char* format, ...) {
  char buffer[160];
  va_list args;
  va_start(args, format);
  vsnprintf(buffer, sizeof(buffer), format, args);
  va_end(args);
  DEBUG_SERIAL.print(buffer);
}

void Console::printfColor(const char* color, const char* format, ...) {
  char buffer[160];
  va_list args;
  va_start(args, format);
  vsnprintf(buffer, sizeof(buffer), format, args);
  va_end(args);

  DEBUG_SERIAL.print(color);
  DEBUG_SERIAL.print(buffer);
  DEBUG_SERIAL.print(CLR_RESET);
}

void Console::info(const char* format, ...) {
  char buffer[160];
  va_list args;
  va_start(args, format);
  vsnprintf(buffer, sizeof(buffer), format, args);
  va_end(args);

  DEBUG_SERIAL.print(CLR_CYAN "[INFO] " CLR_RESET);
  DEBUG_SERIAL.println(buffer);
}

void Console::success(const char* format, ...) {
  char buffer[160];
  va_list args;
  va_start(args, format);
  vsnprintf(buffer, sizeof(buffer), format, args);
  va_end(args);

  DEBUG_SERIAL.print(CLR_GREEN "[OK]   " CLR_RESET);
  DEBUG_SERIAL.println(buffer);
}

void Console::warn(const char* format, ...) {
  char buffer[160];
  va_list args;
  va_start(args, format);
  vsnprintf(buffer, sizeof(buffer), format, args);
  va_end(args);

  DEBUG_SERIAL.print(CLR_YELLOW "[WARN] " CLR_RESET);
  DEBUG_SERIAL.println(buffer);
}

void Console::error(const char* format, ...) {
  char buffer[160];
  va_list args;
  va_start(args, format);
  vsnprintf(buffer, sizeof(buffer), format, args);
  va_end(args);

  DEBUG_SERIAL.print(CLR_RED "[ERR]  " CLR_RESET);
  DEBUG_SERIAL.println(buffer);
}

void Console::printBanner() {
  DEBUG_SERIAL.print("\033[2J\033[H"); // Clear terminal screen
  printlnColor(CLR_CYAN,  "============================================================");
  printlnColor(CLR_BOLD CLR_GREEN, "   ARMORED FIGHTING VEHICLE - FIRE CONTROL SYSTEM (FCS)     ");
  printlnColor(CLR_BOLD CLR_GREEN, "              GUNNER CONSOLE FIRMWARE V2.1                 ");
  printlnColor(CLR_CYAN,  "============================================================");
  printfColor(CLR_WHITE, "  Architecture : STM32F103 (Blue Pill) @ 72 MHz\r\n");
  printfColor(CLR_WHITE, "  Console Port : Serial1 (PA9 TX / PA10 RX) @ %u baud\r\n", DEBUG_BAUD_RATE);
  printfColor(CLR_WHITE, "  Peripherals  : 3x PCA9685 (48 LEDs), 1x TCA8418 Keypad\r\n");
  printlnColor(CLR_CYAN,  "------------------------------------------------------------");
  printlnColor(CLR_YELLOW, "Type 'help' in this console for interactive test commands.");
  printlnColor(CLR_CYAN,  "============================================================\r\n");
}

/** @brief Scan 7-bit I2C addresses `0x01..0x7E` on `Wire` and print recognized Gunner ICs. */
static void runI2CScan() {
  Console::printlnColor(CLR_CYAN, "\r\n--- I2C Bus Scan (0x01 - 0x7E) ---");
  uint8_t count = 0;

  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    uint8_t err = Wire.endTransmission();

    if (err == 0) {
      count++;
      const char* desc = "Unknown Device";
      if (addr == I2C_ADDR_TCA8418)      desc = "TCA8418 Keypad Matrix Controller";
      else if (addr == I2C_ADDR_PCA9685_1) desc = "PCA9685 #1 PWM LED Driver (CH 00-15)";
      else if (addr == I2C_ADDR_PCA9685_2) desc = "PCA9685 #2 PWM LED Driver (CH 16-31)";
      else if (addr == I2C_ADDR_PCA9685_3) desc = "PCA9685 #3 PWM LED Driver (CH 32-47)";
      else if (addr == I2C_ADDR_PCA9685_ALL) desc = "PCA9685 All-Call Broadcast Address";
      else if (addr == I2C_ADDR_LCD_BACKPACK) desc = "PCF8574 LCD I2C Backpack";

      Console::printfColor(CLR_GREEN, "  Found 0x%02X : %s\r\n", addr, desc);
    }
  }

  if (count == 0) {
    Console::printlnColor(CLR_RED, "  No I2C devices detected! Check SDA/SCL pull-ups.");
  } else {
    Console::printfColor(CLR_GREEN, "--- Total devices found: %u ---\r\n\r\n", count);
  }
}

void Console::pollCommands() {
  while (DEBUG_SERIAL.available() > 0) {
    char c = (char)DEBUG_SERIAL.read();

    if (c == '\r' || c == '\n') {
      if (s_cmdLen > 0) {
        s_cmdBuffer[s_cmdLen] = '\0';
        handleCommand(s_cmdBuffer);
        s_cmdLen = 0;
      }
    } else if (c == '\b' || c == 0x7F) { // Backspace
      if (s_cmdLen > 0) {
        s_cmdLen--;
        DEBUG_SERIAL.print("\b \b");
      }
    } else if (s_cmdLen < sizeof(s_cmdBuffer) - 1) {
      s_cmdBuffer[s_cmdLen++] = c;
      DEBUG_SERIAL.print(c); // Echo
    }
  }
}

void Console::handleCommand(char* cmd) {
  DEBUG_SERIAL.println();

  // Strip leading whitespace
  while (*cmd == ' ') cmd++;

  if (strcmp(cmd, "help") == 0) {
    printlnColor(CLR_CYAN, "Available Console Commands:");
    println("  scan        - Scan I2C bus for connected ICs");
    println("  diag        - Run pull resistor diagnosis on all switches");
    println("  leds on     - Turn all 48 PCA9685 LED channels ON");
    println("  leds off    - Turn all 48 PCA9685 LED channels OFF");
    println("  blink [N]   - Blink all LEDs N times (default 2)");
    println("  lamp        - Toggle Lamp Test (BIT) mode");
    println("  status      - Display system operational status");
    println("  clear       - Clear screen and reprint banner");
  } else if (strcmp(cmd, "scan") == 0) {
    runI2CScan();
  } else if (strcmp(cmd, "diag") == 0) {
    inputMgr.diagnosePullResistors();
  } else if (strcmp(cmd, "leds on") == 0) {
    ledCtrl.allOn();
    success("All PCA9685 LED channels set to 100%%");
  } else if (strcmp(cmd, "leds off") == 0) {
    ledCtrl.allOff();
    success("All PCA9685 LED channels set to 0%%");
  } else if (strncmp(cmd, "blink", 5) == 0) {
    uint8_t count = 2;
    if (cmd[5] == ' ') count = (uint8_t)atoi(&cmd[6]);
    if (count == 0) count = 2;
    ledCtrl.startBlink(count);
    info("Blinking all LEDs %u times...", count);
  } else if (strcmp(cmd, "lamp") == 0) {
    bool newState = !ledCtrl.isLampTestActive();
    ledCtrl.setLampTest(newState);
    if (newState) {
      warn("LAMP TEST ACTIVE (All indicators forced ON)");
    } else {
      info("LAMP TEST DEACTIVATED");
    }
  } else if (strcmp(cmd, "status") == 0) {
    printlnColor(CLR_CYAN, "\r\n--- Gunner Console Status ---");
    printfColor(CLR_WHITE, "  Selected Ammunition : %s\r\n", inputMgr.getActiveAmmoName());
    printfColor(CLR_WHITE, "  PCA9685 Drivers     : %u of %u online\r\n", 
                ledCtrl.getOnlineDriverCount(), LedController::NUM_DRIVERS);
    printfColor(CLR_WHITE, "  TCA8418 Keypad      : %s\r\n", 
                keypadCtrl.isOnline() ? "ONLINE" : "OFFLINE / NOT DETECTED");
    printfColor(CLR_WHITE, "  Lamp Test (BIT)     : %s\r\n", 
                ledCtrl.isLampTestActive() ? "ACTIVE" : "STANDBY");
    printlnColor(CLR_CYAN, "-----------------------------\r\n");
  } else if (strcmp(cmd, "clear") == 0) {
    printBanner();
  } else if (strlen(cmd) > 0) {
    printfColor(CLR_RED, "Unknown command '%s'. Type 'help' for commands.\r\n", cmd);
  }
}
