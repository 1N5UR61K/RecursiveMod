// Presets: factory sets (our own, plain data) and the folder for the user's own presets.
// A preset = the 8 modulators (all their settings, outputs, drawn shapes and steps), and
// optionally Notes Retrigger. It never touches MIDI Thru or "When stopped" (those depend on
// how the plugin is wired up in the DAW), nor the window size.
#pragma once
#include <juce_core/juce_core.h>
#include <vector>

namespace rmpresets {

struct Value { const char* id; float plain; };  // id without the "modN_" prefix, e.g. "type", "rate"

struct Slot {
  int slot = 0;                // 0..7
  std::vector<Value> values;   // everything else stays at its default
  int shape = -1;              // a curve preset for Shape (ModData::setPreset), -1 = the default curve
  std::vector<float> steps;    // Step Mod levels 0..1 (empty = default pattern)
};

struct Factory {
  const char* name;
  const char* category;
  const char* info;            // one line shown next to the preset name
  std::vector<Slot> slots;     // slots not listed here are reset to Off
  int retrig = -1;             // -1 = leave Notes Retrigger alone, 0 / 1 = set it
};

// The factory list. APPEND ONLY: saved sessions remember a preset by its position.
const std::vector<Factory>& factory();
juce::StringArray categories();

// User presets: Documents/RecursiveMod/Presets/*.rmpreset (the plugin state as XML).
juce::File userFolder();
void setUserFolderForTests(const juce::File& f);  // the test app must not write into the real Documents
juce::Array<juce::File> userPresets();

}  // namespace rmpresets
