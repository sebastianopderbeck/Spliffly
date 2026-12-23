#include "ui/SpectrumView.h"

#include "plugin/Parameters.h"
#include "ui/Theme.h"

#include <cmath>

namespace spliffly {
namespace {

constexpr float kMargin = 10.0f;

}

SpectrumView::SpectrumView(juce::AudioProcessorValueTreeState& state)
    : low_(*state.getParameter(ids::rangeLow), [](float) {}), high_(*state.getParameter(ids::rangeHigh), [](float) {}) {
  setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
}

void SpectrumView::update(const VisualState& visuals, Range range, float color, bool soloRange, bool active) {
  visuals_ = visuals;
  range_ = range;
  mix_ = juce::jmin(color, 100.0f) / 100.0f;
  soloRange_ = soloRange;
  active_ = active;
  repaint();
}

float SpectrumView::positionOf(double hz) const {
  const double share = std::log(hz / kLowestHz) / std::log(kHighestHz / kLowestHz);
  return kMargin + static_cast<float>(share) * (static_cast<float>(getWidth()) - 2 * kMargin);
}

double SpectrumView::hzAt(float x) const {
  const double share = juce::jlimit(0.0, 1.0, static_cast<double>((x - kMargin) / (static_cast<float>(getWidth()) - 2 * kMargin)));
  return kLowestHz * std::pow(kHighestHz / kLowestHz, share);
}

void SpectrumView::paint(juce::Graphics& g) {
  const auto area = getLocalBounds().toFloat();
  juce::Path frame;
  frame.addRoundedRectangle(area, theme::kCorner);
  g.reduceClipRegion(frame);
  g.fillAll(theme::display);
  const float outside = soloRange_ ? 0.0f : 0.35f;
  if (active_) {
    paintLines(g, visuals_.shown.original, theme::original, 0.25f + 0.75f * (1.0f - mix_), outside);
    paintLines(g, visuals_.shown.tuned, theme::accent, mix_, 0.0f);
  }
  const float low = positionOf(range_.lowHz);
  const float high = positionOf(range_.highHz);
  g.setColour(theme::display.withAlpha(0.5f));
  g.fillRect(area.withRight(low));
  g.fillRect(area.withLeft(high));
  g.setColour(active_ ? juce::Colours::white : theme::text.withAlpha(0.4f));
  for (const float x : {low, high}) {
    g.fillRect(juce::Rectangle<float>(2, area.getHeight()).withCentre({x, area.getCentreY()}));
    g.fillRoundedRectangle(juce::Rectangle<float>(8, 28).withCentre({x, area.getCentreY()}), 2.0f);
  }
}

void SpectrumView::paintLines(juce::Graphics& g, const std::array<float, kVisualSlots>& slots, juce::Colour colour, float inside,
                              float outside) const {
  const auto height = static_cast<float>(getHeight());
  for (int slot = 0; slot < kVisualSlots; ++slot) {
    if (!isPeak(slots, slot)) continue;
    const double hz = midiToHz(midiOfSlot(slot));
    const float opacity = hz >= range_.lowHz && hz <= range_.highHz ? inside : outside;
    const float alpha = juce::jlimit(0.0f, 1.0f, slots[static_cast<size_t>(slot)] * opacity * 1.2f);
    if (alpha < 0.02f) continue;
    juce::ColourGradient gradient(colour.withAlpha(0.0f), 0, 0, colour.withAlpha(0.0f), 0, height, false);
    gradient.addColour(0.35, colour.withAlpha(alpha));
    gradient.addColour(0.65, colour.withAlpha(alpha));
    g.setGradientFill(gradient);
    g.fillRect(juce::Rectangle<float>(2.5f, height).withCentre({positionOf(hz), height * 0.5f}));
  }
}

void SpectrumView::mouseDown(const juce::MouseEvent& event) {
  const float low = positionOf(range_.lowHz);
  const float high = positionOf(range_.highHz);
  finishDrag();
  dragged_ = std::abs(event.position.x - low) < std::abs(event.position.x - high) ? &low_ : &high_;
  dragged_->beginGesture();
}

void SpectrumView::mouseDrag(const juce::MouseEvent& event) {
  if (dragged_ == nullptr) return;
  const double gap = std::exp2(3.0 / 12.0);
  const double hz = hzAt(event.position.x);
  const double allowed = dragged_ == &low_ ? juce::jlimit(kLowestHz, range_.highHz / gap, hz) : juce::jlimit(range_.lowHz * gap, kHighestHz, hz);
  dragged_->setValueAsPartOfGesture(static_cast<float>(allowed));
}

SpectrumView::~SpectrumView() { finishDrag(); }

void SpectrumView::mouseUp(const juce::MouseEvent&) { finishDrag(); }

void SpectrumView::finishDrag() {
  if (dragged_ != nullptr) dragged_->endGesture();
  dragged_ = nullptr;
}

void SpectrumView::mouseDoubleClick(const juce::MouseEvent&) {
  low_.setValueAsCompleteGesture(static_cast<float>(kLowestHz));
  high_.setValueAsCompleteGesture(static_cast<float>(kHighestHz));
}

}
