#!/usr/bin/env bash
# Uses the library from another project in each way that README.md describes. The example is that project.
#
# Usage: tools/check_package.sh   (CMAKE and CXX choose the programs)
set -euo pipefail
source_dir="$(realpath "$(dirname "$0")/..")"
cmake="${CMAKE:-cmake}"
work="$(mktemp -d)"
trap 'rm -r "$work"' EXIT
cd "$work"

quiet() {
    "$@" >log 2>&1 || { cat log; return 1; }
}

# The program must succeed, and its file must have all the messages.
check() {
    rm -f example.log
    "$1" >output 2>&1
    grep -qx "Errors: 1" output
    test "$(cut -f 2 example.log | md5sum)" = "$(printf '%s\n' "Only in the file: 42" "The console and the file" \
        "The standard error, the file and the handler" "From another thread" | md5sum)"
}

echo "1. Installed, with find_package()"
quiet "$cmake" -S "$source_dir" -B library -DLOGGER_BUILD_TESTS=OFF -DCMAKE_INSTALL_PREFIX="$work/prefix"
quiet "$cmake" --build library --target install
quiet "$cmake" -S "$source_dir/example" -B installed -DCMAKE_PREFIX_PATH="$work/prefix"
quiet "$cmake" --build installed
grep -q "^logger_DIR:PATH=$work/prefix/" installed/CMakeCache.txt # the package was found, not downloaded
check installed/example

echo "2. From the sources, with FetchContent"
quiet "$cmake" -S "$source_dir/example" -B fetched -DCMAKE_DISABLE_FIND_PACKAGE_logger=ON \
    -DFETCHCONTENT_SOURCE_DIR_LOGGER="$source_dir" -DCMAKE_INSTALL_PREFIX="$work/foreign"
quiet "$cmake" --build fetched
check fetched/example
# Nothing but the library may get into the other project.
"$cmake" --build fetched --target install >log 2>&1 || true # fails if there are no rules, which is right
test ! -e "$work/foreign"
test -z "$(find fetched -name '*gtest*')"

echo "3. As a submodule of a project written for version 1.0"
mkdir -p old/thirdparty
ln -s "$source_dir" old/thirdparty/logger
cat >old/CMakeLists.txt <<'END'
cmake_minimum_required(VERSION 3.14)
project(old LANGUAGES CXX)
set(LOGGER_BUILD_TESTS OFF CACHE BOOL "Build the tests of the logger" FORCE)
add_subdirectory(thirdparty/logger)
add_executable(old main.cpp)
target_link_libraries(old PRIVATE logger)
END
cat >old/main.cpp <<'END'
#include "include/logger.hpp"
int main() {
    LOG_ENABLE_FILE("old.log");
    LOG_INFO << "Epoch " << 1;
    LOG_ERROR << "Error";
    LOG_DISABLE_FILE();
    return Logger::LogLevel::ERROR > Logger::LogLevel::DEBUG ? 0 : 1;
}
END
quiet "$cmake" -S old -B old/build
quiet "$cmake" --build old/build
quiet old/build/old
test "$(wc -l <old.log)" = 2

echo "4. The header alone"
mkdir alone
cp "$source_dir/include/logger.hpp" "$source_dir/example/main.cpp" alone
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -pthread -Ialone alone/main.cpp -o alone/example
check alone/example
