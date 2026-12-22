#include "Wav.h"
#include "engine/Engine.h"

#include <array>
#include <cstdio>
#include <map>

namespace {

constexpr int kBlock = 512;
constexpr std::array kColors{50, 100, 150, 200};

spliffly::NoteMask parseNotes(const std::string& root, const std::string& scale) {
  const std::array<std::string, 12> roots{"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
  const std::map<std::string, spliffly::ScaleKind> scales{{"mayor", spliffly::ScaleKind::Major},
                                                       {"menor", spliffly::ScaleKind::Minor},
                                                       {"penta-mayor", spliffly::ScaleKind::MajorPentatonic},
                                                       {"penta-menor", spliffly::ScaleKind::MinorPentatonic},
                                                       {"frigia", spliffly::ScaleKind::PhrygianDominant}};
  const auto rootAt = std::find(roots.begin(), roots.end(), root);
  if (rootAt == roots.end()) throw std::runtime_error("Tonica desconocida: " + root);
  if (!scales.contains(scale)) throw std::runtime_error("Escala desconocida: " + scale);
  return spliffly::activeNotes(scales.at(scale), static_cast<int>(rootAt - roots.begin()), {});
}

Audio render(const Audio& input, const spliffly::EngineSettings& settings) {
  Audio audio = input;
  spliffly::Engine engine;
  engine.prepare(audio.rate, static_cast<int>(audio.channels.size()), kBlock);
  const auto latency = static_cast<size_t>(engine.latencySamples());
  for (auto& channel : audio.channels) channel.resize(channel.size() + latency);
  const size_t length = audio.channels[0].size();
  std::vector<float*> pointers(audio.channels.size());
  for (size_t at = 0; at < length; at += kBlock) {
    for (size_t c = 0; c < pointers.size(); ++c) pointers[c] = &audio.channels[c][at];
    engine.process(pointers.data(), static_cast<int>(std::min<size_t>(kBlock, length - at)), settings);
  }
  for (auto& channel : audio.channels) channel.erase(channel.begin(), channel.begin() + static_cast<long>(latency));
  return audio;
}

double rms(const Audio& audio) {
  double total = 0;
  for (const auto& channel : audio.channels)
    for (const float sample : channel) total += static_cast<double>(sample) * sample;
  return std::sqrt(total / static_cast<double>(audio.channels.size() * audio.channels[0].size()));
}

float peak(const Audio& audio) {
  float result = 0;
  for (const auto& channel : audio.channels)
    for (const float sample : channel) result = std::max(result, std::abs(sample));
  return result;
}

}

int main(int count, char** values) {
  try {
    if (count != 5) throw std::runtime_error("Uso: spliffly_render entrada.wav carpeta TONICA ESCALA");
    const std::string folder = values[2];
    spliffly::EngineSettings settings;
    settings.notes = parseNotes(values[3], values[4]);
    std::map<std::string, Audio> versions{{"original", readWav(values[1])}};
    const Audio original = versions.at("original");
    for (const int color : kColors) {
      settings.color = static_cast<float>(color);
      versions["color-" + std::to_string(color)] = render(original, settings);
    }
    float loudest = 1e-9f;
    for (const auto& [name, audio] : versions) loudest = std::max(loudest, peak(audio));
    const float gain = 0.98f / loudest;
    const double reference = std::max(rms(original), 1e-9);
    for (auto& [name, audio] : versions) {
      std::printf("%-10s volumen %+.1f dB\n", name.c_str(), 20 * std::log10(std::max(rms(audio), 1e-9) / reference));
      for (auto& channel : audio.channels)
        for (float& sample : channel) sample *= gain;
      writeWav(folder + "/" + name + ".wav", audio);
    }
    return 0;
  } catch (const std::exception& error) {
    std::fprintf(stderr, "Error: %s\n", error.what());
    return 1;
  }
}
