#include "PluginProcessor.h"
#include "PluginEditor.h"

using mmfx::Modulator;

namespace {
using APF = juce::AudioParameterFloat;
using APC = juce::AudioParameterChoice;
using APB = juce::AudioParameterBool;
using Range = juce::NormalisableRange<float>;

juce::AudioParameterFloatAttributes attr(std::function<juce::String(float)> fn) {
  return juce::AudioParameterFloatAttributes().withStringFromValueFunction([fn](float v, int) { return fn(v); });
}
juce::String percent(float v) { return juce::String(juce::roundToInt(v * 100.0f)) + "%"; }
juce::String db(float v) { return juce::String(v, 1) + " dB"; }
}  // namespace

juce::AudioProcessorValueTreeState::ParameterLayout RmodProcessor::createLayout() {
  std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
  juce::StringArray types, waves, models, notes, outs, chans, ccs;
  for (int i = 0; i < Modulator::TYPE_COUNT; ++i) types.add(Modulator::typeName(i));
  for (int i = 0; i < Modulator::WAVE_COUNT; ++i) waves.add(Modulator::waveName(i));
  for (int i = 0; i < Modulator::kModels; ++i) models.add(Modulator::modelName(i));
  for (int i = 0; i < Modulator::kNotes; ++i) notes.add(Modulator::noteName(i));
  for (int i = 0; i < rmod::OUT_KIND_COUNT; ++i) outs.add(rmod::outKindName(i));
  for (int i = 1; i <= 16; ++i) chans.add(juce::String(i));
  for (int i = 0; i <= rmod::kMaxCC; ++i) ccs.add("CC " + juce::String(i));

  for (int m = 0; m < kMods; ++m) {
    const juce::String pre = "mod" + juce::String(m + 1) + "_", nm = "Mod " + juce::String(m + 1) + " ";
    auto id = [&](const char* s) { return juce::ParameterID { pre + s, 1 }; };
    auto nmf = [&](const char* s) { return nm + s; };
    // The modulator (same parameters and ranges as in Recursive).
    p.push_back(std::make_unique<APC>(id("type"), nmf("Type"), types, 0));
    p.push_back(std::make_unique<APC>(id("sync"), nmf("Sync"), juce::StringArray { "Free", "Sync" }, 1));
    {
      Range r(0.01f, 40.0f, 0.001f);
      r.setSkewForCentre(1.0f);
      p.push_back(std::make_unique<APF>(id("rate"), nmf("Rate"), r, 1.0f,
          attr([](float v) { return v < 1.0f ? juce::String(v, 2) + " Hz" : juce::String(v, 1) + " Hz"; })));
    }
    p.push_back(std::make_unique<APC>(id("note"), nmf("Note"), notes, 6));
    p.push_back(std::make_unique<APC>(id("wave"), nmf("Waveform"), waves, 0));
    p.push_back(std::make_unique<APF>(id("shape"), nmf("Shape"), Range(0.0f, 1.0f, 0.0001f), 0.5f, attr(percent)));
    p.push_back(std::make_unique<APF>(id("phase"), nmf("Phase"), Range(0.0f, 1.0f, 0.0001f), 0.0f,
        attr([](float v) { return juce::String(juce::roundToInt(v * 360.0f)) + juce::String(juce::CharPointer_UTF8("\xc2\xb0")); })));
    p.push_back(std::make_unique<APB>(id("rndph"), nmf("Random Phase"), false));
    {
      Range a(0.1f, 1000.0f, 0.01f); a.setSkewForCentre(30.0f);
      p.push_back(std::make_unique<APF>(id("atk"), nmf("Attack"), a, 10.0f,
          attr([](float v) { return v < 10.0f ? juce::String(v, 1) + " ms" : juce::String(juce::roundToInt(v)) + " ms"; })));
      Range rl(1.0f, 5000.0f, 0.1f); rl.setSkewForCentre(300.0f);
      p.push_back(std::make_unique<APF>(id("rel"), nmf("Release"), rl, 200.0f,
          attr([](float v) { return juce::String(juce::roundToInt(v)) + " ms"; })));
    }
    p.push_back(std::make_unique<APF>(id("thresh"), nmf("Threshold"), Range(-60.0f, 0.0f, 0.01f), -50.0f, attr(db)));
    p.push_back(std::make_unique<APF>(id("gain"), nmf("Gain"), Range(-24.0f, 24.0f, 0.01f), 0.0f, attr(db)));
    p.push_back(std::make_unique<APC>(id("model"), nmf("Model"), models, 0));
    p.push_back(std::make_unique<APF>(id("speed"), nmf("Speed"), Range(0.0f, 1.0f, 0.0001f), 0.5f, attr(percent)));
    p.push_back(std::make_unique<APF>(id("curve"), nmf("Curve"), Range(-1.0f, 1.0f, 0.0001f), 0.0f, attr(percent)));
    p.push_back(std::make_unique<APF>(id("skew"), nmf("Skew"), Range(-1.0f, 1.0f, 0.0001f), 0.0f, attr(percent)));
    p.push_back(std::make_unique<APC>(id("oneshot"), nmf("Mode"), juce::StringArray { "Loop", "One-Shot" }, 0));
    p.push_back(std::make_unique<APB>(id("snap"), nmf("Snap to Grid"), true));
    p.push_back(std::make_unique<APC>(id("grid"), nmf("Grid"), juce::StringArray { "2", "4", "8", "16", "32" }, 2));
    p.push_back(std::make_unique<APF>(id("steps"), nmf("Steps"), Range(1.0f, 32.0f, 1.0f), 16.0f,
        attr([](float v) { return juce::String(juce::roundToInt(v)); })));
    p.push_back(std::make_unique<APC>(id("slope"), nmf("Slope"),
        juce::StringArray { "No Slope", "Rising Edges", "Falling Edges", "All Edges" }, 0));
    p.push_back(std::make_unique<APF>(id("slamt"), nmf("Slope Amount"), Range(0.0f, 1.0f, 0.0001f), 0.3f, attr(percent)));
    p.push_back(std::make_unique<APF>(id("macro"), nmf("Macro"), Range(0.0f, 1.0f, 0.0001f), 0.0f, attr(percent)));
    // Its MIDI output. Defaults: CC 20..27 (unused by most synths) on channel 1.
    p.push_back(std::make_unique<APC>(id("out"), nmf("Send As"), outs, rmod::OUT_CC));
    p.push_back(std::make_unique<APC>(id("ch"), nmf("Channel"), chans, 0));
    p.push_back(std::make_unique<APC>(id("cc"), nmf("CC Number"), ccs, 20 + m));
    p.push_back(std::make_unique<APF>(id("min"), nmf("Min"), Range(0.0f, 1.0f, 0.0001f), 0.0f, attr(percent)));
    p.push_back(std::make_unique<APF>(id("max"), nmf("Max"), Range(0.0f, 1.0f, 0.0001f), 1.0f, attr(percent)));
  }
  p.push_back(std::make_unique<APB>(juce::ParameterID { "thru", 1 }, "MIDI Thru", false));
  p.push_back(std::make_unique<APB>(juce::ParameterID { "retrig", 1 }, "Notes Retrigger", false));
  p.push_back(std::make_unique<APC>(juce::ParameterID { "stopped", 1 }, "When Stopped",
                                    juce::StringArray { "Keep Running", "Hold" }, 0));
  return { p.begin(), p.end() };
}

RmodProcessor::RmodProcessor()
    : AudioProcessor(BusesProperties()
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)
                         .withInput("Input", juce::AudioChannelSet::stereo(),
                                    juce::PluginHostType::getPluginLoadedAs() == juce::AudioProcessor::wrapperType_Standalone)
                         .withInput("Sidechain", juce::AudioChannelSet::stereo(), false)),
      apvts(*this, nullptr, "RecursiveMod", createLayout()) {
  for (int m = 0; m < kMods; ++m) {
    auto r = [&](const char* w) { return apvts.getRawParameterValue(params::modId(m, w)); };
    raw_[size_t(m)] = { r("type"), r("sync"), r("rate"), r("note"), r("wave"), r("shape"), r("phase"), r("rndph"),
                        r("atk"), r("rel"), r("thresh"), r("gain"), r("model"), r("speed"), r("curve"), r("skew"),
                        r("oneshot"), r("steps"), r("slope"), r("slamt"), r("macro"), r("out"), r("ch"), r("cc"),
                        r("min"), r("max") };
    modBox_[size_t(m)] = std::make_unique<mmfx::LatestBox<mmfx::ModData>>();
    lastSent[size_t(m)].store(-1);
  }
  thruRaw_ = apvts.getRawParameterValue("thru");
  stoppedRaw_ = apvts.getRawParameterValue("stopped");
  retrigRaw_ = apvts.getRawParameterValue("retrig");
  modStateLoaded();
  for (auto* prm : getParameters()) prm->addListener(this);

  if (wrapperType == wrapperType_Standalone) {
   #if JUCE_MAC || JUCE_LINUX
    virtualOut_ = juce::MidiOutput::createNewDevice("Recursive Mod Out");
   #elif JUCE_WINDOWS
    winVirtualOut_ = std::make_unique<rmod::WinVirtualMidiPort>("Recursive Mod Out");
    if (!winVirtualOut_->isOpen()) winVirtualOut_.reset();
   #endif
  }
}

RmodProcessor::~RmodProcessor() = default;

bool RmodProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
  const auto out = layouts.getMainOutputChannelSet();
  if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
  for (const auto& in : layouts.inputBuses)
    if (!in.isDisabled() && in != juce::AudioChannelSet::stereo() && in != juce::AudioChannelSet::mono()) return false;
  return true;
}

void RmodProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
  sr_ = sampleRate > 0.0 ? sampleRate : 48000.0;
  for (auto& m : mods_) m.prepare(sr_);
  for (auto& o : mappers_) o.reset();
  const size_t n = size_t(std::max(samplesPerBlock, 8192));
  scL_.assign(n, 0.0f);
  scR_.assign(n, 0.0f);
  out_.ensureSize(32768);
}

float RmodProcessor::unipolar(int m) const {
  const auto& mod = mods_[size_t(m)];
  float v = mod.value();
  if (Modulator::bipolar(mod.params.type)) v = 0.5f + 0.5f * v;
  return juce::jlimit(0.0f, 1.0f, v);
}

rmod::OutSettings RmodProcessor::outSettings(int m) const {
  const auto& R = raw_[size_t(m)];
  rmod::OutSettings s;
  s.kind = juce::roundToInt(R.out->load());
  s.channel = juce::roundToInt(R.ch->load()) + 1;
  s.number = juce::roundToInt(R.cc->load());
  s.lo = R.min->load();
  s.hi = R.max->load();
  return s;
}

juce::String RmodProcessor::outLabel(const rmod::OutSettings& s, bool shortForm) {
  const juce::String dot(juce::CharPointer_UTF8(" \xc2\xb7 "));
  const juce::String ch = shortForm ? dot + juce::String(s.channel) : "  on ch " + juce::String(s.channel);
  juce::String what;
  switch (s.kind) {
    case rmod::OUT_CC14: what = "CC " + juce::String(rmod::ccNumber(s)) + "+" + juce::String(rmod::ccNumber(s) + 32); break;
    case rmod::OUT_PITCHBEND: what = shortForm ? "Bend" : "Pitch Bend"; break;
    case rmod::OUT_PRESSURE: what = shortForm ? "Press." : "Pressure"; break;
    default: what = "CC " + juce::String(rmod::ccNumber(s)); break;
  }
  return what + ch;
}

void RmodProcessor::setLearn(int slot) {
  learn_.store(slot >= 0 && slot < kMods ? slot : -1);
  for (auto& r : resend_) r.store(true);  // everyone resends their value when learn changes
}

void RmodProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
  juce::ScopedNoDenormals noDenormals;
  const int n = buffer.getNumSamples();

  // 1. Side-chain (else main input) audio for the envelope followers, copied before the output is cleared.
  bool haveAudio = false;
  if (n <= int(scL_.size())) {
    for (int bus : { 1, 0 }) {
      if (bus >= getBusCount(true)) continue;
      auto* b = getBus(true, bus);
      if (b == nullptr || !b->isEnabled() || b->getNumberOfChannels() == 0) continue;
      auto in = getBusBuffer(buffer, true, bus);
      if (in.getNumChannels() == 0) continue;
      std::copy(in.getReadPointer(0), in.getReadPointer(0) + n, scL_.begin());
      const float* r = in.getReadPointer(std::min(1, in.getNumChannels() - 1));
      std::copy(r, r + n, scR_.begin());
      haveAudio = true;
      break;
    }
  }
  buffer.clear();  // no audio comes out

  // 2. Transport.
  bool hasTransport = false, playing = false;
  double bpm = 120.0, ppq = 0.0;
  if (auto* ph = getPlayHead())
    if (auto pos = ph->getPosition()) {
      hasTransport = true;
      playing = pos->getIsPlaying();
      if (auto b = pos->getBpm()) bpm = std::max(1.0, *b);
      if (auto q = pos->getPpqPosition()) ppq = *q;
    }
  const bool hold = juce::roundToInt(stoppedRaw_->load()) == 1;
  const bool paused = hold && hasTransport && !playing;

  // 3. Incoming MIDI: note-ons retrigger; Thru passes everything on.
  out_.clear();
  const bool thru = thruRaw_->load() > 0.5f;
  const bool notesRetrigger = retrigRaw_->load() > 0.5f;
  std::array<int, 128> noteOns {};
  int nNotes = 0;
  for (const auto meta : midi) {
    const auto msg = meta.getMessage();
    if (notesRetrigger && msg.isNoteOn() && nNotes < int(noteOns.size())) noteOns[size_t(nNotes++)] = meta.samplePosition;
    if (thru) out_.addEvent(msg, meta.samplePosition);
  }

  // 4. Settings, once per block.
  std::array<rmod::OutSettings, kMods> outs;
  for (int m = 0; m < kMods; ++m) {
    auto& mod = mods_[size_t(m)];
    const auto& R = raw_[size_t(m)];
    auto F = [](std::atomic<float>* a) { return a->load(); };
    auto I = [](std::atomic<float>* a) { return juce::roundToInt(a->load()); };
    auto& p = mod.params;
    p.type = I(R.type);
    p.sync = I(R.sync) == 1;
    p.rateHz = F(R.rate);
    p.note = I(R.note);
    p.wave = I(R.wave);
    p.shape = F(R.shape);
    p.phase = F(R.phase);
    p.randomPhase = R.rndph->load() > 0.5f;
    p.attackMs = F(R.atk);
    p.releaseMs = F(R.rel);
    p.thresholdDb = F(R.thresh);
    p.gainDb = F(R.gain);
    p.model = I(R.model);
    p.speed = F(R.speed);
    p.curve = F(R.curve);
    p.skew = F(R.skew);
    p.oneShot = I(R.oneshot) == 1;
    p.steps = I(R.steps);
    p.slope = I(R.slope);
    p.slopeAmount = F(R.slamt);
    p.macro = F(R.macro);
    if (modBox_[size_t(m)]->fetch(modScratch_)) mod.setData(modScratch_);
    outs[size_t(m)] = outSettings(m);
    if (resend_[size_t(m)].exchange(false)) mappers_[size_t(m)].reset();
  }
  const int learn = learn_.load();

  // 5. Run in small steps; each step may send one message per modulator (only when its value changed).
  rmod::OutEvent ev[2];
  for (int pos = 0; pos < n; pos += kStep) {
    const int len = std::min(kStep, n - pos);
    bool retrigger = false;
    for (int k = 0; k < nNotes; ++k)
      if (noteOns[size_t(k)] >= pos && noteOns[size_t(k)] < pos + len) retrigger = true;
    const mmfx::ModClock clock { ppq + double(pos) / sr_ * bpm / 60.0, bpm, playing };
    for (int m = 0; m < kMods; ++m) {
      auto& mod = mods_[size_t(m)];
      const int type = mod.params.type;
      if (type == Modulator::ENV) {
        if (haveAudio) mod.listen(scL_.data() + pos, scR_.data() + pos, len);
        else {
          // Nothing plugged in: let the follower fall back to silence.
          static const float zeros[kStep] = {};
          mod.listen(zeros, zeros, len);
        }
      }
      if (type == Modulator::OFF) {
        mod.tick(len, clock, false);
        mappers_[size_t(m)].reset();  // sends its value straight away when switched on again
        continue;
      }
      const bool still = paused && type != Modulator::ENV && type != Modulator::MACRO;
      if (!still) mod.tick(len, clock, retrigger);
      if (learn >= 0 && learn != m) continue;
      const int count = mappers_[size_t(m)].update(unipolar(m), outs[size_t(m)], ev);
      for (int e = 0; e < count; ++e) out_.addEvent(ev[e].data, ev[e].size, pos);
      if (count > 0) lastSent[size_t(m)].store(mappers_[size_t(m)].lastValue(), std::memory_order_relaxed);
    }
  }
  midi.swapWith(out_);
  if (!midi.isEmpty()) {
    if (virtualOut_ != nullptr) virtualOut_->sendBlockOfMessagesNow(midi);
    if (winVirtualOut_ != nullptr) winVirtualOut_->send(midi);
  }
}

// ---- Drawn curves / steps -------------------------------------------------------

void RmodProcessor::setModData(int i, const mmfx::ModData& d) {
  if (i < 0 || i >= kMods) return;
  modData_[size_t(i)] = d;
  modBox_[size_t(i)]->publish(d);
  writeModDataToState(i);
  if (!loadingPreset_.load()) presetDirty.store(true);
}

namespace {
// One knob / menu / button change, from the value before the gesture to the value after it.
struct ParamAction : juce::UndoableAction {
  ParamAction(juce::RangedAudioParameter& p, float from, float to) : prm(p), a(from), b(to) {}
  bool perform() override { set(b); return true; }
  bool undo() override { set(a); return true; }
  void set(float v) { prm.beginChangeGesture(); prm.setValueNotifyingHost(v); prm.endChangeGesture(); }
  int getSizeInUnits() override { return 1; }
  juce::RangedAudioParameter& prm;
  float a, b;
};
// One edit of a drawn shape or step sequence.
struct ModDataAction : juce::UndoableAction {
  ModDataAction(RmodProcessor& p, int i, const mmfx::ModData& a, const mmfx::ModData& b) : proc(p), idx(i), from(a), to(b) {}
  bool perform() override { proc.setModData(idx, to); return true; }
  bool undo() override { proc.setModData(idx, from); return true; }
  int getSizeInUnits() override { return 2; }
  RmodProcessor& proc;
  int idx;
  mmfx::ModData from, to;
};
}  // namespace

// The edit is already applied (setModData / previewModData); this records it as one undo step.
void RmodProcessor::commitModData(int i, const mmfx::ModData& before, const juce::String& name) {
  if (i < 0 || i >= kMods) return;
  writeModDataToState(i);
  if (undoing_) return;
  undoManager.beginNewTransaction(name);
  undoManager.perform(new ModDataAction(*this, i, before, modData_[size_t(i)]));
}

void RmodProcessor::parameterGestureChanged(int index, bool starting) {
  if (!juce::MessageManager::existsAndIsCurrentThread() || undoing_) return;
  auto* p = dynamic_cast<juce::RangedAudioParameter*>(getParameters()[index]);
  if (p == nullptr) return;
  if (starting) { gestureStart_[index] = p->getValue(); return; }
  auto it = gestureStart_.find(index);
  if (it == gestureStart_.end()) return;
  const float from = it->second, to = p->getValue();
  gestureStart_.erase(it);
  if (std::abs(from - to) < 1e-6f) return;
  undoManager.beginNewTransaction(p->getName(64));
  undoManager.perform(new ParamAction(*p, from, to));
}

bool RmodProcessor::undo() { const juce::ScopedValueSetter<bool> s(undoing_, true); return undoManager.undo(); }
bool RmodProcessor::redo() { const juce::ScopedValueSetter<bool> s(undoing_, true); return undoManager.redo(); }

void RmodProcessor::writeModDataToState(int i) {
  auto tree = apvts.state.getOrCreateChildWithName("MODDATA", nullptr);
  const auto& d = modData_[size_t(i)];
  juce::StringArray nodes, steps;
  for (int k = 0; k < d.nodeCount; ++k)
    nodes.add(juce::String(d.nodes[k].x, 4) + " " + juce::String(d.nodes[k].y, 4) + " " + juce::String(d.nodes[k].curve, 3));
  for (int k = 0; k < mmfx::ModData::kMaxSteps; ++k) steps.add(juce::String(d.steps[k], 4));
  tree.setProperty("shape" + juce::String(i + 1), nodes.joinIntoString(";"), nullptr);
  tree.setProperty("steps" + juce::String(i + 1), steps.joinIntoString(","), nullptr);
}

mmfx::ModData RmodProcessor::parseModData(const juce::ValueTree& tree, int i) {
  mmfx::ModData d;
  if (tree.isValid()) {
    const auto nodes = juce::StringArray::fromTokens(tree.getProperty("shape" + juce::String(i + 1)).toString(), ";", "");
    if (nodes.size() >= 2) {
      d.nodeCount = 0;
      for (const auto& nd : nodes) {
        const auto v = juce::StringArray::fromTokens(nd, " ", "");
        if (v.size() < 3 || d.nodeCount >= mmfx::ModData::kMaxNodes) continue;
        d.nodes[d.nodeCount++] = { v[0].getFloatValue(), v[1].getFloatValue(), v[2].getFloatValue() };
      }
      d.sortNodes();
    }
    const auto steps = juce::StringArray::fromTokens(tree.getProperty("steps" + juce::String(i + 1)).toString(), ",", "");
    for (int k = 0; k < std::min(steps.size(), mmfx::ModData::kMaxSteps); ++k)
      d.steps[k] = juce::jlimit(0.0f, 1.0f, steps[k].getFloatValue());
  }
  return d;
}

void RmodProcessor::modStateLoaded() {
  const auto tree = apvts.state.getChildWithName("MODDATA");
  for (int i = 0; i < kMods; ++i) {
    modData_[size_t(i)] = parseModData(tree, i);
    modBox_[size_t(i)]->publish(modData_[size_t(i)]);
  }
}

// ---- Presets ---------------------------------------------------------------------------

namespace {
bool sameData(const mmfx::ModData& a, const mmfx::ModData& b) {
  if (a.nodeCount != b.nodeCount) return false;
  for (int k = 0; k < a.nodeCount; ++k)
    if (a.nodes[k].x != b.nodes[k].x || a.nodes[k].y != b.nodes[k].y || a.nodes[k].curve != b.nodes[k].curve) return false;
  for (int k = 0; k < mmfx::ModData::kMaxSteps; ++k)
    if (a.steps[k] != b.steps[k]) return false;
  return true;
}
}  // namespace

// Moves every modulator parameter to `normalised` (or its default when not listed) and the drawn data to `data`,
// as ONE undo step.
void RmodProcessor::applyPreset(const std::map<juce::String, float>& normalised, const std::array<mmfx::ModData, kMods>& data,
                                const juce::String& name) {
  const juce::ScopedValueSetter<bool> quietUndo(undoing_, true);  // no step per knob
  loadingPreset_.store(true);
  undoManager.beginNewTransaction("Preset: " + name);
  for (auto* prm : getParameters()) {
    auto* r = dynamic_cast<juce::RangedAudioParameter*>(prm);
    if (r == nullptr) continue;
    const auto id = r->getParameterID();
    const bool isMod = id.startsWith("mod");
    if (!isMod && id != "retrig") continue;
    auto it = normalised.find(id);
    if (it == normalised.end() && !isMod) continue;  // Notes Retrigger: only when the preset names it
    const float to = it != normalised.end() ? it->second : r->getDefaultValue(), from = r->getValue();
    if (std::abs(to - from) > 1e-7f) undoManager.perform(new ParamAction(*r, from, to));
  }
  for (int i = 0; i < kMods; ++i)
    if (!sameData(modData_[size_t(i)], data[size_t(i)])) undoManager.perform(new ModDataAction(*this, i, modData_[size_t(i)], data[size_t(i)]));
  loadingPreset_.store(false);
  presetName = name;
  presetDirty.store(false);
  gestureStart_.clear();
}

void RmodProcessor::loadFactory(int index) {
  const auto& list = rmpresets::factory();
  if (index < 0 || index >= int(list.size())) return;
  const auto& f = list[size_t(index)];
  std::map<juce::String, float> norm;
  std::array<mmfx::ModData, kMods> data;
  auto set = [&](const juce::String& id, float plain) {
    if (auto* p = apvts.getParameter(id)) norm[id] = p->convertTo0to1(plain);
  };
  for (const auto& sl : f.slots) {
    if (sl.slot < 0 || sl.slot >= kMods) continue;
    for (const auto& v : sl.values) set(params::modId(sl.slot, v.id), v.plain);
    auto& d = data[size_t(sl.slot)];
    if (sl.shape >= 0) d.setPreset(sl.shape);
    for (size_t k = 0; k < sl.steps.size() && k < size_t(mmfx::ModData::kMaxSteps); ++k) d.steps[k] = juce::jlimit(0.0f, 1.0f, sl.steps[k]);
  }
  if (f.retrig >= 0) set("retrig", float(f.retrig));
  applyPreset(norm, data, f.name);
  presetIndex = index;
}

bool RmodProcessor::loadUserPreset(const juce::File& file) {
  auto xml = juce::XmlDocument::parse(file);
  if (!xml) return false;
  const auto state = juce::ValueTree::fromXml(*xml);
  if (!state.isValid() || !state.hasType(apvts.state.getType())) return false;
  std::map<juce::String, float> norm;
  for (const auto& child : state) {
    if (!child.hasType("PARAM")) continue;
    const auto id = child.getProperty("id").toString();
    if (auto* p = apvts.getParameter(id)) norm[id] = p->convertTo0to1(float(child.getProperty("value")));
  }
  std::array<mmfx::ModData, kMods> data;
  const auto tree = state.getChildWithName("MODDATA");
  for (int i = 0; i < kMods; ++i) data[size_t(i)] = parseModData(tree, i);
  applyPreset(norm, data, file.getFileNameWithoutExtension());
  presetIndex = int(rmpresets::factory().size()) + rmpresets::userPresets().indexOf(file);
  return true;
}

bool RmodProcessor::saveUserPreset(const juce::String& name) {
  const auto clean = juce::File::createLegalFileName(name.trim());
  if (clean.isEmpty()) return false;
  auto folder = rmpresets::userFolder();
  if (!folder.createDirectory()) return false;
  auto state = apvts.copyState();
  for (auto id : { "uiWidth", "presetName", "presetDirty", "presetIndex" }) state.removeProperty(id, nullptr);
  for (int c = state.getNumChildren() - 1; c >= 0; --c) {  // the wiring of this DAW session is not part of a sound
    const auto id = state.getChild(c).getProperty("id").toString();
    if (id == "thru" || id == "stopped") state.removeChild(c, nullptr);
  }
  const auto file = folder.getChildFile(clean + ".rmpreset");
  auto xml = state.createXml();
  if (!xml || !xml->writeTo(file)) return false;
  presetName = clean;
  presetDirty.store(false);
  presetIndex = int(rmpresets::factory().size()) + rmpresets::userPresets().indexOf(file);
  return true;
}

// ---- State -------------------------------------------------------------------------

void RmodProcessor::getStateInformation(juce::MemoryBlock& dest) {
  apvts.state.setProperty("presetName", presetName, nullptr);
  apvts.state.setProperty("presetDirty", presetDirty.load(), nullptr);
  apvts.state.setProperty("presetIndex", presetIndex, nullptr);
  if (auto xml = apvts.copyState().createXml()) copyXmlToBinary(*xml, dest);
}

void RmodProcessor::setStateInformation(const void* data, int size) {
  if (auto xml = getXmlFromBinary(data, size))
    if (xml->hasTagName(apvts.state.getType())) {
      apvts.replaceState(juce::ValueTree::fromXml(*xml));
      modStateLoaded();
      setLearn(-1);
      // Which preset this was (a session from before presets existed counts as an edited Init).
      const bool known = apvts.state.hasProperty("presetName");
      presetName = known ? apvts.state.getProperty("presetName").toString() : juce::String("Init");
      presetDirty.store(known ? bool(apvts.state.getProperty("presetDirty", false)) : true);
      presetIndex = known ? int(apvts.state.getProperty("presetIndex", 0)) : 0;
      gestureStart_.clear();
      undoManager.clearUndoHistory();  // a loaded project starts with a fresh history
    }
}

juce::AudioProcessorEditor* RmodProcessor::createEditor() { return new RmodEditor(*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RmodProcessor(); }
