/**
 * @file Console.cpp
 * @brief Implementation of the ANSI-colored Serial1 logger, I2C bus scanner,
 *        and non-blocking interactive hardware test CLI.
 */
#include "Console.h"
#include "LedController.h"
#include "KeypadController.h"
#include "DisplayController.h"
#include <Wire.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char s_cmdBuffer[64];  ///< Line-editing receive buffer for Serial1 CLI
static size_t s_cmdLen = 0;   ///< Current length of buffered CLI input

/**
 * @brief Format and print a prefixed log line to `DEBUG_SERIAL`.
 * @param prefix ANSI-colored tag prefix (e.g., `[INFO] `).
 * @param format `printf` format string.
 * @param args   Variadic argument list.
 */
static void vprintLog(const char* prefix, const char* format, va_list args) {
  char buffer[160];
  vsnprintf(buffer, sizeof(buffer), format, args);
  DEBUG_SERIAL.print(prefix);
  DEBUG_SERIAL.println(buffer);
}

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
  va_list args;
  va_start(args, format);
  vprintLog(CLR_CYAN "[INFO] " CLR_RESET, format, args);
  va_end(args);
}

void Console::success(const char* format, ...) {
  va_list args;
  va_start(args, format);
  vprintLog(CLR_GREEN "[OK]   " CLR_RESET, format, args);
  va_end(args);
}

void Console::warn(const char* format, ...) {
  va_list args;
  va_start(args, format);
  vprintLog(CLR_YELLOW "[WARN] " CLR_RESET, format, args);
  va_end(args);
}

void Console::error(const char* format, ...) {
  va_list args;
  va_start(args, format);
  vprintLog(CLR_RED "[ERR]  " CLR_RESET, format, args);
  va_end(args);
}

void Console::printBanner() {
  DEBUG_SERIAL.print("\033[2J\033[H");
  printlnColor(CLR_CYAN,  "============================================================");
  printlnColor(CLR_BOLD CLR_GREEN, "     DATA ENTRY PANEL - HARDWARE BRING-UP & TEST SUITE      ");
  printlnColor(CLR_CYAN,  "============================================================");
  printfColor(CLR_WHITE, "  MCU         : STM32F103 (Blue Pill) @ 72 MHz\r\n");
  printfColor(CLR_WHITE, "  Console     : Serial1 (PA9 TX / PA10 RX) @ %u baud\r\n", DEBUG_BAUD_RATE);
  printfColor(CLR_WHITE, "  Display     : 16x2 Parallel LCD (PA1-PA7)\r\n");
  printfColor(CLR_WHITE, "  LED Drivers : 3x PCA9685PW (0x40, 0x41, 0x42)\r\n");
  printfColor(CLR_WHITE, "  Keypad IC   : 1x IS31IO7326 (%ux%u Matrix @ 0x%02X)\r\n",
              KEYPAD_ROWS, KEYPAD_COLS, I2C_ADDR_IS31IO7326);
  printlnColor(CLR_CYAN,  "------------------------------------------------------------");
  printlnColor(CLR_YELLOW, "Type 'help' in this console for interactive test commands.");
  printlnColor(CLR_CYAN,  "============================================================\r\n");
}

void Console::scanI2C() {
  printlnColor(CLR_CYAN, "\r\n--- I2C Bus Scan (0x01 - 0x7E) ---");
  uint8_t count = 0;

  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() != 0) continue;

    count++;
    const char* desc = "Unknown Device";
    if (addr == I2C_ADDR_IS31IO7326) {
      desc = "IS31IO7326 8x5 Keypad Controller (AD1=0, AD0=0)";
    } else if (addr > I2C_ADDR_IS31IO7326_MIN && addr <= I2C_ADDR_IS31IO7326_MAX) {
      desc = "IS31IO7326 Keypad Controller (Alternate AD1/AD0)";
    } else if (addr == I2C_ADDR_PCA9685_1) {
      desc = "PCA9685PW #1 PWM Driver (COL0-1, LED00-15)";
    } else if (addr == I2C_ADDR_PCA9685_2) {
      desc = "PCA9685PW #2 PWM Driver (COL2-3, LED00-15)";
    } else if (addr == I2C_ADDR_PCA9685_3) {
      desc = "PCA9685PW #3 PWM Driver (COL4,   LED00-07)";
    } else if (addr == I2C_ADDR_PCA9685_ALL) {
      desc = "PCA9685 All-Call Broadcast Address";
    }

    printfColor(CLR_GREEN, "  Found 0x%02X : %s\r\n", addr, desc);
  }

  if (count == 0) {
    printlnColor(CLR_RED, "  No I2C devices detected! Check PB6/PB7 pull-ups & power.");
  } else {
    printfColor(CLR_GREEN, "--- Total devices found: %u ---\r\n\r\n", count);
  }
}

/** @brief Print the interactive CLI command help table to `Serial1`. */
static void printHelp() {
  Console::printlnColor(CLR_CYAN, "Available Console Commands:");
  Console::println("  scan                   - Scan I2C bus for IS31IO7326 & PCA9685PW ICs");
  Console::println("  status                 - Show peripheral health, modes & pressed keys");
  Console::println("  leds on                - Turn all 48 PCA9685 LED channels ON");
  Console::println("  leds off               - Turn all 48 PCA9685 LED channels OFF");
  Console::println("  led <ch> <0|1>         - Set global LED channel (0-47) OFF/ON");
  Console::println("  led <addr> <ch> <0|1>  - Set chip (0x40..0x42) local ch (0-15) OFF/ON");
  Console::println("  btn <1-40> <0|1>       - Set mapped LED for BTN1..BTN40 OFF/ON");
  Console::println("  blink [N]              - Blink all LEDs N times (default 2)");
  Console::println("  chase [ms]             - Toggle walking 48-channel LED sweep (default 80 ms)");
  Console::println("  lamp                   - Toggle Lamp Test (forces all 48 LEDs ON)");
  Console::println("  invert                 - Toggle PCA9685 PWM polarity inversion");
  Console::println("  mode                   - Toggle keypad LED mode (MOMENTARY / TOGGLE)");
  Console::println("  kp reg                 - Read & decode IS31IO7326 registers 0x08 & 0x10");
  Console::println("  kp raw                 - Toggle raw IS31IO7326 key byte debug logging");
  Console::println("  kp lp                  - Toggle IS31IO7326 long-press mode (LE bit)");
  Console::println("  lcd test               - Write 16x2 test pattern to LCD");
  Console::println("  lcd <text>             - Display custom text on LCD line 1");
  Console::println("  clear                  - Clear terminal and reprint banner");
}

/** @brief Print live status of PCA9685 drivers, IS31IO7326 config, LCD, and modes. */
static void printStatus() {
  Console::printlnColor(CLR_CYAN, "\r\n--- Data Entry Board Status ---");
  for (size_t i = 0; i < LedController::NUM_DRIVERS; i++) {
    Console::printfColor(
        ledCtrl.isDriverOnline(i) ? CLR_GREEN : CLR_RED,
        "  PCA9685PW #%u (0x%02X) : %s\r\n",
        (unsigned)(i + 1), LedController::DRIVER_ADDRESSES[i],
        ledCtrl.isDriverOnline(i) ? "ONLINE" : "OFFLINE");
  }

  uint8_t cfg = 0;
  if (keypadCtrl.isOnline() && keypadCtrl.readConfigRegister(cfg)) {
    Console::printfColor(CLR_GREEN, "  IS31IO7326  (0x%02X) : ONLINE (CFG=0x%02X, LE=%u, DE=%u, SD=%u)\r\n",
                         keypadCtrl.getAddress(), cfg,
                         (cfg & IS31IO7326_CFG_LE) ? 1 : 0,
                         (cfg & IS31IO7326_CFG_DE) ? 1 : 0,
                         (cfg & IS31IO7326_CFG_SD_NORMAL) ? 1 : 0);
  } else {
    Console::printfColor(CLR_RED, "  IS31IO7326  (0x%02X) : OFFLINE / NOT DETECTED\r\n",
                         keypadCtrl.getAddress());
  }

  Console::printfColor(CLR_WHITE, "  LCD 16x2 (PA1-PA7)  : ENABLED\r\n");
  Console::printfColor(CLR_WHITE, "  Keypad LED Mode     : %s\r\n",
                       keypadCtrl.isToggleLedMode() ? "TOGGLE" : "MOMENTARY");
  Console::printfColor(CLR_WHITE, "  PWM Polarity        : %s\r\n",
                       ledCtrl.isInverted() ? "INVERTED (Active LOW)" : "NORMAL (Active HIGH)");
  Console::printfColor(CLR_WHITE, "  Lamp Test           : %s\r\n",
                       ledCtrl.isLampTestActive() ? "ACTIVE" : "STANDBY");
  Console::printfColor(CLR_WHITE, "  Currently Pressed   : %u key(s)\r\n",
                       keypadCtrl.getPressedCount());
  Console::printlnColor(CLR_CYAN, "-------------------------------\r\n");
}

/**
 * @brief Handle `led <ch> <0|1>` and `led <addr> <ch> <0|1>` CLI commands.
 * @param args Substring following `"led "`.
 */
static void handleLedCommand(const char* args) {
  long a = 0, b = 0, c = 0;
  int parsed = sscanf(args, "%li %li %li", &a, &b, &c);

  if (parsed == 2 && a >= 0 && a < TOTAL_PWM_CHANNELS && (b == 0 || b == 1)) {
    ledCtrl.setChannel((uint8_t)a, b ? 4095 : 0);
    Console::success("Global LED CH %02ld set to %s", a, b ? "ON" : "OFF");
    return;
  }

  if (parsed == 3 && b >= 0 && b < PCA9685_CHANNELS_PER_IC && (c == 0 || c == 1)) {
    for (size_t i = 0; i < LedController::NUM_DRIVERS; i++) {
      if (a == LedController::DRIVER_ADDRESSES[i]) {
        ledCtrl.setDriverChannel(i, (uint8_t)b, c ? 4095 : 0);
        Console::success("PCA9685 0x%02X LED%02ld set to %s",
                         LedController::DRIVER_ADDRESSES[i], b, c ? "ON" : "OFF");
        return;
      }
    }
  }

  Console::warn("Usage: 'led <0-47> <0|1>' or 'led <0x40|0x41|0x42> <0-15> <0|1>'");
}

/**
 * @brief Handle `btn <1-40> <0|1>` CLI command to test any button's mapped LED.
 * @param args Substring following `"btn "`.
 */
static void handleBtnCommand(const char* args) {
  long btnNum = 0, state = 0;
  if (sscanf(args, "%ld %ld", &btnNum, &state) != 2 ||
      btnNum < 1 || btnNum > KEYPAD_TOTAL_KEYS || (state != 0 && state != 1)) {
    Console::warn("Usage: 'btn <1-40> <0|1>'");
    return;
  }

  uint8_t idx = (uint8_t)(btnNum - 1);
  uint8_t row = idx / KEYPAD_COLS;
  uint8_t col = idx % KEYPAD_COLS;
  uint8_t globalCh = 0, pcaAddr = 0, pcaLed = 0;

  if (LedController::mapButtonToLed(row, col, globalCh, pcaAddr, pcaLed)) {
    ledCtrl.setChannel(globalCh, state ? 4095 : 0);
    Console::success("BTN%02ld (R%u,C%u) -> PCA 0x%02X LED%02u (CH %02u) set %s",
                     btnNum, row, col, pcaAddr, pcaLed, globalCh, state ? "ON" : "OFF");
  }
}

/**
 * @brief Handle `kp reg`, `kp raw`, and `kp lp` IS31IO7326 diagnostic subcommands.
 * @param sub Subcommand string following `"kp "`.
 */
static void handleKeypadCommand(const char* sub) {
  if (strcmp(sub, "raw") == 0) {
    bool next = !keypadCtrl.isRawDebugEnabled();
    keypadCtrl.setRawDebug(next);
    Console::info("IS31IO7326 raw byte debug: %s", next ? "ENABLED" : "DISABLED");
    return;
  }

  if (strcmp(sub, "lp") == 0) {
    if (!keypadCtrl.isOnline()) {
      Console::error("IS31IO7326 is offline.");
      return;
    }
    bool next = !keypadCtrl.isLongPressEnabled();
    keypadCtrl.setLongPressMode(next);
    Console::info("IS31IO7326 long-press detect (LE): %s", next ? "ENABLED" : "DISABLED");
    return;
  }

  if (strcmp(sub, "reg") == 0) {
    if (!keypadCtrl.isOnline()) {
      Console::error("IS31IO7326 is offline.");
      return;
    }
    uint8_t cfg = 0, status = 0;
    bool okCfg = keypadCtrl.readRegister(IS31IO7326_REG_CONFIG, cfg);
    bool okSt  = keypadCtrl.readRegister(IS31IO7326_REG_KEY_STATUS, status);
    if (okCfg) {
      Console::info("Reg 0x08 (Config)     = 0x%02X [ACI=%u DE=%u SD=%u LE=%u LT=%u]",
                    cfg, (cfg >> 5) & 0x03, (cfg >> 4) & 0x01,
                    (cfg >> 3) & 0x01, (cfg >> 2) & 0x01, cfg & 0x03);
    } else {
      Console::error("Failed to read Reg 0x08");
    }
    if (okSt) {
      Console::info("Reg 0x10 (Key Status) = 0x%02X [DN=%u KS=%u KM=0x%02X]",
                    status, (status >> 7) & 0x01, (status >> 6) & 0x01, status & 0x3F);
    } else {
      Console::error("Failed to read Reg 0x10");
    }
    return;
  }

  Console::warn("Usage: 'kp reg', 'kp raw', or 'kp lp'");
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
    } else if (c == '\b' || c == 0x7F) {
      if (s_cmdLen > 0) {
        s_cmdLen--;
        DEBUG_SERIAL.print("\b \b");
      }
    } else if (s_cmdLen < sizeof(s_cmdBuffer) - 1) {
      s_cmdBuffer[s_cmdLen++] = c;
      DEBUG_SERIAL.print(c);
    }
  }
}

void Console::handleCommand(char* cmd) {
  DEBUG_SERIAL.println();
  while (*cmd == ' ') cmd++;
  if (*cmd == '\0') return;

  if (strcmp(cmd, "help") == 0) {
    printHelp();
  } else if (strcmp(cmd, "scan") == 0) {
    scanI2C();
  } else if (strcmp(cmd, "status") == 0) {
    printStatus();
  } else if (strcmp(cmd, "leds on") == 0) {
    ledCtrl.allOn();
    success("All 48 PCA9685 LED channels set to 100%%");
  } else if (strcmp(cmd, "leds off") == 0) {
    ledCtrl.allOff();
    keypadCtrl.clearTrackedStates();
    success("All 48 PCA9685 LED channels set to 0%%");
  } else if (strncmp(cmd, "led ", 4) == 0) {
    handleLedCommand(&cmd[4]);
  } else if (strncmp(cmd, "btn ", 4) == 0) {
    handleBtnCommand(&cmd[4]);
  } else if (strcmp(cmd, "blink") == 0 || strncmp(cmd, "blink ", 6) == 0) {
    uint8_t count = 2;
    if (cmd[5] == ' ') count = (uint8_t)atoi(&cmd[6]);
    if (count == 0) count = 2;
    ledCtrl.startBlink(count);
    info("Blinking all LEDs %u times...", count);
  } else if (strcmp(cmd, "chase") == 0 || strncmp(cmd, "chase ", 6) == 0) {
    if (ledCtrl.isChasing()) {
      ledCtrl.stopChase();
    } else {
      uint16_t stepMs = 80;
      if (cmd[5] == ' ') {
        int parsedMs = atoi(&cmd[6]);
        if (parsedMs >= 20) stepMs = (uint16_t)parsedMs;
      }
      ledCtrl.startChase(stepMs);
    }
  } else if (strcmp(cmd, "lamp") == 0) {
    bool newState = !ledCtrl.isLampTestActive();
    ledCtrl.setLampTest(newState);
    if (newState) warn("LAMP TEST ACTIVE (All 48 indicators forced ON)");
    else info("LAMP TEST DEACTIVATED");
  } else if (strcmp(cmd, "invert") == 0) {
    bool next = !ledCtrl.isInverted();
    ledCtrl.setInvert(next);
    info("PWM polarity set to %s", next ? "INVERTED (Active LOW)" : "NORMAL (Active HIGH)");
  } else if (strcmp(cmd, "mode") == 0) {
    bool next = !keypadCtrl.isToggleLedMode();
    keypadCtrl.setToggleLedMode(next);
    info("Keypad LED mode set to %s", next ? "TOGGLE" : "MOMENTARY");
  } else if (strncmp(cmd, "kp ", 3) == 0) {
    handleKeypadCommand(&cmd[3]);
  } else if (strcmp(cmd, "lcd test") == 0) {
    displayCtrl.runSelfTest();
  } else if (strncmp(cmd, "lcd ", 4) == 0) {
    displayCtrl.showStatus(&cmd[4], "CUSTOM UART MSG");
    success("LCD updated.");
  } else if (strcmp(cmd, "clear") == 0) {
    printBanner();
  } else {
    printfColor(CLR_RED, "Unknown command '%s'. Type 'help' for commands.\r\n", cmd);
  }
}
