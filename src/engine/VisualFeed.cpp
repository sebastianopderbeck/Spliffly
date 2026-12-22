#include "engine/VisualFeed.h"

namespace spliffly {

void VisualFeed::publish(const VisualFrame& frame) {
  frames_[static_cast<size_t>(writing_)] = frame;
  writing_ = middle_.exchange(writing_ | kFresh, std::memory_order_acq_rel) & ~kFresh;
}

bool VisualFeed::read(VisualFrame& frame) {
  if ((middle_.load(std::memory_order_acquire) & kFresh) == 0) return false;
  reading_ = middle_.exchange(reading_, std::memory_order_acq_rel) & ~kFresh;
  frame = frames_[static_cast<size_t>(reading_)];
  return true;
}

}
