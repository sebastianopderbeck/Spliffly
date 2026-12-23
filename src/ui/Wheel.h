#pragma once

#include "engine/Scale.h"
#include "ui/Controls.h"
#include "ui/VisualState.h"

#include <optional>

namespace spliffly {

std::optional<int> noteAt(juce::Point<float> position, juce::Rectangle<float> wheel);

class Wheel : public juce::Component {
public:
  explicit Wheel(juce::AudioProcessorValueTreeState& state);
  void update(const VisualState& visuals, NoteMask notes, float color, bool active);
  void paint(juce::Graphics& g) override;
  void resized() override;
  void mouseDown(const juce::MouseEvent& event) override;
  void mouseMove(const juce::MouseEvent& event) override;
  void mouseExit(const juce::MouseEvent& event) override;

private:
  void paintSparks(juce::Graphics& g, const std::array<float, kVisualSlots>& slots, juce::Colour colour, float opacity) const;

  juce::AudioProcessorValueTreeState& state_;
  Knob color_;
  VisualState visuals_;
  NoteMask notes_;
  float mix_ = 1;
  bool active_ = true;
  std::optional<int> hovered_;
};

}
