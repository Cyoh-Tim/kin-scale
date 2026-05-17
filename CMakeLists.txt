cmake_minimum_required(VERSION 3.28)
project(FamilyDistanceEngine VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ── Build options ─────────────────────────────────────────────────────────────
option(BUILD_TESTS  "Build unit tests" ON)
option(BUILD_CLI    "Build CLI binary" ON)

# ── External deps via FetchContent (cmake built-in, no CPM needed) ────────────
include(FetchContent)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG        v3.11.3
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(nlohmann_json)

FetchContent_Declare(
    doctest
    GIT_REPOSITORY https://github.com/doctest/doctest.git
    GIT_TAG        v2.4.11
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(doctest)

# ── Core engine library ───────────────────────────────────────────────────────
file(GLOB_RECURSE ENGINE_SOURCES
    src/engine/*.cpp
    src/input/*.cpp
    src/output/*.cpp
    src/db/*.cpp)

add_library(fde_core STATIC ${ENGINE_SOURCES})
target_include_directories(fde_core PUBLIC include)
target_link_libraries(fde_core PUBLIC nlohmann_json::nlohmann_json)

# ── CLI binary ────────────────────────────────────────────────────────────────
if(BUILD_CLI)
    add_executable(fde_cli src/main.cpp)
    target_link_libraries(fde_cli PRIVATE fde_core)
endif()

# ── Tests ─────────────────────────────────────────────────────────────────────
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
