// The main area: 8 modulator tabs, the selected modulator's editor (copied from
// Recursive's Modulation sidebar) and its MIDI output settings.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <map>
#include "PluginProcessor.h"

// A small knob with its name and value written under it.
struct ModKnob {
  juce::Slider slider;
  juce::Label label;
  juce::String name;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

// A menu with its caption above it.
struct ModChoice {
  juce::ComboBox box;
  juce::Label label;
  std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
};

// The modulator's output over time. Click it to change how much time it shows
// (shared by every modulator display).
class ModScope : public juce::Component, public juce::SettableTooltipClient {
 public:
  ModScope(RmodProcessor& p, int slot) : proc(p), slot(slot) {}
  void paint(juce::Graphics&) override;
  void mouseDown(const juce::MouseEvent&) override;
  static double windowSeconds(RmodProcessor& p);
  RmodProcessor& proc;
  int slot;
};

// Shape: drawn curve with nodes (double-click adds / deletes, drag moves, drag a
// segment bends it, Ctrl-click a segment makes it straight again).
class ShapeEditor : public juce::Component, public juce::SettableTooltipClient {
 public:
  ShapeEditor(RmodProcessor& p, int slot);
  void paint(juce::Graphics&) override;
  void mouseDown(const juce::MouseEvent&) override;
  void mouseDrag(const juce::MouseEvent&) override;
  void mouseUp(const juce::MouseEvent&) override;
  void mouseDoubleClick(const juce::MouseEvent&) override;
 private:
  juce::Rectangle<float> plot() const { return getLocalBounds().toFloat().reduced(6.0f, 6.0f); }
  juce::Point<float> toScreen(float x, float y) const;
  juce::Point<float> toModel(juce::Point<float> p) const;
  int nodeAt(juce::Point<float> p) const;
  int segmentAt(juce::Point<float> p) const;
  int gridLines() const;
  bool snapOn() const;
  RmodProcessor& proc;
  int slot;
  int dragNode = -1, dragSeg = -1;
  juce::Point<float> grab;
  mmfx::ModData before, start;
  bool changed = false;
};

// Step Mod: up to 32 steps. Click / drag sets levels; Ctrl-click = 0; Shift+Ctrl-click
// resets all; Shift-drag moves all; Alt-drag draws a ramp; Shift+Alt-drag draws
// mirrored ramps at both ends.
class StepEditor : public juce::Component, public juce::SettableTooltipClient {
 public:
  StepEditor(RmodProcessor& p, int slot);
  void paint(juce::Graphics&) override;
  void mouseDown(const juce::MouseEvent&) override;
  void mouseDrag(const juce::MouseEvent&) override;
  void mouseUp(const juce::MouseEvent&) override;
 private:
  juce::Rectangle<float> plot() const { return getLocalBounds().toFloat().reduced(4.0f, 4.0f); }
  int steps() const;
  int stepAt(float x) const;
  float levelAt(float y) const;
  void apply(const juce::MouseEvent& e);
  RmodProcessor& proc;
  int slot;
  mmfx::ModData before, start;
  int mode = 0;  // 0 paint, 1 offset all, 2 ramp, 3 mirrored ramps
  juce::Point<float> from;
  int lastStep = -1;
  bool changed = false;
};

// One slot's editor: type, sync, display / graphic editor, its knobs.
class ModSlotEditor : public juce::Component, private juce::Timer {
 public:
  ModSlotEditor(RmodProcessor& p, int slot);
  void resized() override;
  void paint(juce::Graphics&) override;
 private:
  void timerCallback() override;
  void layoutForType();
  ModKnob* knob(const char* what, const char* name);
  ModChoice* choice(const char* what, const char* name);
  RmodProcessor& proc;
  int slot;
  int shownType = -1, shownSync = -1;
  std::vector<std::unique_ptr<ModKnob>> knobs;
  std::vector<std::unique_ptr<ModChoice>> choices;
  std::map<juce::String, juce::Component*> byWhat;  // "rate" -> its slider etc.
  ModScope scope;
  ShapeEditor shape;
  StepEditor step;
  juce::ToggleButton rndph { "Random phase" }, snap { "Snap" };
  std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> aRnd, aSnap;
  juce::TextButton presetBtn { "Curves..." }, revBtn { "Reverse" }, leftBtn { "< Shift" }, rightBtn { "Shift >" };
  std::vector<juce::Component*> visibleNow;
};

// One slot's MIDI output: what it sends, where, its range, the live value and Learn.
class OutputPanel : public juce::Component, private juce::Timer {
 public:
  OutputPanel(RmodProcessor& p, int slot);
  void resized() override;
  void paint(juce::Graphics&) override;
 private:
  void timerCallback() override;
  void addKnob(ModKnob& k, const char* what, const char* name);
  RmodProcessor& proc;
  int slot;
  ModChoice kind, chan, cc;
  ModKnob lo, hi;
  juce::TextButton learn { "LEARN" };
  juce::Rectangle<int> readout, helpArea;
  int shownKind = -1;
};

// The whole main area.
class ModPanel : public juce::Component, private juce::Timer {
 public:
  explicit ModPanel(RmodProcessor& p);
  void paint(juce::Graphics&) override;
  void resized() override;
  void mouseDown(const juce::MouseEvent&) override;
  void selectSlot(int s);
  int selectedSlot() const { return current; }
  static juce::Colour slotColour(int s);
 private:
  void timerCallback() override;
  juce::Rectangle<int> tabArea(int s) const;
  RmodProcessor& proc;
  int current = 0;
  std::unique_ptr<ModSlotEditor> editor;
  std::unique_ptr<OutputPanel> output;
  juce::Rectangle<int> tabsArea, editorArea, outputArea;
  std::array<float, RmodProcessor::kMods> meter {};
};
