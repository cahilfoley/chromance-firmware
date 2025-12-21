#ifndef CandyCanePulses_h
#define CandyCanePulses_h

#include "animation/base/RippleBasedAnimation.h"
#include "config.h"

// Red and green colors for festive pulses
const byte festiveColorCount = 2;
const CRGB festivePulseColors[festiveColorCount] = {
    CRGB(255, 0, 0),  // Red
    CRGB(0, 255, 0),  // Green
};

class CandyCanePulses : public RippleBasedAnimation {
 public:
  CandyCanePulses() : RippleBasedAnimation("Candy Cane Pulses", CANDY_CANE_PULSES) {
    includeInAutoCycle = false;  // Only enabled during Christmas mode
  }

  void preRender(CRGB leds[TOTAL_LEDS]) {
    RippleBasedAnimation::preRender(leds);

    unsigned long now = millis();
    if (now - lastPulse <= pulseInterval) return;

    lastPulse = now;
    lastColorIndex = (lastColorIndex + 1) % festiveColorCount;
    auto baseColor = &festivePulseColors[lastColorIndex];

    auto node = &graph.nodes[random(NODE_COUNT)];
    byte loopProtection = 0;
    while ((node == lastPulseNode || node->borderNode) && loopProtection++ < 50) {
      node = &graph.nodes[random8(NODE_COUNT)];
    }

    lastPulseNode = node;

    for (byte direction = 0; direction < 6; direction++) {
      if (node->strips[direction] != nullptr) {
        for (int rippleIndex = 0; rippleIndex < numberOfRipples; rippleIndex++) {
          if (ripples[rippleIndex].state == dead) {
            ripples[rippleIndex].start(node, direction, baseColor, float(random8(100)) / 100.0 * .1 + .35, 2500,
                                       feisty);
            break;
          }
        }
      }
    }
  };

 private:
  Node *lastPulseNode;
  byte lastColorIndex = 0;
  unsigned long lastPulse = 0;
  const int pulseInterval = 1500;
};

#endif
