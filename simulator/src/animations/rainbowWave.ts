import { Animation } from './base';
import { RGB } from '../types';
import { graph } from '../graph';

const ANIMATION_DURATION = 30000;

// HSV to RGB conversion
function hsvToRgb(h: number, s: number, v: number): RGB {
  h = h % 360;
  const c = v * s;
  const x = c * (1 - Math.abs((h / 60) % 2 - 1));
  const m = v - c;

  let r = 0, g = 0, b = 0;
  if (h < 60) { r = c; g = x; }
  else if (h < 120) { r = x; g = c; }
  else if (h < 180) { g = c; b = x; }
  else if (h < 240) { g = x; b = c; }
  else if (h < 300) { r = x; b = c; }
  else { r = c; b = x; }

  return {
    r: Math.round((r + m) * 255),
    g: Math.round((g + m) * 255),
    b: Math.round((b + m) * 255),
  };
}

type WaveDirection = 'horizontal' | 'vertical' | 'circular' | 'pinwheel';

export class RainbowWave extends Animation {
  private direction: WaveDirection = 'horizontal';
  private directions: WaveDirection[] = ['horizontal', 'vertical', 'circular', 'pinwheel'];
  private directionIndex = 0;

  constructor() {
    super('Rainbow Wave');
  }

  activate(): void {
    super.activate();
    this.directionIndex = (this.directionIndex + 1) % this.directions.length;
    this.direction = this.directions[this.directionIndex];
  }

  render(leds: RGB[]): void {
    const now = performance.now();
    const animationDuration = now - this.activationTime;

    // Fade in/out
    let value = 200;
    if (animationDuration < 1000) {
      value = Math.round((animationDuration / 1000) * 200);
    } else if (animationDuration > ANIMATION_DURATION - 1000) {
      value = Math.round(((ANIMATION_DURATION - animationDuration) / 1000) * 200);
    }

    const hueShift = (1 - animationDuration / ANIMATION_DURATION) * (this.direction === 'circular' ? 2500 : 500);
    const centerNode = graph.nodes[graph.starburstNode];

    // Find max distance for circular mode
    let maxDistance = 0;
    if (this.direction === 'circular' || this.direction === 'pinwheel') {
      for (const strip of graph.strips) {
        for (const led of strip.ledCoordinates) {
          const dx = centerNode.x - led.x;
          const dy = centerNode.y - led.y;
          maxDistance = Math.max(maxDistance, Math.sqrt(dx * dx + dy * dy));
        }
      }
    }

    for (const strip of graph.strips) {
      for (const led of strip.ledCoordinates) {
        let baseHue = 0;

        switch (this.direction) {
          case 'horizontal':
            baseHue = ((led.x + hueShift) / 105) * 360; // xLimit approximation
            break;
          case 'vertical':
            baseHue = ((led.y + hueShift) / 135) * 360; // yLimit approximation
            break;
          case 'circular': {
            const dx = centerNode.x - led.x;
            const dy = centerNode.y - led.y;
            const dist = Math.sqrt(dx * dx + dy * dy);
            baseHue = (dist / maxDistance) * 360;
            break;
          }
          case 'pinwheel': {
            const dx = centerNode.x - led.x;
            const dy = centerNode.y - led.y;
            const dist = Math.sqrt(dx * dx + dy * dy);
            const angle = Math.atan2(dy, dx) * 180 / Math.PI;
            baseHue = angle + hueShift + dist;
            break;
          }
        }

        const color = hsvToRgb((baseHue + hueShift) % 360, 1, value / 255);
        leds[led.globalIndex] = color;
      }
    }

    this.lastRender = now;
  }
}
