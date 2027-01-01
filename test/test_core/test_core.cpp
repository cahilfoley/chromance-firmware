// Host-side tests for the portable core. Run with: pio test -e native

#include <cstring>
#include <unity.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "chromance/animations/clock.h"
#include "chromance/animations/cube_zip.h"
#include "chromance/animations/new_year_countdown.h"
#include "chromance/animations/snake.h"
#include "chromance/apa102.h"
#include "chromance/daylight.h"
#include "chromance/drawing.h"
#include "chromance/cubes.h"
#include "chromance/listener.h"
#include "chromance/pulses.h"
#include "chromance/renderer.h"
#include "chromance/strip_graph.h"
#include "chromance/theme.h"

using namespace chromance;

void setUp() {}
void tearDown() {}

namespace {

float distance(Point a, Point b) { return std::hypot(a.x - b.x, a.y - b.y); }

bool isDark(const Renderer& renderer) {
  return std::all_of(renderer.pixels().begin(), renderer.pixels().end(), [](Light p) { return p == Light{}; });
}

float totalLight(const Frame& frame) {
  float sum = 0.0f;
  for (int i = 0; i < kLedCount; i++) sum += frame[i].r + frame[i].g + frame[i].b;
  return sum;
}

void run(Renderer& renderer, const Scene& scene, float seconds, float fps = 100.0f) {
  const int frames = static_cast<int>(seconds * fps);
  for (int i = 0; i < frames; i++) renderer.render(scene, 1.0f / fps);
}

Scene sceneFor(AnimationId id) {
  Scene scene;
  scene.animation = id;
  scene.brightness = 255;
  return scene;
}

}  // namespace

// ---------------------------------------------------------------- layout

void test_strips_are_unit_length_and_nodes_agree() {
  const Layout layout;
  for (int i = 0; i < kStripCount; i++) {
    const Strip& strip = layout.strips[i];
    const Node& top = layout.nodes[strip.topNode];
    const Node& bottom = layout.nodes[strip.bottomNode];
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 1.0f, distance(top.position, bottom.position));
    TEST_ASSERT_TRUE(top.position.y < bottom.position.y);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 1.88f / 16.76f, distance(top.position, layout.leds[strip.ledFromTop(0)].position));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 1.88f / 16.76f,
                             distance(bottom.position, layout.leds[strip.ledFromTop(13)].position));
  }
}

void test_directions_match_geometry() {
  // The original tables disagreed with each other here: directions were mirrored relative to columns.
  const Layout layout;
  int links = 0;
  for (int n = 0; n < kNodeCount; n++) {
    const Node& node = layout.nodes[n];
    for (int d = 0; d < kDirectionCount; d++) {
      const auto direction = static_cast<Direction>(d);
      if (!node.has(direction)) continue;
      links++;
      const Strip& strip = layout.strips[node.strip(direction)];
      const Node& far = layout.nodes[strip.topNode == n ? strip.bottomNode : strip.topNode];
      const float turns = static_cast<float>(d) / 6.0f;
      TEST_ASSERT_FLOAT_WITHIN(1e-3f, std::sin(2 * kPi * turns), far.position.x - node.position.x);
      TEST_ASSERT_FLOAT_WITHIN(1e-3f, -std::cos(2 * kPi * turns), far.position.y - node.position.y);
    }
  }
  TEST_ASSERT_EQUAL(2 * kStripCount, links);
}

void test_every_led_has_its_own_place() {
  const Layout layout;
  std::set<int> used;
  for (const Strip& strip : layout.strips) {
    for (int i = 0; i < kLedsPerStrip; i++) used.insert(strip.ledFromTop(i));
  }
  TEST_ASSERT_EQUAL(kLedCount, used.size());
  TEST_ASSERT_EQUAL(0, *used.begin());
  TEST_ASSERT_EQUAL(kLedCount - 1, *used.rbegin());
}

void test_known_wiring() {
  const Layout layout;
  TEST_ASSERT_EQUAL(350, layout.strips[0].ledFromTop(0));  // channel 2, third segment, data flowing down
  TEST_ASSERT_EQUAL(363, layout.strips[0].ledFromTop(13));
  TEST_ASSERT_EQUAL(349, layout.strips[1].ledFromTop(0));  // channel 2, second segment, data flowing up
  TEST_ASSERT_EQUAL(0, layout.strips[39].ledFromTop(13));  // very first LED is at the bottom of the wall
}

void test_cube_corners() {
  const Layout layout;
  const std::set<int> expected = {7, 8, 9, 11, 12, 17, 18, 20};  // the original list was missing 20
  const std::set<int> actual(layout.cubeCorners.begin(), layout.cubeCorners.begin() + layout.cubeCornerCount);
  TEST_ASSERT_TRUE(expected == actual);
}

void test_hub_is_the_centre() {
  const Layout layout;
  TEST_ASSERT_EQUAL(6, layout.nodes[kHubNode].degree);
  TEST_ASSERT_FLOAT_WITHIN(1e-3f, 5.196f, layout.width);
  TEST_ASSERT_FLOAT_WITHIN(1e-3f, 4.0f, layout.height);
  Point sum;
  for (const Led& led : layout.leds) sum = {sum.x + led.position.x, sum.y + led.position.y};
  TEST_ASSERT_FLOAT_WITHIN(1e-2f, 0.0f, sum.x / kLedCount);
}

// ---------------------------------------------------------------- maths and colour

void test_fast_sine() {
  for (float t = -3.0f; t < 3.0f; t += 0.01f) TEST_ASSERT_FLOAT_WITHIN(0.0015f, std::sin(2 * kPi * t), sinTurns(t));
}

void test_rainbow_wraps_smoothly() {
  for (float h = -1.0f; h < 2.0f; h += 0.001f) {
    const Color a = rainbow(h);
    const Color b = rainbow(h + 0.001f);
    TEST_ASSERT_TRUE(std::fabs(a.r - b.r) + std::fabs(a.g - b.g) + std::fabs(a.b - b.b) < 0.02f);
  }
}

// ---------------------------------------------------------------- pulses

void test_pulse_leaves_same_light_at_any_frame_rate() {
  const Layout layout;
  float light[2] = {};
  const float rates[2] = {30.0f, 400.0f};
  for (int i = 0; i < 2; i++) {
    Random random(1);
    Stage stage{layout, random};
    const auto frame = std::make_unique<Frame>();
    PulseField pulses;
    PulseStyle style;
    style.color = Color(0.2f, 0.0f, 0.0f);  // dim enough not to saturate
    style.steering = Steering::SharpLeft;
    pulses.launch(layout, kHubNode, Direction::Up, style);
    for (int f = 0; f <= static_cast<int>(style.seconds * rates[i]); f++) pulses.advance(stage, *frame, 1.0f / rates[i]);
    TEST_ASSERT_EQUAL(0, pulses.activeCount());
    light[i] = totalLight(*frame);
  }
  TEST_ASSERT_FLOAT_WITHIN(light[1] * 0.05f, light[1], light[0]);
}

void test_sharp_pulse_traces_one_face() {
  // Four strips of travel, always turning the same way, must light exactly the four sides of one rhombus.
  const Layout layout;
  for (int c = 0; c < layout.cubeCornerCount; c++) {
    for (const Steering steering : {Steering::SharpLeft, Steering::SharpRight}) {
      for (int d = 0; d < kDirectionCount; d++) {
        Random random(1);
        Stage stage{layout, random};
        const auto frame = std::make_unique<Frame>();
        PulseField pulses;
        PulseStyle style;
        style.color = palette::kWhite;
        style.steering = steering;
        if (!pulses.launch(layout, layout.cubeCorners[c], static_cast<Direction>(d), style)) continue;
        for (int f = 0; f < 250; f++) pulses.advance(stage, *frame, 0.01f);
        int lit = 0;
        for (const Strip& strip : layout.strips) lit += (*frame)[strip.ledFromTop(7)].r > 0.0f;
        TEST_ASSERT_EQUAL(4, lit);
      }
    }
  }
}

void test_pulse_tip_overlaps_leds() {
  // With one LED brightening at a time, pulses hopped from LED to LED on the wall instead of gliding.
  const Layout layout;
  Random random(1);
  Stage stage{layout, random};
  const auto before = std::make_unique<Frame>();
  const auto after = std::make_unique<Frame>();
  PulseField pulses;
  PulseStyle style;
  style.color = Color(0.9f, 0.0f, 0.0f);
  style.steering = Steering::SharpLeft;
  pulses.launch(layout, kHubNode, Direction::Up, style);
  for (int f = 0; f < 800; f++) {  // 1.6 of its 2 seconds, across several nodes
    pulses.advance(stage, *after, 0.002f);
    int rising = 0;
    for (int i = 0; i < kLedCount; i++) rising += (*after)[i].r > (*before)[i].r;
    if (f > 50) TEST_ASSERT_GREATER_OR_EQUAL(2, rising);
    *before = *after;
  }
}

void test_soft_front_fills_leds_completely() {
  // However the front moves and however its softness changes, LEDs it has fully passed end up at exactly the full colour.
  const Layout layout;
  const auto frame = std::make_unique<Frame>();
  SoftFront front = {0.0f, 7.0f};
  while (front.position < 20.0f) {
    const SoftFront next = {front.position + 0.13f, std::max(2.5f, front.softness - 0.04f)};
    paintSoftSpan(*frame, layout.strips[0], layout.strips[0].topNode, front, next, Color(0.8f, 0.0f, 0.0f));
    front = next;
  }
  for (int i = 0; i < kLedsPerStrip; i++) TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.8f, (*frame)[layout.strips[0].ledFromTop(i)].r);
}

void test_candy_cane_bursts_mix_all_colours() {
  const Layout layout;
  for (uint32_t seed = 1; seed <= 20; seed++) {
    Random random(seed);
    Stage stage{layout, random};
    const auto frame = std::make_unique<Frame>();
    WanderingPulses pulses(kCandyCanePulses);
    pulses.start(stage);
    for (int f = 0; f < 50; f++) pulses.render(stage, *frame, 0.002f);  // the first burst, before any paths can cross
    bool red = false, green = false, white = false;
    for (int i = 0; i < kLedCount; i++) {
      const Color& c = (*frame)[i];
      if (c.r > 0.3f && c.g < 0.01f) red = true;
      if (c.g > 0.3f && c.r < 0.01f) green = true;
      if (c.b > 0.3f) white = true;
    }
    TEST_ASSERT_TRUE(red && green && white);
  }
}

void test_pulse_field_survives_overload() {
  const Layout layout;
  Random random(3);
  Stage stage{layout, random};
  const auto frame = std::make_unique<Frame>();
  PulseField pulses;
  PulseStyle style;
  style.strips = 60.0f;
  for (int i = 0; i < 50; i++) pulses.burst(layout, i % kNodeCount, style);
  for (int i = 0; i < 100; i++) pulses.advance(stage, *frame, 0.05f);
  TEST_ASSERT_EQUAL(0, pulses.activeCount());
}

// ---------------------------------------------------------------- renderer

/// Live Draw stays dark until someone draws.
void scribble(Renderer& renderer) {
  DrawCommand command;
  command.type = DrawCommand::Type::Paint;
  command.stroke = {{-1.0f, 0.0f}, {1.0f, 0.0f}, palette::kRed, 0.3f};
  renderer.draw(command);
}

void test_every_animation_draws() {
  for (int id = 0; id < kAnimationCount; id++) {
    const auto renderer = std::make_unique<Renderer>(42);
    scribble(*renderer);
    bool lit = false;
    for (int i = 0; i < 1500 && !lit; i++) {
      renderer->render(sceneFor(static_cast<AnimationId>(id)), 0.01f);
      lit = !isDark(*renderer);
    }
    TEST_ASSERT_TRUE_MESSAGE(lit, kAnimationNames[id]);
  }
}

void test_moving_edges_are_soft() {
  // No LED may jump by more than a tenth of its full light within one frame. Snowflake's rings used to appear at once.
  std::vector<AnimationId> ids = {AnimationId::Snowflake, AnimationId::CandyStripes, AnimationId::GoldenWattle,
                                  AnimationId::UnionJack, AnimationId::AustralianFlag, AnimationId::CubeStack,
                                  AnimationId::CubeSwing, AnimationId::CubeZip, AnimationId::PumpkinHead,
                                  AnimationId::ChristmasCubeZip, AnimationId::CubeThread, AnimationId::Murmuration, AnimationId::Kangaroo,
                                  AnimationId::Snowfall};
  for (const AnimationId id : kCandidates) {
    // In a game things vanish when they are eaten, and glitter flares up at once.
    if (id != AnimationId::DotMuncher && id != AnimationId::SoundRipples) ids.push_back(id);
  }
  for (const AnimationId id : ids) {
    const auto renderer = std::make_unique<Renderer>(42);
    auto last = renderer->pixels();
    int biggest = 0;
    for (int f = 0; f < 6000; f++) {
      renderer->render(sceneFor(id), 0.002f);
      for (int i = 0; i < kLedCount; i++) biggest = std::max(biggest, renderer->pixels()[i].r - last[i].r);
      last = renderer->pixels();
    }
    TEST_ASSERT_LESS_THAN_MESSAGE(6554, biggest, animationName(id));
  }
}

void test_waves_stay_lit_when_left_on() {
  // These used to go black for good after 30 seconds when chosen by hand.
  for (const AnimationId id : {AnimationId::RainbowWave, AnimationId::FestiveWave, AnimationId::FlatRainbow}) {
    const auto renderer = std::make_unique<Renderer>(42);
    run(*renderer, sceneFor(id), 120.0f, 20.0f);
    TEST_ASSERT_FALSE_MESSAGE(isDark(*renderer), animationName(id));
  }
}

void test_power_off_and_on_restores_reading_mode() {
  // Reading Mode used to stay black after being switched off and on.
  const auto renderer = std::make_unique<Renderer>(42);
  Scene scene = sceneFor(AnimationId::ReadingMode);
  run(*renderer, scene, 2.0f);
  TEST_ASSERT_FALSE(isDark(*renderer));
  scene.enabled = false;
  run(*renderer, scene, 2.0f);
  TEST_ASSERT_TRUE(isDark(*renderer));
  TEST_ASSERT_FALSE(renderer->render(scene, 0.01f));
  scene.enabled = true;
  run(*renderer, scene, 2.0f);
  TEST_ASSERT_FALSE(isDark(*renderer));
}

void test_still_picture_is_not_resent() {
  const auto renderer = std::make_unique<Renderer>(42);
  Scene scene = sceneFor(AnimationId::ReadingMode);
  run(*renderer, scene, 3.0f);
  TEST_ASSERT_FALSE(renderer->render(scene, 0.01f));
  scene.brightness = 100;
  TEST_ASSERT_TRUE(renderer->render(scene, 0.01f));
}

void test_change_passes_through_black() {
  const auto renderer = std::make_unique<Renderer>(42);
  run(*renderer, sceneFor(AnimationId::ReadingMode), 2.0f);
  bool wasDark = false;
  for (int i = 0; i < 100; i++) {
    renderer->render(sceneFor(AnimationId::FlatRainbow), 0.01f);
    wasDark |= isDark(*renderer);
  }
  TEST_ASSERT_TRUE(wasDark);
}

// ---------------------------------------------------------------- LED data

namespace {

/// What an APA102 does with its 32 bits.
Light decode(uint32_t word) {
  TEST_ASSERT_EQUAL_HEX32(0xE0000000u, word & 0xE0000000u);
  const float level = static_cast<float>(word >> 24 & 31) / 31.0f / 255.0f * 65535.0f;
  const auto channel = [&](int shift) { return static_cast<uint16_t>(static_cast<float>(word >> shift & 255) * level + 0.5f); };
  return {channel(0), channel(8), channel(16)};
}

}  // namespace

void test_led_encoding_is_accurate_at_every_level() {
  uint16_t previous = 0;
  for (int light = 0; light <= 65535; light++) {
    const auto v = static_cast<uint16_t>(light);
    const Light shown = decode(apa102::encode({v, static_cast<uint16_t>(v / 2), 0}));
    TEST_ASSERT_INT_WITHIN(5 + light / 200, light, shown.r);
    TEST_ASSERT_INT_WITHIN(5 + light / 200, light / 2, shown.g);
    TEST_ASSERT_EQUAL(0, shown.b);
    TEST_ASSERT_TRUE(shown.r + 1 + light / 200 >= previous);  // changing level may round down by half a step
    previous = shown.r;
  }
  TEST_ASSERT_EQUAL_HEX32(0xFFFFFFFFu, apa102::encode({65535, 65535, 65535}));
  TEST_ASSERT_EQUAL_HEX32(0xFF0000FFu, apa102::encode({65535, 0, 0}));  // level, blue, green, red
}

void test_four_chains_are_interleaved() {
  Random random(7);
  std::array<Light, kLedCount> pixels;
  for (Light& p : pixels) {
    p = {static_cast<uint16_t>(random.next()), static_cast<uint16_t>(random.next()), static_cast<uint16_t>(random.next())};
  }
  static apa102::Buffer buffer;
  apa102::encodeFrame(pixels, buffer);

  for (int channel = 0; channel < kChannelCount; channel++) {
    // Follow one data line: it carries bit `channel` of each half byte, upper half first.
    const auto word = [&](int index) {
      uint32_t bits = 0;
      for (int i = 0; i < 32; i++) {
        const uint8_t byte = buffer[index * 16 + i / 2];
        bits = bits << 1 | ((i % 2 == 0 ? byte >> 4 : byte) >> channel & 1);
      }
      return bits;
    };
    TEST_ASSERT_EQUAL_HEX32(0, word(0));
    for (int i = 0; i < apa102::kWordsPerChannel - 1; i++) {
      const uint32_t expected = i < kChannelLengths[channel] ? apa102::encode(pixels[channelOffset(channel) + i]) : 0;
      TEST_ASSERT_EQUAL_HEX32(expected, word(1 + i));
    }
  }
}

void test_current_limit() {
  std::array<Light, kLedCount> pixels;
  pixels.fill({65535, 65535, 65535});
  apa102::limitCurrent(pixels, 40000);
  TEST_ASSERT_EQUAL(65535, pixels[0].r);
  apa102::limitCurrent(pixels, 3360);  // a tenth of what they would draw
  TEST_ASSERT_INT_WITHIN(5, 6553, pixels[559].b);
}

// ---------------------------------------------------------------- show logic

void test_scene_survives_packing() {
  Scene scene = sceneFor(AnimationId::FestiveWave);
  scene.brightness = 201;
  scene.revision = 250;
  scene.enabled = false;
  const Scene copy = Scene::unpack(scene.pack());
  TEST_ASSERT_TRUE(copy.animation == scene.animation);
  TEST_ASSERT_EQUAL(201, copy.brightness);
  TEST_ASSERT_EQUAL(250, copy.revision);
  TEST_ASSERT_FALSE(copy.enabled);
}

void test_cycle_follows_playlist_across_clock_wrap() {
  const uint32_t start = 0xFFFFFFFFu - 40000u;
  Show show(255, start);
  for (uint32_t i = 0; i < 20; i++) {
    const uint32_t now = start + i * Show::kCycleMillis;
    show.tick(now);
    TEST_ASSERT_TRUE(show.scene().animation == kEverydayPlaylist[i % std::size(kEverydayPlaylist)]);
    show.tick(now + Show::kCycleMillis - 1);
    TEST_ASSERT_TRUE(show.scene().animation == kEverydayPlaylist[i % std::size(kEverydayPlaylist)]);
  }
}

void test_choosing_stops_the_cycle_and_restarts() {
  Show show(255);
  show.choose(AnimationId::RainbowWave, 0);
  const uint8_t revision = show.scene().revision;
  show.tick(10 * Show::kCycleMillis);
  TEST_ASSERT_TRUE(show.scene().animation == AnimationId::RainbowWave);
  TEST_ASSERT_FALSE(show.autoCycle());
  show.choose(AnimationId::RainbowWave, 0);
  TEST_ASSERT_TRUE(show.scene().revision != revision);
}

void test_solid_cubes_cover_the_wall() {
  const Layout layout;
  const SolidCubeWall wall(layout);
  std::array<int, SolidCubeWall::kCubeCount> inner{};
  std::array<int, SolidCubeWall::kCubeCount> outline{};
  int shared = 0;
  for (const auto& sides : wall.sides) {
    TEST_ASSERT_TRUE(sides[0].cube != SolidCubeWall::kNoCube);
    shared += sides[1].cube != SolidCubeWall::kNoCube;
    for (const auto& side : sides) {
      if (side.cube == SolidCubeWall::kNoCube) continue;
      (side.inner ? inner : outline)[side.cube]++;
      TEST_ASSERT_FLOAT_WITHIN(1e-4f, side.inner ? 0.0f : 1.0f / 6.0f, std::fabs(side.bearingChange));
    }
  }
  TEST_ASSERT_EQUAL(7, shared);
  TEST_ASSERT_EQUAL(2, outline[0]);  // the unfinished one at the bottom
  for (int c = 1; c < SolidCubeWall::kCubeCount; c++) {
    TEST_ASSERT_EQUAL(3, inner[c]);
    TEST_ASSERT_EQUAL(6, outline[c]);
  }
}

void test_cube_zip_visits_every_cube_evenly() {
  const Layout layout;
  Random random(11);
  Stage stage{layout, random};
  CubeZip zip(kRainbowTour);
  Frame frame;
  zip.start(stage);
  std::vector<int> visits{zip.target()};
  while (visits.size() < 1000) {
    zip.render(stage, frame, 0.02f);
    if (zip.target() != visits.back()) visits.push_back(zip.target());
  }
  std::array<int, kNodeCount> count{};
  for (size_t i = 0; i < visits.size(); i++) {
    count[visits[i]]++;
    for (size_t back = 1; back <= std::min<size_t>(i, 3); back++) TEST_ASSERT_TRUE(visits[i] != visits[i - back]);
  }
  for (int c = 0; c < layout.cubeCornerCount; c++) {
    TEST_ASSERT_GREATER_THAN(70, count[layout.cubeCorners[c]]);  // an equal share would be 125
    TEST_ASSERT_LESS_THAN(190, count[layout.cubeCorners[c]]);
  }
}

void test_particles_settle_into_a_shape() {
  // Once settled, only the strips of the shape are lit.
  const auto renderer = std::make_unique<Renderer>(5);
  for (int visit = 0; visit < 8; visit++) {
    run(*renderer, sceneFor(AnimationId::Murmuration), visit == 0 ? 5.2f : 5.8f, 200.0f);
    int lit = 0;
    for (const Strip& strip : renderer->layout().strips) {
      const Light& middle = renderer->pixels()[strip.ledFromTop(6)];
      const Light& next = renderer->pixels()[strip.ledFromTop(7)];
      if (middle.r + middle.g + middle.b + next.r + next.g + next.b > 2000) lit++;
    }
    TEST_ASSERT_TRUE(lit == 9 || lit == 12 || lit == 16);
  }
}

void test_fast_square_root() {
  for (float v = 1e-6f; v < 100.0f; v *= 1.07f) TEST_ASSERT_FLOAT_WITHIN(2e-5f * std::sqrt(v), std::sqrt(v), fastSqrt(v));
  TEST_ASSERT_EQUAL_FLOAT(0.0f, fastSqrt(0.0f));
}

void test_animations_are_found_by_exact_name() {
  for (int i = 0; i < kAnimationCount; i++) {
    TEST_ASSERT_EQUAL(i, static_cast<int>(findAnimation(kAnimationNames[i], std::strlen(kAnimationNames[i]))));
  }
  TEST_ASSERT_TRUE(findAnimation("Rain", 4) == AnimationId::Rain);  // not Rainbow Wave
  TEST_ASSERT_TRUE(findAnimation("Rai", 3) == AnimationId::Count);
  TEST_ASSERT_TRUE(findAnimation("", 0) == AnimationId::Count);
}

void test_seasons_start_and_end_on_the_right_days() {
  TEST_ASSERT_TRUE(seasonOn(11, 30) == Season::Everyday);
  TEST_ASSERT_TRUE(seasonOn(12, 1) == Season::Christmas);
  TEST_ASSERT_TRUE(seasonOn(12, 30) == Season::Christmas);
  TEST_ASSERT_TRUE(seasonOn(12, 31) == Season::NewYear);
  TEST_ASSERT_TRUE(seasonOn(1, 1) == Season::NewYear);
  TEST_ASSERT_TRUE(seasonOn(1, 2) == Season::Everyday);
  TEST_ASSERT_TRUE(seasonOn(1, 23) == Season::Everyday);
  TEST_ASSERT_TRUE(seasonOn(1, 24) == Season::AustraliaDay);
  TEST_ASSERT_TRUE(seasonOn(1, 28) == Season::AustraliaDay);
  TEST_ASSERT_TRUE(seasonOn(1, 29) == Season::Everyday);
  TEST_ASSERT_TRUE(seasonOn(2, 26) == Season::Everyday);
  TEST_ASSERT_TRUE(seasonOn(10, 24) == Season::Everyday);
  TEST_ASSERT_TRUE(seasonOn(10, 25) == Season::Halloween);
  TEST_ASSERT_TRUE(seasonOn(10, 31) == Season::Halloween);
  TEST_ASSERT_TRUE(seasonOn(11, 1) == Season::Everyday);
}

void test_season_picks_the_playlist() {
  Show show(255);
  show.setSeason(Season::AustraliaDay, 0);
  for (const AnimationId id : kAustraliaPlaylist) {
    TEST_ASSERT_TRUE(show.scene().animation == id);
    show.tick(show.scene().revision * Show::kCycleMillis * 2);
  }
  show.setSeason(Season::Christmas, 0);
  TEST_ASSERT_TRUE(show.scene().animation == kChristmasPlaylist[0]);
  show.choose(AnimationId::ReadingMode, 0);
  show.setSeason(Season::Everyday, 0);  // must not override a manual choice
  TEST_ASSERT_TRUE(show.scene().animation == AnimationId::ReadingMode);
}

void test_button_skips_the_test_pattern_and_drawing() {
  Show show(255);
  std::set<AnimationId> seen;
  for (int i = 0; i < kAnimationCount; i++) {
    show.chooseNext(0);
    seen.insert(show.scene().animation);
  }
  TEST_ASSERT_EQUAL(kAnimationCount - 2, seen.size());
  TEST_ASSERT_EQUAL(0, seen.count(AnimationId::LayoutTest));
  TEST_ASSERT_EQUAL(0, seen.count(AnimationId::LiveDraw));
}

void test_drawing_takes_over_and_gives_back() {
  Show show(255);
  const AnimationId before = show.scene().animation;
  show.draw(1000);
  TEST_ASSERT_TRUE(show.scene().animation == AnimationId::LiveDraw);
  // The cycle waits for as long as people keep drawing.
  const uint8_t revision = show.scene().revision;
  for (uint32_t now = 1000; now < 500000; now += 10000) {
    show.draw(now);
    show.tick(now);
  }
  TEST_ASSERT_EQUAL(revision, show.scene().revision);
  show.setSeason(Season::Christmas, 491000);
  TEST_ASSERT_TRUE(show.scene().animation == AnimationId::LiveDraw);
  show.setSeason(Season::Everyday, 491000);
  show.tick(491000 + Show::kDrawingMillis);
  TEST_ASSERT_TRUE(show.scene().animation == before);

  // Something chosen by hand comes back too, and is not cycled away.
  show.choose(AnimationId::Clock, 700000);
  show.draw(700000);
  show.finishDrawing(701000);
  TEST_ASSERT_TRUE(show.scene().animation == AnimationId::Clock);
  TEST_ASSERT_FALSE(show.autoCycle());

  // Choosing something else ends the drawing.
  show.draw(702000);
  show.choose(AnimationId::Rain, 703000);
  show.tick(703000 + Show::kDrawingMillis);
  TEST_ASSERT_TRUE(show.scene().animation == AnimationId::Rain);

  // Chosen by hand, it stays.
  show.choose(AnimationId::LiveDraw, 0);
  show.draw(1);
  show.finishDrawing(2);
  show.tick(10 * Show::kDrawingMillis);
  TEST_ASSERT_TRUE(show.scene().animation == AnimationId::LiveDraw);
}

int litCount(const Drawing& drawing) {
  int lit = 0;
  for (int i = 0; i < kLedCount; i++) lit += drawing[i].r + drawing[i].g + drawing[i].b > 0.05f;
  return lit;
}

void test_every_touch_lights_something() {
  const Layout layout;
  for (float x = -2.6f; x <= 2.6f; x += 0.13f) {
    for (float y = -2.0f; y <= 2.0f; y += 0.13f) {
      Drawing drawing;
      drawing.paint(layout, {{x, y}, {x, y}, palette::kRed, 0.1f});
      TEST_ASSERT_GREATER_THAN(0, litCount(drawing));
      TEST_ASSERT_LESS_THAN(60, litCount(drawing));
    }
  }
}

void test_brush_covers_and_erases() {
  const Layout layout;
  Drawing drawing;
  const Stroke wide = {{-3.0f, 0.0f}, {3.0f, 0.0f}, palette::kBlue, 0.5f};
  drawing.paint(layout, wide);
  for (int i = 0; i < kLedCount; i++) {
    const float away = std::fabs(layout.leds[i].position.y);
    if (away < 0.4f) TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, drawing[i].b);
    if (away > 0.6f) TEST_ASSERT_EQUAL_FLOAT(0.0f, drawing[i].b);
  }
  drawing.paint(layout, {{0.0f, 0.0f}, {0.0f, 0.0f}, palette::kRed, 0.3f});
  const int hubLed = layout.strips[layout.nodes[kHubNode].strips[0]].ledFromTop(
      layout.strips[layout.nodes[kHubNode].strips[0]].topNode == kHubNode ? 0 : kLedsPerStrip - 1);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, drawing[hubLed].r);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, drawing[hubLed].b);
  drawing.paint(layout, {{-3.0f, 0.0f}, {3.0f, 0.0f}, Color{}, 1.0f});
  TEST_ASSERT_EQUAL(0, litCount(drawing));

  // Fading paint is gone completely after a while.
  drawing.setFading(true);
  drawing.paint(layout, wide);
  for (int i = 0; i < 200; i++) drawing.advance(0.1f);
  for (int i = 0; i < kLedCount; i++) TEST_ASSERT_EQUAL_FLOAT(0.0f, drawing[i].b);
}

void test_drawing_survives_saving() {
  const Layout layout;
  Drawing drawing;
  drawing.setFading(true);
  drawing.paint(layout, {{-1.0f, -1.0f}, {1.0f, 1.0f}, Color(0.8f, 0.4f, 0.1f), 0.4f});
  Drawing::Saved bytes;
  drawing.save(bytes);
  Drawing copy;
  copy.load(bytes);
  Drawing::Saved again;
  copy.save(again);
  TEST_ASSERT_TRUE(bytes == again);
  TEST_ASSERT_EQUAL(litCount(drawing), litCount(copy));
}

void test_draw_messages() {
  // Red, a radius of 0.3, from (-1, 0.5) to (1.5, -2), then fading on, clear and finish.
  const uint8_t message[] = {1, 255, 0, 0, 30, 0x18, 0xFC, 0xF4, 0x01, 0xDC, 0x05, 0x30, 0xF8, 3, 1, 2, 4};
  size_t position = 0;
  DrawCommand command;
  TEST_ASSERT_TRUE(readCommand(message, sizeof(message), position, command));
  TEST_ASSERT_TRUE(command.type == DrawCommand::Type::Paint);
  TEST_ASSERT_EQUAL_FLOAT(1.0f, command.stroke.color.r);
  TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.3f, command.stroke.radius);
  TEST_ASSERT_FLOAT_WITHIN(1e-5f, -1.0f, command.stroke.from.x);
  TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.5f, command.stroke.from.y);
  TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.5f, command.stroke.to.x);
  TEST_ASSERT_FLOAT_WITHIN(1e-5f, -2.0f, command.stroke.to.y);
  TEST_ASSERT_TRUE(readCommand(message, sizeof(message), position, command));
  TEST_ASSERT_TRUE(command.type == DrawCommand::Type::SetFading && command.fading);
  TEST_ASSERT_TRUE(readCommand(message, sizeof(message), position, command));
  TEST_ASSERT_TRUE(command.type == DrawCommand::Type::Clear);
  TEST_ASSERT_TRUE(readCommand(message, sizeof(message), position, command));
  TEST_ASSERT_TRUE(command.type == DrawCommand::Type::Finish);
  TEST_ASSERT_FALSE(readCommand(message, sizeof(message), position, command));

  // Cut off at any point, it reads only whole instructions and never past the end.
  for (size_t size = 0; size < 13; size++) {
    position = 0;
    TEST_ASSERT_FALSE(readCommand(message, size, position, command));
  }
  // Rubbish always comes to an end.
  Random random(3);
  for (int round = 0; round < 2000; round++) {
    uint8_t rubbish[64];
    for (uint8_t& byte : rubbish) byte = static_cast<uint8_t>(random.below(round % 2 == 0 ? 256 : 6));
    position = 0;
    size_t before = 0;
    while (readCommand(rubbish, sizeof(rubbish), position, command)) {
      TEST_ASSERT_TRUE(position > before && position <= sizeof(rubbish));
      before = position;
    }
  }
}

void test_strokes_reach_the_leds() {
  Renderer renderer(1);
  Scene scene;
  scene.brightness = 255;
  scene.animation = AnimationId::Rain;
  for (int i = 0; i < 1000; i++) renderer.render(scene, 0.002f);
  // The first stroke comes in before the wall has switched over, and must not get lost.
  DrawCommand command;
  command.type = DrawCommand::Type::Paint;
  command.stroke = {{-3.0f, 0.0f}, {3.0f, 0.0f}, palette::kGreen, 0.4f};
  renderer.draw(command);
  scene.animation = AnimationId::LiveDraw;
  scene.revision++;
  for (int i = 0; i < 1000; i++) renderer.render(scene, 0.002f);
  for (int i = 0; i < kLedCount; i++) {
    const float away = std::fabs(renderer.layout().leds[i].position.y);
    if (away < 0.3f) TEST_ASSERT_GREATER_THAN(65000, renderer.pixels()[i].g);
    if (away > 0.5f) TEST_ASSERT_TRUE(renderer.pixels()[i] == Light{});
  }
}

void test_daylight_has_no_jumps() {
  // Brightness used to jump from 50 to 118 at 8 am.
  constexpr Daylight daylight = {255, 50, 7 * 60, 10 * 60, 18 * 60, 21 * 60};
  TEST_ASSERT_EQUAL(50, daylight.brightnessAt(3 * 60));
  TEST_ASSERT_EQUAL(255, daylight.brightnessAt(12 * 60));
  TEST_ASSERT_EQUAL(50, daylight.brightnessAt(23 * 60));
  for (int m = 0; m < 24 * 60; m++) {
    const int step = daylight.brightnessAt((m + 1) % (24 * 60)) - daylight.brightnessAt(m);
    TEST_ASSERT_LESS_OR_EQUAL(2, std::abs(step));
  }
  TEST_ASSERT_EQUAL(8 * 60, daylight.minutesUntilMorning(23 * 60));
}

// ---------------------------------------------------------------- moving along the strips

void test_depth_is_consistent() {
  // Every strip must change depth by exactly one step, or the cubes would be impossible objects.
  const Layout layout;
  for (const Strip& strip : layout.strips) {
    const int change = layout.nodes[strip.bottomNode].depth - layout.nodes[strip.topNode].depth;
    TEST_ASSERT_EQUAL(strip.descent == Direction::Down ? 1 : -1, change);
  }
}

void test_distance_field() {
  const Layout layout;
  DistanceField field;
  field.measure(layout, kHubNode);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, field.node(kHubNode));
  TEST_ASSERT_EQUAL_FLOAT(1.0f, field.node(8));
  TEST_ASSERT_EQUAL_FLOAT(2.0f, field.node(4));
  TEST_ASSERT_EQUAL_FLOAT(4.0f, field.node(3));
  TEST_ASSERT_TRUE(field.furthest() < 4.0f);
}

void test_clock_face() {
  const Layout layout;
  Random random(1);
  Stage stage{layout, random};
  const auto clock = std::make_unique<Clock>();
  clock->start(stage);
  for (int hour = 0; hour < Clock::kHours; hour++) {
    const Point p = layout.nodes[clock->hourNode(hour)].position;
    const float bearing = fract(std::atan2(p.x, -p.y) / (2 * kPi) + 0.001f);
    TEST_ASSERT_FLOAT_WITHIN(0.005f, static_cast<float>(hour) / 12.0f, bearing);
    const Point next = layout.nodes[clock->hourNode((hour + 1) % Clock::kHours)].position;
    TEST_ASSERT_FLOAT_WITHIN(1e-3f, 1.0f, distance(p, next));  // joined by a strip, so the loop is closed
  }
}

void test_clock_reads_correctly() {
  // Half past two: the 2 o'clock spoke is lit, the 4 o'clock one isn't, and the loop is filled half way round.
  const Layout layout;
  Random random(1);
  Stage stage{layout, random, (14 * 60 + 30) * 60.0f + 45.0f};
  const auto clock = std::make_unique<Clock>();
  const auto frame = std::make_unique<Frame>();
  clock->start(stage);
  clock->render(stage, *frame, 0.01f);
  const Node& hub = layout.nodes[kHubNode];
  TEST_ASSERT_TRUE((*frame)[layout.strips[hub.strip(Direction::UpRight)].ledFromTop(7)].r > 0.5f);
  TEST_ASSERT_TRUE((*frame)[layout.strips[hub.strip(Direction::DownRight)].ledFromTop(7)].r < 0.1f);
  int filled = 0;
  for (int i = 0; i < kLedCount; i++) filled += (*frame)[i].b > 0.5f && (*frame)[i].r < 0.5f;
  TEST_ASSERT_INT_WITHIN(3, 6 * kLedsPerStrip, filled);
}

void test_snake_eats_and_starts_again() {
  const Layout layout;
  Random random(5);
  Stage stage{layout, random};
  const auto snake = std::make_unique<Snake>();
  const auto frame = std::make_unique<Frame>();
  snake->start(stage);
  int longest = 0;
  int restarts = 0;
  int previous = snake->length();
  for (int i = 0; i < 60 * 600; i++) {  // ten minutes
    snake->render(stage, *frame, 1.0f / 60.0f);
    if (snake->length() < previous) restarts++;
    previous = snake->length();
    longest = std::max(longest, previous);
  }
  TEST_ASSERT_TRUE(longest > 40);
  TEST_ASSERT_TRUE(restarts > 0);
}

void test_every_animation_survives_odd_frame_times() {
  for (int id = 0; id < kAnimationCount; id++) {
    const auto renderer = std::make_unique<Renderer>(static_cast<uint32_t>(id) + 9);
    scribble(*renderer);
    Random random(77);
    bool litLately = false;
    for (int i = 0; i < 12000; i++) {
      renderer->setTimeOfDay(static_cast<float>(i % 86400));
      renderer->render(sceneFor(static_cast<AnimationId>(id)), random.between(0.0f, 0.12f));
      if (i > 9000) litLately |= !isDark(*renderer);
    }
    TEST_ASSERT_TRUE_MESSAGE(litLately, kAnimationNames[id]);
  }
}

// ---------------------------------------------------------------- New Year's Eve

/// The controller's part in the night. Times are in seconds after midnight, negative before it.
struct Eve {
  Show show{255};
  int time;

  explicit Eve(int start) : time(start) { check(); }
  uint32_t millis() const { return static_cast<uint32_t>(time + 200000) * 1000; }
  void check() {
    const bool before = time < 0;
    show.followCalendar(before ? 12 : 1, before ? 31 : 1, before ? time + 86400 : time, millis());
    show.tick(millis());
  }
  void runTo(int end) {
    while (time < end) {
      time++;
      check();
    }
  }
  AnimationId shown() const { return show.scene().animation; }
};

void test_countdown_takes_over_and_gives_back() {
  Eve eve(-2 * 3600);
  while (eve.time < -300) {
    TEST_ASSERT_TRUE(eve.shown() != AnimationId::NewYearCountdown);
    eve.runTo(eve.time + 1);
  }
  // Nothing else may touch the scene until the show is over, or the wall would fade to black in the middle.
  const uint32_t scene = eve.show.scene().pack();
  while (eve.time < 180) {
    TEST_ASSERT_TRUE(eve.shown() == AnimationId::NewYearCountdown);
    TEST_ASSERT_EQUAL_UINT32(scene, eve.show.scene().pack());
    eve.runTo(eve.time + 1);
  }
  TEST_ASSERT_TRUE(eve.shown() == kNewYearPlaylist[0]);
  TEST_ASSERT_TRUE(eve.show.autoCycle());
  std::set<AnimationId> after;
  while (eve.time < 3600) {
    eve.runTo(eve.time + 1);
    after.insert(eve.shown());
  }
  TEST_ASSERT_EQUAL(3, after.size());  // the whole New Year cycle, and no second countdown
  TEST_ASSERT_EQUAL(0, after.count(AnimationId::NewYearCountdown));
}

void test_countdown_respects_people() {
  // Something chosen by hand gives way, and comes back.
  Eve chosen(-1000);
  chosen.show.choose(AnimationId::Champagne, chosen.millis());
  chosen.runTo(-10);
  TEST_ASSERT_TRUE(chosen.shown() == AnimationId::NewYearCountdown);
  chosen.runTo(200);
  TEST_ASSERT_TRUE(chosen.shown() == AnimationId::Champagne);
  TEST_ASSERT_FALSE(chosen.show.autoCycle());

  // Choosing during the countdown calls it off.
  Eve called(-400);
  called.runTo(-100);
  called.show.choose(AnimationId::Rain, called.millis());
  called.runTo(400);
  TEST_ASSERT_TRUE(called.shown() == AnimationId::Rain);

  // A drawing gives way, and nobody can draw over midnight.
  Eve drawn(-310);
  const AnimationId before = drawn.shown();
  drawn.show.draw(drawn.millis());
  drawn.runTo(-5);
  drawn.show.draw(drawn.millis());
  drawn.show.finishDrawing(drawn.millis());
  TEST_ASSERT_TRUE(drawn.shown() == AnimationId::NewYearCountdown);
  drawn.show.setAutoCycle(false);
  drawn.runTo(200);
  TEST_ASSERT_TRUE(drawn.shown() == before);

  // A wall that is off stays off, and one that starts late joins in.
  Eve late(-60);
  TEST_ASSERT_TRUE(late.shown() == AnimationId::NewYearCountdown);
  late.show.setEnabled(false, late.millis());
  late.runTo(10);
  TEST_ASSERT_FALSE(late.show.scene().enabled);
}

void test_light_show_on_demand() {
  constexpr uint32_t kLength = NewYearCountdown::kOnDemandMillis;
  const auto isPlaying = [](const Show& show) {
    return show.performing() && show.scene().onDemand && show.scene().enabled &&
           show.scene().animation == AnimationId::NewYearCountdown;
  };
  for (const bool cycle : {true, false}) {
    for (const bool on : {true, false}) {
      Show show(200);
      if (!cycle) show.choose(AnimationId::Rain, 0);
      show.setEnabled(on, 0);
      const Scene before = show.scene();
      show.perform(1000);
      const uint32_t playing = show.scene().pack();
      for (uint32_t now = 1000; now < 1000 + kLength; now += 100) {
        if (now == 50000) show.draw(now);
        if (now == 60000) show.finishDrawing(now);
        if (now == 70000) show.setEnabled(true, now);  // as when the brightness is changed
        if (now == 80000) show.setSeason(Season::Christmas, now), show.setSeason(Season::Everyday, now);
        show.tick(now);
        TEST_ASSERT_TRUE(isPlaying(show));
        TEST_ASSERT_EQUAL_UINT32(playing, show.scene().pack());  // once through, without a break
      }
      show.tick(1000 + kLength);
      TEST_ASSERT_TRUE(show.scene().animation == before.animation);
      TEST_ASSERT_EQUAL(on, show.scene().enabled);
      TEST_ASSERT_EQUAL(cycle, show.autoCycle());
      TEST_ASSERT_EQUAL(200, show.scene().brightness);
      TEST_ASSERT_FALSE(show.scene().onDemand);
      show.tick(1000 + kLength + Show::kCycleMillis);
      TEST_ASSERT_EQUAL(cycle, show.scene().animation != before.animation);  // the cycle carries on
    }
  }

  // Pressing it again starts over, and still goes back to what was on at first.
  Show again(200);
  again.choose(AnimationId::Rain, 0);
  again.setEnabled(false, 0);
  again.perform(0);
  const uint8_t revision = again.scene().revision;
  again.perform(100000);
  TEST_ASSERT_TRUE(revision != again.scene().revision);
  again.tick(kLength + 50000);
  TEST_ASSERT_TRUE(isPlaying(again));
  again.tick(kLength + 100000);
  TEST_ASSERT_TRUE(again.scene().animation == AnimationId::Rain);
  TEST_ASSERT_FALSE(again.scene().enabled);

  // Choosing something else ends it, and what was chosen stays, even on a wall that was off.
  again.perform(0);
  again.choose(AnimationId::Champagne, 5000);
  again.tick(kLength + 5000);
  TEST_ASSERT_TRUE(again.scene().animation == AnimationId::Champagne);
  TEST_ASSERT_TRUE(again.scene().enabled);

  // So does switching off. Later it comes on with what was there before.
  again.perform(0);
  again.setEnabled(false, 5000);
  TEST_ASSERT_FALSE(again.performing());
  TEST_ASSERT_FALSE(again.scene().enabled);
  again.setEnabled(true, 9000);
  again.tick(kLength + 9000);
  TEST_ASSERT_TRUE(again.scene().enabled);
  TEST_ASSERT_TRUE(again.scene().animation == AnimationId::Champagne);
}

void test_light_show_on_demand_gives_way_to_the_real_one() {
  for (const bool on : {true, false}) {
    // Pressed a minute before the countdown is due.
    Eve eve(-360);
    eve.show.choose(AnimationId::Rain, eve.millis());
    eve.show.setEnabled(on, eve.millis());
    eve.show.perform(eve.millis());
    eve.runTo(-301);
    TEST_ASSERT_TRUE(eve.show.performing());
    eve.runTo(-300);
    const uint32_t scene = eve.show.scene().pack();
    while (eve.time < 180) {
      TEST_ASSERT_TRUE(eve.shown() == AnimationId::NewYearCountdown);
      TEST_ASSERT_FALSE(eve.show.scene().onDemand);  // by the clock
      TEST_ASSERT_TRUE(eve.show.scene().enabled);  // someone is watching
      if (eve.time % 50 == 0) eve.show.perform(eve.millis());  // pressing it now changes nothing
      TEST_ASSERT_EQUAL_UINT32(scene, eve.show.scene().pack());
      eve.runTo(eve.time + 1);
    }
    TEST_ASSERT_TRUE(eve.shown() == AnimationId::Rain);
    TEST_ASSERT_EQUAL(on, eve.show.scene().enabled);
  }

  // And after it, it works as on any other day.
  Eve after(170);
  after.runTo(200);
  after.show.perform(after.millis());
  TEST_ASSERT_TRUE(after.show.scene().onDemand);
  after.runTo(200 + 193);
  TEST_ASSERT_FALSE(after.show.performing());
}

void test_light_show_on_demand_ignores_the_clock() {
  const Layout layout;
  Random random(4);
  const auto frame = std::make_unique<Frame>();
  // In the evening, before the clock is set, and in the middle of the real night.
  for (const float clock : {72000.0f, -1.0f, 86200.0f, 100.0f}) {
    const auto countdown = std::make_unique<NewYearCountdown>();
    Stage stage{layout, random};
    stage.onDemand = true;
    stage.secondsOfDay = clock;
    countdown->start(stage);
    constexpr float kFadeSeconds = 0.5f;
    const int frames = static_cast<int>((NewYearCountdown::kOnDemandMillis * 0.001f - kFadeSeconds) / 0.01f);
    for (int i = 0; i <= frames; i++) {
      countdown->render(stage, *frame, 0.01f);
      stage.secondsOfDay += clock < 0.0f ? 0.0f : 0.01f;
      TEST_ASSERT_FLOAT_WITHIN(0.05f, static_cast<float>(i) * 0.01f - 12.0f, countdown->time());
    }
    TEST_ASSERT_FLOAT_WITHIN(0.05f, 180.0f, countdown->time());  // the whole show, and no more
  }
  Scene scene;
  scene.onDemand = true;
  TEST_ASSERT_TRUE(Scene::unpack(scene.pack()).onDemand);
  TEST_ASSERT_TRUE(Scene::unpack(scene.pack()).enabled);
}

void test_countdown_also_runs_for_sydney() {
  constexpr int kSydney = -3 * 3600;
  Eve eve(kSydney - 400);
  int shows = 0;
  for (bool was = false; eve.time < 600; eve.runTo(eve.time + 1)) {
    const bool is = eve.shown() == AnimationId::NewYearCountdown;
    const bool expected = (eve.time >= kSydney - 300 && eve.time < kSydney + 180) || (eve.time >= -300 && eve.time < 180);
    TEST_ASSERT_EQUAL(expected, is);
    shows += is && !was;
    was = is;
  }
  TEST_ASSERT_EQUAL(2, shows);
  TEST_ASSERT_TRUE(eve.show.autoCycle());

  // Calling off the first one leaves the second alone.
  Eve called(kSydney - 200);
  called.show.choose(AnimationId::Rain, called.millis());
  called.runTo(kSydney + 10);
  TEST_ASSERT_TRUE(called.shown() == AnimationId::Rain);
  called.runTo(-10);
  TEST_ASSERT_TRUE(called.shown() == AnimationId::NewYearCountdown);

  // A party gives way and comes back.
  Eve party(kSydney - 400);
  party.show.setParty(true, party.millis());
  party.runTo(kSydney);
  TEST_ASSERT_TRUE(party.shown() == AnimationId::NewYearCountdown);
  party.runTo(kSydney + 180);
  TEST_ASSERT_TRUE(party.shown() == kPartyPlaylist[0]);

  // The picture is the same as three hours later, from the champagne to the last glitter.
  const auto early = std::make_unique<Renderer>(6);
  const auto late = std::make_unique<Renderer>(6);
  const Scene scene = sceneFor(AnimationId::NewYearCountdown);
  const Layout layout;
  Random random(4);
  const auto frame = std::make_unique<Frame>();
  const auto countdown = std::make_unique<NewYearCountdown>();
  Stage stage{layout, random};
  stage.secondsOfDay = 75300.0f;
  countdown->start(stage);
  for (int i = 0; i < 480 * 50; i++) {
    const double time = -300.0 + i * 0.02;
    early->setTimeOfDay(static_cast<float>(75600.0 + time));
    late->setTimeOfDay(static_cast<float>(time < 0.0 ? 86400.0 + time : time));
    early->render(scene, 0.02f);
    late->render(scene, 0.02f);
    double difference = 0.0;
    for (int led = 0; led < kLedCount; led++) difference += std::abs(early->pixels()[led].r - late->pixels()[led].r);
    // From the finale on there is too much glitter, which is random, to compare.
    if (time < 150.0) TEST_ASSERT_TRUE_MESSAGE(difference / kLedCount < 1500.0, std::to_string(time).c_str());
    stage.secondsOfDay = static_cast<float>(75600.0 + time);
    countdown->render(stage, *frame, 0.02f);
    TEST_ASSERT_FLOAT_WITHIN(0.05f, static_cast<float>(time), countdown->time());
  }
}

void test_full_brightness_on_new_years_night() {
  // Something keeps setting the brightness, as lighting automations do.
  Eve eve(-7 * 3600);
  while (eve.time < 4 * 3600) {
    const uint8_t asked = eve.time % 2 == 0 ? 40 : 90;
    eve.show.setBrightness(asked);
    const bool full = eve.time >= -6 * 3600 && eve.time < 3 * 3600;
    TEST_ASSERT_EQUAL(full ? 255 : asked, eve.show.scene().brightness);
    TEST_ASSERT_EQUAL(asked, eve.show.brightness());  // what Home Assistant is told
    eve.runTo(eve.time + 1);
  }

  // The light show at any other time, also in the middle of a dim evening.
  Show show(40);
  show.setParty(true, 0);
  TEST_ASSERT_EQUAL(40, show.scene().brightness);
  show.perform(1000);
  TEST_ASSERT_EQUAL(255, show.scene().brightness);
  show.setBrightness(30);
  show.followCalendar(6, 1, 75600, 2000);
  TEST_ASSERT_EQUAL(255, show.scene().brightness);
  show.tick(1000 + NewYearCountdown::kOnDemandMillis);
  TEST_ASSERT_EQUAL(30, show.scene().brightness);
  show.perform(300000);
  show.choose(AnimationId::Rain, 301000);
  TEST_ASSERT_EQUAL(30, show.scene().brightness);
  show.perform(302000);
  show.setEnabled(false, 303000);
  TEST_ASSERT_EQUAL(30, show.scene().brightness);
}

void test_countdown_is_only_at_new_year() {
  TEST_ASSERT_FALSE(NewYearCountdown::isDue(12, 31, 75299));
  TEST_ASSERT_TRUE(NewYearCountdown::isDue(12, 31, 75300));
  TEST_ASSERT_TRUE(NewYearCountdown::isDue(12, 31, 75779));
  TEST_ASSERT_FALSE(NewYearCountdown::isDue(12, 31, 75780));
  TEST_ASSERT_FALSE(NewYearCountdown::isDue(12, 30, 75600));
  TEST_ASSERT_FALSE(NewYearCountdown::isDue(1, 1, 75600));
  TEST_ASSERT_FALSE(NewYearCountdown::isDue(12, 31, 86099));
  TEST_ASSERT_TRUE(NewYearCountdown::isDue(12, 31, 86100));
  TEST_ASSERT_TRUE(NewYearCountdown::isDue(1, 1, 179));
  TEST_ASSERT_FALSE(NewYearCountdown::isDue(1, 1, 180));
  TEST_ASSERT_FALSE(NewYearCountdown::isDue(12, 30, 86399));
  TEST_ASSERT_FALSE(NewYearCountdown::isDue(1, 2, 0));
  TEST_ASSERT_EQUAL(2027, nearestNewYear(2026, 12));
  TEST_ASSERT_EQUAL(2027, nearestNewYear(2027, 1));
}

float secondsOfDayAt(double time) { return static_cast<float>(time < 0 ? time + 86400.0 : time); }

void test_countdown_keeps_time() {
  const Layout layout;
  Random random(4);
  const auto frame = std::make_unique<Frame>();
  const auto countdown = std::make_unique<NewYearCountdown>();
  Stage stage{layout, random};
  // A wall clock that gets corrected by 0.4 s just after midnight, back into the old year.
  stage.secondsOfDay = secondsOfDayAt(-20.0);
  countdown->start(stage);
  float last = -21.0f;
  double real = -20.0;
  for (int i = 0; i < 40 * 500; i++) {
    real += 0.002;
    const double clock = real < 0.05 ? real : real - 0.4;
    stage.secondsOfDay = secondsOfDayAt(clock);
    countdown->render(stage, *frame, 0.002f);
    TEST_ASSERT_TRUE(countdown->time() > last);  // midnight comes once
    if (real < 0.05) TEST_ASSERT_FLOAT_WITHIN(0.02f, static_cast<float>(real), countdown->time());
    last = countdown->time();
  }
  TEST_ASSERT_FLOAT_WITHIN(0.02f, 19.6f, last);

  // After being switched off for a while it catches up at once.
  stage.secondsOfDay = 100.0f;
  countdown->render(stage, *frame, 0.002f);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 100.0f, countdown->time());
}

void test_numerals_show_in_their_own_second() {
  // Strips lit by each numeral from 10 down to 1.
  constexpr int kStripsLit[] = {10, 11, 12, 5, 11, 8, 7, 8, 8, 2};
  const auto renderer = std::make_unique<Renderer>(3);
  const Scene scene = sceneFor(AnimationId::NewYearCountdown);
  double time = -15.0;
  const auto runTo = [&](double end) {
    for (; time < end; time += 0.002) {
      renderer->setTimeOfDay(secondsOfDayAt(time));
      renderer->render(scene, 0.002f);
    }
  };
  for (int n = 10; n >= 1; n--) {
    for (const double part : {0.2, 0.95}) {
      runTo(-n + part);
      int lit = 0;
      for (const Strip& strip : renderer->layout().strips) lit += renderer->pixels()[strip.ledFromTop(7)].r > 10000;
      TEST_ASSERT_EQUAL(kStripsLit[10 - n], lit);
    }
  }
}

void test_countdown_is_easy_on_the_power_supply() {
  // A reset at midnight would be a pity. Cube Stack and Union Jack, which the wall has shown often, use 9 to 10 A.
  constexpr float kAmpsPerLight = 0.02f / 65535.0f;
  const auto renderer = std::make_unique<Renderer>(8);
  const Scene scene = sceneFor(AnimationId::NewYearCountdown);
  float highest = 0.0f;
  float sum = 0.0f;  // of the show
  int count = 0;
  int darkFrames = 0;
  int longestDark = 0;
  for (double time = -300.0; time < 180.0; time += 0.01) {
    renderer->setTimeOfDay(secondsOfDayAt(time));
    renderer->render(scene, 0.01f);
    float light = 0.0f;
    for (const Light& p : renderer->pixels()) light += static_cast<float>(p.r) + static_cast<float>(p.g) + static_cast<float>(p.b);
    highest = std::max(highest, light * kAmpsPerLight);
    if (time >= 0.0) {
      sum += light * kAmpsPerLight;
      count++;
    }
    darkFrames = isDark(*renderer) ? darkFrames + 1 : 0;
    if (time > -299.0) longestDark = std::max(longestDark, darkFrames);
  }
  TEST_ASSERT_TRUE_MESSAGE(highest < 9.0f, std::to_string(highest).c_str());
  TEST_ASSERT_TRUE_MESSAGE(sum / static_cast<float>(count) < 7.0f, std::to_string(sum / static_cast<float>(count)).c_str());
  TEST_ASSERT_LESS_THAN(150, longestDark);  // hundredths of a second
}

void test_midnight_show_parts_are_in_order() {
  TEST_ASSERT_EQUAL_FLOAT(0.0f, MidnightShow::part(0).start);
  for (int i = 1; i < MidnightShow::partCount(); i++) {
    const float length = MidnightShow::part(i).start - MidnightShow::part(i - 1).start;
    TEST_ASSERT_TRUE(length > 8.0f && length < 22.0f);
    // Every piece draws something from start to end.
    const auto renderer = std::make_unique<Renderer>(2);
    for (float into = 0.0f; into < length; into += 0.05f) {
      renderer->setTimeOfDay(MidnightShow::part(i - 1).start + into);
      renderer->render(sceneFor(AnimationId::NewYearCountdown), 0.05f);
      if (into > 1.5f) TEST_ASSERT_FALSE_MESSAGE(isDark(*renderer), MidnightShow::part(i - 1).name);
    }
  }
}

void test_midnight_show_ends_in_glitter() {
  // The wall takes a moment to hand over after 00:03:00. Until then the glitter has to thin out, and nothing new may begin.
  // The year must not come back either, so two walls with different years have to look the same.
  const auto renderer = std::make_unique<Renderer>(8);
  const auto other = std::make_unique<Renderer>(8);
  other->setNewYear(2038);
  const Scene scene = sceneFor(AnimationId::NewYearCountdown);
  const auto lightOf = [](const Renderer& wall) {
    double light = 0.0;
    for (const Light& p : wall.pixels()) light += p.r + p.g + p.b;
    return light;
  };
  double before = 0.0;
  for (double time = 175.5; time < 192.0; time += 0.01) {
    for (Renderer* wall : {renderer.get(), other.get()}) {
      wall->setTimeOfDay(static_cast<float>(time));
      wall->render(scene, 0.01f);
    }
    const std::string when = std::to_string(time);
    const double light = lightOf(*renderer);
    if (time > 178.0 && time < 179.0) before = std::max(before, light);
    if (time > 179.0 && time < 181.8) TEST_ASSERT_TRUE_MESSAGE(light <= before, when.c_str());
    if (time > 177.0) TEST_ASSERT_TRUE_MESSAGE(light == lightOf(*other), when.c_str());
  }
}

void test_midnight_show_glides() {
  // No LED may jump, at the wall's frame rate, by more than a sixth of its light. Glitter flares up at once, on purpose, so
  // look at what most of the LEDs do.
  const auto renderer = std::make_unique<Renderer>(8);
  const Scene scene = sceneFor(AnimationId::NewYearCountdown);
  auto last = renderer->pixels();
  for (double time = -2.0; time < 180.0; time += 0.002) {
    renderer->setTimeOfDay(secondsOfDayAt(time));
    renderer->render(scene, 0.002f);
    int jumps = 0;
    for (int i = 0; i < kLedCount; i++) {
      const Light& p = renderer->pixels()[i];
      jumps += std::abs(p.r - last[i].r) > 10900 || std::abs(p.g - last[i].g) > 10900 || std::abs(p.b - last[i].b) > 10900;
    }
    if (time > -1.0) TEST_ASSERT_LESS_THAN_MESSAGE(8, jumps, std::to_string(time).c_str());
    last = renderer->pixels();
  }
}

void test_party_mode() {
  for (const bool cycle : {true, false}) {
    Show show(200);
    show.tick(Show::kCycleMillis);  // on to the second one
    if (!cycle) show.choose(AnimationId::Rain, 40000);
    const AnimationId before = show.scene().animation;
    show.setParty(true, 50000);
    for (uint32_t i = 0; i < 2 * std::size(kPartyPlaylist); i++) {
      const uint32_t now = 50000 + i * Show::kPartyCycleMillis;
      show.tick(now);
      if (i == 3) show.setSeason(Season::Christmas, now), show.setSeason(Season::Everyday, now);
      if (i == 4) show.setParty(true, now), show.setEnabled(true, now);  // said twice
      show.tick(now + Show::kPartyCycleMillis - 1);
      TEST_ASSERT_TRUE(show.scene().animation == kPartyPlaylist[i % std::size(kPartyPlaylist)]);
      TEST_ASSERT_TRUE(show.scene().party);
      TEST_ASSERT_TRUE(show.autoCycle());
    }
    show.setParty(false, 2000000);
    TEST_ASSERT_EQUAL(cycle, show.autoCycle());
    TEST_ASSERT_FALSE(show.scene().party);
    if (!cycle) TEST_ASSERT_TRUE(show.scene().animation == before);
    if (cycle) TEST_ASSERT_TRUE(show.scene().animation == kEverydayPlaylist[0]);  // the season changed twice
  }

  // It carries on where the cycle was.
  Show show(200);
  show.tick(Show::kCycleMillis);
  show.setParty(true, 31000);
  show.tick(60000);
  show.setParty(false, 61000);
  TEST_ASSERT_TRUE(show.scene().animation == kEverydayPlaylist[1]);

  // Switching the light off ends it, and it isn't back the next morning.
  show.setEnabled(false, 62000);
  show.setParty(true, 63000);
  TEST_ASSERT_TRUE(show.scene().enabled);
  TEST_ASSERT_TRUE(show.scene().animation == kPartyPlaylist[0]);
  show.setEnabled(false, 70000);
  TEST_ASSERT_FALSE(show.party());
  show.setEnabled(true, 80000);
  TEST_ASSERT_FALSE(show.scene().party);
  TEST_ASSERT_TRUE(show.scene().animation == kEverydayPlaylist[1]);

  // The button skips, and a choice ends the party.
  show.setParty(true, 90000);
  show.chooseNext(91000);
  TEST_ASSERT_TRUE(show.scene().animation == kPartyPlaylist[1]);
  TEST_ASSERT_TRUE(show.party());
  show.choose(AnimationId::Equaliser, 92000);
  show.tick(92000 + Show::kCycleMillis);
  TEST_ASSERT_FALSE(show.party());
  TEST_ASSERT_TRUE(show.scene().animation == AnimationId::Equaliser);
  TEST_ASSERT_TRUE(Scene::unpack(1u << 26).party);
}

void test_party_mode_and_interruptions() {
  constexpr uint32_t kLength = NewYearCountdown::kOnDemandMillis;
  // A light show plays right through, and leads back to the party.
  Show show(200);
  show.setParty(true, 0);
  show.perform(1000);
  show.tick(kLength);
  TEST_ASSERT_TRUE(show.performing());
  show.tick(1000 + kLength);
  TEST_ASSERT_TRUE(show.scene().animation == kPartyPlaylist[0]);
  TEST_ASSERT_TRUE(show.scene().party);

  // A party that begins during a show on a wall that was off waits for the end, and the wall stays on.
  Show later(200);
  later.choose(AnimationId::Rain, 0);
  later.setEnabled(false, 0);
  later.perform(1000);
  const uint32_t playing = later.scene().pack();
  later.setParty(true, 5000);
  TEST_ASSERT_EQUAL_UINT32(playing, later.scene().pack());
  later.tick(1000 + kLength);
  TEST_ASSERT_TRUE(later.scene().enabled);
  TEST_ASSERT_TRUE(later.scene().animation == kPartyPlaylist[0]);
  later.setParty(false, 2 * kLength);
  TEST_ASSERT_TRUE(later.scene().animation == AnimationId::Rain);

  // One that ends during a show doesn't cut it short.
  later.setParty(true, 0);
  later.perform(1000);
  later.setParty(false, 5000);
  TEST_ASSERT_TRUE(later.performing());
  later.tick(1000 + kLength);
  TEST_ASSERT_TRUE(later.scene().animation == AnimationId::Rain);

  // Drawing works, and switching the party on takes over from it.
  later.draw(0);
  later.setParty(true, 1000);
  TEST_ASSERT_TRUE(later.scene().animation == kPartyPlaylist[0]);
  later.draw(2000);
  TEST_ASSERT_TRUE(later.scene().animation == AnimationId::LiveDraw);
  later.finishDrawing(3000);
  TEST_ASSERT_TRUE(later.scene().party);
  later.setParty(false, 4000);
  TEST_ASSERT_TRUE(later.scene().animation == AnimationId::Rain);  // and not the drawing that the party interrupted

  // Midnight comes first, and then the party goes on.
  Eve eve(-400);
  eve.show.setParty(true, eve.millis());
  eve.runTo(-300);
  const uint32_t scene = eve.show.scene().pack();
  eve.runTo(179);
  TEST_ASSERT_TRUE(eve.shown() == AnimationId::NewYearCountdown);
  TEST_ASSERT_EQUAL_UINT32(scene, eve.show.scene().pack());
  eve.runTo(180);
  TEST_ASSERT_TRUE(eve.shown() == kPartyPlaylist[0]);
  eve.show.setParty(false, eve.millis());
  TEST_ASSERT_TRUE(eve.shown() == kNewYearPlaylist[0]);
}

/// Press everything in every order. Once things calm down, the wall must be back on what was last asked for.
void test_random_commands_never_leave_it_stuck() {
  Random random(99);
  for (int run = 0; run < 20000; run++) {
    uint32_t now = random.next();
    Show show(200, now);
    show.choose(AnimationId::Rain, now);
    AnimationId chosen = AnimationId::Rain;
    for (int i = random.below(8); i >= 0; i--) {
      now += static_cast<uint32_t>(random.coinFlip() ? random.below(3000) : random.below(200000));
      show.tick(now);
      switch (random.below(7)) {
        case 0:
          chosen = static_cast<AnimationId>(random.below(static_cast<int>(AnimationId::LiveDraw)));
          show.choose(chosen, now);
          break;
        case 1:
          show.draw(now);
          break;
        case 2:
          show.finishDrawing(now);
          break;
        case 3:
          show.perform(now);
          break;
        case 4:
          show.setParty(random.coinFlip(), now);
          break;
        case 5:
          show.setEnabled(random.coinFlip(), now);
          break;
        case 6:
          show.setSeason(static_cast<Season>(random.below(5)), now);
          break;
      }
    }
    show.setParty(false, now);
    now += NewYearCountdown::kOnDemandMillis + Show::kDrawingMillis;
    show.tick(now);
    TEST_ASSERT_EQUAL_STRING(animationName(chosen), animationName(show.scene().animation));
    TEST_ASSERT_FALSE(show.autoCycle());
    TEST_ASSERT_FALSE(show.scene().onDemand);
    TEST_ASSERT_FALSE(show.scene().party);
    TEST_ASSERT_EQUAL(200, show.scene().brightness);
  }
}

void test_show_patterns_glide_and_loop() {
  // At the wall's frame rate no LED may jump, also where a round ends and the next begins. Glitter does, on purpose, so
  // allow for a few. They may not go dark or take too much power either.
  for (int id = static_cast<int>(AnimationId::RainbowSwirl); id <= static_cast<int>(AnimationId::CubesAndRings); id++) {
    for (const bool party : {true, false}) {
      const auto renderer = std::make_unique<Renderer>(8);
      Scene scene = sceneFor(static_cast<AnimationId>(id));
      scene.party = party;
      auto last = renderer->pixels();
      float highest = 0.0f;
      int dark = 0;
      for (int f = 0; f < 60 * 500; f++) {
        renderer->render(scene, 0.002f);
        int jumps = 0;
        float light = 0.0f;
        for (int i = 0; i < kLedCount; i++) {
          const Light& p = renderer->pixels()[i];
          jumps += std::abs(p.r - last[i].r) > 10900 || std::abs(p.g - last[i].g) > 10900 || std::abs(p.b - last[i].b) > 10900;
          light += static_cast<float>(p.r) + static_cast<float>(p.g) + static_cast<float>(p.b);
        }
        const std::string where = std::string(kAnimationNames[id]) + " at " + std::to_string(f * 0.002);
        TEST_ASSERT_LESS_THAN_MESSAGE(8, jumps, where.c_str());
        highest = std::max(highest, light * 0.02f / 65535.0f);
        dark = light > 0.0f ? 0 : dark + 1;
        if (f > 1000) TEST_ASSERT_LESS_THAN_MESSAGE(250, dark, where.c_str());
        last = renderer->pixels();
      }
      TEST_ASSERT_TRUE_MESSAGE(highest < 9.0f, kAnimationNames[id]);
    }
  }
}

// ---------------------------------------------------------------- music

namespace {

/// A drum on every beat, over a little noise, as loud as a microphone across the room would hear it.
std::vector<float> drums(float beatsPerMinute, float seconds, float firstBeat, float loudness = 0.01f) {
  Random random(5);
  std::vector<float> sound(static_cast<size_t>(seconds * Listener::kSampleRate));
  for (float& sample : sound) sample = random.between(-0.02f, 0.02f) * loudness;
  for (float beat = firstBeat; beat < seconds - 0.2f; beat += 60.0f / beatsPerMinute) {
    const auto start = static_cast<size_t>(beat * Listener::kSampleRate);
    for (size_t i = 0; i < Listener::kSampleRate / 8; i++) {
      const float t = static_cast<float>(i) / Listener::kSampleRate;
      sound[start + i] += loudness * (std::sin(2.0f * kPi * 80.0f * t) + random.between(-0.3f, 0.3f)) * std::exp(-25.0f * t);
    }
  }
  return sound;
}

Music musicOf(float beatsPerMinute, float phase) {
  Music music;
  music.playing = true;
  music.beatsPerSecond = beatsPerMinute / 60.0f;
  music.phase = phase;
  music.loudness = 0.8f;
  music.bands.fill(0.7f);
  return music;
}

}  // namespace

void test_listener_finds_the_beat() {
  for (const float tempo : {80.0f, 97.3f, 120.0f, 128.0f, 174.0f}) {
    constexpr float kFirst = 0.3f;
    const std::vector<float> sound = drums(tempo, 20.0f, kFirst);
    const auto listener = std::make_unique<Listener>();
    size_t at = 0;
    float time = 0.0f;
    for (; time < 19.5f; time += 0.01f, at += 160) {
      listener->hear(&sound[at], 160);
      if (time < 10.0f) continue;
      const Music music = listener->music();
      TEST_ASSERT_TRUE(music.playing);
      TEST_ASSERT_FLOAT_WITHIN(tempo * 0.01f, tempo, music.beatsPerSecond * 60.0f);
      const float truth = (time + 0.01f - kFirst) * tempo / 60.0f;
      float off = fract(music.phase - truth);
      if (off > 0.5f) off -= 1.0f;
      TEST_ASSERT_FLOAT_WITHIN(0.02f, 0.0f, off / music.beatsPerSecond);  // seconds
    }
  }
}

void test_listener_ignores_the_volume() {
  const auto quiet = std::make_unique<Listener>();
  const auto loud = std::make_unique<Listener>();
  const std::vector<float> a = drums(120.0f, 10.0f, 0.3f, 0.05f);
  const std::vector<float> b = drums(120.0f, 10.0f, 0.3f, 0.5f);
  quiet->hear(a.data(), static_cast<int>(a.size()));
  loud->hear(b.data(), static_cast<int>(b.size()));
  TEST_ASSERT_TRUE(quiet->music().playing && loud->music().playing);
  TEST_ASSERT_FLOAT_WITHIN(0.05f, quiet->music().phase, loud->music().phase);
  for (int band = 0; band < Music::kBands; band++) {
    TEST_ASSERT_FLOAT_WITHIN(0.15f, quiet->music().bands[band], loud->music().bands[band]);
  }
}

void test_listener_is_not_fooled_by_noise_or_silence() {
  Random random(9);
  for (const float loudness : {0.0f, 0.00001f, 0.01f, 1.0f}) {
    const auto listener = std::make_unique<Listener>();
    std::vector<float> sound(Listener::kSampleRate / 10);
    for (int i = 0; i < 300; i++) {
      for (float& sample : sound) sample = random.between(-loudness, loudness);
      listener->hear(sound.data(), static_cast<int>(sound.size()));
      if (i > 20) TEST_ASSERT_FALSE(listener->music().playing);
    }
  }
}

void test_listener_ignores_electrical_ticks() {
  // WiFi can put ten ticks a second on an analogue input. They are regular, but they aren't music.
  Random random(4);
  const auto listener = std::make_unique<Listener>(-48.0f);
  std::vector<float> sound(Listener::kSampleRate * 20);
  for (size_t i = 0; i < sound.size(); i++) {
    const float size = i % 1638 < 48 ? 0.02f : 0.004f;
    sound[i] = random.between(-size, size);
  }
  for (size_t at = 0; at + 160 <= sound.size(); at += 160) {
    listener->hear(&sound[at], 160);
    TEST_ASSERT_FALSE(listener->music().playing);
  }
}

void test_listener_notices_the_end_of_a_song() {
  const auto listener = std::make_unique<Listener>();
  const std::vector<float> sound = drums(120.0f, 12.0f, 0.3f);
  listener->hear(sound.data(), static_cast<int>(sound.size()));
  TEST_ASSERT_TRUE(listener->music().playing);
  const std::vector<float> silence(Listener::kSampleRate * 3);
  listener->hear(silence.data(), static_cast<int>(silence.size()));
  TEST_ASSERT_FALSE(listener->music().playing);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, listener->music().pulse());
}

void test_band_heights_follow_the_pitch() {
  for (const float pitch : {100.0f, 1000.0f, 5000.0f}) {
    const auto listener = std::make_unique<Listener>();
    std::vector<float> sound(Listener::kSampleRate * 2);
    for (size_t i = 0; i < sound.size(); i++) {
      sound[i] = 0.1f * std::sin(2.0f * kPi * fract(pitch * static_cast<float>(i) / Listener::kSampleRate));
    }
    listener->hear(sound.data(), static_cast<int>(sound.size()));
    // Band n holds the octave from 31.25 Hz times 2 to the n.
    const int expected = static_cast<int>(std::log2(pitch / 31.25f));
    TEST_ASSERT_TRUE(listener->music().bands[expected] > 0.9f);
  }
}

void test_beat_clock_locks_on_without_going_back() {
  BeatClock clock;
  for (int i = 0; i < 1234; i++) clock.advance(Music{}, 0.002f, 1.9f);
  Music music = musicOf(132.0f, 0.1f);
  for (int i = 0; i < 2000; i++) {
    music.phase = fract(music.phase + 0.002f * music.beatsPerSecond);
    TEST_ASSERT_TRUE(clock.advance(music, 0.002f, 1.9f) > 0.0f);
  }
  float off = fract(clock.phase() - music.phase);
  if (off > 0.5f) off -= 1.0f;
  TEST_ASSERT_FLOAT_WITHIN(0.02f, 0.0f, off);
}

void test_every_animation_can_dance() {
  for (int id = 0; id < kAnimationCount; id++) {
    const auto renderer = std::make_unique<Renderer>(7);
    renderer->setTimeOfDay(40000.0f);
    scribble(*renderer);
    bool lit = false;
    for (int i = 0; i < 4000; i++) {
      if (i % 5 == 0) renderer->setMusic(musicOf(140.0f, fract(static_cast<float>(i) * 0.005f * 140.0f / 60.0f)));
      if (i == 3000) renderer->setMusic(Music{});
      renderer->render(sceneFor(static_cast<AnimationId>(id)), 0.005f);
      lit |= !isDark(*renderer);
    }
    TEST_ASSERT_TRUE_MESSAGE(lit, kAnimationNames[id]);
  }
}

void test_music_leaves_the_countdown_alone() {
  const auto still = std::make_unique<Renderer>(7);
  const auto dancing = std::make_unique<Renderer>(7);
  for (const AnimationId id : {AnimationId::NewYearCountdown, AnimationId::Clock, AnimationId::ReadingMode}) {
    for (int i = 0; i < 1000; i++) {
      const float time = 86400.0f - 20.0f + static_cast<float>(i) * 0.01f;
      still->setTimeOfDay(time);
      dancing->setTimeOfDay(time);
      dancing->setMusic(musicOf(150.0f, 0.3f));
      still->render(sceneFor(id), 0.01f);
      dancing->render(sceneFor(id), 0.01f);
      TEST_ASSERT_TRUE_MESSAGE(still->pixels() == dancing->pixels(), animationName(id));
    }
  }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_strips_are_unit_length_and_nodes_agree);
  RUN_TEST(test_directions_match_geometry);
  RUN_TEST(test_every_led_has_its_own_place);
  RUN_TEST(test_known_wiring);
  RUN_TEST(test_cube_corners);
  RUN_TEST(test_hub_is_the_centre);
  RUN_TEST(test_fast_sine);
  RUN_TEST(test_rainbow_wraps_smoothly);
  RUN_TEST(test_pulse_leaves_same_light_at_any_frame_rate);
  RUN_TEST(test_sharp_pulse_traces_one_face);
  RUN_TEST(test_pulse_tip_overlaps_leds);
  RUN_TEST(test_soft_front_fills_leds_completely);
  RUN_TEST(test_candy_cane_bursts_mix_all_colours);
  RUN_TEST(test_pulse_field_survives_overload);
  RUN_TEST(test_every_animation_draws);
  RUN_TEST(test_moving_edges_are_soft);
  RUN_TEST(test_waves_stay_lit_when_left_on);
  RUN_TEST(test_power_off_and_on_restores_reading_mode);
  RUN_TEST(test_still_picture_is_not_resent);
  RUN_TEST(test_change_passes_through_black);
  RUN_TEST(test_led_encoding_is_accurate_at_every_level);
  RUN_TEST(test_four_chains_are_interleaved);
  RUN_TEST(test_current_limit);
  RUN_TEST(test_scene_survives_packing);
  RUN_TEST(test_cycle_follows_playlist_across_clock_wrap);
  RUN_TEST(test_choosing_stops_the_cycle_and_restarts);
  RUN_TEST(test_particles_settle_into_a_shape);
  RUN_TEST(test_fast_square_root);
  RUN_TEST(test_animations_are_found_by_exact_name);
  RUN_TEST(test_seasons_start_and_end_on_the_right_days);
  RUN_TEST(test_season_picks_the_playlist);
  RUN_TEST(test_solid_cubes_cover_the_wall);
  RUN_TEST(test_cube_zip_visits_every_cube_evenly);
  RUN_TEST(test_button_skips_the_test_pattern_and_drawing);
  RUN_TEST(test_drawing_takes_over_and_gives_back);
  RUN_TEST(test_every_touch_lights_something);
  RUN_TEST(test_brush_covers_and_erases);
  RUN_TEST(test_drawing_survives_saving);
  RUN_TEST(test_draw_messages);
  RUN_TEST(test_strokes_reach_the_leds);
  RUN_TEST(test_daylight_has_no_jumps);
  RUN_TEST(test_depth_is_consistent);
  RUN_TEST(test_distance_field);
  RUN_TEST(test_clock_face);
  RUN_TEST(test_clock_reads_correctly);
  RUN_TEST(test_snake_eats_and_starts_again);
  RUN_TEST(test_every_animation_survives_odd_frame_times);
  RUN_TEST(test_countdown_takes_over_and_gives_back);
  RUN_TEST(test_countdown_respects_people);
  RUN_TEST(test_light_show_on_demand);
  RUN_TEST(test_light_show_on_demand_gives_way_to_the_real_one);
  RUN_TEST(test_light_show_on_demand_ignores_the_clock);
  RUN_TEST(test_countdown_is_only_at_new_year);
  RUN_TEST(test_countdown_also_runs_for_sydney);
  RUN_TEST(test_full_brightness_on_new_years_night);
  RUN_TEST(test_countdown_keeps_time);
  RUN_TEST(test_numerals_show_in_their_own_second);
  RUN_TEST(test_countdown_is_easy_on_the_power_supply);
  RUN_TEST(test_midnight_show_parts_are_in_order);
  RUN_TEST(test_midnight_show_ends_in_glitter);
  RUN_TEST(test_midnight_show_glides);
  RUN_TEST(test_party_mode);
  RUN_TEST(test_party_mode_and_interruptions);
  RUN_TEST(test_random_commands_never_leave_it_stuck);
  RUN_TEST(test_show_patterns_glide_and_loop);
  RUN_TEST(test_listener_finds_the_beat);
  RUN_TEST(test_listener_ignores_the_volume);
  RUN_TEST(test_listener_is_not_fooled_by_noise_or_silence);
  RUN_TEST(test_listener_ignores_electrical_ticks);
  RUN_TEST(test_listener_notices_the_end_of_a_song);
  RUN_TEST(test_band_heights_follow_the_pitch);
  RUN_TEST(test_beat_clock_locks_on_without_going_back);
  RUN_TEST(test_every_animation_can_dance);
  RUN_TEST(test_music_leaves_the_countdown_alone);
  return UNITY_END();
}
