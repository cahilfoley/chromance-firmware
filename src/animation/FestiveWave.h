#ifndef FestiveWave_h
#define FestiveWave_h

#include "animation/base/Animation.h"
#include "config.h"
#include "helpers.h"

class FestiveWave : public Animation {
 public:
  FestiveWave() : Animation("Festive Wave", FESTIVE_WAVE) { includeInAutoCycle = false; }

  void activate() {
    lastActivationTime = millis();
    auto centerNode = &graph.nodes[starburstNode];
    maxDistanceFromCenter = sqrt(centerNode->x * centerNode->x + centerNode->y * centerNode->y);
  }

  bool render(CRGB leds[TOTAL_LEDS]) {
    Animation::render(leds);
    unsigned long now = millis();

    // Fade the brightness in and out at the start and end of the animation
    byte value = 220;
    int animationDuration = (now - lastActivationTime);
    if (animationDuration < 1000) {
      value = map(animationDuration, 0, 1000, 0, 220);
    } else if (animationDuration > animationChangeTime) {
      value = 0;
    } else if (animationDuration > animationChangeTime - 1000) {
      value = map(animationDuration, animationChangeTime - 1000, animationChangeTime + 1, 220, 0);
    }

    // Slower wave movement for a more relaxed festive feel
    int waveShift = map(animationDuration, 0, animationChangeTime, 800, 0);

    for (auto &strip : graph.strips) {
      for (auto &led : strip.ledCoordinates) {
        // Use a diagonal wave pattern
        int wavePosition = led.x + led.y + waveShift;

        // Create alternating red and green bands with smooth transitions
        float sineWave = sin(wavePosition * 0.03);

        // Map sine wave to color blend between red and green
        CRGB color;
        if (sineWave > 0.3) {
          // Red zone
          byte intensity = map(sineWave * 100, 30, 100, 150, 255);
          color = CRGB(scale8(255, intensity), 0, 0);
        } else if (sineWave < -0.3) {
          // Green zone
          byte intensity = map(abs(sineWave) * 100, 30, 100, 150, 255);
          color = CRGB(0, scale8(255, intensity), 0);
        } else {
          // Transition zone - add some white/gold sparkle
          byte blendFactor = map(sineWave * 100, -30, 30, 0, 255);
          color = blend(CRGB(0, 200, 0), CRGB(200, 0, 0), blendFactor);
          // Add a touch of warmth in transition zones
          color += CRGB(30, 20, 5);
        }

        // Apply brightness
        color.nscale8(value);
        leds[led.globalIndex] = color;
      }
    }

    return true;
  };

 private:
  unsigned long lastActivationTime = 0;
  int maxDistanceFromCenter;
};

#endif
