cmake_minimum_required(VERSION 3.22)

project(SupernovaII VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS deployment version")
endif()

include(FetchContent)

if(EXISTS "$ENV{HOME}/.cache/JUCE/CMakeLists.txt")
    message(STATUS "Using cached JUCE at $ENV{HOME}/.cache/JUCE")
    add_subdirectory("$ENV{HOME}/.cache/JUCE" "${CMAKE_BINARY_DIR}/JUCE" EXCLUDE_FROM_ALL)
else()
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.6
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

set(SUPERNOVA_PLUGIN_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND SUPERNOVA_PLUGIN_FORMATS AU)
endif()

juce_add_plugin(SupernovaII
    COMPANY_NAME                "NovaClone Audio"
    COMPANY_WEBSITE             "https://github.com/Mauricio303/SupernovaII-VST"
    PLUGIN_MANUFACTURER_CODE    NvCn
    PLUGIN_CODE                 Sn2X
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           TRUE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    PLUGIN_NAME                 "Supernova II Pro-X"
    PRODUCT_NAME                "Supernova II Pro-X"
    BUNDLE_ID                   "com.novaclone.supernovaii"
    FORMATS                     ${SUPERNOVA_PLUGIN_FORMATS}
)

juce_generate_juce_header(SupernovaII)

set(SUPERNOVA_CORE_SOURCES
    Source/SysEx/SupernovaSysEx.cpp
    Source/Presets/TrancePresets.cpp
)

set(SUPERNOVA_PLUGIN_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/UI/SupernovaLookAndFeel.cpp
)

target_sources(SupernovaII
    PRIVATE
        ${SUPERNOVA_CORE_SOURCES}
        ${SUPERNOVA_PLUGIN_SOURCES}
)

target_include_directories(SupernovaII
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Source
)

target_compile_definitions(SupernovaII
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0
        JUCE_MODAL_LOOPS_PERMITTED=0
)

target_link_libraries(SupernovaII
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# Standalone C++ unit & DSP verification test suite (zero GUI required)
enable_testing()
add_executable(SupernovaII_Tests
    Tests/SupernovaTests.cpp
    ${SUPERNOVA_CORE_SOURCES}
)
target_include_directories(SupernovaII_Tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Source
)
if(MSVC)
    target_compile_options(SupernovaII_Tests PRIVATE /W3)
else()
    target_compile_options(SupernovaII_Tests PRIVATE -Wall -Wextra -O2)
endif()
add_test(NAME SupernovaII_UnitTests COMMAND SupernovaII_Tests)
