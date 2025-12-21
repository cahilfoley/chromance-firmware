import { RGB, TOTAL_LEDS, rgb } from '../types'

export abstract class Animation {
  name: string
  protected lastRender = 0
  protected activationTime = 0

  constructor(name: string) {
    this.name = name
  }

  activate(): void {
    this.activationTime = performance.now()
    this.lastRender = this.activationTime
  }

  abstract render(leds: RGB[]): void // Utility: fade all LEDs to black
  // Matches FastLED's fadeToBlackBy which uses nscale8:
  // nscale8(value, scale) = (value * (scale + 1)) >> 8
  // fadeToBlackBy(amount) calls nscale8(255 - amount)
  protected fadeToBlack(leds: RGB[], amount: number): void {
    // FastLED uses: (value * (256 - amount)) >> 8 for integer truncation
    for (let i = 0; i < TOTAL_LEDS; i++) {
      leds[i] = {
        r: (leds[i].r * (256 - amount)) >> 8,
        g: (leds[i].g * (256 - amount)) >> 8,
        b: (leds[i].b * (256 - amount)) >> 8,
      }
    }
  }

  // Utility: clear all LEDs to black
  protected clearLeds(leds: RGB[]): void {
    for (let i = 0; i < TOTAL_LEDS; i++) {
      leds[i] = rgb(0, 0, 0)
    }
  }
}

export abstract class FadingAnimation extends Animation {
  protected fadeRate: number
  // ESP32 runs at ~120 FPS, browser at ~60 FPS
  // We need to apply fade multiple times per browser frame to match
  private static readonly TARGET_FPS = 120
  private lastFadeTime = 0

  constructor(name: string, fadeRate: number = 2) {
    super(name)
    this.fadeRate = fadeRate
  }

  activate(): void {
    super.activate()
    this.lastFadeTime = performance.now()
  }

  postRender(leds: RGB[]): void {
    const now = performance.now()
    const elapsed = now - this.lastFadeTime
    this.lastFadeTime = now

    // Calculate how many ESP32 frames would have passed in this time
    const targetFrameTime = 1000 / FadingAnimation.TARGET_FPS // ~8.33ms
    const framesPassed = Math.max(1, Math.round(elapsed / targetFrameTime))

    // Apply fade multiple times to match ESP32 behavior
    for (let f = 0; f < framesPassed; f++) {
      this.fadeToBlack(leds, this.fadeRate)
    }
  }
}
