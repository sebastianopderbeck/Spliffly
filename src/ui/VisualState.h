#pragma once

#include "engine/VisualFeed.h"

namespace spliffly {

struct VisualState {
  VisualFrame shown;
  float energy = 0;

  void advance(VisualFeed& feed);
};

float midiOfSlot(int slot);
bool isPeak(const std::array<float, kVisualSlots>& slots, int slot);

}
