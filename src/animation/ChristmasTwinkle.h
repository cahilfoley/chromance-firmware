#ifndef ChristmasTwinkle_h
#define ChristmasTwinkle_h

#include "animation/base/Animation.h"
#include "config.h"
#include "helpers.h"
#include "system/Graph.h"

// Christmas lights that stay mostly on and occasionally twinkle
// Simulates classic Christmas string lights

struct ChristmasLight {
  byte colorIndex;
  byte baseBrightness;
  float twinklePhase;
  float twinkleSpeed;
  bool isTwinkling;
  int twinkleCountdown;
};

// How often lights randomly start twinkling (lower = more frequent)
#define TWINKLE_CHANCE 500
// Duration of a twinkle cycle in milliseconds
#define TWINKLE_DURATION 400
// Base brightness for lights (they stay mostly on)
#define LIGHT_BASE_BRIGHTNESS 180
// Random variance in base brightness
#define LIGHT_BRIGHTNESS_VARIANCE 50
// Minimum brightness during twinkle dip
#define TWINKLE_MIN_BRIGHTNESS 40

class ChristmasTwinkle : public Animation {
 public:
  ChristmasTwinkle() : Animation("Christmas Twinkle", CHRISTMAS_TWINKLE) { includeInAutoCycle = false; }

  void activate() {
    // Initialize each LED as a Christmas light with a random color
    for (int i = 0; i < TOTAL_LEDS; i++) {
      lights[i].colorIndex = random8(christmasColorCount);
      lights[i].baseBrightness = LIGHT_BASE_BRIGHTNESS + random8(LIGHT_BRIGHTNESS_VARIANCE) - LIGHT_BRIGHTNESS_VARIANCE / 2;
      lights[i].twinklePhase = 0;
      lights[i].twinkleSpeed = 0.003 + float(random8(20)) / 10000.0;
      lights[i].isTwinkling = false;
      lights[i].twinkleCountdown = random16(5000);  // Stagger initial twinkles
    }
    lastRender = millis();
  }

  bool render(CRGB leds[TOTAL_LEDS]) {
    unsigned long now = millis();
    unsigned long timeSinceLastRender = now - lastRender;

    for (int i = 0; i < TOTAL_LEDS; i++) {
      ChristmasLight &light = lights[i];

      // Random chance to start twinkling
      if (!light.isTwinkling) {
        light.twinkleCountdown -= timeSinceLastRender;
        if (light.twinkleCountdown <= 0) {
          light.isTwinkling = true;
          light.twinklePhase = 0;
          light.twinkleCountdown = random16(3000, 8000);  // Time until next twinkle
        }
      }

      byte brightness = light.baseBrightness;

      if (light.isTwinkling) {
        light.twinklePhase += timeSinceLastRender * light.twinkleSpeed;

        if (light.twinklePhase >= 1.0) {
          // Twinkle complete
          light.isTwinkling = false;
          light.twinklePhase = 0;
        } else {
          // Sine wave twinkle - dips down and back up
          float twinkleFactor = sin(light.twinklePhase * PI);
          brightness = light.baseBrightness - (light.baseBrightness - TWINKLE_MIN_BRIGHTNESS) * twinkleFactor;
        }
      }

      // Apply the color with calculated brightness
      CRGB color = christmasColors[light.colorIndex];
      leds[i].setRGB(scale8(color.r, brightness), scale8(color.g, brightness), scale8(color.b, brightness));
    }

    lastRender = now;
    return true;
  };

 private:
  ChristmasLight lights[TOTAL_LEDS];
  unsigned long lastRender;
};

#endif
