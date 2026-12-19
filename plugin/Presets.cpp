#include "Presets.h"
#include <algorithm>

namespace rmpresets {
namespace {
// Choice indexes (they match the lists in PluginProcessor.cpp / modulators.cpp).
enum { LFO = 1, ENV = 2, RND = 3, AD = 4, SHP = 5, STP = 6, MAC = 7 };
enum { SINE = 0, TRI = 1, SAW = 2, PULSE = 3, RAMP = 4, LOGW = 5, SH1 = 6, SH2 = 7 };
enum { BROWN = 0, PERLIN = 1, LORENZ = 2, LOGISTIC = 3, ROSSLER = 4 };
enum { CC = 0, CC14 = 1, BEND = 2, PRESS = 3 };
// Note values (index into the Rate list).
enum { N4BAR = 0, N2BAR = 1, N1BAR = 2, N1_2 = 3, N1_4 = 6, N1_4D = 7, N1_8 = 9, N1_8T = 11, N1_16 = 12, N1_16T = 14, N1_32 = 15 };
// Curve presets of Shape.
enum { C_ADSR = 0, C_DOWN = 1, C_UP = 2, C_DUCK = 3, C_SWELL = 4, C_SWEEP = 5, C_BOWL = 6 };

Slot S(int slot, std::vector<Value> v, int shape = -1, std::vector<float> steps = {}) {
  return Slot { slot, std::move(v), shape, std::move(steps) };
}
// "Sends CC number lo..hi" as a list of values.
std::vector<Value> out(int kind, int number, float lo, float hi) {
  return { { "out", float(kind) }, { "cc", float(number) }, { "min", lo }, { "max", hi } };
}
std::vector<Value> join(std::vector<Value> a, const std::vector<Value>& b) {
  a.insert(a.end(), b.begin(), b.end());
  return a;
}
// A tempo-synced LFO.
Slot lfo(int slot, int wave, int note, std::vector<Value> o, float shape = 0.5f) {
  return S(slot, join({ { "type", LFO }, { "wave", float(wave) }, { "note", float(note) }, { "shape", shape } }, o));
}
// A free-running LFO (Hz).
Slot lfoHz(int slot, int wave, float hz, std::vector<Value> o) {
  return S(slot, join({ { "type", LFO }, { "wave", float(wave) }, { "sync", 0 }, { "rate", hz } }, o));
}
Slot rnd(int slot, int model, float speed, std::vector<Value> o) {
  return S(slot, join({ { "type", RND }, { "model", float(model) }, { "speed", speed } }, o));
}
Slot macro(int slot, float v, std::vector<Value> o) { return S(slot, join({ { "type", MAC }, { "macro", v } }, o)); }
Slot steps(int slot, int count, int note, std::vector<float> pattern, std::vector<Value> o, int slope = 0, float slopeAmt = 0.3f) {
  return S(slot, join({ { "type", STP }, { "steps", float(count) }, { "note", float(note) }, { "slope", float(slope) }, { "slamt", slopeAmt } }, o),
           -1, std::move(pattern));
}
Slot shape(int slot, int curve, int note, std::vector<Value> o, bool oneShot = false) {
  return S(slot, join({ { "type", SHP }, { "note", float(note) }, { "oneshot", oneShot ? 1.0f : 0.0f } }, o), curve);
}
Slot follow(int slot, float atk, float rel, float thresh, std::vector<Value> o) {
  return S(slot, join({ { "type", ENV }, { "atk", atk }, { "rel", rel }, { "thresh", thresh } }, o));
}
}  // namespace

const std::vector<Factory>& factory() {
  static const std::vector<Factory> list = {
    { "Init", "Start here", "Everything off. Pick a type for a modulator, then set what it sends.", {} },

    // ---- Filter & Tone (CC 74 = cutoff, CC 71 = resonance on most synths) ----
    { "Slow Sweep", "Filter & Tone", "Cutoff glides up and down over two bars (CC 74).",
      { lfo(0, SINE, N2BAR, out(CC, 74, 0.15f, 0.85f)) } },
    { "Wobble", "Filter & Tone", "Eighth-note cutoff wobble, with a slower resonance pulse (CC 74 and CC 71).",
      { lfo(0, TRI, N1_8, out(CC, 74, 0.1f, 0.9f)), lfo(1, SINE, N1_4, out(CC, 71, 0.3f, 0.6f)) } },
    { "Triplet Saw", "Filter & Tone", "A rising saw on eighth-note triplets: the cutoff snaps back every third of a beat.",
      { lfo(0, SAW, N1_8T, out(CC, 74, 0.2f, 0.95f)) } },
    { "Build Up", "Filter & Tone", "Cutoff and resonance climb for four bars, then drop back (CC 74, CC 71).",
      { shape(0, C_UP, N4BAR, out(CC, 74, 0.15f, 1.0f)), shape(1, C_UP, N4BAR, out(CC, 71, 0.2f, 0.85f)) } },
    { "Filter Breath", "Filter & Tone", "One slow, round cutoff swell per two bars, with a gentle resonance dip.",
      { shape(0, C_SWELL, N2BAR, out(CC, 74, 0.1f, 0.9f)), lfo(1, SINE, N2BAR, out(CC, 71, 0.55f, 0.3f), 0.5f) } },

    // ---- Pan & Level (CC 10 = pan, CC 11 = expression, CC 7 = volume) ----
    { "Auto Pan", "Pan & Level", "A smooth left-right sweep every half note (CC 10).",
      { lfo(0, SINE, N1_2, out(CC, 10, 0.0f, 1.0f)) } },
    { "Hard Pan Ticks", "Pan & Level", "Jumps from hard left to hard right on every beat (CC 10).",
      { lfo(0, PULSE, N1_4, out(CC, 10, 0.0f, 1.0f)) } },
    { "Tremolo", "Pan & Level", "Fast sixteenth-note level wobble (CC 11).",
      { lfo(0, TRI, N1_16, out(CC, 11, 0.4f, 1.0f)) } },
    { "Pump", "Pan & Level", "Sidechain-style ducking on every beat (CC 7), no audio needed.",
      { shape(0, C_DUCK, N1_4, out(CC, 7, 0.2f, 1.0f)) } },
    { "Half-Time Pump", "Pan & Level", "A slower duck on every half note (CC 7).",
      { shape(0, C_DUCK, N1_2, out(CC, 7, 0.3f, 1.0f)) } },

    // ---- Pitch (Pitch Bend sits at 50% in the middle; 14-bit CC is extra smooth) ----
    { "Vibrato", "Pitch", "About a third of a semitone either way at 5.5 Hz (Pitch Bend, usual +/-2 range).",
      { lfoHz(0, SINE, 5.5f, out(BEND, 0, 0.425f, 0.575f)) } },
    { "Slow Drift", "Pitch", "A tiny, never-repeating pitch wander (Pitch Bend). Keeps a synth from sounding static.",
      { rnd(0, PERLIN, 0.12f, out(BEND, 0, 0.48f, 0.52f)) } },
    { "Tape Wow", "Pitch", "A quick, subtle pitch wobble like a worn tape (Pitch Bend).",
      { rnd(0, PERLIN, 0.45f, out(BEND, 0, 0.485f, 0.515f)) } },
    { "Smooth Sweep 14-bit", "Pitch", "A slow sweep of the mod wheel (CC 1) in 16384 steps: no stair-stepping.",
      { lfo(0, SINE, N4BAR, out(CC14, 1, 0.1f, 0.9f)) } },

    // ---- Rhythm ----
    { "Trance Gate", "Rhythm", "A 16-step on/off gate over one bar on Expression (CC 11).",
      { steps(0, 16, N1BAR, { 1, 0, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 1, 0, 1, 0 }, out(CC, 11, 0.0f, 1.0f)) } },
    { "Offbeat Cutoff", "Rhythm", "The cutoff opens on every offbeat, with a short ramp into each one (CC 74).",
      { steps(0, 8, N1BAR, { 0.1f, 1, 0.1f, 1, 0.1f, 1, 0.1f, 1 }, out(CC, 74, 0.2f, 1.0f), 1, 0.4f) } },
    { "Accent Run", "Rhythm", "Sixteen cutoff levels with accents on the beats (CC 74). Edit the steps to taste.",
      { steps(0, 16, N1BAR, { 1, 0.3f, 0.5f, 0.3f, 0.9f, 0.3f, 0.5f, 0.3f, 1, 0.3f, 0.5f, 0.3f, 0.9f, 0.4f, 0.6f, 0.7f },
              out(CC, 74, 0.2f, 1.0f)) } },
    { "Sample & Hold 16ths", "Rhythm", "A new random cutoff on every sixteenth note (CC 74).",
      { lfo(0, SH1, N1_16, out(CC, 74, 0.1f, 0.9f)) } },
    { "Glide Steps", "Rhythm", "Random eighth-note cutoff targets, with smooth glides between them (CC 74).",
      { lfo(0, SH2, N1_8, out(CC, 74, 0.15f, 0.9f), 0.7f) } },
    { "Saw Chop", "Rhythm", "A saw on every beat: cutoff snaps open and closes again (CC 74).",
      { lfo(0, SAW, N1_4, out(CC, 74, 0.1f, 1.0f)) } },

    // ---- Chaos & Drift ----
    { "Analog Drift", "Chaos & Drift", "Three slow wanderers on cutoff, resonance and pan (CC 74, 71, 10).",
      { rnd(0, BROWN, 0.15f, out(CC, 74, 0.35f, 0.65f)), rnd(1, PERLIN, 0.1f, out(CC, 71, 0.2f, 0.45f)),
        rnd(2, PERLIN, 0.12f, out(CC, 10, 0.35f, 0.65f)) } },
    { "Lorenz Swirl", "Chaos & Drift", "Chaotic swirls that never repeat: cutoff, resonance and pan (CC 74, 71, 10).",
      { rnd(0, LORENZ, 0.4f, out(CC, 74, 0.1f, 0.9f)), rnd(1, ROSSLER, 0.35f, out(CC, 71, 0.2f, 0.7f)),
        rnd(2, PERLIN, 0.3f, out(CC, 10, 0.0f, 1.0f)) } },
    { "Logistic Jumps", "Chaos & Drift", "Nervous, jumpy cutoff changes (CC 74).",
      { rnd(0, LOGISTIC, 0.6f, out(CC, 74, 0.1f, 0.95f)) } },

    // ---- Follow & Macro ----
    { "Sidechain Follower", "Follow & Macro", "The cutoff follows the loudness of the track you send to Recursive Mod's side-chain (CC 74).",
      { follow(0, 3.0f, 160.0f, -45.0f, out(CC, 74, 0.15f, 1.0f)) } },
    { "Auto Duck", "Follow & Macro", "Lowers the volume of your synth (CC 7) whenever the side-chain track plays.",
      { follow(0, 2.0f, 220.0f, -40.0f, out(CC, 7, 1.0f, 0.15f)) } },
    { "Four Macros", "Follow & Macro", "Four knobs to turn by hand or automate: Mod Wheel, Expression, Cutoff, Resonance.",
      { macro(0, 0.0f, out(CC, 1, 0.0f, 1.0f)), macro(1, 1.0f, out(CC, 11, 0.0f, 1.0f)),
        macro(2, 0.5f, out(CC, 74, 0.0f, 1.0f)), macro(3, 0.3f, out(CC, 71, 0.0f, 1.0f)) } },
    { "Macro Pressure", "Follow & Macro", "One knob for Channel Pressure (aftertouch) and one for the mod wheel.",
      { macro(0, 0.0f, out(PRESS, 0, 0.0f, 1.0f)), macro(1, 0.0f, out(CC, 1, 0.0f, 1.0f)) } },

    // ---- Note Envelopes (these play on every MIDI note: they switch Notes Retrigger on) ----
    { "Note Swell", "Note Envelopes", "Every note you play opens the cutoff in a slow swell (CC 74). Switches Notes Retrigger on.",
      { shape(0, C_SWELL, N1BAR, out(CC, 74, 0.1f, 1.0f), true) }, 1 },
    { "Pluck Decay", "Note Envelopes", "Every note starts with an open cutoff that decays (CC 74). Switches Notes Retrigger on.",
      { shape(0, C_DOWN, N1_4, out(CC, 74, 0.15f, 1.0f), true) }, 1 },

    // ---- Showcase ----
    { "Eight Ways", "Showcase", "All eight slots at once: sweeps, pump, steps, drift, pan, macro and a follower.",
      { lfo(0, SINE, N2BAR, out(CC, 74, 0.2f, 0.8f)), lfo(1, TRI, N1_8, out(CC, 71, 0.3f, 0.6f)),
        shape(2, C_DUCK, N1_4, out(CC, 7, 0.3f, 1.0f)),
        steps(3, 8, N1BAR, { 1, 0.4f, 0.7f, 0.4f, 1, 0.4f, 0.7f, 0.2f }, out(CC, 93, 0.0f, 0.8f)),
        rnd(4, BROWN, 0.2f, out(CC, 91, 0.1f, 0.5f)), lfoHz(5, SINE, 0.3f, out(CC, 10, 0.3f, 0.7f)),
        macro(6, 0.0f, out(CC, 1, 0.0f, 1.0f)), follow(7, 5.0f, 200.0f, -45.0f, out(PRESS, 0, 0.0f, 1.0f)) } },
  };
  return list;
}

juce::StringArray categories() {
  juce::StringArray c;
  for (auto& f : factory()) c.addIfNotAlreadyThere(f.category);
  return c;
}

namespace { juce::File& folderOverride() { static juce::File f; return f; } }
void setUserFolderForTests(const juce::File& f) { folderOverride() = f; }

juce::File userFolder() {
  if (folderOverride() != juce::File()) return folderOverride();
  return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("RecursiveMod").getChildFile("Presets");
}

juce::Array<juce::File> userPresets() {
  auto files = userFolder().findChildFiles(juce::File::findFiles, false, "*.rmpreset");
  std::sort(files.begin(), files.end(), [](const juce::File& a, const juce::File& b) {
    return a.getFileNameWithoutExtension().compareNatural(b.getFileNameWithoutExtension()) < 0;
  });
  return files;
}

}  // namespace rmpresets
