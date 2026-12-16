# -----------------------------------------------------------------------------------------
#   author          : Kutay Coskuner
#   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
#   last update     : 2026-12-15
#   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
#                     Check outputs before relying on them.
# -----------------------------------------------------------------------------------------
# CMakeLists.txt -- top-level build of the alternum image viewer; open this file in Qt Creator.
#
# Requires: CMake 3.21+, a C++20 compiler, Qt 6.5+ (Widgets, Svg, Network, Test) built for that compiler.
# CMake finds Qt through CMAKE_PREFIX_PATH: Qt Creator's kit sets it, on the command line
# CMakeUserPresets.json does (see CMakeUserPresets.json.example).

cmake_minimum_required(VERSION 3.21)

project(alternum
    VERSION 0.18.4
    DESCRIPTION "Image viewer"
    HOMEPAGE_URL "https://github.com/kutaycoskuner/alternum"
    LANGUAGES CXX)

# Date of this version, shown in Help > About; change it together with VERSION.
set(ALTERNUM_UPDATED "2026-12-16")

# GitHub owner/name; the update check asks this repository for its newest release.
set(ALTERNUM_REPOSITORY "kutaycoskuner/alternum")

# The resource compiler builds the .exe icon (src/alternum.rc.in); Windows only.
if(WIN32)
    enable_language(RC)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)  # defines BUILD_TESTING (ON by default)

# Svg isn't linked: its plugin draws the bundled .svg icons at runtime, so a missing
# package should stop the build here instead of showing blank icons.
find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Svg Network)
qt_standard_project_setup()

# Linked by every target, so the warning level is set in one place.
add_library(alternum_warnings INTERFACE)
if(MSVC)
    target_compile_options(alternum_warnings INTERFACE /W4 /permissive-)
else()
    target_compile_options(alternum_warnings INTERFACE -Wall -Wextra -Wpedantic)
endif()

add_subdirectory(src)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
