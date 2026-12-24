// Copyright (c) 2025 Vitalii Shkibtan. All rights reserved.

#include <gtest/gtest.h>

#include <string>

#define LOGGER_NO_THREAD_SUPPORT
#include "include/logger.hpp"

namespace {

TEST(LoggerNoMutex, MutexNotDefined) {
#ifdef LOGGER_USE_MUTEX
    FAIL() << "LOGGER_USE_MUTEX is defined.";
#endif
}

TEST(LoggerNoMutex, Logs) {
    std::string output;
    const auto handler = Logger::getInstance().addHandler(
        [&output](const std::string& aLine) { output += aLine; },
        Logger::LogLevel::WARNING);

    LOG_INFO << "low";
    LOG_WARNING << "high";
    EXPECT_TRUE(Logger::getInstance().removeHandler(handler));
    LOG_WARNING << "late";

    EXPECT_EQ(output.substr(output.find("] [")), "] [WARNING]\thigh");
}

}  // namespace
