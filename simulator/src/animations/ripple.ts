import { RGB } from '../types'
import { Node, Strip } from '../graph'

export type RippleState = 'dead' | 'withinNode' | 'travelingUpwards' | 'travelingDownwards'
export type RippleBehavior =
  | 'weaksauce'
  | 'feisty'
  | 'angry'
  | 'alwaysTurnsRight'
  | 'alwaysTurnsLeft'

export class Ripple {
  state: RippleState = 'dead'
  color: RGB = { r: 0, g: 0, b: 0 }
  strip: Strip | null = null
  node: Node | null = null
  ledIndex = 0
  direction = 0

  private speed = 0
  private lifespan = 0
  private behavior: RippleBehavior = 'feisty'
  private birthday = 0
  private lastRender = 0
  private pressure = 0
  private justStarted = false

  start(
    node: Node,
    direction: number,
    color: RGB,
    speed: number,
    lifespan: number,
    behavior: RippleBehavior
  ): void {
    this.color = { ...color }
    this.speed = speed
    this.lifespan = lifespan
    this.behavior = behavior
    this.birthday = performance.now()
    this.lastRender = this.birthday
    this.pressure = 0
    this.state = 'withinNode'
    this.ledIndex = 0
    this.node = node
    this.direction = direction
    this.justStarted = true
  }

  advance(leds: RGB[]): void {
    if (this.state === 'dead') return

    const now = performance.now()
    const age = now - this.birthday
    const timeSinceLastRender = now - this.lastRender

    if (age > this.lifespan + 1000) {
      this.state = 'dead'
      return
    }

    const timeMultiplier = Math.max(1, Math.min(10, ((timeSinceLastRender - 6) / 54) * 9 + 1))
    const previousPressure = this.pressure
    this.pressure += this.speed * (1 - age / this.lifespan) * timeMultiplier

    if (
      this.pressure < 1 &&
      (this.state === 'travelingUpwards' || this.state === 'travelingDownwards')
    ) {
      this.renderLED(leds, age, true, previousPressure)
    }

    while (this.pressure >= 1) {
      switch (this.state) {
        case 'withinNode':
          this.handleWithinNode()
          break
        case 'travelingUpwards':
          this.handleTravelingUpwards()
          break
        case 'travelingDownwards':
          this.handleTravelingDownwards()
          break
      }

      this.pressure -= 1

      if (this.state === 'travelingUpwards' || this.state === 'travelingDownwards') {
        this.renderLED(leds, age)
      }
    }

    if (this.lifespan && age >= this.lifespan) {
      this.state = 'dead'
    }

    this.lastRender = now
  }

  private handleWithinNode(): void {
    if (!this.node) return

    if (this.justStarted) {
      this.justStarted = false
    } else {
      const newDirection = this.pickDirection()
      if (newDirection < 0) {
        this.state = 'dead'
        return
      }
      this.direction = newDirection
    }

    this.strip = this.node.strips[this.direction]
    if (!this.strip) {
      this.state = 'dead'
      return
    }

    // Determine travel direction based on which half of the node we're exiting
    if (this.direction === 5 || this.direction === 0 || this.direction === 1) {
      this.state = 'travelingUpwards'
      this.ledIndex = 0
    } else {
      this.state = 'travelingDownwards'
      this.ledIndex = this.strip.length - 1
    }
  }

  private handleTravelingUpwards(): void {
    if (!this.strip) return

    this.ledIndex++
    if (this.ledIndex >= this.strip.length) {
      this.node = this.strip.topNode
      this.direction = (this.direction + 3) % 6
      this.state = 'withinNode'
    }
  }

  private handleTravelingDownwards(): void {
    if (!this.strip) return

    this.ledIndex--
    if (this.ledIndex < 0) {
      this.node = this.strip.bottomNode
      this.direction = (this.direction + 3) % 6
      this.state = 'withinNode'
    }
  }

  private pickDirection(): number {
    if (!this.node) return -1

    const sharpLeft = (this.direction + 1) % 6
    const wideLeft = (this.direction + 2) % 6
    const forward = (this.direction + 3) % 6
    const wideRight = (this.direction + 4) % 6
    const sharpRight = (this.direction + 5) % 6

    if (this.behavior === 'alwaysTurnsRight') {
      for (let i = 1; i < 6; i++) {
        const dir = (this.direction + i) % 6
        if (this.node.strips[dir]) return dir
      }
      return -1
    }

    if (this.behavior === 'alwaysTurnsLeft') {
      for (let i = 5; i >= 1; i--) {
        const dir = (this.direction + i) % 6
        if (this.node.strips[dir]) return dir
      }
      return -1
    }

    // Semi-random behavior
    let anger = this.behavior === 'weaksauce' ? 0 : this.behavior === 'feisty' ? 1 : 2

    for (let attempts = 0; attempts < 10; attempts++) {
      if (anger === 0) {
        if (this.node.strips[forward]) return forward
        anger++
      }
      if (anger === 1) {
        const left = this.node.strips[wideLeft]
        const right = this.node.strips[wideRight]
        if (left && right) return Math.random() < 0.5 ? wideLeft : wideRight
        if (left) return wideLeft
        if (right) return wideRight
        anger++
      }
      if (anger === 2) {
        const left = this.node.strips[sharpLeft]
        const right = this.node.strips[sharpRight]
        if (left && right) return Math.random() < 0.5 ? sharpLeft : sharpRight
        if (left) return sharpLeft
        if (right) return sharpRight
        anger--
      }
    }

    return -1
  }

  private renderLED(leds: RGB[], age: number, notMoved = false, previousPressure = 1.0): void {
    if (!this.strip || this.ledIndex < 0 || this.ledIndex >= this.strip.length) return

    const led = this.strip.ledCoordinates[this.ledIndex]
    const ageProportion = 1.0 - Math.min(age / this.lifespan, 1.0)
    const proportion = ageProportion * (notMoved ? this.pressure - previousPressure + 0.05 : 1)

    const current = leds[led.globalIndex]
    leds[led.globalIndex] = {
      r: Math.min(255, current.r + Math.round(this.color.r * proportion)),
      g: Math.min(255, current.g + Math.round(this.color.g * proportion)),
      b: Math.min(255, current.b + Math.round(this.color.b * proportion)),
    }
  }
}

// Pool of reusable ripples
const NUM_RIPPLES = 30
export const ripples: Ripple[] = Array.from({ length: NUM_RIPPLES }, () => new Ripple())
