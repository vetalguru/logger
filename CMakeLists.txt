cmake_minimum_required(VERSION 3.14)

project(logger
    VERSION 1.1.0
    DESCRIPTION "Logger for C++17 in one header"
    HOMEPAGE_URL "https://github.com/vetalguru/logger"
    LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(LOGGER_IS_TOP_LEVEL ON)
else()
    set(LOGGER_IS_TOP_LEVEL OFF)
endif()

# A project that uses the library gets only the library.
option(LOGGER_BUILD_TESTS "Build the tests, downloads GoogleTest" ${LOGGER_IS_TOP_LEVEL})
option(LOGGER_INSTALL "Add the installation rules" ${LOGGER_IS_TOP_LEVEL})

include(GNUInstallDirs)

# The first directory is for "logger.hpp", the second for "include/logger.hpp", as in version 1.0.
add_library(logger INTERFACE)
add_library(logger::logger ALIAS logger)
target_compile_features(logger INTERFACE cxx_std_17)
target_include_directories(logger INTERFACE
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/logger>)

if(LOGGER_BUILD_TESTS)
    enable_testing()
    add_subdirectory(test)
endif()

if(LOGGER_INSTALL)
    include(CMakePackageConfigHelpers)
    set(package_dir ${CMAKE_INSTALL_LIBDIR}/cmake/logger)

    install(FILES include/logger.hpp DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/logger)
    install(TARGETS logger EXPORT logger-targets)
    install(EXPORT logger-targets
        FILE logger-config.cmake
        NAMESPACE logger::
        DESTINATION ${package_dir})
    write_basic_package_version_file(${PROJECT_BINARY_DIR}/logger-config-version.cmake
        COMPATIBILITY SameMajorVersion ARCH_INDEPENDENT)
    install(FILES ${PROJECT_BINARY_DIR}/logger-config-version.cmake DESTINATION ${package_dir})
endif()
