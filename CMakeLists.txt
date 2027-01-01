cmake_minimum_required(VERSION 3.22)

project(KORV-8 VERSION 0.16.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---------------------------------------------------------------------------
# JUCE location.
# The primary development machine has JUCE 9.0.7 at ~/Downloads/JUCE.
# Override on other machines with:  cmake -B build -DKORV_JUCE_DIR=/path/to/JUCE
# ---------------------------------------------------------------------------
set(KORV_JUCE_DIR "$ENV{HOME}/Downloads/JUCE" CACHE PATH "Path to the JUCE source tree")
if(NOT EXISTS "${KORV_JUCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "JUCE not found at '${KORV_JUCE_DIR}'. "
                        "Pass -DKORV_JUCE_DIR=/path/to/JUCE to cmake.")
endif()
add_subdirectory("${KORV_JUCE_DIR}" JUCE)

juce_add_plugin(KORV-8
    COMPANY_NAME "Lolo Audio"
    BUNDLE_ID "fr.loloaudio.korv8"
    PLUGIN_MANUFACTURER_CODE Lolo
    PLUGIN_CODE Kor8
    FORMATS AU VST3 Standalone
    PRODUCT_NAME "KORV-8"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORY "Instrument|Synth"
)

juce_generate_juce_header(KORV-8)

target_sources(KORV-8 PRIVATE
    Source/Plugin/PluginProcessor.cpp
    Source/Plugin/PluginEditor.cpp
    Source/Core/Parameters.cpp
    Source/Core/PresetManager.cpp
    Source/Audio/SynthEngine.cpp
    Source/Drums/DrumEngine.cpp
)

target_include_directories(KORV-8 PRIVATE Source)

target_compile_features(KORV-8 PRIVATE cxx_std_20)

target_compile_definitions(KORV-8 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_REPORT_APP_USAGE=0
    # New plugin with no released VST2 variant: opt out of the VST2/VST3
    # parameter-ID compatibility mode (JUCE recommended setting).
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(KORV-8 PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_audio_processors
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)

# ---------------------------------------------------------------------------
# Automated tests (console app, see Tests/StateTests.cpp and docs/TESTING.md)
# ---------------------------------------------------------------------------
juce_add_console_app(KORV-8-Tests PRODUCT_NAME "KORV-8 Tests")

juce_generate_juce_header(KORV-8-Tests)

target_sources(KORV-8-Tests PRIVATE Tests/StateTests.cpp)
target_include_directories(KORV-8-Tests PRIVATE Source)
target_compile_features(KORV-8-Tests PRIVATE cxx_std_20)
target_compile_definitions(KORV-8-Tests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_MODAL_LOOPS_PERMITTED=1 # allows runDispatchLoopUntil in UI interaction tests
)
target_link_libraries(KORV-8-Tests PRIVATE
    KORV-8
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
)

# ---------------------------------------------------------------------------
# Ad-hoc code signing.
# The dev machine has no full Xcode installed, so bundles are built with the
# Unix Makefiles generator, which does not sign. Apple Silicon requires at
# least an ad-hoc signature for AU/VST3/Standalone bundles to load.
# ---------------------------------------------------------------------------
# Custom pixel-logo app icon for the standalone bundle (Assets/icon.icns,
# generated from the KORV-8 pixel font — see Assets/Logo.png).
if(APPLE AND TARGET KORV-8_Standalone)
    add_custom_command(TARGET KORV-8_Standalone POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_SOURCE_DIR}/Assets/icon.icns"
                "$<TARGET_BUNDLE_DIR:KORV-8_Standalone>/Contents/Resources/icon.icns"
        COMMENT "Installing KORV-8 app icon")
endif()

if(APPLE AND CMAKE_SYSTEM_PROCESSOR STREQUAL "arm64")
    foreach(fmt AU VST3 Standalone)
        if(TARGET "KORV-8_${fmt}")
            add_custom_command(TARGET "KORV-8_${fmt}" POST_BUILD
                COMMAND /usr/bin/codesign --force --deep --sign -
                        "$<TARGET_BUNDLE_DIR:KORV-8_${fmt}>"
                COMMENT "Ad-hoc signing KORV-8_${fmt}")
        endif()
    endforeach()
endif()
