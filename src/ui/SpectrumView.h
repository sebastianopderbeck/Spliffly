#pragma once

#include "engine/Scale.h"
#include "ui/VisualState.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace spliffly {

class SpectrumView : public juce::Component {
public:
  explicit SpectrumView(juce::AudioProcessorValueTreeState& state);
  ~SpectrumView() override;
  void update(const VisualState& visuals, Range range, float color, bool soloRange, bool active);
  void paint(juce::Graphics& g) override;
  void mouseDown(const juce::MouseEvent& event) override;
  void mouseDrag(const juce::MouseEvent& event) override;
  void mouseUp(const juce::MouseEvent& event) override;
  void mouseDoubleClick(const juce::MouseEvent& event) override;

private:
  void finishDrag();
  float positionOf(double hz) const;
  double hzAt(float x) const;
  void paintLines(juce::Graphics& g, const std::array<float, kVisualSlots>& slots, juce::Colour colour, float inside, float outside) const;

  juce::ParameterAttachment low_;
  juce::ParameterAttachment high_;
  juce::ParameterAttachment* dragged_ = nullptr;
  VisualState visuals_;
  Range range_{kLowestHz, kHighestHz};
  float mix_ = 1;
  bool soloRange_ = false;
  bool active_ = true;
};

}
