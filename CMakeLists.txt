cmake_minimum_required(VERSION 3.22)

# Static CRT: no dependency on VC++ redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(Navi VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../external/JUCE ${CMAKE_BINARY_DIR}/JUCE)

juce_add_binary_data(NaviAssets SOURCES
    assets/easter_scare.jpg
    assets/easter_scare.wav
    assets/navi_icon.png
    assets/ShareTechMono.ttf)
set_target_properties(NaviAssets PROPERTIES POSITION_INDEPENDENT_CODE ON)

set(NAVI_SOURCES Source/PluginProcessor.cpp Source/PluginEditor.cpp)

juce_add_plugin(Navi
    COMPANY_NAME "Studio1234"
    PLUGIN_MANUFACTURER_CODE Stud
    PLUGIN_CODE Navi
    FORMATS VST3 Standalone
    PRODUCT_NAME "NAVI"
    VST3_CATEGORIES Fx Distortion
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(Navi PRIVATE ${NAVI_SOURCES})
target_compile_definitions(Navi PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0)
target_link_libraries(Navi
    PRIVATE NaviAssets juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
if(MSVC)
    target_compile_options(Navi PUBLIC /utf-8)
endif()

# Offline DSP / UI verification harness (not shipped)
juce_add_console_app(NaviTests PRODUCT_NAME "NaviTests")
target_sources(NaviTests PRIVATE ${NAVI_SOURCES} Tests/Tests.cpp)
target_include_directories(NaviTests PRIVATE Source)
target_compile_definitions(NaviTests PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1
    JUCE_PLUGINHOST_VST3=0 JucePlugin_Build_Standalone=0)
target_link_libraries(NaviTests PRIVATE NaviAssets juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
if(MSVC)
    target_compile_options(NaviTests PUBLIC /utf-8)
endif()
