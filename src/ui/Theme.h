#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace spliffly::theme {

inline const juce::Colour panel{0xff431436};
inline const juce::Colour box{0xff330d29};
inline const juce::Colour display{0xff280920};
inline const juce::Colour control{0xff5e2450};
inline const juce::Colour text{0xffffeef4};
inline const juce::Colour accent{0xffff9dbd};
inline const juce::Colour onAccent{0xff3b0b2a};
inline const juce::Colour stage{0xffffc3d6};
inline const juce::Colour original{0xff9b7bd8};

inline constexpr float kCorner = 10.0f;

struct Fonts {
  Fonts();
  juce::Typeface::Ptr medium;
  juce::Typeface::Ptr semiBold;
  juce::Typeface::Ptr logo;
};

juce::Font medium(float height);
juce::Font semiBold(float height);
juce::Font logo(float height);

class LookAndFeel : public juce::LookAndFeel_V4 {
public:
  LookAndFeel();
  void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height, float position, float startAngle, float endAngle,
                        juce::Slider& slider) override;
  void drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour&, bool highlighted, bool down) override;
  juce::Font getTextButtonFont(juce::TextButton&, int) override;
  void drawComboBox(juce::Graphics& g, int width, int height, bool down, int, int, int, int, juce::ComboBox& box) override;
  juce::Font getComboBoxFont(juce::ComboBox&) override;
  juce::Font getPopupMenuFont() override;
  void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override;
};

}
