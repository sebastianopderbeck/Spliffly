#include "engine/ResonatorBank.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace spliffly {
namespace {

constexpr double kDecaySeconds = 0.9;
constexpr double kDecayNepers = 6.9;
constexpr double kOutputGain = 2.0 * 1.4;
constexpr double kGateSeconds = 0.02 / 3.0;

}

void ResonatorBank::prepare(double sampleRate, int channels) {
  const double radius = std::exp(-kDecayNepers / (kDecaySeconds * sampleRate));
  inputGain_ = (1.0 - radius) * kOutputGain;
  gateGlide_ = 1.0 - std::exp(-1.0 / (kGateSeconds * sampleRate));
  for (int i = 0; i < kCount; ++i)
    resonators_[static_cast<size_t>(i)].pole = std::polar(radius, 2.0 * std::numbers::pi * midiToHz(kFirstMidi + i) / sampleRate);
  states_.resize(static_cast<size_t>(channels));
  reset();
}

void ResonatorBank::reset() {
  for (auto& state : states_) state.fill({});
  for (auto& resonator : resonators_) resonator.gate = 0;
}

void ResonatorBank::setTargets(NoteMask notes, Range range) {
  for (int i = 0; i < kCount; ++i) {
    const int midi = kFirstMidi + i;
    const double hz = midiToHz(midi);
    const bool active = notes.test(static_cast<size_t>(midi % 12)) && hz >= range.lowHz && hz <= range.highHz;
    resonators_[static_cast<size_t>(i)].target = active ? 1.0 : 0.0;
  }
}

void ResonatorBank::process(const float* const* input, float* const* output, int samples) {
  for (size_t c = 0; c < states_.size(); ++c) std::fill(output[c], output[c] + samples, 0.0f);
  for (size_t r = 0; r < resonators_.size(); ++r) {
    auto& resonator = resonators_[r];
    const double poleReal = resonator.pole.real();
    const double poleImag = resonator.pole.imag();
    double gate = resonator.gate;
    for (size_t c = 0; c < states_.size(); ++c) {
      gate = resonator.gate;
      double real = states_[c][r].real();
      double imag = states_[c][r].imag();
      for (int i = 0; i < samples; ++i) {
        gate += gateGlide_ * (resonator.target - gate);
        const double nextReal = poleReal * real - poleImag * imag + inputGain_ * gate * input[c][i];
        imag = poleReal * imag + poleImag * real;
        real = nextReal;
        output[c][i] += static_cast<float>(real);
      }
      if (std::abs(real) + std::abs(imag) < 1e-15) real = imag = 0;
      states_[c][r] = {real, imag};
    }
    resonator.gate = gate < 1e-9 ? 0.0 : gate;
  }
}

float ResonatorBank::level(int index) const {
  double level = 0;
  for (const auto& state : states_) level = std::max(level, std::abs(state[static_cast<size_t>(index)]));
  return static_cast<float>(level);
}

}
