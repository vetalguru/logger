# A project of its own that uses the library. Copy the lines between find_package() and target_link_libraries().
cmake_minimum_required(VERSION 3.14)
project(logger_example LANGUAGES CXX)

# The installed library, if there is one, otherwise the sources from GitHub.
find_package(logger 1.1 CONFIG QUIET)
if(NOT logger_FOUND)
    include(FetchContent)
    FetchContent_Declare(logger
        GIT_REPOSITORY https://github.com/vetalguru/logger
        GIT_TAG master) # better a tag or a commit, so that the library does not change by itself
    FetchContent_MakeAvailable(logger)
endif()

find_package(Threads REQUIRED) # for the threads of the example itself

add_executable(example main.cpp)
target_link_libraries(example PRIVATE logger::logger Threads::Threads)
