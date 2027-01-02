cmake_minimum_required(VERSION 3.22)

project(BM_DSP VERSION 1.0.0)

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)

FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.11
)

FetchContent_MakeAvailable(JUCE)

juce_add_plugin(BM_DSP
    COMPANY_NAME "TZA MusicVerse"
    PLUGIN_MANUFACTURER_CODE Gcha
    PLUGIN_CODE Bm01
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "BM DSP"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
)

if (WIN32)
    target_sources(BM_DSP_Standalone PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/Assets/BMLogo.rc"
    )
endif()

target_sources(BM_DSP PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_compile_definitions(BM_DSP PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_ASIO=1
    JUCE_ASIO_USE_EXTERNAL_SDK=0
)

juce_add_binary_data(BM_DSP_Assets
    SOURCES
        Assets/background.png
        Assets/amp.png
        Assets/amp_off.png
        Assets/cab.png
        Assets/octaver.png
        Assets/compressor.png
        Assets/overdrive.png
        Assets/eq.png
        Assets/grapheq.png
        Assets/modulation.png
        Assets/delay.png
        Assets/reverb.png
        Assets/tuner.png
)

target_link_libraries(BM_DSP PRIVATE BM_DSP_Assets)

target_link_libraries(BM_DSP
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)