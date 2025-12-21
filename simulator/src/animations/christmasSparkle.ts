import { FadingAnimation } from './base'
import { RGB, christmasColors, STRIP_COUNT, STRIP_LED_COUNT } from '../types'
import { graph } from '../graph'

interface Sparkle {
  stripIndex: number
  ledIndex: number
  progress: number
  targetBrightness: number
  delay: number
  state: 'growing' | 'fading' | 'dead'
  colorIndex: number
}

const SPARKLE_GROWTH_RATE = 0.0004
const SPARKLE_DECAY_RATE = 0.0003
const SPARKLE_REACTIVATION_MAX_DELAY = 8000
const SPARKLE_DECAY_MAX_DELAY = 200
const SPARKLE_MIN_BRIGHTNESS = 80
const SPARKLE_MAX_BRIGHTNESS = 255

export class ChristmasSparkle extends FadingAnimation {
  private sparkles: Sparkle[] = []

  constructor() {
    super('Christmas Sparkle', 3)
  }

  activate(): void {
    super.activate()

    this.sparkles = []
    for (let i = 0; i < STRIP_COUNT; i++) {
      this.sparkles.push({
        stripIndex: i,
        ledIndex: 1 + Math.floor(Math.random() * (STRIP_LED_COUNT - 2)),
        progress: 0,
        targetBrightness:
          SPARKLE_MIN_BRIGHTNESS +
          Math.random() * (SPARKLE_MAX_BRIGHTNESS - SPARKLE_MIN_BRIGHTNESS),
        delay: Math.random() * SPARKLE_REACTIVATION_MAX_DELAY,
        state: 'growing',
        colorIndex: Math.floor(Math.random() * christmasColors.length),
      })
    }
  }

  render(leds: RGB[]): void {
    const now = performance.now()
    const timeSinceLastRender = now - this.lastRender

    // Apply fade
    this.postRender(leds)

    // Update and render sparkles
    for (const sparkle of this.sparkles) {
      switch (sparkle.state) {
        case 'growing':
          if (sparkle.delay > 0) {
            sparkle.delay -= timeSinceLastRender
          } else if (sparkle.progress >= 1) {
            sparkle.state = 'fading'
            sparkle.delay = Math.random() * SPARKLE_DECAY_MAX_DELAY
          } else {
            sparkle.progress = Math.min(
              sparkle.progress + timeSinceLastRender * SPARKLE_GROWTH_RATE,
              1.0
            )
          }
          break

        case 'fading':
          if (sparkle.delay > 0) {
            sparkle.delay -= timeSinceLastRender
          } else if (sparkle.progress <= 0) {
            sparkle.state = 'dead'
          } else {
            sparkle.progress = Math.max(
              sparkle.progress - timeSinceLastRender * SPARKLE_DECAY_RATE,
              0.0
            )
          }
          break

        case 'dead':
          sparkle.state = 'growing'
          sparkle.delay = Math.random() * SPARKLE_REACTIVATION_MAX_DELAY
          sparkle.ledIndex = 1 + Math.floor(Math.random() * (STRIP_LED_COUNT - 2))
          sparkle.colorIndex = Math.floor(Math.random() * christmasColors.length)
          sparkle.targetBrightness =
            SPARKLE_MIN_BRIGHTNESS +
            Math.random() * (SPARKLE_MAX_BRIGHTNESS - SPARKLE_MIN_BRIGHTNESS)
          break
      }

      // Render sparkle
      const strip = graph.strips[sparkle.stripIndex]
      const led = strip.ledCoordinates[sparkle.ledIndex]
      const brightness = Math.round(sparkle.progress * sparkle.targetBrightness)
      const color = christmasColors[sparkle.colorIndex]

      leds[led.globalIndex] = {
        r: Math.round((color.r * brightness) / 255),
        g: Math.round((color.g * brightness) / 255),
        b: Math.round((color.b * brightness) / 255),
      }
    }

    this.lastRender = now
  }
}
