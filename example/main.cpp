// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#include <iostream>
#include <string>
#include <thread>  // NOLINT(build/c++11)

#include "logger.hpp"

int main() {
    using Level = Logger::LogLevel;
    Logger& logger = Logger::getInstance();

    // Everything goes to the file, the console gets only what is important.
    logger.setConsoleLevel(Level::Info);
    if (!logger.setLogFile("example.log")) {
        LOG_WARNING << "No log file, only the console";
    }

    // One more output, for example a window or the network
    int errors = 0;
    const auto counter = logger.addHandler(
        [&errors](const std::string& /*aLine*/) { ++errors; }, Level::Error);

    LOG_DEBUG << "Only in the file: " << 42;
    LOG_INFO_MSG("The console and the file");
    LOG_ERROR << "The standard error, the file and the handler";

    std::thread worker([] { LOG_INFO << "From another thread"; });
    worker.join();

    logger.removeHandler(counter);
    std::cout << "Errors: " << errors << '\n';
    return 0;
}
