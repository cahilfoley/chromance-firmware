import { RGB, TOTAL_LEDS } from './types'
import { graph } from './graph'
import { Application, Container, Graphics, BlurFilter } from 'pixi.js'

export class Renderer {
  private canvas: HTMLCanvasElement

  private ledSize = 2
  private brightness = 100

  // Layout
  private frameWidth = 12
  private ledPositions: { x: number; y: number }[] = []
  private stripEndpoints: { x1: number; y1: number; x2: number; y2: number }[] = []
  private nodePositions: { x: number; y: number }[] = []

  // Pixi
  private app: Application
  private root = new Container()
  private wallLayer = new Container()
  private frameLayer = new Container()
  private glowLayer = new Container()
  private coreLayer = new Container()

  private glowBlur = new BlurFilter({ strength: 12, quality: 8 })

  // LED graphics objects
  private glowDots: Graphics[] = []
  private coreDots: Graphics[] = []

  // Look tuning (non-physical, "match reality")
  private wallColor = 0x8a857b
  private coreRadiusMul = 0.55
  private glowRadiusMul = 5.5
  private glowIntensity = 1.6
  private coreIntensity = 1.0
  // LED gamma correction: Physical WS2812B LEDs have non-linear response.
  // Higher gamma compresses mid-tones, making blended colors (like yellow from
  // red+green) appear less prominent relative to saturated primaries.
  private gamma = 3.5

  constructor(canvas: HTMLCanvasElement) {
    this.canvas = canvas

    // Create Pixi application rendering into the existing canvas
    this.app = new Application()

    // Async init; we still keep render() callable (it will no-op until ready)
    void this.app
      .init({
        view: this.canvas,
        antialias: true,
        backgroundAlpha: 1,
        // Force higher internal resolution to avoid blocky gradients
        resolution: Math.max(2, window.devicePixelRatio || 1),
        autoDensity: true,
        powerPreference: 'high-performance',
      })
      .then(() => {
        this.app.stage.addChild(this.root)
        // Layer order: wall -> glow -> core -> frame (frame on top to simulate backward-facing LEDs)
        this.root.addChild(this.wallLayer)
        this.root.addChild(this.glowLayer)
        this.root.addChild(this.coreLayer)
        this.root.addChild(this.frameLayer)

        // Use screen blending for wall spill to avoid muddy/black halo artifacts.
        this.glowLayer.blendMode = 'screen' as any
        this.glowLayer.filters = [this.glowBlur]

        // Core can remain additive (small) or screen; screen is safer visually.
        this.coreLayer.blendMode = 'screen' as any

        this.calculateLayout()
        this.rebuildScene()
      })
  }

  setLedSize(size: number): void {
    this.ledSize = size
    this.frameWidth = size * 2 + 4
    this.calculateLayout()
    this.rebuildScene()
  }

  setBrightness(brightness: number): void {
    this.brightness = brightness
  }

  private calculateLayout(): void {
    const xSpacing = this.ledSize * 3.5
    const ySpacing = this.ledSize * 2.0

    let minX = Infinity,
      minY = Infinity
    let maxX = -Infinity,
      maxY = -Infinity

    for (const strip of graph.strips) {
      for (const led of strip.ledCoordinates) {
        minX = Math.min(minX, led.x)
        minY = Math.min(minY, led.y)
        maxX = Math.max(maxX, led.x)
        maxY = Math.max(maxY, led.y)
      }
    }

    const padding = 60
    const contentWidth = (maxX - minX) * xSpacing
    const contentHeight = (maxY - minY) * ySpacing

    const w = Math.max(1, Math.round(contentWidth + padding * 2))
    const h = Math.max(1, Math.round(contentHeight + padding * 2))

    this.canvas.width = w
    this.canvas.height = h

    if (this.app.renderer) {
      this.app.renderer.resize(w, h)
    }

    const offsetX = padding - minX * xSpacing
    const offsetY = padding - minY * ySpacing

    this.ledPositions = new Array(TOTAL_LEDS).fill(null).map(() => ({ x: 0, y: 0 }))
    for (const strip of graph.strips) {
      for (const led of strip.ledCoordinates) {
        this.ledPositions[led.globalIndex] = {
          x: led.x * xSpacing + offsetX,
          y: led.y * ySpacing + offsetY,
        }
      }
    }

    this.stripEndpoints = []
    for (const strip of graph.strips) {
      const firstLed = strip.ledCoordinates[0]
      const lastLed = strip.ledCoordinates[strip.ledCoordinates.length - 1]
      this.stripEndpoints.push({
        x1: firstLed.x * xSpacing + offsetX,
        y1: firstLed.y * ySpacing + offsetY,
        x2: lastLed.x * xSpacing + offsetX,
        y2: lastLed.y * ySpacing + offsetY,
      })
    }

    this.nodePositions = []
    for (const node of graph.nodes) {
      this.nodePositions.push({
        x: node.x * xSpacing + offsetX,
        y: node.y * ySpacing + offsetY,
      })
    }
  }

  private rebuildScene(): void {
    if (!this.app.stage) return

    // Clear layers
    this.wallLayer.removeChildren()
    this.frameLayer.removeChildren()
    this.glowLayer.removeChildren()
    this.coreLayer.removeChildren()

    // Wall
    const wall = new Graphics()
    wall.rect(0, 0, this.canvas.width, this.canvas.height)
    wall.fill(this.wallColor)
    this.wallLayer.addChild(wall)

    // Frame tubes
    const frame = new Graphics()
    frame.setStrokeStyle({ width: this.frameWidth, color: 0x1a1a1a, cap: 'round' })
    for (const endpoint of this.stripEndpoints) {
      frame.moveTo(endpoint.x1, endpoint.y1)
      frame.lineTo(endpoint.x2, endpoint.y2)
    }
    frame.stroke()

    // Node joints
    frame.fill(0x1a1a1a)
    for (const pos of this.nodePositions) {
      const hexRadius = Math.max(this.frameWidth * 1.4, this.ledSize * 5)
      frame.poly(
        Array.from({ length: 6 }, (_, j) => {
          const angle = (Math.PI / 3) * j
          return {
            x: pos.x + hexRadius * Math.cos(angle),
            y: pos.y + hexRadius * Math.sin(angle),
          }
        })
      )
    }
    frame.fill()

    this.frameLayer.addChild(frame)

    // LEDs
    this.glowDots = new Array(TOTAL_LEDS)
    this.coreDots = new Array(TOTAL_LEDS)

    const baseGlowRadius = Math.max(1, this.ledSize * this.glowRadiusMul)
    const baseCoreRadius = Math.max(1, this.ledSize * this.coreRadiusMul)

    for (let i = 0; i < TOTAL_LEDS; i++) {
      const p = this.ledPositions[i]

      const glow = new Graphics()
      glow.circle(0, 0, baseGlowRadius)
      glow.fill(0xffffff)
      glow.x = p.x
      glow.y = p.y
      glow.alpha = 0
      this.glowLayer.addChild(glow)
      this.glowDots[i] = glow

      const core = new Graphics()
      core.circle(0, 0, baseCoreRadius)
      core.fill(0xffffff)
      core.x = p.x
      core.y = p.y
      core.alpha = 0
      this.coreLayer.addChild(core)
      this.coreDots[i] = core
    }

    // Blur strength scales with ledSize - higher blur makes edges taper off more
    this.glowBlur.strength = Math.max(20, this.ledSize * 14)
    this.glowBlur.quality = Math.max(8, Math.round((window.devicePixelRatio || 1) * 6))
  }

  private encodeChannel(v: number): number {
    // Apply gamma to simulate physical LED response curve.
    // This compresses mid-tones, making blended colors appear less prominent.
    const n = Math.max(0, Math.min(1, v / 255))
    return Math.round(Math.pow(n, this.gamma) * 255)
  }

  render(leds: RGB[]): void {
    if (!this.glowDots.length || !this.coreDots.length) return

    const brightnessScale = this.brightness / 100

    for (let i = 0; i < TOTAL_LEDS; i++) {
      const c = leds[i]

      const r = this.encodeChannel(c.r * brightnessScale)
      const g = this.encodeChannel(c.g * brightnessScale)
      const b = this.encodeChannel(c.b * brightnessScale)

      const maxc = Math.max(r, g, b)
      if (maxc <= 0) {
        this.glowDots[i].alpha = 0
        this.coreDots[i].alpha = 0
        continue
      }

      const rgb = (r << 16) | (g << 8) | b
      const t = maxc / 255

      // Normalize the color to full brightness for the glow effect.
      // This ensures the glow fades from color to transparent, not color to black.
      const normScale = 255 / maxc
      const normR = Math.round(Math.min(255, r * normScale))
      const normG = Math.round(Math.min(255, g * normScale))
      const normB = Math.round(Math.min(255, b * normScale))
      const normRgb = (normR << 16) | (normG << 8) | normB

      // Update core fill
      this.coreDots[i].clear()
      this.coreDots[i].circle(0, 0, Math.max(1, this.ledSize * this.coreRadiusMul))
      this.coreDots[i].fill(rgb)
      this.coreDots[i].x = this.ledPositions[i].x
      this.coreDots[i].y = this.ledPositions[i].y
      this.coreDots[i].alpha = Math.min(1, Math.pow(t, 0.8) * this.coreIntensity)

      // Update glow fill - use normalized (bright) color, control intensity via alpha only
      const baseGlow = Math.max(1, this.ledSize * this.glowRadiusMul)
      this.glowDots[i].clear()
      this.glowDots[i].circle(0, 0, baseGlow)
      this.glowDots[i].fill(normRgb)
      this.glowDots[i].circle(0, 0, baseGlow * 1.9)
      this.glowDots[i].fill(normRgb)
      this.glowDots[i].x = this.ledPositions[i].x
      this.glowDots[i].y = this.ledPositions[i].y

      // IMPORTANT: no alpha floor. Floors are what make dim phases look gray/black.
      this.glowDots[i].alpha = Math.min(1, Math.pow(t, 0.55) * this.glowIntensity)
    }

    this.app.render()
  }
}
