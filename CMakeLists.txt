cmake_minimum_required(VERSION 3.22)
project(DarkBass VERSION 0.1.5 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(DARKBASS_JUCE_PATH "" CACHE PATH "Optional local JUCE checkout")
if(DARKBASS_JUCE_PATH)
    add_subdirectory("${DARKBASS_JUCE_PATH}" "${CMAKE_BINARY_DIR}/JUCE")
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.6 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()
set(plugin_formats VST3 Standalone)
if(APPLE)
    list(APPEND plugin_formats AU)
endif()
option(DARKBASS_BUILD_AAX "Build the AAX Native plugin (requires the Avid AAX SDK)" OFF)
set(DARKBASS_AAX_SDK_PATH "" CACHE PATH "Path to the extracted Avid AAX SDK")
if(DARKBASS_BUILD_AAX)
    if(NOT APPLE AND NOT WIN32)
        message(FATAL_ERROR "DarkBass AAX builds require macOS or Windows")
    endif()
    if(NOT DARKBASS_AAX_SDK_PATH)
        message(FATAL_ERROR "Set DARKBASS_AAX_SDK_PATH to the extracted Avid AAX SDK directory")
    endif()
    juce_set_aax_sdk_path("${DARKBASS_AAX_SDK_PATH}")
    list(APPEND plugin_formats AAX)
endif()
juce_add_plugin(DarkBass
    COMPANY_NAME "Moth Production"
    BUNDLE_ID "com.mothproduction.darkbass"
    PLUGIN_MANUFACTURER_CODE Moth
    PLUGIN_CODE Dkbs
    FORMATS ${plugin_formats}
    PRODUCT_NAME "DarkBass"
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Distortion
    AAX_CATEGORY Harmonic
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "DarkBass needs audio input access to process your instrument.")
juce_add_binary_data(DarkBassAssets HEADER_NAME DarkBassAssets.h NAMESPACE DarkBassAssets SOURCES
    "docs/ui/Footswitch-Free Marble Moth Pedal Design.png"
    Source/Assets/footswitch.png
    Source/Assets/oxanium_bold.ttf
    Source/Assets/barlow_condensed_medium.ttf)
target_sources(DarkBass PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_include_directories(DarkBass PUBLIC Source)
target_compile_definitions(DarkBass PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(DarkBass PRIVATE DarkBassAssets juce::juce_audio_utils juce::juce_dsp PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
option(DARKBASS_BUILD_TESTS "Build DSP and processor checks" ON)
if(DARKBASS_BUILD_TESTS)
    enable_testing()
    add_executable(DarkBassTests Tests/Tests.cpp Tests/UIandEq.cpp Tests/PedalSwitches.cpp)
    target_link_libraries(DarkBassTests PRIVATE DarkBass juce::juce_audio_utils juce::juce_dsp)
    add_test(NAME DarkBass.Tests COMMAND DarkBassTests)
    add_executable(DarkBassRender Tools/Analysis/Render.cpp)
    target_link_libraries(DarkBassRender PRIVATE DarkBass juce::juce_audio_utils juce::juce_dsp)
    add_executable(DarkBassSnapshot Tools/UI/Snapshot.cpp)
    target_link_libraries(DarkBassSnapshot PRIVATE DarkBass juce::juce_audio_utils juce::juce_dsp)
endif()
