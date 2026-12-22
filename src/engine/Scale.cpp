#include "engine/Scale.h"

#include <algorithm>
#include <cmath>

namespace spliffly {
namespace {

constexpr unsigned long intervals(ScaleKind scale) {
  switch (scale) {
    case ScaleKind::Major: return 0b101010110101;
    case ScaleKind::Minor: return 0b010110101101;
    case ScaleKind::MajorPentatonic: return 0b001010010101;
    case ScaleKind::MinorPentatonic: return 0b010010101001;
    case ScaleKind::PhrygianDominant: return 0b010110110011;
    default: return 0xFFF;
  }
}

}

double midiToHz(double midi) { return 440.0 * std::exp2((midi - 69.0) / 12.0); }

double hzToMidi(double hz) { return 69.0 + 12.0 * std::log2(hz / 440.0); }

NoteMask activeNotes(ScaleKind scale, int root, NoteMask custom) {
  if (scale == ScaleKind::Custom) return custom;
  const NoteMask fromC{intervals(scale)};
  const auto shift = static_cast<size_t>(root);
  return (fromC << shift) | (fromC >> (12 - shift));
}

std::optional<int> nearestNote(double midi, NoteMask notes) {
  if (notes.none()) return std::nullopt;
  const int center = static_cast<int>(std::lround(midi));
  int best = center;
  double bestDistance = 1e9;
  for (int note = center - 7; note <= center + 7; ++note) {
    const double distance = std::abs(note - midi);
    if (notes.test(static_cast<size_t>(((note % 12) + 12) % 12)) && distance < bestDistance) {
      best = note;
      bestDistance = distance;
    }
  }
  return best;
}

Range effectiveRange(double lowHz, double highHz) {
  const double gap = std::exp2(3.0 / 12.0);
  const double low = std::clamp(lowHz, kLowestHz, kHighestHz / gap);
  return {low, std::clamp(highHz, low * gap, kHighestHz)};
}

}
