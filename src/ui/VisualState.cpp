#include "ui/VisualState.h"

#include <algorithm>
#include <cmath>

namespace spliffly {
namespace {

constexpr float kFade = 0.82f;
constexpr float kFloorDb = -66.0f;

float brightness(float level) {
  if (level <= 0) return 0;
  return std::clamp(1.0f - 20.0f * std::log10(level) / kFloorDb, 0.0f, 1.0f);
}

}

void VisualState::advance(VisualFeed& feed) {
  for (auto* slots : {&shown.original, &shown.tuned})
    for (auto& value : *slots) value *= kFade;
  VisualFrame frame;
  if (feed.read(frame)) {
    for (size_t i = 0; i < frame.original.size(); ++i) {
      shown.original[i] = std::max(shown.original[i], brightness(frame.original[i]));
      shown.tuned[i] = std::max(shown.tuned[i], brightness(frame.tuned[i]));
    }
    shown.level = frame.level;
  } else {
    shown.level *= kFade;
  }
  energy += 0.2f * (std::clamp(shown.level * 4.0f, 0.0f, 1.0f) - energy);
}

float midiOfSlot(int slot) { return static_cast<float>(kVisualFirstMidi) + static_cast<float>(slot) / kVisualPerSemitone; }

bool isPeak(const std::array<float, kVisualSlots>& slots, int slot) {
  const auto at = static_cast<size_t>(slot);
  const float here = slots[at];
  return here > 0.05f && (slot == 0 || here > slots[at - 1]) && (slot == kVisualSlots - 1 || here >= slots[at + 1]);
}

}
