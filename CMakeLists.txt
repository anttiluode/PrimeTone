cmake_minimum_required(VERSION 3.22)
project(PrimeTone VERSION 1.0.0)

add_subdirectory(JUCE)

juce_add_plugin(PrimeTone
    PRODUCT_NAME "Prime Tone"
    VERSION 1.0.0
    PLUGIN_MANUFACTURER_CODE "PRME"
    PLUGIN_CODE "Tone"
    FORMATS VST3
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE)

target_sources(PrimeTone PRIVATE
    PluginProcessor.cpp
    PluginEditor.cpp)

target_link_libraries(PrimeTone PRIVATE
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

target_compile_definitions(PrimeTone PRIVATE
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_BUILD_VST2=0)

juce_generate_juce_header(PrimeTone)
