#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace spliffly {

struct CharacterPose {
  float awake;
  float high;
  float mouthOpen;
  float eyelid;
  float waterLevel;
  float leafScale;
  float smoke;
  juce::Colour water;
  juce::Colour leaf;
  juce::Colour sclera;
};

CharacterPose poseFor(float color);

class Character : public juce::Component {
public:
  Character();
  void update(float color, float energy, double seconds, bool active);
  void paint(juce::Graphics& g) override;

private:
  CharacterPose pose_;
  float energy_ = 0;
  double motion_ = 0;
  bool active_ = true;
};

}
