cmake_minimum_required(VERSION 3.22)
project(Harmonaut VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

# JUCE: lokal (JUCE_DIR) oder automatisch von GitHub
if(DEFINED JUCE_DIR AND EXISTS "${JUCE_DIR}/CMakeLists.txt")
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(HM_FORMATS AU VST3 Standalone)
else()
    set(HM_FORMATS VST3 Standalone)
endif()

juce_add_plugin(Harmonaut
    COMPANY_NAME "B3L3KTRON"
    BUNDLE_ID "de.b3l3ktron.harmonaut"
    PLUGIN_MANUFACTURER_CODE B3lk
    PLUGIN_CODE Hrmn
    FORMATS ${HM_FORMATS}
    PRODUCT_NAME "Harmonaut"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    VST3_CATEGORIES Instrument Synth
    MICROPHONE_PERMISSION_ENABLED FALSE)

target_sources(Harmonaut PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(Harmonaut PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Harmonaut
    PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# Testprogramm (nur für Entwicklung, -DHM_TESTS=ON)
if(HM_TESTS)
    juce_add_console_app(HarmonautTest PRODUCT_NAME "HarmonautTest")
    target_sources(HarmonautTest PRIVATE Tests/Test.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(HarmonautTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Build_Standalone=0 JUCE_STANDALONE_APPLICATION=1 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(HarmonautTest PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_audio_formats PUBLIC juce::juce_recommended_config_flags)
endif()
