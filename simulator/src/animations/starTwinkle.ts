import { FadingAnimation } from './base'
import { RGB, STRIP_COUNT, STRIP_LED_COUNT, rgb } from '../types'
import { graph } from '../graph'

const STAR_COUNT = STRIP_COUNT
const STAR_STRIP_END_BUFFER = 1
const STAR_GROWTH_RATE = 0.00025
const STAR_DECAY_RATE = 0.00025
const STAR_REACTIVATION_MAX_DELAY = 10000
const STAR_DECAY_MAX_DELAY = 100
const STAR_MIN_TARGET_BRIGHTNESS = 50
const STAR_MAX_TARGET_BRIGHTNESS = 200

// Warm white star color
const starRGB = [255, 244, 229]

type StarState = 'growing' | 'fading' | 'dead'

interface Star {
  index: number
  progress: number
  targetBrightness: number
  delay: number
  state: StarState
  stripIndex: number
}

export class StarTwinkle extends FadingAnimation {
  private stars: Star[] = []
  private lastRenderTime = 0

  constructor() {
    super('Star Twinkle', 2)
  }

  activate(): void {
    super.activate()
    this.stars = []
    this.lastRenderTime = performance.now()

    // Initialize stars - one per strip
    for (let i = 0; i < STAR_COUNT; i++) {
      const pixelIndex =
        STAR_STRIP_END_BUFFER +
        Math.floor(Math.random() * (STRIP_LED_COUNT - 2 * STAR_STRIP_END_BUFFER))
      const targetBrightness =
        STAR_MIN_TARGET_BRIGHTNESS +
        Math.floor(Math.random() * (STAR_MAX_TARGET_BRIGHTNESS - STAR_MIN_TARGET_BRIGHTNESS))
      const delay = Math.floor(Math.random() * STAR_REACTIVATION_MAX_DELAY)

      this.stars.push({
        index: pixelIndex,
        progress: 0,
        targetBrightness,
        delay,
        state: 'growing',
        stripIndex: i % STRIP_COUNT,
      })
    }
  }

  render(leds: RGB[]): void {
    const now = performance.now()
    const timeSinceLastRender = now - this.lastRenderTime

    // Apply fade
    this.postRender(leds)

    // Update star states
    for (const star of this.stars) {
      switch (star.state) {
        case 'growing':
          if (star.delay > 0) {
            star.delay -= timeSinceLastRender
          } else if (star.progress >= 1) {
            star.state = 'fading'
            star.delay = Math.random() * STAR_DECAY_MAX_DELAY
          } else {
            star.progress = Math.min(star.progress + timeSinceLastRender * STAR_GROWTH_RATE, 1.0)
          }
          break

        case 'fading':
          if (star.delay > 0) {
            star.delay -= timeSinceLastRender
          } else if (star.progress <= 0) {
            star.state = 'dead'
          } else {
            star.progress = Math.max(star.progress - timeSinceLastRender * STAR_DECAY_RATE, 0.0)
          }
          break

        case 'dead':
          star.state = 'growing'
          star.delay = Math.random() * STAR_REACTIVATION_MAX_DELAY
          star.index =
            STAR_STRIP_END_BUFFER +
            Math.floor(Math.random() * (STRIP_LED_COUNT - 2 * STAR_STRIP_END_BUFFER))
          star.targetBrightness =
            STAR_MIN_TARGET_BRIGHTNESS +
            Math.floor(Math.random() * (STAR_MAX_TARGET_BRIGHTNESS - STAR_MIN_TARGET_BRIGHTNESS))
          break
      }
    }

    // Render stars
    for (const star of this.stars) {
      const strip = graph.strips[star.stripIndex]
      if (strip && star.index < strip.ledCoordinates.length) {
        const ledIndex = strip.ledCoordinates[star.index].globalIndex
        const clampedProgress = Math.min(Math.max(star.progress, 0), 1)
        const value = Math.round(clampedProgress * star.targetBrightness)

        leds[ledIndex] = rgb(
          Math.floor((value / 255) * starRGB[0]),
          Math.floor((value / 255) * starRGB[1]),
          Math.floor((value / 255) * starRGB[2])
        )
      }
    }

    this.lastRenderTime = now
    this.lastRender = now
  }
}
