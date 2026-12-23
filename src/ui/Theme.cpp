#include "ui/Theme.h"

#include <SplifflyAssets.h>

namespace spliffly::theme {
namespace {

juce::Font fontFrom(const juce::Typeface::Ptr& typeface, float height) {
  return juce::Font(juce::FontOptions(typeface).withPointHeight(height));
}

}

Fonts::Fonts()
    : medium(juce::Typeface::createSystemTypefaceFor(assets::ArchivoMedium_ttf, assets::ArchivoMedium_ttfSize)),
      semiBold(juce::Typeface::createSystemTypefaceFor(assets::ArchivoSemiBold_ttf, assets::ArchivoSemiBold_ttfSize)),
      logo(juce::Typeface::createSystemTypefaceFor(assets::ArchivoExpandedBold_ttf, assets::ArchivoExpandedBold_ttfSize)) {}

juce::Font medium(float height) { return fontFrom(juce::SharedResourcePointer<Fonts>()->medium, height); }

juce::Font semiBold(float height) { return fontFrom(juce::SharedResourcePointer<Fonts>()->semiBold, height); }

juce::Font logo(float height) { return fontFrom(juce::SharedResourcePointer<Fonts>()->logo, height); }

LookAndFeel::LookAndFeel() {
  setColour(juce::TextButton::textColourOffId, text);
  setColour(juce::TextButton::textColourOnId, onAccent);
  setColour(juce::ComboBox::textColourId, text);
  setColour(juce::PopupMenu::backgroundColourId, box);
  setColour(juce::PopupMenu::textColourId, text);
  setColour(juce::PopupMenu::highlightedBackgroundColourId, accent);
  setColour(juce::PopupMenu::highlightedTextColourId, onAccent);
}

void LookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height, float position, float startAngle,
                                   float endAngle, juce::Slider&) {
  const auto area = juce::Rectangle<int>(x, y, width, height).toFloat();
  const float unit = juce::jmin(area.getWidth(), area.getHeight()) / 64.0f;
  const auto center = area.getCentre();
  const float angle = startAngle + position * (endAngle - startAngle);
  const auto arc = [&](float until, juce::Colour colour) {
    juce::Path path;
    path.addCentredArc(center.x, center.y, 25 * unit, 25 * unit, 0, startAngle, until, true);
    g.setColour(colour);
    g.strokePath(path, juce::PathStrokeType(5 * unit, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
  };
  arc(endAngle, control);
  if (position > 0.001f) arc(angle, accent);
  g.setColour(control);
  g.fillEllipse(juce::Rectangle<float>(34 * unit, 34 * unit).withCentre(center));
  g.setColour(text);
  g.drawLine({center.getPointOnCircumference(7 * unit, angle), center.getPointOnCircumference(15 * unit, angle)}, 3 * unit);
}

void LookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour&, bool highlighted, bool down) {
  const auto base = button.getToggleState() ? accent : control;
  g.setColour(down ? base.darker(0.15f) : highlighted ? base.brighter(0.08f) : base);
  g.fillRoundedRectangle(button.getLocalBounds().toFloat(), 8.0f);
}

juce::Font LookAndFeel::getTextButtonFont(juce::TextButton&, int) { return medium(13.0f); }

void LookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool down, int, int, int, int, juce::ComboBox& box) {
  g.setColour(down || box.isMouseOver(true) ? control.brighter(0.08f) : control);
  g.fillRoundedRectangle(0, 0, static_cast<float>(width), static_cast<float>(height), 8.0f);
  const float x = static_cast<float>(width) - 18.0f;
  const float y = static_cast<float>(height) * 0.5f;
  juce::Path arrow;
  arrow.startNewSubPath(x - 4, y - 2);
  arrow.lineTo(x, y + 2);
  arrow.lineTo(x + 4, y - 2);
  g.setColour(text);
  g.strokePath(arrow, juce::PathStrokeType(1.5f));
}

juce::Font LookAndFeel::getComboBoxFont(juce::ComboBox&) { return medium(13.0f); }

juce::Font LookAndFeel::getPopupMenuFont() { return medium(13.0f); }

void LookAndFeel::positionComboBoxText(juce::ComboBox& box, juce::Label& label) {
  label.setBounds(8, 0, box.getWidth() - 34, box.getHeight());
  label.setFont(medium(13.0f));
}

}
