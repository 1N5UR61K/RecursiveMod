# "Recursive Mod": Recursive's modulators as a stand-alone MIDI CC generator.
# Built as an instrument with MIDI output, so hosts (Cubase included) can route its
# MIDI to other tracks. VST3 + Standalone;  AU / AUv3 later (AU type: MIDI processor).
juce_add_plugin(RecursiveMod
  COMPANY_NAME "Recursive"
  BUNDLE_ID com.sourcery-audio.recursivemod
  PLUGIN_MANUFACTURER_CODE Srcy
  PLUGIN_CODE Rmod
  FORMATS VST3 Standalone
  PRODUCT_NAME "Recursive Mod"
  ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/resources/icon.png"      # the logo sigil, black (same as Recursive)
  ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/resources/icon_small.png"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT TRUE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE
  VST3_CATEGORIES Instrument Generator
  AU_MAIN_TYPE kAudioUnitType_MIDIProcessor)

juce_add_binary_data(RecursiveModAssets HEADER_NAME RecursiveModAssets.h NAMESPACE RecursiveModAssets
  SOURCES resources/logo_mask.png)
set_target_properties(RecursiveModAssets PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_sources(RecursiveMod PRIVATE
  PluginProcessor.cpp
  PluginEditor.cpp
  ModPanel.cpp
  Presets.cpp
  StandaloneApp.cpp
  WinVirtualMidi.cpp)

target_compile_definitions(RecursiveMod PUBLIC
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0
  # RULE: every standalone offers ASIO on Windows (ASIO SDK files come with JUCE 8.0.17-security).
  JUCE_ASIO=1
  # Our own standalone app (StandaloneApp.cpp): audio input kept open for the envelope followers.
  JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1)

target_link_libraries(RecursiveMod
  PRIVATE
    rmod_core
    RecursiveModAssets
    juce::juce_audio_utils
  PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags)
