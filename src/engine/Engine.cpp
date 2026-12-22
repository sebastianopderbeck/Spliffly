#include "engine/Engine.h"

#include <algorithm>
#include <cmath>

namespace spliffly {
namespace {

constexpr double kGlideSeconds = 0.02 / 3.0;
constexpr double kLevelSeconds = 0.05;
constexpr float kFullColorCompensationDb = -6.0f;
constexpr float kInputLimit = 16.0f;

double fromDecibels(double decibels) { return std::pow(10.0, decibels / 20.0); }

float cleaned(float sample) { return std::isfinite(sample) ? std::clamp(sample, -kInputLimit, kInputLimit) : 0.0f; }

}

float colorCompensationDb(float color) { return kFullColorCompensationDb * std::clamp((color - 100.0f) / 100.0f, 0.0f, 1.0f); }

void Engine::prepare(double sampleRate, int channels, int maxBlock) {
  channelCount_ = channels;
  maxBlock_ = std::max(1, maxBlock);
  glide_ = 1.0 - std::exp(-1.0 / (kGlideSeconds * sampleRate));
  levelGlide_ = 1.0 - std::exp(-1.0 / (kLevelSeconds * sampleRate));
  tuner_.prepare(sampleRate, channels);
  resonators_.prepare(sampleRate, channels);
  const auto count = static_cast<size_t>(channels);
  const auto allocate = [count](std::vector<std::vector<float>>& buffers, std::vector<float*>* pointers, int length) {
    buffers.assign(count, std::vector<float>(static_cast<size_t>(length)));
    if (pointers == nullptr) return;
    pointers->clear();
    for (auto& buffer : buffers) pointers->push_back(buffer.data());
  };
  allocate(input_, &inputPointers_, maxBlock_);
  allocate(tuned_, &tunedPointers_, maxBlock_);
  allocate(outside_, &outsidePointers_, maxBlock_);
  allocate(resonance_, &resonancePointers_, maxBlock_);
  allocate(delay_, nullptr, latencySamples());
  audioPointers_.resize(count);
  const double binsPerHz = latencySamples() / sampleRate;
  const int lastBin = latencySamples() / 2;
  for (int slot = 0; slot < kVisualSlots; ++slot) {
    const double midi = kVisualFirstMidi + static_cast<double>(slot) / kVisualPerSemitone;
    const double half = 0.5 / kVisualPerSemitone;
    const int first = static_cast<int>(std::lround(midiToHz(midi - half) * binsPerHz));
    const int last = static_cast<int>(std::lround(midiToHz(midi + half) * binsPerHz));
    slotBins_[static_cast<size_t>(slot)] = {std::min(first, lastBin), std::min(last, lastBin)};
  }
  reset();
}

void Engine::reset() {
  tuner_.reset();
  resonators_.reset();
  for (auto& channel : delay_) std::fill(channel.begin(), channel.end(), 0.0f);
  delayPosition_ = 0;
  power_ = 0;
  publishedFrame_ = tuner_.framesProcessed();
  snap_ = true;
}

void Engine::process(float* const* audio, int samples, const EngineSettings& settings) {
  setTargets(settings);
  for (int at = 0; at < samples; at += maxBlock_) {
    for (size_t c = 0; c < audioPointers_.size(); ++c) audioPointers_[c] = audio[c] + at;
    processBlock(audioPointers_.data(), std::min(maxBlock_, samples - at), settings);
  }
}

void Engine::setTargets(const EngineSettings& settings) {
  const float color = std::clamp(settings.color, 0.0f, 200.0f);
  mix_.target = std::min(color, 100.0f) / 100.0;
  amount_.target = std::max(color - 100.0f, 0.0f) / 100.0;
  wetGain_.target = settings.notes.none() ? 1.0 : fromDecibels(colorCompensationDb(color));
  rangeGain_.target = fromDecibels(settings.gainDb);
  outsideGain_.target = settings.soloRange ? 0.0 : 1.0;
  bypass_.target = settings.bypass ? 1.0 : 0.0;
  resonators_.setTargets(settings.notes, settings.range);
  if (!snap_) return;
  for (auto* smoothed : {&mix_, &amount_, &wetGain_, &rangeGain_, &outsideGain_, &bypass_}) smoothed->value = smoothed->target;
  snap_ = false;
}

void Engine::processBlock(float* const* audio, int samples, const EngineSettings& settings) {
  const auto channels = static_cast<size_t>(channelCount_);
  for (size_t c = 0; c < channels; ++c)
    for (int i = 0; i < samples; ++i) inputPointers_[c][i] = cleaned(audio[c][i]);
  tuner_.process(inputPointers_.data(), tunedPointers_.data(), outsidePointers_.data(), samples, {settings.notes, settings.range});
  resonators_.process(tunedPointers_.data(), resonancePointers_.data(), samples);
  for (int i = 0; i < samples; ++i) {
    const double mix = mix_.next(glide_);
    const double amount = amount_.next(glide_);
    const double wetGain = wetGain_.next(glide_);
    const double rangeGain = rangeGain_.next(glide_);
    const double outsideGain = outsideGain_.next(glide_);
    const double bypass = bypass_.next(glide_);
    double power = 0;
    for (size_t c = 0; c < channels; ++c) {
      auto& slot = delay_[c][static_cast<size_t>(delayPosition_)];
      const double original = slot;
      slot = inputPointers_[c][i];
      const double outside = outsidePointers_[c][i];
      const double wet = (tunedPointers_[c][i] + amount * resonancePointers_[c][i]) * wetGain;
      const double processed = (mix * wet + (1.0 - mix) * (original - outside)) * rangeGain + outside * outsideGain;
      const double output = processed + bypass * (original - processed);
      audio[c][i] = static_cast<float>(output);
      power += output * output;
    }
    power_ += levelGlide_ * (power / channelCount_ - power_);
    delayPosition_ = (delayPosition_ + 1) % latencySamples();
  }
  if (publishedFrame_ != tuner_.framesProcessed()) {
    publishedFrame_ = tuner_.framesProcessed();
    publishVisuals();
  }
}

void Engine::publishVisuals() {
  const double scale = 4.0 / latencySamples() / std::sqrt(static_cast<double>(channelCount_));
  const auto& original = tuner_.originalMagnitudes();
  const auto& tuned = tuner_.tunedMagnitudes();
  const auto loudest = [scale](const std::vector<double>& magnitudes, SlotBins bins) {
    return static_cast<float>(scale * *std::max_element(magnitudes.begin() + bins.first, magnitudes.begin() + bins.last + 1));
  };
  for (size_t slot = 0; slot < slotBins_.size(); ++slot) {
    visualFrame_.original[slot] = loudest(original, slotBins_[slot]);
    visualFrame_.tuned[slot] = loudest(tuned, slotBins_[slot]);
  }
  for (int i = 0; i < ResonatorBank::kCount; ++i) {
    const auto slot = static_cast<size_t>((ResonatorBank::kFirstMidi + i - kVisualFirstMidi) * kVisualPerSemitone);
    visualFrame_.tuned[slot] = std::max(visualFrame_.tuned[slot], static_cast<float>(amount_.value) * resonators_.level(i));
  }
  visualFrame_.level = static_cast<float>(std::sqrt(power_));
  visuals_.publish(visualFrame_);
}

}
