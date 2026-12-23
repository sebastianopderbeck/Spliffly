#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>

namespace spliffly {

class Knob : public juce::Component {
public:
  Knob(juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& unit, int decimals);
  ~Knob() override;
  void resized() override;
  void paint(juce::Graphics& g) override;

private:
  juce::RangedAudioParameter& parameter_;
  juce::Slider slider_;
  juce::String name_;
  juce::String unit_;
  int decimals_;
  bool dragging_ = false;
  juce::AudioProcessorValueTreeState::SliderAttachment attachment_;
};

class Choice : public juce::ComboBox {
public:
  Choice(juce::AudioProcessorValueTreeState& state, const juce::String& id);

private:
  std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment_;
};

class Toggle : public juce::TextButton {
public:
  Toggle(juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& on, const juce::String& off, bool inverted);

private:
  void show(bool parameterOn);

  juce::String on_;
  juce::String off_;
  bool inverted_;
  juce::ParameterAttachment attachment_;
};

}
