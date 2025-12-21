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

    // Wave movement
    float waveShift = fmap(animationDuration, 0, animationChangeTime, 0, 1000);

    for (auto &strip : graph.strips) {
      for (auto &led : strip.ledCoordinates) {
        // Horizontal wave pattern with narrower bands
        float wavePosition = led.x * 0.12 + waveShift * 0.06;

        // Sine wave with sharper transitions (less blending)
        float sineWave = sin(wavePosition);
        // Cube the sine to make transitions sharper
        float sharpWave = sineWave * sineWave * sineWave;
        byte blendFactor = (sharpWave + 1.0) * 127.5;

        // Smooth blend between green and red
        CRGB color = blend(CRGB(0, 180, 0), CRGB(180, 0, 0), blendFactor);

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
