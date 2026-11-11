cmake_minimum_required(VERSION 3.25)

# macOS: record the active SDK (-isysroot) in every compile command, so that tools
# reading compile_commands.json (clang-tidy, clangd) use the same system headers
# as Apple Clang. Must be set before project().
if(CMAKE_HOST_APPLE AND NOT DEFINED CMAKE_OSX_SYSROOT)
    set(CMAKE_OSX_SYSROOT macosx CACHE STRING "macOS SDK used for building")
endif()

project(RobotStudio
    VERSION 0.1.0
    DESCRIPTION "Lightweight cross-platform robot configuration, calibration and visualization tool"
    LANGUAGES CXX
)

# Refuse in-source builds: build output must never mix with source files.
if(PROJECT_SOURCE_DIR STREQUAL PROJECT_BINARY_DIR)
    message(FATAL_ERROR
        "In-source builds are not allowed.\n"
        "Use: cmake -S . -B build\n"
        "Then delete CMakeCache.txt and CMakeFiles/ from the source folder.")
endif()

# C++ language settings for the whole project.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)   # fail instead of silently falling back to an older standard
set(CMAKE_CXX_EXTENSIONS OFF)         # -std=c++20, not -std=gnu++20 (portable code only)

# Generate build/compile_commands.json for editor tooling (clangd, clang-tidy).
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Project-wide CMake helpers live in cmake/.
list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")
include(CompilerWarnings)
include(Sanitizers)

# Tests are built by default when Robot Studio is the top-level project,
# and skipped when it is embedded in another project.
option(ROBOT_STUDIO_BUILD_TESTS "Build Robot Studio unit tests" ${PROJECT_IS_TOP_LEVEL})

# Test infrastructure must exist before any library adds its tests.
if(ROBOT_STUDIO_BUILD_TESTS)
    enable_testing()
    find_package(GTest CONFIG REQUIRED)
    include(GoogleTest)   # provides gtest_discover_tests()
endif()

add_subdirectory(libs)
add_subdirectory(tools/toolchain_probe)

if(ROBOT_STUDIO_BUILD_TESTS)
    add_subdirectory(tests)
endif()
