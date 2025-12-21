import { Animation } from './base'
import { RGB, TOTAL_LEDS, rgb } from '../types'

// Warm white color - reducing blue component for a cozy reading light
const WARM_WHITE = rgb(255, 200, 150)

export class ReadingMode extends Animation {
  private firstRender = true

  constructor() {
    super('Reading Mode')
  }

  activate(): void {
    super.activate()
    this.firstRender = true
  }

  render(leds: RGB[]): void {
    // Set all LEDs to warm white on first render
    if (this.firstRender) {
      for (let i = 0; i < TOTAL_LEDS; i++) {
        leds[i] = { ...WARM_WHITE }
      }
      this.firstRender = false
    }
    // After first render, LEDs stay static - no update needed
  }
}
