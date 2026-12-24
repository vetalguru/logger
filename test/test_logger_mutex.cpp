// Copyright (c) 2025 Vitalii Shkibtan. All rights reserved.

#include <gtest/gtest.h>

#include <cstddef>
#include <set>
#include <string>
#include <thread>  // NOLINT(build/c++11)
#include <vector>

#include "include/logger.hpp"

namespace {

TEST(LoggerMutex, MutexDefined) {
#ifndef LOGGER_USE_MUTEX
    FAIL() << "LOGGER_USE_MUTEX is not defined.";
#endif
}

// The thread sanitizer in CI checks this test for data races.
TEST(LoggerMutex, ThreadsDoNotMixTheirMessages) {
    static constexpr int kThreads = 8;
    static constexpr int kMessages = 200;

    auto& logger = Logger::getInstance();
    logger.setConsoleLevel(Logger::LogLevel::Off);
    std::vector<std::string> lines;
    const auto handler = logger.addHandler(
        [&lines](const std::string& aLine) { lines.push_back(aLine); });

    std::vector<std::thread> threads;
    threads.reserve(kThreads);
    for (int thread = 0; thread < kThreads; ++thread) {
        threads.emplace_back([thread] {
            for (int i = 0; i < kMessages; ++i) {
                LOG_INFO << "thread " << thread << " message " << i;
            }
        });
    }
    // The settings may change at the same time.
    for (int i = 0; i < kMessages; ++i) {
        logger.removeHandler(logger.addHandler([](const std::string&) {}));
        logger.setConsoleLevel(Logger::LogLevel::Off);
    }
    for (auto& thread : threads) {
        thread.join();
    }
    logger.removeHandler(handler);
    logger.setConsoleLevel(Logger::LogLevel::TRACE);

    std::set<std::string> messages;
    std::string previousTime;
    for (const auto& line : lines) {
        messages.insert(line.substr(line.find('\t') + 1));
        const std::string time = line.substr(0, line.find(']'));
        EXPECT_LE(previousTime, time);
        previousTime = time;
    }
    EXPECT_EQ(lines.size(), std::size_t{kThreads} * kMessages);
    for (int thread = 0; thread < kThreads; ++thread) {
        for (int i = 0; i < kMessages; ++i) {
            EXPECT_EQ(messages.count("thread " + std::to_string(thread) +
                                     " message " + std::to_string(i)),
                      1U);
        }
    }
}

}  // namespace
