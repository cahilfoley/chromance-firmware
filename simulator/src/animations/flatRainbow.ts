import { Animation } from './base'
import { RGB, TOTAL_LEDS, rgb } from '../types'

// Animation duration (matching firmware's animationChangeTime concept)
const ANIMATION_DURATION = 30000
const FADE_DURATION = 1000

export class FlatRainbow extends Animation {
  constructor() {
    super('Flat Rainbow')
  }

  render(leds: RGB[]): void {
    const now = performance.now()
    const elapsed = now - this.activationTime

    // Calculate hue based on time (0-255 over animation duration)
    const hue = Math.floor((elapsed / ANIMATION_DURATION) * 255) % 256

    // Calculate brightness with fade in/out
    let value = 200
    if (elapsed < FADE_DURATION) {
      value = Math.floor((elapsed / FADE_DURATION) * 200)
    } else if (elapsed > ANIMATION_DURATION - FADE_DURATION) {
      value = Math.floor(((ANIMATION_DURATION - elapsed) / FADE_DURATION) * 200)
    }
    value = Math.max(0, Math.min(200, value))

    // Convert HSV to RGB
    const color = this.hsvToRgb(hue, 255, value)

    // Set all LEDs to the same color
    for (let i = 0; i < TOTAL_LEDS; i++) {
      leds[i] = color
    }

    this.lastRender = now
  }

  private hsvToRgb(h: number, s: number, v: number): RGB {
    const region = Math.floor(h / 43)
    const remainder = (h - region * 43) * 6

    const p = (v * (255 - s)) >> 8
    const q = (v * (255 - ((s * remainder) >> 8))) >> 8
    const t = (v * (255 - ((s * (255 - remainder)) >> 8))) >> 8

    switch (region) {
      case 0:
        return rgb(v, t, p)
      case 1:
        return rgb(q, v, p)
      case 2:
        return rgb(p, v, t)
      case 3:
        return rgb(p, q, v)
      case 4:
        return rgb(t, p, v)
      default:
        return rgb(v, p, q)
    }
  }
}
