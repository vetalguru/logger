# Changelog

## 1.1.0

Code written for 1.0.0 compiles as before.

### Fixed

- The header did not compile when `DEBUG`, `ERROR` or another name of a level was a macro, as with `-DDEBUG` or
  `<windows.h>`.
- It did not compile on Windows.
- `LOG_INFO << std::endl` did not compile.
- A log file that could not be opened turned off the one that worked.
- After a failed write, for example on a full disk, nothing was written to the file any more.
- A message from the destructor of a static object could use a logger that was already destroyed.
- Files of one program with and without `LOGGER_NO_THREAD_SUPPORT` had different classes with one name, which is
  undefined behavior. Now they have two separate loggers.
- With a global locale that groups digits the time was wrong, such as `12:00:00.123,456`.
- `#include "logger.hpp"` did not work with CMake, only `"include/logger.hpp"`. Now both do.
- The tests of the library were built in every project that used it.

### Added

- The lowest level for each output: `setConsoleLevel()` and the second parameter of `setLogFile()`.
- `addHandler()` and `removeHandler()` for other outputs.
- `isEnabled()`, and messages that no output takes are not formatted.
- `disableLogFile()`, which `LOG_DISABLE_FILE()` now calls.
- Second names for the levels, `LogLevel::Error` for `LogLevel::ERROR` and so on, for code where the first one is a
  macro.
- `LOGGER_NO_MACROS` for a program that needs the `LOG_*` names of `<syslog.h>`.
- The CMake target `logger::logger`, installation and a package for `find_package()`.
- An example, linters, more tests, and CI on Linux, macOS and Windows.

### Changed

- Logging never throws.

## 1.0.0

The first version.
