#include "engine/SpectralTuner.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace spliffly {
namespace {

constexpr double kTwoPi = 2.0 * std::numbers::pi;
constexpr int kOverlap = 8;
constexpr double kWindowPower = 3.0;

int frameSizeFor(double sampleRate) {
  if (sampleRate <= 50000) return 4096;
  if (sampleRate <= 100000) return 8192;
  return 16384;
}

double wrap(double phase) { return std::remainder(phase, kTwoPi); }

}

void SpectralTuner::prepare(double sampleRate, int channels) {
  sampleRate_ = sampleRate;
  size_ = frameSizeFor(sampleRate);
  hop_ = size_ / kOverlap;
  const auto size = static_cast<size_t>(size_);
  const size_t bins = size / 2 + 1;
  fft_ = std::make_unique<Fft>(size);
  window_.resize(size);
  for (size_t i = 0; i < size; ++i) window_[i] = 0.5 - 0.5 * std::cos(kTwoPi * static_cast<double>(i) / size_);
  channels_.assign(static_cast<size_t>(channels), {});
  for (auto& channel : channels_) {
    channel.history.resize(size);
    channel.tunedSum.resize(size);
    channel.outsideSum.resize(size);
    channel.frame.resize(size);
    channel.previous.resize(bins);
    channel.tunedBins.resize(bins);
    channel.outsideBins.resize(bins);
  }
  magnitudes_.resize(bins);
  previousMagnitudes_.resize(bins);
  tunedMagnitudes_.resize(bins);
  phases_.resize(bins);
  nextPhases_.resize(bins);
  peaks_.resize(bins);
  reset();
}

void SpectralTuner::reset() {
  for (auto& channel : channels_) {
    std::fill(channel.history.begin(), channel.history.end(), 0.0);
    std::fill(channel.tunedSum.begin(), channel.tunedSum.end(), 0.0);
    std::fill(channel.outsideSum.begin(), channel.outsideSum.end(), 0.0);
    std::fill(channel.previous.begin(), channel.previous.end(), Complex{});
  }
  std::fill(previousMagnitudes_.begin(), previousMagnitudes_.end(), 0.0);
  std::fill(tunedMagnitudes_.begin(), tunedMagnitudes_.end(), 0.0);
  std::fill(phases_.begin(), phases_.end(), 0.0);
  position_ = 0;
  untilFrame_ = hop_;
  averageFlux_ = 0;
}

void SpectralTuner::process(const float* const* input, float* const* tuned, float* const* outside, int samples,
                            const TunerSettings& settings) {
  for (int i = 0; i < samples; ++i) {
    const auto at = static_cast<size_t>(position_);
    for (size_t c = 0; c < channels_.size(); ++c) {
      auto& channel = channels_[c];
      channel.history[at] = input[c][i];
      tuned[c][i] = static_cast<float>(channel.tunedSum[at]);
      outside[c][i] = static_cast<float>(channel.outsideSum[at]);
      channel.tunedSum[at] = 0;
      channel.outsideSum[at] = 0;
    }
    position_ = (position_ + 1) % size_;
    if (--untilFrame_ == 0) {
      untilFrame_ = hop_;
      processFrame(settings);
    }
  }
}

void SpectralTuner::processFrame(const TunerSettings& settings) {
  analyse();
  const bool attack = detectAttack();
  findPeaks();
  const int last = size_ / 2;
  int from = 0;
  for (size_t p = 0; p < peakCount_; ++p) {
    const int peak = peaks_[p];
    int until = last;
    if (p + 1 < peakCount_)
      until = static_cast<int>(std::min_element(magnitudes_.begin() + peak, magnitudes_.begin() + peaks_[p + 1]) - magnitudes_.begin());
    moveRegion(from, until, shiftForPeak(peak, attack, settings));
    from = until + 1;
  }
  if (from <= last) moveRegion(from, last, {});
  for (size_t k = 0; k < tunedMagnitudes_.size(); ++k) {
    double power = 0;
    for (const auto& channel : channels_) power += std::norm(channel.tunedBins[k]);
    tunedMagnitudes_[k] = std::sqrt(power);
  }
  synthesise();
  ++framesProcessed_;
  std::swap(phases_, nextPhases_);
  std::swap(magnitudes_, previousMagnitudes_);
}

void SpectralTuner::analyse() {
  std::fill(magnitudes_.begin(), magnitudes_.end(), 0.0);
  for (auto& channel : channels_) {
    std::fill(channel.tunedBins.begin(), channel.tunedBins.end(), Complex{});
    std::fill(channel.outsideBins.begin(), channel.outsideBins.end(), Complex{});
    for (int i = 0; i < size_; ++i)
      channel.frame[static_cast<size_t>(i)] = channel.history[static_cast<size_t>((position_ + i) % size_)] * window_[static_cast<size_t>(i)];
    fft_->forward(channel.frame.data());
    for (size_t k = 0; k < magnitudes_.size(); ++k) magnitudes_[k] += std::norm(channel.frame[k]);
  }
  for (auto& magnitude : magnitudes_) magnitude = std::sqrt(magnitude);
}

bool SpectralTuner::detectAttack() {
  double flux = 0;
  double total = 1e-9;
  for (size_t k = 0; k < magnitudes_.size(); ++k) {
    flux += std::max(0.0, magnitudes_[k] - previousMagnitudes_[k]);
    total += magnitudes_[k];
  }
  const bool attack = flux / total > 0.35 && flux > 1.5 * averageFlux_;
  averageFlux_ = 0.8 * averageFlux_ + 0.2 * flux;
  return attack;
}

void SpectralTuner::findPeaks() {
  peakCount_ = 0;
  for (size_t k = 2; k + 2 < magnitudes_.size(); ++k) {
    const double here = magnitudes_[k];
    if (here > magnitudes_[k - 1] && here >= magnitudes_[k + 1] && here > magnitudes_[k - 2] && here > magnitudes_[k + 2])
      peaks_[peakCount_++] = static_cast<int>(k);
  }
}

SpectralTuner::Shift SpectralTuner::shiftForPeak(int peak, bool attack, const TunerSettings& settings) const {
  const auto bin = static_cast<size_t>(peak);
  const auto& loudest = *std::max_element(channels_.begin(), channels_.end(), [bin](const Channel& a, const Channel& b) {
    return std::norm(a.frame[bin]) < std::norm(b.frame[bin]);
  });
  const double expected = kTwoPi * peak / kOverlap;
  const double deviation = wrap(std::arg(loudest.frame[bin] * std::conj(loudest.previous[bin])) - expected);
  const double hz = (peak + deviation * kOverlap / kTwoPi) * sampleRate_ / size_;
  if (hz < settings.range.lowHz || hz > settings.range.highHz) return {};
  const auto note = nearestNote(hzToMidi(hz), settings.notes);
  if (!note) return {true, 0, 0};
  const double delta = midiToHz(*note) - hz;
  const double phase = attack ? 0.0 : wrap(phases_[bin] + kTwoPi * delta * hop_ / sampleRate_);
  return {true, static_cast<int>(std::lround(delta * size_ / sampleRate_)), phase};
}

void SpectralTuner::moveRegion(int from, int until, const Shift& shift) {
  const Complex rotation = std::polar(1.0, shift.phase);
  const int last = size_ / 2;
  for (int k = from; k <= until; ++k) nextPhases_[static_cast<size_t>(k)] = shift.phase;
  for (auto& channel : channels_) {
    auto& target = shift.inside ? channel.tunedBins : channel.outsideBins;
    for (int k = from; k <= until; ++k) {
      const int to = k + shift.bins;
      if (to >= 0 && to <= last) target[static_cast<size_t>(to)] += channel.frame[static_cast<size_t>(k)] * rotation;
    }
  }
}

void SpectralTuner::synthesise() {
  const auto last = static_cast<size_t>(size_ / 2);
  const auto size = static_cast<size_t>(size_);
  constexpr Complex i{0, 1};
  for (auto& channel : channels_) {
    std::copy(channel.frame.begin(), channel.frame.begin() + static_cast<long>(last) + 1, channel.previous.begin());
    auto& packed = channel.frame;
    packed[0] = {channel.tunedBins[0].real(), channel.outsideBins[0].real()};
    packed[last] = {channel.tunedBins[last].real(), channel.outsideBins[last].real()};
    for (size_t k = 1; k < last; ++k) {
      packed[k] = channel.tunedBins[k] + i * channel.outsideBins[k];
      packed[size - k] = std::conj(channel.tunedBins[k]) + i * std::conj(channel.outsideBins[k]);
    }
    fft_->inverse(packed.data());
    for (size_t n = 0; n < size; ++n) {
      const size_t at = (static_cast<size_t>(position_) + n) % size;
      channel.tunedSum[at] += packed[n].real() * window_[n] / kWindowPower;
      channel.outsideSum[at] += packed[n].imag() * window_[n] / kWindowPower;
    }
  }
}

}
