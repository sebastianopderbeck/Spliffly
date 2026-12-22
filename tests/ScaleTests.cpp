#include "engine/Scale.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <cmath>

using namespace spliffly;
using Catch::Approx;

TEST_CASE("las escalas se arman desde la tonica") {
  CHECK(activeNotes(ScaleKind::MinorPentatonic, 4, {}) == NoteMask{0b101010010100});
  CHECK(activeNotes(ScaleKind::Major, 0, {}) == NoteMask{0b101010110101});
  CHECK(activeNotes(ScaleKind::Minor, 0, {}) == NoteMask{0b010110101101});
  CHECK(activeNotes(ScaleKind::MajorPentatonic, 0, {}) == NoteMask{0b001010010101});
  CHECK(activeNotes(ScaleKind::PhrygianDominant, 11, {}) == NoteMask{0b101011011001});
  CHECK(activeNotes(ScaleKind::Chromatic, 7, {}).all());
}

TEST_CASE("Personalizada usa los interruptores y no la tonica") {
  CHECK(activeNotes(ScaleKind::Custom, 4, NoteMask{0b1}) == NoteMask{0b1});
}

TEST_CASE("nota activa mas cercana") {
  CHECK(nearestNote(65.0, activeNotes(ScaleKind::MinorPentatonic, 4, {})) == 64);
  CHECK(nearestNote(60.4, NoteMask{0xFFF}) == 60);
  CHECK(nearestNote(61.0, NoteMask{0b101}) == 60);
  CHECK(nearestNote(71.0, NoteMask{0b1}) == 72);
  CHECK_FALSE(nearestNote(60.0, NoteMask{}).has_value());
}

TEST_CASE("el rango mantiene tres semitonos y sus limites") {
  CHECK(effectiveRange(1000, 900).highHz == Approx(1000 * std::pow(2.0, 0.25)));
  CHECK(effectiveRange(6000, 6000).lowHz == Approx(6000 / std::pow(2.0, 0.25)));
  CHECK(effectiveRange(6000, 6000).highHz == Approx(6000));
  CHECK(effectiveRange(20, 20000).lowHz == Approx(100));
  CHECK(effectiveRange(20, 20000).highHz == Approx(6000));
}

TEST_CASE("conversion entre MIDI y Hz") {
  CHECK(midiToHz(69) == Approx(440));
  CHECK(hzToMidi(880) == Approx(81));
}
