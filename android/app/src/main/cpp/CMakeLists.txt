cmake_minimum_required(VERSION 3.22.1)
project(ai2048_jni LANGUAGES CXX)

if(NOT DEFINED AI2048_ROOT)
    message(FATAL_ERROR "AI2048_ROOT is required (passed by Gradle)")
endif()

set(AI2048_BUILD_DESKTOP_TOOLS OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
add_subdirectory("${AI2048_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/engine")

add_library(ai2048_jni SHARED jni_bridge.cpp)
target_include_directories(ai2048_jni PRIVATE "${AI2048_ROOT}/src")
target_link_libraries(
    ai2048_jni
    PRIVATE ai2048_session ai2048_protocol ai2048_ai ai2048_core
)
target_compile_options(ai2048_jni PRIVATE -O2)
target_compile_definitions(ai2048_jni PRIVATE AI2048_ENABLE_AI=$<BOOL:${AI2048_ENABLE_AI}>)
