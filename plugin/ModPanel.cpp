#include "ModPanel.h"
#include "Theme.h"

using mmfx::ModData;
using mmfx::Modulator;

namespace {
int typeOf(RmodProcessor& p, int slot) {
  return juce::roundToInt(p.apvts.getRawParameterValue(params::modId(slot, "type"))->load());
}
float valOf(RmodProcessor& p, int slot, const char* w) {
  return p.apvts.getRawParameterValue(params::modId(slot, w))->load();
}
}  // namespace

juce::Colour ModPanel::slotColour(int s) {
  // Recursive's four, then four more spread around the colour wheel.
  static const juce::uint32 c[] = { 0xff7fe3a0, 0xff5fd3e8, 0xffb59aff, 0xffffa64d,
                                    0xffff6b6b, 0xffe8d75a, 0xffff7fc8, 0xff6f9bff };
  return juce::Colour(c[juce::jlimit(0, 7, s)]);
}

// ---- Scope ------------------------------------------------------------------------

double ModScope::windowSeconds(RmodProcessor& p) {
  static const double w[] = { 0.5, 1.0, 2.0, 4.0, 8.0, 16.0 };
  return w[juce::jlimit(0, 5, int(p.apvts.state.getProperty("modView", 2)))];
}

void ModScope::mouseDown(const juce::MouseEvent&) {
  const int v = (int(proc.apvts.state.getProperty("modView", 2)) + 1) % 6;
  proc.apvts.state.setProperty("modView", v, nullptr);
  if (auto* parent = getParentComponent()) parent->repaint();
}

void ModScope::paint(juce::Graphics& g) {
  auto r = getLocalBounds().toFloat();
  g.setColour(theme::screen);
  g.fillRoundedRectangle(r, 4.0f);
  const int type = typeOf(proc, slot);
  const bool bip = Modulator::bipolar(type);  // how the history is stored
  auto pr = r.reduced(4.0f, 5.0f);
  g.setColour(theme::grid);
  g.drawHorizontalLine(int(pr.getBottom()), pr.getX(), pr.getRight());
  g.drawHorizontalLine(int(pr.getY()), pr.getX(), pr.getRight());
  if (bip) g.drawHorizontalLine(int(pr.getCentreY()), pr.getX(), pr.getRight());
  auto& mod = proc.modulator(slot);
  const double secs = windowSeconds(proc);
  const int count = std::min(Modulator::kHist - 1, int(secs / Modulator::kHistStep));
  const int end = mod.histPos.load(std::memory_order_acquire);
  juce::Path path;
  for (int i = 0; i < count; ++i) {
    const int idx = (end - count + i + Modulator::kHist * 4) % Modulator::kHist;
    float v = mod.hist[idx].load(std::memory_order_relaxed);
    if (bip) v = 0.5f + 0.5f * v;
    const float x = pr.getX() + pr.getWidth() * float(i) / float(std::max(1, count - 1));
    const float y = pr.getBottom() - pr.getHeight() * juce::jlimit(0.0f, 1.0f, v);
    if (i == 0) path.startNewSubPath(x, y); else path.lineTo(x, y);
  }
  if (type != Modulator::OFF) theme::glowStroke(g, path, ModPanel::slotColour(slot), 1.4f);
  g.setColour(theme::dim);
  g.setFont(juce::FontOptions(10.0f));
  g.drawText(juce::String(secs, secs < 1.0 ? 1 : 0) + " s", r.reduced(6.0f, 3.0f), juce::Justification::topRight);
  if (type == Modulator::OFF) {
    g.setFont(juce::FontOptions(13.0f));
    g.drawText("Empty slot: pick a type above", r, juce::Justification::centred);
  }
}

// ---- Shape editor -----------------------------------------------------------------------

ShapeEditor::ShapeEditor(RmodProcessor& p, int s) : proc(p), slot(s) {
  setTooltip("Draw the curve: double-click to add a point (or delete one), drag points to move them (Shift = fine, "
             "Ctrl = only sideways, Alt = only up/down). Drag a line between points up or down to bend it; "
             "Ctrl-click a line to make it straight. The first and last points share their level (a seamless loop).");
}

int ShapeEditor::gridLines() const {
  static const int n[] = { 2, 4, 8, 16, 32 };
  return n[juce::jlimit(0, 4, juce::roundToInt(valOf(proc, slot, "grid")))];
}
bool ShapeEditor::snapOn() const { return valOf(proc, slot, "snap") > 0.5f; }

juce::Point<float> ShapeEditor::toScreen(float x, float y) const {
  auto p = plot();
  return { p.getX() + x * p.getWidth(), p.getBottom() - y * p.getHeight() };
}
juce::Point<float> ShapeEditor::toModel(juce::Point<float> s) const {
  auto p = plot();
  return { (s.x - p.getX()) / p.getWidth(), (p.getBottom() - s.y) / p.getHeight() };
}

int ShapeEditor::nodeAt(juce::Point<float> s) const {
  const auto& d = proc.getModData(slot);
  for (int i = d.nodeCount - 1; i >= 0; --i)
    if (toScreen(d.nodes[i].x, d.nodes[i].y).getDistanceFrom(s) <= 7.0f) return i;
  return -1;
}

int ShapeEditor::segmentAt(juce::Point<float> s) const {
  const auto& d = proc.getModData(slot);
  const auto m = toModel(s);
  for (int i = 0; i + 1 < d.nodeCount; ++i)
    if (m.x >= d.nodes[i].x && m.x <= d.nodes[i + 1].x) {
      const float y = d.shapeAt(m.x);
      if (std::abs(toScreen(m.x, y).y - s.y) <= 10.0f) return i;
      return -1;
    }
  return -1;
}

void ShapeEditor::paint(juce::Graphics& g) {
  auto r = getLocalBounds().toFloat();
  g.setColour(theme::screen);
  g.fillRoundedRectangle(r, 4.0f);
  auto p = plot();
  const int gl = gridLines();
  g.setColour(theme::grid);
  for (int i = 1; i < gl; ++i) g.drawVerticalLine(int(p.getX() + p.getWidth() * float(i) / float(gl)), p.getY(), p.getBottom());
  for (int i = 1; i < 4; ++i) g.drawHorizontalLine(int(p.getY() + p.getHeight() * float(i) / 4.0f), p.getX(), p.getRight());
  const auto& d = proc.getModData(slot);
  const auto col = ModPanel::slotColour(slot);
  juce::Path curve, fill;
  const int steps = int(p.getWidth());
  for (int i = 0; i <= steps; ++i) {
    const float x = float(i) / float(steps);
    const auto pt = toScreen(x, d.shapeAt(x));
    if (i == 0) { curve.startNewSubPath(pt); fill.startNewSubPath(p.getX(), p.getBottom()); }
    else curve.lineTo(pt);
    fill.lineTo(pt);
  }
  fill.lineTo(p.getRight(), p.getBottom());
  fill.closeSubPath();
  g.setColour(col.withAlpha(0.10f));
  g.fillPath(fill);
  theme::glowStroke(g, curve, col, 1.5f);
  for (int i = 0; i < d.nodeCount; ++i) {
    const auto pt = toScreen(d.nodes[i].x, d.nodes[i].y);
    g.setColour(i == dragNode ? theme::text : col);
    g.fillEllipse(juce::Rectangle<float>(8.0f, 8.0f).withCentre(pt));
    g.setColour(theme::screen);
    g.fillEllipse(juce::Rectangle<float>(3.0f, 3.0f).withCentre(pt));
  }
  // Where it plays now.
  if (typeOf(proc, slot) == Modulator::SHAPE) {
    const float ph = proc.modulator(slot).shownPhase.load();
    const auto pt = toScreen(ph, d.shapeAt(ph));
    g.setColour(theme::text.withAlpha(0.35f));
    g.drawVerticalLine(int(pt.x), p.getY(), p.getBottom());
    g.setColour(theme::text);
    g.fillEllipse(juce::Rectangle<float>(6.0f, 6.0f).withCentre(pt));
  }
}

void ShapeEditor::mouseDown(const juce::MouseEvent& e) {
  before = proc.getModData(slot);
  start = before;
  changed = false;
  grab = e.position;
  dragNode = nodeAt(e.position);
  dragSeg = dragNode < 0 ? segmentAt(e.position) : -1;
  if (dragSeg >= 0 && (e.mods.isCtrlDown() || e.mods.isCommandDown())) {  // straighten
    auto d = start;
    d.nodes[dragSeg].curve = 0.0f;
    proc.setModData(slot, d);
    proc.commitModData(slot, before, "Straighten curve");
    dragSeg = -1;
  }
  repaint();
}

void ShapeEditor::mouseDrag(const juce::MouseEvent& e) {
  auto d = start;
  if (dragNode >= 0) {
    const bool fine = e.mods.isShiftDown();
    const bool onlyX = e.mods.isCtrlDown() || e.mods.isCommandDown();
    const bool onlyY = e.mods.isAltDown();
    auto delta = toModel(e.position) - toModel(grab);
    if (fine) delta *= 0.2f;
    auto& n = d.nodes[dragNode];
    const bool first = dragNode == 0, last = dragNode == d.nodeCount - 1;
    if (!onlyY && !first && !last) {
      float x = start.nodes[dragNode].x + delta.x;
      const float lo = d.nodes[dragNode - 1].x, hi = d.nodes[dragNode + 1].x;
      if (snapOn() && !fine) {  // pulled onto nearby grid lines
        const float gx = std::round(x * float(gridLines())) / float(gridLines());
        if (std::abs((gx - x) * plot().getWidth()) < 6.0f) x = gx;
      }
      n.x = juce::jlimit(lo, hi, x);
    }
    if (!onlyX) {
      n.y = juce::jlimit(0.0f, 1.0f, start.nodes[dragNode].y + delta.y);
      if (first) d.nodes[d.nodeCount - 1].y = n.y;  // the ends share their level
      if (last) d.nodes[0].y = n.y;
    }
  } else if (dragSeg >= 0) {
    const float up = (grab.y - e.position.y) / plot().getHeight();
    const bool rising = d.nodes[dragSeg + 1].y >= d.nodes[dragSeg].y;
    d.nodes[dragSeg].curve = juce::jlimit(-1.0f, 1.0f, start.nodes[dragSeg].curve + (rising ? -2.0f : 2.0f) * up);
  } else {
    return;
  }
  changed = true;
  proc.previewModData(slot, d);
  repaint();
}

void ShapeEditor::mouseUp(const juce::MouseEvent&) {
  if (changed) proc.commitModData(slot, before, dragNode >= 0 ? "Move point" : "Bend curve");
  dragNode = dragSeg = -1;
  changed = false;
  repaint();
}

void ShapeEditor::mouseDoubleClick(const juce::MouseEvent& e) {
  auto d = proc.getModData(slot);
  const auto bef = d;
  const int n = nodeAt(e.position);
  if (n > 0 && n < d.nodeCount - 1) {  // delete (not the ends)
    for (int i = n; i + 1 < d.nodeCount; ++i) d.nodes[i] = d.nodes[i + 1];
    --d.nodeCount;
    proc.setModData(slot, d);
    proc.commitModData(slot, bef, "Delete point");
  } else if (n < 0 && d.nodeCount < ModData::kMaxNodes) {
    auto m = toModel(e.position);
    m.x = juce::jlimit(0.001f, 0.999f, m.x);
    m.y = juce::jlimit(0.0f, 1.0f, m.y);
    if (snapOn()) {
      m.x = juce::jlimit(0.001f, 0.999f, std::round(m.x * float(gridLines())) / float(gridLines()));
      m.y = std::round(m.y * 8.0f) / 8.0f;
    }
    d.nodes[d.nodeCount++] = { m.x, m.y, 0.0f };
    d.sortNodes();
    proc.setModData(slot, d);
    proc.commitModData(slot, bef, "Add point");
  }
  dragNode = dragSeg = -1;
  changed = false;
  repaint();
}

// ---- Step editor --------------------------------------------------------------------------

StepEditor::StepEditor(RmodProcessor& p, int s) : proc(p), slot(s) {
  setTooltip("Click or drag to set the steps. Ctrl-click = 0%. Shift + Ctrl-click = reset all. Shift-drag = move all "
             "steps up/down together. Alt-drag = draw a ramp; Shift + Alt-drag = mirrored ramps at both ends.");
}

int StepEditor::steps() const { return juce::jlimit(1, ModData::kMaxSteps, juce::roundToInt(valOf(proc, slot, "steps"))); }

int StepEditor::stepAt(float x) const {
  auto p = plot();
  return juce::jlimit(0, steps() - 1, int((x - p.getX()) / p.getWidth() * float(steps())));
}

float StepEditor::levelAt(float y) const {
  auto p = plot();
  float v = juce::jlimit(0.0f, 1.0f, (p.getBottom() - y) / p.getHeight());
  if (valOf(proc, slot, "snap") > 0.5f) v = std::round(v * 12.0f) / 12.0f;
  return v;
}

void StepEditor::paint(juce::Graphics& g) {
  auto r = getLocalBounds().toFloat();
  g.setColour(theme::screen);
  g.fillRoundedRectangle(r, 4.0f);
  auto p = plot();
  const int n = steps();
  const auto& d = proc.getModData(slot);
  const auto col = ModPanel::slotColour(slot);
  const bool live = typeOf(proc, slot) == Modulator::STEP;
  const int now = live ? juce::jlimit(0, n - 1, int(proc.modulator(slot).shownPhase.load() * float(n))) : -1;
  g.setColour(theme::grid);
  for (int i = 1; i < 4; ++i) g.drawHorizontalLine(int(p.getY() + p.getHeight() * float(i) / 4.0f), p.getX(), p.getRight());
  const float w = p.getWidth() / float(n);
  for (int i = 0; i < n; ++i) {
    const float h = p.getHeight() * juce::jlimit(0.0f, 1.0f, d.steps[i]);
    auto bar = juce::Rectangle<float>(p.getX() + float(i) * w + 1.0f, p.getBottom() - h, std::max(1.0f, w - 2.0f), h);
    g.setColour(col.withAlpha(i == now ? 0.95f : (i % 4 == 0 ? 0.6f : 0.45f)));
    g.fillRect(bar);
    g.setColour(col.brighter(0.4f));
    g.fillRect(bar.withHeight(std::min(2.0f, h)));
  }
}

void StepEditor::mouseDown(const juce::MouseEvent& e) {
  before = proc.getModData(slot);
  start = before;
  changed = false;
  from = e.position;
  lastStep = -1;
  const bool ctrl = e.mods.isCtrlDown() || e.mods.isCommandDown();
  if (ctrl && e.mods.isShiftDown()) {  // reset all
    auto d = start;
    for (auto& v : d.steps) v = 0.0f;
    proc.setModData(slot, d);
    proc.commitModData(slot, before, "Reset steps");
    mode = -1;
    repaint();
    return;
  }
  if (ctrl) {
    auto d = start;
    d.steps[stepAt(e.position.x)] = 0.0f;
    proc.setModData(slot, d);
    proc.commitModData(slot, before, "Step to 0");
    mode = -1;
    repaint();
    return;
  }
  mode = e.mods.isAltDown() ? (e.mods.isShiftDown() ? 3 : 2) : (e.mods.isShiftDown() ? 1 : 0);
  apply(e);
}

void StepEditor::mouseDrag(const juce::MouseEvent& e) { if (mode >= 0) apply(e); }

void StepEditor::apply(const juce::MouseEvent& e) {
  const int n = steps();
  auto d = (mode == 0) ? proc.getModData(slot) : start;
  if (mode == 0) {  // paint: every step the mouse passed over gets the level
    const int s = stepAt(e.position.x);
    const int a = lastStep < 0 ? s : std::min(lastStep, s), b = lastStep < 0 ? s : std::max(lastStep, s);
    for (int i = a; i <= b; ++i) d.steps[i] = levelAt(e.position.y);
    lastStep = s;
  } else if (mode == 1) {  // move all
    const float dv = (from.y - e.position.y) / plot().getHeight();
    for (int i = 0; i < n; ++i) d.steps[i] = juce::jlimit(0.0f, 1.0f, start.steps[i] + dv);
  } else {  // ramp (2) / mirrored ramps (3)
    const int s0 = stepAt(from.x), s1 = stepAt(e.position.x);
    const float v0 = levelAt(from.y), v1 = levelAt(e.position.y);
    const int a = std::min(s0, s1), b = std::max(s0, s1);
    for (int i = a; i <= b; ++i) {
      const float t = s1 == s0 ? 1.0f : float(i - s0) / float(s1 - s0);
      const float v = v0 + (v1 - v0) * t;
      d.steps[i] = v;
      if (mode == 3) d.steps[n - 1 - i] = v;
    }
  }
  changed = true;
  proc.previewModData(slot, d);
  repaint();
}

void StepEditor::mouseUp(const juce::MouseEvent&) {
  if (changed) proc.commitModData(slot, before, "Edit steps");
  changed = false;
}

// ---- One slot's editor ---------------------------------------------------------------------

static void setUpKnob(ModKnob& k, RmodProcessor& proc, const juce::String& id, const char* name, juce::Colour col) {
  k.name = name;
  k.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
  k.slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
  k.slider.setColour(juce::Slider::rotarySliderFillColourId, col);
  k.slider.setComponentID(id);
  k.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, id, k.slider);
  if (auto* prm = proc.apvts.getParameter(id)) k.slider.setDoubleClickReturnValue(true, prm->convertFrom0to1(prm->getDefaultValue()));
  k.label.setJustificationType(juce::Justification::centredTop);
  k.label.setFont(juce::FontOptions(11.0f));
  k.label.setColour(juce::Label::textColourId, theme::text);
  k.label.setMinimumHorizontalScale(0.7f);
  auto* kp = &k;
  k.slider.onValueChange = [kp] {
    kp->label.setText(kp->name + "\n" + kp->slider.getTextFromValue(kp->slider.getValue()), juce::dontSendNotification);
  };
  k.slider.onValueChange();
  const juce::String tip = params::tooltip(id);
  k.slider.setTooltip(tip);
  k.label.setTooltip(tip);
}

static void setUpChoice(ModChoice& c, RmodProcessor& proc, const juce::String& id, const char* name, bool fillItems = true) {
  if (fillItems)
    if (auto* prm = dynamic_cast<juce::AudioParameterChoice*>(proc.apvts.getParameter(id))) c.box.addItemList(prm->choices, 1);
  c.att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(proc.apvts, id, c.box);
  c.label.setText(name, juce::dontSendNotification);
  c.label.setFont(juce::FontOptions(11.0f));
  c.label.setColour(juce::Label::textColourId, theme::dim);
  c.box.setTooltip(params::tooltip(id));
  c.label.setTooltip(params::tooltip(id));
}

ModKnob* ModSlotEditor::knob(const char* what, const char* name) {
  auto k = std::make_unique<ModKnob>();
  setUpKnob(*k, proc, params::modId(slot, what), name, ModPanel::slotColour(slot));
  addChildComponent(k->slider);
  addChildComponent(k->label);
  byWhat[what] = &k->slider;
  knobs.push_back(std::move(k));
  return knobs.back().get();
}

ModChoice* ModSlotEditor::choice(const char* what, const char* name) {
  auto c = std::make_unique<ModChoice>();
  setUpChoice(*c, proc, params::modId(slot, what), name);
  addChildComponent(c->box);
  addChildComponent(c->label);
  byWhat[what] = &c->box;
  choices.push_back(std::move(c));
  return choices.back().get();
}

ModSlotEditor::ModSlotEditor(RmodProcessor& p, int s) : proc(p), slot(s), scope(p, s), shape(p, s), step(p, s) {
  choice("type", "Type");
  choice("sync", "Timing");
  choice("note", "Note");
  choice("wave", "Waveform");
  choice("model", "Model");
  choice("oneshot", "Mode");
  choice("grid", "Grid");
  choice("slope", "Slope");
  knob("rate", "Rate");
  knob("shape", "Shape");
  knob("phase", "Phase");
  knob("atk", "Attack");
  knob("rel", "Release");
  knob("thresh", "Threshold");
  knob("gain", "Gain");
  knob("speed", "Speed");
  knob("curve", "Curve");
  knob("skew", "Skew");
  knob("steps", "Steps");
  knob("slamt", "Slope amt");
  knob("macro", "Macro");
  scope.setTooltip("The modulator's output. Click to show more or less time (all modulators follow).");
  addChildComponent(scope);
  addChildComponent(shape);
  addChildComponent(step);
  for (auto* t : { &rndph, &snap }) {
    t->setColour(juce::ToggleButton::tickColourId, ModPanel::slotColour(slot));
    addChildComponent(*t);
  }
  aRnd = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(proc.apvts, params::modId(slot, "rndph"), rndph);
  aSnap = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(proc.apvts, params::modId(slot, "snap"), snap);
  rndph.setTooltip(params::tooltip("mod_rndph"));
  snap.setTooltip(params::tooltip("mod_snap"));
  for (auto* b : { &presetBtn, &revBtn, &leftBtn, &rightBtn }) addChildComponent(*b);
  presetBtn.setTooltip("Start from a ready-made curve: ADSR, Ramp Down, Ramp Up, Ducker, Swell, Sweep, Bowl or Flat.");
  presetBtn.onClick = [this] {
    juce::PopupMenu m;
    for (int i = 0; i < ModData::kPresets; ++i) m.addItem(i + 1, ModData::presetName(i));
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&presetBtn), [this](int r) {
      if (r <= 0) return;
      auto d = proc.getModData(slot);
      const auto bef = d;
      d.setPreset(r - 1);
      proc.setModData(slot, d);
      proc.commitModData(slot, bef, juce::String("Curve: ") + ModData::presetName(r - 1));
      shape.repaint();
    });
  };
  auto stepEdit = [this](const char* name, std::function<void(ModData&, int)> fn) {
    auto d = proc.getModData(slot);
    const auto bef = d;
    fn(d, juce::jlimit(1, ModData::kMaxSteps, juce::roundToInt(valOf(proc, slot, "steps"))));
    proc.setModData(slot, d);
    proc.commitModData(slot, bef, name);
    step.repaint();
  };
  revBtn.setTooltip("Reverse the order of the steps.");
  leftBtn.setTooltip("Shift the pattern one step to the left.");
  rightBtn.setTooltip("Shift the pattern one step to the right.");
  revBtn.onClick = [stepEdit] { stepEdit("Reverse steps", [](ModData& d, int n) { std::reverse(d.steps, d.steps + n); }); };
  leftBtn.onClick = [stepEdit] { stepEdit("Shift steps", [](ModData& d, int n) { std::rotate(d.steps, d.steps + 1, d.steps + n); }); };
  rightBtn.onClick = [stepEdit] { stepEdit("Shift steps", [](ModData& d, int n) { std::rotate(d.steps, d.steps + n - 1, d.steps + n); }); };
  startTimerHz(30);
}

void ModSlotEditor::paint(juce::Graphics& g) {
  if (shownType == Modulator::MACRO) {
    g.setColour(theme::dim);
    g.setFont(juce::FontOptions(12.0f));
    g.drawFittedText("The Macro is one knob: turn it by hand, or automate it in your DAW, and its MIDI output follows.",
                     getLocalBounds().withTrimmedTop(getHeight() - 60).reduced(8, 0), juce::Justification::centred, 3);
  }
}

void ModSlotEditor::timerCallback() {
  const int t = typeOf(proc, slot);
  const int sy = juce::roundToInt(valOf(proc, slot, "sync"));
  if (t != shownType || sy != shownSync) { shownType = t; shownSync = sy; layoutForType(); repaint(); }
  if (scope.isVisible()) scope.repaint();
  if (shape.isVisible() && t == Modulator::SHAPE) shape.repaint();
  if (step.isVisible() && t == Modulator::STEP) step.repaint();
}

void ModSlotEditor::resized() { layoutForType(); }

void ModSlotEditor::layoutForType() {
  for (auto* c : visibleNow) c->setVisible(false);
  visibleNow.clear();
  auto show = [this](juce::Component& c, juce::Rectangle<int> b) { c.setBounds(b); c.setVisible(true); visibleNow.push_back(&c); };
  auto showChoice = [&](const char* what, juce::Rectangle<int> b) {
    for (auto& c : choices)
      if (&c->box == byWhat[what]) { show(c->label, b.removeFromTop(14)); show(c->box, b.removeFromTop(24)); }
  };
  auto showKnob = [&](const char* what, juce::Rectangle<int> b) {
    for (auto& k : knobs)
      if (&k->slider == byWhat[what]) {
        show(k->label, b.removeFromBottom(28));
        show(k->slider, b.withSizeKeepingCentre(std::min(b.getWidth(), b.getHeight()), std::min(b.getWidth(), b.getHeight())));
      }
  };
  const int type = shownType < 0 ? typeOf(proc, slot) : shownType;
  const bool sync = juce::roundToInt(valOf(proc, slot, "sync")) == 1;
  auto r = getLocalBounds();
  // Type | Timing | Note
  {
    auto row = r.removeFromTop(40);
    const bool timed = type == Modulator::LFO || type == Modulator::AD || type == Modulator::SHAPE || type == Modulator::STEP;
    showChoice("type", row.removeFromLeft(196));
    row.removeFromLeft(10);
    if (timed) showChoice("sync", row.removeFromLeft(90));
    row.removeFromLeft(10);
    if (timed && sync) showChoice("note", row);
  }
  r.removeFromTop(6);
  // The picture: a drawn curve / steps (with the output under it), or the output.
  if (type == Modulator::SHAPE || type == Modulator::STEP) {
    show(type == Modulator::SHAPE ? (juce::Component&)shape : (juce::Component&)step, r.removeFromTop(150));
    r.removeFromTop(4);
    show(scope, r.removeFromTop(42));
  } else {
    show(scope, r.removeFromTop(type == Modulator::MACRO ? 110 : 160));
  }
  r.removeFromTop(8);
  if (type == Modulator::OFF) return;
  const int kw = r.getWidth() / 5;
  auto knobRow = [&](std::initializer_list<const char*> list, juce::Rectangle<int> row) {
    for (const char* w : list) { showKnob(w, row.removeFromLeft(kw).reduced(2, 0)); }
  };
  const int kh = 86;
  switch (type) {
    case Modulator::LFO: {
      auto row = r.removeFromTop(40);
      showChoice("wave", row.removeFromLeft(150));
      r.removeFromTop(6);
      if (sync) knobRow({ "shape", "phase" }, r.removeFromTop(kh));
      else knobRow({ "rate", "shape", "phase" }, r.removeFromTop(kh));
      break;
    }
    case Modulator::ENV: knobRow({ "atk", "rel", "thresh", "gain" }, r.removeFromTop(kh)); break;
    case Modulator::RANDOM: {
      auto row = r.removeFromTop(40);
      showChoice("model", row.removeFromLeft(150));
      r.removeFromTop(6);
      knobRow({ "speed" }, r.removeFromTop(kh));
      break;
    }
    case Modulator::AD:
      if (sync) knobRow({ "curve", "skew", "phase" }, r.removeFromTop(kh));
      else knobRow({ "rate", "curve", "skew", "phase" }, r.removeFromTop(kh));
      break;
    case Modulator::SHAPE: {
      auto row = r.removeFromTop(40);
      showChoice("oneshot", row.removeFromLeft(110));
      row.removeFromLeft(8);
      showChoice("grid", row.removeFromLeft(70));
      row.removeFromLeft(8);
      show(presetBtn, row.withTrimmedTop(14).withHeight(24));
      r.removeFromTop(4);
      auto t = r.removeFromTop(24);
      show(snap, t.removeFromLeft(100));
      t.removeFromLeft(8);
      show(rndph, t.removeFromLeft(150));
      r.removeFromTop(4);
      if (sync) knobRow({ "phase" }, r.removeFromTop(kh));
      else knobRow({ "rate", "phase" }, r.removeFromTop(kh));
      break;
    }
    case Modulator::STEP: {
      auto row = r.removeFromTop(40);
      showChoice("slope", row.removeFromLeft(140));
      r.removeFromTop(4);
      auto t = r.removeFromTop(24);
      const int bw = (t.getWidth() - 3 * 6) / 4;
      show(revBtn, t.removeFromLeft(bw)); t.removeFromLeft(6);
      show(leftBtn, t.removeFromLeft(bw)); t.removeFromLeft(6);
      show(rightBtn, t.removeFromLeft(bw)); t.removeFromLeft(6);
      show(snap, t);
      r.removeFromTop(4);
      if (sync) knobRow({ "steps", "slamt" }, r.removeFromTop(kh));
      else knobRow({ "steps", "rate", "slamt" }, r.removeFromTop(kh));
      break;
    }
    case Modulator::MACRO: {
      auto b = r.removeFromTop(150).withSizeKeepingCentre(130, 150);
      showKnob("macro", b);
      break;
    }
    default: break;
  }
}

// ---- MIDI output panel ----------------------------------------------------------------------

void OutputPanel::addKnob(ModKnob& k, const char* what, const char* name) {
  setUpKnob(k, proc, params::modId(slot, what), name, ModPanel::slotColour(slot));
  addAndMakeVisible(k.slider);
  addAndMakeVisible(k.label);
}

OutputPanel::OutputPanel(RmodProcessor& p, int s) : proc(p), slot(s) {
  setUpChoice(kind, proc, params::modId(slot, "out"), "Send as");
  setUpChoice(chan, proc, params::modId(slot, "ch"), "MIDI channel");
  // CC menu: the number plus what it is usually used for. Same order as the parameter's list.
  for (int i = 0; i <= rmod::kMaxCC; ++i) {
    const auto nm = params::ccName(i);
    cc.box.addItem("CC " + juce::String(i) + (nm.isNotEmpty() ? "   (" + nm + ")" : juce::String()), i + 1);
  }
  setUpChoice(cc, proc, params::modId(slot, "cc"), "CC number", false);
  for (auto* c : { &kind, &chan, &cc }) { addAndMakeVisible(c->box); addAndMakeVisible(c->label); }
  addKnob(lo, "min", "Min");
  addKnob(hi, "max", "Max");
  learn.setTooltip(params::tooltip("learn"));
  learn.onClick = [this] { proc.setLearn(proc.learnSlot() == slot ? -1 : slot); timerCallback(); };
  addAndMakeVisible(learn);
  startTimerHz(20);
}

void OutputPanel::timerCallback() {
  const bool on = proc.learnSlot() == slot;
  if (learn.getToggleState() != on) {
    learn.setToggleState(on, juce::dontSendNotification);
    learn.setButtonText(on ? "LEARNING: ONLY MOD " + juce::String(slot + 1) + " SENDS (click to stop)" : "LEARN");
  }
  const auto st = proc.outSettings(slot);
  if (st.kind != shownKind) {
    shownKind = st.kind;
    const bool usesCC = st.kind == rmod::OUT_CC || st.kind == rmod::OUT_CC14;
    cc.box.setVisible(usesCC);
    cc.label.setVisible(usesCC);
    for (int i = 0; i <= rmod::kMaxCC; ++i) cc.box.setItemEnabled(i + 1, st.kind != rmod::OUT_CC14 || i <= rmod::kMaxCC14);
    cc.label.setText(st.kind == rmod::OUT_CC14 ? "CC number (coarse; fine = number + 32)" : "CC number", juce::dontSendNotification);
  }
  repaint(readout);
  repaint(helpArea);
}

void OutputPanel::paint(juce::Graphics& g) {
  const auto col = ModPanel::slotColour(slot);
  auto head = getLocalBounds().removeFromTop(22);
  g.setColour(theme::brass);
  g.setFont(juce::FontOptions(15.0f, juce::Font::bold));
  g.drawText("MIDI OUTPUT", head, juce::Justification::left);
  g.setColour(col);
  g.drawText("MOD " + juce::String(slot + 1), head, juce::Justification::right);

  // Live value.
  auto r = readout.toFloat();
  g.setColour(theme::screen);
  g.fillRoundedRectangle(r, 5.0f);
  g.setColour(theme::brassDark.withAlpha(0.7f));
  g.drawRoundedRectangle(r.reduced(0.5f), 5.0f, 1.0f);
  const auto st = proc.outSettings(slot);
  const int type = typeOf(proc, slot);
  const int learnSlot = proc.learnSlot();
  const int v = proc.lastSent[size_t(slot)].load();
  auto in = r.reduced(8.0f, 6.0f);
  g.setFont(juce::FontOptions(10.5f));
  g.setColour(theme::dim);
  g.drawText("SENDING", in.removeFromTop(14.0f), juce::Justification::left);
  const bool muted = learnSlot >= 0 && learnSlot != slot;
  juce::String big = type == Modulator::OFF ? juce::String("off") : muted ? juce::String("muted") : v < 0 ? juce::String("-") : juce::String(v);
  g.setColour(type == Modulator::OFF || muted ? theme::dim : col);
  g.setFont(juce::FontOptions(34.0f, juce::Font::bold));
  g.drawText(big, in.removeFromTop(40.0f), juce::Justification::centredLeft);
  g.setFont(juce::FontOptions(11.0f));
  g.setColour(theme::text);
  juce::String sub = RmodProcessor::outLabel(st);
  if (muted) sub = "Mod " + juce::String(learnSlot + 1) + " is learning";
  else if (st.kind == rmod::OUT_CC14 && st.number > rmod::kMaxCC14) sub = "14-bit uses CC 0-31: sends CC 31+63";
  g.drawFittedText(sub, in.removeFromTop(16.0f).toNearestInt(), juce::Justification::left, 1);
  // Bar: where in 0..max the value sits.
  auto bar = in.removeFromBottom(4.0f);
  g.setColour(theme::screen.brighter(0.12f));
  g.fillRoundedRectangle(bar, 2.0f);
  if (v >= 0 && type != Modulator::OFF && !muted) {
    g.setColour(col);
    g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * float(v) / float(rmod::resolution(st.kind))), 2.0f);
  }

  // How to hook it up.
  g.setColour(theme::dim);
  g.setFont(juce::FontOptions(11.5f));
  g.drawFittedText(
      "HOW TO USE IT\n"
      "1. Put Recursive Mod on an instrument track.\n"
      "2. Make a MIDI track. Input: Recursive Mod. Output: the synth or effect you want to move. Turn its monitor on.\n"
      "3. In that synth, MIDI-learn a knob (click LEARN here first if several mods are running).",
      helpArea, juce::Justification::topLeft, 10);
}

void OutputPanel::resized() {
  auto r = getLocalBounds();
  r.removeFromTop(22 + 8);
  {
    auto row = r.removeFromTop(40);
    auto a = row.removeFromLeft(180);
    kind.label.setBounds(a.removeFromTop(14));
    kind.box.setBounds(a.removeFromTop(24));
    row.removeFromLeft(10);
    chan.label.setBounds(row.removeFromTop(14));
    chan.box.setBounds(row.removeFromTop(24));
  }
  r.removeFromTop(8);
  {
    auto row = r.removeFromTop(40);
    cc.label.setBounds(row.removeFromTop(14));
    cc.box.setBounds(row.removeFromTop(24));
  }
  r.removeFromTop(10);
  {
    auto row = r.removeFromTop(104);
    for (auto* k : { &lo, &hi }) {
      auto b = row.removeFromLeft(78);
      k->label.setBounds(b.removeFromBottom(28));
      k->slider.setBounds(b.withSizeKeepingCentre(std::min(b.getWidth(), b.getHeight()), std::min(b.getWidth(), b.getHeight())));
    }
    row.removeFromLeft(8);
    readout = row;
  }
  r.removeFromTop(12);
  learn.setBounds(r.removeFromTop(32));
  r.removeFromTop(12);
  helpArea = r;
}

// ---- Main area ------------------------------------------------------------------------------

ModPanel::ModPanel(RmodProcessor& p) : proc(p) {
  selectSlot(int(proc.apvts.state.getProperty("modSlot", 0)));
  startTimerHz(30);
}

void ModPanel::selectSlot(int s) {
  current = juce::jlimit(0, RmodProcessor::kMods - 1, s);
  proc.apvts.state.setProperty("modSlot", current, nullptr);
  editor = std::make_unique<ModSlotEditor>(proc, current);
  output = std::make_unique<OutputPanel>(proc, current);
  addAndMakeVisible(*editor);
  addAndMakeVisible(*output);
  resized();
  repaint();
}

juce::Rectangle<int> ModPanel::tabArea(int s) const {
  const int n = RmodProcessor::kMods, gap = 6;
  const int w = (tabsArea.getWidth() - (n - 1) * gap) / n;
  return { tabsArea.getX() + s * (w + gap), tabsArea.getY(), w, tabsArea.getHeight() };
}

void ModPanel::mouseDown(const juce::MouseEvent& e) {
  for (int s = 0; s < RmodProcessor::kMods; ++s)
    if (tabArea(s).contains(e.getPosition())) { if (s != current) selectSlot(s); return; }
}

void ModPanel::timerCallback() {
  for (int s = 0; s < RmodProcessor::kMods; ++s)
    meter[size_t(s)] = typeOf(proc, s) == Modulator::OFF ? 0.0f : proc.unipolar(s);
  repaint(tabsArea);
}

void ModPanel::paint(juce::Graphics& g) {
  auto panelBox = [&](juce::Rectangle<int> a) {
    auto r = a.toFloat();
    g.setColour(theme::panel.withAlpha(0.9f));
    g.fillRoundedRectangle(r, 10.0f);
    g.setColour(theme::brass.withAlpha(0.3f));
    g.drawRoundedRectangle(r.reduced(0.5f), 10.0f, 1.0f);
    g.setColour(slotColour(current));
    g.fillRoundedRectangle(r.withWidth(3.0f).reduced(0.0f, 12.0f), 1.5f);
  };
  panelBox(editorArea);
  panelBox(outputArea);
  // Slot tabs: number, type, what it sends and a live level bar.
  const int learn = proc.learnSlot();
  for (int s = 0; s < RmodProcessor::kMods; ++s) {
    auto a = tabArea(s).toFloat();
    const auto col = slotColour(s);
    const bool sel = s == current;
    const int type = typeOf(proc, s);
    g.setColour((sel ? theme::panel2 : theme::screen).withAlpha(0.95f));
    g.fillRoundedRectangle(a, 5.0f);
    g.setColour(sel ? col : theme::brassDark.withAlpha(0.6f));
    g.drawRoundedRectangle(a.reduced(0.5f), 5.0f, sel ? 1.6f : 1.0f);
    auto t = a.reduced(6.0f, 4.0f);
    auto line1 = t.removeFromTop(16.0f);
    g.setColour(type == Modulator::OFF ? theme::dim : col);
    g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    g.drawText("MOD " + juce::String(s + 1), line1, juce::Justification::left);
    if (learn == s) {
      g.setColour(theme::phosphor);
      g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
      g.drawText("LEARN", line1, juce::Justification::right);
    }
    g.setColour(type == Modulator::OFF ? theme::dim.withAlpha(0.6f) : theme::text);
    g.setFont(juce::FontOptions(10.5f));
    const juce::String tn = type == Modulator::ENV ? "Env Follower" : juce::String(Modulator::typeName(type));
    g.drawText(tn, t.removeFromTop(13.0f), juce::Justification::left);
    g.setColour(theme::dim);
    g.setFont(juce::FontOptions(10.0f));
    g.drawText(RmodProcessor::outLabel(proc.outSettings(s), true), t.removeFromTop(13.0f), juce::Justification::left);
    auto bar = juce::Rectangle<float>(a.getX() + 6.0f, a.getBottom() - 7.0f, a.getWidth() - 12.0f, 3.0f);
    g.setColour(theme::screen.brighter(0.1f));
    g.fillRoundedRectangle(bar, 1.5f);
    const bool muted = learn >= 0 && learn != s;
    g.setColour(muted ? theme::dim : col);
    g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * juce::jlimit(0.0f, 1.0f, meter[size_t(s)])), 1.5f);
  }
}

void ModPanel::resized() {
  auto r = getLocalBounds();
  tabsArea = r.removeFromTop(58);
  r.removeFromTop(10);
  outputArea = r.removeFromRight(350);
  r.removeFromRight(10);
  editorArea = r;
  if (editor) editor->setBounds(editorArea.reduced(16, 14));
  if (output) output->setBounds(outputArea.reduced(18, 14));
}
