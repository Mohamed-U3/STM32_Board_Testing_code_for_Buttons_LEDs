/**
 * @file Console.h
 * @brief ANSI-colored Serial1 logger and interactive Gunner Console CLI.
 *
 * @defgroup console Serial Console & CLI
 * @brief UART1 (`Serial1`) diagnostic output and non-blocking command parser.
 * @{
 */
#pragma once

#include "Config.h"
#include <stdarg.h>

/**
 * @class Console
 * @brief Static utility class providing ANSI-colored UART logging and a
 *        non-blocking interactive serial command interpreter (`help`, `scan`,
 *        `diag`, `leds on/off`, `blink`, `lamp`, `status`, `clear`).
 */
class Console {
public:
  /**
   * @brief Initialize `DEBUG_SERIAL` at the specified baud rate.
   * @param baud Baud rate in bits per second (defaults to @ref DEBUG_BAUD_RATE).
   */
  static void init(uint32_t baud = DEBUG_BAUD_RATE);

  /** @brief Print a plain C-string without a newline. @param text Null-terminated string. */
  static void print(const char* text);

  /** @brief Print a plain C-string followed by CRLF. @param text Null-terminated string. */
  static void println(const char* text);

  /**
   * @brief Print a C-string wrapped in an ANSI color escape sequence.
   * @param color ANSI escape sequence macro (e.g., @ref CLR_GREEN).
   * @param text  Null-terminated string to output.
   */
  static void printColor(const char* color, const char* text);

  /**
   * @brief Print a colored line wrapped in an ANSI color escape sequence.
   * @param color ANSI escape sequence macro.
   * @param text  Null-terminated string to output.
   */
  static void printlnColor(const char* color, const char* text);

  /** @brief `printf`-style formatted output on `DEBUG_SERIAL`. @param format `printf` format string. */
  static void printf(const char* format, ...) __attribute__((format(printf, 1, 2)));

  /**
   * @brief `printf`-style formatted output wrapped in an ANSI color sequence.
   * @param color  ANSI escape sequence macro.
   * @param format `printf` format string.
   */
  static void printfColor(const char* color, const char* format, ...) __attribute__((format(printf, 2, 3)));

  /** @brief Print a cyan `[INFO]` log message. @param format `printf` format string. */
  static void info(const char* format, ...) __attribute__((format(printf, 1, 2)));

  /** @brief Print a green `[OK]` log message. @param format `printf` format string. */
  static void success(const char* format, ...) __attribute__((format(printf, 1, 2)));

  /** @brief Print a yellow `[WARN]` log message. @param format `printf` format string. */
  static void warn(const char* format, ...) __attribute__((format(printf, 1, 2)));

  /** @brief Print a red `[ERR]` log message. @param format `printf` format string. */
  static void error(const char* format, ...) __attribute__((format(printf, 1, 2)));

  /** @brief Clear the serial terminal and print the FCS Gunner Console startup banner. */
  static void printBanner();

  /** @brief Non-blocking serial command receiver; call once per `loop()` iteration. */
  static void pollCommands();

private:
  /**
   * @brief Parse and dispatch a completed CLI command string.
   * @param cmd Null-terminated command buffer.
   */
  static void handleCommand(char* cmd);
};
/** @} */
