// Recursive Mod: 8 of Recursive's modulators, each sending its movement out as MIDI
// (CC, 14-bit CC, pitch bend or channel pressure). No audio comes out; an optional
// side-chain input feeds the envelope followers.
#pragma once
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <map>
#include <atomic>
#include <vector>
#include "mod/modulators.h"
#include "out/midi_out.h"
#include "Params.h"
#include "Presets.h"
#include "WinVirtualMidi.h"

class RmodProcessor : public juce::AudioProcessor, private juce::AudioProcessorParameter::Listener {
 public:
  static constexpr int kMods = 8;
  static constexpr int kStep = 64;  // modulators run (and may send) every 64 samples

  RmodProcessor();
  ~RmodProcessor() override;

  void prepareToPlay(double sampleRate, int samplesPerBlock) override;
  void releaseResources() override {}
  bool isBusesLayoutSupported(const BusesLayout&) const override;
  void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
  using AudioProcessor::processBlock;

  juce::AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }
  const juce::String getName() const override { return "Recursive Mod"; }
  bool acceptsMidi() const override { return true; }
  bool producesMidi() const override { return true; }
  bool isMidiEffect() const override { return false; }
  double getTailLengthSeconds() const override { return 0.0; }
  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const juce::String getProgramName(int) override { return {}; }
  void changeProgramName(int, const juce::String&) override {}
  void getStateInformation(juce::MemoryBlock&) override;
  void setStateInformation(const void*, int) override;

  juce::AudioProcessorValueTreeState apvts;

  // Modulators and their drawn curves / steps (same interface as Recursive's).
  mmfx::Modulator& modulator(int i) { return mods_[size_t(i)]; }
  const mmfx::ModData& getModData(int i) const { return modData_[size_t(i)]; }
  void setModData(int i, const mmfx::ModData& d);
  void previewModData(int i, const mmfx::ModData& d) { setModData(i, d); }
  void commitModData(int i, const mmfx::ModData& before, const juce::String& name);

  // A modulator's output as 0..1 (bipolar types are lifted into 0..1).
  float unipolar(int m) const;
  // The output settings of a slot, read from its parameters.
  rmod::OutSettings outSettings(int m) const;
  // "CC 20 · ch 1" and the like.
  static juce::String outLabel(const rmod::OutSettings& s, bool shortForm = false);

  // Learn: only this slot sends (-1 = all of them).
  void setLearn(int slot);
  int learnSlot() const { return learn_.load(); }

  // Undo / redo: every knob / menu / button gesture made in the window is one step, and so is
  // every edit of a drawn shape or step sequence. DAW automation is not recorded.
  juce::UndoManager undoManager { 100000, 30 };
  bool undo();
  bool redo();

  // Presets: the 8 modulators (settings, outputs, drawn shapes and steps) and, for a few, Notes Retrigger.
  // Loading one is a single undo step. List = factory presets, then the user's own (Documents/RecursiveMod/Presets).
  void loadFactory(int index);
  bool loadUserPreset(const juce::File& file);
  bool saveUserPreset(const juce::String& name);
  juce::String presetName { "Init" };
  std::atomic<bool> presetDirty { false };  // changed since it was loaded
  int presetIndex = 0;                      // position in the combined list (factory, then user), -1 = unknown

  // The value each slot sent last (-1 = nothing yet), for the display.
  std::array<std::atomic<int>, kMods> lastSent {};

 private:
  static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
  void writeModDataToState(int i);
  void modStateLoaded();
  void parameterValueChanged(int, float) override { if (!loadingPreset_.load()) presetDirty.store(true); }
  void applyPreset(const std::map<juce::String, float>& normalised, const std::array<mmfx::ModData, kMods>& data,
                   const juce::String& name);
  static mmfx::ModData parseModData(const juce::ValueTree& tree, int slot);
  std::atomic<bool> loadingPreset_ { false };
  void parameterGestureChanged(int index, bool starting) override;
  std::map<int, float> gestureStart_;
  bool undoing_ = false;  // true while undo/redo (or a load) moves parameters: not recorded again

  struct ModRaw {
    std::atomic<float>*type, *sync, *rate, *note, *wave, *shape, *phase, *rndph, *atk, *rel, *thresh, *gain, *model,
        *speed, *curve, *skew, *oneshot, *steps, *slope, *slamt, *macro, *out, *ch, *cc, *min, *max;
  };
  std::array<ModRaw, kMods> raw_ {};
  std::atomic<float>* thruRaw_ = nullptr;
  std::atomic<float>* stoppedRaw_ = nullptr;
  std::atomic<float>* retrigRaw_ = nullptr;

  std::array<mmfx::Modulator, kMods> mods_;
  std::array<mmfx::ModData, kMods> modData_;  // message thread copy
  mmfx::ModData modScratch_;                  // audio thread
  std::array<std::unique_ptr<mmfx::LatestBox<mmfx::ModData>>, kMods> modBox_;
  std::array<rmod::OutputMapper, kMods> mappers_;
  std::array<std::atomic<bool>, kMods> resend_ {};
  std::atomic<int> learn_ { -1 };

  double sr_ = 48000.0;
  std::vector<float> scL_, scR_;  // side-chain copy for the envelope followers
  juce::MidiBuffer out_;

  // Standalone only: a virtual MIDI port other apps can read (macOS / Linux: built in; Windows: if the
  // virtualMIDI driver is installed). Everyone also gets JUCE's own MIDI output choice in Audio/MIDI Settings.
  std::unique_ptr<juce::MidiOutput> virtualOut_;
  std::unique_ptr<rmod::WinVirtualMidiPort> winVirtualOut_;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RmodProcessor)
};
