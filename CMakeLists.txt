cmake_minimum_required(VERSION 3.22)
project(NIQ_STAR_CHAIN_AI VERSION 0.1.0)

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.6 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(NIQ_STAR_CHAIN_AI
    COMPANY_NAME "NIQ Audio"
    BUNDLE_ID "com.niqaudio.starchainai"
    PLUGIN_MANUFACTURER_CODE Niqu
    PLUGIN_CODE Nsai
    FORMATS VST3 Standalone
    PRODUCT_NAME "NIQ STAR CHAIN AI"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

juce_generate_juce_header(NIQ_STAR_CHAIN_AI)

target_sources(NIQ_STAR_CHAIN_AI PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
)
target_compile_features(NIQ_STAR_CHAIN_AI PRIVATE cxx_std_17)\ntarget_compile_definitions(NIQ_STAR_CHAIN_AI PRIVATE JUCE_PLUGINHOST_VST3=1)
target_compile_definitions(NIQ_STAR_CHAIN_AI PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(NIQ_STAR_CHAIN_AI PRIVATE juce::juce_audio_utils juce::juce_dsp PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
