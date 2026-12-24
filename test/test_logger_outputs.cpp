// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#include <gtest/gtest.h>
#ifndef _WIN32
#include <sys/resource.h>

#include <csignal>
#endif

#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <locale>
#include <regex>  // NOLINT(build/c++11)
#include <stdexcept>
#include <string>

// The name that the README gives. Other tests use the one of version 1.0.
#include "logger.hpp"

namespace {

using LogLevel = Logger::LogLevel;

std::string readFile(const std::string& aName) {
    std::ifstream file(aName);
    return {std::istreambuf_iterator<char>(file), {}};
}

struct Output {
    std::string out;
    std::string err;
};

template <typename Action>
Output capture(const Action& aAction) {
    testing::internal::CaptureStdout();
    testing::internal::CaptureStderr();
    aAction();
    return {testing::internal::GetCapturedStdout(),
            testing::internal::GetCapturedStderr()};
}

// "INFO:text WARNING:text " from complete lines
std::string brief(const std::string& aLines) {
    static const std::regex kLine(
        R"(\[\d{4}-\d\d-\d\d \d\d:\d\d:\d\d\.\d{6}\] \[([A-Z]+)\]\t(.*)\n)");
    return std::regex_replace(aLines, kLine, "$1:$2 ");
}

void logAllLevels() {
    LOG_TRACE << "t";
    LOG_DEBUG << "d";
    LOG_INFO << "i";
    LOG_WARNING << "w";
    LOG_ERROR << "e";
    LOG_FATAL << "f";
}

// Counts how many times it was printed
struct Counted {
    int* count;

    friend std::ostream& operator<<(std::ostream& aStream,
                                    const Counted& aCounted) {
        ++*aCounted.count;
        return aStream;
    }
};

class LoggerOutputs : public testing::Test {
 protected:
    void SetUp() override {
        std::remove(m_file.c_str());
        std::remove(m_otherFile.c_str());
    }

    void TearDown() override {
        LOG_DISABLE_FILE();
        m_logger.setConsoleLevel(LogLevel::TRACE);
        std::remove(m_file.c_str());
        std::remove(m_otherFile.c_str());
    }

    static std::string fileName(const std::string& aSuffix) {
        const auto* test =
            testing::UnitTest::GetInstance()->current_test_info();
        return testing::TempDir() + "logger_" + test->name() + aSuffix;
    }

    Logger& m_logger = Logger::getInstance();
    std::string m_file = fileName(".log");
    std::string m_otherFile = fileName(".other.log");
};

TEST_F(LoggerOutputs, ConsoleGetsEverythingByDefault) {
    const Output output = capture(logAllLevels);
    EXPECT_EQ(brief(output.out), "TRACE:t DEBUG:d INFO:i WARNING:w ");
    EXPECT_EQ(brief(output.err), "ERROR:e FATAL:f ");
}

TEST_F(LoggerOutputs, ConsoleLevel) {
    m_logger.setConsoleLevel(LogLevel::WARNING);
    Output output = capture(logAllLevels);
    EXPECT_EQ(brief(output.out), "WARNING:w ");
    EXPECT_EQ(brief(output.err), "ERROR:e FATAL:f ");

    m_logger.setConsoleLevel(LogLevel::Off);
    output = capture(logAllLevels);
    EXPECT_EQ(output.out + output.err, "");
}

TEST_F(LoggerOutputs, OffIsNotALevelOfMessages) {
    EXPECT_FALSE(m_logger.isEnabled(LogLevel::Off));
    const Output output = capture([&] { m_logger.log(LogLevel::Off, "m"); });
    EXPECT_EQ(output.out + output.err, "");
}

TEST_F(LoggerOutputs, FormatOfTheProgramDoesNotMatter) {
    const Output output = capture([] {
        std::cout << std::setw(100) << std::setfill('*');
        LOG_INFO << "m";
        std::cout << std::setw(0) << std::setfill(' ');
    });
    EXPECT_EQ(brief(output.out), "INFO:m ");
}

TEST_F(LoggerOutputs, LocaleOfTheProgramDoesNotChangeTheTime) {
    struct Groups : std::numpunct<char> {
        char do_thousands_sep() const override { return ','; }
        std::string do_grouping() const override { return "\1"; }
    };
    const std::locale previous =
        std::locale::global(std::locale(std::locale(), new Groups));
    const Output output = capture([] { LOG_INFO << "m"; });
    std::locale::global(previous);
    EXPECT_EQ(brief(output.out), "INFO:m ");
}

TEST_F(LoggerOutputs, StreamTakesManipulators) {
    const Output output = capture(
        [] { LOG_INFO << std::hex << std::setw(4) << 255 << std::endl; });
    EXPECT_EQ(brief(output.out), "INFO:  ff \n");
}

TEST_F(LoggerOutputs, DisabledStreamDoesNotFormat) {
    m_logger.setConsoleLevel(LogLevel::INFO);
    int formatted = 0;
    capture([&formatted] {
        LOG_DEBUG << Counted{&formatted} << std::endl;
        EXPECT_EQ(formatted, 0);
        LOG_INFO << Counted{&formatted};
        EXPECT_EQ(formatted, 1);
    });
}

TEST_F(LoggerOutputs, FileGetsMessagesBesidesTheConsole) {
    ASSERT_TRUE(LOG_ENABLE_FILE(m_file));
    const Output output = capture(logAllLevels);
    EXPECT_EQ(readFile(m_file).size(), output.out.size() + output.err.size());
    EXPECT_EQ(brief(readFile(m_file)),
              "TRACE:t DEBUG:d INFO:i WARNING:w ERROR:e FATAL:f ");
}

TEST_F(LoggerOutputs, FileLevel) {
    m_logger.setConsoleLevel(LogLevel::Off);
    ASSERT_TRUE(m_logger.setLogFile(m_file, LogLevel::ERROR));
    logAllLevels();
    EXPECT_EQ(brief(readFile(m_file)), "ERROR:e FATAL:f ");

    // Lower than the console
    m_logger.setConsoleLevel(LogLevel::ERROR);
    ASSERT_TRUE(m_logger.setLogFile(m_file, LogLevel::DEBUG));
    const Output output = capture([] { LOG_DEBUG << "d"; });
    EXPECT_EQ(output.out, "");
    EXPECT_EQ(brief(readFile(m_file)), "ERROR:e FATAL:f DEBUG:d ");
}

TEST_F(LoggerOutputs, FileIsContinued) {
    std::ofstream(m_file) << "old\n";
    m_logger.setConsoleLevel(LogLevel::Off);
    ASSERT_TRUE(LOG_ENABLE_FILE(m_file));
    LOG_INFO << "new";
    EXPECT_EQ(brief(readFile(m_file)), "old\nINFO:new ");
}

TEST_F(LoggerOutputs, FileIsReplacedAndDisabled) {
    m_logger.setConsoleLevel(LogLevel::Off);
    ASSERT_TRUE(LOG_ENABLE_FILE(m_file));
    LOG_INFO << "1";
    ASSERT_TRUE(LOG_ENABLE_FILE(m_otherFile));
    LOG_INFO << "2";
    LOG_DISABLE_FILE();
    LOG_INFO << "3";
    EXPECT_FALSE(m_logger.isEnabled(LogLevel::FATAL));

    ASSERT_TRUE(LOG_ENABLE_FILE(m_file));
    EXPECT_FALSE(LOG_ENABLE_FILE(""));
    LOG_INFO << "4";

    EXPECT_EQ(brief(readFile(m_file)), "INFO:1 ");
    EXPECT_EQ(brief(readFile(m_otherFile)), "INFO:2 ");
}

TEST_F(LoggerOutputs, FileThatCannotBeOpenedChangesNothing) {
    m_logger.setConsoleLevel(LogLevel::Off);
    ASSERT_TRUE(LOG_ENABLE_FILE(m_file));
    EXPECT_FALSE(LOG_ENABLE_FILE(m_otherFile + "/no/such/directory"));
    LOG_INFO << "m";
    EXPECT_EQ(brief(readFile(m_file)), "INFO:m ");
}

#ifndef _WIN32
TEST_F(LoggerOutputs, FileWorksAgainAfterAFailedWrite) {
    m_logger.setConsoleLevel(LogLevel::Off);
    ASSERT_TRUE(LOG_ENABLE_FILE(m_file));
    LOG_INFO << "before";

    // A limit of the size of files, in place of a full disk
    const auto previousHandler = std::signal(SIGXFSZ, SIG_IGN);
    rlimit previous{};
    ASSERT_EQ(getrlimit(RLIMIT_FSIZE, &previous), 0);
    rlimit limit = previous;
    limit.rlim_cur = 1;
    ASSERT_EQ(setrlimit(RLIMIT_FSIZE, &limit), 0);
    LOG_INFO << "full";
    ASSERT_EQ(setrlimit(RLIMIT_FSIZE, &previous), 0);
    std::signal(SIGXFSZ, previousHandler);

    LOG_INFO << "after";
    const std::string text = readFile(m_file);
    EXPECT_NE(text.find("before\n"), std::string::npos);
    EXPECT_NE(text.find("after\n"), std::string::npos);
}
#endif

TEST_F(LoggerOutputs, Handlers) {
    m_logger.setConsoleLevel(LogLevel::Off);
    std::string all;
    std::string errors;
    const auto allId = m_logger.addHandler(
        [&all](const std::string& aLine) { all += aLine + '\n'; });
    const auto errorsId = m_logger.addHandler(
        [&errors](const std::string& aLine) { errors += aLine + '\n'; },
        LogLevel::ERROR);
    logAllLevels();
    EXPECT_EQ(brief(all), "TRACE:t DEBUG:d INFO:i WARNING:w ERROR:e FATAL:f ");
    EXPECT_EQ(brief(errors), "ERROR:e FATAL:f ");

    EXPECT_TRUE(m_logger.removeHandler(allId));
    EXPECT_FALSE(m_logger.removeHandler(allId));
    EXPECT_FALSE(m_logger.isEnabled(LogLevel::WARNING));
    EXPECT_TRUE(m_logger.isEnabled(LogLevel::ERROR));
    EXPECT_TRUE(m_logger.removeHandler(errorsId));
    EXPECT_FALSE(m_logger.isEnabled(LogLevel::FATAL));
}

TEST_F(LoggerOutputs, FailedHandlerDoesNotStopOthers) {
    m_logger.setConsoleLevel(LogLevel::Off);
    std::string text;
    const auto failing = m_logger.addHandler(
        [](const std::string&) { throw std::runtime_error("failed"); });
    const auto working = m_logger.addHandler(
        [&text](const std::string& aLine) { text += aLine + '\n'; });
    EXPECT_NO_THROW(LOG_INFO_MSG("1"));
    EXPECT_NO_THROW(LOG_INFO << "2");
    m_logger.removeHandler(failing);
    m_logger.removeHandler(working);
    EXPECT_EQ(brief(text), "INFO:1 INFO:2 ");
}

}  // namespace
