# Copyright (c) 2026 Timur Maisuradze, SIA SixStarAudio
# SPDX-License-Identifier: MIT
cmake_minimum_required(VERSION 3.22)
project(space_enhancer VERSION 1.0.0 LANGUAGES C CXX)

# An existing JUCE checkout is used with -DFETCHCONTENT_SOURCE_DIR_JUCE=/path/to/JUCE.
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.9
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

set(FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND FORMATS AU)
endif()

juce_add_plugin(SpaceEnhancer
    COMPANY_NAME "SixStarAudio"
    COMPANY_WEBSITE "https://sixstaraudio.com"
    PRODUCT_NAME "Space Enhancer OSS"
    BUNDLE_ID com.sixstaraudio.spaceenhancer.oss
    PLUGIN_MANUFACTURER_CODE SxSa
    PLUGIN_CODE Seos
    FORMATS ${FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    VST3_CATEGORIES Fx Dynamics
    AU_MAIN_TYPE kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(SpaceEnhancerFonts SOURCES
    plugin/fonts/Orbitron-Black.ttf
    plugin/fonts/Geist-Regular.ttf
    plugin/fonts/Geist-SemiBold.ttf)

target_sources(SpaceEnhancer PRIVATE
    dsp/space_enhancer.cpp
    plugin/Processor.cpp
    plugin/Editor.cpp)
target_include_directories(SpaceEnhancer PRIVATE dsp)
target_compile_definitions(SpaceEnhancer PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(SpaceEnhancer
    PRIVATE SpaceEnhancerFonts juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
