// Parameter IDs and the help text shown in the footer.
// IDs must never be renamed (saved DAW sessions find their values by ID).
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <map>

namespace params {

inline juce::String modId(int slot, const char* what) { return "mod" + juce::String(slot + 1) + "_" + what; }

// Well-known CC numbers, so the menu says what a number usually does.
inline juce::String ccName(int cc) {
  static const std::map<int, const char*> n = {
    { 0, "Bank Select" }, { 1, "Mod Wheel" }, { 2, "Breath" }, { 4, "Foot" }, { 5, "Portamento Time" },
    { 6, "Data Entry" }, { 7, "Volume" }, { 8, "Balance" }, { 10, "Pan" }, { 11, "Expression" },
    { 12, "Effect 1" }, { 13, "Effect 2" }, { 64, "Sustain" }, { 65, "Portamento" }, { 66, "Sostenuto" },
    { 67, "Soft Pedal" }, { 68, "Legato" }, { 69, "Hold 2" }, { 70, "Variation" }, { 71, "Resonance" },
    { 72, "Release" }, { 73, "Attack" }, { 74, "Cutoff" }, { 75, "Decay" }, { 76, "Vibrato Rate" },
    { 77, "Vibrato Depth" }, { 78, "Vibrato Delay" }, { 84, "Portamento Control" }, { 91, "Reverb" },
    { 92, "Tremolo" }, { 93, "Chorus" }, { 94, "Detune" }, { 95, "Phaser" }, { 96, "Data +" }, { 97, "Data -" },
    { 98, "NRPN LSB" }, { 99, "NRPN MSB" }, { 100, "RPN LSB" }, { 101, "RPN MSB" },
  };
  auto it = n.find(cc);
  if (it != n.end()) return it->second;
  if ((cc >= 20 && cc <= 31) || (cc >= 102 && cc <= 119) || cc == 3 || cc == 9 || cc == 14 || cc == 15 ||
      (cc >= 85 && cc <= 90))
    return "free";
  return {};
}

inline juce::String tooltip(const juce::String& id) {
  static const std::map<juce::String, juce::String> tips = {
    { "mod_type", "What this modulator is: LFO, Envelope Follower (follows the loudness of the audio sent to the plugin's side-chain input), Random, AD (attack/decay), Shape (draw your own curve), Step Mod (up to 32 steps) or Macro (one knob you can turn or automate). Off = sends nothing." },
    { "mod_sync", "Free = runs at its own Rate (Hz). Sync = follows the tempo and lines up with the song position." },
    { "mod_rate", "Speed in Hz (cycles per second), used when Free is selected." },
    { "mod_note", "Speed as a note value (1/4 = one cycle per beat; dotted and triplet too), used when Sync is selected." },
    { "mod_wave", "LFO waveform. Shape changes each one: Sine and Triangle get peakier (below 50%) or rounder / fuller (above); Saw turns into a triangle and a ramp down; Pulse = pulse width; Ramp = how long it waits before rising; Log = curve; S & H 1 / 2 = random steps (Shape = glide between them)." },
    { "mod_shape", "Changes the waveform (see Waveform)." },
    { "mod_phase", "Where the cycle starts when a MIDI note retriggers it (Free), or its offset against the beat (Sync)." },
    { "mod_rndph", "Start at a random point of the curve on every retrigger." },
    { "mod_atk", "Envelope follower: how fast it reacts. Longer = more of the start of a sound passes before it moves." },
    { "mod_rel", "Envelope follower: how long it takes to fall back when the sound gets quieter." },
    { "mod_thresh", "Envelope follower: only levels above this count. Lower = reacts to quieter sounds." },
    { "mod_gain", "Envelope follower: boosts or cuts its output." },
    { "mod_model", "Random: Brownian = a wandering walk, Perlin = smooth waves, Lorenz and Rossler = chaotic swirls with sudden swings, Logistic = chaotic jumps (gently glided)." },
    { "mod_speed", "Random: how fast it moves. Up = quicker, livelier changes." },
    { "mod_curve", "AD: the shape of the rise and fall, from snappy (left) to smooth and swelling (right)." },
    { "mod_skew", "AD: centred = equal attack and decay. Right = longer attack, shorter decay; left = the opposite." },
    { "mod_oneshot", "Shape: Loop = repeats like an LFO. One-Shot = plays once each time a MIDI note arrives." },
    { "mod_snap", "Snap new points (Shape) or step levels (Step Mod, in 1/12 steps) to the grid." },
    { "mod_grid", "Shape: how many vertical grid lines." },
    { "mod_steps", "Step Mod: how many steps the sequence has." },
    { "mod_slope", "Step Mod: hard steps, or ramps on rising edges, falling edges or all edges." },
    { "mod_slamt", "Step Mod: how long the ramps between steps are. Higher = smoother." },
    { "mod_macro", "The Macro knob: turn it by hand or automate it in your DAW, and its MIDI output follows." },
    { "mod_out", "What this modulator sends. MIDI CC = 128 steps, works everywhere. 14-bit CC = 16384 steps for synths that support it (uses the CC number plus the one 32 above, so CC 0-31 only). Pitch Bend = 16384 steps. Channel Pressure = aftertouch." },
    { "mod_ch", "The MIDI channel it sends on. Most synths listen on channel 1, or on all channels." },
    { "mod_cc", "The CC number it sends. Numbers marked \"free\" (20-31, 102-119...) are not used by most synths for anything else: the safest ones to MIDI-learn." },
    { "mod_min", "The value sent when the modulator is at its lowest. Set Min above Max to turn the movement upside down." },
    { "mod_max", "The value sent when the modulator is at its highest. Set Max below Min to turn the movement upside down." },
    { "thru", "MIDI Thru: pass the MIDI coming into the plugin (your keyboard's notes etc.) on to its output, together with the modulation. Lets you play the target synth through Recursive Mod." },
    { "retrig", "Notes Retrigger: incoming MIDI notes restart the LFO, AD, Shape and Step Mod (when Timing is Free) and fire Shape's One-Shot. Turn it off if you only pass notes through (MIDI Thru) and want the modulators to keep flowing." },
    { "stopped", "What the modulators do while your DAW is stopped: keep moving, or hold still. (The Envelope Follower and Macro always keep working.)" },
    { "learn", "LEARN: while this is on, only this modulator sends MIDI, so your synth's MIDI Learn picks up the right CC. Turn on Learn here, then MIDI Learn in your synth, then turn this off." },
  };
  juce::String key = id;
  if (id.startsWith("mod") && id.containsChar('_')) key = "mod_" + id.fromFirstOccurrenceOf("_", false, false);
  auto it = tips.find(key);
  return it != tips.end() ? it->second : juce::String();
}

}  // namespace params
