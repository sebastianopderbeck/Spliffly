#include "Signals.h"
#include "plugin/Processor.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

using namespace spliffly;
using Catch::Approx;

namespace {

float value(Processor& processor, const juce::String& id) { return processor.state().getRawParameterValue(id)->load(); }

NoteMask switches(Processor& processor) {
  NoteMask notes;
  for (int i = 0; i < 12; ++i) notes.set(static_cast<size_t>(i), value(processor, ids::note(i)) > 0.5f);
  return notes;
}

juce::MemoryBlock saved(Processor& processor) {
  juce::MemoryBlock data;
  processor.getStateInformation(data);
  return data;
}

void restore(Processor& processor, const juce::MemoryBlock& data) {
  processor.setStateInformation(data.getData(), static_cast<int>(data.getSize()));
}

juce::MemoryBlock fromXml(const juce::String& xml) {
  juce::MemoryBlock data;
  juce::AudioProcessor::copyXmlToBinary(*juce::parseXML(xml), data);
  return data;
}

void processOnce(Processor& processor, juce::AudioBuffer<float>& buffer) {
  juce::MidiBuffer midi;
  processor.processBlock(buffer, midi);
}

}

TEST_CASE("valores iniciales") {
  Processor processor;
  CHECK(value(processor, ids::color) == Approx(100));
  CHECK(value(processor, ids::root) == 0);
  CHECK(processor.state().getParameter(ids::scale)->getCurrentValueAsText() == "Menor");
  CHECK(value(processor, ids::rangeLow) == Approx(100));
  CHECK(value(processor, ids::rangeHigh) == Approx(6000));
  CHECK(value(processor, ids::gain) == Approx(0).margin(1e-4));
  CHECK(value(processor, ids::soloRange) == 0);
  CHECK(value(processor, ids::bypass) == 0);
  CHECK(switches(processor).all());
}

TEST_CASE("guardar y restaurar recupera todos los parametros y el tamano") {
  Processor original, copy;
  juce::Random random(5);
  for (auto* parameter : original.getParameters()) parameter->setValueNotifyingHost(random.nextFloat());
  original.editorScale = 1.25f;
  restore(copy, saved(original));
  for (auto* parameter : original.getParameters()) {
    const auto id = dynamic_cast<juce::RangedAudioParameter*>(parameter)->paramID;
    INFO(id);
    CHECK(value(copy, id) == Approx(value(original, id)).epsilon(1e-3).margin(1e-3));
  }
  CHECK(copy.editorScale.load() == Approx(1.25f));
}

TEST_CASE("un estado danado, vacio o incompleto deja valores validos") {
  Processor processor;
  setParameter(processor.state(), ids::color, 150);
  processor.setStateInformation(nullptr, 0);
  processor.setStateInformation("basura", 6);
  restore(processor, fromXml("<Otro/>"));
  CHECK(value(processor, ids::color) == Approx(150));

  restore(processor, fromXml("<Spliffly editorScale=\"99\"><PARAM id=\"color\" value=\"9999\"/><PARAM id=\"scale\" value=\"-4\"/><PARAM id=\"gain\" value=\"nan\"/></Spliffly>"));
  CHECK(value(processor, ids::color) == Approx(200));
  CHECK(value(processor, ids::scale) == 0);
  CHECK(value(processor, ids::gain) == Approx(0).margin(1e-4));
  CHECK(value(processor, ids::rangeHigh) == Approx(6000));
  CHECK(processor.editorScale.load() == Approx(1.5f));
}

TEST_CASE("tocar una nota parte de la escala actual y pasa a Personalizada") {
  Processor processor;
  setParameter(processor.state(), ids::root, 4);
  setParameter(processor.state(), ids::scale, static_cast<float>(ScaleKind::MinorPentatonic));
  toggleNote(processor.state(), 5);
  auto expected = activeNotes(ScaleKind::MinorPentatonic, 4, {});
  expected.set(5);
  CHECK(static_cast<int>(value(processor, ids::scale)) == static_cast<int>(ScaleKind::Custom));
  CHECK(switches(processor) == expected);
  toggleNote(processor.state(), 5);
  CHECK(switches(processor) == activeNotes(ScaleKind::MinorPentatonic, 4, {}));
}

TEST_CASE("automatizar la escala no modifica los interruptores") {
  Processor processor;
  toggleNote(processor.state(), 0);
  const auto before = switches(processor);
  setParameter(processor.state(), ids::scale, static_cast<float>(ScaleKind::Major));
  setParameter(processor.state(), ids::root, 7);
  CHECK(switches(processor) == before);
}

TEST_CASE("informa la latencia y la actualiza") {
  Processor processor;
  processor.setRateAndBufferSizeDetails(44100, 512);
  processor.prepareToPlay(44100, 512);
  CHECK(processor.getLatencySamples() == 4096);
  processor.setRateAndBufferSizeDetails(96000, 512);
  processor.prepareToPlay(96000, 512);
  CHECK(processor.getLatencySamples() == 8192);
}

TEST_CASE("bloques vacios y mayores al anunciado") {
  Processor processor;
  setParameter(processor.state(), ids::color, 0);
  processor.setRateAndBufferSizeDetails(44100, 64);
  processor.prepareToPlay(44100, 64);
  juce::AudioBuffer<float> empty(2, 0);
  processOnce(processor, empty);
  juce::AudioBuffer<float> large(2, 10000);
  const auto input = signals::noise(10000.0 / 44100);
  for (int channel = 0; channel < 2; ++channel) large.copyFrom(channel, 0, input.data(), 10000);
  processOnce(processor, large);
  const signals::Signal output(large.getReadPointer(0), large.getReadPointer(0) + 10000);
  CHECK(signals::maxDifference(output, signals::delayed(input, 4096)) < 1e-5f);
}

TEST_CASE("procesar antes de preparar no falla") {
  Processor processor;
  juce::AudioBuffer<float> buffer(2, 128);
  buffer.clear();
  processOnce(processor, buffer);
  CHECK(buffer.getMagnitude(0, 128) == 0.0f);
}

TEST_CASE("acepta mono y estereo, rechaza otros formatos") {
  Processor processor;
  using Set = juce::AudioChannelSet;
  const auto supported = [&](const Set& input, const Set& output) {
    juce::AudioProcessor::BusesLayout layout;
    layout.inputBuses.add(input);
    layout.outputBuses.add(output);
    return processor.checkBusesLayoutSupported(layout);
  };
  CHECK(supported(Set::mono(), Set::mono()));
  CHECK(supported(Set::stereo(), Set::stereo()));
  CHECK_FALSE(supported(Set::mono(), Set::stereo()));
  CHECK_FALSE(supported(Set::create5point1(), Set::create5point1()));
}

TEST_CASE("la latencia se informa antes de preparar") {
  Processor processor;
  CHECK(processor.getLatencySamples() == 4096);
}
