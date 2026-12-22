cmake_minimum_required(VERSION 3.22)
project(Spliffly VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

if(MSVC)
  add_compile_options(/utf-8)
endif()

add_library(spliffly_engine STATIC
  src/engine/Engine.cpp
  src/engine/Fft.cpp
  src/engine/ResonatorBank.cpp
  src/engine/Scale.cpp
  src/engine/SpectralTuner.cpp
  src/engine/VisualFeed.cpp)
target_include_directories(spliffly_engine PUBLIC src)
target_compile_options(spliffly_engine PRIVATE $<IF:$<CXX_COMPILER_ID:MSVC>,/W4,-Wall;-Wextra>)

add_executable(spliffly_render tools/render.cpp)
target_link_libraries(spliffly_render PRIVATE spliffly_engine)

include(FetchContent)
FetchContent_Declare(Catch2 GIT_REPOSITORY https://github.com/catchorg/Catch2.git GIT_TAG v3.8.1 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(Catch2)

enable_testing()
add_executable(spliffly_tests
  tests/EngineTests.cpp
  tests/ScaleTests.cpp
  tests/SpectralTunerTests.cpp)
target_link_libraries(spliffly_tests PRIVATE spliffly_engine Catch2::Catch2WithMain)
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)
catch_discover_tests(spliffly_tests)
