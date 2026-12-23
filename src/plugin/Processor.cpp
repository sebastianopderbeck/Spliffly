#include "plugin/Processor.h"

#include "ui/Editor.h"

#include <cmath>

namespace spliffly {
namespace {

constexpr auto kStateTag = "Spliffly";
constexpr auto kEditorScale = "editorScale";

}

Processor::Processor()
    : AudioProcessor(BusesProperties()
                         .withInput("Entrada", juce::AudioChannelSet::stereo())
                         .withOutput("Salida", juce::AudioChannelSet::stereo())),
      state_(*this, nullptr, kStateTag, createParameterLayout()),
      settings_(state_) {
  setLatencySamples(SpectralTuner::latencyFor(44100));
}

bool Processor::isBusesLayoutSupported(const BusesLayout& layouts) const {
  const auto output = layouts.getMainOutputChannelSet();
  return output == layouts.getMainInputChannelSet() &&
         (output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo());
}

void Processor::prepareToPlay(double sampleRate, int maximumBlock) {
  preparedChannels_ = getMainBusNumOutputChannels();
  engine_.prepare(sampleRate, preparedChannels_, maximumBlock);
  setLatencySamples(engine_.latencySamples());
}

void Processor::reset() {
  if (preparedChannels_ > 0) engine_.reset();
}

void Processor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
  const juce::ScopedNoDenormals noDenormals;
  if (preparedChannels_ == 0 || buffer.getNumChannels() < preparedChannels_ || buffer.getNumSamples() == 0) return;
  engine_.process(buffer.getArrayOfWritePointers(), buffer.getNumSamples(), settings_.read());
}

juce::AudioProcessorEditor* Processor::createEditor() { return new Editor(*this); }

void Processor::getStateInformation(juce::MemoryBlock& data) {
  auto tree = state_.copyState();
  tree.setProperty(kEditorScale, editorScale.load(), nullptr);
  if (const auto xml = tree.createXml()) copyXmlToBinary(*xml, data);
}

void Processor::setStateInformation(const void* data, int size) {
  if (data == nullptr || size <= 0) return;
  const auto xml = getXmlFromBinary(data, size);
  if (xml == nullptr || !xml->hasTagName(kStateTag)) return;
  for (auto* parameter : getParameters()) {
    auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(parameter);
    if (ranged == nullptr) continue;
    const auto* saved = xml->getChildByAttribute("id", ranged->paramID);
    const double value = saved != nullptr ? saved->getDoubleAttribute("value", std::nan("")) : std::nan("");
    const auto& range = ranged->getNormalisableRange();
    const float normalised = std::isfinite(value)
                                 ? ranged->convertTo0to1(juce::jlimit(range.start, range.end, static_cast<float>(value)))
                                 : ranged->getDefaultValue();
    ranged->setValueNotifyingHost(normalised);
  }
  const double scale = xml->getDoubleAttribute(kEditorScale, 1.0);
  editorScale = std::isfinite(scale) ? juce::jlimit(kSmallestEditorScale, kLargestEditorScale, static_cast<float>(scale)) : 1.0f;
}

}
