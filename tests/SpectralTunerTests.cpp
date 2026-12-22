#include "Signals.h"
#include "engine/SpectralTuner.h"

#include <catch2/catch_test_macros.hpp>

using namespace spliffly;
using namespace signals;

namespace {

const TunerSettings kMinorPentatonicE{activeNotes(ScaleKind::MinorPentatonic, 4, {}), {100, 6000}};

struct Result {
  Signal tuned;
  Signal outside;
  Signal tunedRight;
  int latency;
};

Result run(const Signal& input, const TunerSettings& settings, const std::vector<int>& blocks = {512}, double rate = 44100) {
  SpectralTuner tuner;
  tuner.prepare(rate, 2);
  Result result{Signal(input.size()), Signal(input.size()), Signal(input.size()), tuner.latencySamples()};
  Signal outsideRight(input.size());
  size_t at = 0;
  for (size_t turn = 0; at < input.size(); ++turn) {
    const int count = static_cast<int>(std::min<size_t>(static_cast<size_t>(blocks[turn % blocks.size()]), input.size() - at));
    const float* in[]{&input[at], &input[at]};
    float* tuned[]{&result.tuned[at], &result.tunedRight[at]};
    float* outside[]{&result.outside[at], &outsideRight[at]};
    tuner.process(in, tuned, outside, count, settings);
    at += static_cast<size_t>(count);
  }
  return result;
}

int latencyAt(double rate) {
  SpectralTuner tuner;
  tuner.prepare(rate, 1);
  return tuner.latencySamples();
}

}

TEST_CASE("lleva F4 a E4") {
  const auto result = run(sine(midiToHz(65), 2), kMinorPentatonicE);
  const auto steady = after(result.tuned, 0.5);
  CHECK(std::abs(centsBetween(measuredHz(steady, midiToHz(64)), midiToHz(64))) < 10);
  CHECK(levelAt(steady, midiToHz(64)) > 0.24);
  CHECK(levelAt(steady, midiToHz(65)) < 0.01);
}

TEST_CASE("cada nota sostenida entre 200 y 5000 Hz queda en la escala") {
  for (int midi = 56; midi <= 111; ++midi) {
    const double played = midi + 0.2;
    const int expected = *nearestNote(played, kMinorPentatonicE.notes);
    const auto steady = after(run(sine(midiToHz(played), 1.2), kMinorPentatonicE).tuned, 0.6);
    INFO("MIDI " << played);
    CHECK(std::abs(centsBetween(measuredHz(steady, midiToHz(expected)), midiToHz(expected))) < 10);
  }
}

TEST_CASE("afina las dos notas de un acorde") {
  const auto chord = sum(sine(midiToHz(65), 2), sine(midiToHz(72), 2));
  const auto steady = after(run(chord, kMinorPentatonicE).tuned, 0.5);
  CHECK(levelAt(steady, midiToHz(64)) > 0.24);
  CHECK(levelAt(steady, midiToHz(71)) > 0.24);
  CHECK(levelAt(steady, midiToHz(65)) < 0.01);
  CHECK(levelAt(steady, midiToHz(72)) < 0.01);
}

TEST_CASE("lo que esta fuera del rango sale solo por outside") {
  const auto input = sine(8000, 2);
  const auto result = run(input, kMinorPentatonicE);
  CHECK(rms(after(result.tuned, 0.5)) < 0.001 * rms(input));
  CHECK(maxDifference(after(result.outside, 0.5), after(delayed(input, result.latency), 0.5)) < 1e-4f);
}

TEST_CASE("sin notas activas la suma es la entrada retrasada") {
  const auto input = noise(2);
  const auto result = run(input, {NoteMask{}, {100, 6000}});
  CHECK(maxDifference(sum(result.tuned, result.outside), delayed(input, result.latency)) < 1e-4f);
}

TEST_CASE("el resultado no depende del tamano de bloque") {
  const auto input = noise(1);
  const auto reference = run(input, kMinorPentatonicE, {32});
  CHECK(maxDifference(reference.tuned, run(input, kMinorPentatonicE, {4096}).tuned) < 1e-6f);
  CHECK(maxDifference(reference.tuned, run(input, kMinorPentatonicE, {1, 511, 64, 1023}).tuned) < 1e-6f);
}

TEST_CASE("dos canales iguales salen iguales") {
  const auto result = run(noise(1), kMinorPentatonicE);
  CHECK(maxDifference(result.tuned, result.tunedRight) == 0.0f);
}

TEST_CASE("latencia por frecuencia de muestreo") {
  CHECK(latencyAt(44100) == 4096);
  CHECK(latencyAt(48000) == 4096);
  CHECK(latencyAt(96000) == 8192);
  CHECK(latencyAt(192000) == 16384);
}
