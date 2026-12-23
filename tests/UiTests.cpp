#include "Signals.h"
#include "ui/Editor.h"

#include <atomic>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <thread>

using namespace spliffly;
using Catch::Approx;

TEST_CASE("cada zona de la rueda es una nota") {
  const juce::Rectangle<float> wheel(0, 0, 360, 360);
  CHECK(noteAt({180, 24}, wheel) == 0);
  CHECK(noteAt({336, 180}, wheel) == 3);
  CHECK(noteAt({180, 336}, wheel) == 6);
  CHECK(noteAt({24, 180}, wheel) == 9);
  CHECK(noteAt({102, 45}, wheel) == 11);
  CHECK_FALSE(noteAt({180, 180}, wheel).has_value());
  CHECK_FALSE(noteAt({1, 1}, wheel).has_value());
}

TEST_CASE("el tamano respeta los limites y la proporcion") {
  Processor processor;
  processor.editorScale = 1.25f;
  Editor editor(processor);
  CHECK(editor.getWidth() == 1325);
  CHECK(editor.getHeight() == 644);
  auto* limits = editor.getConstrainer();
  CHECK(limits->getMinimumWidth() == 795);
  CHECK(limits->getMaximumWidth() == 1590);
  CHECK(limits->getFixedAspectRatio() == Approx(1060.0 / 515));
  editor.setSize(1060, 515);
  CHECK(processor.editorScale.load() == Approx(1.0f));
}

TEST_CASE("abrir y cerrar el editor mientras se procesa audio") {
  Processor processor;
  processor.setRateAndBufferSizeDetails(44100, 256);
  processor.prepareToPlay(44100, 256);
  std::atomic<bool> running{true};
  std::atomic<int> blocks{0};
  std::thread audio([&] {
    const auto input = signals::noise(256.0 / 44100);
    juce::AudioBuffer<float> buffer(2, 256);
    juce::MidiBuffer midi;
    while (running) {
      for (int channel = 0; channel < 2; ++channel) buffer.copyFrom(channel, 0, input.data(), 256);
      processor.processBlock(buffer, midi);
      ++blocks;
    }
  });
  for (int i = 0; i < 50; ++i) {
    Editor editor(processor);
    editor.refresh(1.0 / 30);
    setParameter(processor.state(), ids::color, static_cast<float>(i * 4));
  }
  running = false;
  audio.join();
  CHECK(blocks > 0);
}

namespace {

struct GestureCounter : juce::AudioProcessorListener {
  int open = 0;
  int begun = 0;
  void audioProcessorParameterChanged(juce::AudioProcessor*, int, float) override {}
  void audioProcessorChanged(juce::AudioProcessor*, const ChangeDetails&) override {}
  void audioProcessorParameterChangeGestureBegin(juce::AudioProcessor*, int) override { ++open, ++begun; }
  void audioProcessorParameterChangeGestureEnd(juce::AudioProcessor*, int) override { --open; }
};

void press(juce::Component& component) {
  const auto position = component.getLocalBounds().toFloat().getCentre();
  const auto now = juce::Time::getCurrentTime();
  component.mouseDown({juce::Desktop::getInstance().getMainMouseSource(), position, juce::ModifierKeys::leftButtonModifier, 1.0f, 0.0f, 0.0f, 0.0f,
                       0.0f, &component, &component, now, position, now, 1, false});
}

}

TEST_CASE("cerrar el editor durante un arrastre termina el gesto") {
  Processor processor;
  GestureCounter gestures;
  processor.addListener(&gestures);
  {
    SpectrumView spectrum(processor.state());
    spectrum.setSize(328, 208);
    press(spectrum);
    CHECK(gestures.open == 1);
  }
  CHECK(gestures.open == 0);
  {
    Knob knob(processor.state(), ids::gain, " dB", 1);
    knob.setSize(100, 104);
    press(*knob.getChildComponent(0));
    CHECK(gestures.open == 1);
  }
  CHECK(gestures.open == 0);
  CHECK(gestures.begun == 2);
  processor.removeListener(&gestures);
}

TEST_CASE("las tipografias se liberan con el ultimo editor") {
  Processor processor;
  {
    Editor first(processor);
    {
      Processor other;
      Editor second(other);
      second.createComponentSnapshot(second.getLocalBounds());
    }
    CHECK(juce::SharedResourcePointer<theme::Fonts>::getSharedObjectWithoutCreating().has_value());
  }
  CHECK_FALSE(juce::SharedResourcePointer<theme::Fonts>::getSharedObjectWithoutCreating().has_value());
}
