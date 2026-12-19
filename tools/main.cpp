// RecursiveModTest: headless checks of the MIDI output and state, plus window screenshots.
// Run from any folder: the ui_*.png files are written there. Exit code = number of failures.
#include <cstdio>
#include <map>
#include <set>
#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace {
int fails = 0;
void check(bool ok, const juce::String& what) {
  printf("%s  %s\n", ok ? "ok    " : "FAILED", what.toRawUTF8());
  if (!ok) ++fails;
}

struct FakePlayHead : juce::AudioPlayHead {
  bool playing = false;
  double bpm = 120.0, ppq = 0.0;
  juce::Optional<PositionInfo> getPosition() const override {
    PositionInfo i;
    i.setIsPlaying(playing);
    i.setBpm(bpm);
    i.setPpqPosition(ppq);
    return i;
  }
};

void setP(RmodProcessor& p, int slot, const char* what, float plain) {
  auto* prm = p.apvts.getParameter(params::modId(slot, what));
  prm->setValueNotifyingHost(prm->convertTo0to1(plain));
}
void setG(RmodProcessor& p, const char* id, float plain) {
  auto* prm = p.apvts.getParameter(id);
  prm->setValueNotifyingHost(prm->convertTo0to1(plain));
}

struct Stats {
  int events = 0, notes = 0;
  std::map<int, std::pair<int, int>> range;  // key = status * 256 + number (CC) or status -> min, max value
  std::set<int> statuses;
  int maxPerBlockPerKey = 0;
  void add(const juce::MidiMessage& m) {
    ++events;
    const auto* d = m.getRawData();
    statuses.insert(d[0]);
    if (m.isNoteOn()) { ++notes; return; }
    int key = d[0] * 256, v = 0;
    if ((d[0] & 0xF0) == 0xB0) { key += d[1]; v = d[2]; }
    else if ((d[0] & 0xF0) == 0xE0) v = d[1] | (d[2] << 7);
    else if ((d[0] & 0xF0) == 0xD0) v = d[1];
    auto it = range.find(key);
    if (it == range.end()) range[key] = { v, v };
    else { it->second.first = std::min(it->second.first, v); it->second.second = std::max(it->second.second, v); }
  }
};

// Runs `seconds` of 512-sample blocks. noteEvery > 0 sends a note-on every that many blocks.
Stats run(RmodProcessor& p, FakePlayHead& ph, double seconds, int noteEvery = 0, std::function<void(juce::AudioBuffer<float>&)> audio = {}) {
  Stats st;
  const int bs = 512;
  const int blocks = int(seconds * 48000.0 / bs);
  juce::AudioBuffer<float> buf(std::max(p.getTotalNumInputChannels(), p.getTotalNumOutputChannels()), bs);
  for (int b = 0; b < blocks; ++b) {
    buf.clear();
    if (audio) audio(buf);
    juce::MidiBuffer midi;
    if (noteEvery > 0 && b % noteEvery == 0) midi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 0);
    p.processBlock(buf, midi);
    std::map<int, int> perKey;
    for (const auto meta : midi) {
      st.add(meta.getMessage());
      const auto* d = meta.getMessage().getRawData();
      st.maxPerBlockPerKey = std::max(st.maxPerBlockPerKey, ++perKey[d[0] * 256 + d[1]]);
    }
    for (int ch = 0; ch < p.getTotalNumOutputChannels(); ++ch)
      if (buf.getMagnitude(ch, 0, bs) > 0.0f) { check(false, "audio output is silent"); return st; }
    if (ph.playing) ph.ppq += bs / 48000.0 * ph.bpm / 60.0;
  }
  return st;
}

void coreChecks() {
  printf("-- core: value -> MIDI --\n");
  rmod::OutputMapper m;
  rmod::OutSettings s;
  rmod::OutEvent ev[2];
  int count = 0, lo = 999, hi = -1;
  for (int i = 0; i <= 10000; ++i) {
    const int n = m.update(float(i) / 10000.0f, s, ev);
    count += n;
    if (n) { lo = std::min(lo, int(ev[0].data[2])); hi = std::max(hi, int(ev[0].data[2])); }
  }
  check(count == 128 && lo == 0 && hi == 127, "CC sweep sends each of the 128 values once (" + juce::String(count) + ")");
  check(m.update(1.0f, s, ev) == 0, "no message when the value doesn't change");
  s.lo = 1.0f; s.hi = 0.0f; m.reset();
  m.update(0.0f, s, ev);
  check(ev[0].data[2] == 127, "Min above Max flips the movement");
  s = {}; s.kind = rmod::OUT_CC14; s.number = 5; m.reset();
  check(m.update(1.0f, s, ev) == 2 && ev[0].data[1] == 5 && ev[1].data[1] == 37 && ev[0].data[2] == 127 && ev[1].data[2] == 127,
        "14-bit CC sends CC 5 (coarse) + CC 37 (fine)");
  s.number = 70; m.reset(); m.update(0.5f, s, ev);
  check(ev[0].data[1] == 31, "14-bit CC above 31 falls back to CC 31");
  s = {}; s.kind = rmod::OUT_PITCHBEND; s.channel = 3; m.reset(); m.update(0.5f, s, ev);
  check(ev[0].data[0] == 0xE2 && (ev[0].data[1] | (ev[0].data[2] << 7)) == 8192, "pitch bend centre = 8192 on channel 3");
  s = {}; s.kind = rmod::OUT_PRESSURE; m.reset(); m.update(1.0f, s, ev);
  check(ev[0].data[0] == 0xD0 && ev[0].size == 2 && ev[0].data[1] == 127, "channel pressure is a 2-byte message");
  s = {}; s.number = 127; m.reset(); m.update(1.0f, s, ev);
  check(ev[0].data[1] == 119, "CC 120-127 (channel mode messages) are never sent");
}

void processorChecks() {
  printf("-- plugin: MIDI output --\n");
  RmodProcessor p;
  FakePlayHead ph;
  p.setPlayHead(&ph);
  p.enableAllBuses();
  p.prepareToPlay(48000.0, 512);

  auto st = run(p, ph, 1.0);
  check(st.events == 0, "all modulators off: no MIDI at all");

  setP(p, 0, "type", mmfx::Modulator::LFO);
  setP(p, 0, "sync", 0);
  setP(p, 0, "rate", 2.0f);
  st = run(p, ph, 2.0);
  auto r = st.range[0xB0 * 256 + 20];
  check(st.events > 300 && r.first <= 1 && r.second >= 126, "Mod 1 LFO 2 Hz sends CC 20 over the full range (" +
        juce::String(st.events) + " messages, " + juce::String(r.first) + ".." + juce::String(r.second) + ")");
  check(st.statuses == std::set<int> { 0xB0 }, "... only CCs on channel 1");
  check(st.maxPerBlockPerKey <= 512 / RmodProcessor::kStep, "... at most one message per 64 samples");

  setP(p, 0, "min", 0.25f);
  setP(p, 0, "max", 0.75f);
  st = run(p, ph, 1.0);
  r = st.range[0xB0 * 256 + 20];
  check(r.first >= 31 && r.second <= 96 && r.second - r.first > 55, "Min 25% / Max 75% keeps CC 20 in " + juce::String(r.first) + ".." + juce::String(r.second));
  setP(p, 0, "min", 0.0f);
  setP(p, 0, "max", 1.0f);

  // Mod 2: synced step sequencer -> pitch bend on channel 2, transport playing.
  setP(p, 1, "type", mmfx::Modulator::STEP);
  setP(p, 1, "out", rmod::OUT_PITCHBEND);
  setP(p, 1, "ch", 1);  // index 1 = channel 2
  ph.playing = true;
  st = run(p, ph, 2.0);
  check(st.statuses.count(0xE1) == 1 && st.statuses.count(0xB0) == 1, "Mod 2 Step Mod sends pitch bend on channel 2 alongside Mod 1");
  r = st.range[0xE1 * 256];
  check(r.second > 12000, "... reaching high pitch bend values (max " + juce::String(r.second) + ")");

  // Learn: only the learning slot sends.
  p.setLearn(1);
  st = run(p, ph, 1.0);
  check(st.statuses == std::set<int> { 0xE1 }, "Learn on Mod 2: only Mod 2 sends");
  p.setLearn(-1);
  st = run(p, ph, 0.2);
  check(st.statuses.count(0xB0) == 1, "Learn off: Mod 1 sends again");

  // Hold while stopped.
  ph.playing = false;
  setG(p, "stopped", 1);
  run(p, ph, 0.1);
  st = run(p, ph, 1.0);
  check(st.events == 0, "When stopped = Hold: no messages while stopped");
  setG(p, "stopped", 0);
  st = run(p, ph, 1.0);
  check(st.events > 0, "When stopped = Keep Running: keeps sending");

  // MIDI Thru.
  st = run(p, ph, 0.5, 10);
  check(st.notes == 0, "MIDI Thru off: incoming notes are not passed on");
  setG(p, "thru", 1);
  st = run(p, ph, 0.5, 10);
  check(st.notes > 0, "MIDI Thru on: incoming notes are passed on");
  setG(p, "thru", 0);

  // Retrigger: off by default (free running); when on, a free LFO restarts at its Phase on every note
  // (value at phase 0 of a sine = middle).
  check(p.apvts.getRawParameterValue("retrig")->load() < 0.5f, "Notes Retrigger is off by default");
  setG(p, "retrig", 1);
  setP(p, 1, "type", 0);
  setP(p, 0, "rate", 0.1f);
  {
    juce::AudioBuffer<float> buf(std::max(p.getTotalNumInputChannels(), p.getTotalNumOutputChannels()), 512);
    juce::MidiBuffer midi;
    midi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 0);
    p.processBlock(buf, midi);
    check(std::abs(p.unipolar(0) - 0.5f) < 0.03f, "a MIDI note restarts the LFO at its start phase");
    // Notes Retrigger off: let the LFO run away from the start, then a note must not pull it back.
    setG(p, "retrig", 0);
    setP(p, 0, "rate", 2.0f);
    juce::MidiBuffer none;
    for (int b = 0; b < 6; ++b) { none.clear(); p.processBlock(buf, none); }  // ~64 ms: about 1/8 of a cycle
    const float before = p.unipolar(0);
    midi.clear();
    midi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 0);
    p.processBlock(buf, midi);
    check(std::abs(p.unipolar(0) - 0.5f) > 0.2f && std::abs(p.unipolar(0) - before) < 0.1f,
          "Notes Retrigger off: notes leave the LFO running");
  }
  setP(p, 0, "type", 0);

  // Envelope follower on the side-chain input.
  setP(p, 2, "type", mmfx::Modulator::ENV);
  const int sc = p.getChannelIndexInProcessBlockBuffer(true, 1, 0);
  st = run(p, ph, 0.5);
  auto quiet = st.range[0xB0 * 256 + 22];
  st = run(p, ph, 0.5, 0, [sc](juce::AudioBuffer<float>& b) {
    for (int i = 0; i < b.getNumSamples(); ++i) { const float v = 0.5f * std::sin(0.05f * float(i)); b.setSample(sc, i, v); b.setSample(sc + 1, i, v); }
  });
  auto loud = st.range[0xB0 * 256 + 22];
  check(quiet.second <= 2 && loud.second > 100, "Env Follower follows the side-chain input (silent " + juce::String(quiet.second) +
        ", loud " + juce::String(loud.second) + ")");

  // State: save, load into a fresh plugin, compare.
  setP(p, 5, "type", mmfx::Modulator::SHAPE);
  setP(p, 5, "cc", 74);
  setP(p, 5, "ch", 9);
  auto d = p.getModData(5);
  d.setPreset(4);
  d.steps[3] = 0.123f;
  p.setModData(5, d);
  juce::MemoryBlock mb;
  p.getStateInformation(mb);
  RmodProcessor q;
  q.setStateInformation(mb.getData(), int(mb.getSize()));
  const auto qs = q.outSettings(5);
  check(qs.number == 74 && qs.channel == 10 && juce::roundToInt(q.apvts.getRawParameterValue("mod6_type")->load()) == mmfx::Modulator::SHAPE,
        "settings survive save / load");
  check(q.getModData(5).nodeCount == d.nodeCount && std::abs(q.getModData(5).steps[3] - 0.123f) < 1e-3f, "drawn curve and steps survive save / load");
}

// Undo / redo: gestures from the window become steps; drawn data too; loading clears the history.
void undoChecks() {
  printf("-- undo / redo --\n");
  RmodProcessor p;
  auto* rate = p.apvts.getParameter(params::modId(0, "rate"));
  auto gesture = [](juce::RangedAudioParameter* prm, float plain) {
    prm->beginChangeGesture();
    prm->setValueNotifyingHost(prm->convertTo0to1(plain));
    prm->endChangeGesture();
  };
  auto rateHz = [&] { return p.apvts.getRawParameterValue(params::modId(0, "rate"))->load(); };
  check(!p.undoManager.canUndo(), "fresh plugin: nothing to undo");
  gesture(rate, 5.0f);
  gesture(rate, 9.0f);
  auto* type = p.apvts.getParameter(params::modId(2, "type"));
  gesture(type, float(mmfx::Modulator::RANDOM));
  check(p.undoManager.canUndo(), "a knob gesture can be undone");
  p.undo();
  check(juce::roundToInt(p.apvts.getRawParameterValue("mod3_type")->load()) == 0, "undo puts a menu back");
  p.undo();
  check(std::abs(rateHz() - 5.0f) < 0.01f, "undo puts the knob back one step (" + juce::String(rateHz()) + " Hz)");
  p.undo();
  check(std::abs(rateHz() - 1.0f) < 0.01f, "undo again: back to the default 1 Hz");
  p.redo();
  check(std::abs(rateHz() - 5.0f) < 0.01f, "redo moves it forward again");
  // Plain automation (no gesture) is not recorded.
  p.redo();
  p.redo();
  rate->setValueNotifyingHost(rate->convertTo0to1(20.0f));
  p.undo();
  check(juce::roundToInt(p.apvts.getRawParameterValue("mod3_type")->load()) == 0, "automation without a gesture is not an undo step");
  p.redo();
  // Drawn steps.
  const auto before = p.getModData(1);
  auto d = before;
  d.steps[0] = 0.9f;
  p.setModData(1, d);
  p.commitModData(1, before, "Edit steps");
  check(p.undoManager.getUndoDescription() == "Edit steps", "a step edit is one undo step");
  p.undo();
  check(std::abs(p.getModData(1).steps[0] - before.steps[0]) < 1e-6f, "undo restores the steps");
  p.redo();
  check(std::abs(p.getModData(1).steps[0] - 0.9f) < 1e-6f, "redo brings the edit back");
  // Undoing never adds steps of its own.
  p.undo();
  p.redo();
  check(!p.undoManager.canRedo() && p.undoManager.getUndoDescription() == "Edit steps", "undo / redo don't record themselves");
  // Loading a project clears the history.
  juce::MemoryBlock mb;
  p.getStateInformation(mb);
  p.setStateInformation(mb.getData(), int(mb.getSize()));
  check(!p.undoManager.canUndo() && !p.undoManager.canRedo(), "loading a project starts a fresh history");
}

void presetChecks() {
  printf("-- presets --\n");
  const auto tmp = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("rmod_test_presets");
  tmp.deleteRecursively();
  rmpresets::setUserFolderForTests(tmp);
  RmodProcessor p;
  p.enableAllBuses();
  p.prepareToPlay(48000.0, 512);
  FakePlayHead ph;
  ph.playing = true;
  p.setPlayHead(&ph);
  const auto& list = rmpresets::factory();
  check(list.size() >= 25 && std::string(list[0].name) == "Init", "factory list has " + juce::String(int(list.size())) + " presets, starting with Init");
  // Every id in every factory preset is a real parameter and in range.
  bool idsOk = true;
  juce::String bad;
  for (const auto& f : list)
    for (const auto& sl : f.slots) {
      idsOk = idsOk && sl.slot >= 0 && sl.slot < RmodProcessor::kMods;
      for (const auto& v : sl.values) {
        auto* prm = p.apvts.getParameter(params::modId(sl.slot, v.id));
        if (prm == nullptr) { idsOk = false; bad = juce::String(f.name) + ": " + v.id; continue; }
        const auto range = prm->getNormalisableRange();
        const float plain = v.plain;
        if (plain < range.start - 1e-4f || plain > range.end + 1e-4f) { idsOk = false; bad = juce::String(f.name) + ": " + v.id + " out of range"; }
      }
    }
  check(idsOk, "every factory preset uses real parameters in range " + bad);

  // Loading, one undo step each, and unlisted slots go back to Off.
  setP(p, 1, "type", mmfx::Modulator::RANDOM);
  p.undoManager.clearUndoHistory();
  int slowSweep = -1;
  for (int i = 0; i < int(list.size()); ++i) if (std::string(list[size_t(i)].name) == "Slow Sweep") slowSweep = i;
  p.loadFactory(slowSweep);
  auto I = [&](int slot, const char* w) { return juce::roundToInt(p.apvts.getRawParameterValue(params::modId(slot, w))->load()); };
  check(I(0, "type") == mmfx::Modulator::LFO && I(0, "cc") == 74 && std::abs(p.outSettings(0).lo - 0.15f) < 1e-3f,
        "Slow Sweep: Mod 1 is an LFO on CC 74, 15%..85%");
  check(I(1, "type") == 0, "slots the preset doesn't list are reset to Off");
  check(p.presetName == "Slow Sweep" && !p.presetDirty.load() && p.presetIndex == slowSweep, "the name is shown, not marked as edited");
  setP(p, 0, "min", 0.3f);
  check(p.presetDirty.load(), "touching a knob marks the preset as edited");
  p.undoManager.undoCurrentTransactionOnly();  // (the knob change above went in without a gesture: nothing to undo there)
  p.undoManager.clearUndoHistory();
  p.loadFactory(0);
  check(I(0, "type") == 0, "Init switches everything off");
  p.undo();
  check(I(0, "type") == 0, "(history was cleared above: nothing to undo)");
  p.loadFactory(slowSweep);
  p.undoManager.beginNewTransaction();
  p.loadFactory(0);
  p.undo();
  check(I(0, "type") == mmfx::Modulator::LFO && I(0, "cc") == 74, "loading a preset is ONE undo step (undo brings Slow Sweep back)");
  p.redo();
  check(I(0, "type") == 0, "... and redo goes forward again");

  // Drawn data: steps and curves.
  int gate = -1, swell = -1, retrigPreset = -1;
  for (int i = 0; i < int(list.size()); ++i) {
    if (std::string(list[size_t(i)].name) == "Trance Gate") gate = i;
    if (std::string(list[size_t(i)].name) == "Note Swell") swell = i;
  }
  retrigPreset = swell;
  p.loadFactory(gate);
  check(I(0, "type") == mmfx::Modulator::STEP && I(0, "steps") == 16 && std::abs(p.getModData(0).steps[2] - 1.0f) < 1e-6f &&
        std::abs(p.getModData(0).steps[1]) < 1e-6f, "Trance Gate: 16 steps with its own pattern");
  p.undo();
  check(I(0, "type") == 0 && std::abs(p.getModData(0).steps[1] - mmfx::ModData().steps[1]) < 1e-6f, "undo also restores the steps");
  p.loadFactory(slowSweep);
  const float retrigBefore = p.apvts.getRawParameterValue("retrig")->load();
  check(retrigBefore < 0.5f, "Notes Retrigger is off after normal presets");
  p.loadFactory(retrigPreset);
  check(p.apvts.getRawParameterValue("retrig")->load() > 0.5f && I(0, "oneshot") == 1, "Note Swell is a one-shot and switches Notes Retrigger on");
  p.loadFactory(slowSweep);
  check(p.apvts.getRawParameterValue("retrig")->load() > 0.5f, "a normal preset leaves Notes Retrigger alone");
  setG(p, "retrig", 0);

  // MIDI comes out of every preset, all valid.
  int silent = 0;
  juce::String silentNames;
  for (int i = 1; i < int(list.size()); ++i) {
    p.loadFactory(i);
    ph.ppq = 0.0;
    auto st = run(p, ph, 1.0, 0, [](juce::AudioBuffer<float>& b) {
      for (int c = 0; c < b.getNumChannels(); ++c) for (int k = 0; k < b.getNumSamples(); ++k) b.setSample(c, k, 0.4f * std::sin(0.03f * float(k)));
    });
    bool valid = true;
    for (auto s : st.statuses) { const int hi = s & 0xF0; valid = valid && (hi == 0xB0 || hi == 0xE0 || hi == 0xD0); }
    if (!valid) check(false, juce::String(list[size_t(i)].name) + " sends something that isn't CC / bend / pressure");
    // Macros send their value once and then stay quiet: that is fine, but everything else must be moving.
    if (st.events == 0) { ++silent; silentNames += juce::String(list[size_t(i)].name) + " "; }
  }
  check(silent == 0, "every factory preset sends MIDI (silent: " + silentNames + ")");

  // User presets: save, change, load back.
  p.loadFactory(slowSweep);
  setP(p, 2, "type", mmfx::Modulator::LFO);
  setP(p, 2, "cc", 91);
  setG(p, "thru", 1);
  auto d = p.getModData(3);
  d.steps[5] = 0.77f;
  p.setModData(3, d);
  check(p.saveUserPreset("Test A") && p.presetName == "Test A" && !p.presetDirty.load(), "Save writes a user preset and names it");
  check(rmpresets::userPresets().size() == 1 && rmpresets::userPresets()[0].getFileName() == "Test A.rmpreset", "... as Test A.rmpreset in the presets folder");
  p.loadFactory(0);
  setG(p, "thru", 0);
  check(I(2, "type") == 0, "(reset to Init)");
  check(p.loadUserPreset(rmpresets::userPresets()[0]), "the saved preset loads");
  check(I(2, "type") == mmfx::Modulator::LFO && I(2, "cc") == 91 && I(0, "cc") == 74 && std::abs(p.getModData(3).steps[5] - 0.77f) < 1e-3f,
        "... with its settings and drawn steps");
  check(p.apvts.getRawParameterValue("thru")->load() < 0.5f, "... but MIDI Thru (wiring of this session) is not part of a preset");
  check(p.presetIndex == int(list.size()), "its place in the list is right after the factory presets");
  // The name and the dot survive saving the project.
  setP(p, 0, "min", 0.4f);
  juce::MemoryBlock mb;
  p.getStateInformation(mb);
  RmodProcessor q;
  q.setStateInformation(mb.getData(), int(mb.getSize()));
  check(q.presetName == "Test A" && q.presetDirty.load() && q.presetIndex == int(list.size()), "the preset name and the 'edited' dot survive save / load of the project");
  tmp.deleteRecursively();
}

void uiChecks() {
  printf("-- window --\n");
  RmodProcessor p;
  FakePlayHead ph;
  ph.playing = true;
  p.setPlayHead(&ph);
  p.enableAllBuses();
  p.prepareToPlay(48000.0, 512);
  const int types[] = { mmfx::Modulator::LFO, mmfx::Modulator::STEP, mmfx::Modulator::SHAPE, mmfx::Modulator::ENV,
                        mmfx::Modulator::RANDOM, mmfx::Modulator::AD, mmfx::Modulator::MACRO, mmfx::Modulator::OFF };
  for (int s = 0; s < RmodProcessor::kMods; ++s) setP(p, s, "type", float(types[s]));
  setP(p, 3, "out", rmod::OUT_CC14);
  setP(p, 3, "cc", 5);
  setP(p, 4, "out", rmod::OUT_PITCHBEND);
  setP(p, 6, "macro", 0.62f);
  setP(p, 2, "sync", 0);
  std::unique_ptr<RmodEditor> ed(dynamic_cast<RmodEditor*>(p.createEditor()));
  ed->setVisible(true);
  check(ed->getWidth() == RmodView::kW && ed->getHeight() == RmodView::kH, "window opens at " + juce::String(ed->getWidth()) + " x " + juce::String(ed->getHeight()));
  auto feed = [&](double secs) {
    for (int b = 0; b < int(secs * 48000 / 512); ++b) {
      juce::AudioBuffer<float> buf(std::max(p.getTotalNumInputChannels(), p.getTotalNumOutputChannels()), 512);
      buf.clear();
      juce::MidiBuffer midi;
      p.processBlock(buf, midi);
      ph.ppq += 512 / 48000.0 * 2.0;
      juce::MessageManager::getInstance()->runDispatchLoopUntil(1);
    }
  };
  feed(3.0);
  for (int s = 0; s < RmodProcessor::kMods; ++s) {
    if (s == 1) p.setLearn(1); else p.setLearn(-1);
    ed->getView().panel.selectSlot(s);
    feed(0.3);
    auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
    juce::File f(juce::File::getCurrentWorkingDirectory().getChildFile("ui_" + juce::String(s + 1) + ".png"));
    f.deleteFile();
    juce::FileOutputStream os(f);
    juce::PNGImageFormat().writeImageToStream(img, os);
  }
  p.setLearn(-1);
  ed->setSize(RmodView::kW * 3 / 2, RmodView::kH * 3 / 2);
  check(juce::approximatelyEqual(ed->getView().getTransform().getScaleFactor(), 1.5f), "window scales to 150%");
  ed->addToDesktop(juce::ComponentPeer::windowHasTitleBar);
  juce::MessageManager::getInstance()->runDispatchLoopUntil(200);
  if (auto* peer = ed->getPeer())
    check(peer->getAvailableRenderingEngines()[peer->getCurrentRenderingEngine()] == "Software Renderer", "real window uses the software renderer");
  ed->removeFromDesktop();
  printf("screenshots: ui_1.png .. ui_8.png in %s\n", juce::File::getCurrentWorkingDirectory().getFullPathName().toRawUTF8());
}
}  // namespace

int main() {
  juce::ScopedJuceInitialiser_GUI gui;
  coreChecks();
  processorChecks();
  undoChecks();
  presetChecks();
  uiChecks();
  printf("\n%s (%d failed)\n", fails == 0 ? "ALL PASSED" : "SOME CHECKS FAILED", fails);
  return fails;
}
