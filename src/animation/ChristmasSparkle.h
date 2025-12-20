#ifndef ChristmasSparkle_h
#define ChristmasSparkle_h

#include "animation/base/FadingAnimation.h"
#include "config.h"
#include "helpers.h"
#include "system/Graph.h"

const byte numberOfSparkles = STRIP_COUNT;

enum SparkleState { sparkleDead, sparkleGrowing, sparkleFading };

struct Sparkle {
  byte index;
  float progress;
  byte targetBrightness;
  int delay;
  SparkleState state;
  Strip *strip;
  byte colorIndex;
};

// The distance from the end of each strip that a sparkle cannot be placed
#define SPARKLE_STRIP_END_BUFFER 1

// The rates at which sparkles will grow and fade (faster than stars for more energy)
#define SPARKLE_GROWTH_RATE 0.0004
#define SPARKLE_DECAY_RATE 0.0003

// The max delay between a sparkle fading out and being reactivated
#define SPARKLE_REACTIVATION_MAX_DELAY 8000

// The max delay between a sparkle reaching full brightness and starting to fade
#define SPARKLE_DECAY_MAX_DELAY 200

// The min and max range for sparkle target brightness
#define SPARKLE_MIN_TARGET_BRIGHTNESS 80
#define SPARKLE_MAX_TARGET_BRIGHTNESS 255

class ChristmasSparkle : public FadingAnimation {
 public:
  ChristmasSparkle() : FadingAnimation("Christmas Sparkle", CHRISTMAS_SPARKLE, 3) {
    includeInAutoCycle = false;  // Only enabled during Christmas mode
  }

  void activate() {
    FadingAnimation::activate();

    for (byte i = 0; i < numberOfSparkles; i++) {
      byte targetBrightness = random16(SPARKLE_MIN_TARGET_BRIGHTNESS, SPARKLE_MAX_TARGET_BRIGHTNESS);
      byte stripIndex = i % STRIP_COUNT;
      byte pixelIndex = random8(SPARKLE_STRIP_END_BUFFER, STRIP_LED_COUNT - SPARKLE_STRIP_END_BUFFER);
      int delay = random16(SPARKLE_REACTIVATION_MAX_DELAY);
      byte colorIndex = random8(christmasColorCount);
      sparkles[i] = {pixelIndex, 0, targetBrightness, delay, sparkleGrowing, &graph.strips[stripIndex], colorIndex};
    }

    lastRender = millis();
  }

  void preRender(CRGB leds[TOTAL_LEDS]) {
    FadingAnimation::preRender(leds);
    unsigned long now = millis();
    unsigned long timeSinceLastRender = now - lastRender;

    for (byte i = 0; i < numberOfSparkles; i++) {
      switch (sparkles[i].state) {
        case sparkleGrowing:
          if (sparkles[i].delay > 0) {
            sparkles[i].delay -= timeSinceLastRender;
          } else if (sparkles[i].progress >= 1) {
            sparkles[i].state = sparkleFading;
            sparkles[i].delay = random16(SPARKLE_DECAY_MAX_DELAY);
          } else {
            sparkles[i].progress = min(sparkles[i].progress + timeSinceLastRender * SPARKLE_GROWTH_RATE, 1.0);
          }
          break;

        case sparkleFading:
          if (sparkles[i].delay > 0) {
            sparkles[i].delay -= timeSinceLastRender;
          } else if (sparkles[i].progress <= 0) {
            sparkles[i].state = sparkleDead;
          } else {
            sparkles[i].progress = max(sparkles[i].progress - timeSinceLastRender * SPARKLE_DECAY_RATE, 0.0);
          }
          break;

        case sparkleDead:
          sparkles[i].state = sparkleGrowing;
          sparkles[i].delay = random16(SPARKLE_REACTIVATION_MAX_DELAY);
          sparkles[i].index = random8(SPARKLE_STRIP_END_BUFFER, STRIP_LED_COUNT - SPARKLE_STRIP_END_BUFFER);
          sparkles[i].colorIndex = random8(christmasColorCount);
          sparkles[i].targetBrightness = random16(SPARKLE_MIN_TARGET_BRIGHTNESS, SPARKLE_MAX_TARGET_BRIGHTNESS);
          break;
      }
    }
  }

  bool render(CRGB leds[TOTAL_LEDS]) {
    FadingAnimation::render(leds);
    unsigned long now = millis();

    for (auto &sparkle : sparkles) {
      byte value = round(fmap(fmin(fmax(sparkle.progress, 0.0), 1.0), 0.0, 1.0, 0, sparkle.targetBrightness));
      CRGB color = christmasColors[sparkle.colorIndex];
      leds[sparkle.strip->ledCoordinates[sparkle.index].globalIndex].setRGB(
          map(value, 0, 255, 0, color.r), map(value, 0, 255, 0, color.g), map(value, 0, 255, 0, color.b));
    }

    lastRender = now;
    return true;
  };

 private:
  Sparkle sparkles[numberOfSparkles];
  unsigned long lastRender;
};

#endif
