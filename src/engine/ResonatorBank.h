#pragma once

#include "engine/Scale.h"

#include <array>
#include <complex>
#include <vector>

namespace spliffly {

class ResonatorBank {
public:
  static constexpr int kFirstMidi = 44;
  static constexpr int kCount = 71;

  void prepare(double sampleRate, int channels);
  void reset();
  void setTargets(NoteMask notes, Range range);
  void process(const float* const* input, float* const* output, int samples);
  float level(int index) const;

private:
  struct Resonator {
    std::complex<double> pole;
    double target = 0;
    double gate = 0;
  };

  double inputGain_ = 0;
  double gateGlide_ = 0;
  std::array<Resonator, kCount> resonators_{};
  std::vector<std::array<std::complex<double>, kCount>> states_;
};

}
