#include <catch2/catch_session.hpp>
#include <juce_events/juce_events.h>

int main(int count, char** values) {
  const juce::ScopedJuceInitialiser_GUI gui;
  return Catch::Session().run(count, values);
}
