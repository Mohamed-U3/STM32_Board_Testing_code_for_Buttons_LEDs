/**
 * @file Console.h
 * @brief ANSI-colored Serial1 logger, I2C bus scanner, and interactive CLI.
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
 * @brief Static utility class providing formatted UART logging, I2C bus
 *        scanning, and a non-blocking interactive serial command shell.
 */
class Console {
public:
  /**
   * @brief Initialize the debug UART (`DEBUG_SERIAL`) at the requested baud rate.
   * @param baud Baud rate in bits per second (defaults to @ref DEBUG_BAUD_RATE).
   */
  static void init(uint32_t baud = DEBUG_BAUD_RATE);

  /** @brief Print a plain C-string without a trailing newline. @param text Null-terminated string. */
  static void print(const char* text);

  /** @brief Print a plain C-string followed by CRLF. @param text Null-terminated string. */
  static void println(const char* text);

  /**
   * @brief Print a string wrapped in an ANSI color escape sequence.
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

  /**
   * @brief `printf`-style formatted output on `DEBUG_SERIAL`.
   * @param format `printf` format string.
   */
  static void printf(const char* format, ...) __attribute__((format(printf, 1, 2)));

  /**
   * @brief `printf`-style formatted output wrapped in an ANSI color code.
   * @param color  ANSI escape sequence macro.
   * @param format `printf` format string.
   */
  static void printfColor(const char* color, const char* format, ...) __attribute__((format(printf, 2, 3)));

  /** @brief Print a cyan `[INFO]` log line. @param format `printf` format string. */
  static void info(const char* format, ...) __attribute__((format(printf, 1, 2)));

  /** @brief Print a green `[OK]` log line. @param format `printf` format string. */
  static void success(const char* format, ...) __attribute__((format(printf, 1, 2)));

  /** @brief Print a yellow `[WARN]` log line. @param format `printf` format string. */
  static void warn(const char* format, ...) __attribute__((format(printf, 1, 2)));

  /** @brief Print a red `[ERR]` log line. @param format `printf` format string. */
  static void error(const char* format, ...) __attribute__((format(printf, 1, 2)));

  /** @brief Clear the terminal screen and print the Data Entry Panel startup banner. */
  static void printBanner();

  /**
   * @brief Scan 7-bit I2C addresses `0x01..0x7E` on `Wire` and identify known board ICs.
   */
  static void scanI2C();

  /**
   * @brief Non-blocking serial command receiver; call once per `loop()` iteration.
   */
  static void pollCommands();

private:
  /**
   * @brief Parse and dispatch a completed line received from the serial terminal.
   * @param cmd Null-terminated command string buffer.
   */
  static void handleCommand(char* cmd);
};
/** @} */
