// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

// Not a GoogleTest program: checks what happens after main().

#include <iostream>
#include <string>

#include "include/logger.hpp"

namespace {

struct LogsAtExit {
    ~LogsAtExit() { LOG_INFO << "from a destructor after main"; }
};

// Created before the logger, so destroyed after everything the logger owns.
const LogsAtExit kLogsAtExit;

}  // namespace

int main() {
    // Something for the logger to own. Without the console the message can only
    // come from here.
    Logger::getInstance().addHandler(
        [](const std::string& aLine) { std::cout << aLine << '\n'; });
    Logger::getInstance().setConsoleLevel(Logger::LogLevel::Off);
    LOG_INFO << "main";
    return 0;
}
