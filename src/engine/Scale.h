#pragma once

#include <bitset>
#include <optional>

namespace spliffly {

using NoteMask = std::bitset<12>;

enum class ScaleKind { Major, Minor, MajorPentatonic, MinorPentatonic, PhrygianDominant, Chromatic, Custom };

struct Range {
  double lowHz;
  double highHz;
};

inline constexpr double kLowestHz = 100.0;
inline constexpr double kHighestHz = 6000.0;

double midiToHz(double midi);
double hzToMidi(double hz);
NoteMask activeNotes(ScaleKind scale, int root, NoteMask custom);
std::optional<int> nearestNote(double midi, NoteMask notes);
Range effectiveRange(double lowHz, double highHz);

}
