# Copyright (c) 2026 Omnico Audio. All rights reserved.
cmake_minimum_required(VERSION 3.22)

# The version names the plugin and its IDs, as in Pullup, Nodal and Mobius Selecta: each major.minor version is its
# own plugin ("Polly Selecta 0.4") with its own code and bundle ID, so versions install side by side.
set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "Minimum macOS version")
project(PollySelecta VERSION 0.4.0 LANGUAGES C CXX)
set(PL_VERSION_SHORT "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}")
set(PL_PRODUCT_NAME "Polly Selecta ${PL_VERSION_SHORT}")
set(_digits "0123456789abcdefghijklmnopqrstuvwxyz")
string(SUBSTRING "${_digits}" ${PROJECT_VERSION_MAJOR} 1 _major)
string(SUBSTRING "${_digits}" ${PROJECT_VERSION_MINOR} 1 _minor)
set(PL_PLUGIN_CODE "Po${_major}${_minor}")
file(WRITE "${CMAKE_BINARY_DIR}/pl_version.txt" "${PL_VERSION_SHORT}")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
    add_compile_options(/utf-8)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang") # build logs are public, so warnings mustn't quote selecta-core's code
    add_compile_options(-fno-caret-diagnostics)
else()
    add_compile_options(-fno-diagnostics-show-caret)
endif()

option(PL_BUILD_PLUGIN "Build the JUCE plugin (needs JUCE)" ON)
option(PL_BUILD_TESTS "Build the tests" ON)
set(PL_JUCE_DIR "" CACHE PATH "Local JUCE checkout. Empty = download 9.0.7.")
set(SELECTA_CLAP_DIR "" CACHE PATH "Local clap-juce-extensions checkout. Empty = download.")

if(PL_BUILD_TESTS)
    enable_testing()
endif()

# The shared Selecta engines. They live in the private repo Omnico-Audio/selecta-core and are never committed here.
# Change them there, then move this line to the new commit (the build on GitHub reads it too).
set(SELECTA_CORE_COMMIT 532e0357a1ce50ebc6ef78f4a29842e42182db03) # 0.1.0
set(SELECTA_CORE_DIR "" CACHE PATH "Local selecta-core checkout. Empty = third_party/selecta-core if it's there, else download with your own GitHub access.")
set(SELECTA_BUILD_TESTS ${PL_BUILD_TESTS} CACHE BOOL "" FORCE)
if(SELECTA_CORE_DIR)
    set(_selecta_core "${SELECTA_CORE_DIR}")
elseif(EXISTS "${CMAKE_SOURCE_DIR}/third_party/selecta-core/CMakeLists.txt")
    set(_selecta_core "${CMAKE_SOURCE_DIR}/third_party/selecta-core")
else()
    include(FetchContent)
    FetchContent_Declare(selecta_core_src GIT_REPOSITORY https://github.com/Omnico-Audio/selecta-core.git GIT_TAG ${SELECTA_CORE_COMMIT} SOURCE_SUBDIR do-not-add)
    FetchContent_MakeAvailable(selecta_core_src)
    set(_selecta_core "${selecta_core_src_SOURCE_DIR}")
endif()
add_subdirectory("${_selecta_core}" selecta-core)
include("${_selecta_core}/cmake/SelectaPlugin.cmake")

# Polly's own engine, library and kit: plain C++, no JUCE
add_library(polly_core STATIC Source/engine/PollyEngine.cpp Source/engine/Presets.cpp Source/engine/Kit.cpp Source/engine/BarPlan.cpp)
target_include_directories(polly_core PUBLIC Source/engine)
target_link_libraries(polly_core PUBLIC selecta::core)
set_target_properties(polly_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(NOT MSVC)
    target_compile_options(polly_core PRIVATE -Wall -Wextra -Wshadow)
endif()
if(PL_BUILD_TESTS)
    add_executable(polly_golden tests/EngineGolden.cpp)
    target_link_libraries(polly_golden PRIVATE polly_core)
    add_test(NAME engine_matches_prototype COMMAND polly_golden ${CMAKE_SOURCE_DIR})
endif()

# ---------------------------------------------------------------------------
if(PL_BUILD_PLUGIN)
    include(FetchContent)
    if(PL_JUCE_DIR)
        add_subdirectory(${PL_JUCE_DIR} JUCE EXCLUDE_FROM_ALL)
    else()
        FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 9.0.7 GIT_SHALLOW TRUE)
        FetchContent_MakeAvailable(JUCE)
    endif()

    selecta_formats(formats)
    juce_add_plugin(PollySelecta
        COMPANY_NAME "Omnico Audio"
        BUNDLE_ID com.omnicoaudio.pollyselecta.v${PROJECT_VERSION_MAJOR}-${PROJECT_VERSION_MINOR}
        VERSION ${PROJECT_VERSION}
        DESCRIPTION "Drum sequencer where every lane has its own clock"
        PLUGIN_MANUFACTURER_CODE Omni
        PLUGIN_CODE ${PL_PLUGIN_CODE}
        FORMATS ${formats}
        PRODUCT_NAME "${PL_PRODUCT_NAME}"
        PLUGIN_NAME "${PL_PRODUCT_NAME}"
        IS_SYNTH TRUE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT TRUE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE
        VST3_CATEGORIES Instrument Drum)
    juce_add_binary_data(polly_data HEADER_NAME PollyData.h NAMESPACE PollyData SOURCES presets/presets.json)
    target_sources(PollySelecta PRIVATE Source/plugin/PluginProcessor.cpp Source/plugin/PluginEditor.cpp Source/plugin/LanesView.cpp Source/plugin/Pane.cpp Source/plugin/Browser.cpp)
    target_include_directories(PollySelecta PRIVATE Source/plugin)
    target_compile_definitions(PollySelecta PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_MODAL_LOOPS_PERMITTED=1) # only so the tests can run a message loop; the plugin never opens a modal loop
    if(UNIX AND NOT APPLE)
        target_compile_definitions(PollySelecta PUBLIC JUCE_ALSA=0 JUCE_JACK=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XINPUT=0 JUCE_USE_XRENDER=0)
    endif()
    target_link_libraries(PollySelecta
        PRIVATE polly_core polly_data juce::juce_audio_utils juce::juce_audio_formats
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
    selecta_add_juce_layer(PollySelecta)
    selecta_add_clap(PollySelecta "com.omnicoaudio.pollyselecta.v${PROJECT_VERSION_MAJOR}-${PROJECT_VERSION_MINOR}")

    if(PL_BUILD_TESTS)
        add_executable(polly_plugin_tests tests/PluginTests.cpp)
        target_include_directories(polly_plugin_tests PRIVATE $<TARGET_PROPERTY:PollySelecta,INCLUDE_DIRECTORIES>)
        target_compile_definitions(polly_plugin_tests PRIVATE $<TARGET_PROPERTY:PollySelecta,COMPILE_DEFINITIONS>)
        target_link_libraries(polly_plugin_tests PRIVATE PollySelecta polly_core polly_data)
        add_test(NAME plugin COMMAND polly_plugin_tests)
    endif()
endif()
