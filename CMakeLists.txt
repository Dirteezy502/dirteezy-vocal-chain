cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")

project(DirteezyVocalChain VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(JUCE)

if(APPLE)
    set(DVC_FORMATS AU VST3 Standalone)
else()
    set(DVC_FORMATS VST3 Standalone)
endif()

juce_add_plugin(DirteezyVocalChain
    COMPANY_NAME "Dirteezy"
    COMPANY_WEBSITE "https://www.youtube.com/@DIRTEEZY"
    BUNDLE_ID "com.dirteezy.vocalchain"
    PLUGIN_MANUFACTURER_CODE Dtzy
    PLUGIN_CODE Dvc1
    PRODUCT_NAME "Dirteezy Vocal Chain"
    FORMATS ${DVC_FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx Vocals
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(DirteezyVocalChain PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/PresetManager.cpp
    Source/DSP.cpp)

target_compile_definitions(DirteezyVocalChain PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(DirteezyVocalChain
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

option(DVC_BUILD_TESTS "Build the offline test runner" OFF)
if(DVC_BUILD_TESTS)
    juce_add_console_app(DVCTests PRODUCT_NAME "DVCTests")
    target_sources(DVCTests PRIVATE Tests/TestMain.cpp Source/PluginProcessor.cpp
                   Source/PluginEditor.cpp Source/PresetManager.cpp Source/DSP.cpp)
    target_compile_definitions(DVCTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(DVCTests PRIVATE juce::juce_audio_utils juce::juce_dsp
                          juce::juce_recommended_config_flags)
endif()
