// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

// The macros that other code defines before the logger, and the logger without
// its own macros.

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#else
#include <syslog.h>
#endif

#undef ERROR
#define TRACE
#define DEBUG 1
#define INFO not a level
#define WARNING 3
#define ERROR 0
#define FATAL 5

#define LOGGER_NO_MACROS
#include <gtest/gtest.h>

#include <string>

#include "include/logger.hpp"

namespace {

std::string logError() {
    testing::internal::CaptureStderr();
    Logger::error() << "message";
    return testing::internal::GetCapturedStderr();
}

TEST(LoggerMacros, LevelsHaveTheirNames) {
    EXPECT_NE(logError().find("[ERROR]\tmessage"), std::string::npos);
}

TEST(LoggerMacros, LevelsCanBeUsed) {
    Logger::getInstance().setConsoleLevel(Logger::LogLevel::Fatal);
    EXPECT_EQ(logError(), "");
    Logger::getInstance().setConsoleLevel(Logger::LogLevel::Error);
    EXPECT_NE(logError(), "");
}

TEST(LoggerMacros, MacrosOfOtherCodeStay) {
    EXPECT_EQ(DEBUG, 1);
    EXPECT_EQ(WARNING, 3);
    EXPECT_EQ(ERROR, 0);
    EXPECT_EQ(FATAL, 5);
}

TEST(LoggerMacros, NoMacrosOfTheLogger) {
#if defined(LOG_ENABLE_FILE) || defined(LOG_TRACE) || defined(LOG_ERROR_MSG)
    FAIL() << "LOGGER_NO_MACROS is defined";
#endif
#ifndef _WIN32
    EXPECT_EQ(LOG_INFO, 6);  // of <syslog.h>
#endif
}

}  // namespace
