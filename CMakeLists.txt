cmake_minimum_required(VERSION 3.22)
project(Spliffly VERSION 0.1.0 LANGUAGES C CXX)
if(APPLE)
  enable_language(OBJC OBJCXX)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

if(MSVC)
  add_compile_options(/utf-8)
endif()

option(SPLIFFLY_LTO "Optimiza en el enlazado" OFF)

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
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 9.0.7 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(Catch2 JUCE)

juce_add_binary_data(spliffly_assets
  HEADER_NAME SplifflyAssets.h
  NAMESPACE assets
  SOURCES
    assets/Archivo-ExpandedBold.ttf
    assets/Archivo-Medium.ttf
    assets/Archivo-SemiBold.ttf)
set_target_properties(spliffly_assets PROPERTIES POSITION_INDEPENDENT_CODE ON)

add_library(spliffly_plugin_code INTERFACE)
target_sources(spliffly_plugin_code INTERFACE
  src/plugin/Parameters.cpp
  src/plugin/Processor.cpp
  src/ui/Character.cpp
  src/ui/Controls.cpp
  src/ui/Editor.cpp
  src/ui/SpectrumView.cpp
  src/ui/Theme.cpp
  src/ui/VisualState.cpp
  src/ui/Wheel.cpp)
target_compile_definitions(spliffly_plugin_code INTERFACE
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(spliffly_plugin_code INTERFACE
  spliffly_assets
  spliffly_engine
  juce::juce_audio_utils
  juce::juce_recommended_config_flags)
if(SPLIFFLY_LTO)
  target_link_libraries(spliffly_plugin_code INTERFACE juce::juce_recommended_lto_flags)
endif()

juce_add_plugin(Spliffly
  PRODUCT_NAME "Spliffly"
  COMPANY_NAME "Spliffly"
  BUNDLE_ID com.spliffly.plugin
  PLUGIN_MANUFACTURER_CODE Splf
  PLUGIN_CODE Spl1
  FORMATS VST3 Standalone
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT FALSE
  VST3_CATEGORIES Fx "Pitch Shift"
  MICROPHONE_PERMISSION_ENABLED TRUE
  MICROPHONE_PERMISSION_TEXT "Spliffly procesa el audio de la entrada elegida."
  COPY_PLUGIN_AFTER_BUILD FALSE)
target_sources(Spliffly PRIVATE src/plugin/Entry.cpp)
target_link_libraries(Spliffly PRIVATE spliffly_plugin_code)

enable_testing()
add_executable(spliffly_tests
  tests/EngineTests.cpp
  tests/ScaleTests.cpp
  tests/SpectralTunerTests.cpp)
target_link_libraries(spliffly_tests PRIVATE spliffly_engine Catch2::Catch2WithMain)
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)
catch_discover_tests(spliffly_tests)

juce_add_console_app(spliffly_plugin_tests PRODUCT_NAME "spliffly_plugin_tests")
target_sources(spliffly_plugin_tests PRIVATE
  tests/CharacterTests.cpp
  tests/PluginTestsMain.cpp
  tests/ProcessorTests.cpp
  tests/UiTests.cpp)
target_link_libraries(spliffly_plugin_tests PRIVATE spliffly_plugin_code Catch2::Catch2)
catch_discover_tests(spliffly_plugin_tests)

juce_add_console_app(spliffly_snapshots PRODUCT_NAME "spliffly_snapshots")
target_sources(spliffly_snapshots PRIVATE tools/snapshots.cpp)
target_link_libraries(spliffly_snapshots PRIVATE spliffly_plugin_code)
