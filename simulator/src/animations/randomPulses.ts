import { FadingAnimation } from './base';
import { RGB, rainbowColors, NODE_COUNT } from '../types';
import { graph } from '../graph';
import { ripples } from './ripple';

const PULSE_INTERVAL = 2000;

export class RandomPulses extends FadingAnimation {
  private lastPulse = 0;
  private lastColorIndex = 0;
  private lastPulseNode: number | null = null;

  constructor() {
    super('Random Pulses', 2);
  }

  activate(): void {
    super.activate();
    this.lastPulse = 0;
    this.lastColorIndex = 0;
    this.lastPulseNode = null;

    // Reset all ripples
    for (const ripple of ripples) {
      ripple.state = 'dead';
    }
  }

  render(leds: RGB[]): void {
    const now = performance.now();

    // Apply fade
    this.postRender(leds);

    // Advance existing ripples
    for (const ripple of ripples) {
      if (ripple.state !== 'dead') {
        ripple.advance(leds);
      }
    }

    // Fire new pulses
    if (now - this.lastPulse > PULSE_INTERVAL) {
      this.lastPulse = now;
      this.lastColorIndex = (this.lastColorIndex + 1) % rainbowColors.length;
      const color = rainbowColors[this.lastColorIndex];

      // Pick a random non-border node
      let nodeIndex = Math.floor(Math.random() * NODE_COUNT);
      let attempts = 0;
      while (
        (nodeIndex === this.lastPulseNode || graph.nodes[nodeIndex].borderNode) &&
        attempts < 50
      ) {
        nodeIndex = Math.floor(Math.random() * NODE_COUNT);
        attempts++;
      }
      this.lastPulseNode = nodeIndex;

      const node = graph.nodes[nodeIndex];

      // Fire ripples in all available directions
      for (let dir = 0; dir < 6; dir++) {
        if (node.strips[dir]) {
          // Find a dead ripple to use
          for (const ripple of ripples) {
            if (ripple.state === 'dead') {
              const speed = 0.3 + Math.random() * 0.1;
              ripple.start(node, dir, color, speed, 3000, 'feisty');
              break;
            }
          }
        }
      }
    }

    this.lastRender = now;
  }
}
