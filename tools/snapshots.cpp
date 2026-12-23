#include "Wav.h"
#include "ui/Editor.h"

#include <cstdio>

namespace {

void play(spliffly::Processor& processor, const Audio& audio, int from, int samples) {
  juce::AudioBuffer<float> buffer(2, 512);
  juce::MidiBuffer midi;
  for (int at = from; at < from + samples; at += 512) {
    for (int channel = 0; channel < 2; ++channel) buffer.copyFrom(channel, 0, audio.channels[0].data() + at, 512);
    processor.processBlock(buffer, midi);
  }
}

void save(juce::Component& component, const juce::File& file) {
  const auto image = component.createComponentSnapshot(component.getLocalBounds(), true, 1.0f);
  file.deleteFile();
  juce::FileOutputStream stream(file);
  juce::PNGImageFormat().writeImageToStream(image, stream);
}

}

int main(int count, char** values) {
  if (count != 3) {
    std::fprintf(stderr, "Uso: spliffly_snapshots entrada.wav carpeta\n");
    return 1;
  }
  const juce::ScopedJuceInitialiser_GUI gui;
  const auto audio = readWav(values[1]);
  const juce::File folder(juce::File::getCurrentWorkingDirectory().getChildFile(values[2]));
  folder.createDirectory();
  const auto capture = [&](const juce::String& name, float color, float scale, bool bypass) {
    spliffly::Processor processor;
    processor.editorScale = scale;
    processor.setRateAndBufferSizeDetails(audio.rate, 512);
    processor.prepareToPlay(audio.rate, 512);
    auto& state = processor.state();
    spliffly::setParameter(state, spliffly::ids::root, 4);
    spliffly::setParameter(state, spliffly::ids::scale, static_cast<float>(spliffly::ScaleKind::MinorPentatonic));
    spliffly::setParameter(state, spliffly::ids::color, color);
    spliffly::setParameter(state, spliffly::ids::bypass, bypass ? 1.0f : 0.0f);
    spliffly::Editor editor(processor);
    for (int frame = 0; frame < 60; ++frame) {
      play(processor, audio, frame * 1536, 1536);
      editor.refresh(1.0 / 30);
    }
    save(editor, folder.getChildFile(name + ".png"));
  };
  for (const int color : {0, 70, 130, 200}) capture("color-" + juce::String(color), static_cast<float>(color), 1.0f, false);
  capture("escala-75", 100, 0.75f, false);
  capture("escala-150", 100, 1.5f, false);
  capture("bypass", 150, 1.0f, true);
  return 0;
}
