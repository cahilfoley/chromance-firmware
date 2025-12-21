import { RGB, TOTAL_LEDS, rgb } from './types'
import { Renderer } from './renderer'
import {
  Animation,
  ChristmasSparkle,
  CandyCanePulses,
  FestiveWave,
  RandomPulses,
  RainbowWave,
  CubePulses,
  StarburstPulses,
  FlatRainbow,
  StarTwinkle,
  ReadingMode,
} from './animations'

// Initialize LED buffer
const leds: RGB[] = Array.from({ length: TOTAL_LEDS }, () => rgb(0, 0, 0))

// Initialize renderer
const canvas = document.getElementById('canvas') as HTMLCanvasElement
const renderer = new Renderer(canvas)

// Initialize animations
const animations: Record<string, Animation> = {
  // Christmas animations
  christmasSparkle: new ChristmasSparkle(),
  candyCanePulses: new CandyCanePulses(),
  festiveWave: new FestiveWave(),
  // Regular animations
  randomPulses: new RandomPulses(),
  rainbowWave: new RainbowWave(),
  cubePulses: new CubePulses(),
  starburstPulses: new StarburstPulses(),
  flatRainbow: new FlatRainbow(),
  starTwinkle: new StarTwinkle(),
  readingMode: new ReadingMode(),
}

// Read initial animation from URL query parameter
function getInitialAnimation(): string {
  const params = new URLSearchParams(window.location.search)
  const animParam = params.get('animation')
  if (animParam && animations[animParam]) {
    return animParam
  }
  return 'christmasSparkle'
}

// Update URL query parameter when animation changes
function updateUrlParam(animationName: string): void {
  const url = new URL(window.location.href)
  url.searchParams.set('animation', animationName)
  window.history.replaceState({}, '', url.toString())
}

const initialAnimationName = getInitialAnimation()
let currentAnimation: Animation = animations[initialAnimationName]
currentAnimation.activate()

// FPS tracking
let frameCount = 0
let lastFpsUpdate = performance.now()
const fpsElement = document.getElementById('fps')!
const animationNameElement = document.getElementById('animationName')!
const brightnessValueElement = document.getElementById('brightnessValue')

// Animation loop
function animate(): void {
  // Render current animation
  currentAnimation.render(leds)

  // Draw to canvas
  renderer.render(leds)

  // Update FPS counter
  frameCount++
  const now = performance.now()
  if (now - lastFpsUpdate > 1000) {
    fpsElement.textContent = `${frameCount} fps`
    frameCount = 0
    lastFpsUpdate = now
  }

  requestAnimationFrame(animate)
}

// Set up controls
document.querySelectorAll('[data-animation]').forEach((button) => {
  button.addEventListener('click', () => {
    const animationName = (button as HTMLElement).dataset.animation!
    const animation = animations[animationName]
    if (animation) {
      // Clear LEDs when switching
      for (let i = 0; i < TOTAL_LEDS; i++) {
        leds[i] = rgb(0, 0, 0)
      }

      currentAnimation = animation
      currentAnimation.activate()

      // Update button states
      document.querySelectorAll('[data-animation]').forEach((b) => b.classList.remove('active'))
      button.classList.add('active')

      // Update animation name display
      animationNameElement.textContent = currentAnimation.name

      // Sync to URL
      updateUrlParam(animationName)
    }
  })
})

// Set initial button state based on URL parameter
const initialButton = document.querySelector(`[data-animation="${initialAnimationName}"]`)
if (initialButton) {
  document.querySelectorAll('[data-animation]').forEach((b) => b.classList.remove('active'))
  initialButton.classList.add('active')
}

// Update initial animation name display
animationNameElement.textContent = currentAnimation.name

// Keyboard shortcuts for animation switching
const animationKeys: Record<string, string> = {
  '1': 'christmasSparkle',
  '2': 'candyCanePulses',
  '3': 'festiveWave',
  '4': 'randomPulses',
  '5': 'rainbowWave',
  '6': 'cubePulses',
  '7': 'starburstPulses',
  '8': 'flatRainbow',
  '9': 'starTwinkle',
  '0': 'readingMode',
}

document.addEventListener('keydown', (e) => {
  const animName = animationKeys[e.key]
  if (animName) {
    const button = document.querySelector(`[data-animation="${animName}"]`) as HTMLElement
    button?.click()
  }
})

// Brightness control
const brightnessInput = document.getElementById('brightness') as HTMLInputElement
brightnessInput.addEventListener('input', () => {
  const value = parseInt(brightnessInput.value)
  renderer.setBrightness(value)
  if (brightnessValueElement) brightnessValueElement.textContent = String(value)
})

// Update initial animation name
animationNameElement.textContent = currentAnimation.name

// Start animation loop
animate()
