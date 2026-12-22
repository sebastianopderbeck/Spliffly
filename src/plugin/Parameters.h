#pragma once

#include "engine/Engine.h"

#include <array>
#include <juce_audio_processors/juce_audio_processors.h>

namespace spliffly {

namespace ids {
inline constexpr auto bypass = "bypass";
inline constexpr auto color = "color";
inline constexpr auto root = "root";
inline constexpr auto scale = "scale";
inline constexpr auto rangeLow = "rangeLow";
inline constexpr auto rangeHigh = "rangeHigh";
inline constexpr auto soloRange = "soloRange";
inline constexpr auto gain = "gain";
juce::String note(int index);
}

const juce::StringArray& noteNames();
const juce::StringArray& scaleNames();
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
void setParameter(juce::AudioProcessorValueTreeState& state, const juce::String& id, float value);
void toggleNote(juce::AudioProcessorValueTreeState& state, int note);

class SettingsReader {
public:
  explicit SettingsReader(const juce::AudioProcessorValueTreeState& state);
  EngineSettings read() const;

private:
  using Value = const std::atomic<float>*;

  Value bypass_, color_, root_, scale_, rangeLow_, rangeHigh_, soloRange_, gain_;
  std::array<Value, 12> notes_{};
};

}
