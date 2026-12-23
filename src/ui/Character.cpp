#include "ui/Character.h"

#include "ui/Theme.h"

#include <cmath>

namespace spliffly {
namespace {

using juce::Colour;
using juce::Path;

const Colour kInk{0xff2a0820};
const Colour kGlass{0xffe4f3f7};
const Colour kSmoke{0xfffff6f9};
const Colour kPink{0xffff6f9f};

constexpr float kSmallestMotion = 0.1f;

float mixed(float from, float to, float amount) { return from + (to - from) * amount; }

Path svg(const juce::String& data) { return juce::Drawable::parseSVGPath(data); }

class Brush {
public:
  Brush(juce::Graphics& graphics, bool active) : g(graphics), active_(active) {}

  Colour tone(Colour colour) const { return active_ ? colour : Colour::greyLevel(colour.getPerceivedBrightness()).withAlpha(colour.getFloatAlpha()); }

  void fill(const Path& path, Colour colour) {
    g.setColour(tone(colour));
    g.fillPath(path);
  }

  void stroke(const Path& path, Colour colour, float width) {
    g.setColour(tone(colour));
    g.strokePath(path, juce::PathStrokeType(width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
  }

  void inked(const Path& path, Colour colour, float width = 5) {
    fill(path, colour);
    stroke(path, kInk, width);
  }

  void limb(const Path& path) { stroke(path, kInk, 13); }

  juce::Graphics& g;

private:
  bool active_;
};

Path ellipse(float x, float y, float radiusX, float radiusY) {
  Path path;
  path.addEllipse(x - radiusX, y - radiusY, radiusX * 2, radiusY * 2);
  return path;
}

Path roundedBox(float x, float y, float width, float height, float corner) {
  Path path;
  path.addRoundedRectangle(x, y, width, height, corner);
  return path;
}

juce::String number(float value) { return juce::String(value, 2) + " "; }

void drawShoe(Brush& brush, float x, float side) {
  const juce::Graphics::ScopedSaveState saved(brush.g);
  brush.g.addTransform(juce::AffineTransform::scale(side, 1).translated(x, 0));
  brush.inked(svg("M-16 408H16V440H-46Q-50 424 -28 421Q-16 418 -16 408Z"), kPink);
  brush.inked(svg("M-49 438H18V449H-47Q-52 444 -49 438Z"), juce::Colours::white);
  brush.stroke(svg("M-27 422L-20 431M-17 416L-10 425"), juce::Colours::white, 4);
}

void drawGlove(Brush& brush, float x, float y, float degrees) {
  const juce::Graphics::ScopedSaveState saved(brush.g);
  brush.g.addTransform(juce::AffineTransform::rotation(juce::degreesToRadians(degrees)).translated(x, y));
  brush.inked(svg("M-13 9C-24 4 -23 -7 -13 -8C-17 -24 -4 -26 -2 -14C1 -29 14 -26 12 -12C22 -18 27 -6 17 1C16 14 0 19 -13 9Z"), juce::Colours::white);
  brush.stroke(svg("M-12 12Q1 20 14 10"), kInk, 5);
}

void drawLeaf(Brush& brush, float x, float y, float degrees, float scale, Colour colour) {
  struct Leaflet { float degrees; float length; };
  constexpr Leaflet leaflets[]{{-112, 42}, {112, 42}, {-74, 66}, {74, 66}, {-37, 84}, {37, 84}, {0, 98}};
  const juce::Graphics::ScopedSaveState saved(brush.g);
  brush.g.addTransform(juce::AffineTransform::scale(scale).rotated(juce::degreesToRadians(degrees)).translated(x, y));
  brush.stroke(svg("M0 0V-34"), kInk, 9);
  brush.g.addTransform(juce::AffineTransform::translation(0, -34));
  for (const auto& leaflet : leaflets) {
    const juce::Graphics::ScopedSaveState rotated(brush.g);
    brush.g.addTransform(juce::AffineTransform::rotation(juce::degreesToRadians(leaflet.degrees)));
    const float l = leaflet.length;
    Path path;
    path.startNewSubPath(0, 0);
    path.cubicTo(-7, -l * 0.2f, -17, -l * 0.35f, -13, -l * 0.55f);
    path.lineTo(-15, -l * 0.62f);
    path.lineTo(-8, -l * 0.76f);
    path.lineTo(0, -l);
    path.lineTo(8, -l * 0.76f);
    path.lineTo(15, -l * 0.62f);
    path.lineTo(13, -l * 0.55f);
    path.cubicTo(17, -l * 0.35f, 7, -l * 0.2f, 0, 0);
    path.closeSubPath();
    brush.inked(path, colour);
    Path vein;
    vein.startNewSubPath(0, -8);
    vein.lineTo(0, -l * 0.75f);
    brush.stroke(vein, juce::Colours::white.withAlpha(0.5f), 3);
  }
}

void drawEye(Brush& brush, float x, const CharacterPose& pose) {
  const auto outline = ellipse(x, 250, 25, 25);
  {
    const juce::Graphics::ScopedSaveState saved(brush.g);
    brush.g.reduceClipRegion(outline);
    brush.fill(outline, pose.sclera);
    const float y = 254 + pose.high * 2;
    brush.fill(ellipse(x + 3, y, 10 + pose.high * 2, 10 + pose.high * 2), Colour(0xff7a2a62));
    brush.fill(ellipse(x + 3, y, 5, 5), kInk);
    brush.fill(ellipse(x, 250, 2.5f, 2.5f), juce::Colours::white);
    Path lid;
    lid.addRectangle(x - 27, 221, 54, 3 + pose.eyelid * 50);
    brush.inked(lid, Colour(0xffa9d3df), 4);
  }
  brush.stroke(outline, kInk, 5);
  if (pose.eyelid > 0.97f) brush.stroke(svg("M" + number(x - 16) + "256Q" + number(x) + "268 " + number(x + 16) + "256"), kInk, 5);
}

void drawMouth(Brush& brush, float open) {
  const auto mouth = svg("M116 294Q160 310 206 292Q202 " + number(302 + open * 38) + "160 " + number(308 + open * 42) + "Q120 " + number(304 + open * 36) + "116 294Z");
  brush.fill(mouth, Colour(0xff7d1838));
  {
    const juce::Graphics::ScopedSaveState saved(brush.g);
    brush.g.reduceClipRegion(mouth);
    brush.fill(svg("M110 288H210V" + number(298 + open * 10) + "Q160 " + number(312 + open * 10) + "110 " + number(300 + open * 10) + "Z"), juce::Colours::white);
    brush.fill(ellipse(166, 318 + open * 32, 28, 4 + open * 15), Colour(0xffff6f8f));
  }
  brush.stroke(mouth, kInk, 5);
}

void drawSmoke(Brush& brush, const CharacterPose& pose, float t, float motion) {
  if (pose.smoke <= 0) return;
  constexpr int count = 7;
  for (int i = 0; i < count; ++i) {
    const float progress = std::fmod(t * 0.16f + static_cast<float>(i) / count, 1.0f);
    const float x = 152 + std::sin(progress * 7 + static_cast<float>(i)) * (8 + progress * 44);
    const float y = 28 - progress * (44 + pose.high * 70);
    const float radius = (9 + progress * 27) * (0.55f + pose.high * 0.45f) * mixed(0.6f, 1.0f, motion);
    const float alpha = juce::jmin(1.0f, (1 - progress) * 2.2f) * juce::jmin(1.0f, pose.smoke * 4) * mixed(0.75f, 1.0f, motion);
    const auto puff = ellipse(x, y, radius, radius);
    brush.fill(puff, kSmoke.withAlpha(alpha));
    brush.stroke(puff, kInk.withAlpha(alpha), 3);
  }
}

void drawGlassContents(Brush& brush, const Path& body, const CharacterPose& pose, float t, float motion) {
  const juce::Graphics::ScopedSaveState saved(brush.g);
  brush.g.reduceClipRegion(body);
  const float level = pose.waterLevel;
  const float wave = std::sin(t * 2) * (2 + pose.high * 4) * motion;
  const auto surface = "M60 " + number(level) + "Q110 " + number(level - 6 - wave) + "160 " + number(level) + "Q210 " + number(level + 6 + wave) + "262 " + number(level);
  brush.fill(svg(surface + "V370H60Z"), pose.water);
  brush.stroke(svg(surface), juce::Colours::white.withAlpha(0.6f), 5);
  for (int i = 0; i < 9; ++i) {
    const float progress = std::fmod(t * (0.12f + pose.awake * 0.2f + pose.high * 0.3f) + static_cast<float>(i) * 0.37f, 1.0f);
    const float radius = static_cast<float>(3 + i % 3 * 2);
    brush.fill(ellipse(static_cast<float>(92 + (i * 47) % 138), 350 - progress * (350 - level), radius, radius),
               juce::Colours::white.withAlpha(pose.awake * 0.6f * motion));
  }
  if (pose.smoke > 0) {
    Path tube;
    tube.addRectangle(130, 48, 60, 170);
    brush.fill(tube, kSmoke.withAlpha(pose.smoke * 0.8f));
  }
  brush.stroke(svg("M146 60V186"), juce::Colours::white, 8);
  brush.stroke(svg("M88 262Q92 232 114 218"), juce::Colours::white, 8);
  brush.stroke(svg("M134 104H148M134 122H148M186 104H172M186 122H172"), kInk, 4);
}

void drawBowl(Brush& brush, const CharacterPose& pose, float t) {
  brush.stroke(svg("M92 246L40 196"), kInk, 19);
  brush.stroke(svg("M92 246L40 196"), Colour(0xffc78a4b), 10);
  brush.inked(svg("M16 186L46 170L52 192L36 208Z"), Colour(0xff8c4a2f));
  auto ember = ellipse(31, 177, 16, 6);
  ember.applyTransform(juce::AffineTransform::rotation(juce::degreesToRadians(-28.0f), 31, 177));
  const auto lit = Colour(0xffff9b3d).interpolatedWith(Colour(0xffff3d2e), 0.5f + 0.5f * std::sin(t * 5));
  brush.inked(ember, Colour(0xff4f7a35).interpolatedWith(lit, juce::jmin(1.0f, pose.high * 10)), 4);
}

}

CharacterPose poseFor(float color) {
  const float awake = juce::jlimit(0.0f, 1.0f, color / 100.0f);
  const float high = juce::jlimit(0.0f, 1.0f, (color - 100.0f) / 100.0f);
  constexpr float waking = 0.12f;
  const float openLid = juce::jmax(0.16f, 0.62f - juce::jmax(awake, waking) * 0.46f) + high * 0.36f;
  const Colour green{0xff6cc24a};
  const Colour yellow{0xffffc93c};
  const auto water = high > 0.5f  ? yellow.interpolatedWith(Colour(0xffff5c98), high * 2 - 1)
                     : high > 0.0f ? green.interpolatedWith(yellow, high * 2)
                                   : Colour(0xffb9a5b8).interpolatedWith(green, awake);
  return {awake,
          high,
          0.04f + awake * 0.42f + high * 0.54f,
          mixed(1.0f, openLid, juce::jmin(1.0f, awake / waking)),
          322 - awake * 78 - high * 34,
          0.5f + awake * 0.34f + high * 0.2f,
          high,
          water,
          Colour(0xff9a9a78).interpolatedWith(Colour(0xff45b03c), awake),
          juce::Colours::white.interpolatedWith(Colour(0xffff9aa5), high)};
}

Character::Character() : pose_(poseFor(100)) { setInterceptsMouseClicks(false, false); }

void Character::update(float color, float energy, double seconds, bool active) {
  pose_ = poseFor(color);
  energy_ = energy;
  active_ = active;
  if (active) motion_ += seconds * mixed(kSmallestMotion, 1.0f, energy);
  repaint();
}

void Character::paint(juce::Graphics& g) {
  const auto area = getLocalBounds().toFloat();
  Path frame;
  frame.addRoundedRectangle(area, 12.0f);
  g.reduceClipRegion(frame);
  Brush brush(g, active_);
  g.fillAll(brush.tone(theme::stage));
  const float fit = juce::jmin(area.getWidth() / 392.0f, area.getHeight() / 536.0f);
  g.addTransform(juce::AffineTransform::translation(14, 70).scaled(fit).translated((area.getWidth() - 392 * fit) / 2, (area.getHeight() - 536 * fit) / 2));

  const auto t = static_cast<float>(motion_);
  const float m = pose_.awake;
  const float x = pose_.high;
  const float motion = active_ ? mixed(kSmallestMotion, 1.0f, energy_) : 0.0f;
  const float handY = 344 - m * 92 - x * 34 + std::sin(t * 2.4f) * 3 * m * motion;
  const float handX = 300 + m * 10;
  const float restY = 356 - m * 70;
  const auto body = svg("M134 48V195C90 208 70 240 70 276C70 326 108 358 160 358C212 358 250 326 250 276C250 240 230 208 186 195V48Z");

  brush.fill(ellipse(164, 451, 112, 9), kInk.withAlpha(0.2f));
  brush.limb(svg("M140 366L132 412"));
  brush.limb(svg("M184 366L194 412"));
  drawShoe(brush, 132, 1);
  drawShoe(brush, 194, -1);

  g.addTransform(juce::AffineTransform::rotation(juce::degreesToRadians(-5 + std::sin(t * 2.4f) * x * 4 * motion), 162, 400));
  drawSmoke(brush, pose_, t, motion);
  brush.limb(svg("M82 312Q34 " + number(318 + m * 14) + "22 " + number(restY)));
  drawBowl(brush, pose_, t);
  brush.fill(body, kGlass);
  drawGlassContents(brush, body, pose_, t, motion);
  brush.stroke(body, kInk, 5);
  brush.inked(roundedBox(120, 32, 80, 18, 9), kGlass);
  brush.inked(roundedBox(108, 352, 104, 18, 9), kGlass);
  const auto blush = kPink.withAlpha(0.15f + m * 0.35f + x * 0.4f);
  brush.fill(ellipse(96, 286, 14, 9), blush);
  brush.fill(ellipse(226, 284, 14, 9), blush);
  drawEye(brush, 132, pose_);
  drawEye(brush, 190, pose_);
  brush.stroke(svg("M108 " + number(220 - m * 6) + "Q126 " + number(206 - m * 12) + "146 " + number(218 - m * 5) + "M176 " + number(218 - m * 5) + "Q196 " +
                   number(206 - m * 12) + "214 " + number(221 - m * 6)),
               Colour(0xff5c2a16), 9);
  drawMouth(brush, pose_.mouthOpen);
  brush.limb(svg("M242 310Q282 " + number(334 - m * 6) + number(handX) + number(handY)));
  drawLeaf(brush, handX, handY - 6, 118 - m * 106 + std::sin(t * 2) * 4 * m * motion, pose_.leafScale, pose_.leaf);
  drawGlove(brush, handX, handY, -10);
  drawGlove(brush, 22, restY, -30 + m * 20);
}

}
