#include "ui/Wheel.h"

#include "plugin/Parameters.h"
#include "ui/Theme.h"

#include <cmath>

namespace spliffly {
namespace {

constexpr float kBase = 360.0f;
constexpr float kOuter = 178.0f;
constexpr float kInner = 134.0f;
constexpr float kLabel = 156.0f;
constexpr float kSparkInner = 64.0f;
constexpr float kSparkReach = 62.0f;
constexpr float kNoteAngle = juce::MathConstants<float>::twoPi / 12.0f;

}

std::optional<int> noteAt(juce::Point<float> position, juce::Rectangle<float> wheel) {
  const auto offset = position - wheel.getCentre();
  const float radius = offset.getDistanceFromOrigin() * kBase / wheel.getWidth();
  if (radius < kInner || radius > kOuter) return std::nullopt;
  const float angle = std::atan2(offset.x, -offset.y);
  return (juce::roundToInt(angle / kNoteAngle) + 12) % 12;
}

Wheel::Wheel(juce::AudioProcessorValueTreeState& state) : state_(state), color_(state, ids::color, "", 0) { addAndMakeVisible(color_); }

void Wheel::update(const VisualState& visuals, NoteMask notes, float color, bool active) {
  visuals_ = visuals;
  notes_ = notes;
  mix_ = juce::jmin(color, 100.0f) / 100.0f;
  active_ = active;
  repaint();
}

void Wheel::resized() { color_.setBounds(getLocalBounds().withSizeKeepingCentre(110, 132)); }

void Wheel::paint(juce::Graphics& g) {
  const auto area = getLocalBounds().toFloat();
  const auto center = area.getCentre();
  if (!active_) g.setOpacity(0.4f);
  for (int note = 0; note < 12; ++note) {
    const bool on = notes_.test(static_cast<size_t>(note));
    juce::Path wedge;
    wedge.addPieSegment(area.withSizeKeepingCentre(kOuter * 2, kOuter * 2), (static_cast<float>(note) - 0.5f) * kNoteAngle,
                        (static_cast<float>(note) + 0.5f) * kNoteAngle, kInner / kOuter);
    auto fill = on ? theme::accent : theme::control;
    if (hovered_ == note) fill = fill.brighter(0.12f);
    g.setColour(fill.withMultipliedAlpha(active_ ? 1.0f : 0.4f));
    g.fillPath(wedge);
    g.setColour(theme::panel);
    g.strokePath(wedge, juce::PathStrokeType(4.0f));
    g.setColour(on ? theme::onAccent : theme::text);
    g.setFont(theme::semiBold(14.0f));
    const auto label = center.getPointOnCircumference(kLabel, static_cast<float>(note) * kNoteAngle);
    g.drawText(noteNames()[note], juce::Rectangle<float>(44, 24).withCentre(label), juce::Justification::centred);
  }
  if (!active_) return;
  paintSparks(g, visuals_.shown.original, theme::original, 0.25f + 0.6f * (1.0f - mix_));
  paintSparks(g, visuals_.shown.tuned, theme::accent, mix_);
}

void Wheel::paintSparks(juce::Graphics& g, const std::array<float, kVisualSlots>& slots, juce::Colour colour, float opacity) const {
  const auto center = getLocalBounds().toFloat().getCentre();
  for (int slot = 0; slot < kVisualSlots; ++slot) {
    if (!isPeak(slots, slot)) continue;
    const float level = slots[static_cast<size_t>(slot)];
    const float angle = midiOfSlot(slot) * kNoteAngle;
    const float radius = kSparkInner + kSparkReach * static_cast<float>(slot) / kVisualSlots;
    const float spread = 0.05f + level * 0.13f;
    juce::Path arc;
    arc.addCentredArc(center.x, center.y, radius, radius, 0, angle - spread, angle + spread, true);
    g.setColour(colour.withAlpha(juce::jlimit(0.0f, 1.0f, level * opacity)));
    g.strokePath(arc, juce::PathStrokeType(1.5f + level * 4.0f));
  }
}

void Wheel::mouseDown(const juce::MouseEvent& event) {
  if (const auto note = noteAt(event.position, getLocalBounds().toFloat())) toggleNote(state_, *note);
}

void Wheel::mouseMove(const juce::MouseEvent& event) {
  hovered_ = noteAt(event.position, getLocalBounds().toFloat());
  setMouseCursor(hovered_ ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
  repaint();
}

void Wheel::mouseExit(const juce::MouseEvent&) {
  hovered_.reset();
  repaint();
}

}
