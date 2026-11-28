// Colors.h
// ANSI escape codes used to colour the terminal output.
// Works on Linux, macOS, Windows Terminal and Windows 10+ consoles
// (main.cpp switches on ANSI support for Windows at start-up).
#pragma once

namespace Color {
inline constexpr const char* RESET   = "\033[0m";
inline constexpr const char* BOLD    = "\033[1m";
inline constexpr const char* RED     = "\033[31m";
inline constexpr const char* GREEN   = "\033[32m";
inline constexpr const char* YELLOW  = "\033[33m";
inline constexpr const char* BLUE    = "\033[34m";
inline constexpr const char* MAGENTA = "\033[35m";
inline constexpr const char* CYAN    = "\033[36m";
inline constexpr const char* GRAY    = "\033[90m";
}  // namespace Color
