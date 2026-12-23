#include "ui/Controls.h"

#include "ui/Theme.h"

namespace spliffly {

Knob::Knob(juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& unit, int decimals)
    : parameter_(*state.getParameter(id)),
      slider_(juce::Slider::RotaryVerticalDrag, juce::Slider::NoTextBox),
      name_(parameter_.getName(64)),
      unit_(unit),
      decimals_(decimals),
      attachment_(state, id, slider_) {
  slider_.setRotaryParameters(juce::degreesToRadians(225.0f), juce::degreesToRadians(495.0f), true);
  slider_.setTitle(name_);
  slider_.onValueChange = [this] { repaint(); };
  slider_.onDragStart = [this] { dragging_ = true; };
  slider_.onDragEnd = [this] { dragging_ = false; };
  addAndMakeVisible(slider_);
}

Knob::~Knob() {
  if (dragging_) parameter_.endChangeGesture();
}

void Knob::resized() {
  const int size = juce::jmin(getWidth(), getHeight() - 36);
  slider_.setBounds((getWidth() - size) / 2, 0, size, size);
}

void Knob::paint(juce::Graphics& g) {
  auto labels = getLocalBounds().removeFromBottom(36);
  g.setColour(theme::text);
  g.setFont(theme::medium(13.0f));
  g.drawText(name_, labels.removeFromTop(18), juce::Justification::centred);
  g.setFont(theme::semiBold(13.0f));
  g.drawText(juce::String(slider_.getValue(), decimals_).replaceCharacter('.', ',') + unit_, labels, juce::Justification::centred);
}

Choice::Choice(juce::AudioProcessorValueTreeState& state, const juce::String& id) {
  auto* parameter = dynamic_cast<juce::AudioParameterChoice*>(state.getParameter(id));
  addItemList(parameter->choices, 1);
  setTitle(parameter->getName(64));
  attachment_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(state, id, *this);
}

Toggle::Toggle(juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& on, const juce::String& off,
               bool inverted)
    : on_(on), off_(off), inverted_(inverted), attachment_(*state.getParameter(id), [this](float value) { show(value > 0.5f); }) {
  onClick = [this] { attachment_.setValueAsCompleteGesture(getToggleState() != inverted_ ? 0.0f : 1.0f); };
  attachment_.sendInitialUpdate();
}

void Toggle::show(bool parameterOn) {
  const bool active = parameterOn != inverted_;
  setToggleState(active, juce::dontSendNotification);
  setButtonText(active ? on_ : off_);
}

}
