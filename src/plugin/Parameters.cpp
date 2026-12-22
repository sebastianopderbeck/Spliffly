#include "plugin/Parameters.h"

namespace spliffly {
namespace {

using Bool = juce::AudioParameterBool;
using Choice = juce::AudioParameterChoice;
using Float = juce::AudioParameterFloat;

juce::String text(const char* utf8) { return juce::String::fromUTF8(utf8); }

juce::ParameterID versioned(const juce::String& id) { return {id, 1}; }

juce::NormalisableRange<float> frequencyRange() {
  return {static_cast<float>(kLowestHz), static_cast<float>(kHighestHz),
          [](float low, float high, float position) { return low * std::pow(high / low, position); },
          [](float low, float high, float hz) { return std::log(hz / low) / std::log(high / low); }};
}

juce::AudioParameterFloatAttributes withUnit(const char* unit, int decimals) {
  return juce::AudioParameterFloatAttributes()
      .withLabel(unit)
      .withStringFromValueFunction([decimals](float value, int) { return juce::String(value, decimals); });
}

}

juce::String ids::note(int index) { return "note" + juce::String(index); }

const juce::StringArray& noteNames() {
  static const juce::StringArray names{"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
  return names;
}

const juce::StringArray& scaleNames() {
  static const juce::StringArray names{"Mayor", "Menor", text("Pentatónica mayor"), text("Pentatónica menor"),
                                       "Frigia dominante", text("Cromática"), "Personalizada"};
  return names;
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout() {
  juce::AudioProcessorValueTreeState::ParameterLayout layout;
  layout.add(std::make_unique<Float>(versioned(ids::color), "Color", juce::NormalisableRange<float>{0, 200}, 100.0f, withUnit("", 0)));
  layout.add(std::make_unique<Choice>(versioned(ids::root), text("Tónica"), noteNames(), 0));
  layout.add(std::make_unique<Choice>(versioned(ids::scale), "Escala", scaleNames(), static_cast<int>(ScaleKind::Minor)));
  for (int i = 0; i < 12; ++i) layout.add(std::make_unique<Bool>(versioned(ids::note(i)), "Nota " + noteNames()[i], true));
  layout.add(std::make_unique<Float>(versioned(ids::rangeLow), text("Límite grave"), frequencyRange(), static_cast<float>(kLowestHz), withUnit("Hz", 0)));
  layout.add(std::make_unique<Float>(versioned(ids::rangeHigh), text("Límite agudo"), frequencyRange(), static_cast<float>(kHighestHz), withUnit("Hz", 0)));
  layout.add(std::make_unique<Bool>(versioned(ids::soloRange), "Solo rango", false));
  layout.add(std::make_unique<Float>(versioned(ids::gain), "Gain", juce::NormalisableRange<float>{-24, 24}, 0.0f, withUnit("dB", 1)));
  layout.add(std::make_unique<Bool>(versioned(ids::bypass), "Bypass", false));
  return layout;
}

void setParameter(juce::AudioProcessorValueTreeState& state, const juce::String& id, float value) {
  auto* parameter = state.getParameter(id);
  const float normalised = parameter->convertTo0to1(value);
  if (juce::approximatelyEqual(parameter->getValue(), normalised)) return;
  parameter->beginChangeGesture();
  parameter->setValueNotifyingHost(normalised);
  parameter->endChangeGesture();
}

void toggleNote(juce::AudioProcessorValueTreeState& state, int note) {
  auto notes = SettingsReader(state).read().notes;
  notes.flip(static_cast<size_t>(note));
  for (int i = 0; i < 12; ++i) setParameter(state, ids::note(i), notes.test(static_cast<size_t>(i)) ? 1.0f : 0.0f);
  setParameter(state, ids::scale, static_cast<float>(ScaleKind::Custom));
}

SettingsReader::SettingsReader(const juce::AudioProcessorValueTreeState& state)
    : bypass_(state.getRawParameterValue(ids::bypass)),
      color_(state.getRawParameterValue(ids::color)),
      root_(state.getRawParameterValue(ids::root)),
      scale_(state.getRawParameterValue(ids::scale)),
      rangeLow_(state.getRawParameterValue(ids::rangeLow)),
      rangeHigh_(state.getRawParameterValue(ids::rangeHigh)),
      soloRange_(state.getRawParameterValue(ids::soloRange)),
      gain_(state.getRawParameterValue(ids::gain)) {
  for (int i = 0; i < 12; ++i) notes_[static_cast<size_t>(i)] = state.getRawParameterValue(ids::note(i));
}

EngineSettings SettingsReader::read() const {
  NoteMask custom;
  for (size_t i = 0; i < notes_.size(); ++i) custom.set(i, notes_[i]->load() > 0.5f);
  EngineSettings settings;
  settings.notes = activeNotes(static_cast<ScaleKind>(juce::roundToInt(scale_->load())), juce::roundToInt(root_->load()), custom);
  settings.range = effectiveRange(rangeLow_->load(), rangeHigh_->load());
  settings.color = color_->load();
  settings.gainDb = gain_->load();
  settings.soloRange = soloRange_->load() > 0.5f;
  settings.bypass = bypass_->load() > 0.5f;
  return settings;
}

}
