cmake_minimum_required(VERSION 3.31.6)

project(ai2048 VERSION 0.1.0 LANGUAGES CXX)

option(AI2048_BUILD_DESKTOP_TOOLS "Build Windows bench/CLI/host tools and tests" ON)
option(AI2048_ENABLE_AI "Build first-party move AI and the TDL bridge" ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(CTest)
find_package(Threads REQUIRED)

add_library(ai2048_compile_options INTERFACE)
target_compile_options(
  ai2048_compile_options
  INTERFACE
    $<$<CXX_COMPILER_ID:GNU>:-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Werror>
    $<$<CXX_COMPILER_ID:Clang,AppleClang>:-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Werror>
)

if(ANDROID)
  # Gradle's debug variant passes "-g" without any optimization level. Only the JNI wrapper had
  # -O2, leaving core/AI/session compiled at -O0: hard+expert took 0.3-0.9 s per move on an Android
  # 14 emulator while the optimized desktop build takes a few milliseconds. Keep debug symbols and
  # assertions, but optimize the first-party engine at the Release level in Android debug builds.
  target_compile_options(ai2048_compile_options INTERFACE $<$<CONFIG:Debug>:-O2>)
endif()

if(AI2048_BUILD_DESKTOP_TOOLS AND NOT AI2048_ENABLE_AI)
  message(FATAL_ERROR "Desktop tools/tests require AI2048_ENABLE_AI=ON; Android noai builds disable both.")
endif()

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

if(AI2048_ENABLE_AI)
  add_library(ai2048_tdl2048_bridge STATIC src/ai/tdl2048_upstream_bridge.cpp)
  target_include_directories(ai2048_tdl2048_bridge PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
  target_link_libraries(ai2048_tdl2048_bridge PRIVATE Threads::Threads)
  target_compile_definitions(ai2048_tdl2048_bridge PRIVATE COMMIT_ID=a99f620)
  # Upstream is research code (MIT, vendored with a minimal Android/Clang compatibility patch);
  # do not force our strict first-party flags on it.
  target_compile_options(ai2048_tdl2048_bridge PRIVATE -w)
  # The upstream search is performance-critical too; Debug builds otherwise compile it at -O0.
  target_compile_options(ai2048_tdl2048_bridge PRIVATE $<$<CONFIG:Debug>:-O2>)
  if(ANDROID)
    # Android libc++ rejects the upstream's std-trait specializations unless this legacy warning is
    # relaxed, and the x86 NDK clang lacks the x86rotate builtins used by its fast path. Shared
    # memory is a Linux multi-process training optimization; Android loads weights into the app
    # process and uses the heap.
    target_compile_definitions(
      ai2048_tdl2048_bridge PRIVATE NOSHM PREFER_GENERAL_INSTRUCTIONS
    )
    target_compile_options(ai2048_tdl2048_bridge PRIVATE -Wno-invalid-specialization)
    target_link_libraries(ai2048_tdl2048_bridge PUBLIC android)
  endif()
endif()

add_library(
  ai2048_ai
  STATIC
    src/ai/adversarial_spawner.cpp
    src/ai/board_evaluation.cpp
)
target_include_directories(ai2048_ai PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(ai2048_ai PUBLIC ai2048_core ai2048_compile_options)
if(AI2048_ENABLE_AI)
  target_sources(
    ai2048_ai
    PRIVATE
      src/ai/adversarial_advisor.cpp
      src/ai/baseline_advisor.cpp
      src/ai/greedy_advisor.cpp
      src/ai/hell_exact_advisor.cpp
      src/ai/hard_hybrid_advisor.cpp
      src/ai/policy_expectimax_advisor.cpp
      src/ai/strong_board_evaluation.cpp
      src/ai/tdl_adaptive_advisor.cpp
      src/ai/tdl2048_advisor.cpp
  )
  target_link_libraries(ai2048_ai PUBLIC ai2048_tdl2048_bridge)
endif()

if(AI2048_BUILD_DESKTOP_TOOLS)
  add_library(
    ai2048_bench
    STATIC
      src/bench/benchmark.cpp
      src/bench/platform_windows.cpp
      src/bench/report.cpp
      src/bench/seeds.cpp
  )
  target_include_directories(ai2048_bench PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
  target_link_libraries(ai2048_bench PUBLIC ai2048_core ai2048_ai ai2048_compile_options)
  if(WIN32)
    target_link_libraries(ai2048_bench PRIVATE bcrypt psapi)
  endif()
endif()

add_library(ai2048_protocol STATIC src/protocol/protocol.cpp)
target_include_directories(ai2048_protocol PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(ai2048_protocol PUBLIC ai2048_core ai2048_compile_options)

add_library(ai2048_session STATIC src/session/game_session.cpp)
target_include_directories(ai2048_session PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(ai2048_session PUBLIC ai2048_protocol ai2048_ai ai2048_core ai2048_compile_options)
target_compile_definitions(ai2048_session PRIVATE AI2048_ENABLE_AI=$<BOOL:${AI2048_ENABLE_AI}>)

if(WIN32 AND AI2048_BUILD_DESKTOP_TOOLS)
  add_executable(ai2048_host src/host/main.cpp)
  set_target_properties(ai2048_host PROPERTIES OUTPUT_NAME "ai2048-host")
  target_link_libraries(
    ai2048_host
    PRIVATE ai2048_session ai2048_protocol ai2048_ai ai2048_core ai2048_compile_options Threads::Threads ws2_32 bcrypt
  )

  set(AI2048_LAUNCHER_ICON "${CMAKE_CURRENT_SOURCE_DIR}/assets/icon/ai2048.ico")
  configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/src/desktop/launcher.rc.in"
    "${CMAKE_CURRENT_BINARY_DIR}/launcher.rc"
    @ONLY
  )
  add_executable(
    ai2048_launcher
    WIN32
      src/desktop/launcher.cpp
      "${CMAKE_CURRENT_BINARY_DIR}/launcher.rc"
  )
  set_target_properties(ai2048_launcher PROPERTIES OUTPUT_NAME "AI-2048-2")
  target_link_libraries(ai2048_launcher PRIVATE shell32 user32 gdi32 ws2_32 advapi32)
endif()

if(AI2048_BUILD_DESKTOP_TOOLS)
  set(AI2048_GIT_COMMIT "unknown")
  execute_process(
    COMMAND git rev-parse --short HEAD
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    OUTPUT_VARIABLE AI2048_GIT_COMMIT
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
  )
  execute_process(
    COMMAND git status --porcelain
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    OUTPUT_VARIABLE AI2048_GIT_STATUS
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
  )
  if(NOT AI2048_GIT_STATUS STREQUAL "")
    string(APPEND AI2048_GIT_COMMIT "+dirty")
  endif()

  add_executable(ai2048_cli src/cli/main.cpp)
  set_target_properties(ai2048_cli PROPERTIES OUTPUT_NAME "ai2048-cli")
  target_link_libraries(ai2048_cli PRIVATE ai2048_bench ai2048_ai ai2048_core ai2048_compile_options)
  target_compile_definitions(
    ai2048_cli
    PRIVATE
      AI2048_APP_VERSION="${PROJECT_VERSION}"
      AI2048_GIT_COMMIT="${AI2048_GIT_COMMIT}"
      AI2048_BUILD_TYPE="${CMAKE_BUILD_TYPE}"
  )
endif()

if(BUILD_TESTING AND AI2048_BUILD_DESKTOP_TOOLS)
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
    tests/core/move_trace_test.cpp
    tests/core/rng_test.cpp
    tests/core/rules_test.cpp
    tests/core/spawn_policy_test.cpp
  )
  target_link_libraries(
    ai2048_core_tests
    PRIVATE ai2048_core GTest::gtest_main ai2048_compile_options
  )
  # Manual weight-dependent smoke/benchmark tool: not registered in CTest because the 805 MB
  # weights live outside the repo. Run after passing the weight path explicitly.
  add_executable(ai2048_tdl_weight_smoke tests/ai/tdl2048_weight_smoke.cpp)
  target_link_libraries(
    ai2048_tdl_weight_smoke
    PRIVATE ai2048_ai ai2048_core ai2048_compile_options
  )
  add_executable(
    ai2048_bench_tests
    tests/ai/adversarial_test.cpp
    tests/ai/baseline_advisor_test.cpp
    tests/ai/hell_exact_advisor_test.cpp
    tests/ai/policy_expectimax_advisor_test.cpp
    tests/ai/strong_board_evaluation_test.cpp
    tests/bench/bench_test.cpp
  )
  target_link_libraries(
    ai2048_bench_tests
    PRIVATE ai2048_bench GTest::gtest_main ai2048_compile_options
  )
  add_executable(ai2048_protocol_tests tests/protocol/protocol_test.cpp)
  target_link_libraries(
    ai2048_protocol_tests
    PRIVATE ai2048_protocol GTest::gtest_main ai2048_compile_options
  )
  add_executable(ai2048_session_tests tests/session/game_session_test.cpp)
  target_link_libraries(
    ai2048_session_tests
    PRIVATE ai2048_session GTest::gtest_main ai2048_compile_options
  )

  include(GoogleTest)
  gtest_discover_tests(ai2048_kit_tests)
  gtest_discover_tests(ai2048_core_tests)
  gtest_discover_tests(ai2048_bench_tests)
  gtest_discover_tests(ai2048_protocol_tests)
  gtest_discover_tests(ai2048_session_tests)
endif()
