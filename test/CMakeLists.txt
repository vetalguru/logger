option(LOGGER_WARNINGS_AS_ERRORS "Treat compiler warnings in the tests as errors" OFF)

include(FetchContent)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
    URL_HASH SHA256=40d4ec942217dcc84a9ebe2a68584ada7d4a33a8ee958755763278ea1c5e18ff
)
FetchContent_MakeAvailable(googletest)
find_package(Threads REQUIRED)
include(GoogleTest)

function(logger_add_executable name)
    add_executable(${name} ${ARGN})
    target_link_libraries(${name} PRIVATE logger Threads::Threads)
    set_target_properties(${name} PROPERTIES CXX_EXTENSIONS OFF EXPORT_COMPILE_COMMANDS ON)
    if(MSVC)
        target_compile_options(${name} PRIVATE /W4 $<$<BOOL:${LOGGER_WARNINGS_AS_ERRORS}>:/WX>)
    else()
        target_compile_options(${name} PRIVATE
            -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Wold-style-cast
            $<$<BOOL:${LOGGER_WARNINGS_AS_ERRORS}>:-Werror>)
    endif()
endfunction()

function(logger_add_test name)
    logger_add_executable(${name} ${ARGN})
    target_link_libraries(${name} PRIVATE gtest gtest_main)
    gtest_discover_tests(${name} TEST_PREFIX "${name}.")
endfunction()

logger_add_test(test_logger_message test_logger_message.cpp)
logger_add_test(test_logger_stream test_logger_stream.cpp)
logger_add_test(test_logger_outputs test_logger_outputs.cpp)
logger_add_test(test_logger_macros test_logger_macros.cpp)
logger_add_test(test_logger_mutex test_logger_mutex.cpp)
logger_add_test(test_logger_no_mutex test_logger_no_mutex.cpp)
# Both variants of the logger in one program
logger_add_test(test_logger_mixed test_logger_mutex.cpp test_logger_no_mutex.cpp)

logger_add_executable(test_logger_exit test_logger_exit.cpp)
add_test(NAME test_logger_exit COMMAND test_logger_exit)
set_tests_properties(test_logger_exit PROPERTIES PASS_REGULAR_EXPRESSION "from a destructor after main")
