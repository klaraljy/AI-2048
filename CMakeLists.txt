cmake_minimum_required(VERSION 3.31.6)

project(ai2048 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(CTest)

add_library(ai2048_compile_options INTERFACE)
target_compile_options(
  ai2048_compile_options
  INTERFACE
    $<$<CXX_COMPILER_ID:GNU>:-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Werror>
    $<$<CXX_COMPILER_ID:Clang,AppleClang>:-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Werror>
)

# KIT smoke target: proves the toolchain/gates before product code exists.
add_library(ai2048_kit_probe STATIC src/kit/kit_probe.cpp)
target_include_directories(ai2048_kit_probe PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(ai2048_kit_probe PRIVATE ai2048_compile_options)

add_library(
  ai2048_core
  STATIC
    src/core/board.cpp
    src/core/game.cpp
    src/core/rules.cpp
    src/core/ruleset.cpp
    src/core/spawn_policy.cpp
)
target_include_directories(ai2048_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(ai2048_core PUBLIC ai2048_compile_options)

if(BUILD_TESTING)
  include(FetchContent)

  FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
    URL_HASH SHA256=40d4ec942217dcc84a9ebe2a68584ada7d4a33a8ee958755763278ea1c5e18ff
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
  )
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(googletest)

  add_executable(ai2048_kit_tests tests/kit/smoke_test.cpp)
  target_link_libraries(
    ai2048_kit_tests
    PRIVATE ai2048_kit_probe GTest::gtest_main ai2048_compile_options
  )
  add_executable(
    ai2048_core_tests
    tests/core/game_test.cpp
    tests/core/rng_test.cpp
    tests/core/rules_test.cpp
    tests/core/spawn_policy_test.cpp
  )
  target_link_libraries(
    ai2048_core_tests
    PRIVATE ai2048_core GTest::gtest_main ai2048_compile_options
  )

  include(GoogleTest)
  gtest_discover_tests(ai2048_kit_tests)
  gtest_discover_tests(ai2048_core_tests)
endif()
