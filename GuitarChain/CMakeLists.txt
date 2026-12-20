cmake_minimum_required(VERSION 3.22)
project(GuitarChain VERSION 0.2.0)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(GuitarChain
    COMPANY_NAME "GuitarChain"
    PLUGIN_MANUFACTURER_CODE Gcha
    PLUGIN_CODE Gc01
    FORMATS VST3 Standalone
    PRODUCT_NAME "GuitarChain"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE)

target_sources(GuitarChain PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(GuitarChain PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

# ASIO (μόνο Windows): ενεργοποιείται αυτόματα αν υπάρχει ο φάκελος asiosdk στη ρίζα του repo
set(ASIO_DIR "${CMAKE_CURRENT_SOURCE_DIR}/asiosdk")
if(WIN32 AND EXISTS "${ASIO_DIR}/common/asio.h")
    message(STATUS "ASIO SDK found - enabling ASIO")
    target_compile_definitions(GuitarChain PUBLIC JUCE_ASIO=1)
    target_include_directories(GuitarChain PUBLIC
        "${ASIO_DIR}/common" "${ASIO_DIR}/host" "${ASIO_DIR}/host/pc")
else()
    message(STATUS "ASIO SDK not found - building without ASIO")
endif()

target_link_libraries(GuitarChain
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
