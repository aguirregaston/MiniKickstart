cmake_minimum_required(VERSION 3.22)

project(MiniKickstart VERSION 0.1.0 LANGUAGES C CXX)

# Local JUCE checkout (repository submodule/folder).
add_subdirectory(JUCE)

juce_add_plugin(MiniKickstart
    COMPANY_NAME "Sidechain Audio"
    BUNDLE_ID "com.sidechainaudio.minikickstart"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Side
    PLUGIN_CODE Mkst
    FORMATS VST3 Standalone
    PRODUCT_NAME "MiniKickstart")

target_sources(MiniKickstart
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h)

target_compile_features(MiniKickstart PRIVATE cxx_std_17)

target_compile_definitions(MiniKickstart
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0) # VST3-only build: avoids VST2/VST3 parameter ID conflicts

target_link_libraries(MiniKickstart
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
