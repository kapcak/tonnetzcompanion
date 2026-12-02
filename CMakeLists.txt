cmake_minimum_required(VERSION 3.22)

project(TonnetzPlugin VERSION 0.5.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.10
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

add_library(tonnetz_core STATIC
    src/NeoRiemannian.cpp
    src/ChordDetector.cpp
    src/MidiExport.cpp)

target_include_directories(tonnetz_core PUBLIC src)
target_compile_features(tonnetz_core PUBLIC cxx_std_17)
target_link_libraries(tonnetz_core PUBLIC juce::juce_core)

juce_add_binary_data(TonnetzUIFonts
    SOURCES
        assets/fonts/ChakraPetch-Regular.ttf
        assets/fonts/ChakraPetch-Medium.ttf
        assets/fonts/ChakraPetch-SemiBold.ttf
        assets/fonts/ChakraPetch-Bold.ttf)

if(APPLE)
    set(TONNETZ_FORMATS VST3 Standalone AU)
else()
    set(TONNETZ_FORMATS VST3 Standalone)
endif()

juce_add_plugin(TonnetzPlugin
    VERSION 0.5.0
    PRODUCT_NAME "Tonnetz Companion"
    COMPANY_NAME "kapbi"
    PLUGIN_MANUFACTURER_CODE Kpbi
    PLUGIN_CODE Tnzc
    FORMATS ${TONNETZ_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(TonnetzPlugin PRIVATE
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
    src/TonnetzGrid.cpp
    src/PreviewSynth.cpp)

target_include_directories(TonnetzPlugin PRIVATE src)

target_compile_definitions(TonnetzPlugin PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(TonnetzPlugin PRIVATE
    tonnetz_core
    TonnetzUIFonts
    juce::juce_audio_utils
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)

juce_add_console_app(TonnetzTests PRODUCT_NAME "TonnetzTests")

target_sources(TonnetzTests PRIVATE
    tests/TestMain.cpp
    tests/NeoRiemannianTests.cpp
    tests/ChordDetectorTests.cpp
    tests/MidiExportTests.cpp
    tests/TonnetzGridTests.cpp
    tests/ProgressionTests.cpp
    tests/PresetsTests.cpp
    tests/PluginProcessorStateTests.cpp
    tests/StateTests.cpp
    tests/UiHelpersTests.cpp
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
    src/TonnetzGrid.cpp
    src/PreviewSynth.cpp)

target_compile_definitions(TonnetzTests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0)

target_link_libraries(TonnetzTests PRIVATE
    tonnetz_core
    TonnetzUIFonts
    juce::juce_audio_processors
    juce::juce_gui_basics
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)
