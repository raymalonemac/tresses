cmake_minimum_required(VERSION 3.22)

# Tresses plugin: the Plaits DSP (MIT, by Emilie Gillet) as
#   - AUv3 for iOS / iPadOS (AUM, Loopy Pro, GarageBand ...) + standalone app
#   - AU / VST3 / Standalone for macOS
#
# macOS:  cmake -B build -G Xcode && cmake --build build --config Release
# iOS:    cmake -B build-ios -G Xcode -DCMAKE_SYSTEM_NAME=iOS \
#               -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0 -DTRESSES_TEAM_ID=YOURTEAMID
#         then open build-ios/Tresses.xcodeproj, pick your iPhone, Run.

project(Tresses VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)

set(TRESSES_TEAM_ID "" CACHE STRING "Apple development team ID for iOS signing")

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
    set(SHIMMERS_FORMATS AUv3 Standalone)
elseif(APPLE)
    set(SHIMMERS_FORMATS AU VST3 Standalone)
else()
    set(SHIMMERS_FORMATS VST3 Standalone)
endif()


juce_add_plugin(Tresses
    PRODUCT_NAME "Tresses"
    COMPANY_NAME "raymalonemac"
    BUNDLE_ID com.raymalonemac.tresses
    PLUGIN_MANUFACTURER_CODE Rmal
    PLUGIN_CODE Tres
    FORMATS ${SHIMMERS_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    VST3_CATEGORIES Instrument Synth
    IPHONE_SCREEN_ORIENTATIONS UIInterfaceOrientationPortrait
    IPAD_SCREEN_ORIENTATIONS UIInterfaceOrientationPortrait UIInterfaceOrientationLandscapeLeft UIInterfaceOrientationLandscapeRight
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(TressesData SOURCES Resources/panel.jpg)

set(CORE ${CMAKE_CURRENT_SOURCE_DIR}/../core)
set(CORE_SOURCES
    ${CORE}/tresses_api.cc
    ${CORE}/plaits/dsp/chords/chord_bank.cc
    ${CORE}/plaits/dsp/engine/additive_engine.cc
    ${CORE}/plaits/dsp/engine/bass_drum_engine.cc
    ${CORE}/plaits/dsp/engine/chord_engine.cc
    ${CORE}/plaits/dsp/engine/fm_engine.cc
    ${CORE}/plaits/dsp/engine/grain_engine.cc
    ${CORE}/plaits/dsp/engine/hi_hat_engine.cc
    ${CORE}/plaits/dsp/engine/modal_engine.cc
    ${CORE}/plaits/dsp/engine/noise_engine.cc
    ${CORE}/plaits/dsp/engine/particle_engine.cc
    ${CORE}/plaits/dsp/engine/snare_drum_engine.cc
    ${CORE}/plaits/dsp/engine/speech_engine.cc
    ${CORE}/plaits/dsp/engine/string_engine.cc
    ${CORE}/plaits/dsp/engine/swarm_engine.cc
    ${CORE}/plaits/dsp/engine/virtual_analog_engine.cc
    ${CORE}/plaits/dsp/engine/waveshaping_engine.cc
    ${CORE}/plaits/dsp/engine/wavetable_engine.cc
    ${CORE}/plaits/dsp/engine2/chiptune_engine.cc
    ${CORE}/plaits/dsp/engine2/phase_distortion_engine.cc
    ${CORE}/plaits/dsp/engine2/six_op_engine.cc
    ${CORE}/plaits/dsp/engine2/string_machine_engine.cc
    ${CORE}/plaits/dsp/engine2/virtual_analog_vcf_engine.cc
    ${CORE}/plaits/dsp/engine2/wave_terrain_engine.cc
    ${CORE}/plaits/dsp/fm/algorithms.cc
    ${CORE}/plaits/dsp/fm/dx_units.cc
    ${CORE}/plaits/dsp/physical_modelling/modal_voice.cc
    ${CORE}/plaits/dsp/physical_modelling/resonator.cc
    ${CORE}/plaits/dsp/physical_modelling/string.cc
    ${CORE}/plaits/dsp/physical_modelling/string_voice.cc
    ${CORE}/plaits/dsp/speech/lpc_speech_synth.cc
    ${CORE}/plaits/dsp/speech/lpc_speech_synth_controller.cc
    ${CORE}/plaits/dsp/speech/lpc_speech_synth_phonemes.cc
    ${CORE}/plaits/dsp/speech/lpc_speech_synth_words.cc
    ${CORE}/plaits/dsp/speech/naive_speech_synth.cc
    ${CORE}/plaits/dsp/speech/sam_speech_synth.cc
    ${CORE}/plaits/dsp/voice.cc
    ${CORE}/plaits/resources.cc
    ${CORE}/stmlib/dsp/units.cc
    ${CORE}/stmlib/utils/random.cc
)
# TEST makes stmlib use portable C++ instead of ARM assembly.
# _USE_MATH_DEFINES gives M_PI on Windows.
set_source_files_properties(${CORE_SOURCES} PROPERTIES COMPILE_DEFINITIONS "TEST=1;_USE_MATH_DEFINES")
# Plaits test-mode user-data stubs use printf.
if(MSVC)
    set_source_files_properties(${CORE_SOURCES} PROPERTIES COMPILE_OPTIONS "/FIcstdio")
else()
    set_source_files_properties(${CORE_SOURCES} PROPERTIES COMPILE_OPTIONS "-include;cstdio")
endif()

target_sources(Tresses PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/PanelEditor.cpp
    ${CORE_SOURCES})
target_include_directories(Tresses PRIVATE ${CORE})

target_compile_definitions(Tresses PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(Tresses
    PRIVATE TressesData juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

if(CMAKE_SYSTEM_NAME STREQUAL "iOS" AND TRESSES_TEAM_ID)
    set_target_properties(Tresses Tresses_AUv3 Tresses_Standalone PROPERTIES
        XCODE_ATTRIBUTE_DEVELOPMENT_TEAM ${TRESSES_TEAM_ID}
        XCODE_ATTRIBUTE_CODE_SIGN_STYLE Automatic)
endif()
