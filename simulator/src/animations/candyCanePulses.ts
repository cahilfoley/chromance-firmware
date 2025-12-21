import { Animation } from './base'
import { RGB, rgb, rgbScale, STRIP_LED_COUNT } from '../types'
import { graph } from '../graph'

// Classic candy cane colors
const CANDY_RED = rgb(255, 0, 0)
const CANDY_WHITE = rgb(255, 255, 255)
const CANDY_GREEN = rgb(0, 255, 0)

// Colors mapped to orientations: DownLeft, Vertical, DownRight
const orientationColors = [CANDY_RED, CANDY_WHITE, CANDY_GREEN]

// Timing: hold color, fade out, fade in next
const HOLD_DURATION = 400 // ms to hold solid color
const FADE_DURATION = 150 // ms to fade out/in
const CYCLE_DURATION = HOLD_DURATION + FADE_DURATION * 2

export class CandyCanePulses extends Animation {
  private startTime = 0

  constructor() {
    super('Candy Cane')
  }

  activate(): void {
    super.activate()
    this.startTime = performance.now()
  }

  render(leds: RGB[]): void {
    const now = performance.now()
    const elapsed = now - this.startTime

    // Calculate current position in the cycle
    const cyclePosition = elapsed % CYCLE_DURATION
    const currentColorOffset = Math.floor(elapsed / CYCLE_DURATION) % orientationColors.length

    // Determine brightness based on cycle position
    let brightness: number
    if (cyclePosition < HOLD_DURATION) {
      // Holding at full brightness
      brightness = 255
    } else if (cyclePosition < HOLD_DURATION + FADE_DURATION) {
      // Fading out
      const fadeProgress = (cyclePosition - HOLD_DURATION) / FADE_DURATION
      brightness = Math.round(255 * (1 - fadeProgress))
    } else {
      // Fading in (next color)
      const fadeProgress = (cyclePosition - HOLD_DURATION - FADE_DURATION) / FADE_DURATION
      brightness = Math.round(255 * fadeProgress)
    }

    // Determine which color to show (switches at midpoint of fade)
    const showNextColor = cyclePosition >= HOLD_DURATION + FADE_DURATION

    // Each strip gets a color based on its orientation
    for (let stripIndex = 0; stripIndex < graph.strips.length; stripIndex++) {
      const strip = graph.strips[stripIndex]

      // Calculate color index for this orientation
      const colorOffset = showNextColor ? currentColorOffset + 1 : currentColorOffset
      const colorIndex = (strip.orientation + colorOffset) % orientationColors.length
      const baseColor = orientationColors[colorIndex]

      // Apply brightness
      const color = rgbScale(baseColor, brightness)

      // Fill entire strip with this color
      for (let i = 0; i < STRIP_LED_COUNT; i++) {
        const ledIndex = strip.ledCoordinates[i]?.globalIndex
        if (ledIndex !== undefined) {
          leds[ledIndex] = { ...color }
        }
      }
    }

    this.lastRender = now
  }
}
