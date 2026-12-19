#include "PluginEditor.h"
#include "Theme.h"

// ---- Look and feel (Recursive's, trimmed) ---------------------------------------------

RmodLook::RmodLook() {
  setColour(juce::ResizableWindow::backgroundColourId, theme::bg);
  setColour(juce::Label::textColourId, theme::text);
  setColour(juce::Slider::textBoxTextColourId, theme::text);
  setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
  setColour(juce::Slider::rotarySliderOutlineColourId, theme::line);
  setColour(juce::ComboBox::backgroundColourId, theme::panel2);
  setColour(juce::ComboBox::outlineColourId, theme::brassDark);
  setColour(juce::ComboBox::textColourId, theme::text);
  setColour(juce::ComboBox::arrowColourId, theme::brass);
  setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff161a18));
  setColour(juce::PopupMenu::textColourId, theme::text);
  setColour(juce::PopupMenu::highlightedBackgroundColourId, theme::phosphorDim);
  setColour(juce::PopupMenu::highlightedTextColourId, theme::phosphor.brighter(0.4f));
  setColour(juce::TextButton::buttonColourId, theme::panel2);
  setColour(juce::TextButton::buttonOnColourId, theme::phosphorDim);
  setColour(juce::TextButton::textColourOffId, theme::text);
  setColour(juce::TextButton::textColourOnId, theme::phosphor);
  setColour(juce::ToggleButton::textColourId, theme::text);
}

void RmodLook::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end,
                                juce::Slider& s) {
  auto bounds = juce::Rectangle<float>(float(x), float(y), float(w), float(h)).reduced(5.0f);
  const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;
  const auto centre = bounds.getCentre();
  const float angle = start + pos * (end - start);
  const float lw = 2.6f;
  const auto col = s.findColour(juce::Slider::rotarySliderFillColourId);
  g.setColour(theme::line);
  for (int i = 0; i <= 10; ++i) {
    const float a = start + (end - start) * float(i) / 10.0f;
    g.drawLine(juce::Line<float>(centre.getPointOnCircumference(radius + 1.0f, a), centre.getPointOnCircumference(radius - 2.0f, a)), 1.0f);
  }
  juce::Path track;
  track.addCentredArc(centre.x, centre.y, radius - lw - 2.0f, radius - lw - 2.0f, 0.0f, start, end, true);
  g.setColour(theme::screen);
  g.strokePath(track, juce::PathStrokeType(lw + 1.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
  const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
  const float from = bipolar ? (start + end) * 0.5f : start;
  juce::Path fill;
  fill.addCentredArc(centre.x, centre.y, radius - lw - 2.0f, radius - lw - 2.0f, 0.0f, std::min(from, angle), std::max(from, angle), true);
  if (std::abs(angle - from) > 0.01f) theme::glowStroke(g, fill, col, lw);
  auto body = juce::Rectangle<float>(radius * 1.22f, radius * 1.22f).withCentre(centre);
  g.setGradientFill(juce::ColourGradient(juce::Colour(0xff2e3431), body.getX(), body.getY(), juce::Colour(0xff121513),
                                         body.getRight(), body.getBottom(), false));
  g.fillEllipse(body);
  g.setGradientFill(juce::ColourGradient(theme::brass, body.getX(), body.getY(), theme::brassDark, body.getRight(), body.getBottom(), false));
  g.drawEllipse(body, 1.4f);
  g.setColour(theme::text);
  g.drawLine({ centre.getPointOnCircumference(radius * 0.12f, angle), centre.getPointOnCircumference(radius * 0.52f, angle) }, 2.0f);
}

void RmodLook::drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool hi, bool) {
  auto r = b.getLocalBounds().toFloat().reduced(1.0f);
  const bool on = b.getToggleState();
  const auto col = b.findColour(juce::ToggleButton::tickColourId);
  g.setColour(on ? col.withAlpha(0.22f) : (hi ? theme::panel2.brighter(0.08f) : theme::panel2));
  g.fillRoundedRectangle(r, 4.0f);
  g.setColour(on ? col : theme::brassDark);
  g.drawRoundedRectangle(r.reduced(0.5f), 4.0f, 1.0f);
  auto lamp = r.withWidth(r.getHeight()).reduced(r.getHeight() * 0.33f);
  g.setColour(on ? col : theme::line);
  g.fillEllipse(lamp.translated(4.0f, 0.0f));
  g.setColour(on ? col.brighter(0.3f) : theme::text);
  g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
  g.drawText(b.getButtonText().toUpperCase(), r.withTrimmedLeft(r.getHeight() * 0.7f), juce::Justification::centred);
}

void RmodLook::drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool hi, bool down) {
  auto r = b.getLocalBounds().toFloat().reduced(0.5f);
  const bool on = b.getToggleState();
  g.setColour(down ? theme::phosphorDim.withAlpha(0.6f) : on ? theme::phosphorDim.withAlpha(0.45f)
                                                            : hi ? theme::panel2.brighter(0.1f) : theme::panel2);
  g.fillRoundedRectangle(r, 4.0f);
  g.setColour(on ? theme::phosphor : hi ? theme::brass : theme::brassDark);
  g.drawRoundedRectangle(r, 4.0f, 1.0f);
}

juce::Font RmodLook::getTextButtonFont(juce::TextButton&, int h) {
  return juce::Font(juce::FontOptions(std::min(14.5f, float(h) * 0.58f), juce::Font::bold));
}

void RmodLook::drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) {
  auto r = juce::Rectangle<float>(0, 0, float(w), float(h)).reduced(0.5f);
  g.setColour(theme::panel2);
  g.fillRoundedRectangle(r, 4.0f);
  g.setColour(box.isMouseOver(true) ? theme::brass : theme::brassDark);
  g.drawRoundedRectangle(r, 4.0f, 1.0f);
  juce::Path arrow;
  const float ax = float(w) - 16.0f, ay = float(h) * 0.5f;
  arrow.addTriangle(ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
  g.setColour(theme::brass);
  g.fillPath(arrow);
}

juce::Font RmodLook::getComboBoxFont(juce::ComboBox& b) {
  return juce::Font(juce::FontOptions(std::min(15.0f, float(b.getHeight()) * 0.6f)));
}

juce::Font RmodLook::getPopupMenuFont() { return juce::Font(juce::FontOptions(15.0f)); }

// ---- View ------------------------------------------------------------------------------

RmodView::RmodView(RmodProcessor& p) : panel(p), proc(p) {
  addAndMakeVisible(panel);
  thru.setColour(juce::ToggleButton::tickColourId, theme::phosphor);
  thru.setTooltip(params::tooltip("thru"));
  aThru = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(proc.apvts, "thru", thru);
  addAndMakeVisible(thru);
  retrig.setColour(juce::ToggleButton::tickColourId, theme::phosphor);
  retrig.setTooltip(params::tooltip("retrig"));
  aRetrig = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(proc.apvts, "retrig", retrig);
  addAndMakeVisible(retrig);
  if (auto* prm = dynamic_cast<juce::AudioParameterChoice*>(proc.apvts.getParameter("stopped"))) stopped.box.addItemList(prm->choices, 1);
  stopped.att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(proc.apvts, "stopped", stopped.box);
  stopped.label.setText("When the DAW is stopped", juce::dontSendNotification);
  stopped.label.setFont(juce::FontOptions(11.0f));
  stopped.label.setColour(juce::Label::textColourId, theme::dim);
  stopped.box.setTooltip(params::tooltip("stopped"));
  stopped.label.setTooltip(params::tooltip("stopped"));
  addAndMakeVisible(stopped.box);
  addAndMakeVisible(stopped.label);
  undoBtn.onClick = [this] { proc.undo(); updateUndoButtons(); };
  redoBtn.onClick = [this] { proc.redo(); updateUndoButtons(); };
  for (auto* b : { &undoBtn, &redoBtn }) {
    b->setWantsKeyboardFocus(false);
    addAndMakeVisible(*b);
  }
  updateUndoButtons();
  presetName.setTooltip("The preset: click to open the list (factory sets by theme, and your own). < > step through them. A dot = changed since loading.");
  presetPrev.setTooltip("Previous preset.");
  presetNext.setTooltip("Next preset.");
  presetSave.setTooltip("Save your own preset (all eight modulators with their outputs, curves and steps) to Documents\\RecursiveMod\\Presets.");
  presetName.onClick = [this] { showPresetMenu(); };
  presetPrev.onClick = [this] { stepPreset(-1); };
  presetNext.onClick = [this] { stepPreset(1); };
  presetSave.onClick = [this] { savePresetDialog(); };
  for (auto* b : { &presetPrev, &presetName, &presetNext, &presetSave }) {
    b->setWantsKeyboardFocus(false);
    addAndMakeVisible(*b);
  }
  updatePresetBar();
  setWantsKeyboardFocus(true);
  setSize(kW, kH);
  startTimerHz(10);
}

// The footer shows what the control under the mouse does (Recursive has no tooltip pop-ups either).
void RmodView::timerCallback() {
  updateUndoButtons();
  updatePresetBar();
  juce::String tip;
  auto* c = juce::Desktop::getInstance().getMainMouseSource().getComponentUnderMouse();
  if (c != nullptr && (c == this || isParentOf(c)))
    for (; c != nullptr && c != this; c = c->getParentComponent())
      if (auto* t = dynamic_cast<juce::TooltipClient*>(c)) {
        tip = t->getTooltip();
        if (tip.isNotEmpty()) break;
      }
  if (tip.isNotEmpty() && tip != hint) { hint = tip; repaint(hintArea); }
}

void RmodView::showPresetMenu() {
  juce::PopupMenu m;
  const auto& fac = rmpresets::factory();
  for (const auto& cat : rmpresets::categories()) {
    juce::PopupMenu sub;
    for (int i = 0; i < int(fac.size()); ++i)
      if (cat == fac[size_t(i)].category) sub.addItem(1 + i, fac[size_t(i)].name, true, proc.presetIndex == i);
    m.addSubMenu(cat, sub);
  }
  const auto users = rmpresets::userPresets();
  m.addSeparator();
  m.addSectionHeader("Your presets");
  if (users.isEmpty()) m.addItem(-1, "(none yet: press Save)", false);
  for (int i = 0; i < users.size(); ++i)
    m.addItem(1000 + i, users[i].getFileNameWithoutExtension(), true, proc.presetIndex == int(fac.size()) + i);
  m.addSeparator();
  m.addItem(5000, "Open the presets folder");
  m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&presetName), [this, users](int r) {
    if (r >= 1 && r < 1000) proc.loadFactory(r - 1);
    else if (r >= 1000 && r < 5000 && r - 1000 < users.size()) proc.loadUserPreset(users[r - 1000]);
    else if (r == 5000) { rmpresets::userFolder().createDirectory(); rmpresets::userFolder().startAsProcess(); }
    updatePresetBar();
    updateUndoButtons();
  });
}

void RmodView::stepPreset(int dir) {
  const int nf = int(rmpresets::factory().size());
  const auto users = rmpresets::userPresets();
  const int total = nf + users.size();
  const int i = proc.presetIndex < 0 ? 0 : (proc.presetIndex + dir + total) % total;
  if (i < nf) proc.loadFactory(i); else proc.loadUserPreset(users[i - nf]);
  updatePresetBar();
  updateUndoButtons();
}

void RmodView::savePresetDialog() {
  auto* w = new juce::AlertWindow("Save preset", "Name your preset. It keeps all eight modulators: settings, outputs, curves and steps.",
                                  juce::MessageBoxIconType::NoIcon, this);
  w->addTextEditor("name", proc.presetName == "Init" ? juce::String("My modulation") : proc.presetName);
  w->addButton("Save", 1, juce::KeyPress(juce::KeyPress::returnKey));
  w->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
  w->enterModalState(true, juce::ModalCallbackFunction::create([this, w](int r) {
    if (r == 1) {
      hint = proc.saveUserPreset(w->getTextEditorContents("name"))
                 ? "Saved to " + rmpresets::userFolder().getFullPathName()
                 : juce::String("Couldn't save the preset (check the name).");
      updatePresetBar();
      repaint(hintArea);
    }
  }), true);
}

void RmodView::updatePresetBar() {
  const auto text = proc.presetName + (proc.presetDirty.load() ? juce::String::fromUTF8(" \xe2\x80\xa2") : juce::String());
  if (presetName.getButtonText() != text) presetName.setButtonText(text);
  const auto& fac = rmpresets::factory();
  const juce::String info = proc.presetIndex >= 0 && proc.presetIndex < int(fac.size())
                                ? juce::String(fac[size_t(proc.presetIndex)].info)
                                : (proc.presetIndex >= int(fac.size()) ? juce::String("Your own preset.") : juce::String());
  if (info != presetInfo) { presetInfo = info; repaint(presetInfoArea); }
}

void RmodView::updateUndoButtons() {
  auto& um = proc.undoManager;
  undoBtn.setEnabled(um.canUndo());
  redoBtn.setEnabled(um.canRedo());
  undoBtn.setTooltip(um.canUndo() ? "Undo: " + um.getUndoDescription() + " (Ctrl+Z)" : juce::String("Nothing to undo."));
  redoBtn.setTooltip(um.canRedo() ? "Redo: " + um.getRedoDescription() + " (Ctrl+Y)" : juce::String("Nothing to redo."));
}

// Ctrl+Z = undo, Ctrl+Y or Ctrl+Shift+Z = redo (Cmd on a Mac), while the window has focus.
bool RmodView::keyPressed(const juce::KeyPress& k) {
  const auto mods = k.getModifiers();
  if (!mods.isCommandDown()) return false;
  const int c = k.getKeyCode();
  const bool z = c == 'Z' || c == 'z', y = c == 'Y' || c == 'y';
  if (z && !mods.isShiftDown()) { proc.undo(); updateUndoButtons(); return true; }
  if (y || (z && mods.isShiftDown())) { proc.redo(); updateUndoButtons(); return true; }
  return false;
}

void RmodView::paint(juce::Graphics& g) {
  if (back.isNull()) back = theme::backdrop(kW, kH);
  g.drawImageAt(back, 0, 0);
  // Header: the logo, name and what it does.
  theme::logoMark(g, { 38.0f, 30.0f }, 40.0f, theme::brass, 1.2f);
  g.setColour(theme::text);
  g.setFont(juce::FontOptions(24.0f, juce::Font::bold));
  g.drawText("RECURSIVE MOD", 70, 9, 300, 28, juce::Justification::left);
  g.setColour(theme::phosphor.withAlpha(0.8f));
  g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
  g.drawText(juce::String(juce::CharPointer_UTF8("8 MODULATORS  \xe2\x86\x92  MIDI CC")), 71, 35, 300, 16, juce::Justification::left);
  // Preset row: what the loaded preset does.
  g.setColour(theme::dim);
  g.setFont(juce::FontOptions(11.5f));
  g.drawFittedText(presetInfo, presetInfoArea, juce::Justification::centredLeft, 2);
  // Footer: help for whatever the mouse is over.
  g.setColour(theme::screen.withAlpha(0.85f));
  g.fillRoundedRectangle(hintArea.toFloat(), 5.0f);
  g.setColour(theme::dim);
  g.setFont(juce::FontOptions(11.5f));
  g.drawFittedText(hint.isNotEmpty() ? hint : juce::String("Hover over anything to see what it does here."),
                   hintArea.reduced(10, 2), juce::Justification::centredLeft, 2);
}

void RmodView::resized() {
  auto r = getLocalBounds().reduced(14, 0);
  auto head = r.removeFromTop(60);
  {
    auto right = head.withTrimmedTop(10).withHeight(40);
    auto st = right.removeFromRight(160);
    stopped.label.setBounds(st.removeFromTop(14));
    stopped.box.setBounds(st.removeFromTop(24));
    right.removeFromRight(10);
    thru.setBounds(right.removeFromRight(116).withTrimmedTop(14).withHeight(24));
    right.removeFromRight(4);
    retrig.setBounds(right.removeFromRight(150).withTrimmedTop(14).withHeight(24));
    right.removeFromRight(10);
    redoBtn.setBounds(right.removeFromRight(54).withTrimmedTop(14).withHeight(24));
    right.removeFromRight(6);
    undoBtn.setBounds(right.removeFromRight(54).withTrimmedTop(14).withHeight(24));
  }
  {
    auto row = r.removeFromTop(34);
    presetPrev.setBounds(row.removeFromLeft(28).withTrimmedTop(2).withHeight(28));
    row.removeFromLeft(2);
    presetName.setBounds(row.removeFromLeft(220).withTrimmedTop(2).withHeight(28));
    row.removeFromLeft(2);
    presetNext.setBounds(row.removeFromLeft(28).withTrimmedTop(2).withHeight(28));
    row.removeFromLeft(8);
    presetSave.setBounds(row.removeFromLeft(56).withTrimmedTop(2).withHeight(28));
    row.removeFromLeft(14);
    presetInfoArea = row;
  }
  hintArea = r.removeFromBottom(40).withTrimmedBottom(8);
  r.removeFromBottom(6);
  panel.setBounds(r);
}

// ---- Editor (the window) -------------------------------------------------------------

RmodEditor::RmodEditor(RmodProcessor& p) : AudioProcessorEditor(p), proc(p), view(p) {
  setLookAndFeel(&look);
  addAndMakeVisible(view);
  setResizable(true, true);
  setResizeLimits(RmodView::kW * 6 / 10, RmodView::kH * 6 / 10, RmodView::kW * 3, RmodView::kH * 3);
  if (auto* c = getConstrainer()) c->setFixedAspectRatio(double(RmodView::kW) / double(RmodView::kH));
  const int w = juce::jlimit(RmodView::kW * 6 / 10, RmodView::kW * 3, int(proc.apvts.state.getProperty("uiWidth", RmodView::kW)));
  setSize(w, juce::roundToInt(double(w) * RmodView::kH / RmodView::kW));
  ready = true;
}

RmodEditor::~RmodEditor() { setLookAndFeel(nullptr); }

void RmodEditor::paint(juce::Graphics& g) { g.fillAll(theme::bg); }

void RmodEditor::resized() {
  useSoftwareRenderer();
  const float s = float(getWidth()) / float(RmodView::kW);
  view.setTransform(juce::AffineTransform::scale(s));
  if (ready && getWidth() > 0) proc.apvts.state.setProperty("uiWidth", getWidth(), nullptr);
}

// JUCE 8 paints Windows windows with Direct2D by default, which lost text in Recursive
// on the owner's PC, so the window always uses the software painter.
void RmodEditor::useSoftwareRenderer() {
  if (auto* peer = getPeer()) {
    const int idx = peer->getAvailableRenderingEngines().indexOf("Software Renderer");
    if (idx >= 0 && peer->getCurrentRenderingEngine() != idx) peer->setCurrentRenderingEngine(idx);
  }
}
