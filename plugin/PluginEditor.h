#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "ModPanel.h"

// Recursive's look: charcoal, brass and phosphor glow.
class RmodLook : public juce::LookAndFeel_V4 {
 public:
  RmodLook();
  void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
  void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
  void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool hi, bool down) override;
  juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override;
  void drawComboBox(juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
  juce::Font getComboBoxFont(juce::ComboBox&) override;
  juce::Font getPopupMenuFont() override;
};

// Everything inside the window, laid out at kW x kH and scaled to the window size.
class RmodView : public juce::Component, private juce::Timer {
 public:
  static constexpr int kW = 880, kH = 658;  // 624 + the preset row
  explicit RmodView(RmodProcessor& p);
  void paint(juce::Graphics&) override;
  void resized() override;
  bool keyPressed(const juce::KeyPress&) override;
  ModPanel panel;
  juce::TextButton undoBtn { "Undo" }, redoBtn { "Redo" };
  juce::TextButton presetPrev { "<" }, presetName, presetNext { ">" }, presetSave { "Save" };
 private:
  void showPresetMenu();
  void stepPreset(int dir);
  void savePresetDialog();
  void updatePresetBar();
  juce::String presetInfo;
  void timerCallback() override;
  void updateUndoButtons();
  RmodProcessor& proc;
  juce::ToggleButton thru { "MIDI Thru" }, retrig { "Notes Retrigger" };
  ModChoice stopped;
  std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> aThru, aRetrig;
  juce::Image back;
  juce::String hint;
  juce::Rectangle<int> hintArea, presetInfoArea;
};

class RmodEditor : public juce::AudioProcessorEditor {
 public:
  explicit RmodEditor(RmodProcessor& p);
  ~RmodEditor() override;
  void paint(juce::Graphics&) override;
  void resized() override;
  void parentHierarchyChanged() override { useSoftwareRenderer(); }
  void visibilityChanged() override { useSoftwareRenderer(); }
  RmodView& getView() { return view; }
 private:
  void useSoftwareRenderer();
  RmodProcessor& proc;
  RmodLook look;
  RmodView view;
  bool ready = false;
};
