#pragma once

#include "engine/Scale.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <numbers>
#include <random>
#include <vector>

namespace signals {

using Signal = std::vector<float>;

inline Signal sine(double hz, double seconds, double rate = 44100, double level = 0.3) {
  Signal signal(static_cast<size_t>(seconds * rate));
  for (size_t i = 0; i < signal.size(); ++i)
    signal[i] = static_cast<float>(level * std::sin(2 * std::numbers::pi * hz * static_cast<double>(i) / rate));
  return signal;
}

inline Signal noise(double seconds, double rate = 44100, double level = 0.3) {
  std::mt19937 random(7);
  std::uniform_real_distribution<double> value(-level, level);
  Signal signal(static_cast<size_t>(seconds * rate));
  for (auto& sample : signal) sample = static_cast<float>(value(random));
  return signal;
}

inline Signal sum(const Signal& a, const Signal& b) {
  Signal result(a);
  for (size_t i = 0; i < result.size(); ++i) result[i] += b[i];
  return result;
}

inline Signal delayed(const Signal& signal, int samples) {
  Signal result(signal.size());
  std::copy(signal.begin(), signal.end() - samples, result.begin() + samples);
  return result;
}

inline Signal after(const Signal& signal, double seconds, double rate = 44100) {
  return Signal(signal.begin() + static_cast<long>(seconds * rate), signal.end());
}

inline double rms(const Signal& signal) {
  double total = 0;
  for (const float sample : signal) total += static_cast<double>(sample) * sample;
  return std::sqrt(total / static_cast<double>(signal.size()));
}

inline double decibels(double level) { return 20 * std::log10(std::max(level, 1e-12)); }

inline float maxDifference(const Signal& a, const Signal& b) {
  float result = 0;
  for (size_t i = 0; i < a.size(); ++i) result = std::max(result, std::abs(a[i] - b[i]));
  return result;
}

inline float maxStep(const Signal& signal) {
  float result = 0;
  for (size_t i = 1; i < signal.size(); ++i) result = std::max(result, std::abs(signal[i] - signal[i - 1]));
  return result;
}

inline bool allFinite(const Signal& signal) {
  return std::all_of(signal.begin(), signal.end(), [](float sample) { return std::isfinite(sample); });
}

inline double levelAt(const Signal& signal, double hz, double rate = 44100) {
  const std::complex<double> step = std::polar(1.0, -2 * std::numbers::pi * hz / rate);
  std::complex<double> phasor = 1, total = 0;
  const auto count = static_cast<double>(signal.size());
  for (size_t i = 0; i < signal.size(); ++i, phasor *= step)
    total += static_cast<double>(signal[i]) * (1 - std::cos(2 * std::numbers::pi * static_cast<double>(i) / count)) * phasor;
  return 2 * std::abs(total) / count;
}

inline double centsBetween(double a, double b) { return 1200 * std::log2(a / b); }

inline double measuredHz(const Signal& signal, double nearHz, double rate = 44100, int reachCents = 90) {
  double best = nearHz, bestLevel = -1;
  for (int cents = -reachCents; cents <= reachCents; cents += 2) {
    const double hz = nearHz * std::exp2(cents / 1200.0);
    const double level = levelAt(signal, hz, rate);
    if (level > bestLevel) {
      best = hz;
      bestLevel = level;
    }
  }
  return best;
}

}
