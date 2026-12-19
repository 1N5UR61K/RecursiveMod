# Headless test app: checks the MIDI output, state save / restore, and writes PNG
# screenshots of the window (ui_*.png in the folder it runs from).
juce_add_console_app(RecursiveModTest PRODUCT_NAME "RecursiveModTest")
target_sources(RecursiveModTest PRIVATE
  main.cpp
  ../plugin/PluginProcessor.cpp
  ../plugin/PluginEditor.cpp
  ../plugin/ModPanel.cpp
  ../plugin/Presets.cpp
  ../plugin/WinVirtualMidi.cpp)
target_include_directories(RecursiveModTest PRIVATE ../plugin)
target_compile_definitions(RecursiveModTest PRIVATE
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1 JUCE_MODAL_LOOPS_PERMITTED=1)
target_link_libraries(RecursiveModTest PRIVATE
  rmod_core RecursiveModAssets
  juce::juce_audio_processors juce::juce_audio_devices juce::juce_audio_utils juce::juce_gui_basics
  juce::juce_recommended_config_flags)
