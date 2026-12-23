#include "ui/Editor.h"

#include <initializer_list>

namespace spliffly {
namespace {

constexpr int kMargin = 14;
constexpr int kTop = 62;
constexpr int kStageHeight = 440;
constexpr int kRight = 718;
constexpr int kRightWidth = 328;
constexpr int kFramesPerSecond = 30;
const juce::Rectangle<int> kGainBox{kRight, kTop + 48, kRightWidth, 124};
const juce::Rectangle<int> kRangeText{kRight + 120, kTop + 60, kRightWidth - 132, 100};

juce::String readable(double hz) { return hz < 1000 ? juce::String(juce::roundToInt(hz)) + " Hz" : juce::String(hz / 1000, 1).replaceCharacter('.', ',') + " kHz"; }

}

Panel::Panel(Processor& processor)
    : processor_(processor),
      settings_(processor.state()),
      active_(processor.state(), ids::bypass, "Activo", "Bypass", true),
      soloRange_(processor.state(), ids::soloRange, "Solo rango", "Solo rango", false),
      root_(processor.state(), ids::root),
      scale_(processor.state(), ids::scale),
      gain_(processor.state(), ids::gain, " dB", 1),
      wheel_(processor.state()),
      spectrum_(processor.state()) {
  for (auto* child : std::initializer_list<juce::Component*>{&active_, &soloRange_, &root_, &scale_, &gain_, &wheel_, &character_, &spectrum_})
    addAndMakeVisible(child);
}

void Panel::refresh(double seconds) {
  visuals_.advance(processor_.visuals());
  const auto settings = settings_.read();
  wheel_.update(visuals_, settings.notes, settings.color, !settings.bypass);
  character_.update(settings.color, visuals_.energy, seconds, !settings.bypass);
  spectrum_.update(visuals_, settings.range, settings.color, settings.soloRange, !settings.bypass);
  const auto range = readable(settings.range.lowHz) + " a " + readable(settings.range.highHz);
  if (range == rangeText_) return;
  rangeText_ = range;
  repaint(kRangeText);
}

void Panel::paint(juce::Graphics& g) {
  g.fillAll(theme::panel);
  g.setColour(theme::text);
  g.setFont(theme::logo(21.0f));
  g.drawText("Spliffly", 94, kMargin, 200, 36, juce::Justification::centredLeft);
  g.setColour(theme::box);
  g.fillRoundedRectangle(kGainBox.toFloat(), theme::kCorner);
  auto text = kRangeText;
  g.setColour(theme::text);
  g.setFont(theme::medium(13.0f));
  g.drawText("Rango", text.removeFromTop(text.getHeight() / 2), juce::Justification::centredBottom);
  g.setFont(theme::semiBold(16.0f));
  g.drawText(rangeText_, text.withTrimmedTop(4), juce::Justification::centredTop);
}

void Panel::resized() {
  active_.setBounds(kMargin, kMargin, 68, 36);
  wheel_.setBounds(kMargin, kTop + (kStageHeight - 360) / 2, 360, 360);
  character_.setBounds(396, kTop, 300, kStageHeight);
  root_.setBounds(kRight, kTop, 72, 36);
  scale_.setBounds(kRight + 82, kTop, kRightWidth - 82, 36);
  gain_.setBounds(kRight + 14, kTop + 58, 100, 104);
  spectrum_.setBounds(kRight, kTop + 184, kRightWidth, 208);
  soloRange_.setBounds(kRight, kTop + kStageHeight - 36, 100, 36);
}

Editor::Editor(Processor& processor) : AudioProcessorEditor(processor), processor_(processor), panel_(processor) {
  const float scale = processor.editorScale;
  setLookAndFeel(&look_);
  addAndMakeVisible(panel_);
  panel_.setBounds(0, 0, kEditorWidth, kEditorHeight);
  setResizable(true, true);
  setResizeLimits(juce::roundToInt(kEditorWidth * kSmallestEditorScale), juce::roundToInt(kEditorHeight * kSmallestEditorScale),
                  juce::roundToInt(kEditorWidth * kLargestEditorScale), juce::roundToInt(kEditorHeight * kLargestEditorScale));
  getConstrainer()->setFixedAspectRatio(static_cast<double>(kEditorWidth) / kEditorHeight);
  setSize(juce::roundToInt(kEditorWidth * scale), juce::roundToInt(kEditorHeight * scale));
  panel_.refresh(0);
  lastTime_ = juce::Time::getMillisecondCounterHiRes();
  startTimerHz(kFramesPerSecond);
}

Editor::~Editor() {
  stopTimer();
  setLookAndFeel(nullptr);
}

void Editor::resized() {
  const float scale = static_cast<float>(getWidth()) / kEditorWidth;
  processor_.editorScale = juce::jlimit(kSmallestEditorScale, kLargestEditorScale, scale);
  panel_.setTransform(juce::AffineTransform::scale(scale));
}

void Editor::timerCallback() {
  const double now = juce::Time::getMillisecondCounterHiRes();
  const double seconds = juce::jmin(0.1, (now - lastTime_) / 1000.0);
  lastTime_ = now;
  if (isShowing()) panel_.refresh(seconds);
}

}
