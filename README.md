# logger

A logger for C++17 in one header without dependencies: console, file and your own outputs, a level for each of them,
safe to use from several threads.

```cpp
#include "logger.hpp"

LOG_INFO << "Epoch " << 1 << " of " << 10;
LOG_ERROR_MSG("Can't open the model");
```

```text
[2026-12-24 20:15:42.031337] [INFO]	Epoch 1 of 10
[2026-12-24 20:15:42.031402] [ERROR]	Can't open the model
```

## Use it in a project

**With CMake, from GitHub:**

```cmake
include(FetchContent)
FetchContent_Declare(logger
    GIT_REPOSITORY https://github.com/vetalguru/logger
    GIT_TAG master) # better a tag or a commit, so that the library does not change by itself
FetchContent_MakeAvailable(logger)

target_link_libraries(my_program PRIVATE logger::logger)
```

A git submodule with `add_subdirectory()` works the same way. Your project gets the header only: no tests, no compiler
options.

**With CMake, installed:**

```sh
cmake -S . -B build -DLOGGER_BUILD_TESTS=OFF -DCMAKE_INSTALL_PREFIX=$HOME/.local
cmake --build build --target install
```

```cmake
find_package(logger 1.1 REQUIRED) # with -DCMAKE_PREFIX_PATH=$HOME/.local
target_link_libraries(my_program PRIVATE logger::logger)
```

**Without CMake:** copy [`logger.hpp`](include/logger.hpp).

[`example/`](example) is a complete project of this kind.

Needs C++17: GCC 10, Clang, Apple Clang or Visual Studio 2022. CMake 3.14 or newer.

## Messages

The levels are `TRACE`, `DEBUG`, `INFO`, `WARNING`, `ERROR` and `FATAL`. `FATAL` is only a level, it does not stop the
program.

| | Stream | Ready string |
| --- | --- | --- |
| Macro | `LOG_INFO << "x = " << x;` | `LOG_INFO_MSG(text);` |
| Function | `Logger::info() << "x = " << x;` | `Logger::info_msg(text);` |

Logging never throws. A message that no output takes is not formatted, but its arguments are still evaluated. If that is
expensive, ask first:

```cpp
if (Logger::getInstance().isEnabled(Logger::LogLevel::Debug)) {
    LOG_DEBUG << slowReport();
}
```

## Outputs

```cpp
using Level = Logger::LogLevel;
Logger& logger = Logger::getInstance();

// The console gets everything until you say otherwise. ERROR and FATAL go to the standard error.
logger.setConsoleLevel(Level::Info); // Level::Off for no console

// The file is continued, not overwritten. False means that it can't be opened.
bool opened = logger.setLogFile("program.log", Level::Debug); // without a level: everything
logger.disableLogFile();

// Anything else. The handler gets the complete line.
auto id = logger.addHandler([](const std::string& line) { sendToServer(line); }, Level::Error);
logger.removeHandler(id);
```

`LOG_ENABLE_FILE("program.log")` and `LOG_DISABLE_FILE()` are short forms for the file.

Handlers are called one at a time, under the lock of the logger. A handler must not log or change the logger, that would
be a deadlock.

## Settings

Define these for the whole program, for example with `target_compile_definitions()`:

| Macro | Effect |
| --- | --- |
| `LOGGER_NO_THREAD_SUPPORT` | No mutex, for a program with a single thread |
| `LOGGER_NO_MACROS` | No `LOG_*` macros, only the functions. `<syslog.h>` has its own `LOG_INFO`, `LOG_DEBUG` and `LOG_WARNING` |

Where `ERROR` or `DEBUG` is a macro of other code, as after `<windows.h>`, write `LogLevel::Error` instead of
`LogLevel::ERROR`. They are the same value.

## Build and test

```sh
cmake -S . -B build
cmake --build build
(cd build && ctest)
```

The tests download GoogleTest. CI also runs:

| What | How |
| --- | --- |
| clang-format, clang-tidy, cppcheck, cpplint, shellcheck, yamllint | `tools/lint.sh <build directory configured with clang>` |
| Use from another project, in each of the ways above | `tools/check_package.sh` |
| AddressSanitizer, UndefinedBehaviorSanitizer, ThreadSanitizer, line coverage of 100 % | see [`ci.yml`](.github/workflows/ci.yml) |
| Linux, macOS and Windows | see [`ci.yml`](.github/workflows/ci.yml) |

## License

[MIT](LICENSE)
