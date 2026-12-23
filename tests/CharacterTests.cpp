#include "ui/Character.h"

#include <catch2/catch_test_macros.hpp>
#include <cmath>

using namespace spliffly;

namespace {

juce::Image drawn(float color) {
  Character character;
  character.setSize(300, 440);
  character.update(color, 1, 1, true);
  return character.createComponentSnapshot(character.getLocalBounds());
}

int differentPixels(const juce::Image& a, const juce::Image& b) {
  int count = 0;
  for (int y = 0; y < a.getHeight(); y += 4)
    for (int x = 0; x < a.getWidth(); x += 4) count += a.getPixelAt(x, y) != b.getPixelAt(x, y);
  return count;
}

float distance(juce::Colour a, juce::Colour b) {
  return std::abs(a.getFloatRed() - b.getFloatRed()) + std::abs(a.getFloatGreen() - b.getFloatGreen()) + std::abs(a.getFloatBlue() - b.getFloatBlue());
}

}

TEST_CASE("la pose acompana a Color") {
  CHECK(poseFor(0).eyelid == 1.0f);
  CHECK(poseFor(0).smoke == 0.0f);
  CHECK(poseFor(100).smoke == 0.0f);
  CHECK(poseFor(200).smoke == 1.0f);
  CHECK(poseFor(100).water == juce::Colour(0xff6cc24a));
  CHECK(poseFor(150).water == juce::Colour(0xffffc93c));
  CHECK(poseFor(200).water == juce::Colour(0xffff5c98));
}

TEST_CASE("la pose cambia sin saltos") {
  for (float color = 0; color < 200; color += 0.5f) {
    const auto a = poseFor(color), b = poseFor(color + 0.5f);
    INFO("Color " << color);
    CHECK(std::abs(a.eyelid - b.eyelid) < 0.03f);
    CHECK(std::abs(a.mouthOpen - b.mouthOpen) < 0.01f);
    CHECK(std::abs(a.waterLevel - b.waterLevel) < 1.0f);
    CHECK(std::abs(a.leafScale - b.leafScale) < 0.01f);
    CHECK(distance(a.water, b.water) < 0.05f);
  }
}

TEST_CASE("cada estado se dibuja distinto") {
  const juce::Image images[]{drawn(0), drawn(70), drawn(130), drawn(200)};
  for (int i = 0; i < 4; ++i)
    for (int j = i + 1; j < 4; ++j) CHECK(differentPixels(images[i], images[j]) > 100);
}
