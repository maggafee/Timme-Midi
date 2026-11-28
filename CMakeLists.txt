cmake_minimum_required(VERSION 3.22)
project(Tonfang VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(APPLE)
    # Universal binary (Apple Silicon + Intel) unless overridden
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    endif()
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
endif()

# --- JUCE --------------------------------------------------------------
# Either pass -DTONFANG_JUCE_DIR=/path/to/JUCE or let CMake download it.
set(TONFANG_JUCE_DIR "" CACHE PATH "Path to a local JUCE checkout (optional)")
if(TONFANG_JUCE_DIR)
    add_subdirectory(${TONFANG_JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.9
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(TONFANG_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND TONFANG_FORMATS AU)
endif()

function(tonfang_add_plugin target code name is_synth au_type)
    juce_add_plugin(${target}
        COMPANY_NAME "Tonfang Audio"
        BUNDLE_ID "de.tonfang.${target}"
        PLUGIN_MANUFACTURER_CODE Tnfg
        PLUGIN_CODE ${code}
        PRODUCT_NAME "${name}"
        DESCRIPTION "Voice to MIDI in real time"
        FORMATS ${TONFANG_FORMATS}
        IS_SYNTH ${is_synth}
        NEEDS_MIDI_INPUT FALSE
        NEEDS_MIDI_OUTPUT TRUE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        MICROPHONE_PERMISSION_ENABLED TRUE
        MICROPHONE_PERMISSION_TEXT "Tonfang braucht das Mikrofon, um deine Stimme in MIDI umzuwandeln."
        AU_MAIN_TYPE ${au_type}
        COPY_PLUGIN_AFTER_BUILD FALSE)

    target_sources(${target} PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/Parameters.cpp
        Source/PitchDetector.cpp
        Source/VoiceTracker.cpp
        Source/Synth.cpp
        Source/Presets.cpp
        Source/VirtualMidiPort.cpp)

    target_compile_definitions(${target} PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)

    target_link_libraries(${target}
        PRIVATE
            juce::juce_audio_utils
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)
endfunction()

# Main plugin: audio effect (mic in -> MIDI out + monitor synth)
tonfang_add_plugin(Tonfang Tnf1 "Tonfang" FALSE kAudioUnitType_Effect)
# Variant: instrument with sidechain input (for hosts that only take MIDI from instruments)
tonfang_add_plugin(TonfangInstrument Tnf2 "Tonfang Instrument" TRUE kAudioUnitType_MusicDevice)

# Offline test tool (no GUI): feeds synthetic audio through the tracker
option(TONFANG_BUILD_TESTS "Build the offline tracker test" OFF)
if(TONFANG_BUILD_TESTS)
    juce_add_console_app(TonfangTest PRODUCT_NAME "TonfangTest")
    target_sources(TonfangTest PRIVATE
        Tests/TrackerTest.cpp
        Source/Parameters.cpp
        Source/PitchDetector.cpp
        Source/VoiceTracker.cpp)
    target_include_directories(TonfangTest PRIVATE Source)
    target_compile_definitions(TonfangTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(TonfangTest PRIVATE juce::juce_audio_processors juce::juce_dsp
        PUBLIC juce::juce_recommended_config_flags)
endif()

option(TONFANG_BUILD_SCREENSHOT "Build the UI screenshot tool (dev only)" OFF)
if(TONFANG_BUILD_SCREENSHOT)
    juce_add_console_app(TonfangShot PRODUCT_NAME "TonfangShot")
    target_sources(TonfangShot PRIVATE Tests/Screenshot.cpp
        Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/Parameters.cpp Source/PitchDetector.cpp
        Source/VoiceTracker.cpp Source/Synth.cpp Source/Presets.cpp Source/VirtualMidiPort.cpp)
    target_include_directories(TonfangShot PRIVATE Source)
    target_compile_definitions(TonfangShot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JucePlugin_VersionString="1.0.0" JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries(TonfangShot PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_gui_extra
        PUBLIC juce::juce_recommended_config_flags)
endif()

if(TONFANG_BUILD_TESTS)
    juce_add_console_app(TonfangHostTest PRODUCT_NAME "TonfangHostTest")
    target_sources(TonfangHostTest PRIVATE Tests/HostTest.cpp)
    target_compile_definitions(TonfangHostTest PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(TonfangHostTest PRIVATE juce::juce_audio_processors juce::juce_gui_extra
        PUBLIC juce::juce_recommended_config_flags)
endif()
