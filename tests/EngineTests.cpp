#include "Signals.h"
#include "engine/Engine.h"

#include <atomic>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <cstdlib>
#include <functional>
#include <limits>
#include <new>
#include <numbers>

using namespace spliffly;
using namespace signals;
using Catch::Approx;

namespace {

std::atomic<long> allocations{0};

const NoteMask kMinorPentatonicE = activeNotes(ScaleKind::MinorPentatonic, 4, {});

EngineSettings settingsWith(float color) {
  EngineSettings settings;
  settings.notes = kMinorPentatonicE;
  settings.color = color;
  return settings;
}

Signal process(Engine& engine, const Signal& input, const std::function<EngineSettings(double)>& settingsAt, double rate = 44100) {
  Signal left(input), right(input);
  for (size_t at = 0; at < input.size(); at += 256) {
    float* audio[]{&left[at], &right[at]};
    engine.process(audio, static_cast<int>(std::min<size_t>(256, input.size() - at)), settingsAt(static_cast<double>(at) / rate));
  }
  return left;
}

Signal run(const Signal& input, const EngineSettings& settings) {
  Engine engine;
  engine.prepare(44100, 2, 256);
  return process(engine, input, [&](double) { return settings; });
}

Signal burst(double hz) {
  auto signal = sine(hz, 3);
  std::fill(signal.begin() + 44100, signal.end(), 0.0f);
  return signal;
}

double tailDb(double hz, float color) {
  const auto output = run(burst(hz), settingsWith(color));
  return decibels(rms(Signal(output.begin() + 57330, output.begin() + 66150)));
}

}

void* operator new(std::size_t size) {
  ++allocations;
  if (void* memory = std::malloc(size ? size : 1)) return memory;
  throw std::bad_alloc();
}
void operator delete(void* memory) noexcept { std::free(memory); }
void operator delete(void* memory, std::size_t) noexcept { std::free(memory); }

TEST_CASE("Color 0 devuelve el original retrasado") {
  const auto input = noise(2);
  CHECK(maxDifference(run(input, settingsWith(0)), delayed(input, 4096)) < 1e-5f);
}

TEST_CASE("Color 100 lleva la nota a la escala") {
  const auto steady = after(run(sine(midiToHz(65), 2), settingsWith(100)), 0.5);
  CHECK(levelAt(steady, midiToHz(64)) > 0.24);
  CHECK(levelAt(steady, midiToHz(65)) < 0.01);
}

TEST_CASE("Bypass devuelve el original retrasado y no hace clics") {
  const auto input = sine(midiToHz(65), 2);
  auto bypassed = settingsWith(200);
  bypassed.bypass = true;
  CHECK(maxDifference(run(input, bypassed), delayed(input, 4096)) < 1e-6f);

  Engine engine;
  engine.prepare(44100, 2, 256);
  const auto output = process(engine, input, [](double seconds) {
    auto settings = settingsWith(100);
    settings.bypass = static_cast<int>(seconds * 5) % 2 == 1;
    return settings;
  });
  CHECK(maxStep(after(output, 0.3)) < 1.5f * maxStep(input));
}

TEST_CASE("Color 200 resuena en notas activas") {
  CHECK(tailDb(midiToHz(64), 200) > tailDb(midiToHz(64), 100) + 12);
}

TEST_CASE("sin notas activas pasa el original, tambien con Color 200") {
  const auto input = noise(2);
  auto settings = settingsWith(200);
  settings.notes.reset();
  CHECK(maxDifference(run(input, settings), delayed(input, 4096)) < 1e-4f);
}

TEST_CASE("Solo rango silencia lo que esta fuera") {
  const auto input = sine(8000, 2);
  auto settings = settingsWith(100);
  settings.soloRange = true;
  CHECK(decibels(rms(after(run(input, settings), 0.5))) < decibels(rms(input)) - 60);
  settings.color = 0;
  CHECK(decibels(rms(after(run(input, settings), 0.5))) < decibels(rms(input)) - 60);
}

TEST_CASE("Gain cambia solo lo que esta dentro del rango") {
  auto settings = settingsWith(100);
  settings.gainDb = -12;
  const auto output = after(run(sum(sine(midiToHz(64), 2), sine(8000, 2)), settings), 0.5);
  CHECK(decibels(levelAt(output, midiToHz(64)) / 0.3) == Approx(-12).margin(0.3));
  CHECK(decibels(levelAt(output, 8000) / 0.3) == Approx(0).margin(0.1));
}

TEST_CASE("NaN e infinito dan salida finita y se recupera") {
  auto input = sine(midiToHz(64), 3);
  for (size_t i = 10000; i < 10100; ++i) input[i] = i % 2 ? std::numeric_limits<float>::quiet_NaN() : std::numeric_limits<float>::infinity();
  const auto output = run(input, settingsWith(200));
  CHECK(allFinite(output));
  CHECK(levelAt(after(output, 1.5), midiToHz(64)) > 0.2);
}

TEST_CASE("prepare con otra frecuencia no deja restos") {
  Engine engine;
  engine.prepare(44100, 2, 256);
  process(engine, noise(1), [](double) { return settingsWith(200); });
  engine.prepare(96000, 2, 256);
  CHECK(engine.latencySamples() == 8192);
  CHECK(rms(process(engine, Signal(96000), [](double) { return settingsWith(200); })) == 0.0);
}

TEST_CASE("cambios bruscos de todo dan salida finita y no reservan memoria") {
  Engine engine;
  engine.prepare(44100, 2, 256);
  const auto input = noise(2, 44100, 1.0);
  Signal left(input), right(input);
  std::mt19937 random(3);
  const long before = allocations;
  for (size_t at = 0; at + 256 <= input.size(); at += 256) {
    EngineSettings settings;
    settings.notes = NoteMask{random() & 0xFFF};
    settings.range = effectiveRange(100 + random() % 5900, 100 + random() % 5900);
    settings.color = static_cast<float>(random() % 201);
    settings.gainDb = static_cast<float>(random() % 49) - 24;
    settings.soloRange = random() % 2;
    settings.bypass = random() % 5 == 0;
    float* audio[]{&left[at], &right[at]};
    engine.process(audio, 256, settings);
  }
  CHECK(allocations == before);
  CHECK(allFinite(left));
  CHECK(allFinite(right));
}

TEST_CASE("los datos visuales ubican el original y lo afinado") {
  Engine engine;
  engine.prepare(44100, 2, 256);
  process(engine, sine(midiToHz(77), 1), [](double) { return settingsWith(100); });
  VisualFrame frame;
  REQUIRE(engine.visuals().read(frame));
  const auto peak = [](const auto& slots) { return std::max_element(slots.begin(), slots.end()) - slots.begin(); };
  CHECK(std::abs(peak(frame.original) - (77 - kVisualFirstMidi) * kVisualPerSemitone) <= 1);
  CHECK(std::abs(peak(frame.tuned) - (76 - kVisualFirstMidi) * kVisualPerSemitone) <= 1);
  CHECK(frame.level == Approx(0.212).margin(0.02));
  CHECK_FALSE(engine.visuals().read(frame));
}

TEST_CASE("las notas graves se muestran en su lugar") {
  for (const double rate : {44100.0, 48000.0, 96000.0})
    for (const int midi : {48, 52, 55, 60, 64, 69, 76}) {
      for (const double offset : {0.0, 0.4}) {
        Engine engine;
        engine.prepare(rate, 1, 256);
        auto settings = settingsWith(100);
        settings.notes.reset();
        settings.notes.set(static_cast<size_t>(midi % 12));
        std::vector<float> audio(static_cast<size_t>(rate * 0.5));
        const double step = 2 * std::numbers::pi * midiToHz(midi + offset) / rate;
        for (size_t i = 0; i < audio.size(); ++i) audio[i] = static_cast<float>(0.3 * std::sin(step * static_cast<double>(i)));
        float* channels[]{audio.data()};
        engine.process(channels, static_cast<int>(audio.size()), settings);
        VisualFrame frame;
        REQUIRE(engine.visuals().read(frame));
        const auto peak = [](const auto& slots) { return std::max_element(slots.begin(), slots.end()) - slots.begin(); };
        INFO("Nota " << midi << " + " << offset << " a " << rate << " Hz");
        CHECK(peak(frame.tuned) == (midi - kVisualFirstMidi) * kVisualPerSemitone);
        CHECK(peak(frame.original) == std::lround((midi + offset - kVisualFirstMidi) * kVisualPerSemitone));
      }
    }
}
