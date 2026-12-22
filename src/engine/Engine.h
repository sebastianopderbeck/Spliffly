#pragma once

#include "engine/ResonatorBank.h"
#include "engine/Scale.h"
#include "engine/SpectralTuner.h"
#include "engine/VisualFeed.h"

#include <array>
#include <vector>

namespace spliffly {

struct EngineSettings {
  NoteMask notes;
  Range range{kLowestHz, kHighestHz};
  float color = 100;
  float gainDb = 0;
  bool soloRange = false;
  bool bypass = false;
};

float colorCompensationDb(float color);

class Engine {
public:
  void prepare(double sampleRate, int channels, int maxBlock);
  void reset();
  int latencySamples() const { return tuner_.latencySamples(); }
  void process(float* const* audio, int samples, const EngineSettings& settings);
  VisualFeed& visuals() { return visuals_; }

private:
  struct Smoothed {
    double value = 0;
    double target = 0;
    double next(double glide) { return value += glide * (target - value); }
  };

  struct SlotBins {
    int first;
    int last;
  };

  void processBlock(float* const* audio, int samples, const EngineSettings& settings);
  void setTargets(const EngineSettings& settings);
  void publishVisuals();

  int channelCount_ = 0;
  int maxBlock_ = 0;
  int delayPosition_ = 0;
  double glide_ = 0;
  double levelGlide_ = 0;
  double power_ = 0;
  bool snap_ = true;
  long publishedFrame_ = 0;
  SpectralTuner tuner_;
  ResonatorBank resonators_;
  VisualFeed visuals_;
  VisualFrame visualFrame_;
  std::array<SlotBins, kVisualSlots> slotBins_{};
  Smoothed mix_, amount_, wetGain_, rangeGain_, outsideGain_, bypass_;
  std::vector<std::vector<float>> input_, tuned_, outside_, resonance_, delay_;
  std::vector<float*> inputPointers_, tunedPointers_, outsidePointers_, resonancePointers_, audioPointers_;
};

}
