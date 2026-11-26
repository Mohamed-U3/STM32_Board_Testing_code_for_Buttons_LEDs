#pragma once

#include "Config.h"
#include <stdarg.h>

class Console {
public:
  static void init(uint32_t baud = DEBUG_BAUD_RATE);

  static void print(const char* text);
  static void println(const char* text);
  static void printColor(const char* color, const char* text);
  static void printlnColor(const char* color, const char* text);

  static void printf(const char* format, ...) __attribute__((format(printf, 1, 2)));
  static void printfColor(const char* color, const char* format, ...) __attribute__((format(printf, 2, 3)));

  static void info(const char* format, ...) __attribute__((format(printf, 1, 2)));
  static void success(const char* format, ...) __attribute__((format(printf, 1, 2)));
  static void warn(const char* format, ...) __attribute__((format(printf, 1, 2)));
  static void error(const char* format, ...) __attribute__((format(printf, 1, 2)));

  static void printBanner();
  static void scanI2C();

  // Non-blocking serial command interpreter
  static void pollCommands();

private:
  static void handleCommand(char* cmd);
};
