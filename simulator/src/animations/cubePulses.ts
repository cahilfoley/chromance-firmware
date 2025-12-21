import { FadingAnimation } from './base'
import { RGB, rainbowColors } from '../types'
import { graph } from '../graph'
import { ripples } from './ripple'

const PULSE_INTERVAL = 2000

export class CubePulses extends FadingAnimation {
  private lastPulse = 0
  private lastColorIndex = 0
  private lastPulseNode: number | null = null

  constructor() {
    super('Cube Pulses', 2)
  }

  activate(): void {
    super.activate()
    this.lastPulse = 0
    this.lastColorIndex = 0
    this.lastPulseNode = null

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

    // Fire new pulses from cube nodes
    if (now - this.lastPulse > PULSE_INTERVAL) {
      this.lastPulse = now
      this.lastColorIndex = (this.lastColorIndex + 1) % rainbowColors.length
      const color = rainbowColors[this.lastColorIndex]

      // Pick a random cube node
      const cubeNodes = graph.cubeNodes
      let nodeIndex = cubeNodes[Math.floor(Math.random() * cubeNodes.length)]
      let attempts = 0
      while (nodeIndex === this.lastPulseNode && attempts < 20) {
        nodeIndex = cubeNodes[Math.floor(Math.random() * cubeNodes.length)]
        attempts++
      }
      this.lastPulseNode = nodeIndex

      const node = graph.nodes[nodeIndex]
      const behavior = Math.random() < 0.5 ? 'alwaysTurnsLeft' : 'alwaysTurnsRight'

      // Fire ripples in all available directions
      for (let dir = 0; dir < 6; dir++) {
        if (node.strips[dir]) {
          // Find a dead ripple to use
          for (const ripple of ripples) {
            if (ripple.state === 'dead') {
              ripple.start(node, dir, color, 0.35, 2000, behavior)
              break
            }
          }
        }
      }
    }

    this.lastRender = now
  }
}
