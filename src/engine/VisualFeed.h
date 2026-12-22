#pragma once

#include <array>
#include <atomic>

namespace spliffly {

inline constexpr int kVisualFirstMidi = 43;
inline constexpr int kVisualPerSemitone = 3;
inline constexpr int kVisualSlots = 216;

struct VisualFrame {
  std::array<float, kVisualSlots> original{};
  std::array<float, kVisualSlots> tuned{};
  float level = 0;
};

class VisualFeed {
public:
  void publish(const VisualFrame& frame);
  bool read(VisualFrame& frame);

private:
  static constexpr int kFresh = 4;

  std::array<VisualFrame, 3> frames_{};
  std::atomic<int> middle_{1};
  int writing_ = 0;
  int reading_ = 2;
};

}
