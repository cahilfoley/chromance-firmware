import { Animation } from './base'
import { RGB, rgb, rgbBlend, rgbScale } from '../types'
import { graph } from '../graph'

const ANIMATION_DURATION = 30000 // 30 seconds

export class FestiveWave extends Animation {
  constructor() {
    super('Festive Wave')
  }

  render(leds: RGB[]): void {
    const now = performance.now()
    const animationDuration = now - this.activationTime

    // Fade in/out at start and end
    let value = 220
    if (animationDuration < 1000) {
      value = Math.round((animationDuration / 1000) * 220)
    } else if (animationDuration > ANIMATION_DURATION - 1000) {
      value = Math.round(((ANIMATION_DURATION - animationDuration) / 1000) * 220)
    }

    // Wave movement
    const waveShift = (animationDuration / ANIMATION_DURATION) * 1000

    for (const strip of graph.strips) {
      for (const led of strip.ledCoordinates) {
        // Horizontal wave pattern with narrower bands
        const wavePosition = led.x * 0.12 + waveShift * 0.06 // Sine wave with sharper transitions (less blending)
        const sineWave = Math.sin(wavePosition)
        // Cube the sine to make transitions sharper
        const sharpWave = sineWave * sineWave * sineWave
        const blendFactor = Math.round((sharpWave + 1.0) * 127.5)

        // Blend between green and red
        const color = rgbBlend(rgb(0, 180, 0), rgb(180, 0, 0), blendFactor)

        // Apply brightness
        leds[led.globalIndex] = rgbScale(color, value)
      }
    }

    this.lastRender = now
  }
}
