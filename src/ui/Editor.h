#pragma once

#include "plugin/Processor.h"
#include "ui/Character.h"
#include "ui/Controls.h"
#include "ui/SpectrumView.h"
#include "ui/Theme.h"
#include "ui/Wheel.h"

namespace spliffly {

inline constexpr int kEditorWidth = 1060;
inline constexpr int kEditorHeight = 515;

class Panel : public juce::Component {
public:
  explicit Panel(Processor& processor);
  void refresh(double seconds);
  void paint(juce::Graphics& g) override;
  void resized() override;

private:
  Processor& processor_;
  SettingsReader settings_;
  VisualState visuals_;
  Toggle active_;
  Toggle soloRange_;
  Choice root_;
  Choice scale_;
  Knob gain_;
  Wheel wheel_;
  Character character_;
  SpectrumView spectrum_;
  juce::String rangeText_;
};

class Editor : public juce::AudioProcessorEditor, private juce::Timer {
public:
  explicit Editor(Processor& processor);
  ~Editor() override;
  void resized() override;
  void refresh(double seconds) { panel_.refresh(seconds); }

private:
  void timerCallback() override;

  Processor& processor_;
  juce::SharedResourcePointer<theme::Fonts> fonts_;
  theme::LookAndFeel look_;
  Panel panel_;
  double lastTime_ = 0;
};

}
