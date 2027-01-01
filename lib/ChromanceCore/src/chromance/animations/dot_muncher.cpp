#include "chromance/animations/dot_muncher.h"

#include <algorithm>
#include <cmath>

#include "chromance/strip_graph.h"
#include "chromance/theme.h"

namespace chromance {
namespace {

constexpr float kPitches = static_cast<float>(kPitchesPerStrip);
constexpr float kMuncherSpeed = 20.0f;  // pitches per second
constexpr float kGhostSpeed = 16.5f;
constexpr float kScaredSpeed = 9.0f;
constexpr float kPowerSeconds = 6.0f;
constexpr int kDotAt[] = {1, 5, 8, 12};  // LEDs from the top

constexpr Color kYellow = Color(1.0f, 0.78f, 0.0f);
constexpr Color kDot = Color(0.3f, 0.22f, 0.16f);
constexpr Color kGhostColors[] = {Color(1.0f, 0.0f, 0.06f), Color(0.0f, 0.85f, 0.9f)};
constexpr Color kScared = Color(0.08f, 0.08f, 1.0f);

/// Where everyone has to walk `distance` strips, at most, to get from node to node.
using Distances = std::array<int8_t, kNodeCount>;
constexpr int8_t kFar = 100;

void spread(const Layout& layout, Distances& distances) {
  for (bool changed = true; changed;) {
    changed = false;
    for (const Strip& strip : layout.strips) {
      int8_t& a = distances[strip.topNode];
      int8_t& b = distances[strip.bottomNode];
      if (a > b + 1) a = static_cast<int8_t>(b + 1), changed = true;
      if (b > a + 1) b = static_cast<int8_t>(a + 1), changed = true;
    }
  }
}

}  // namespace

int DotMuncher::nextNode(const Layout& layout, const Walker& walker) {
  return otherEnd(layout.strips[walker.strip], walker.from);
}

template <typename Choose>
void DotMuncher::walk(const Layout& layout, Walker& walker, float pitches, Choose choose) {
  walker.position += pitches;
  while (walker.position >= kPitches) {
    walker.position -= kPitches;
    const int node = nextNode(layout, walker);
    walker.before = walker.strip;
    walker.beforeFrom = walker.from;
    walker.strip = choose(node);
    walker.from = static_cast<int8_t>(node);
  }
}

void DotMuncher::start(Stage& stage) { deal(stage); }

void DotMuncher::placeGhost(Stage& stage, int ghost, int node) {
  Walker& walker = ghosts_[ghost];
  walker = {};
  walker.from = static_cast<int8_t>(node);
  walker.strip = ghostsWay(stage.layout, node, -1, stage.random);
}

void DotMuncher::deal(Stage& stage) {
  dots_.fill((1 << kDotsPerStrip) - 1);
  bigDots_ = {0, 2, 19, 21};
  power_ = since_ = 0.0f;
  mood_ = Mood::Play;
  waiting_.fill(0.0f);
  muncher_ = {};
  muncher_.from = 24;  // the very bottom, far from the ghosts
  muncher_.strip = munchersWay(stage.layout, 24, stage.random);
  placeGhost(stage, 0, 4);
  placeGhost(stage, 1, 5);
}

int8_t DotMuncher::munchersWay(const Layout& layout, int node, Random& random) const {
  // Go for the nearest dot, but stay away from ghosts, unless they are the ones running.
  Distances food;
  Distances danger;
  food.fill(kFar);
  danger.fill(kFar);
  for (int s = 0; s < kStripCount; s++) {
    if (dots_[s] == 0) continue;
    food[layout.strips[s].topNode] = food[layout.strips[s].bottomNode] = 0;
  }
  for (int g = 0; g < kGhosts; g++) {
    if (waiting_[g] > 0.0f) continue;
    Distances& field = power_ > 1.0f ? food : danger;
    field[nextNode(layout, ghosts_[g])] = 0;
    field[ghosts_[g].from] = std::min<int8_t>(field[ghosts_[g].from], 1);
  }
  spread(layout, food);
  spread(layout, danger);

  float best = -1000.0f;
  int8_t way = 0;
  for (const int8_t s : layout.nodes[node].strips) {
    if (s == Node::kNoStrip) continue;
    const int there = otherEnd(layout.strips[s], node);
    float score = -static_cast<float>(food[there]) + (dots_[s] != 0 ? 1.5f : 0.0f) + random.between(0.0f, 0.4f);
    if (danger[there] <= 2) score -= 6.0f * static_cast<float>(3 - danger[there]);
    for (int g = 0; g < kGhosts; g++) {
      if (waiting_[g] <= 0.0f && power_ <= 1.0f && ghosts_[g].strip == s) score -= 30.0f;
    }
    if (score > best) {
      best = score;
      way = s;
    }
  }
  return way;
}

int8_t DotMuncher::ghostsWay(const Layout& layout, int node, int8_t cameFrom, Random& random) const {
  Distances muncher;
  muncher.fill(kFar);
  muncher[nextNode(layout, muncher_)] = 0;
  spread(layout, muncher);
  // They are not very clever: a third of the time any way will do.
  const float sense = power_ > 0.0f ? -1.0f : (random.below(3) == 0 ? 0.0f : 1.0f);
  float best = -1000.0f;
  int8_t way = cameFrom;
  for (const int8_t s : layout.nodes[node].strips) {
    if (s == Node::kNoStrip || s == cameFrom) continue;  // never turn round
    const float score = -sense * static_cast<float>(muncher[otherEnd(layout.strips[s], node)]) + random.between(0.0f, 0.9f);
    if (score > best) {
      best = score;
      way = s;
    }
  }
  return way;
}

void DotMuncher::drawWalker(const Layout& layout, Frame& frame, const Walker& walker, const Color& color, float size) {
  const auto draw = [&](int8_t strip, int from, float position) {
    for (int i = 0; i < kLedsPerStrip; i++) {
      const float shape = smooth(1.25f * (1.0f - std::fabs(static_cast<float>(i + 1) - position) / size));
      if (shape <= 0.0f) continue;
      Color& pixel = frame[ledFrom(layout.strips[strip], from, i)];
      pixel = mixLight(pixel, color, shape);
    }
  };
  draw(walker.strip, walker.from, walker.position);
  if (walker.before >= 0 && walker.position < size) draw(walker.before, walker.beforeFrom, kPitches + walker.position);
}

void DotMuncher::render(Stage& stage, Frame& frame, float dt) {
  const Layout& layout = stage.layout;
  since_ += dt;
  chomp_ = fract(chomp_ + dt * 3.6f);

  if (mood_ == Mood::Play) {
    power_ = std::max(power_ - dt, 0.0f);
    walk(layout, muncher_, kMuncherSpeed * dt, [&](int node) {
      for (int8_t& big : bigDots_) {
        if (big != node) continue;
        big = -1;
        power_ = kPowerSeconds;
      }
      return munchersWay(layout, node, stage.random);
    });
    // Eat what is under it.
    const Strip& strip = layout.strips[muncher_.strip];
    for (int d = 0; d < kDotsPerStrip; d++) {
      const int fromTop = strip.topNode == muncher_.from ? kDotAt[d] : kLedsPerStrip - 1 - kDotAt[d];
      if (std::fabs(static_cast<float>(fromTop + 1) - muncher_.position) < 1.0f) {
        dots_[muncher_.strip] = static_cast<uint8_t>(dots_[muncher_.strip] & ~(1 << d));
      }
    }

    for (int g = 0; g < kGhosts; g++) {
      if (waiting_[g] > 0.0f) {
        waiting_[g] -= dt;
        if (waiting_[g] <= 0.0f) placeGhost(stage, g, kHubNode);
        continue;
      }
      Walker& ghost = ghosts_[g];
      walk(layout, ghost, (power_ > 0.0f ? kScaredSpeed : kGhostSpeed) * dt,
           [&](int node) { return ghostsWay(layout, node, ghost.strip, stage.random); });
      if (ghost.strip != muncher_.strip) continue;
      const float there = ghost.from == muncher_.from ? ghost.position : kPitches - ghost.position;
      if (std::fabs(there - muncher_.position) > 1.8f) continue;
      if (power_ > 0.0f) {
        waiting_[g] = 3.0f;
      } else {
        mood_ = Mood::Caught;
        since_ = 0.0f;
      }
    }
    if (mood_ == Mood::Play && std::all_of(dots_.begin(), dots_.end(), [](uint8_t d) { return d == 0; })) {
      mood_ = Mood::Won;
      since_ = 0.0f;
    }
  } else if (since_ > 2.4f) {
    deal(stage);
  }

  // The maze glows blue, and flashes when it has been cleared.
  const float flash = mood_ == Mood::Won ? 0.5f - 0.5f * sinTurns(since_ * 2.0f + 0.25f) : 0.0f;
  frame.fill(mix(Color(0.0f, 0.0f, 0.13f), Color(0.5f, 0.55f, 1.0f), flash * smooth((2.4f - since_) * 3.0f)));
  for (int s = 0; s < kStripCount; s++) {
    for (int d = 0; d < kDotsPerStrip; d++) {
      if ((dots_[s] >> d & 1) != 0) frame[layout.strips[s].ledFromTop(kDotAt[d])] = kDot;
    }
  }
  const float throb = 0.55f + 0.45f * sinTurns(chomp_);
  for (const int8_t big : bigDots_) {
    if (big < 0) continue;
    for (const int8_t s : layout.nodes[big].strips) {
      if (s != Node::kNoStrip) frame[ledFrom(layout.strips[s], big, 0)] = Color(1.0f, 0.75f, 0.6f) * throb;
    }
  }

  const float leaving = mood_ == Mood::Play ? 0.0f : clamp01(since_ * 0.7f);
  for (int g = 0; g < kGhosts; g++) {
    if (waiting_[g] > 0.0f || leaving >= 1.0f) continue;
    Color color = kGhostColors[g];
    if (power_ > 0.0f) {
      // They flicker when their fright wears off.
      const float wearing = power_ < 2.0f ? 0.5f + 0.5f * sinTurns(power_ * 2.5f) : 0.0f;
      color = mix(kScared, palette::kWhite, 0.8f * wearing);
    }
    drawWalker(layout, frame, ghosts_[g], color * (1.0f - leaving), 2.6f);
  }
  // Its mouth opens and shuts. When caught, it shrinks away.
  const float size = (2.7f + 0.9f * sinTurns(chomp_)) * (mood_ == Mood::Caught ? 1.0f - clamp01(since_ * 0.8f) : 1.0f);
  if (size > 0.05f) drawWalker(layout, frame, muncher_, kYellow, size + (power_ > 0.0f ? 0.8f : 0.0f));
}

}  // namespace chromance
