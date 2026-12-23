#pragma once

#include "engine/Engine.h"
#include "plugin/Parameters.h"

#include <atomic>
#include <juce_audio_processors/juce_audio_processors.h>

namespace spliffly {

inline constexpr float kSmallestEditorScale = 0.75f;
inline constexpr float kLargestEditorScale = 1.5f;

class Processor : public juce::AudioProcessor {
public:
  Processor();

  juce::AudioProcessorValueTreeState& state() { return state_; }
  VisualFeed& visuals() { return engine_.visuals(); }

  const juce::String getName() const override { return "Spliffly"; }
  bool acceptsMidi() const override { return false; }
  bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return 1.0; }
  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const juce::String getProgramName(int) override { return {}; }
  void changeProgramName(int, const juce::String&) override {}

  bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
  void prepareToPlay(double sampleRate, int maximumBlock) override;
  void releaseResources() override {}
  void reset() override;
  void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;
  using juce::AudioProcessor::processBlock;
  juce::AudioProcessorParameter* getBypassParameter() const override { return state_.getParameter(ids::bypass); }

  bool hasEditor() const override { return true; }
  juce::AudioProcessorEditor* createEditor() override;
  void getStateInformation(juce::MemoryBlock& data) override;
  void setStateInformation(const void* data, int size) override;

  std::atomic<float> editorScale{1.0f};

private:
  juce::AudioProcessorValueTreeState state_;
  SettingsReader settings_;
  Engine engine_;
  int preparedChannels_ = 0;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Processor)
};

}
