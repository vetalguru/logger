// Copyright (c) 2025 Vitalii Shkibtan. All rights reserved.

#ifndef INCLUDE_LOGGER_HPP_
#define INCLUDE_LOGGER_HPP_

// Define before including this file, in the same way for the whole program:
//   LOGGER_NO_THREAD_SUPPORT  no mutex, for programs with a single thread
//   LOGGER_NO_MACROS          no LOG_* macros, for example next to <syslog.h>,
//                             which has its own LOG_INFO and LOG_DEBUG
#ifndef LOGGER_NO_THREAD_SUPPORT
#define LOGGER_USE_MUTEX
#endif

#ifdef LOGGER_USE_MUTEX
#include <atomic>
#endif
#include <chrono>  // NOLINT(build/c++11)
#include <cstddef>
#include <ctime>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <locale>
#include <memory>
#ifdef LOGGER_USE_MUTEX
#include <mutex>  // NOLINT(build/c++11)
#endif
#include <optional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

// Other code often has macros with the names of the levels: <windows.h> defines
// ERROR, debug builds define DEBUG. They are put aside until the end of the
// file.
#pragma push_macro("TRACE")
#pragma push_macro("DEBUG")
#pragma push_macro("INFO")
#pragma push_macro("WARNING")
#pragma push_macro("ERROR")
#pragma push_macro("FATAL")
#undef TRACE
#undef DEBUG
#undef INFO
#undef WARNING
#undef ERROR
#undef FATAL

// The class is different with and without the mutex. Files of one program that
// disagree get two separate loggers instead of undefined behavior.
#ifdef LOGGER_USE_MUTEX
inline namespace logger_with_mutex {
#else
inline namespace logger_without_mutex {
#endif

class Logger {
 public:
    // Two names for each level: LogLevel::ERROR does not compile where ERROR is
    // a macro, LogLevel::Error does.
    enum class LogLevel {
        TRACE,
        DEBUG,
        INFO,
        WARNING,
        ERROR,
        FATAL,
        Off,  // Higher than any message, turns an output off
        Trace = TRACE,
        Debug = DEBUG,
        Info = INFO,
        Warning = WARNING,
        Error = ERROR,
        Fatal = FATAL,
    };

    // Gets the complete line, without the end of line.
    using LogHandler = std::function<void(const std::string&)>;

    static Logger& getInstance() {
        // Never destroyed, so that destructors of static objects can still log.
        // Every line is flushed at once, nothing is lost at the exit.
        static Logger& instance = *new Logger;
        return instance;
    }

    // Messages below the level don't go to the console.
    void setConsoleLevel(LogLevel aLevel) {
        const Lock lock(m_mutex);
        m_consoleLevel = aLevel;
        updateLowestLevel();
    }

    // Adds messages to the end of the file, in place of the previous log file.
    // If the file can't be opened, returns false and changes nothing.
    // An empty name is the same as disableLogFile().
    bool setLogFile(const std::string& aFileName,
                    LogLevel aLevel = LogLevel::TRACE) {
        if (aFileName.empty()) {
            disableLogFile();
            return false;
        }

        auto file = std::make_unique<std::ofstream>(aFileName, std::ios::app);
        if (!file->is_open()) {
            return false;
        }

        const Lock lock(m_mutex);
        m_logFile = std::move(file);
        m_logFileLevel = aLevel;
        updateLowestLevel();
        return true;
    }

    void disableLogFile() {
        const Lock lock(m_mutex);
        m_logFile.reset();
        updateLowestLevel();
    }

    // One more output besides the console and the file. The handler is called
    // under the lock of the logger, so it must not use the logger itself.
    // Returns the number for removeHandler().
    std::size_t addHandler(LogHandler aHandler,
                           LogLevel aLevel = LogLevel::TRACE) {
        const Lock lock(m_mutex);
        m_handlers.push_back({++m_lastHandlerId, aLevel, std::move(aHandler)});
        updateLowestLevel();
        return m_lastHandlerId;
    }

    bool removeHandler(std::size_t aId) {
        const Lock lock(m_mutex);
        for (auto it = m_handlers.begin(); it != m_handlers.end(); ++it) {
            if (it->id == aId) {
                m_handlers.erase(it);
                updateLowestLevel();
                return true;
            }
        }
        return false;
    }

    // False if no output takes messages of this level.
    [[nodiscard]] bool isEnabled(LogLevel aLevel) const {
        return aLevel >= m_lowestLevel && aLevel < LogLevel::Off;
    }

    // Never throws: a failed output does not stop the program or other outputs.
    void log(LogLevel aLevel, const std::string& aMessage) noexcept {
        if (!isEnabled(aLevel)) {
            return;
        }

        attempt([&] {
            const Lock lock(m_mutex);
            const std::string line = formatMessage(aLevel, aMessage);

            if (aLevel >= m_consoleLevel) {
                attempt([&] {
                    writeLine(aLevel >= LogLevel::ERROR ? std::cerr : std::cout,
                              line);
                });
            }

            if (m_logFile && aLevel >= m_logFileLevel) {
                attempt([&] {
                    // A full disk may have space again.
                    m_logFile->clear();
                    writeLine(*m_logFile, line);
                });
            }

            for (const auto& target : m_handlers) {
                if (aLevel >= target.level) {
                    attempt([&] { target.handler(line); });
                }
            }
        });
    }

    // Collects one message and logs it at the end of the statement.
    class LogStream {
     public:
        explicit LogStream(LogLevel aLevel) : m_level(aLevel) {
            if (getInstance().isEnabled(aLevel)) {
                m_buffer.emplace();
            }
        }

        ~LogStream() {
            if (m_buffer) {
                attempt([&] { getInstance().log(m_level, m_buffer->str()); });
            }
        }

        LogStream(const LogStream&) = delete;
        LogStream& operator=(const LogStream&) = delete;

        LogStream(LogStream&&) = delete;
        LogStream& operator=(LogStream&&) = delete;

        template <typename T>
        LogStream& operator<<(const T& aValue) {
            if (m_buffer) {
                *m_buffer << aValue;
            }
            return *this;
        }

        // For std::endl and other manipulators that are templates
        LogStream& operator<<(std::ostream& (*aManipulator)(std::ostream&)) {
            if (m_buffer) {
                *m_buffer << aManipulator;
            }
            return *this;
        }

     private:
        LogLevel m_level;
        std::optional<std::ostringstream> m_buffer;
    };

    static void trace_msg(const std::string& aMsg) {
        getInstance().log(LogLevel::TRACE, aMsg);
    }

    static void debug_msg(const std::string& aMsg) {
        getInstance().log(LogLevel::DEBUG, aMsg);
    }

    static void info_msg(const std::string& aMsg) {
        getInstance().log(LogLevel::INFO, aMsg);
    }

    static void warning_msg(const std::string& aMsg) {
        getInstance().log(LogLevel::WARNING, aMsg);
    }

    static void error_msg(const std::string& aMsg) {
        getInstance().log(LogLevel::ERROR, aMsg);
    }

    static void fatal_msg(const std::string& aMsg) {
        getInstance().log(LogLevel::FATAL, aMsg);
    }

    static LogStream trace() { return LogStream(LogLevel::TRACE); }
    static LogStream debug() { return LogStream(LogLevel::DEBUG); }
    static LogStream info() { return LogStream(LogLevel::INFO); }
    static LogStream warning() { return LogStream(LogLevel::WARNING); }
    static LogStream error() { return LogStream(LogLevel::ERROR); }
    static LogStream fatal() { return LogStream(LogLevel::FATAL); }

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    Logger(Logger&&) = delete;
    Logger& operator=(Logger&&) = delete;

 private:
    struct Target {
        std::size_t id = 0;
        LogLevel level = LogLevel::TRACE;
        LogHandler handler;
    };

#ifdef LOGGER_USE_MUTEX
    using Mutex = std::mutex;
    using Lock = std::lock_guard<std::mutex>;
    using SharedLevel = std::atomic<LogLevel>;
#else
    struct Mutex {};
    struct Lock {
        explicit Lock(const Mutex& /*aMutex*/) {}
    };
    using SharedLevel = LogLevel;
#endif

    Logger() = default;
    ~Logger() = default;

    template <typename Action>
    static void attempt(const Action& aAction) noexcept {
        try {
            aAction();
        } catch (...) {  // NOLINT(bugprone-empty-catch): nowhere to report it
        }
    }

    // Not operator<<, which would use the width that the program set.
    static void writeLine(std::ostream& aStream,  // NOLINT(runtime/references)
                          const std::string& aLine) {
        aStream.write(aLine.data(), static_cast<std::streamsize>(aLine.size()));
        aStream.put('\n');
        aStream.flush();
    }

    static const char* logLevelToString(LogLevel aLevel) {
        switch (aLevel) {
            case LogLevel::TRACE:
                return "TRACE";
            case LogLevel::DEBUG:
                return "DEBUG";
            case LogLevel::INFO:
                return "INFO";
            case LogLevel::WARNING:
                return "WARNING";
            case LogLevel::ERROR:
                return "ERROR";
            default:
                return "FATAL";
        }
    }

    static std::string getCurrentTime() {
        using std::chrono::duration_cast;
        using std::chrono::microseconds;
        using std::chrono::system_clock;

        const auto now = system_clock::now();
        const std::time_t time = system_clock::to_time_t(now);
        const auto usec =
            duration_cast<microseconds>(now.time_since_epoch()) % 1'000'000;

        std::tm localTime{};
#ifdef _WIN32
        localtime_s(&localTime, &time);
#else
        localtime_r(&time, &localTime);
#endif

        std::ostringstream ts;
        // The locale of the program may split the digits into groups.
        ts.imbue(std::locale::classic());
        ts << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S") << "."
           << std::setfill('0') << std::setw(6) << usec.count();
        return ts.str();
    }

    static std::string formatMessage(LogLevel aLevel,
                                     const std::string& aMessage) {
        return "[" + getCurrentTime() + "] [" + logLevelToString(aLevel) +
               "]\t" + aMessage;
    }

    void updateLowestLevel() {
        LogLevel lowest = m_consoleLevel;
        if (m_logFile && m_logFileLevel < lowest) {
            lowest = m_logFileLevel;
        }
        for (const auto& target : m_handlers) {
            if (target.level < lowest) {
                lowest = target.level;
            }
        }
        m_lowestLevel = lowest;
    }

    Mutex m_mutex;
    // Changes under the lock, read without it.
    SharedLevel m_lowestLevel{LogLevel::TRACE};
    LogLevel m_consoleLevel = LogLevel::TRACE;
    LogLevel m_logFileLevel = LogLevel::TRACE;
    std::unique_ptr<std::ofstream> m_logFile;
    std::vector<Target> m_handlers;
    std::size_t m_lastHandlerId = 0;
};
}  // namespace logger_with_mutex or logger_without_mutex

#pragma pop_macro("TRACE")
#pragma pop_macro("DEBUG")
#pragma pop_macro("INFO")
#pragma pop_macro("WARNING")
#pragma pop_macro("ERROR")
#pragma pop_macro("FATAL")

#ifndef LOGGER_NO_MACROS

#define LOG_ENABLE_FILE(aFile) Logger::getInstance().setLogFile(aFile)
#define LOG_DISABLE_FILE() Logger::getInstance().disableLogFile()

#define LOG_TRACE_MSG(aMsg) Logger::trace_msg(aMsg)
#define LOG_DEBUG_MSG(aMsg) Logger::debug_msg(aMsg)
#define LOG_INFO_MSG(aMsg) Logger::info_msg(aMsg)
#define LOG_WARNING_MSG(aMsg) Logger::warning_msg(aMsg)
#define LOG_ERROR_MSG(aMsg) Logger::error_msg(aMsg)
#define LOG_FATAL_MSG(aMsg) Logger::fatal_msg(aMsg)

#define LOG_TRACE Logger::trace()
#define LOG_DEBUG Logger::debug()
#define LOG_INFO Logger::info()
#define LOG_WARNING Logger::warning()
#define LOG_ERROR Logger::error()
#define LOG_FATAL Logger::fatal()

#endif  // LOGGER_NO_MACROS

#endif  // INCLUDE_LOGGER_HPP_
