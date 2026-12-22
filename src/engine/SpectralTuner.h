#pragma once

#include "engine/Fft.h"
#include "engine/Scale.h"

#include <complex>
#include <memory>
#include <vector>

namespace spliffly {

struct TunerSettings {
  NoteMask notes;
  Range range;
};

class SpectralTuner {
public:
  void prepare(double sampleRate, int channels);
  void reset();
  int latencySamples() const { return size_; }
  void process(const float* const* input, float* const* tuned, float* const* outside, int samples,
               const TunerSettings& settings);
  long framesProcessed() const { return framesProcessed_; }
  const std::vector<double>& originalMagnitudes() const { return previousMagnitudes_; }
  const std::vector<double>& tunedMagnitudes() const { return tunedMagnitudes_; }

private:
  using Complex = std::complex<double>;

  struct Channel {
    std::vector<double> history;
    std::vector<double> tunedSum;
    std::vector<double> outsideSum;
    std::vector<Complex> frame;
    std::vector<Complex> previous;
    std::vector<Complex> tunedBins;
    std::vector<Complex> outsideBins;
  };

  struct Shift {
    bool inside = false;
    int bins = 0;
    double phase = 0;
  };

  void processFrame(const TunerSettings& settings);
  void analyse();
  bool detectAttack();
  void findPeaks();
  Shift shiftForPeak(int peak, bool attack, const TunerSettings& settings) const;
  void moveRegion(int from, int until, const Shift& shift);
  void synthesise();

  double sampleRate_ = 44100;
  int size_ = 0;
  int hop_ = 0;
  int position_ = 0;
  int untilFrame_ = 0;
  double averageFlux_ = 0;
  std::unique_ptr<Fft> fft_;
  std::vector<Channel> channels_;
  std::vector<double> window_;
  std::vector<double> magnitudes_;
  std::vector<double> previousMagnitudes_;
  std::vector<double> tunedMagnitudes_;
  std::vector<double> phases_;
  std::vector<double> nextPhases_;
  std::vector<int> peaks_;
  size_t peakCount_ = 0;
  long framesProcessed_ = 0;
};

}
