import { FadingAnimation } from './base'
import { RGB, rainbowColors } from '../types'
import { graph } from '../graph'
import { ripples } from './ripple'

const PULSE_INTERVAL = 2000

export class StarburstPulses extends FadingAnimation {
  private lastPulse = 0
  private lastColorIndex = 0

  constructor() {
    super('Starbursts', 2)
  }

  activate(): void {
    super.activate()
    this.lastPulse = 0
    this.lastColorIndex = 0

    // Reset all ripples
    for (const ripple of ripples) {
      ripple.state = 'dead'
    }
  }

  render(leds: RGB[]): void {
    const now = performance.now()

    // Apply fade
    this.postRender(leds)

    // Advance existing ripples
    for (const ripple of ripples) {
      if (ripple.state !== 'dead') {
        ripple.advance(leds)
      }
    }

    // Fire new pulses from starburst node
    if (now - this.lastPulse > PULSE_INTERVAL) {
      this.lastPulse = now

      const node = graph.nodes[graph.starburstNode]
      const behavior = 'alwaysTurnsRight'

      // Fire ripples in all 6 directions with different colors
      for (let dir = 0; dir < 6; dir++) {
        // Find a dead ripple to use
        for (const ripple of ripples) {
          if (ripple.state === 'dead') {
            const color = rainbowColors[(this.lastColorIndex + dir) % rainbowColors.length]
            ripple.start(node, dir, color, 0.4, 1800, behavior)
            break
          }
        }
      }

      this.lastColorIndex = (this.lastColorIndex + 1) % rainbowColors.length
    }

    this.lastRender = now
  }
}
