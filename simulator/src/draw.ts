import { Connection, type Status } from './connection'
import wasmUrl from './generated/chromance.wasm?url'
import { Renderer } from './renderer'
import { clear, finish, paint, setFading, type Rgb } from './strokes'
import { Wall, type Point } from './wall'

type Brush = Rgb | 'rainbow'

const COLORS: [name: string, brush: Brush][] = [
  ['Red', [255, 0, 0]],
  ['Orange', [255, 95, 0]],
  ['Yellow', [255, 190, 0]],
  ['Green', [0, 255, 30]],
  ['Rainbow', 'rainbow'],
  ['Sky blue', [0, 190, 255]],
  ['Blue', [0, 40, 255]],
  ['Purple', [150, 0, 255]],
  ['Pink', [255, 0, 120]],
  ['White', [225, 215, 200]],
]
const SIZES: [name: string, radius: number][] = [
  ['Small', 0.16],
  ['Medium', 0.32],
  ['Large', 0.65],
]
const ERASER: Rgb = [0, 0, 0]

const STATUS: Record<Status, string> = {
  practice: 'Practice only',
  connecting: 'Connecting…',
  live: 'Live on the wall',
  wallOff: 'The wall is off',
}

function element<T extends HTMLElement>(id: string): T {
  const found = document.getElementById(id)
  if (!found) throw new Error(`Missing element #${id}`)
  return found as T
}

/** A fully saturated colour for a hue from 0 to 1. */
function rainbow(hue: number): Rgb {
  const channel = (offset: number) => {
    const distance = Math.abs((((hue + offset) % 1) + 1) % 1 - 0.5) * 6
    return Math.round(255 * Math.min(1, Math.max(0, distance - 1)))
  }
  return [channel(0), channel(-1 / 3), channel(-2 / 3)]
}

async function start(): Promise<void> {
  const wall = await Wall.load(await (await fetch(wasmUrl)).arrayBuffer())
  const canvas = element<HTMLCanvasElement>('canvas')
  const renderer = new Renderer(canvas, wall)
  renderer.room = 0.25
  const liveDraw = wall.animations.find((animation) => animation.key === 'liveDraw')
  if (!liveDraw) throw new Error('The animation core has no drawing mode')
  wall.choose(liveDraw)

  const connection = new Connection({
    onStatus(status) {
      const label = element('status')
      label.textContent = STATUS[status]
      label.dataset.status = status
      element('finish').hidden = status !== 'live'
    },
    onDrawing(saved) {
      wall.loadDrawing(saved)
      showFading(saved[0] !== 0)
      if (saved.subarray(1).some((byte) => byte > 0)) element('hint').hidden = true
    },
    onMessage(message) {
      wall.draw(message)
      element('hint').hidden = true
    },
  })
  const perform = (instruction: Uint8Array) => {
    wall.draw(instruction)
    connection.send(instruction)
  }

  let brush: Brush = COLORS[4][1]
  let erasing = false
  let radius = SIZES[1][1]
  let hue = 0
  let fading = false

  const swatches = COLORS.map(([name, color]) => {
    const button = document.createElement('button')
    button.className = 'swatch'
    button.setAttribute('aria-label', name)
    if (color === 'rainbow') button.classList.add('rainbow')
    else button.style.setProperty('--color', `rgb(${color.join(' ')})`)
    button.addEventListener('click', () => {
      brush = color
      erasing = false
      showTools()
    })
    element('colors').append(button)
    return { button, color }
  })
  const sizes = SIZES.map(([name, size]) => {
    const button = document.createElement('button')
    button.className = 'tool size'
    button.setAttribute('aria-label', `${name} brush`)
    button.style.setProperty('--dot', `${6 + size * 26}px`)
    button.addEventListener('click', () => {
      radius = size
      showTools()
    })
    element('sizes').append(button)
    return { button, size }
  })

  function press(button: HTMLElement, on: boolean): void {
    button.setAttribute('aria-pressed', String(on))
  }
  function showTools(): void {
    for (const { button, color } of swatches) press(button, !erasing && color === brush)
    for (const { button, size } of sizes) press(button, size === radius)
    press(element('eraser'), erasing)
  }
  function showFading(on: boolean): void {
    fading = on
    press(element('fade'), on)
  }
  showTools()
  showFading(false)

  element('eraser').addEventListener('click', () => {
    erasing = !erasing
    showTools()
  })
  element('fade').addEventListener('click', () => {
    showFading(!fading)
    perform(setFading(fading))
  })
  element('clear').addEventListener('click', () => perform(clear()))
  element('finish').addEventListener('click', () => connection.send(finish()))

  // Every finger has its own line.
  const fingers = new Map<number, Point>()
  function drawTo(id: number, to: Point): void {
    const from = fingers.get(id) ?? to
    fingers.set(id, to)
    if (brush === 'rainbow') hue += 0.004 + Math.hypot(to.x - from.x, to.y - from.y) * 0.09
    perform(paint(from, to, erasing ? ERASER : brush === 'rainbow' ? rainbow(hue) : brush, radius))
  }
  canvas.addEventListener('pointerdown', (event) => {
    event.preventDefault()
    canvas.setPointerCapture(event.pointerId)
    element('hint').hidden = true
    drawTo(event.pointerId, renderer.toWall(event.clientX, event.clientY))
  })
  canvas.addEventListener('pointermove', (event) => {
    const from = fingers.get(event.pointerId)
    if (!from) return
    const to = renderer.toWall(event.clientX, event.clientY)
    if (Math.hypot(to.x - from.x, to.y - from.y) > 0.03) drawTo(event.pointerId, to)
  })
  const lift = (event: PointerEvent) => fingers.delete(event.pointerId)
  canvas.addEventListener('pointerup', lift)
  canvas.addEventListener('pointercancel', lift)

  let lastFrame = performance.now()
  function animate(now: number): void {
    connection.flush()
    renderer.render(wall.render((now - lastFrame) / 1000))
    lastFrame = now
    requestAnimationFrame(animate)
  }
  requestAnimationFrame(animate)

  await connection.start()
}

start().catch((error: unknown) => {
  element('status').textContent = error instanceof Error ? error.message : String(error)
  throw error
})
